// ketch.cpp - the runtime of C64 Ketch: runs the p-code that compiler/ketch.py makes.
// docs/PCODE.md describes the p-code.
//
// HOW IT WORKS. run() takes one instruction after another. All values are in "cells": 256 of them,
// each spread over six arrays (type, D, and four bytes), because the 6502 reaches array[x] at a
// fixed address much faster than a structure through a pointer. Cells 0 to 47 are the value stack,
// the others variables.
//
// run() has no variables of its own: everything is global. That way it can call itself, which
// VALID and SET KEY will need (vm_call()).
//
// MEMORY:  this program | the p-code | texts, up to TEXT_END | cells, table, stack | colours
//
// Numbers are exact decimals: a long and the number of decimals. No floating point.
#include <string.h>
#include <c64/types.h>
#define SOFT80_CUSTOM_BUILD
#define SOFT80_FONT_ADDR 0xDC00
#pragma section(soft80_icode, 0)
#define SOFT80_INIT_SECTION
#include <soft80/soft80.h>
#pragma compile("soft80_build.cpp")
#include <dbf/dbf.h>
#include <c64/memmap.h>
#include <c64/kernalio.h>
#include <c64/vic.h>
using namespace Soft80;

#define VERSION   20
#define TEXT_END  0xbd00        // texts end here, the areas below begin

// The program; ketch.py puts the p-code and the font behind it. (Everything that isn't used by a
// Ketch program, such as creating tables, is left out by the linker.)
#pragma region(main, 0x0880, 0x9650, , , {code, data})
// THE SLOT. Ten parts of the runtime take turns here: KETCH.OPEN opens tables, KETCH.INDEX makes small indexes and
// writes new files, KETCH.PRINT prints, KETCH.SAVE saves both, KETCH.BIG makes indexes that stay on the disk, and KETCH.MERGE puts changes in
// them; KETCH.FILES makes and erases tables, KETCH.COPY copies records; KETCH.GAME draws, and has sprites, joystick and sound; KETCH.EXTRA is for Clipper programs, KETCH.TEXT for text files. The first is in the program file already; else use_part() loads them.
// Each begins with a stamp, the time of the build, which must be the same everywhere.
#define SLOT_START 0x9650
#define SLOT_END   0xa2d0
#pragma overlay(ketchopen, 1)
#pragma section(p1stamp, 0)
#pragma section(p1code, 0)
#pragma section(p1data, 0)
#pragma region(part1, 0x9650, 0xa2d0, , 1, {p1stamp, p1code, p1data, soft80_icode, dbf_scode, dbf_sdata})
#pragma overlay(ketchsave, 2)
#pragma section(p2stamp, 0)
#pragma section(p2code, 0)
#pragma section(p2data, 0)
#pragma region(part2, 0x9650, 0xa2d0, , 2, {p2stamp, p2code, p2data, dbf_fcode, dbf_fdata})
#pragma overlay(ketchbig, 3)
#pragma section(p3stamp, 0)
#pragma section(p3code, 0)
#pragma section(p3data, 0)
#pragma region(part3, 0x9650, 0xa2d0, , 3, {p3stamp, p3code, p3data, dbf_bcode, dbf_bdata})
#pragma overlay(ketchindex, 5)
#pragma section(p4stamp, 0)
#pragma section(p4code, 0)
#pragma section(p4data, 0)
#pragma region(part4, 0x9650, 0xa2d0, , 5, {p4stamp, p4code, p4data, dbf_wcode, dbf_wdata})
#pragma overlay(ketchmerge, 6)
#pragma section(p5stamp, 0)
#pragma section(p5code, 0)
#pragma section(p5data, 0)
#pragma region(part5, 0x9650, 0xa2d0, , 6, {p5stamp, p5code, p5data, dbf_mcode, dbf_mdata})
#pragma overlay(ketchprint, 7)
#pragma section(p6stamp, 0)
#pragma section(p6code, 0)
#pragma section(p6data, 0)
#pragma region(part6, 0x9650, 0xa2d0, , 7, {p6stamp, p6code, p6data, dbf_pcode})
#pragma overlay(ketchfiles, 8)
#pragma section(p7stamp, 0)
#pragma section(p7code, 0)
#pragma section(p7data, 0)
#pragma region(part7, 0x9650, 0xa2d0, , 8, {p7stamp, p7code, p7data, dbf_ccode, dbf_cdata})
#pragma overlay(ketchcopy, 9)
#pragma section(p8stamp, 0)
#pragma section(p8code, 0)
#pragma section(p8data, 0)
#pragma region(part8, 0x9650, 0xa2d0, , 9, {p8stamp, p8code, p8data, dbf_acode, dbf_adata})
#pragma overlay(ketchgame, 11)
#pragma section(p9stamp, 0)
#pragma section(p9code, 0)
#pragma section(p9data, 0)
#pragma region(part9, 0x9650, 0xa2d0, , 11, {p9stamp, p9code, p9data})
#pragma overlay(ketchextra, 12)
#pragma section(p10stamp, 0)
#pragma section(p10code, 0)
#pragma section(p10data, 0)
#pragma region(part10, 0x9650, 0xa2d0, , 12, {p10stamp, p10code, p10data})
#pragma overlay(ketchtext, 13)
#pragma section(p11stamp, 0)
#pragma section(p11code, 0)
#pragma section(p11data, 0)
#pragma region(part11, 0x9650, 0xa2d0, , 13, {p11stamp, p11code, p11data})
// Not in the program: see all_functions()
#pragma overlay(ketchghost, 10)
#pragma section(ghost, 0)
#pragma region(ghosts, 0xa300, 0xbd00, , 10, {ghost})
// $0400-$07FF: the C64's text screen, which nobody sees
#pragma section(low, 0, , , bss)
#pragma region(low, 0x0400, 0x07f7, , , {low})
// The settings have a fixed place, for compiler/library/_color.prg, which POKEs them
#pragma section(sets, 0, , , bss)
#pragma region(sets, 0x07f7, 0x0800, , , {sets})
#pragma section(tape, 0, , , bss)
#pragma region(tape, 0x0334, 0x0400, , , {tape})
#pragma section(cells, 0, , , bss)
// Small holes: BASIC's input line, what the KERNAL leaves free below its vectors, and the end of the screen with the colours
#pragma section(hole1, 0, , , bss)
#pragma region(hole1, 0x0200, 0x0259, , , {hole1})
#pragma section(hole2, 0, , , bss)
#pragma region(hole2, 0x02a7, 0x0300, , , {hole2})
#pragma section(hole3, 0, , , bss)
#pragma region(hole3, 0xcfe8, 0xcff8, , , {hole3})
#pragma region(cells, 0xbd00, 0xc400, , , {cells})
#pragma region(state, 0xc400, 0xc530, , , {dbf_state})
#pragma region(vars, 0xc530, 0xcc00, , , {bss, heap, stack})
// $CC00 colours, $D000-$DBFF code under the I/O chips (see IN_RAM), and the line table and names if there is room;
// $DC00 font, $E000 picture
#pragma overlay(ketchram, 4)
#pragma section(ram_code, 0)
#pragma section(ram_data, 0)
extern void RamDataEnd;
#pragma section(ram_end, 0, RamDataEnd)
#pragma region(ram, 0xd000, 0xdc00, , 4, {ram_code, ram_data, dbf_rcode, ram_end})

// CODE UNDER THE I/O CHIPS. There is RAM at $D000 too. Code there can only run while the chips and the ROMs are switched
// off, so it can't use the KERNAL, the disk or the screen, and must not call anything that does: no error(), no
// new_text(). (tools/checkcalls.py looks for that.) Everything there has a name with a _ at the end, and a function
// of the same name without it to call it.
#define IN_RAM(call) { char old = mmap_set(MMAP_RAM); call; mmap_set(old); }
#pragma heapsize(0)
#pragma stacksize(624)

// ---- The cells ---------------------------------------------------------------------
#pragma bss(cells)
byte vT[256], vD[256], v0[256], v1[256], v2[256], v3[256];
byte bind[256];                 // name -> cell, 0: there is no such variable
#pragma bss(bss)

static const byte TODAY = 47;           // DATE(): the last cell of the stack, which never comes that far. RUN doesn't clear cells
static const byte STACK_CELLS = 48;
static const byte NONE = 255;           // no cell

// Zero page: what every instruction uses, and what is used in many places (each time it saves a byte).
// $27-$42 is BASIC's, and Oscar64 leaves it alone
#pragma region(zeropage, 0x27, 0x43, , , {zeropage})
__zeropage const byte* ip;              // next instruction
__zeropage byte sp;                     // first free cell of the stack
__zeropage byte rx, ry;                 // the cells an operation works on
__zeropage byte op;                     // the instruction that runs now
__zeropage word vec;                    // where its machine code is

#include "area.h"

#define pcode ((byte*)SLOT_END)          // the p-code in the program: header, and what stays in memory. It is right behind the slot (pack.py)
__zeropage const byte* base;                       // where offset 0 would be of the p-code that runs now: see go_far()
#pragma bss(low)
__zeropage byte vtop, ptop;                        // private cells go up from vtop, public ones down from ptop
#pragma bss(bss)
#pragma bss(hole1)
byte device;                            // the drive the program came from
#pragma bss(bss)
__zeropage bool stopped;                           // QUIT, or an error

// Names that a procedure has hidden, to be put back when it returns
#pragma bss(low)
byte saves;
static const byte MAX_SAVES = 128;
byte save_name[MAX_SAVES], save_cell[MAX_SAVES];
#pragma bss(bss)
// Calls that are still going on
static const byte MAX_CALLS = 32;
#pragma bss(tape)
byte f_lo[MAX_CALLS], f_hi[MAX_CALLS], f_saves[MAX_CALLS];
#pragma bss(low)
byte f_vtop[MAX_CALLS];
#pragma bss(bss)
#pragma bss(hole1)
byte f_args[MAX_CALLS], f_nargs[MAX_CALLS];
#pragma bss(hole2)
byte f_kind[MAX_CALLS];                 // 1: wants a result, 2: called by vm_call()
byte f_base[MAX_CALLS];                 // fbase of the caller
#pragma bss(low)
__zeropage byte fbase;                             // the first cell of the LOCALs of the running procedure
byte calls;

// Texts, one after another: a length, a byte for collect(), the characters
__zeropage char* text_start;
__zeropage char* text_top;
__zeropage char* text_end;                         // TEXT_END, or lower while there is an index

// SOURCE FILES ON THE DISK. `DO name` can call name.prg, which is a file NAME.KP on the disk. It is loaded
// when it is called, and stays as long as there is room:
//     p-code that stays | loaded files, one after another | text_start ... texts ... text_top | free
// Offsets in the p-code count through all files, so an offset tells the file. Loaded code can move or go
// away at every new_text(): keep offsets, not addresses. Only cells can have the address of a text in it.
static const byte MAX_FILES = 100;
#pragma bss(tape)
byte p_lo[MAX_FILES];                   // where a file is. When p_hi is 0: 1 if it was in memory before
#pragma bss(low)
byte p_hi[MAX_FILES];                   // 0: not in memory
byte f_part[MAX_CALLS];                 // for the calls that are still going on: the file of the caller
byte part;                              // the file that runs now, 0: p-code that stays
struct SourceFile { word start, name; };         // the offset where its code begins; where its name is (see far())
byte files_n, files_stay;               // how many files, and how many of those stay in memory
const SourceFile* source_files;         // (one more than there are: where the last one ends)
#pragma bss(bss)
__noinline word start_of(byte k) { return source_files[k].start; }
__noinline word size_of(byte k) { return start_of(k + 1) - start_of(k); }


enum { ERR_TYPE = 1, ERR_NOVAR, ERR_BIG, ERR_ZERO, ERR_LONG, ERR_MEMORY, ERR_CELLS, ERR_CALLS, ERR_ARGS, ERR_CODE, ERR_DISK, ERR_FILE_NAME, ERR_NO_TABLE, ERR_PLACE, ERR_GETS, ERR_NOFIELD, ERR_INDEX_KEY, ERR_NO_INDEX, ERR_PART, ERR_LOCATE, ERR_AREAS, ERR_ALIAS, ERR_PRINTER, ERR_ELEMENT, ERR_OPEN, ERR_BREAK };
#pragma data(ram_data)
static const char messages[] =              // in the order of ERR_...
    "\0"
    "wrong type\0"
    "no such variable\0"
    "number too big\0"
    "division by zero\0"
    "text longer than 255\0"
    "out of memory\0"
    "too many variables\0"
    "too many calls\0"
    "wrong arguments\0"
    "bad p-code\0"
    "is the disk full?\0"          // (if the drive itself says nothing useful)
    "bad file name\0"
    "no table is open\0"
    "not on the screen\0"
    "too many GETs, PROMPTs or keys\0"
    "no such field\0"
    "not a key for an index\0"
    "no index is open\0"
    "A file of the program (KETCH.*, *.KP or *.KR) is missing or too old\0"
    "CONTINUE without LOCATE\0"
    "SELECT: at most 6 tables\0"
    "no table with this alias is open\0"
    "no printer\0"
    "no such element\0"
    "file is open\0"
    "BREAK without BEGIN SEQUENCE\0"
    ;
#pragma data(data)

// ---- Output ------------------------------------------------------------------------

// Where the output goes: SET sets out_set, and ?, @ ... SAY and the like set route from it
enum { OUT_QUIET = 1, OUT_PRINT = 2, OUT_DEVICE = 4 };      // SET CONSOLE OFF, PRINT ON, DEVICE TO PRINT
enum { TO_SCREEN = 1, TO_PRINTER = 2 };
#pragma bss(low)
byte out_set, route;
// SET: 0 SOFTSEEK, 1 DELETED, 2 EXACT, 3 (DATE is Dbf::date_order), 4 CURSOR OFF. SET COLOR: 5 the colours of all text (foreground * 16 + background),
// 6 those of a GET, 8 the border, 7 is then 1: only if this isn't 0 a SAY sets colours, so without SET COLOR nothing takes longer
#pragma bss(sets)
byte settings[9];
#pragma bss(low)
#define soft_seek    settings[0]
#define hide_deleted settings[1]
#define exact_on     settings[2]
#define no_cursor    settings[4]
#define colours      settings[5]
#define get_colours  settings[6]
#define use_colours  settings[7]

// The line that is being printed stands in the RAM under the KERNAL, behind the picture (see printer.h)
#define PR_LINE ((volatile char*)0xff40)
static const byte PR_MAX = 160;
byte pr_row, pr_col;                    // PROW() and PCOL()
byte pr_len;                            // characters in the line
byte pr_dev;                            // 4 or 5, 0: a file, with its name at $FFE0
bool pr_open;
bool pr_lead;                           // ISPRINTER() has sent the first blank of the next line already
byte pr_down;                           // 1: the paper is a line further than pr_row
#pragma bss(bss)
// (what print_part() does: from 128 on, because below that are SET and the numbers of functions)
enum { PR_NEXT = 128, PR_AT, PR_EJECT, PR_FILE, PR_LPT1, PR_LPT2, PR_END };
void print_part(byte what, byte x);

__noinline void to_printer(char c) {
    if (c == 13) { print_part(PR_NEXT, 0); return; }
    if (pr_col >= PR_MAX) return;
    PR_LINE[pr_col++] = c;
    if (pr_col > pr_len) pr_len = pr_col;
}

// As SET CONSOLE and SET PRINT say
__noinline void console() { route = (out_set & OUT_QUIET ? 0 : TO_SCREEN) | (out_set & OUT_PRINT); }

// ASCII to PETSCII: upper and lower case change places
// (TEXT_ONLY: for the tests, what the program prints goes to the KERNAL)
#ifdef TEXT_ONLY
void put(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    else if (c >= 'A' && c <= 'Z') c += 128;
    __asm {
        lda c
        jsr 0xffd2
    }
}
#else
void put(char c) { Console::putc(c); }
#endif
// To the screen and/or the printer. (error() must not use this: it would call itself, which costs 900 bytes)
__noinline void put_out(char c) {
    if (route & TO_PRINTER) to_printer(c);
    if (route & TO_SCREEN) put(c);
}
void print(const char* s) { while (char c = *s) { put(c); s++; } }

void print_word(word n) {
    char t[6];
    byte i = 5;
    t[5] = 0;
    do { t[--i] = '0' + n % 10; n /= 10; } while (n);
    print(t + i);
}

// The line table and the names stand behind the p-code. They are seldom needed, so they are moved to the RAM under
// the I/O chips at the start, if there is room. at: an offset in the p-code
#pragma bss(low)
__zeropage word far_at;
word names_at;                          // (far_at: where offset 0 would be)
#pragma bss(bss)
__noinline byte ram_byte(word at) {
    byte b;
    IN_RAM(b = *(const byte*)at);
    return b;
}
inline byte far(word at) { return ram_byte(far_at + at); }

// The source file of an offset in the p-code
__noinline byte part_at(word offset) {
    byte lo = 0, hi = files_n;
    while ((byte)(hi - lo) > 1) {
        byte mid = (lo + hi) >> 1;
        if (offset < start_of(mid)) hi = mid; else lo = mid;
    }
    return lo;
}

// An error is only noted here, and the program stops. report() tells the user (report.h)
static const byte halt[12] = {0};        // QUIT: where ip goes after an error
#pragma bss(hole2)
byte err_code;
#pragma bss(low)
byte last_error;                        // what a sequence caught: ERROR()
byte seq_cell;                          // the LOCAL with what BEGIN SEQUENCE noted, 0: none. See do_SEQ()
#pragma bss(bss)
word err_at;
__noinline void error(byte e) {
    if (stopped) return;
    stopped = true;
    err_code = e;
    err_at = ip - base - 1;
    ip = halt;
}
void report();                          // tell it, if there was one

// ---- Texts -------------------------------------------------------------------------

inline char* text_of(byte x) { return (char*)(v0[x] | (v1[x] << 8)); }
inline void  set_text(byte x, const char* s) { v0[x] = (word)s & 255; v1[x] = (word)s >> 8; }

#pragma code(ram_code)
// The cells of one text form a list: it starts in the second byte of the text and goes on in v2[]
void link_cells(byte from, byte to) {
    for (byte x = from; x < to; x++)
        if (vT[x] == 'C') {
            char* s = text_of(x);
            if (s >= text_start) {              // (others are in the p-code)
                v2[x] = s[-1];
                s[-1] = x;
            }
        }
}

// Throw away the texts no cell has any more and close the gaps. One walk over the cells and one
// over the texts, however many there are: BASIC V2 needs a walk for each text.
__noinline static void collect_() {
    link_cells(0, sp);
    link_cells(STACK_CELLS, vtop);
    link_cells(ptop, NONE);
    char* from = text_start;
    char* to = text_start;
    while (from < text_top) {
        byte len = from[0], x = from[1];
        word size = len + 2;
        if (x != NONE) {
            char* s = to + 2;
            do {
                set_text(x, s);
                x = v2[x];
            } while (x != NONE);
            if (from != to) {
                to[0] = len;
                const char* a = from + 2;
                for (byte i = 0; i < len; i++) s[i] = a[i];
            }
            to[1] = NONE;
            to += size;
        }
        from += size;
    }
    text_top = to;
}

#pragma code(code)
__noinline void collect() { IN_RAM(collect_()); }

#pragma optimize(push)
#pragma optimize(size, outline)
// ---- Loaded p-code ------------------------------------------------------------------

static bool cell_lives(byte x) { return x < sp || (x >= STACK_CELLS && x < vtop) || x >= ptop; }

// (Not an array of pointers: Oscar64 then used the k of the round before, in a loop like that of shift())
static char* loaded_at(byte k) { return (char*)(p_lo[k] | (p_hi[k] << 8)); }
static void set_address(byte k, char* a) { p_lo[k] = (byte)(word)a; p_hi[k] = (word)a >> 8; }

#pragma code(ram_code)
// Turn the bytes from a up to b round
__noinline static void reverse(char* a, char* b) {
    while (a < b) {
        b--;
        char c = *a;
        *a = *b;
        *b = c;
        a++;
    }
}

// Move all from this address up to text_top, loaded code and texts, by d bytes (down: d is negative). Turning round twice
// does that both ways; what stood in the gap may be lost
__noinline static void shift_(char* from, word d) {
    char* a = from + d;
    char* b = text_top + d;
    if (d & 0x8000) reverse(a, text_top); else reverse(from, b);
    reverse(a, b);
    __asm {
        ldx #$ff                    // the cells (those not in use too: that does no harm)
    c1: lda vT - 1, x
        cmp #$43
        bne c2
        lda v0 - 1, x
        cmp from
        lda v1 - 1, x
        sbc from + 1
        bcc c2
        lda v0 - 1, x
        clc
        adc d
        sta v0 - 1, x
        lda v1 - 1, x
        adc d + 1
        sta v1 - 1, x
    c2: dex
        bne c1
        ldx files_n                 // the files
    f1: dex
        cpx files_stay
        bcc f2
        lda p_lo, x
        cmp from
        lda p_hi, x
        sbc from + 1
        bcc f1
        clc
        lda p_lo, x
        adc d
        sta p_lo, x
        lda p_hi, x
        adc d + 1
        sta p_hi, x
        cpx part
        bne f1
        ldy #base
        jsr add
        ldy #ip
        jsr add
        jmp f1
    f2: ldy #text_start
        jsr add
        ldy #text_top
        jsr add
        jmp end
    add:
        clc
        lda $0000, y
        adc d
        sta $0000, y
        lda $0001, y
        adc d + 1
        sta $0001, y
        rts
    end:
    }
}

// Take file k out of memory. Variables can have texts that stand in its code: copy those first, the one in front first.
// If there is no room for one: what stands before it isn't needed any more. False: that didn't help either
__noinline static bool evict_(byte k) {
    char* a = loaded_at(k);
    char* end = a + size_of(k);
    p_hi[k] = 0;
    p_lo[k] = 1;
    for (;;) {
        char* s = end;
        byte best = NONE;
        for (byte x = 0; x < NONE; x++)
            if (vT[x] == 'C' && cell_lives(x)) {
                char* t = text_of(x);
                if (t >= a && t < s) { s = t; best = x; }
            }
        if (best == NONE) break;
        byte len = vD[best];
        while ((word)text_end - (word)text_top < len + 2) {
            word d = a - s + 2;
            if (!d) return false;
            shift_(s - 2, d);
            s = a + 2;
            end += d;
        }
        char* to = text_top;
        to[0] = len;
        to[1] = NONE;
        to += 2;
        set_text(best, to);
        for (byte i = 0; i < len; i++) to[i] = s[i];
        text_top = to + len;
    }
    shift_(end, a - end);
    return true;
}

// Take a file out of memory that isn't running, the one loaded first. idle: nor will be returned to
__noinline static bool evict_one_(bool idle) {
    byte best = 0;
    for (byte k = files_stay; k < files_n; k++) {
        if (p_hi[k] == 0 || k == part) continue;
        if (idle) {
            byte c = 0;
            while (c < calls && f_part[c] != k) c++;
            if (c < calls) continue;
        }
        if (best == 0 || loaded_at(k) < loaded_at(best)) best = k;
    }
    return best && evict_(best);
}
#pragma code(code)
__noinline static void shift(char* from, word d) { IN_RAM(shift_(from, d)); }
__noinline static bool evict_one(bool idle) { bool done; IN_RAM(done = evict_one_(idle)); return done; }

// Make this much room behind the texts. what_for: a text, a file that is loaded for the first time, or one that was
// here before. Then rather put the table on the disk than throw code away that is needed again and again.
// FOR_FILE can also take away the code that runs now! After that: go_there(), or still_there().
bool give_back();
void still_there();
enum { FOR_TEXT, FOR_FILE, FOR_FILE_AGAIN };
__noinline bool make_room(word need, byte what_for) {
    byte way = what_for == FOR_FILE_AGAIN ? 0 : 1;
    for (;;) {
        collect();
        if (stopped) return false;
        if ((word)text_end - (word)text_top >= need) return true;
        bool done = false;
        if (way == 1) done = evict_one(true);
        else if (way == 3) done = evict_one(false);
        else if (way == 4) {                            // the caller: it is loaded again afterwards
            if (what_for != FOR_TEXT && part && p_hi[part]) IN_RAM(evict_(part));
        } else if (way == 5) { error(ERR_MEMORY); return false; }
        else done = give_back();                        // (one table after another, until none can do with less)
        if (!done) way++;
    }
}
#pragma optimize(pop)

bool give_back();
// Room for a text of len characters. Every other text may move: look up addresses afterwards.
char* new_text(byte len) {
    word need = len + 2;
    if ((word)text_end - (word)text_top < need && !make_room(need, FOR_TEXT)) return text_start;
    char* s = text_top;
    s[0] = len;
    s[1] = NONE;
    text_top += need;
    return s + 2;
}

// Push room for a text
char* push_text(byte len) {
    char* s = new_text(len);
    byte x = sp++;
    vT[x] = 'C';
    vD[x] = len;
    set_text(x, s);
    return s;
}

// ---- Numbers -----------------------------------------------------------------------

inline long get(byte x) { return ((unsigned long)(word)(v2[x] | (v3[x] << 8)) << 16) | (word)(v0[x] | (v1[x] << 8)); }
inline void set(byte x, long v) {
    v0[x] = v; v1[x] = (word)v >> 8;
    word h = (unsigned long)v >> 16;
    v2[x] = h; v3[x] = h >> 8;
}
inline byte dec_of(byte x)  { return vD[x] & 15; }
inline byte show_of(byte x) { return vD[x] >> 4; }
inline byte max8(byte a, byte b) { return a > b ? a : b; }

#pragma optimize(push)
#pragma optimize(size, outline)
static const long BIG10 = 214748364;            // more than this can't be multiplied by 10

// ---- Calculating ----
// In assembler, because that is 40% smaller. It works on zero page, at $76-$8F: Oscar64 doesn't see what a jsr inside
// __asm changes, so its own places can't be used. (tools/checkcalls.py looks if these are still free.)
//     $7A-$7D  Q, and $7E-$81  R behind it: together 64 bits for a product, or Q the quotient and R the rest
//     $86-$89  M, the other number      $8E  its lowest bit: the result is negative
//     $8D  the cell for the result      $76-$79, $82-$85, $8A-$8C, $8F: for a moment
// The numbers are made positive first. The ldx and ldy that seem to do nothing tell Oscar64 that X and Y change.
static const byte MAX_DEC = 6;
#pragma bss(low)
__zeropage byte num_dec;                           // the decimals of the result (below 0 too, while dividing)
#pragma bss(bss)

// QR * 2
__asm num_shl {
        asl $7A
        rol $7B
        rol $7C
        rol $7D
        rol $7E
        rol $7F
        rol $80
        rol $81
        rts
}
// The four bytes at x on zero page, with the other sign
__asm num_neg {
        ldy #4
        sec
    w1: lda #0
        sbc $00, x
        sta $00, x
        inx
        dey
        bne w1
        rts
}
// Cell y to x on zero page, positive
__asm num_abs {
        lda v0, y
        sta $00, x
        lda v1, y
        sta $01, x
        lda v2, y
        sta $02, x
        lda v3, y
        sta $03, x
        bpl w1
        inc $8E
        jmp num_neg
    w1: rts
}
// Q = cell y, R = 0. The result will go there too
__asm num_first {
        lda #0
        sta $8E
        sta $7E
        sta $7F
        sta $80
        sta $81
        sty $8D
        ldx #$7a
        jmp num_abs
}
// Q = rx, M = ry, R = 0
__asm num_load {
        ldy rx
        jsr num_first
        ldy ry
        ldx #$86
        jmp num_abs
}
// The cell = Q with its sign. A: 1, all is well, or 0: too big
__asm num_put {
        lda $7D
        bmi w9
        lsr $8E
        bcc w1
        ldx #$7a
        jsr num_neg
    w1: ldx $8D
        lda $7A
        sta v0, x
        lda $7B
        sta v1, x
        lda $7C
        sta v2, x
        lda $7D
        sta v3, x
        lda #1
        rts
    w9: lda #0
        rts
}
// If R >= M: R = R - M, and carry set
__asm num_sub {
        sec
        lda $7E
        sbc $86
        sta $8A
        lda $7F
        sbc $87
        sta $8B
        lda $80
        sbc $88
        sta $8C
        lda $81
        sbc $89
        bcc w1
        sta $81
        lda $8C
        sta $80
        lda $8B
        sta $7F
        lda $8A
        sta $7E
    w1: rts
}
// Before dividing Q bit by bit, X times: bytes of 0 in front take no time (but for the last byte)
__asm num_skip {
    w1: lda $7D
        bne w3
        lda $7C
        sta $7D
        lda $7B
        sta $7C
        lda $7A
        sta $7B
        lda #0
        sta $7A
        txa
        sec
        sbc #8
        tax
        cmp #9
        bcs w1
    w3: rts
}
// Q = Q / M, R = the rest (R must be 0)
__asm num_div {
        ldx #32
        jsr num_skip
    w3: asl $7A
        rol $7B
        rol $7C
        rol $7D
        rol $7E
        rol $7F
        rol $80
        rol $81
        jsr num_sub
        bcc w2
        inc $7A
    w2: dex
        bne w3
        rts
}
// QR = QR / 10, A = the rest: a digit
__asm num_ten {
        lda $7E
        ora $7F
        ora $80
        ora $81
        bne w2
        ldx #32                     // only Q: that is much quicker
        jsr num_skip
        lda #0
    w5: asl $7A
        rol $7B
        rol $7C
        rol $7D
        rol
        cmp #10
        bcc w6
        sbc #10
        inc $7A
    w6: dex
        bne w5
        rts
    w2: ldx #64
        lda #0
    w3: jsr num_shl
        rol
        cmp #10
        bcc w4
        sbc #10
        inc $7A
    w4: dex
        bne w3
        rts
}
// Q = Q + 1
__asm num_inc {
        inc $7A
        bne w1
        inc $7B
        bne w1
        inc $7C
        bne w1
        inc $7D
    w1: rts
}

// Carry clear: Q < 2147483xx, whose lowest byte is A. With $CC: 214748364, $CD: one more
__asm num_fits {
        sta $8A
        lda $7A
        cmp $8A
        lda $7B
        sbc #$cc
        lda $7C
        sbc #$cc
        lda $7D
        sbc #$0c
        rts
}
// Q = Q without its last $8B digits; a last one of $8C (5) or more: one up
__asm num_cut {
    w1: jsr num_ten
        dec $8B
        bne w1
        cmp $8C
        bcc w2
        jmp num_inc
    w2: rts
}
// $8B times Q = Q * 10, as long as it fits; what is left of $8B
__asm num_up {
    w1: lda $8B
        beq w9
        lda #$cd
        jsr num_fits
        bcs w9
        ldx #3
    w2: lda $7A, x
        sta $76, x
        dex
        bpl w2
        jsr num_shl
        jsr num_shl
        ldx #0
        ldy #4
        clc
    w3: lda $7A, x
        adc $76, x
        sta $7A, x
        inx
        dey
        bne w3
        jsr num_shl
        dec $8B
        bpl w1
    w9: rts
}

static const byte SPARE = 255;          // a cell that nobody uses
#pragma bss(hole2)
char digits[10];
#pragma bss(bss)
static const unsigned long POWERS[10] = { 1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1 };
// Q to digits[], ten of them
__asm num_digits {
        ldy #0
        ldx #0
    w1: lda #48
        sta digits, x
    w2: sec                         // how many times does this power of ten go in it?
        lda $7A
        sbc POWERS, y
        sta $8A
        lda $7B
        sbc POWERS + 1, y
        sta $8B
        lda $7C
        sbc POWERS + 2, y
        sta $8C
        lda $7D
        sbc POWERS + 3, y
        bcc w3
        sta $7D
        lda $8C
        sta $7C
        lda $8B
        sta $7B
        lda $8A
        sta $7A
        inc digits, x
        bne w2
    w3: iny
        iny
        iny
        iny
        inx
        cpx #10
        bne w1
        rts
}

// Leave out the last n digits of the number in cell x. half: 5 rounds (once: one digit after another would make 0.12
// of 0.1149), 10 cuts off. (The parameters are on zero page too: they must be taken first)
__noinline void cell_drop(byte x, byte n, byte half) {
    if (!n) return;
    __asm volatile {
        lda n
        ldy x
        ldx half
        sta $8B
        stx $8C
        jsr num_first
        jsr num_cut
        jsr num_put
    }
}
// The number in cell x * 10, n times. Returns how many times it did not fit any more
__noinline byte cell_up(byte x, byte n) {
    return (byte)__asm volatile {
        ldx #0
        lda n
        ldy x
        sta $8B
        jsr num_first
        jsr num_up
        jsr num_put
        lda $8B
        sta accu
    };
}
// The number in cell x, without its sign and point, in digits[]
__noinline void cell_digits(byte x) {
    __asm volatile {
        ldx #0
        ldy x
        jsr num_first
        jsr num_digits
    }
}

// rx = rx * ry. The product can have 64 bits; decimals are left out (rounded once) until it fits. A: see num_put
__asm num_multiply {
        jsr num_load
        ldy #4                      // bit after bit of Q goes out to the right, the product comes in from the left
    w0: ldx #8
        lda $7A
        bne w1
        ldx #1                      // a 0: 8 bits at once
        lda $7B
        sta $7A
        lda $7C
        sta $7B
        lda $7D
        sta $7C
        lda $7E
        sta $7D
        lda $7F
        sta $7E
        lda $80
        sta $7F
        lda $81
        sta $80
        stx $81
        dec $81
        beq w8
    w1: lsr
        bcc w7
        clc
        lda $7E
        adc $86
        sta $7E
        lda $7F
        adc $87
        sta $7F
        lda $80
        adc $88
        sta $80
        lda $81
        adc $89
        sta $81
    w7: ror $81
        ror $80
        ror $7F
        ror $7E
        ror $7D
        ror $7C
        ror $7B
        ror $7A
        lda $7A
    w8: dex
        bne w1
        dey
        bne w0
        sty $8F                     // the last digit left out
    w3: lda $7E
        ora $7F
        ora $80
        ora $81
        bne w4
        lda $7D
        bmi w4
        lda num_dec
        cmp #7                      // MAX_DEC + 1
        bcc w5
    w4: lda num_dec
        beq w9                      // (A = 0)
        dec num_dec
        jsr num_ten
        sta $8F
        jmp w3
    w5: lda $8F
        cmp #5
        bcc w6
        jsr num_inc
    w6: jmp num_put
    w9: rts
}

// $7E,x = $7E,x + $76,x + carry: R + $76-$79, or $82-$85 + Q
__asm num_add {
        lda $7E, x
        adc $76, x
        sta $7E, x
        lda $7F, x
        adc $77, x
        sta $7F, x
        lda $80, x
        adc $78, x
        sta $80, x
        lda $81, x
        adc $79, x
        sta $81, x
        rts
}
// rx = rx / ry, with decimals until nothing is left: at least 2, at most 6. A: as num_put, or 2: ry is 0
__asm num_divide {
        jsr num_load
        lda $86
        ora $87
        ora $88
        ora $89
        bne w1
        lda #2
        rts
    w1: jsr num_div
    w2: lda num_dec
        bmi w3
        cmp #6                      // MAX_DEC
        bcs w8
        cmp #2
        bcc w3
        lda $7E
        ora $7F
        ora $80
        ora $81
        beq w8
    w3: lda #$cc                    // is there room for a digit more?
        jsr num_fits
        bcc w4
        lda num_dec
        bpl w8
        lda #0
        rts
    w4: ldx #3
    w5: lda $7E, x
        sta $76, x
        lda #0
        sta $7E, x
        sta $82, x
        dex
        bpl w5
        ldy #4                      // the rest * 10 / M is the next digit. 10 is 1010: double, add, double, double, add,
    w6: asl $7E                     // double. The same is done with Q, in $82, and each M that goes out is a 1 in it
        rol $7F
        rol $80
        rol $81
        jsr num_sub
        rol $82
        rol $83
        rol $84
        rol $85
        tya
        lsr
        bcs w7
        ldx #0
        jsr num_add
        jsr num_sub
        ldx #4
        jsr num_add
    w7: dey
        bne w6
        ldx #3
    w0: lda $82, x
        sta $7A, x
        dex
        bpl w0
        inc num_dec
        jmp w2
    w8: asl $7E                     // half of M or more is left: one up
        rol $7F
        rol $80
        rol $81
        jsr num_sub
        bcc w9
        jsr num_inc
    w9: jmp num_put
}
// rx = the rest of rx / ry, with the sign of rx
__asm num_modulo {
        jsr num_load
        lda $86
        ora $87
        ora $88
        ora $89
        beq w9
        jsr num_div
        ldx #3
    w1: lda $7E, x
        sta $7A, x
        dex
        bpl w1
        ldx rx
        lda v3, x
        asl
        lda #0
        rol
        sta $8E
        jmp num_put
    w9: lda #2
        rts
}

// Give two cells the same number of decimals; lo has fewer of them than hi
__noinline void align_cells(byte lo, byte hi) {
    byte d = dec_of(hi), left = cell_up(lo, d - dec_of(lo));
    d -= left;
    cell_drop(hi, left, 5);                     // no room: round the other one
    vD[hi] = (vD[hi] & 0xf0) | d;
    vD[lo] = (vD[lo] & 0xf0) | d;
}
// The same for rx and ry. (Not with "lo = ry; hi = rx;" in an if: Oscar64 forgot the second one.)
void align() {
    if (dec_of(rx) > dec_of(ry)) align_cells(ry, rx); else align_cells(rx, ry);
}

// rx = rx + ry, and rx = rx - ry, with the same decimals: four bytes, that is all. True: too big
byte add4() {
    return (byte)__asm volatile {
        ldx rx
        ldy ry
        clc
        lda v0, x
        adc v0, y
        sta v0, x
        lda v1, x
        adc v1, y
        sta v1, x
        lda v2, x
        adc v2, y
        sta v2, x
        lda v3, x
        adc v3, y
        sta v3, x
        lda #0
        bvc w1
        lda #1
    w1: sta accu
        lda #0
        sta accu + 1
    };
}
byte sub4() {
    return (byte)__asm volatile {
        ldx rx
        ldy ry
        sec
        lda v0, x
        sbc v0, y
        sta v0, x
        lda v1, x
        sbc v1, y
        sta v1, x
        lda v2, x
        sbc v2, y
        sta v2, x
        lda v3, x
        sbc v3, y
        sta v3, x
        lda #0
        bvc w1
        lda #1
    w1: sta accu
        lda #0
        sta accu + 1
    };
}

// rx < ry? The same decimals. (The sign of the difference, turned round if it was too big.)
byte less4() {
    return (byte)__asm volatile {
        ldx rx
        ldy ry
        lda v0, x
        cmp v0, y
        lda v1, x
        sbc v1, y
        lda v2, x
        sbc v2, y
        lda v3, x
        sbc v3, y
        bvc w1
        eor #0x80
    w1: asl
        lda #0
        rol
        sta accu
        lda #0
        sta accu + 1
    };
}

// ---- Dates ----
// A date is a number like 20261225. Going from one to another is done month by month: that is quick enough (a
// century takes a tenth of a second), and needs no big numbers.
#pragma optimize(push)
#pragma optimize(size, outline)
#pragma code(ram_code)
#pragma bss(low)
__zeropage static word dy;              // a date in pieces
__zeropage static byte dm;
static byte dd;
#pragma bss(bss)
__noinline static void take_apart(byte x) {
    unsigned long v = get(x);
    dy = (word)(v / 10000);
    word rest = (word)(v % 10000);
    dm = (byte)(rest / 100);
    dd = (byte)(rest % 100);
}
__noinline static byte month_days() { return Dbf::month_days_(dy, dm); }
__noinline static void next_month() { if (++dm == 13) { dm = 1; dy++; } }

// Cell x, a date that isn't empty, + n days
__noinline static void add_days_(byte x, int n) {
    take_apart(x);
    n += dd;
    while (n < 1) {
        if (!--dm) { dm = 12; dy--; }
        n += month_days();
    }
    while (n > month_days()) { n -= month_days(); next_month(); }
    set(x, dy * 10000L + (word)(dm * 100 + n));
}
// The days from the date in cell x to that in cell y, which is later or the same
__noinline static long days_between_(byte x, byte y) {
    take_apart(y);
    word ty = dy;
    byte tm = dm;
    long n = dd;
    take_apart(x);
    n -= dd;
    while (dy != ty || dm != tm) { n += month_days(); next_month(); }
    return n;
}
// YEAR(), MONTH(), DAY()
__noinline static word date_part_(byte x, byte which) {
    take_apart(x);
    return which == 0 ? dy : which == 1 ? dm : dd;
}
#pragma code(code)

// The days from the date in cell x to that in cell y; if one is empty: 0
__noinline static long days_between(byte x, byte y) {
    long a = get(x), b = get(y);
    if (!a || !b) return 0;
    long n;
    if (a > b) { IN_RAM(n = days_between_(y, x)); return -n; }
    IN_RAM(n = days_between_(x, y));
    return n;
}

void copy_cell(byte to, byte from);
int int_of(byte x);
// date - date, date + number, number + date, date - number
__noinline static void date_sum(bool minus) {
    if (vT[ry] == 'D') {
        if (vT[rx] == 'D' && minus) {
            long n = days_between(ry, rx);
            vT[rx] = 'N';
            set(rx, n);
            return;
        }
        copy_cell(sp, rx);                      // number + date: the other way round
        copy_cell(rx, ry);
        ry = sp;
        if (minus) vT[ry] = 'U';
    }
    int n = int_of(ry);
    if (stopped || !get(rx)) return;
    if (minus) n = -n;
    IN_RAM(add_days_(rx, n));
}
#pragma optimize(pop)

static void add_sub(bool minus) {
    if (vT[rx] == 'D' || vT[ry] == 'D') { date_sum(minus); return; }
    if (vT[rx] != 'N' || vT[ry] != 'N') { error(ERR_TYPE); return; }
    if (vD[rx] != vD[ry]) {
        byte show = max8(show_of(rx), show_of(ry));
        align();
        vD[rx] = (show << 4) | dec_of(rx);
    }
    if (minus ? sub4() : add4()) error(ERR_BIG);
}

// (Slow anyway: small rather than fast, up to the comparisons)
#pragma optimize(push)
#pragma optimize(size, outline)
// *, / and %: which = 0, 1, 2
__noinline static void mul_div(byte which) {
    if (vT[rx] != 'N' || vT[ry] != 'N') { error(ERR_TYPE); return; }
    byte dx = dec_of(rx), dy = dec_of(ry), show = show_of(rx), other = show_of(ry), good;
    if (!which) {
        num_dec = dx + dy;
        show += other;
        good = (byte)__asm volatile { ldx #0
                ldy #0
                jsr num_multiply
            sta accu };
        if (show > num_dec) show = num_dec;
    } else {
        if (other > show) show = other;
        if (which == 1) {
            num_dec = dx - dy;
            if (show < 2) show = 2;
            good = (byte)__asm volatile { ldx #0
                ldy #0
                jsr num_divide
                sta accu };
        } else {
            if (dx != dy) align();
            num_dec = dec_of(rx);
            good = (byte)__asm volatile { ldx #0
                ldy #0
                jsr num_modulo
                sta accu };
        }
    }
    if (good != 1) { error(good ? ERR_ZERO : ERR_BIG); return; }
    vD[rx] = (show << 4) | num_dec;
}

// The number in cell x as a text with dec decimals, in num[]; returns its length
#pragma bss(hole1)
char num[24];
#pragma bss(bss)
void copy_cell(byte to, byte from);
byte format(byte x, byte dec) {
    byte have = dec_of(x), n = 0, i = 0;
    copy_cell(SPARE, x);
    if (have > dec) { cell_drop(SPARE, have - dec, 5); have = dec; }
    if (v3[SPARE] & 0x80) num[n++] = '-';
    cell_digits(SPARE);
    while (i < 9 - have && digits[i] == '0') i++;       // (one stays in front of the point)
    byte all = 10 + dec - have;                         // (0 behind it, where the number has fewer decimals)
    for (; i < all; i++) {
        if (dec && i == (byte)(all - dec)) num[n++] = '.';
        num[n++] = i < 10 ? digits[i] : '0';
    }
    num[n] = 0;
    return n;
}
// The width ? and STR() use: 10, and the decimals
inline byte width_of(byte dec) { return dec ? 11 + dec : 10; }

#pragma optimize(pop)

// ---- Comparing ---------------------------------------------------------------------

#pragma bss(low)
// -1, 0 or 1 for the texts in rx and ry; exact: false: "Smith" = "Sm", as with SET EXACT OFF
static sbyte compare_text(bool exact) {
    byte la = vD[rx], lb = vD[ry];
    const char* a = text_of(rx);
    const char* b = text_of(ry);
    if (exact_on && !exact) {                       // SET EXACT ON: only blanks at the end don't count
        while (la && a[la - 1] == ' ') la--;
        while (lb && b[lb - 1] == ' ') lb--;
        exact = true;
    }
    byte n = la < lb ? la : lb;
    for (byte i = 0; i < n; i++) {
        byte p = a[i], q = b[i];
        if (p != q) return p < q ? -1 : 1;
    }
    if (la == lb || (!exact && la > lb)) return 0;
    return la < lb ? -1 : 1;
}

inline void set_logical(byte x, bool v) { vT[x] = 'L'; v0[x] = v; }

// The six comparisons and ==: op is the instruction
enum { OP_EQ = 24, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE, OP_SAME, OP_IN };
static void compare(byte op) {
    byte t = vT[rx];
    if (t != vT[ry]) { error(ERR_TYPE); return; }
    bool less = false, same = false;
    if (t == 'N' || t == 'D') {
        if (dec_of(rx) != dec_of(ry)) align();
        byte x = rx, y = ry;
        same = v0[x] == v0[y] && v1[x] == v1[y] && v2[x] == v2[y] && v3[x] == v3[y];
        if (!same && op != OP_EQ && op != OP_NE) less = less4() != 0;
    } else if (t == 'C') {
        sbyte c = compare_text(op == OP_SAME);
        same = c == 0;
        less = c < 0;
    } else if (t == 'L') {
        same = v0[rx] == v0[ry];
        less = v0[rx] < v0[ry];
    } else {
        error(ERR_TYPE);
        return;
    }
    bool r = same;
    switch (op) {
        case OP_NE: r = !same; break;
        case OP_LT: r = less; break;
        case OP_LE: r = less || same; break;
        case OP_GT: r = !less && !same; break;
        case OP_GE: r = !less; break;
    }
    set_logical(rx, r);
}

// Is the text in x somewhere in the text in y? Its place from 1, or 0. last_one: the last place it is in
static byte find_text(byte x, byte y, bool last_one = false) {
    byte lx = vD[x], ly = vD[y];
    const char* a = text_of(x);
    const char* b = text_of(y);
    if (!lx || lx > ly) return 0;
    byte last = ly - lx;
    byte i = 0, found = 0;
    for (;;) {
        byte j = 0;
        while (j < lx && a[j] == b[j]) j++;
        if (j == lx) {
            found = i + 1;
            if (!last_one) return found;
        }
        if (i == last) return found;
        i++;
        b++;
    }
}

// rx = rx + ry for texts
static void join() {
    byte la = vD[rx], lb = vD[ry];
    if (!lb) return;
    if ((word)la + lb > 255) { error(ERR_LONG); return; }
    // Is the left one the last text in memory? Then the right one can go behind it, without a copy
    // of the left one. A variable with the short text doesn't mind: it has its own length. So
    // building up a text in a loop is fast.
    char* t = text_of(rx);
    if (t >= text_start && t + la == text_top && t[-2] == la && (word)text_end - (word)text_top >= lb) {
        const char* b = text_of(ry);
        char* to = text_top;
        for (byte i = 0; i < lb; i++) to[i] = b[i];
        t[-2] = la + lb;
        text_top += lb;
        vD[rx] = la + lb;
        return;
    }
    char* s = new_text(la + lb);
    if (stopped) return;
    const char* a = text_of(rx);            // (only now: new_text() can move them)
    for (byte i = 0; i < la; i++) s[i] = a[i];
    char* s2 = s + la;
    const char* b = text_of(ry);
    for (byte i = 0; i < lb; i++) s2[i] = b[i];
    set_text(rx, s);
    vD[rx] = la + lb;
}

// ---- Variables and procedures ------------------------------------------------------

// A new variable s for the running procedure; the one it hides comes back at RETURN
byte* bind_of(byte s);
static byte make_private(byte s) {
    byte* b = bind_of(s);
    byte c = *b;
    if (calls && c >= f_vtop[calls - 1] && c < vtop) return c;     // it made this one itself
    if (!calls && c >= STACK_CELLS && c < vtop) return c;
    if (vtop == ptop || saves == MAX_SAVES) { error(ERR_CELLS); return STACK_CELLS; }
    save_name[saves] = s;
    save_cell[saves] = c;
    saves++;
    c = vtop++;
    vT[c] = 'U';
    *b = c;
    return c;
}

__noinline void copy_cell(byte to, byte from) {
    vT[to] = vT[from]; vD[to] = vD[from];
    v0[to] = v0[from]; v1[to] = v1[from]; v2[to] = v2[from]; v3[to] = v3[from];
}

void go_far(word offset);
word stay_end;                          // the offset where the p-code ends that stays in memory
word target;                            // where enter() or leave() want to go on: go_there() must follow. (It can load a file,
                                        // and so in the end call run(). Apart from them, that costs them no time)
// Go on at this offset of the p-code. After an error, ip stays at QUIT
__noinline void go_there() {
    if (stopped) return;
    if (!part && target < stay_end) ip = pcode + target; else go_far(target);
}
static void enter(word offset, byte args, byte kind) {
    if (calls == MAX_CALLS || sp > STACK_CELLS - 16) { error(ERR_CALLS); return; }
    byte c = calls++;
    word from = ip - base;
    f_lo[c] = (byte)from;
    f_hi[c] = from >> 8;
    f_part[c] = part;
    f_saves[c] = saves;
    f_vtop[c] = vtop;
    f_args[c] = sp - args;
    f_kind[c] = kind;
    f_nargs[c] = args;
    f_base[c] = fbase;                  // (an expression such as VALID uses those of its procedure)
    target = offset;
}

// PARAMETERS: the arguments are still on the stack, from f_args on
#pragma bss(low)
byte run_args;                          // 1: this program was started with RUN ... WITH: the text is in cell 0
#pragma bss(bss)
// How many the running procedure got
__noinline static byte arguments() { return calls ? f_nargs[calls - 1] : run_args; }

static void parameters() {
    byte n = *ip++;
    byte from = calls ? f_args[calls - 1] : 0, nargs = arguments();
    for (byte i = 0; i < n; i++) {
        byte s = *ip++;
        if (i < nargs && vT[from + i] == 'R') {
            // the same cell as the caller's variable: changing it changes that
            if (saves == MAX_SAVES) { error(ERR_CELLS); return; }
            save_name[saves] = s;
            byte* b = bind_of(s);
            save_cell[saves] = *b;
            saves++;
            *b = v0[from + i];
        } else {
            byte c = make_private(s);
            if (i < nargs) copy_cell(c, from + i);
        }
    }
}

// The end of a procedure. has: its result is on top of the stack. True: run() must return too
extern byte get_depth;
static void end_gets();
static bool leave(bool has) {
    byte c = --calls;
    byte a = f_args[c];
    if (has) copy_cell(a, sp - 1); else vT[a] = 'U';
    byte kind = f_kind[c];
    sp = kind ? a + 1 : a;
    byte to = f_saves[c];
    while (saves != to) {
        saves--;
        *bind_of(save_name[saves]) = save_cell[saves];
    }
    vtop = f_vtop[c];
    fbase = f_base[c];
    if (get_depth > c) end_gets();                      // GETs or a LOCATE with LOCALs that are gone
    if (locate_depth > c) locate_at = locate_depth = 0;
    while (seq_cell >= vtop && seq_cell) seq_cell = vD[seq_cell];
    target = f_lo[c] | (f_hi[c] << 8);
    return kind == 2;
}

// The LOCALs of a procedure are cells one after another; the first of them are its parameters
static void make_locals(byte n, byte params, byte args) {
    if (!n) return;
    if (vtop + n > ptop) { error(ERR_CELLS); return; }
    fbase = vtop;
    byte from = sp - args;
    for (byte i = 0; i < n; i++) {
        if (i < params && i < args) copy_cell(vtop, from + i); else vT[vtop] = 'U';
        vtop++;
    }
}

__noinline void vm_enter(byte proc, byte args, byte kind) {
    const byte* p = pcode + 10 + 4 * (word)proc;
    enter(*(const word*)p, args, kind);
    if (!stopped) make_locals(p[2], p[3], args);
}

// The cell of LOCAL n. A parameter can stand for a variable of the caller (@x, DO ... WITH x)
static byte local(byte n) {
    byte c = fbase + n;
    return vT[c] == 'R' ? v0[c] : c;
}

void run();
// Call a p-code function from the runtime (a VALID, a key): its arguments are on the stack, where
// it leaves its result.
// Each takes some of both small stacks, so there is a limit: 8 deep for the stack of the 6502. How much of Oscar64's own
// stack is left is measured (its pointer is at $23): from one run() to the next takes 131 bytes at most: a field of a related table (sync()), SEEK, and its filter.
byte nested;
static const byte MAX_NESTED = 8;
static const word STACK_NEED = 144;
extern void StackStart;
__noinline void run_nested() {
    if (stopped) return;
    if (nested == MAX_NESTED || *(volatile word*)0x23 < (word)&StackStart + STACK_NEED) { error(ERR_CALLS); return; }
    nested++;
    run();
    nested--;
}
void vm_call(byte proc, byte args) {
    vm_enter(proc, args, 2);
    go_there();
    run_nested();
}

// The same for an expression of the program (VALID): it ends with RET
void vm_call_at(word offset) {
    enter(offset, 0, 2);
    go_there();
    run_nested();
}

#pragma optimize(pop)
// ---- The parts on disk ----------------------------------------------------------

#define STAMP __DATE__ " " __TIME__
static const char stamp[] = STAMP;
#pragma data(p1stamp)
__export const char stamp1[] = STAMP;
#pragma data(p2stamp)
__export const char stamp2[] = STAMP;
#pragma data(p3stamp)
__export const char stamp3[] = STAMP;
#pragma data(p4stamp)
__export const char stamp4[] = STAMP;
#pragma data(p5stamp)
__export const char stamp5[] = STAMP;
#pragma data(p6stamp)
__export const char stamp6[] = STAMP;
#pragma data(p7stamp)
__export const char stamp7[] = STAMP;
#pragma data(p8stamp)
__export const char stamp8[] = STAMP;
#pragma data(p9stamp)
__export const char stamp9[] = STAMP;
#pragma data(p10stamp)
__export const char stamp10[] = STAMP;
#pragma data(p11stamp)
__export const char stamp11[] = STAMP;
#pragma data(data)

enum { PART_NONE, PART_OPEN, PART_SAVE, PART_BIG, PART_INDEX, PART_MERGE, PART_PRINT, PART_FILES, PART_COPY, PART_GAME, PART_EXTRA, PART_TEXT };
__export byte part_now = PART_OPEN;     // (has a value, so RUN doesn't clear it)
static const byte LFN_PART = 5;
void release_index();

// Read a file that must begin with this word: how much there is behind it, or 0.
__noinline word read_file(const char* name, word first, char* to, word size) {
    release_index();                                // (a 1541 can have three files open)
    word n = 0, w;
    *(volatile byte*)0xd015 = 0;                        // no sprites: see game.h
    krnio_setnam(name);
    if (krnio_open(LFN_PART, device, 0)) {
        if (Dbf::serial_read(LFN_PART, (char*)&w, 2) == 2 && w == first) {
            n = Dbf::serial_read(LFN_PART, to, size);
            if (krnio_pstatus[LFN_PART] != KRNIO_EOF) n = 0;
        }
        krnio_close(LFN_PART);
    }
    return n;
}

// Load a part, if it isn't in memory
__noinline bool load_part(byte p) {
    if (part_now == p) return true;
    part_now = PART_NONE;
    static char name[12] = "KETCH.OPEN\0";              // (filled in here: that takes less room)
    memcpy(name + 6, "OPEN\0SAVE\0BIG\0\0INDEXMERGEPRINTFILESCOPY\0GAME\0EXTRATEXT" - 5 + p * 5, 5);
    if (!read_file(name, SLOT_START, (char*)SLOT_START, SLOT_END - SLOT_START)) return false;
    for (byte i = 0; i < sizeof(stamp); i++)
        if (((const char*)SLOT_START)[i] != stamp[i]) return false;
    part_now = p;
    return true;
}
__noinline bool use_part(byte p) {
    if (load_part(p)) return true;
    error(ERR_PART);
    return false;
}

#pragma optimize(push)
#pragma optimize(size, outline)
// The name of source file k with .KP, or of the program with .KL
__noinline void file_of(char* name, byte k, char last) {
    word p = source_files[k].name;
    for (byte n = far(p); n; n--) *name++ = far(++p);
    name[0] = '.'; name[1] = 'K'; name[2] = last; name[3] = 0;
}

// Load source file k behind the others
word file_stamp;                        // the first two bytes of its files belong to this program
__noinline bool load_file(byte k) {
    word size = size_of(k);
    if (!make_room(size, p_lo[k] ? FOR_FILE_AGAIN : FOR_FILE)) return false;
    p_lo[k] = 1;
    char* at = text_start;
    shift(at, size);
    char name[17];
    file_of(name, k, 'P');
    if (read_file(name, file_stamp + k, at, size) == size) {
        set_address(k, at);
        return true;
    }
    shift(at + size, -size);
    error(ERR_PART);
    return false;
}
#pragma optimize(pop)
// Go to another file, and load it if it isn't there
__noinline void go_far(word offset) {
    const byte* b = pcode;
    byte k = part_at(offset);
    if (k < files_stay) k = 0;
    else {
        if (p_hi[k] == 0 && !load_file(k)) return;
        b = (const byte*)loaded_at(k) - start_of(k);
    }
    part = k;
    base = b;
    ip = b + offset;
}
// Load the code again that runs now, if make_room() took it away
__noinline void still_there() { if (!stopped && part && !p_hi[part]) go_far(ip - base); }

#pragma optimize(push)
#pragma optimize(size, outline)
// The number at the beginning of a text of n characters goes to cell x. Returns where it ends, or 255: too big.
// Decimals for which there is no room are left out
// Q * 2 (only Q)
__asm num_x2 {
        asl $7A
        rol $7B
        rol $7C
        rol $7D
        rts
}
// Q = Q * 10 + the digit in $85. Carry set: too big, and Q is as it was
__asm num_digit {
        lda $7C                     // below 6400, as nearly all are at first: then two bytes are enough
        ora $7D
        bne slow
        lda $7B
        cmp #$19
        bcs slow
        sta $77
        lda $7A                     // 5 times (the carry is always 0 here: it stays below 65536)
        asl
        rol $7B
        asl
        rol $7B
        adc $7A
        sta $7A
        lda $7B
        adc $77
        asl $7A                     // 10 times
        rol
        sta $7B
    add:
        lda $7A
        adc $85
        sta $7A
        bcc done
        inc $7B
        bne w1
        inc $7C
        bne w1
        inc $7D
    w1: clc
    done:
        rts
    slow:
        lda #$cc                    // can it be multiplied by ten?
        jsr num_fits
        bcs done
        ldx #3
    m1: lda $7A, x
        sta $76, x
        dex
        bpl m1
        jsr num_x2
        jsr num_x2
        ldx #$fc                    // 5 times ($7E + $FC is $7A)
    m2: lda $7E, x
        adc $7A, x
        sta $7E, x
        inx
        bne m2
        jsr num_x2
        jmp add
}
// In assembler, because every number in a table comes through here. $82: decimals, $83: the point was there, $84: minus,
// $85: the digit
__noinline static byte scan_number(const char* s, byte n, byte x) {
    return __asm {
        lda s
        sta __addr
        lda s + 1
        sta __addr + 1
        ldx #3
        lda #0
    z1: sta $7A, x
        sta $82, x
        dex
        bpl z1
        tay
    a1: cpy n
        beq fin
        lda (__addr), y
        iny
        cmp #32
        beq a1
        cmp #43                     // +
        beq loop
        cmp #45                     // -
        bne a2
        inc $84
        bne loop
    a2: dey
    loop:
        cpy n
        beq fin
        lda (__addr), y
        cmp #46                     // the point
        bne d1
        lda $83
        bne fin
        inc $83
        bne next
    d1: sec
        sbc #48
        cmp #10
        bcs fin
        sta $85
        lda $82
        cmp #6                      // MAX_DEC: more decimals don't fit
        beq full
        jsr num_digit
        bcs full
        lda $83
        beq next
        inc $82
    next:
        iny
        bne loop
    full:
        lda $83                     // too many decimals: leave them out. Too big: an error
        bne next
        lda #255
        bne end
    fin:
        sty $8F
        ldx x
        stx $8D
        lda $84
        sta $8E
        lda #78                     // N
        sta vT, x
        lda $82
        asl
        asl
        asl
        asl
        ora $82
        sta vD, x
        jsr num_put
        lda $8F
    end:
        sta __accu
        lda #0
        sta __accu + 1
    };
}

#include "tables.h"

// ---- Macros ------------------------------------------------------------------------
// &name: the text in the variable is the name of a field or a variable. MACRO looks up its number, and the instruction
// after it has 255 as its name, which means that one.
#pragma bss(low)
byte macro;
#pragma bss(hole2)
char wanted[13];                        // that name, from the second character on
#pragma bss(bss)
// The number of the name in cell x, or 255. In assembler for its size, with the zero page of the calculations
__noinline static byte find_name(byte x) {
    if (vT[x] != 'C') { error(ERR_TYPE); return 255; }
    *(volatile byte*)0x78 = (byte)(word)Dbf::fields;    // (two bytes: see the pitfalls)
    *(volatile byte*)0x79 = (byte)((word)Dbf::fields >> 8);
    __asm volatile {
        clc
        lda names_at
        adc far_at
        sta $7d
        lda names_at + 1
        adc far_at + 1
        sta $7e
    };
    char old = mmap_set(MMAP_RAM);                      // (the names can be under the I/O chips)
    byte found = (byte)__asm volatile {
        ldx x
        lda now + 9                 // fields_n
        sta $7a
        lda v0, x
        sta $76
        lda v1, x
        sta $77
        lda vD, x
        sta $7b
        ldx #0
        ldy #0
    w1: cpy $7b                     // wanted[] = the text in capitals, up to its end or a blank; 10 characters count
        bcs w3
        lda ($76), y
        cmp #32
        beq w3
        cmp #97
        bcc w2
        and #$df
    w2: iny
        cpy #11
        bcc w9
        cmp #48                     // (a longer name: is it still one? "customer_name+1" isn't)
        bcs w1
    w16: jmp w18
    w9: sta wanted, y
        bcc w1
    w3: sty $7c
    w0: cpy $7b                     // only blanks may follow: "city + name" is not a name
        bcs w14
        lda ($76), y
        iny
        cmp #32
        beq w0
        bne w16
    w14: ldy $7c
        cpy #11
        bcc w15
        ldy #10
        sty $7c
    w15:
        lda #0
    w4: iny
        sta wanted, y
        cpy #11
        bcc w4
        tax
    w5: cpx $7a                     // is it a field?
        beq w8
        ldy #10
    w6: lda ($78), y
        cmp wanted + 1, y
        bne w7
        dey
        bpl w6
        ldy #14                     // Dbf::FieldDesc: name_no
        lda ($78), y
        tax
        bcs w19
    w7: clc
        lda $78
        adc #18                     // its size
        sta $78
        bcc w10
        inc $79
    w10: inx
        bne w5
    w8: ldx #255                    // a name in the program? They stand one after another, with their length in front
        ldy #0
        lda ($7d), y
        sta $7a
        sty $7b
    w11: inx
        cpx $7a
        bcs w18
        sec                         // go on to the next: 1 and the length of the one before
        lda $7d
        adc $7b
        sta $7d
        bcc w12
        inc $7e
    w12: ldy #0
        lda ($7d), y
        sta $7b
        cmp $7c
        bne w11
        tay
        beq w11
    w13: lda ($7d), y
        cmp wanted, y
        bne w11
        dey
        bne w13
        beq w19
    w18: ldx #255
    w19: stx accu
    };
    mmap_set(old);
    return found;
}
// The name behind an instruction
__noinline static byte take_name() {
    byte s = *ip++;
    return s == 255 ? macro : s;
}
void release_index() { index.release(); }

// ---- Built-in functions ------------------------------------------------------------
// Their numbers are the places in FUNCTIONS of compiler/ketch.py, which also checks how many
// arguments they get. The first is in cell x; the result goes there.

enum { F_SUBSTR, F_UPPER, F_LOWER, F_TRIM, F_LTRIM, F_ASC, F_VAL, F_AT, F_RAT, F_REPLICATE, F_CTOD, F_STR, F_INT, F_ABS, F_DTOC, F_DTOS, F_LEN,
       F_SPACE, F_CHR, F_SECONDS, F_PCOUNT, F_EOF, F_BOF, F_RECNO, F_LASTREC, F_DELETED, F_INKEY, F_LASTKEY, F_EMPTY, F_ROW, F_COL, F_FOUND,
       F_TRANSFORM, F_RANGE, F_SELECT, F_YEAR, F_MONTH, F_DAY, F_DOW, F_MAX, F_MIN, F_ROUND, F_FILE, F_PROW, F_PCOL, F_SETPRC, F_ISPRINTER, F_AFILL,
       F_ASCAN, F_ASORT, F_ACOPY, F_ADEL, F_AINS, F_FCOUNT, F_FIELD, F_TYPE, F_UPDATED, F_READVAR, F_RANDOM, F_ADIR, F_VALTYPE, F_FIELDSIZE,
       F_FIELDDECI, F_DATE, F_ERROR, F_MESSAGE, F_PEEK, F_POKE,
       F_GLIDE, F_SPRITE, F_SHAPE, F_HIT, F_JOY, F_SOUND, F_PLOT, F_LINE, F_MOVESPRITE,         // from F_GLIDE on: KETCH.GAME
       F_GETLINE, F_PUTLINE, F_ALIAS, F_INDEXKEY, F_NEXTKEY, F_TEXTFILE };  // from F_GETLINE on: KETCH.EXTRA, the last one: KETCH.TEXT
static void transform(byte x, byte y);
static void range(byte x);
static byte inkey(bool waits, word jiffies);
extern byte last_key;
extern bool get_changed;
static void read_var(byte x);
__noinline static void files(byte n, byte what);
enum { FILE_ADIR = 7 };
#pragma bss(tape)
word random;                            // see RANDOM()
#pragma bss(low)
byte arg_n;                             // arguments of the function that KETCH.PRINT calculates
#pragma bss(bss)

// The number in cell x without its decimals, as an int
int int_of(byte x) {
    if (vT[x] != 'N') { error(ERR_TYPE); return 0; }
    if (!vD[x]) return v0[x] | (v1[x] << 8);
    copy_cell(SPARE, x);
    cell_drop(SPARE, dec_of(x), 10);
    return v0[SPARE] | (v1[SPARE] << 8);
}
static void set_int(byte x, int v) { vT[x] = 'N'; vD[x] = 0; set(x, v); }

// Make cell x the text s, len characters
static void result_text(byte x, const char* s, byte len) {
    char* to = new_text(len);
    if (stopped) return;
    for (byte i = 0; i < len; i++) to[i] = s[i];
    vT[x] = 'C';
    vD[x] = len;
    set_text(x, to);
}

// Cell x becomes a text of n times the character c (REPLICATE: the text in it)
static void repeat(byte x, int n, char c) {
    if (n < 0) n = 0;
    if (n > 255) { error(ERR_LONG); return; }
    char* to = new_text(n);
    if (stopped) return;
    for (byte i = 0; i < (byte)n; i++) to[i] = c;
    vT[x] = 'C';
    vD[x] = n;
    set_text(x, to);
}

// ---- Arrays ------------------------------------------------------------------------
// An array is a cell of type A: v0 is its first element, D how many there are. The elements are cells next to each other,
// after the private ones or before the public ones, so they come and go with those. A copy of the cell is the same array.
#pragma optimize(push)
#pragma optimize(size, outline)

// DECLARE. The number of elements is on top of the stack. how: 0 private name s, 1 public name s, 2 LOCAL s
__noinline static void dim(byte s, byte how) {
    int v = int_of(--sp);
    byte n = v < 1 ? 1 : v > 255 ? 255 : (byte)v;
    byte x = how == 2 ? local(s) : how ? *bind_of(s) : make_private(s);
    if (stopped) return;
    byte first = v0[x];
    if (vT[x] != 'A' || (vD[x] != n && how != 1) || (first < x && how != 1)) {
        if (n > (byte)(ptop - vtop)) { error(ERR_CELLS); return; }
        if (how == 1) { ptop -= n; first = ptop; }
        else { first = vtop; vtop += n; }
        vT[x] = 'A';
        vD[x] = n;
        v0[x] = first;
    } else if (how == 1) return;                        // (PUBLIC again: it stays as it is)
    // (in a loop: the same elements again, unless they are those of the caller)
    do { n--; vT[first + n] = 'U'; } while (n);
}

// The cell of an element: the array and the number are on top of the stack, and are taken off. After an error: any cell
__noinline static byte element() {
    int i = int_of(--sp);
    byte a = --sp;
    if (stopped) return sp;
    if (vT[a] != 'A') { error(vT[a] == 'U' ? ERR_NOVAR : ERR_TYPE); return sp; }
    byte c = v0[a] + (byte)i - 1;
    // (the last part: an array of a procedure that has ended)
    if (i < 1 || i > vD[a] || (c >= vtop && c < ptop)) { error(ERR_ELEMENT); return sp; }
    return c;
}
#pragma optimize(pop)

#pragma optimize(push)
#pragma optimize(size, outline)
// YEAR() to ROUND()
// (an "xorshift": it goes through all numbers but 0 in an order that looks like chance)
__asm next_random {
        lda random + 1
        lsr
        lda random
        ror
        eor random + 1
        sta random + 1
        ror
        eor random
        sta random
        eor random + 1
        sta random + 1
        rts
}
__noinline static void small_function(byte f, byte x) {
    if (f == F_MAX || f == F_MIN) {
        copy_cell(sp, x);
        rx = sp;
        ry = x + 1;
        compare(f == F_MAX ? OP_LT : OP_GT);
        if (v0[sp]) copy_cell(x, x + 1);
        return;
    }
    if (vT[x] != (f == F_ROUND ? 'N' : 'D')) { error(ERR_TYPE); return; }
    if (f == F_ROUND) {
        int m = int_of(x + 1);
        byte d = dec_of(x);
        if (m >= 0 && m < d) {
            cell_drop(x, d - (byte)m, 5);
            vD[x] = (byte)m * 17;
        }
        return;
    }
    int m = 0;
    if (f != F_DOW) IN_RAM(m = date_part_(x, f - F_YEAR))
    else if (get(x)) {                          // counted from a Sunday long ago
        vT[sp] = 'D';
        set(sp, 19000107);
        m = (byte)((unsigned long)(days_between(sp, x) + 700000) % 7) + 1;
    }
    set_int(x, m);
}
#pragma optimize(pop)

// The cnt characters from place `at` of the text in cell x
__noinline static void cut_text(byte x, byte at, byte cnt) {
    if (at) {                                   // (else nobody can see the rest, so it needs no copy)
        char* to = new_text(cnt);
        if (stopped) return;
        memcpy(to, text_of(x) + at, cnt);
        set_text(x, to);
    }
    vD[x] = cnt;
}

__noinline static const char* error_text(byte e);

static void function(byte f, byte n) {
    byte x = sp - n;
    // What the first argument must be: a text for the first 11 in the list, a number for the next 3, a date for 2 more
    if (f <= F_DTOS && vT[x] != (f <= F_CTOD ? 'C' : f <= F_ABS ? 'N' : 'D')) { error(ERR_TYPE); return; }
    byte len = vD[x];
    int v;                                      // many functions give this number
    switch (f) {
    case F_LEN:
        if (vT[x] != 'C' && vT[x] != 'A') { error(ERR_TYPE); return; }
        v = len;
        goto as_int;
    case F_STR: {
        byte dec = n > 2 ? int_of(x + 2) : n > 1 ? 0 : show_of(x);
        if (dec > 9) dec = 9;
        byte width = n > 1 ? int_of(x + 1) : width_of(dec);
        if (stopped) return;
        byte m;
        while ((m = format(x, dec)) > width && dec) dec--;  // no room for all decimals: fewer, as in Clipper
        repeat(x, width, m > width ? '*' : ' ');            // still too long: stars
        if (stopped) return;
        if (m > width) break;
        char* to = text_of(x) + (width - m);
        for (byte i = 0; i < m; i++) to[i] = num[i];
        break;
    }
    case F_SUBSTR: {
        int from = int_of(x + 1), cnt = n > 2 ? int_of(x + 2) : 255;
        if (stopped) return;
        if (from < 0) from += len + 1;                      // from the right
        if (from < 1) from = 1;
        if (from > len || cnt <= 0) { vD[x] = 0; break; }
        if (cnt > len - from + 1) cnt = len - from + 1;
        cut_text(x, from - 1, cnt);
        break;
    }
    case F_INT: {
        cell_drop(x, dec_of(x), 10);
        vD[x] = 0;
        break;
    }
    case F_UPPER:
    case F_LOWER: {
        char* to = new_text(len);
        if (stopped) return;
        const char* s = text_of(x);
        char first = f == F_UPPER ? 'a' : 'A';
        for (byte i = 0; i < len; i++) {
            char c = s[i];
            if (c >= first && c < first + 26) c ^= 32;
            to[i] = c;
        }
        set_text(x, to);
        break;
    }
    case F_TRIM: {
        const char* s = text_of(x);
        while (len && s[len - 1] == ' ') len--;
        vD[x] = len;
        break;
    }
    case F_LTRIM: {
        const char* s = text_of(x);
        byte i = 0;
        while (i < len && s[i] == ' ') i++;
        cut_text(x, i, len - i);
        break;
    }
    case F_SPACE: {
        int m = int_of(x);
        if (!stopped) repeat(x, m, ' ');
        break;
    }
    case F_CHR: {
        int m = int_of(x);
        if (!stopped) repeat(x, 1, m);
        break;
    }
    case F_ASC:
        v = len ? (byte)text_of(x)[0] : 0;
        goto as_int;
    case F_SECONDS: {
        // the KERNAL's clock, 60 a second
        byte a, b, c;
        do {
            c = *(volatile byte*)0xa0;
            b = *(volatile byte*)0xa1;
            a = *(volatile byte*)0xa2;
        } while (b != *(volatile byte*)0xa1);
        unsigned long t = ((unsigned long)c << 16) | (word)(a | (b << 8));
        vT[x] = 'N';
        set(x, t * 5 / 3);
        vD[x] = 0x22;
        break;
    }
    case F_PCOUNT:
        v = arguments();
        goto as_int;
    case F_VAL:
        if (scan_number(text_of(x), len, x) == 255) error(ERR_BIG);
        break;
    case F_ABS: {
        long a = get(x);
        if (a < 0) set(x, -a);
        break;
    }
    case F_AT:
    case F_RAT:
        if (vT[x + 1] != 'C') { error(ERR_TYPE); return; }
        v = find_text(x, x + 1, f == F_RAT);
        goto as_int;
    case F_REPLICATE: {
        int m = int_of(x + 1);
        if (stopped) return;
        if (len == 1) { repeat(x, m, text_of(x)[0]); break; }
        if (m <= 0 || !len) { vD[x] = 0; break; }
        if (m > 255 / len) { error(ERR_LONG); return; }
        byte all = len * (byte)m;
        char* to = new_text(all);
        if (stopped) return;
        const char* s = text_of(x);
        byte j = 0;
        for (byte i = 0; i < all; i++) {
            to[i] = s[j];
            if (++j == len) j = 0;
        }
        set_text(x, to);
        vD[x] = all;
        break;
    }
    case F_EOF:                                         // (only without a table: see do_FUNC())
    case F_BOF:
    case F_RECNO:
    case F_LASTREC:
    case F_DELETED:
        if (!need_table()) break;
        v = tab.record_count();
        if (f == F_LASTREC) goto as_int;
        if (f == F_BOF) { v = at_bof; goto as_logical; }
        if (f == F_DELETED) { v = tab.is_deleted(); goto as_logical; }
        v = rec;
        goto as_int;
    case F_INKEY: {
        int m = n ? int_of(x) : 0;
        if (stopped) return;
        v = inkey(n != 0, (word)m * 60);
        goto as_int;
    }
    case F_ROW: v = Console::wherey(); goto as_int;
    case F_TRANSFORM: transform(x, x + 1); break;
    case F_RANGE: range(x); break;
    case F_FOUND: v = is_found; goto as_logical;
    case F_COL: v = Console::wherex(); goto as_int;
    case F_YEAR:
    case F_MONTH:
    case F_DAY:
    case F_DOW:
    case F_MAX:
    case F_MIN:
    case F_ROUND: small_function(f, x); break;
    case F_FILE: files(1, FILE_ADIR + 1); break;
    case F_PROW: case F_PCOL: case F_SETPRC: case F_ISPRINTER:
    case F_AFILL: case F_ASCAN: case F_ASORT: case F_ACOPY: case F_ADEL: case F_AINS:
        arg_n = n;
        print_part(f, x);
        break;
    case F_ADIR: files(n, FILE_ADIR); break;
    case F_FCOUNT: v = fields_n; goto as_int;
    case F_FIELD:                                       // the name of field n, or an empty text
    case F_FIELDSIZE:
    case F_FIELDDECI: {
        const Dbf::FieldDesc* d = Dbf::fields + (byte)(int_of(x) - 1);
        if (stopped) return;
        bool there = d < Dbf::fields + fields_n;
        if (f == F_FIELD) { result_text(x, d->name, there ? strlen(d->name) : 0); break; }
        v = !there ? 0 : f == F_FIELDSIZE ? d->length : d->decimals;
        goto as_int;
    }
    case F_VALTYPE:                                     // the kind of the value itself
    case F_TYPE: {
        byte s = f == F_TYPE ? find_name(x) : 255;
        if (stopped) return;
        wanted[0] = f == F_TYPE ? 'U' : vT[x];
        if (s != 255) {
            byte f = field_of(s), c = *bind_of(s);
            if (f != 255) wanted[0] = Dbf::fields[f].type; else if (c) wanted[0] = vT[c];
        }
        result_text(x, wanted, 1);
        break;
    }
    case F_UPDATED: v = get_changed; goto as_logical;
    case F_READVAR: read_var(x); break;
    case F_RANDOM: {                                    // 1 to n
        int m = int_of(x);
        if (stopped) return;
        __asm volatile { jsr next_random }
        // Also a timer: so what comes depends on when the user pressed a key
        random ^= *(volatile word*)0xdc04 ^ *(volatile byte*)0xa2;
        v = m < 2 ? 1 : (int)(random % (word)m) + 1;
        goto as_int;
    }
    case F_SELECT:
        v = area + 1;
        goto as_int;
    case F_DATE:                                        // DATE(day) sets it, for RUN too
        if (n) {
            if (vT[x] != 'D') { error(ERR_TYPE); return; }
            copy_cell(TODAY, x);
        }
        copy_cell(x, TODAY);
        break;
    case F_MESSAGE: {
        const char* s = error_text(last_error);
        result_text(x, s, strlen(s));
        break;
    }
    case F_POKE:
        *(volatile byte*)int_of(x) = v = int_of(x + 1);
        goto as_int;
    case F_ERROR:
        v = last_error;
        goto as_int;
    case F_LASTKEY:
        v = last_key;
    as_int:
        set_int(x, v);
        break;
    as_logical:
        set_logical(x, v != 0);
        break;
    case F_DTOC:
    case F_DTOS: {
        char ymd[9], t[11];
        ymd_text(x, ymd);
        if (f == F_DTOS) { result_text(x, ymd, 8); break; }
        Dbf::format_date(ymd, t);
        if (t[0] == ' ') for (byte i = 0; i < 10; i++) t[i] = ' ';
        result_text(x, t, 10);
        break;
    }
    case F_CTOD: {
        char ymd[9];
        if (Dbf::parse_date(text_of(x), len, ymd)) parse_ymd(ymd, x);
        else { vT[x] = 'D'; vD[x] = 0; set(x, 0); }
        break;
    }
    case F_EMPTY: {
        bool e = true;
        if (vT[x] == 'C') {
            const char* s = text_of(x);
            for (byte i = 0; i < len; i++) if (s[i] != ' ') { e = false; break; }
        } else if (vT[x] != 'U') {
            e = !v0[x];
            if (vT[x] != 'L' && (v1[x] | v2[x] | v3[x])) e = false;
        }
        set_logical(x, e);
        break;
    }
    default:
        error(ERR_CODE);
        return;
    }
    if (stopped) return;
    sp = x + 1;
}

#pragma bss(low)
char line[84];                          // what is printed or edited
#pragma bss(bss)
#include "pictures.h"
#include "forms.h"
#include "printer.h"
#include "extra.h"
#include "textfile.h"
#include "files.h"
#include "game.h"
__noinline void print_part(byte what, byte x) { if (use_part(PART_PRINT)) printing(what, x); }


// ---- The interpreter ---------------------------------------------------------------


// ---- The rest of the instructions ----------------------------------------------------
// Each is a routine of its own. They are left with "return", also after an error (then ip is at a QUIT). The table is at the end.
__noinline static void jump() { ip = base + *(const word*)ip; }
#pragma bss(low)
bool run_ends;                          // QUIT, or the end of a procedure that the runtime called. (Set in start_up())
#pragma bss(bss)

// BEGIN SEQUENCE. LOCAL n of this procedure notes how things are: vT sp, vD the sequence around this one, v0 and v1 where RECOVER is,
// v2 the calls, v3 how many run() there are
__noinline static void do_SEQ() {
    byte q = fbase + *ip;
    vT[q] = sp;
    vD[q] = seq_cell;
    v0[q] = ip[1];
    v1[q] = ip[2];
    v2[q] = calls;
    v3[q] = nested;
    seq_cell = q;
    ip += 3;
}
__noinline static void do_SEQEND() { seq_cell = vD[seq_cell]; }
__noinline static void do_BREAK() { error(ERR_BREAK); }

// QUIT, and what comes after an error
__noinline static void do_QUIT() {
    if (err_code && seq_cell && v3[seq_cell] == nested) {       // (else first out of the run() that a VALID began)
        last_error = err_code;
        err_code = 0;
        stopped = false;
        while (calls != v2[seq_cell]) leave(false);
        sp = vT[seq_cell];
        target = v0[seq_cell] | (v1[seq_cell] << 8);
        do_SEQEND();
        go_there();
        return;
    }
    stopped = run_ends = true;
    ip = halt;
}
// INT
__noinline static void do_INT() {
    vT[sp] = 'N';
    vD[sp] = 0;
    v0[sp] = *ip++;
    v1[sp] = 0; v2[sp] = 0; v3[sp] = 0;
    sp++;
}
// INTW
__noinline static void do_INTW() {
    set_int(sp, *(const int*)ip);
    ip += 2;
    sp++;
}
// NUM
__noinline static void do_NUM() {
    vT[sp] = 'N';
    vD[sp] = ip[0];
    v0[sp] = ip[1]; v1[sp] = ip[2]; v2[sp] = ip[3]; v3[sp] = ip[4];
    ip += 5;
    sp++;
}
// TEXT
__noinline static void do_TEXT() {
    vT[sp] = 'C';
    vD[sp] = *ip++;
    set_text(sp, (const char*)ip);
    ip += vD[sp];
    sp++;
}
__noinline static void do_TRUE() {
    set_logical(sp, true); sp++;
}
__noinline static void do_FALSE() {
    set_logical(sp, false); sp++;
}
// VAR
__noinline static void do_VAR() {
    push_value(take_name());
}
// STORE
__noinline static void do_STORE() {
    byte s = take_name();
    rx = *bind_of(s);               // (a variable, even if a field has this name)
    if (!rx) {
        rx = make_private(s);
        if (stopped) return;
    }
    sp--;
    copy_cell(rx, sp);
}
// PRIVATE
__noinline static void do_PRIVATE() {
    byte c = make_private(*ip++);
    if (!stopped) vT[c] = 'U';
}
// PUBLIC
__noinline static void do_PUBLIC() {
    byte s = *ip++;
    byte* b = bind_of(s);
    if (*b) return;
    if (vtop == ptop) { error(ERR_CELLS); return; }
    ptop--;
    set_logical(ptop, false);
    *b = ptop;
}
// REF
__noinline static void do_REF() {
    byte s = *ip++;
    byte c = bind[s];
    if (!c) { push_value(s); return; }           // a field: its value
    vT[sp] = 'R';
    v0[sp] = c;
    sp++;
}
// JF
__noinline static void do_JF() {
    sp--;
    if (vT[sp] != 'L') { error(ERR_TYPE); return; }
    if (v0[sp]) ip += 2; else jump();
}
// AND
__noinline static void do_AND() {
    if (vT[sp - 1] != 'L') { error(ERR_TYPE); return; }
    if (v0[sp - 1]) { sp--; ip += 2; } else jump();
}
// OR
__noinline static void do_OR() {
    if (vT[sp - 1] != 'L') { error(ERR_TYPE); return; }
    if (v0[sp - 1]) jump(); else { sp--; ip += 2; }
}
// ADD
__noinline static void do_ADD() {
    ry = sp - 1; rx = sp - 2;
    if (vT[rx] == 'C' && vT[ry] == 'C') join(); else add_sub(false);
    sp--;
}
__noinline static void do_SUB() {
    ry = sp - 1; rx = sp - 2; add_sub(true); sp--;
}
__noinline static void do_MUL() {
    ry = sp - 1; rx = sp - 2; mul_div(0); sp--;
}
__noinline static void do_DIV() {
    ry = sp - 1; rx = sp - 2; mul_div(1); sp--;
}
__noinline static void do_MOD() {
    ry = sp - 1; rx = sp - 2; mul_div(2); sp--;
}
// NEG
__noinline static void do_NEG() {
    if (vT[sp - 1] != 'N') { error(ERR_TYPE); return; }
    set(sp - 1, -get(sp - 1));
}
// NOT
__noinline static void do_NOT() {
    if (vT[sp - 1] != 'L') { error(ERR_TYPE); return; }
    v0[sp - 1] ^= 1;
}
__noinline static void do_COMPARE() {
    ry = sp - 1; rx = sp - 2;
    compare(op);
    sp--;
}
// IN
__noinline static void do_IN() {
    ry = sp - 1; rx = sp - 2;
    if (vT[rx] != 'C' || vT[ry] != 'C') { error(ERR_TYPE); return; }
    byte at = find_text(rx, ry);
    set_logical(rx, at != 0);
    sp--;
}
__noinline static void do_CALL() {
    ip += 2; vm_enter(ip[-2], ip[-1], 1); go_there();
}
__noinline static void do_DO() {
    ip += 2; vm_enter(ip[-2], ip[-1], 0); go_there();
}
// RET, RETN
__noinline static void do_RETURN() {
    bool has = op == 34;
    if (!calls) { do_QUIT(); return; }
    run_ends = leave(has);
    go_there();
}
__noinline static void do_FUNC() {
    ip += 2;
    // These are in every loop, so they have a shortcut: function() takes 1000 cycles more
    byte f = ip[-2], x = sp - 1;
    if (f == F_EOF && fields_n) { set_logical(sp++, rec > (word)tab.record_count()); return; }
    if (f == F_LEN && vT[x] == 'C') { set_int(x, vD[x]); return; }
    if (f == F_PEEK) { set_int(x, *(volatile byte*)int_of(x)); return; }
    if (f < F_GLIDE) function(f, ip[-1]); else if (f < F_GETLINE) { if (use_part(PART_GAME)) game(); }
    else if (f == F_TEXTFILE) { if (use_part(PART_TEXT)) text_file(); }
    else if (use_part(PART_EXTRA)) extra();
}
__noinline static void do_PRINT() {
    sp--; show(sp);
}
__noinline static void do_NL() {
    console(); put_out(13);
}
__noinline static void do_SPC() {
    put_out(' ');
}
__noinline static void do_POP() {
    sp--;
}
// ADDI
__noinline static void do_ADDI() {
    byte s = *ip++, n = *ip++;
    push_value(s);
    if (stopped) return;
    set_int(sp, n);
    sp++;
    ry = sp - 1; rx = sp - 2;
    add_sub(false);
    sp -= 2;
    if (stopped) return;
    rx = *bind_of(s);
    if (!rx) { rx = make_private(s); if (stopped) return; }
    copy_cell(rx, sp);
}
__noinline static void do_DUP() {
    copy_cell(sp, sp - 1); sp++;
}
// FORTEST: value, limit, step
__noinline static void do_FORTEST() {
    sp -= 3;
    byte x = sp;
    if (vT[x + 2] != 'N') { error(ERR_TYPE); return; }
    bool down = (v3[x + 2] & 0x80) != 0;
    rx = x; ry = x + 1;
    compare(down ? OP_LT : OP_GT);
    if (stopped) return;
    if (v0[x]) jump(); else ip += 2;
}
// tests: CALL from C++
__noinline static void do_TESTCALL() {
    byte p = *ip++, a = *ip++;
    vm_call(p, a);
}
// The screen
// AT: row, column
__noinline static void do_AT() {
    sp -= 2;
    byte r = place(sp, 25), c = place(sp + 1, 80);
    if (!stopped) Console::gotoxy(c, r);
    route = TO_SCREEN;
}
// PRINTER: see printing()
__noinline static void do_PRINTER() {
    byte b = *ip++;
    print_part(b, sp);
}
// SAYAT: AT for SAY, which can go to the printer
__noinline static void do_SAYAT() {
    if (out_set & OUT_DEVICE) print_part(PR_AT, sp); else do_AT();
}
__noinline static void do_DIM() {
    ip += 2; dim(ip[-2], ip[-1]); // DIM
}
// ELEM
__noinline static void do_ELEM() {
    byte c = element();
    copy_cell(sp++, c);
}
// ESTORE: array, number, value
__noinline static void do_ESTORE() {
    byte x = --sp, c = element();
    if (!stopped) copy_cell(c, x);
}
// EREF: for a GET
__noinline static void do_EREF() {
    byte c = element();
    v0[sp++] = c;
}
__noinline static void do_GETVAL() {
    push_get(get_now); // GETVAL: what RANGE looks at
}
__noinline static void do_ROUTE() {
    if (*ip++) route = TO_SCREEN; else console(); // ROUTE: 0 as for ?, 1 the screen
}
// GET
__noinline static void do_GET() {
    byte s = take_name();
    word valid = *(const word*)ip;
    byte how = ip[2];
    ip += 3;
    if (out_set & OUT_DEVICE) { if (how & 1) sp--; ip += how >> 4; return; }
    add_get(s, valid, how);
}
// BOX
// CALL, but the number of the function is on top of the stack
__noinline static void do_CALLV() {
    sp--;
    ip++; vm_enter(v0[sp], ip[-1], 1); go_there();
}
// Another program: NAME.KR has only its p-code (behind 2 bytes), the rest is here already. It comes in the place of this one,
// and then all begins again as after RUN. On the stack: the name of the file with a 0 behind it, and a text for its PARAMETERS
__export byte font_there = 0;           // 1: the font and the code at $D000 are at their places (not cleared by RUN); 2: so they are, but the p-code is new
#define RUN_TEXT ((char*)0xbc00)        // its length, and the text: above every p-code
__noinline static void finish() {
    all_areas(DO_CLOSE);
    if (pr_len || pr_open) print_part(PR_END, 0);
    Dbf::close_command();
}
__noinline static void do_RUN() {                       // (rx instead of a variable of its own: that is smaller)
    finish();
    if (stopped) return;
    collect();                                          // (so that the name isn't where the text goes)
    rx = sp - 1;
    RUN_TEXT[0] = vD[rx];
    memmove(RUN_TEXT + 1, text_of(rx), vD[rx]);
    pcode[2] = 0;
    if (read_file(text_of(rx - 1), 'K' | 'R' << 8, (char*)pcode, RUN_TEXT - (char*)pcode) != *(const volatile word*)(pcode + 4)) {
        if (!pcode[2]) { pcode[2] = VERSION; error(ERR_PART); return; }      // it isn't there: nothing has changed
        pcode[2] = 0;                          // only a part of it: main() will say that it is wrong
    }
    font_there = 2;
    __asm volatile {
        ldx #$ff
        txs
        jmp $080d
    }
}
__noinline static void colour_box() {
    Console::colour_rect(line[1], line[0], line[3] - line[1] + 1, line[2] - line[0] + 1, colours);
}
__noinline static void do_BOX() {
    byte d = *ip++;
    if (!corners()) return;
    if (d == 2) Console::invert_at(line[1], line[0], line[3] - line[1] + 1);        // (one line)
    else Console::draw_box(line[1], line[0], line[3] - line[1] + 1, line[2] - line[0] + 1, d != 0);
    if (use_colours && d != 2) colour_box();
}
// CLEARBOX
__noinline static void do_CLEARBOX() {
    if (corners()) {
        Console::clear_rect(line[1], line[0], line[3] - line[1] + 1, line[2] - line[0] + 1);
        colour_box();
    }
}
__noinline static void do_CLS() {
    Console::clear(colours >> 4, colours); end_gets(); prompts = 0;
}
__noinline static void do_PROMPT() {
    sp--; add_prompt(sp);
}
__noinline static void do_WAIT() {
    do inkey(true, 0); while (hot_key() && !stopped);
}
__noinline static void do_KEYBOARD() {
    keyboard(--sp); // KEYBOARD
}
__noinline static void do_FILES() {
    byte n = *ip;                                       // FILES: how many values, what (see files.h)
    ip += 2;
    files(n, ip[-1]);
    sp -= n;
}
// RELATION: none, or one for the area on the stack
__noinline static void do_RELATION() {
    word w = *(const word*)ip;
    ip += 2;
    if (w) relate(--sp, w); else no_relations();
}
__noinline static void do_SETKEY() {
    set_key(--sp); ip += 2; // SETKEY
}
// Tables
// (sp-- only afterwards, in all of these: collect() forgets a text above sp, and that can happen in make_room())
__noinline static void do_USE() {
    do_use(sp - 1); sp--;
}
// GO
__noinline static void do_GO() {
    sp--;
    int n = int_of(sp);
    if (!stopped && need_table()) { at_bof = false; go_record(n); }
}
__noinline static void do_TOP() {
    go_end(false);
}
__noinline static void do_BOTTOM() {
    go_end(true);
}
// SKIP
__noinline static void do_SKIP() {
    sp--;
    int n = int_of(sp);
    if (!stopped) skip_records(n);
}
// REPLACE
__noinline static void do_REPLACE() {
    byte f = field_of(take_name());
    if (f == 255) { error(fields_n ? ERR_NOFIELD : ERR_NO_TABLE); return; }
    replace(f, sp - 1);
    sp--;
}
__noinline static void do_DELETE() {
    delete_record(true);
}
__noinline static void do_RECALL() {
    delete_record(false);
}
__noinline static void do_COMMIT() {
    all_areas(DO_COMMIT);
}
// Indexes
// INDEX
__noinline static void do_INDEX() {
    byte s = take_name();
    do_index(s, *ip++, sp - 1);
    sp--;
}
// MACRO
__noinline static void do_MACRO() {
    macro = find_name(--sp);
    if (macro == 255) error(ERR_NOVAR);
}
__noinline static void do_SETINDEX() {
    do_index(0, 255, sp - 1); sp--;
}
__noinline static void do_SEEK() {
    seek(sp - 1); sp--;
}
// SET ORDER TO 0 or 1
__noinline static void do_ORDER() {
    sp--;
    int n = int_of(sp);
    if (stopped) return;
    if (n && !idx_open) { error(ERR_NO_INDEX); return; }
    idx_on = n != 0;
    ipos_ok = false;
}
// SETTING: which, value
__noinline static void do_SETTING() {
    byte w = *ip++, v = *ip++;
    if (w == 9) { end_gets(); return; }                  // CLEAR GETS
    settings[w] = v;
    if (w == 3) Dbf::date_order = v;
    if (w == 8) vic.color_border = v;
}
__noinline static void do_FILTER() {
    filter_at = *(const word*)ip; ip += 2; // FILTER
}
__noinline static void do_CONTINUE();
// LOCATE, and on to CONTINUE
__noinline static void do_LOCATE() {
    locate_at = *(const word*)ip;
    locate_base = fbase;
    locate_depth = ip[2] ? calls : 0;
    ip += 3;
    do_CONTINUE();
}
// CONTINUE: leaves .T. or .F.
__noinline static void do_CONTINUE() {
    if (!need_table()) return;
    if (!locate_at) { error(ERR_LOCATE); return; }
    enter(locate_at, 0, 1);
    fbase = locate_base;
    go_there();
}
__noinline static void do_SETFOUND() {
    sp--; is_found = v0[sp] != 0; // SETFOUND
}
__noinline static void do_PACK() {
    pack(*ip++); // PACK, ZAP, and after APPEND FROM
}
// LADDI
__noinline static void do_LADDI() {
    ry = sp;
    rx = local(ip[0]);
    set_int(sp, ip[1]);
    ip += 2;
    add_sub(false);
}
// LREF
__noinline static void do_LREF() {
    vT[sp] = 'R';
    v0[sp] = local(*ip++);
    sp++;
}
// ONCE: make a STATIC, or jump if it is there
__noinline static void do_ONCE() {
    byte s = *ip++;
    if (bind[s]) { jump(); return; }
    ip += 2;
    if (vtop == ptop) { error(ERR_CELLS); return; }
    ptop--;
    vT[ptop] = 'U';
    bind[s] = ptop;
}
__noinline static void do_FIELD() {
    ip += 2; alias_value(ip[-2], ip[-1]); // FIELD
}
// AREA: its number
__noinline static void do_AREA() {
    byte k = *ip++;
    if (k == 255) k = macro;                            // SELECT &name
    k = find_area(k);
    if (k == 255) { error(ERR_ALIAS); return; }
    set_int(sp, k + 1);
    sp++;
}
// SELECT
__noinline static void do_SELECT() {
    int n = int_of(sp - 1);
    sp--;
    if (!stopped) do_select(n);
}
__noinline static void do_ALIAS() {
    a_alias[area] = *ip++; // ALIAS
}
__noinline static void do_CLOSEALL() {
    all_areas(DO_CLOSE); // CLOSEALL
}
// OPT: a variable, or nothing if it isn't there
__noinline static void do_OPT() {
    byte c = *bind_of(*ip++);
    if (c) copy_cell(sp, c); else vT[sp] = 'U';
    sp++;
}
// ---- The fast part of the interpreter ----------------------------------------------
// The most used instructions in machine code, for what they nearly always get: numbers with the
// same decimals, variables that exist. Anything else goes to the slow routine with nothing changed yet, and
// they come back to run(). Put the slow one in OP_TABLE instead and that instruction still works, only slower.
//
// op_next fetches an instruction and jumps to its code; every op_... ends by jumping back there.

__asm OP_TABLE;                     // where the routine of each instruction is: see behind them

__asm op_next {
        ldy #0
        lda (ip), y
        sta op
        inc ip
        bne w1
        inc ip + 1
    w1: asl
        tax
        lda OP_TABLE, x
        sta vec
        lda OP_TABLE + 1, x
        sta vec + 1
        jmp (vec)
}
__asm op_int {
        ldx sp
        lda (ip), y                 // (y is 0 when an instruction starts)
        sta v0, x
        tya
        sta vD, x
        sta v1, x
        sta v2, x
        sta v3, x
        lda #78                     // 'N'
        sta vT, x
        inc sp
        inc ip
        bne w1
        inc ip + 1
    w1: jmp op_next
}
__asm op_var {
        lda (ip), y
        tax
        ldy bind, x
        beq w9
        ldx sp
        lda vT, y
        sta vT, x
        lda vD, y
        sta vD, x
        lda v0, y
        sta v0, x
        lda v1, y
        sta v1, x
        lda v2, y
        sta v2, x
        lda v3, y
        sta v3, x
        inc sp
        inc ip
        bne w1
        inc ip + 1
    w1: jmp op_next
    w9: jmp do_VAR
}
__asm op_store {
        lda (ip), y
        tax
        ldy bind, x
        beq w9
        dec sp
        ldx sp
        lda vT, x
        sta vT, y
        lda vD, x
        sta vD, y
        lda v0, x
        sta v0, y
        lda v1, x
        sta v1, y
        lda v2, x
        sta v2, y
        lda v3, x
        sta v3, y
        inc ip
        bne w1
        inc ip + 1
    w1: jmp op_next
    w9: jmp do_STORE
}
__asm op_jmp {                      // ip = base + the word there
        clc
        lda (ip), y
        adc base
        tax
        iny
        lda (ip), y
        adc base + 1
        sta ip + 1
        stx ip
        jmp op_next
}
__asm op_skip {                     // no jump: go on behind the address
        clc
        lda ip
        adc #2
        sta ip
        bcc w1
        inc ip + 1
    w1: jmp op_next
}
__asm op_intw {
        ldx sp
        lda #78
        sta vT, x
        tya
        sta vD, x
        lda (ip), y
        sta v0, x
        iny
        lda (ip), y
        sta v1, x
        asl                         // the sign goes into the upper bytes
        lda #0
        adc #0xff
        eor #0xff
        sta v2, x
        sta v3, x
        inc sp
        jmp op_skip
}
__asm op_jf {
        ldx sp
        dex
        lda vT, x
        cmp #76                     // 'L'
        bne w9
        stx sp
        lda v0, x
        bne w2
        jmp op_jmp
    w2: jmp op_skip
    w9: jmp do_JF
}
// The result of a comparison is in accu. If a JF comes next, as it nearly always does, do it here
// too: then .T. or .F. never has to be put on the stack.
__asm op_result {
        dec sp
        ldy #0
        lda (ip), y
        cmp #14
        bne w2
        inc ip
        bne w1
        inc ip + 1
    w1: dec sp
        lda accu
        bne w3
        jmp op_jmp
    w3: jmp op_skip
    w2: ldx sp
        dex
        lda accu
        sta v0, x
        lda #76
        sta vT, x
        jmp op_next
}
// Compare two numbers: carry set: not numbers with the same decimals. Else accu = 1 for less,
// accu + 1 = 1 for equal
__asm cmp_numbers {
        ldy sp
        dey
        ldx sp
        dex
        dex
        lda vT, x
        cmp #78
        bne w9
        cmp vT, y
        bne w9
        lda vD, x
        cmp vD, y
        bne w9
        lda #0
        sta accu
        sta accu + 1
        lda v0, x
        cmp v0, y
        bne w1
        lda v1, x
        cmp v1, y
        bne w1
        lda v2, x
        cmp v2, y
        bne w1
        lda v3, x
        cmp v3, y
        bne w1
        inc accu + 1
        clc
        rts
    w1: lda v0, x
        cmp v0, y
        lda v1, x
        sbc v1, y
        lda v2, x
        sbc v2, y
        lda v3, x
        sbc v3, y
        bvc w2
        eor #0x80
    w2: bpl w3
        inc accu
    w3: clc
        rts
    w9: sec
        rts
}
__asm op_lt {
        jsr cmp_numbers
        bcs w9
        jmp op_result
    w9: jmp do_COMPARE
}
__asm op_eq {
        jsr cmp_numbers
        bcs w9
        lda accu + 1
        sta accu
        jmp op_result
    w9: jmp do_COMPARE
}
__asm op_ne {
        jsr cmp_numbers
        bcs w9
        lda accu + 1
        eor #1
        sta accu
        jmp op_result
    w9: jmp do_COMPARE
}
__asm op_le {
        jsr cmp_numbers
        bcs w9
        lda accu
        ora accu + 1
        sta accu
        jmp op_result
    w9: jmp do_COMPARE
}
__asm op_gt {
        jsr cmp_numbers
        bcs w9
        lda accu
        ora accu + 1
        eor #1
        sta accu
        jmp op_result
    w9: jmp do_COMPARE
}
__asm op_ge {
        jsr cmp_numbers
        bcs w9
        lda accu
        eor #1
        sta accu
        jmp op_result
    w9: jmp do_COMPARE
}
__asm op_add {                 // numbers with the same decimals; the rest is for C++
        ldy sp
        dey
        ldx sp
        dex
        dex
        lda vT, x
        cmp #78
        bne w9
        cmp vT, y
        bne w9
        lda vD, x
        cmp vD, y
        bne w9
        clc
        lda v0, x
        adc v0, y
        sta accu
        lda v1, x
        adc v1, y
        sta accu + 1
        lda v2, x
        adc v2, y
        sta accu + 2
        lda v3, x
        adc v3, y
        bvs w9
        sta v3, x
        lda accu
        sta v0, x
        lda accu + 1
        sta v1, x
        lda accu + 2
        sta v2, x
        sty sp
        jmp op_next
    w9: jmp do_ADD
}
__asm op_sub {                 // numbers with the same decimals; the rest is for C++
        ldy sp
        dey
        ldx sp
        dex
        dex
        lda vT, x
        cmp #78
        bne w9
        cmp vT, y
        bne w9
        lda vD, x
        cmp vD, y
        bne w9
        sec
        lda v0, x
        sbc v0, y
        sta accu
        lda v1, x
        sbc v1, y
        sta accu + 1
        lda v2, x
        sbc v2, y
        sta accu + 2
        lda v3, x
        sbc v3, y
        bvs w9
        sta v3, x
        lda accu
        sta v0, x
        lda accu + 1
        sta v1, x
        lda accu + 2
        sta v2, x
        sty sp
        jmp op_next
    w9: jmp do_SUB
}
__asm op_addcell {                  // cell y + 0 to 255, for whole numbers from 0 on
        lda vT, y
        cmp #78
        bne w9
        lda vD, y
        bne w9
        lda v3, y
        cmp #0x7f                   // (nearly too big, or negative)
        bcs w9
        tya
        tax
        ldy #1
        lda (ip), y
        clc
        adc v0, x
        sta v0, x
        bcc w1
        inc v1, x
        bne w1
        inc v2, x
        bne w1
        inc v3, x
    w1: jmp op_skip
    w9: lda op
        cmp #41
        bne w8
        jmp do_ADDI
    w8: jmp do_LADDI
}
__asm op_addi {
        lda (ip), y
        tax
        ldy bind, x
        beq w9
        jmp op_addcell
    w9: jmp do_ADDI
}
// The same for LOCALs: cell fbase + n, or the one it refers to
__asm op_lvar {
        clc
        lda (ip), y
        adc fbase
        tay
        lda vT, y
        cmp #82                     // 'R'
        bne w2
        lda v0, y
        tay
    w2: ldx sp
        lda vT, y
        sta vT, x
        lda vD, y
        sta vD, x
        lda v0, y
        sta v0, x
        lda v1, y
        sta v1, x
        lda v2, y
        sta v2, x
        lda v3, y
        sta v3, x
        inc sp
        inc ip
        bne w1
        inc ip + 1
    w1: jmp op_next
}
__asm op_lstore {
        clc
        lda (ip), y
        adc fbase
        tay
        lda vT, y
        cmp #82
        bne w2
        lda v0, y
        tay
    w2: dec sp
        ldx sp
        lda vT, x
        sta vT, y
        lda vD, x
        sta vD, y
        lda v0, x
        sta v0, y
        lda v1, x
        sta v1, y
        lda v2, x
        sta v2, y
        lda v3, x
        sta v3, y
        inc ip
        bne w1
        inc ip + 1
    w1: jmp op_next
}
__asm op_laddi {
        clc
        lda (ip), y
        adc fbase
        tay
        lda vT, y
        cmp #82
        bne w2
        lda v0, y
        tay
    w2: jmp op_addcell
}


// ---- The table ----------------------------------------------------------------------
__asm OP_TABLE {
        byt <do_QUIT, >do_QUIT, <op_int, >op_int, <op_intw, >op_intw, <do_NUM, >do_NUM
        byt <do_TEXT, >do_TEXT, <do_TRUE, >do_TRUE, <do_FALSE, >do_FALSE, <op_var, >op_var
        byt <op_store, >op_store, <do_PRIVATE, >do_PRIVATE, <do_PUBLIC, >do_PUBLIC, <parameters, >parameters
        byt <do_REF, >do_REF, <op_jmp, >op_jmp, <op_jf, >op_jf, <do_AND, >do_AND
        byt <do_OR, >do_OR, <op_add, >op_add, <op_sub, >op_sub, <do_MUL, >do_MUL
        byt <do_DIV, >do_DIV, <do_MOD, >do_MOD, <do_NEG, >do_NEG, <do_NOT, >do_NOT
        byt <op_eq, >op_eq, <op_ne, >op_ne, <op_lt, >op_lt, <op_le, >op_le
        byt <op_gt, >op_gt, <op_ge, >op_ge, <do_COMPARE, >do_COMPARE, <do_IN, >do_IN
        byt <do_CALL, >do_CALL, <do_DO, >do_DO, <do_RETURN, >do_RETURN, <do_RETURN, >do_RETURN
        byt <do_FUNC, >do_FUNC, <do_PRINT, >do_PRINT, <do_NL, >do_NL, <do_SPC, >do_SPC
        byt <do_POP, >do_POP, <op_addi, >op_addi, <do_DUP, >do_DUP, <do_FORTEST, >do_FORTEST
        byt <do_TESTCALL, >do_TESTCALL, <do_AT, >do_AT, <do_GET, >do_GET, <read_gets, >read_gets
        byt <do_BOX, >do_BOX, <do_CLEARBOX, >do_CLEARBOX, <do_CLS, >do_CLS, <do_PROMPT, >do_PROMPT
        byt <menu, >menu, <do_WAIT, >do_WAIT, <do_USE, >do_USE, <close_table, >close_table
        byt <do_GO, >do_GO, <do_TOP, >do_TOP, <do_BOTTOM, >do_BOTTOM, <do_SKIP, >do_SKIP
        byt <append_blank, >append_blank, <do_REPLACE, >do_REPLACE, <do_DELETE, >do_DELETE, <do_RECALL, >do_RECALL
        byt <do_COMMIT, >do_COMMIT, <do_INDEX, >do_INDEX, <do_SETINDEX, >do_SETINDEX, <close_index, >close_index
        byt <do_SEEK, >do_SEEK, <reindex, >reindex, <do_ORDER, >do_ORDER, <do_SETTING, >do_SETTING
        byt <do_FILTER, >do_FILTER, <do_LOCATE, >do_LOCATE, <do_CONTINUE, >do_CONTINUE, <do_SETFOUND, >do_SETFOUND
        byt <do_PACK, >do_PACK, <op_lvar, >op_lvar, <op_lstore, >op_lstore, <op_laddi, >op_laddi
        byt <do_LREF, >do_LREF, <do_ONCE, >do_ONCE, <do_OPT, >do_OPT, <do_FIELD, >do_FIELD
        byt <do_AREA, >do_AREA, <do_SELECT, >do_SELECT, <do_ALIAS, >do_ALIAS, <do_CLOSEALL, >do_CLOSEALL
        byt <do_PRINTER, >do_PRINTER, <do_SAYAT, >do_SAYAT, <do_ROUTE, >do_ROUTE, <do_DIM, >do_DIM
        byt <do_ELEM, >do_ELEM, <do_ESTORE, >do_ESTORE, <do_EREF, >do_EREF, <do_GETVAL, >do_GETVAL
        byt <do_MACRO, >do_MACRO, <do_KEYBOARD, >do_KEYBOARD, <do_SETKEY, >do_SETKEY, <do_FILES, >do_FILES
        byt <do_RELATION, >do_RELATION, <do_CALLV, >do_CALLV, <do_RUN, >do_RUN
        byt <do_SEQ, >do_SEQ, <do_SEQEND, >do_SEQEND, <do_BREAK, >do_BREAK
}
// (see all_functions())
#pragma code(ghost)
__noinline void all_ops() {
    do_QUIT();
    do_INT();
    do_INTW();
    do_NUM();
    do_TEXT();
    do_TRUE();
    do_FALSE();
    do_VAR();
    do_STORE();
    do_PRIVATE();
    do_PUBLIC();
    parameters();
    do_REF();
    jump();
    do_JF();
    do_AND();
    do_OR();
    do_ADD();
    do_SUB();
    do_MUL();
    do_DIV();
    do_MOD();
    do_NEG();
    do_NOT();
    do_COMPARE();
    do_IN();
    do_CALL();
    do_CALLV();
    do_RUN();
    do_SEQ();
    do_SEQEND();
    do_BREAK();
    do_DO();
    do_RETURN();
    do_FUNC();
    do_PRINT();
    do_NL();
    do_SPC();
    do_POP();
    do_ADDI();
    do_DUP();
    do_FORTEST();
    do_TESTCALL();
    do_AT();
    do_PRINTER();
    do_SAYAT();
    do_DIM();
    do_ELEM();
    do_ESTORE();
    do_EREF();
    do_GETVAL();
    do_ROUTE();
    do_GET();
    read_gets();
    do_BOX();
    do_CLEARBOX();
    do_CLS();
    do_PROMPT();
    menu();
    do_WAIT();
    do_KEYBOARD();
    do_FILES();
    do_RELATION();
    do_SETKEY();
    do_USE();
    close_table();
    do_GO();
    do_TOP();
    do_BOTTOM();
    do_SKIP();
    append_blank();
    do_REPLACE();
    do_DELETE();
    do_RECALL();
    do_COMMIT();
    do_INDEX();
    do_MACRO();
    do_SETINDEX();
    close_index();
    do_SEEK();
    reindex();
    do_ORDER();
    do_SETTING();
    do_FILTER();
    do_LOCATE();
    do_CONTINUE();
    do_SETFOUND();
    do_PACK();
    do_LADDI();
    do_LREF();
    do_ONCE();
    do_FIELD();
    do_AREA();
    do_SELECT();
    do_ALIAS();
    do_CLOSEALL();
    do_OPT();
}
#pragma code(code)

void run() {
    do {
        // On to the next instruction, and to the next, as long as they are fast ones. The others come back here
        __asm volatile { jsr op_next }
        if (op == 255) all_ops();
    } while (!run_ends);
    run_ends = false;
}

// ketch.py finds the text and writes the address of the p-code behind it
__export byte header[] = {'K', 'E', 'T', 'C', 'H', 'R', 'T', VERSION, 0, 0};

#pragma optimize(push)
#pragma optimize(size, outline)
#pragma code(p1code)
#pragma data(p1data)
#define TELL tell_simple
#include "report.h"
#undef TELL
#pragma code(p3code)
#pragma data(p3data)
#define TELL tell_files
#define LINES_ON_DISK
#include "report.h"
#pragma data(data)
// What is only needed at the start: in KETCH.OPEN too
word restart;                           // what is below this is needed for a second RUN
#pragma code(p1code)
__noinline void start_up() {
    memset((char*)0x0400, 0, 0x0400);                   // (only the section "bss" is clear by itself; this is "low")
    base = pcode;
    word far_from = *(const word*)(base + 6), far_end = *(const word*)(base + 4);
    names_at = *(const word*)(base + 8);
    const byte* h = base + 10 + 4 * (word)base[3];
    files_n = h[0];
    files_stay = h[1];
    file_stamp = *(const word*)(h + 2);
    source_files = (const SourceFile*)(h + 6);
    // A small table is only kept in memory as a whole if the biggest file fits beside it
    for (byte k = 0; k < MAX_FILES; k++) p_hi[k] = p_lo[k] = 0;
    stay_end = start_of(files_stay);
    text_room = 1024;
    for (byte k = files_stay; k < files_n; k++) {
        word size = size_of(k) + 512;
        if (size > text_room) text_room = size;
    }
    // ... and not if more tables are coming, and their indexes: it would only have to go again
    if (h[4] > 1) text_room += 2048;
    // What is behind the code: line tables and names, the font, and the code for $D000
    const char* font = (const char*)base + far_end;
    char* ram_free = (char*)&RamDataEnd;
    bool room = far_end - far_from <= (char*)0xdc00 - ram_free;     // for the tables, there too
    far_at = room ? (word)ram_free - far_from : (word)base;
    text_start = (char*)base + (room ? far_from : far_end);
    restart = (word)text_start;
    text_top = text_start;
    text_end = (char*)TEXT_END;
    clear_area();
    for (byte k = 0; k < MAX_AREAS; k++) a_alias[k] = NO_ALIAS;
#ifdef TEXT_ONLY
    put(14);
#else
    // init() first: it makes interrupts safe while the ROMs are switched off, as they are when
    // the font is moved to its place. The other way round the C64 crashed.
    // After RUN of a program all is there: only clear, because init() switches the screen off for a moment.
    if (font_there == 2) Console::clear(WHITE, BLUE);
    else Console::init(WHITE, BLUE, BLUE);
#endif
    if (font_there != 1) {                              // (texts will be written over all this)
        char m = mmap_set(MMAP_RAM);
        // (memcpy: Oscar64 made a loop of this that forgot to go on to the next 256 bytes)
        if (!font_there) memcpy((char*)0xd000, font + 1024, ram_free - (char*)0xd000);
        if (room) memcpy(ram_free, text_start, font - text_start);
        mmap_set(m);
        if (!font_there) { Console::load_font(font); vT[TODAY] = 'D'; vD[TODAY] = 0; set(TODAY, 0); }
        font_there = 1;
    }
    byte i = 0;
    do { bind[i] = 0; COLOURS[i] = COLOURS[256 + i] = 0; i++; } while (i);                 // (only the section "bss" is clear by itself)
    pr_dev = 4;
    kb_n = kb_at = 0;
    run_ends = false;
    route = TO_SCREEN;
    colours = WHITE << 4 | BLUE;
    get_colours = GET_FG << 4 | GET_BG;
    for (byte i = 0; i < PR_MAX; i++) PR_LINE[i] = ' ';
    sp = 0;
    vtop = STACK_CELLS;
    ptop = NONE;
    make_locals(base[12], 0, 0);                        // those of the main program
}
#pragma code(code)

#pragma optimize(pop)
__noinline void report() {
    byte e = err_code;
    err_code = 0;
    if (e) {
        bool files = far(source_files[0].name) != 0;
        bool there = load_part(files ? PART_BIG : PART_OPEN);
        err_code = e;
        if (there) { if (files) tell_files(); else tell_simple(); }
        else { print("\rError "); print_word(e); print(" in place "); print_word(err_at); put(13); }
        err_code = 0;
    }
    stopped = false;
}

// (A function of its own: see select_area())
__noinline void init_tables() {
    tab.init();
    index.init();
}

int main() {
    device = *(volatile byte*)0xba;
    if (device < 8) device = 8;
    err_code = 0;
    *(volatile byte*)1 = 0x36;                          // BASIC off: RAM from here to $CFFF
    mmap_trampoline();                                  // interrupts are safe from here on
    // At a second RUN another part can be in the slot. Without this one nothing works
    memset(state_memory, 0, STATE_SIZE);       // (only the section "bss" is clear by itself)
    init_tables();
    if (!load_part(PART_OPEN)) goto back;
    byte n = font_there == 2 ? RUN_TEXT[0] : 0;
    start_up();
    if (n) { result_text(0, RUN_TEXT + 1, n); sp = run_args = 1; }
    if (pcode[0] != 'K' || pcode[1] != 'P' || pcode[2] != VERSION) {
        print("Wrong p-code version\r");
    } else {
        ip = pcode + *(const word*)(pcode + 10);
        run();
        *(volatile byte*)0xd015 = 0;                    // no sprites any more
        // QUIT, the end or an error: changes are saved in every case
        report();
        finish();
        report();
    }
    print("\rPress a key");
back:
    // Capitals and graphics again, as BASIC has them, would make the text on the screen unreadable:
    // so first let the user read it.
    *(volatile byte*)0xc6 = 0;                          // forget keys typed before
    __asm volatile {
    w1: jsr 0xffe4
        beq w1
    }
#ifndef TEXT_ONLY
    Console::shutdown();
#endif
    __asm volatile {
        lda #142
        jsr 0xffd2
        lda #147
        jsr 0xffd2
    }
    // Back to BASIC. It must start again, because its memory was used. The program is still there:
    // tell BASIC where it ends, so that RUN works again (not if it goes up to BASIC's own end).
    // (If it goes too far for that, tell less: BASIC only writes there if somebody uses its variables)
    word end = restart > 0x9f00 ? 0x9f00 : restart;
    bool keep = restart != 0;
    *(volatile byte*)0xfb = (byte)end;
    *(volatile byte*)0xfc = end >> 8;
    *(volatile byte*)0xfd = keep;
    __asm volatile {
        sei
        lda #0x37
        sta 1
        cli
        jsr 0xe453                  // vectors
        jsr 0xe3bf                  // variables
        ldx #0xfb
        txs
        lda 0xfd
        beq w1
        lda 0xfb
        sta 0x2d
        lda 0xfc
        sta 0x2e
        jsr 0xa659                  // CLR
        jmp 0xe386                  // READY.
    w1: jsr 0xa644                  // NEW
        jmp 0xe386
    }
    return 0;
}
