// forms.h - the screen: ?, @ SAY, @ GET and READ, menus. Part of ketch.cpp.

static const byte MAX_GETS = 24, MAX_PROMPTS = 16;
static const byte GET_FG = BLACK, GET_BG = LIGHT_GREY;
#pragma bss(low)
byte g_pic[MAX_GETS];                   // the cell with the PICTURE, or 0
byte g_base[MAX_GETS];                  // the LOCALs of its procedure
byte g_cell[MAX_GETS];                  // the cell of a LOCAL, or 0: a name
byte g_width[MAX_GETS];                 // characters shown: less than g_len with @S
byte g_name[MAX_GETS], g_row[MAX_GETS], g_col[MAX_GETS], g_type[MAX_GETS], g_len[MAX_GETS], g_dec[MAX_GETS];
word g_valid[MAX_GETS];                 // offset of the VALID expression, or 0
byte get_depth;                         // the number of calls while the LOCALs of the GETs are there
byte get_n;
byte get_now;                           // the GET whose RANGE and VALID are being calculated
#pragma bss(hole3)
char p_first[MAX_PROMPTS];             // (and where they are: in the colour memory)
#pragma bss(low)
byte prompts;
byte last_key;
bool get_changed;                       // UPDATED(): was something typed in this READ
#pragma bss(tape)
bool e_changed;                         // ... in this field
byte e_at;                              // where the cursor was in the field, when a key of SET KEY was pressed
byte kb_n, kb_at;                       // how many keys KEYBOARD pressed, and how many were read
#pragma bss(bss)

// THE COLOUR MEMORY. A picture doesn't use $D800-$DBE7, but it is there: 4 bits in each byte. So 256 bytes of ours:
//     0-79  the keys that KEYBOARD pressed       80-151  SET KEY: 24 times a key and where its p-code is
//     152-181  SET RELATION: see tables.h     182-229  the PROMPTs: 16 rows, 16 columns, 16 lengths
#define COLOURS ((volatile byte*)0xd800)
static const byte KEYS_MAX = 80, HOT_AT = 80, HOT_END = 80 + 3 * 24;
__noinline static byte nibbles(byte i) { return (COLOURS[i] & 15) | (COLOURS[256 + i] << 4); }
__noinline static void set_nibbles(byte i, byte b) { COLOURS[i] = b; COLOURS[256 + i] = b >> 4; }
// (In assembler: of "nibbles(i) | nibbles(i + 1) << 8" Oscar64 lost the first half)
__noinline static word nib_word(byte i) {
    return __asm {
        ldx i
        lda $d901, x
        asl
        asl
        asl
        asl
        sta accu + 1
        lda $d801, x
        and #15
        ora accu + 1
        sta accu + 1
        lda $d900, x
        asl
        asl
        asl
        asl
        sta accu
        lda $d800, x
        and #15
        ora accu
        sta accu
    };
}
__noinline static void set_nib_word(byte i, word w) { set_nibbles(i, w); set_nibbles(i + 1, w >> 8); }

// The keys have the numbers that INKEY() and LASTKEY() give in Clipper: RUN/STOP is Esc, CLR is End, SHIFT RETURN Ctrl-W.
// F2 is -1 there: here 255, and so on. (Not those of lib/soft80)
enum { K_NONE = 0, K_HOME = 1, K_RIGHT = 4, K_UP = 5, K_CLR = 6, K_DEL = 8, K_ENTER = 13, K_LEFT = 19, K_INSERT = 22, K_DONE = 23,
       K_DOWN = 24, K_STOP = 27, K_F1 = 28, K_F8 = 249 };
// What the KERNAL gives (PETSCII), and what it is. Not here: letters, and what is the same as in ASCII
static const byte key_pairs[] = {
    0x03, K_STOP, 0x0d, K_ENTER, 0x8d, K_DONE, 0x14, K_DEL, 0x94, K_INSERT, 0x11, K_DOWN, 0x91, K_UP, 0x1d, K_RIGHT, 0x9d, K_LEFT,
    0x13, K_HOME, 0x93, K_CLR, 0x85, K_F1, 0x89, 255, 0x86, 254, 0x8a, 253, 0x87, 252, 0x8b, 251, 0x88, 250, 0x8c, K_F8,
    0x5c, 0x9c, 0xa0, ' ', 0xa9, 0x5c, 0xdb, '{', 0xdd, '}', 0xde, '~', 0xdc, '|'       // pound, shift + blank, pound, +, -, arrow; C= + -
};

// The next key: from KEYBOARD, or from the user. K_NONE: there is none
__noinline static byte next_key() {
    if (kb_at != kb_n) return nibbles(kb_at++);
    byte p = __asm {
        jsr $ffe4
        sta accu
        lda #0
        sta accu + 1
    };
    for (byte i = 0; i < sizeof(key_pairs); i += 2) if (key_pairs[i] == p) return key_pairs[i + 1];
    if (p >= 0xc1 && p <= 0xda) return p - 0x80;        // the letters: capitals, twice
    if (p >= 0x61 && p <= 0x7a) return p - 0x20;
    if (p >= 0x41 && p <= 0x5a) return p + 0x20;
    return p >= 0x20 && p < 0x60 ? p : K_NONE;
}
__noinline static byte wait_key() {
    do last_key = next_key(); while (last_key == K_NONE);
    return last_key;
}

// KEYBOARD: the text in cell x is typed. What was typed before is forgotten
static void keyboard(byte x) {
    if (vT[x] != 'C') { error(ERR_TYPE); return; }
    const char* s = text_of(x);
    kb_at = 0;
    kb_n = vD[x] < KEYS_MAX ? vD[x] : KEYS_MAX;
    for (byte i = 0; i < kb_n; i++) set_nibbles(i, s[i]);
    *(volatile byte*)0xc6 = 0;
}

// The place of key k (as in Clipper) in the list of SET KEY; 0: it isn't there
static byte find_hot(byte k) {
    for (byte i = HOT_AT; i < HOT_END; i += 3) if (nibbles(i) == k) return i;
    return 0;
}
// SET KEY: key number x TO the p-code whose offset is next; 0: no longer
static void set_key(byte x) {
    byte k = int_of(x), i = find_hot(k);
    if (!i) i = find_hot(0);
    if (!i) error(ERR_GETS);
    if (stopped) return;
    word to = *(const word*)ip;
    set_nibbles(i, to ? k : 0);
    set_nib_word(i + 1, to);
}
void vm_call_at(word offset);
// Is the last key one of SET KEY? Then call its procedure
__noinline static bool hot_key() {
    byte i = last_key ? find_hot(last_key) : 0;
    if (!i) return false;
    vm_call_at(nib_word(i + 1));
    if (!stopped) sp--;
    return true;
}

// READVAR(): the name of the GET that is being filled in
static void read_var(byte x) {
    byte s = get_n ? g_name[get_now] : 255, n = 0;
    if (s != 255) {
        word p = names_at;
        do { p += n + 1; n = far(p); } while (s--);
        for (byte i = 0; i < n; i++) wanted[i] = far(++p);
    }
    result_text(x, wanted, n);
}

// n characters at the cursor, which moves on
static void out_text(const char* s, byte n) {
#ifdef TEXT_ONLY
    for (byte i = 0; i < n; i++) put_out(s[i]);
#else
    if (route != TO_SCREEN) { for (byte i = 0; i < n; i++) put_out(s[i]); return; }
    byte x = Console::wherex(), y = Console::wherey();
    if (x + n < 80) {
        Console::print_at(x, y, s, n);
        if (use_colours && n) Console::colour_rect(x, y, n, 1, colours);
        Console::gotoxy(x + n, y);
    } else {
        for (byte i = 0; i < n; i++) Console::putc(s[i]);
    }
#endif
}

// ? and SAY: show the value in cell x
static void show(byte x) {
    byte t = vT[x];
    if (t == 'C') {
        out_text(text_of(x), vD[x]);
    } else if (t == 'N') {
        byte dec = show_of(x);
        byte n = format(x, dec), w = width_of(dec);
        if (w < n) w = n;
        for (byte i = w; i; ) num[--i] = n ? num[--n] : ' ';        // to the right, with blanks in front
        out_text(num, w);
    } else if (t == 'L') {
        out_text(v0[x] ? ".T." : ".F.", 3);
    } else if (t == 'D') {
        char ymd[9], out[11];
        ymd_text(x, ymd);
        Dbf::format_date(ymd, out);
        byte n = 0;
        while (out[n]) n++;
        out_text(out, n);
        while (n++ < 10) put_out(' ');
    } else {
        error(ERR_TYPE);
    }
}

// A screen position from cell x: 0 to max - 1
static byte place(byte x, byte max) {
    int v = int_of(x);
    if (v < 0 || v >= max) { error(ERR_PLACE); return 0; }
    return v;
}

// The value of variable or field s, on the stack
static void push_value(byte s) {
    byte f = field_of(s);
    if (f != 255) {
        field_value(f, sp);
    } else {
        byte c = bind[s];
        if (!c) { error(ERR_NOVAR); return; }
        copy_cell(sp, c);
    }
    sp++;
}

// The value of the variable or field of GET i, on the stack
static void push_get(byte i) {
    byte c = g_cell[i];
    if (!c) { push_value(g_name[i]); return; }
    copy_cell(sp, c);
    sp++;
}

// The value of a GET as text in line[], filled with blanks to its length. typing: as it is typed, so a
// number without its picture and from the left
static void get_line(byte i, bool typing) {
    push_get(i);
    if (stopped) return;
    byte x = sp - 1, n = 0, len = g_len[i];
    if (vT[x] != g_type[i]) { error(ERR_TYPE); return; }
    if (g_pic[i] && (vT[x] == 'C' || !typing)) {
        copy_cell(sp, g_pic[i]);
        sp++;
        pic_whole = true;
        transform(x, x + 1);
        pic_whole = false;
        sp--;
        if (stopped) return;
    }
    switch (vT[x]) {
    case 'C': {
        const char* s = text_of(x);
        n = vD[x];
        if (n > len) n = len;
        for (byte k = 0; k < n; k++) line[k] = s[k];
        break;
    }
    case 'N': {
        n = format(x, g_dec[i]);
        if (n > len) n = len;
        byte at = typing ? 0 : len - n;                 // shown: to the right
        for (byte k = 0; k < at; k++) line[k] = ' ';
        for (byte k = 0; k < n; k++) line[at + k] = num[k];
        n += at;
        break;
    }
    case 'D': {
        char ymd[9];
        ymd_text(x, ymd);
        Dbf::format_date(ymd, line);
        n = line[0] == ' ' ? 0 : 10;
        break;
    }
    case 'L':
        line[0] = v0[x] ? 'Y' : 'N';
        n = 1;
        break;
    }
    while (n < len) line[n++] = ' ';
    line[len] = 0;
    sp--;
}

static void draw_get(byte i) {
    get_line(i, false);
    if (!stopped) Console::print_field(g_col[i], g_row[i], line, g_width[i]);
}

// @ ... GET: at the cursor. how: 1: there is a picture on the stack, 2: s is a LOCAL, 4: VALID uses LOCALs
static void add_get(byte s, word valid, byte how) {
    bool pic = (how & 1) != 0;
    if (get_n == MAX_GETS) { error(ERR_GETS); return; }
    byte i = get_n;
    pic_scroll = pic_n = g_pic[i] = 0;
    if (pic) {
        sp--;
        if (vtop == ptop) { error(ERR_CELLS); return; }
        ptop--;                                         // it must stay until READ ends
        copy_cell(ptop, sp);
        g_pic[i] = ptop;
    }
    g_name[i] = s;
    if (how & 8) g_cell[i] = how & 2 ? *bind_of(s) : v0[--sp];       // (both: GET M->x)
    else g_cell[i] = how & 2 ? local(s) : 0;
    g_base[i] = fbase;
    push_get(i);
    if (stopped) return;
    if (pic) parse_picture(ptop);
    byte x = --sp, len = 1, dec = 0, t = vT[x];
    byte f = g_cell[i] ? 255 : field_of(s);
    if (t == 'C') len = vD[x];
    else if (t == 'D') len = 10;
    else if (t == 'N') { dec = show_of(x); len = width_of(dec); }
    else if (t != 'L') { error(ERR_TYPE); return; }
    if (t == 'N' && f != 255) { len = Dbf::fields[f].length; dec = Dbf::fields[f].decimals; }
    if (pic_n && (t == 'C' || t == 'N')) {
        len = pic_n;
        dec = pic_decimals();
    }
    byte width = pic_scroll && pic_scroll < len ? pic_scroll : len;
    g_col[i] = Console::wherex();
    g_row[i] = Console::wherey();
    if (!len || len > 80 || g_col[i] + width > 80) { error(ERR_PLACE); return; }
    g_type[i] = t;
    g_len[i] = len;
    g_width[i] = width;
    g_dec[i] = dec;
    g_valid[i] = valid;
    get_n++;
    // The name of a LOCAL, for READVAR(). (Not with ? : in one line: Oscar64 left the condition out)
    if ((how & 10) == 2) g_name[i] = 255;
    if (how & 16) { g_name[i] = *ip; ip++; }
    if (how > 1 && calls > get_depth) get_depth = calls;
    Console::colour_rect(g_col[i], g_row[i], width, 1, get_colours);
    draw_get(i);
}

// No GETs any more: the cells of their pictures are free again
static void end_gets() {
    while (get_n) {
        byte c = g_pic[--get_n];
        if (!c) continue;
        if (c == ptop) ptop++; else vT[c] = 'U';        // (a PUBLIC was made after it)
    }
    get_depth = 0;
}

// ---- The line editor ------------------------------------------------------------------
// It works on line[], as in Summer '87: typing overwrites, from the start of the field. The fixed
// characters of a template are jumped over.

#pragma bss(low)
static byte e_len;
static bool e_template;
#pragma bss(bss)
static bool e_place(byte pos) { return !e_template || is_place(pic_t[pos]); }

static void e_blank() {
    for (byte k = 0; k < e_len; k++) if (e_place(k)) line[k] = ' ';
}
// The next place to the right (or left) of pos; pos itself if there is none
static byte e_step(byte pos, bool right) {
    byte p = pos;
    for (;;) {
        if (right) { if (++p >= e_len) return pos; } else { if (!p) return pos; p--; }
        if (e_place(p)) return p;
    }
}

static byte edit(byte i) {
    byte t = g_type[i], width = g_width[i];
    e_len = g_len[i];
    e_template = t == 'C' && pic_n;
    byte first = e_place(0) ? 0 : e_step(0, true), pos = e_at ? e_at : first, off = 0;
    // fresh: the first character typed replaces everything. past: the last place was just typed
    bool fresh = !e_at && (t == 'N' || t == 'D' || (pic_flags & P_K)), past = false;
    e_changed = false;
    for (;;) {
        if (pos < off) off = pos;
        if (pos >= off + width) off = pos - width + 1;
        Console::print_field(g_col[i], g_row[i], line + off, width);
        if (!no_cursor) Console::invert_at(g_col[i] + (pos - off), g_row[i]);
        byte k = wait_key();
        e_at = pos;
        if (k == K_ENTER || k == K_STOP || k == K_DONE || k == K_UP || k == K_DOWN || k == K_F1 || k >= K_F8 || find_hot(k))
            return k;
        bool was_past = past;
        past = false;
        if (k == K_LEFT) pos = e_step(pos, false);
        else if (k == K_RIGHT) pos = e_step(pos, true);
        else if (k == K_HOME) pos = first;
        else if (k == K_CLR) { e_blank(); pos = first; e_changed = true; }
        else if (k == K_DEL) {
            byte p = was_past ? pos : e_step(pos, false);
            if (p != pos || was_past) {
                if (e_template) line[p] = ' ';
                else {
                    for (byte j = p; j + 1 < e_len; j++) line[j] = line[j + 1];
                    line[e_len - 1] = ' ';
                }
                pos = p;
                e_changed = true;
            }
        } else if (k == K_INSERT) {
            if (!e_template) {
                for (byte j = e_len - 1; j > pos; j--) line[j] = line[j - 1];
                line[pos] = ' ';
            }
        } else if (k >= 0x20 && k != 0x7f && !was_past) {
            if (fresh) pos = first;
            char c = accept(k, e_template ? pic_t[pos] : t == 'N' ? '#' : t == 'L' ? 'L' : 'X');
            if (c) {
                if (fresh) e_blank();
                line[pos] = c;
                e_changed = true;
                byte p = e_step(pos, true);
                past = p == pos;
                pos = p;
            }
        } else past = was_past;
        fresh = false;
    }
}

// Cell x is the new value of GET i
static void store_get(byte i, byte x) {
    byte c = g_cell[i], s = g_name[i];
    byte f = c ? 255 : field_of(s);
    if (f != 255) { replace(f, x); return; }
    copy_cell(c ? c : bind[s], x);
}

// What was typed, in line[], becomes the value of the GET. False: not a good value
static bool take_line(byte i) {
    byte n = g_len[i], x = sp;
    while (n && line[n - 1] == ' ') n--;
    switch (g_type[i]) {
    case 'C': {
        // As long as it was; what the template doesn't show stays as it is
        push_get(i);
        if (stopped) return true;
        byte len = vD[x], j = 0;
        char* to = new_text(len);
        if (stopped) return true;
        if (g_pic[i]) parse_picture(g_pic[i]);          // (its text can have moved)
        const char* old = text_of(x);
        for (byte k = 0; k < len; k++) {
            // with @R the fixed characters are only on the screen
            if (pic_flags & P_R) while (j < pic_n && !is_place(pic_t[j])) j++;
            if (j < g_len[i]) to[k] = line[j]; else to[k] = old[k];
            j++;
        }
        set_text(x, to);
        sp--;
        break;
    }
    case 'N': {
        if (!parse_number(line, n, x)) return false;
        byte dec = g_dec[i], have = dec_of(x);
        if (have > dec) cell_drop(x, have - dec, 5);
        else if (cell_up(x, dec - have)) return false;
        vD[x] = (dec << 4) | dec;
        if (format(x, dec) > g_len[i]) return false;
        break;
    }
    case 'D': {
        char ymd[9];
        if (!n) { vT[x] = 'D'; set(x, 0); break; }
        if (!Dbf::parse_date(line, n, ymd)) return false;
        parse_ymd(ymd, x);
        break;
    }
    case 'L': {
        char c = line[0] & 0xdf;
        if (c != 'Y' && c != 'T' && c != 'N' && c != 'F') return false;
        set_logical(x, c == 'Y' || c == 'T');
        break;
    }
    }
    sp++;
    store_get(i, x);
    sp--;
    return true;
}

void vm_call_at(word offset);

// The user must see the message on line 0: wait for a key, and clear it
static void answer() {
    wait_key();
    Console::clear_rect(40, 0, 40, 1);
}

// RANGE: is cell x in lo ... hi (the two cells after it)? .T. instead of one: no limit on that side
static void range(byte x) {
    bool good = true;
    for (byte i = 0; i < 2; i++) {
        byte limit = x + 1 + i;
        if (vT[limit] == 'L') continue;
        copy_cell(sp, x);
        copy_cell(sp + 1, limit);
        rx = sp; ry = sp + 1;
        compare(i ? OP_LE : OP_GE);
        if (stopped) return;
        if (!v0[sp]) good = false;
    }
    if (!good) {
        route = TO_SCREEN;
        Console::gotoxy(40, 0);
        print("Range:");
        for (byte i = 1; i < 3; i++) {
            if (i == 2) print(" to");
            put(' ');
            if (vT[x + i] == 'N') { byte n = format(x + i, show_of(x + i)); out_text(num, n); }
            else if (vT[x + i] != 'L') show(x + i);
        }
        answer();
    }
    set_logical(x, good);
}

// READ. RETURN and down: next field; up: the one before; SHIFT RETURN: done; RUN/STOP: leave
// without the change in this field. After the last field READ ends.
static void read_gets() {
    byte i = 0;
    get_changed = false;
    e_at = 0;
    while (i < get_n && !stopped) {
        get_now = i;
        get_line(i, true);
        if (stopped) break;
        pic_flags = pic_n = 0;
        if (g_pic[i]) parse_picture(g_pic[i]);
        byte k = edit(i);
        byte at = e_at;
        bool hot = find_hot(last_key) != 0;
        e_at = 0;
        if (k == K_STOP && !hot) { draw_get(i); break; }
        if (!take_line(i) && !hot) {
            Console::gotoxy(60, 0);
            print("Not a valid value");
            answer();
            continue;
        }
        if (stopped) break;
        if (e_changed) get_changed = true;
        if (hot) {                              // SET KEY: its procedure sees what was typed, and can change it
            hot_key();
            if (i >= get_n || stopped) break;
            e_at = at;
            draw_get(i);
            continue;
        }
        draw_get(i);
        if (g_valid[i]) {
            byte own = fbase;
            fbase = g_base[i];
            vm_call_at(g_valid[i]);
            fbase = own;
            if (stopped) break;
            byte x = --sp;
            if (vT[x] != 'L') { error(ERR_TYPE); break; }
            bool good = v0[x] != 0;
            draw_get(i);                                // (VALID may have changed it)
            if (!good) continue;
        }
        if (k == K_DONE) break;
        if (k == K_UP) { if (i) i--; } else i++;
    }
    end_gets();
}

static const byte P_ROW = 182, P_COL = 198, P_LEN = 214;
// @ ... PROMPT: at the cursor
static void add_prompt(byte x) {
    if (vT[x] != 'C') { error(ERR_TYPE); return; }
    if (prompts == MAX_PROMPTS) { error(ERR_GETS); return; }
    byte i = prompts++;
    set_nibbles(P_ROW + i, Console::wherey());
    set_nibbles(P_COL + i, Console::wherex());
    const char* p = text_of(x);
    byte n = vD[x];
    set_nibbles(P_LEN + i, n);
    p_first[i] = n ? p[*p == '('] | 0x20 : 0;           // the C of Customers, or of (C)ustomers
    out_text(p, n);
}

__noinline static void turn_prompt(byte i) { Console::invert_at(nibbles(P_COL + i), nibbles(P_ROW + i), nibbles(P_LEN + i)); }

// MENU TO: 1 for the first choice, 0 for RUN/STOP, on the stack instead of the number to begin at
static void menu() {
    byte i = 0, c = sp - 1;
    if (vT[c] == 'N' && !vD[c] && v0[c] && v0[c] <= prompts) i = v0[c] - 1;
    byte result = 0;
    if (prompts) for (;;) {
        turn_prompt(i);
        byte k = wait_key();
        turn_prompt(i);
        if (hot_key()) { if (stopped || !prompts) break; continue; }
        if (k == K_ENTER) { result = i + 1; break; }
        if (k == K_STOP) break;
        if (k == K_DOWN || k == K_RIGHT) { if (++i == prompts) i = 0; }
        else if (k == K_UP || k == K_LEFT) { if (i) i--; else i = prompts - 1; }
        else {                                          // a first letter or a figure chooses at once
            for (byte j = 0; j < prompts; j++)
                if (p_first[j] == k) { result = j + 1; break; }
            if (result) break;
        }
    }
    prompts = 0;
    set_int(c, result);
}

// INKEY(): the next key, or 0. wait: jiffies to wait for one, 0: for ever
static byte inkey(bool waits, word jiffies) {
    byte t = *(volatile byte*)0xa2;
    for (;;) {
        byte k = next_key();
        if (k) { last_key = k; return k; }
        if (!waits) return 0;
        if (jiffies && *(volatile byte*)0xa2 != t) {
            t = *(volatile byte*)0xa2;
            if (!--jiffies) return 0;
        }
    }
}

// Two corners from the stack for @ ... TO and @ ... CLEAR TO: line[0-3] = r1, c1, r2, c2
static bool corners() {
    sp -= 4;
    byte x = sp;
    line[0] = place(x, 25);
    line[1] = place(x + 1, 80);
    line[2] = place(x + 2, 25);
    line[3] = place(x + 3, 80);
    if (!stopped && (line[2] < line[0] || line[3] < line[1])) error(ERR_PLACE);
    return !stopped;
}

// The message of an error, in line[]
__noinline static const char* error_text(byte e) {
    // (0 in front: the drive has done something else since then, such as 01, FILES SCRATCHED)
    if (e == ERR_DISK && tab.last_status()[0] > '0') return tab.last_status();
    word p = (word)messages;
    while (e) if (!ram_byte(p++)) e--;
    do line[e] = ram_byte(p++); while (line[e++]);
    return line;
}
