// printer.h - KETCH.PRINT: the printer, or a text file instead of it. Part of ketch.cpp.
//
// What is printed is first put together in PR_LINE, by to_printer(); this part, in the slot, only sends whole lines. So
// @ ... SAY can go back in a line, and a line that is printed doesn't need a drive and a printer at the same time.
//
// THE PRINTER. Device 4 (or 5) with secondary address 7, capitals and small letters: Commodore's own printers know that,
// and so do the interfaces for other printers, the 1541 Ultimate and VICE. It gets PETSCII, letters without their
// accents, and nothing that only some of them know. So EJECT is done with empty lines: many have no form feed.
// THE FILE is a text for the PC: UTF-8, CR LF, and a form feed for EJECT.
#pragma code(p6code)
#pragma data(p6data)

static const byte LFN_PRINT = 13;       // (6 to 12 are for merging big indexes; also the secondary address of the file)
static const byte PAGE = 66;            // lines on a page: 11 inch

// CP437 from 128 on: the nearest character that every printer has, and its number in Unicode
static const char PLAIN[129] =
    "CueaaaaceeeiiiAAEaAooouuyOUcLYPfaiounNao\?--24!<>###|++++++|+++++"
    "++++-++++++++-+++++++++++++#####\?s\?\?\?\?\?\?\?\?\?\?\?\?\?\?=+><\?\?/=o..\?n2# ";
static const word UNICODE[128] = {
    0xc7, 0xfc, 0xe9, 0xe2, 0xe4, 0xe0, 0xe5, 0xe7, 0xea, 0xeb, 0xe8, 0xef, 0xee, 0xec, 0xc4, 0xc5,
    0xc9, 0xe6, 0xc6, 0xf4, 0xf6, 0xf2, 0xfb, 0xf9, 0xff, 0xd6, 0xdc, 0xa2, 0xa3, 0xa5, 0x20a7, 0x192,
    0xe1, 0xed, 0xf3, 0xfa, 0xf1, 0xd1, 0xaa, 0xba, 0xbf, 0x2310, 0xac, 0xbd, 0xbc, 0xa1, 0xab, 0xbb,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556, 0x2555, 0x2563, 0x2551, 0x2557, 0x255d, 0x255c, 0x255b, 0x2510,
    0x2514, 0x2534, 0x252c, 0x251c, 0x2500, 0x253c, 0x255e, 0x255f, 0x255a, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256c, 0x2567,
    0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256b, 0x256a, 0x2518, 0x250c, 0x2588, 0x2584, 0x258c, 0x2590, 0x2580,
    0x3b1, 0xdf, 0x393, 0x3c0, 0x3a3, 0x3c3, 0xb5, 0x3c4, 0x3a6, 0x398, 0x3a9, 0x3b4, 0x221e, 0x3c6, 0x3b5, 0x2229,
    0x2261, 0xb1, 0x2265, 0x2264, 0x2320, 0x2321, 0xf7, 0x2248, 0xb0, 0x2219, 0xb7, 0x221a, 0x207f, 0xb2, 0x25a0, 0xa0,
};

// An empty line
static void pr_blank() {
    for (byte i = 0; i < PR_MAX; i++) PR_LINE[i] = ' ';
    pr_len = 0;
    pr_col = 0;
}

static char pr_out[68] = {0};           // what is sent together (with a value: then it is in the slot too)
static byte pr_n = 0;

// Something is wrong with the printer: it must not be used again when the program ends
static void no_more() {
    pr_len = 0;
    if (pr_open) krnio_close(LFN_PRINT);
    pr_open = false;
}

static void pr_flush() {
    if (pr_n && !stopped) {
        Dbf::serial_write(LFN_PRINT, pr_out, pr_n);
        if (!pr_dev) {}
        else if (krnio_status() & KRNIO_NODEVICE) {
            *(volatile byte*)0x90 = 0;                  // (else the drive seems to be gone too)
            no_more();
            error(ERR_PRINTER);
        }
    }
    pr_n = 0;
}
static void pr_send(char c) {
    if (pr_n == sizeof(pr_out)) pr_flush();
    pr_out[pr_n++] = c;
}

// One character in the code of the printer, or of the PC
static void pr_char(char c) {
    if (!pr_dev) {
        if (c < 0x80) { pr_send(c); return; }
        word u = UNICODE[c - 0x80];
        if (u < 0x800) pr_send(0xc0 | (byte)(u >> 6));
        else {
            pr_send(0xe0 | (byte)(u >> 12));
            pr_send(0x80 | ((byte)(u >> 6) & 63));
        }
        pr_send(0x80 | ((byte)u & 63));
        return;
    }
    if (c >= 0x80) c = PLAIN[c - 0x80];
    if (c >= 'a' && c <= 'z') c -= 32;
    else if (c >= 'A' && c <= 'Z') c += 128;
    else if (c == '_') c = 0xa4;
    else if (c == '{') c = '(';
    else if (c == '}') c = ')';
    else if (c == '|') c = 0xdd;
    else if (c == '\\') c = '/';
    else if (c == '`') c = 39;
    else if (c == '~') c = '-';
    pr_send(c);
}

// The printer or the file is ready to be written to
static bool pr_ready() {
    if (pr_open) return true;
    if (stopped) return false;
    if (pr_dev) {
        krnio_setnam("");
        pr_open = krnio_open(LFN_PRINT, pr_dev, 7);
        if (!pr_open) error(ERR_PRINTER);
        return pr_open;
    }
    char name[26];
    name[0] = '0'; name[1] = ':';
    byte n = 2;
    for (byte i = 0; i < 17; i++) {
        char c = ram_byte(0xffe0 + i);
        if (!c) break;
        name[n++] = c;
    }
    name[n] = 0;
    Dbf::command_ready(device);
    scratch(name + 2);
    name[n] = ','; name[n + 1] = 'S'; name[n + 2] = ','; name[n + 3] = 'W'; name[n + 4] = 0;
    krnio_setnam(name);
    pr_open = krnio_open(LFN_PRINT, device, LFN_PRINT);
    if (!pr_open || tab.drive_status(nullptr, 0) != 0) {
        no_more();
        disk_error();
        return false;
    }
    return true;
}

// The line goes out, and the next one begins
static void pr_next() {
    if (!pr_ready()) return;
    // (blanks at the end are left out)
    byte n = pr_len;
    while (n && ram_byte(0xff40 + n - 1) == ' ') n--;
    byte i = 0;
    if (pr_lead && pr_dev) {
        // (a line that doesn't begin with a blank comes a line lower)
        if (n && ram_byte(0xff40) != ' ') { pr_send(13); pr_down = 1; }
        else if (n) i = 1;
        pr_lead = false;
    }
    for (; i < n; i++) pr_char(ram_byte(0xff40 + i));
    pr_send(13);
    if (!pr_dev) pr_send(10);
    pr_flush();
    pr_blank();
    pr_row++;
}

static void pr_eject() {
    if (pr_len) pr_next();
    if (pr_row && pr_ready()) {
        if (!pr_dev) { pr_send(12); pr_flush(); }
        else while ((pr_row + pr_down) % PAGE && !stopped) pr_next();
    }
    pr_row = 0;
    pr_col = 0;
    pr_down = 0;
}

static void pr_close() {
    if (pr_len) pr_next();
    if (!pr_open) return;
    pr_open = false;
    krnio_close(LFN_PRINT);
    if (!pr_dev && tab.drive_status(nullptr, 0) >= 20) disk_error();        // (a full disk shows now)
}

// ---- The functions for arrays (here because there is room, and a list can use them while it is printed)

// From cell f to t: first the number to begin with (1), then how many (all), if they were given. Leaves the first
// cell in a_from, returns how many there are
static byte a_from = 0;
static byte part_of(byte x, byte f, byte n) {
    int from = arg_n > f ? int_of(x + f) : 1, many = arg_n > n ? int_of(x + n) : 255;
    if (stopped) return 0;
    if (vT[x] != 'A') { error(ERR_TYPE); return 0; }
    if (from < 1 || from > vD[x] || many < 1) return 0;
    a_from = v0[x] + (byte)from - 1;
    int most = vD[x] - from + 1;
    return (byte)(many > most ? most : many);
}

// Is cell a smaller than b? (Above the stack, because compare() changes them)
static bool smaller(byte a, byte b) {
    copy_cell(sp, a);
    copy_cell(sp + 1, b);
    rx = sp; ry = sp + 1;
    compare(OP_LT);
    return !stopped && v0[sp];
}

// Shell sort: each round puts elements in order that are a step apart, the last round step 1
static void sort_cells(byte n) {
    bool own = exact_on;
    exact_on = true;                                    // (else "Smith" and "Sm" would be the same)
    for (byte step = n >> 1; step; step >>= 1)
        for (byte i = step; i < n && !stopped; i++) {
            copy_cell(sp + 2, a_from + i);
            byte k = i;
            while (k >= step && smaller(sp + 2, a_from + k - step)) {
                copy_cell(a_from + k, a_from + k - step);
                k -= step;
            }
            copy_cell(a_from + k, sp + 2);
        }
    exact_on = own;
}

static void arrays(byte what, byte x) {
    byte n = 0, r = 0;
    // (the last cells of the arguments, or above: free for use from sp on)
    if (what == F_AFILL) {
        n = part_of(x, 2, 3);
        for (byte i = 0; i < n; i++) copy_cell(a_from + i, x + 1);
    } else if (what == F_ASCAN) {
        n = part_of(x, 2, 3);
        for (byte i = 0; i < n && !r && !stopped; i++) {
            if (vT[a_from + i] != vT[x + 1]) continue;
            copy_cell(sp, a_from + i);
            copy_cell(sp + 1, x + 1);
            rx = sp; ry = sp + 1;
            compare(OP_EQ);
            if (v0[sp]) r = a_from + i - v0[x] + 1;
        }
    } else if (what == F_ASORT) {
        n = part_of(x, 1, 2);
        if (n) sort_cells(n);
    } else if (what == F_ACOPY) {
        // the first element in the other array, and what there is room for
        int to = arg_n > 4 ? int_of(x + 4) : 1;
        if (vT[x + 1] != 'A') { error(ERR_TYPE); return; }
        byte most = to < 1 || to > vD[x + 1] ? 0 : vD[x + 1] - (byte)to + 1;
        byte b = v0[x + 1] + (byte)to - 1;
        n = part_of(x, 2, 3);
        if (n > most) n = most;
        for (byte i = 0; i < n; i++) copy_cell(b + i, a_from + i);
    } else {
        n = part_of(x, 1, 9);
        if (!n) { error(ERR_ELEMENT); return; }
        byte last = a_from + n - 1;
        if (what == F_ADEL) for (byte c = a_from; c < last; c++) copy_cell(c, c + 1);
        else for (byte c = last; c > a_from; c--) copy_cell(c, c - 1);
        vT[what == F_ADEL ? last : a_from] = 'U';
    }
    if (!stopped) set_int(x, r);
}

// GLIDE(letters, columns, lines, step, bottom): every letter whose line isn't 0 goes down by step points. A letter is a
// tile of one cell, two characters wide: its first half full, its second half the letter in reverse. The colours are those
// that the cells have. One that would come below bottom is taken away, and its line becomes 0.
// For speed: the numbers are read from the cells as they are, so they must be whole ones from 0 to 200.
static void glide(byte x) {
    byte step = place(x + 3, 9), bottom = place(x + 4, 201);
    if (stopped) return;
    if (vT[x] != 'A' || vT[x + 1] != 'A' || vT[x + 2] != 'A' || vD[x + 1] < vD[x] || vD[x + 2] < vD[x]) { error(ERR_TYPE); return; }
    for (byte i = 0; i < vD[x]; i++) {
        byte c = v0[x + 2] + i, y = v0[c], t = v0[x] + i;
        if (vT[c] != 'N' || !y || vT[t] != 'C') continue;
        // g: what is written, first the blank lines above the tile
        byte g[18];
        byte ny = y + step, n = step + 8, ch = text_of(t)[0] & 0x7f;
        for (byte r = 0; r < step; r++) g[r] = 0;
        char old = mmap_set(MMAP_RAM);                  // the font is under the I/O chips
        #pragma unroll(full)
        for (byte r = 0; r < 8; r++) g[step + r] = ~(((const byte*)SOFT80_FONT_ADDR + r * 128)[ch] >> 4);
        mmap_set(old);
        if (ny + 8 > bottom) { ny = 0; for (byte r = 0; r < n; r++) g[r] = 0; }
        v0[c] = ny;
        // p: the cell, b: the line in it. (Writing goes to the RAM below the KERNAL)
        byte* p = (byte*)(SOFT80_BITMAP + ((word)(y & 0xf8) << 5) + ((word)(y & 0xf8) << 3) + ((word)(v0[v0[x + 1] + i] & 0xfe) << 2));
        byte b = y & 7;
        for (byte r = 0; r < n; r++) {
            p[b] = g[r];
            if (++b == 8) { b = 0; p += 320; }
        }
    }
    set_int(x, 0);
}

#define FILE_NAME print_name
#define INDEX_MEMORY no_index2
#include "filename.h"

// what: PR_NEXT ...; F_PROW ...: a function, its result goes to cell x; below 16 a setting: which one, and 8 for on.
// The others find what they need below cell x, the top of the stack
static void printing(byte what, byte x) {
    switch (what) {
    case F_PROW: set_int(x, pr_row); break;
    case F_PCOL: set_int(x, pr_col); break;
    case F_SETPRC:
        pr_row = place(x, 255);
        pr_col = place(x + 1, PR_MAX);
        set_logical(x, true);
        break;
    case PR_NEXT: pr_next(); break;
    case PR_AT: {
        sp -= 2;
        byte r = place(sp, 255), c = place(sp + 1, PR_MAX);
        if (stopped) break;
        if (r < pr_row) pr_eject();
        while (pr_row < r && !stopped) pr_next();
        pr_col = c;
        route = TO_PRINTER;
        break;
    }
    case PR_EJECT: pr_eject(); break;
    case PR_FILE: {
        char name[17];
        sp--;
        pr_close();
        if (stopped || !print_name(sp, ".PRN", name)) return;
        for (byte i = 0; i < 17; i++) ((volatile char*)0xffe0)[i] = name[i];
        pr_dev = 0;
        pr_row = 0;
        pr_ready();                                     // (a mistake shows here, and not at the first line)
        break;
    }
    case PR_LPT1: case PR_LPT2:
        pr_close();
        pr_dev = what - PR_LPT1 + 4;
        pr_row = 0;
        break;
    case PR_END: pr_close(); break;
    case F_ISPRINTER: {
        // A drive on the bus answers for a printer too, until a character is sent. That is the first blank of the next
        // line: every code that printers should ignore is printed by one or another (VICE makes a dot of 0)
        bool there = true;
        if (pr_dev && !pr_lead) {
            there = pr_open;
            if (!there) { krnio_setnam(""); there = krnio_open(LFN_PRINT, pr_dev, 7); }
            if (there) {
                char c = ' ';
                Dbf::serial_write(LFN_PRINT, &c, 1);
                there = !(krnio_status() & KRNIO_NODEVICE);
                pr_lead = there;
                *(volatile byte*)0x90 = 0;
                if (!pr_open) krnio_close(LFN_PRINT);
            }
        }
        set_logical(x, there);
        break;
    }
    case F_AFILL: case F_ASCAN: case F_ASORT: case F_ACOPY: case F_ADEL: case F_AINS: arrays(what, x); break;
    case F_GLIDE: glide(x); break;
    default: {
        byte bit = what & 7;
        out_set &= ~bit;
        if (what & 8) out_set |= bit;
    }
    }
}
#pragma code(code)
#pragma data(data)
