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
    default: {
        byte bit = what & 7;
        out_set &= ~bit;
        if (what & 8) out_set |= bit;
    }
    }
}
#pragma code(code)
#pragma data(data)
