// soft80.cpp - the 80 column console: drawing characters, colours, boxes, and reading
// the keyboard. See soft80.h for what each public function does and which memory is
// used.
//
// HOW 80 COLUMNS WORK. The C64's text mode has 40 columns. We use its bitmap mode
// instead: 320 x 200 dots, so 80 characters of 4 x 8 dots per line. The VIC chip stores
// a bitmap as "cells" of 8 x 8 dots, 8 bytes per cell, one byte per dot row:
//
//   text columns     0    1  |  2    3  | ...
//   cell                0    |     1    | ...
//   byte 0 of cell   aaaabbbb  ccccdddd        the top dot row
//   byte 1 of cell   aaaabbbb  ccccdddd        the next one, and so on to byte 7
//
// So two characters share every byte: the even column is the high nibble (upper 4 bits)
// and the odd column is the low nibble. Writing one character means keeping the other
// half of each byte. Writing a pair fills the whole cell, which is much faster
// (put_pair).
//
// BANKING. The bitmap is in the RAM "behind" the KERNAL ROM ($E000-$FFFF). Writing
// there always reaches the RAM, but reading gives the ROM. Whenever we must read the
// bitmap (or a font in RAM under the I/O chips) the ROM is switched out for a moment:
// bitmap_begin() ... bitmap_end(). Functions called ..._raw expect that to be done
// already, and expect their position to be on the screen.
// READING GUIDE. put_raw() and put_pair() are the heart: everything that prints ends up there.
// init() shows how the VIC is set up for a bitmap, map_key() how the C64's own character codes
// become ASCII, and input() is a complete line editor in one function.
//
// WHERE THE TIME GOES. A 6502 at 1 MHz does roughly 300,000 instructions a second, and a full
// screen is 2,000 characters of 8 bytes. That is why there is a special case for pairs, why
// blanks are cleared as memory, and why the loops over the 8 dot rows are "unrolled": the
// compiler writes the body 8 times, so no time is spent on counting.
#include "soft80.h"
#ifndef SOFT80_FONT_ADDR
#include "soft80_font.h"
#endif
#include <c64/vic.h>
#include <c64/cia.h>
#include <c64/memmap.h>
#include <string.h>

namespace Soft80 {

// The text cursor of putc()/puts(), and the colour that new cells get: foreground in
// the high nibble, background in the low one, just as the VIC wants it.
// Next column and row that putc() will use.
static byte cur_x = 0;
static byte cur_y = 0;
// Colour byte for new cells.
static byte cur_attr = (LIGHT_BLUE << 4) | BLUE;

byte Console::wherex() { return cur_x; }
byte Console::wherey() { return cur_y; }

// Bitmap address of the start of each text row (320 bytes per row)
// Working out row * 320 each time would need a multiplication, which a 6502 doesn't have, so the
// 25 answers are in a table. '__striped' stores all the low bytes first and then all the high
// bytes: with the row in an index register both can be fetched directly, without doubling it.
// '#for' is Oscar64's preprocessor writing out the 25 lines.
static __striped const word row_base[25] = {
#for(i, 25) SOFT80_BITMAP + i * 320,
};

// The interrupt trampoline is installed only once, however often init() is called.
static bool initialised = false;

// Address $01 of the C64 decides what the processor sees in the upper memory. mmap_set() writes
// it and returns the old value, which bitmap_end() puts back: so a caller that had already
// switched something out finds it that way again.
//
//     MMAP_NO_ROM ($35)  RAM instead of BASIC and KERNAL, the I/O chips stay
//     MMAP_RAM    ($30)  RAM everywhere, also instead of the I/O chips
//
// While the KERNAL is out, the processor would find no interrupt routine at $FFFE. The
// "trampoline" installed by init() is a small routine in RAM that switches the ROM back in for
// the time of an interrupt.
// The bitmap lies under the KERNAL ROM: CPU writes always reach RAM, but reads
// would see the ROM. Bank the ROM out (I/O stays visible) while touching it;
// with the font under the I/O chips, bank everything out.
#ifdef SOFT80_FONT_ADDR
static const char* const font = (const char*)SOFT80_FONT_ADDR;
static inline char bitmap_begin() { return mmap_set(MMAP_RAM); }
#else
static const char* const font = soft80_font;
static inline char bitmap_begin() { return mmap_set(MMAP_NO_ROM); }
#endif
// 'inline': the compiler copies these into place, so there is no JSR/RTS.
static inline void bitmap_end(char old) { mmap_set(old); }

// Address of the cell that holds column 'col': 8 bytes per cell, 2 columns per cell, so
// (col / 2) * 8, written as (col & 0xFE) << 2.
static inline char* cell_ptr(byte col, byte row) {
    return (char*)(row_base[row] + ((word)(col & 0xFE) << 2));
}

// The same as a function of its own: smaller, for where time doesn't count.
__noinline static char* cell_at(byte col, byte row) { return cell_ptr(col, row); }

// Glyph data: two glyphs per font byte, c & 127 in the high nibble and c | 128
// in the low one; line r of glyph c is at r * 128 + (c & 127). Indexing with
// one byte from a constant address is what makes the loops below fast.
// (The 6502's "LDA address,X" adds an index of one byte, so everything reached this way must lie
// within 256 bytes of a fixed address. A table ordered glyph by glyph, 256 x 8 bytes, would need a
// 16-bit calculation for each glyph; ordered dot row by dot row it doesn't.)
#define FONT_LINE(r, x) (((const byte*)font + (r) * 128)[x])

// Draw one character. First the 8 rows of the glyph are put into g[], in the high
// nibble; then they are merged into the bitmap, shifted down for an odd column. (Doing
// it in two steps lets the compiler use fast indexed loops.)
static void put_raw(byte col, byte row, char ch) {
    // dp: the first of the 8 bytes of this cell in the bitmap; dp[1] is the dot row below it
    char* dp = cell_ptr(col, row);
    // x: place of the glyph in each font line; g: the glyph, one byte per dot row
    byte x = (byte)ch & 0x7F;
    byte g[8];
    // codes 128-255 are in the low half of the font bytes: move them up
    if ((byte)ch & 0x80) {
        #pragma unroll(full)
        for (byte r = 0; r < 8; r++) g[r] = FONT_LINE(r, x) << 4;
    } else {
        #pragma unroll(full)
        for (byte r = 0; r < 8; r++) g[r] = FONT_LINE(r, x) & 0xF0;
    }
    // keep the neighbour's half of each byte, and put ours into the other
    if (col & 1) {
        for (byte r = 0; r < 8; r++) dp[r] = (dp[r] & 0xF0) | (g[r] >> 4);
    } else {
        for (byte r = 0; r < 8; r++) dp[r] = (dp[r] & 0x0F) | g[r];
    }
}

// Two characters with codes below 128 that fill one cell. Nothing has to be kept, so
// the bitmap is not read.
static void put_pair(char* dp, byte a, byte b) {
    #pragma unroll(full)
    for (byte r = 0; r < 8; r++)
        dp[r] = (FONT_LINE(r, a) & 0xF0) | (FONT_LINE(r, b) >> 4);
}

// Blank n characters from col. An odd column at the start or a half cell at the end is
// drawn as a blank character; whole cells in between are cleared as one block of
// memory.
static void blank_raw(byte col, byte row, byte n) {
    // n columns are n / 2 cells of 8 bytes: n * 4 bytes
    if (n && (col & 1)) { put_raw(col, row, ' '); col++; n--; }
    if (n & 1) { n--; put_raw(col + n, row, ' '); }
    if (n) memset(cell_at(col, row), 0, (word)n << 2);
}

// Swap ink and paper of one character (for the text cursor).
static void invert_raw(byte col, byte row) {
    char* dp = cell_at(col, row);
    // exclusive-or turns every bit of our half round and leaves the other half alone
    char m = (col & 1) ? 0x0F : 0xF0;
    #pragma unroll(full)
    for (byte r = 0; r < 8; r++)
        dp[r] ^= m;
}

// (needed once: a program can keep these two in an overlay)
#ifdef SOFT80_INIT_SECTION
#pragma code(soft80_icode)
#endif

// Switch the VIC to the bitmap. The screen is turned off meanwhile, so nobody sees the
// half-finished state.
void Console::init(byte fg, byte bg, byte border) {
    if (!initialised) {
        mmap_trampoline();          // safe IRQ/NMI while the KERNAL is banked out
        initialised = true;
    }

    vic.ctrl1 &= ~VIC_CTRL1_DEN;    // blank while we set up

    // The VIC can only see 16 KB at a time. Which 16 KB is chosen by two output pins of the second
    // CIA chip, and they count backwards: %11 is bank 0, %00 is bank 3. ddra first makes the pins
    // outputs.
    // CIA2 port A bits 0-1 select the VIC bank: %00 = bank 3 ($C000-$FFFF)
    cia2.ddra |= 0x03;
    cia2.pra = cia2.pra & 0xFC;

    // $D018: the high nibble is the screen's place in the bank in steps of 1 KB, bit 3 says which
    // half of the bank the bitmap is in. Here: screen at +$0C00, bitmap at +$2000.
    // Screen matrix at bank offset ((SOFT80_SCREEN & 0x3FFF) / 0x400), bitmap at +$2000
    vic.memptr = (((SOFT80_SCREEN & 0x3FFF) >> 10) << 4) | ((SOFT80_BITMAP & 0x2000) ? 0x08 : 0x00);

    // No multicolour: that would halve the 320 dots per line we need.
    vic.ctrl2 &= ~VIC_CTRL2_MCM;
    vic.color_border = border;
    clear(fg, bg);

    // Bitmap mode on, extended colour off, and the screen visible again.
    vic.ctrl1 = (vic.ctrl1 & ~VIC_CTRL1_ECM) | VIC_CTRL1_BMM | VIC_CTRL1_DEN;
}

// Only does something when the font has its own place in RAM (SOFT80_FONT_ADDR).
void Console::load_font(const char* src) {
#ifdef SOFT80_FONT_ADDR
    // (interrupts are safe here because of the trampoline, see above)
    char m = mmap_set(MMAP_RAM);
    if (src) memcpy((char*)font, src, 8 * 128);
    else     memset((char*)font, 0, 8 * 128);
    mmap_set(m);
#endif
}

#ifdef SOFT80_INIT_SECTION
#pragma code(code)
#endif

// Back to the C64's own text screen at $0400, with its usual colours.
void Console::shutdown() {
    vic.ctrl1 &= ~(VIC_CTRL1_BMM | VIC_CTRL1_ECM);
    cia2.pra = (cia2.pra & 0xFC) | 0x03;   // bank 0
    vic.memptr = 0x16;                     // screen $0400, lower/upper case charset
    vic.color_border = LIGHT_BLUE;
    vic.color_back = BLUE;
}

// Clear the bitmap and set all colours.
void Console::clear(byte fg, byte bg) {
    set_color(fg, bg);
    // 40 x 25 cells: 8 bytes each in the bitmap, 1 byte each for the colours
    memset((void*)SOFT80_BITMAP, 0x00, 8000);   // writes go to RAM, no banking needed
    memset((void*)SOFT80_SCREEN, cur_attr, 1000);
    cur_x = 0;
    cur_y = 0;
}

// Colours for whatever is cleared or scrolled in from now on.
void Console::set_color(byte fg, byte bg) {
    cur_attr = (fg << 4) | (bg & 0x0F);
}

// One character. Positions outside the screen are ignored.
void Console::put_at(byte col, byte row, char ch) {
    if (col >= COLS || row >= ROWS) return;
    char m = bitmap_begin();
    put_raw(col, row, ch);
    bitmap_end(m);
}

// Text up to 'width' characters or its end; returns the column after it. Goes two
// characters at a time where it can: from an even column, both codes below 128.
static byte text_raw(byte col, byte row, const char* str, byte width) {
    if (width > COLS - col) width = COLS - col;
    // a, b: the next two characters. A pair is drawn in about the time of one single character,
    // and ordinary text is nearly all pairs.
    byte end = col + width;
    while (col < end) {
        byte a = *str;
        if (!a) break;
        if (!(col & 1) && col + 1 < end) {
            byte b = str[1];
            if (b && !((a | b) & 0x80)) {
                put_pair(cell_ptr(col, row), a, b);
                str += 2;
                col += 2;
                continue;
            }
        }
        put_raw(col, row, a);
        str++;
        col++;
    }
    return col;
}

// Text from a position to at most the right edge. What was behind it stays.
void Console::print_at(byte col, byte row, const char* str) {
    if (row >= ROWS || col >= COLS) return;
    char m = bitmap_begin();
    text_raw(col, row, str, COLS);
    bitmap_end(m);
}

// Text in a fixed width: shorter text is filled up with blanks, longer text is cut.
// This is the one to use for anything that is printed over older text.
void Console::print_field(byte col, byte row, const char* str, byte width) {
    if (row >= ROWS || col >= COLS) return;
    if (width > COLS - col) width = COLS - col;
    char m = bitmap_begin();
    byte x = text_raw(col, row, str, width);
    blank_raw(x, row, col + width - x);
    bitmap_end(m);
}

// The same character 'count' times.
void Console::fill_at(byte col, byte row, byte count, char ch) {
    if (row >= ROWS || col >= COLS) return;
    if (count > COLS - col) count = COLS - col;
    char m = bitmap_begin();
    if (ch == ' ') blank_raw(col, row, count);
    else while (count--) put_raw(col++, row, ch);
    bitmap_end(m);
}

// Blank a rectangle. The colours stay as they are.
void Console::clear_rect(byte col, byte row, byte w, byte h) {
    for (; h && row < ROWS; h--) fill_at(col, row++, w, ' ');
}

// Swap ink and paper of 'count' characters. Doing it twice restores them.
void Console::invert_at(byte col, byte row, byte count) {
    if (row >= ROWS) return;
    char m = bitmap_begin();
    while (count-- && col < COLS)
        invert_raw(col++, row);
    bitmap_end(m);
}

// Colours for part of a line. There is one colour byte per cell (two columns), so the
// range is widened to whole cells.
void Console::set_attr(byte col, byte row, byte count, byte fg, byte bg) {
    if (row >= ROWS || col >= COLS || !count) return;
    byte attr = (fg << 4) | (bg & 0x0F);
    // first cell, and the cell after the last one
    byte c_start = col >> 1;
    byte c_end = (byte)((col + count + 1) >> 1);
    if (c_end > 40) c_end = 40;
    byte* scr = (byte*)(SOFT80_SCREEN + (word)row * 40);
    for (byte c = c_start; c < c_end; c++)
        scr[c] = attr;
}

// Colours for a rectangle.
void Console::fill_attr(byte col, byte row, byte w, byte h, byte fg, byte bg) {
    for (byte r = row; r < row + h && r < ROWS; r++)
        set_attr(col, r, w, fg, bg);
}

// (for Ketch) The same, smaller. From the cell with the first column to the one with the last
void Console::colour_rect(byte col, byte row, byte w, byte h, byte attr) {
    byte* scr = (byte*)(SOFT80_SCREEN + (word)row * 40);
    byte last = (byte)(col + w - 1) >> 1;
    col >>= 1;
    do {
        byte c = last;
        do scr[c] = attr; while (c-- != col);
        scr += 40;
    } while (--h);
}

// A horizontal line.
void Console::draw_hline(byte col, byte row, byte w, bool double_line) {
    fill_at(col, row, w, double_line ? (char)0xCD : (char)0xC4);
}

// The CP437 codes of the parts of a box, in the order of the BOX_ constants: first the
// single line set, then the double line set.
static const char box_chars[12] = {
    0xDA, 0xBF, 0xC0, 0xD9, 0xC4, 0xB3,   0xC9, 0xBB, 0xC8, 0xBC, 0xCD, 0xBA
};

// One part of a box, for programs that draw boxes piece by piece.
char Console::box_char(byte part, bool double_line) {
    return box_chars[double_line ? part + 6 : part];
}

// The inside of the box isn't touched.
void Console::draw_box(byte x, byte y, byte w, byte h, bool double_line) {
    const char* c = box_chars + (double_line ? 6 : 0);
    // r: right column, b: bottom row
    byte r = x + w - 1, b = y + h - 1;
    if (w > 1) {                             // (one column: a vertical line)
        fill_at(x, y, w, c[BOX_H]);
        fill_at(x, b, w, c[BOX_H]);
    }
    if (h < 2) return;                       // one row: a horizontal line
    // For a line the sides go all the way; for a box the corners get their own characters.
    bool line = w < 2;
    for (byte i = line ? y : y + 1; line ? i <= b : i < b; i++) {
        put_at(x, i, c[BOX_V]);
        put_at(r, i, c[BOX_V]);
    }
    if (line) return;
    put_at(x, y, c[BOX_TL]);
    put_at(r, y, c[BOX_TR]);
    put_at(x, b, c[BOX_BL]);
    put_at(r, b, c[BOX_BR]);
}

// Move the text cursor of putc()/puts().
void Console::gotoxy(byte col, byte row) {
    cur_x = (col < COLS) ? col : COLS - 1;
    cur_y = (row < ROWS) ? row : ROWS - 1;
}

// Move the lines below top_row up by one, with their colours, and clear the bottom one.
void Console::scroll_up(byte top_row, byte bottom_row) {
    if (top_row >= bottom_row || bottom_row >= ROWS) return;
    char m = bitmap_begin();
    // One line at a time from the top: 320 bytes of bitmap and 40 colours. memcpy() reads the
    // bitmap, so the ROM has to be out.
    for (byte r = top_row; r < bottom_row; r++) {
        memcpy((void*)row_base[r], (void*)row_base[r + 1], 320);
        memcpy((void*)(SOFT80_SCREEN + (word)r * 40),
               (void*)(SOFT80_SCREEN + (word)(r + 1) * 40), 40);
    }
    bitmap_end(m);
    memset((void*)row_base[bottom_row], 0x00, 320);
    memset((void*)(SOFT80_SCREEN + (word)bottom_row * 40), cur_attr, 40);
}

// Start of the next line; scrolls at the bottom of the screen.
static void newline(byte& x, byte& y) {
    x = 0;
    if (++y >= ROWS) {
        Console::scroll_up(0, ROWS - 1);
        y = ROWS - 1;
    }
}

// One character at the text cursor. Both CR and LF start a new line.
void Console::putc(char ch) {
    if (ch == '\n' || ch == '\r') {
        newline(cur_x, cur_y);
        return;
    }
    put_at(cur_x, cur_y, ch);
    if (++cur_x >= COLS)
        newline(cur_x, cur_y);
}

// Text at the text cursor.
void Console::puts(const char* str) {
    while (*str) putc(*str++);
}

// ---- Keyboard --------------------------------------------------------------

// The KERNAL's GETIN: the next key from its keyboard buffer, or 0. In Oscar64 'accu' is
// where an __asm block leaves its result.
// (__asm shows how to call any KERNAL routine: put the registers right, JSR, keep the result.)
static char kernal_getin() {
    return __asm {
        jsr $ffe4
        sta accu
        lda #0
        sta accu + 1
    };
}

// The KERNAL gives PETSCII codes, where the letters' codes differ from ASCII. This
// turns them into ASCII, and cursor and function keys into the KEY_ codes of soft80.h.
// Keys we have no use for become KEY_NONE.
static byte map_key(byte p) {
    // The letters have three ranges in PETSCII; the rest of the printable codes are as in ASCII.
    if (p >= 0x41 && p <= 0x5A) return p + 0x20;    // unshifted letters -> a-z
    if (p >= 0xC1 && p <= 0xDA) return p - 0x80;    // shifted letters   -> A-Z
    if (p >= 0x61 && p <= 0x7A) return p - 0x20;
    if (p >= 0x20 && p <= 0x40) return p;
    switch (p) {
    case 0x03: return KEY_STOP;
    case 0x0D: return KEY_ENTER;
    case 0x8D: return KEY_SHIFT_ENTER;
    case 0x14: return KEY_BACKSPACE;
    case 0x94: return KEY_INSERT;
    case 0x11: return KEY_DOWN;
    case 0x91: return KEY_UP;
    case 0x1D: return KEY_RIGHT;
    case 0x9D: return KEY_LEFT;
    case 0x13: return KEY_HOME;
    case 0x93: return KEY_CLR;
    case 0x85: return KEY_F1;
    case 0x89: return KEY_F2;
    case 0x86: return KEY_F3;
    case 0x8A: return KEY_F4;
    case 0x87: return KEY_F5;
    case 0x8B: return KEY_F6;
    case 0x88: return KEY_F7;
    case 0x8C: return KEY_F8;
    case 0x5B: return '[';
    case 0x5D: return ']';
    case 0x5C: return 0x9C;          // pound sign (CP437)
    case 0x5E: return '^';           // up arrow
    case 0x5F: return '_';           // left arrow
    case 0xA0: return ' ';           // shifted space
    case 0xA9: return '\\';          // shift + pound
    case 0xDB: return '{';           // shift + '+'
    case 0xDD: return '}';           // shift + '-'
    case 0xDE: return '~';           // shift + up arrow (pi)
    case 0xDC: return '|';           // C= + '-'
    }
    return KEY_NONE;
}

// The next key, without waiting.
byte Console::poll_key() {
    char p = kernal_getin();
    return p ? map_key((byte)p) : KEY_NONE;
}

// The next key; waits for one.
byte Console::get_key() {
    byte k;
    do { k = poll_key(); } while (k == KEY_NONE);
    return k;
}

// The line editor. 'pos' is the cursor's place in the text and 'off' the first
// character shown: the text can be longer than its window and then scrolls sideways.
// The whole window is printed again after every key, which is simple and fast enough.
byte Console::input(byte col, byte row, byte width, char* buf, byte maxlen, bool fresh) {
    // len: characters in the text, without the 0 at the end
    byte len = (byte)strlen(buf);
    if (len > maxlen) { len = maxlen; buf[len] = 0; }
    byte pos = len;
    byte off = 0;

    for (;;) {
        // keep cursor visible inside the window
        if (pos < off) off = pos;
        if (pos >= off + width) off = pos - width + 1;

        // The cursor is simply the character under it with ink and paper swapped. The next
        // print_field() draws over it, so it never has to be taken away.
        print_field(col, row, buf + off, width);
        invert_at(col + (pos - off), row);

        byte k = get_key();
        if (fresh && k >= 0x20 && k < 0x7F) { len = 0; pos = 0; off = 0; buf[0] = 0; }
        fresh = false;
        switch (k) {
        case KEY_ENTER: case KEY_STOP: case KEY_UP: case KEY_DOWN:
        case KEY_SHIFT_ENTER:
        case KEY_F1: case KEY_F2: case KEY_F3: case KEY_F4:
        case KEY_F5: case KEY_F6: case KEY_F7: case KEY_F8:
            // Done: show the start of the text without a cursor, and tell the caller which key it
            // was. What that key means (next field, search, cancel ...) is for the caller to
            // decide.
            print_field(col, row, buf, width);
            return k;
        case KEY_LEFT:  if (pos > 0) pos--; break;
        case KEY_RIGHT: if (pos < len) pos++; break;
        case KEY_HOME:  pos = 0; break;
        case KEY_CLR:   len = 0; pos = 0; buf[0] = 0; break;
        case KEY_BACKSPACE:
            if (pos > 0) {
                memmove(buf + pos - 1, buf + pos, len - pos + 1);
                pos--; len--;
            }
            break;
        case KEY_INSERT:
            if (len < maxlen) {
                memmove(buf + pos + 1, buf + pos, len - pos + 1);
                buf[pos] = ' ';
                len++;
            }
            break;
        // (memmove(), not memcpy(): the text is moved within itself, by one place. It includes the
        // 0 at the end, hence the + 1.)
        // Anything printable: ASCII, and accented CP437 characters from 0x98 up. The
        // codes 0x80-0x97 are our cursor and function keys.
        default:
            if (k >= 0x20 && k != 0x7F && !(k >= 0x80 && k < 0x98) && len < maxlen) {
                memmove(buf + pos + 1, buf + pos, len - pos + 1);
                buf[pos++] = (char)k;
                len++;
            }
            break;
        }
    }
}

} // namespace Soft80
