// textfile.h - KETCH.TEXT: COPY TO and APPEND FROM with SDF or DELIMITED. Part of ketch.cpp.
// The compiler only puts it on the disk of a program that needs it. It also makes the loops: text_copy() and text_append() in ketch.py.
// The characters stay as they are in the table: code page 437.
#pragma code(p11code)
#pragma data(p11data)

static const byte LFN_TEXT = 6;
enum { T_READ, T_WRITE, T_PUT, T_GET, T_KEEP, T_END, T_ENDWRITE };
#define FILE_NAME text_name
#define INDEX_MEMORY no_index3
#define INDEX_CAP no_cap3
#include "filename.h"

static void text_open(byte x, bool writes) {
    char name[26];
    if (!fields_n) { error(ERR_NO_TABLE); return; }
    if (!text_name(x, ".TXT", name + 2)) return;
    if (writes) { name[0] = '0'; name[1] = ':'; strcat(name, ",P,W"); }     // (type P, as tables)
    tab.park();                                         // (a 1541 can have three files open)
    index.release();
    krnio_close(LFN_TEXT);                              // (still open after an error in the loop)
    krnio_setnam(writes ? name : name + 2);
    if (krnio_open(LFN_TEXT, device, LFN_TEXT) && tab.drive_status(nullptr, 0) == 0) return;
    krnio_close(LFN_TEXT);
    disk_error();
}

// One line of the file is a record. It goes into the memory of the selected table, as if it was one of that
static bool t_end = false;              // the line ends here
static char t_next() {
    if (t_end || krnio_pstatus[LFN_TEXT]) { t_end = true; return 0; }
    char c = (char)__asm volatile {
        jsr $ffcf                       // CHRIN. (krnio_chrin() would stand in the part that is always in memory)
        sta accu
    };
    krnio_pstatus[LFN_TEXT] = krnio_status();
    if (c == 26) krnio_pstatus[LFN_TEXT] = KRNIO_EOF;
    if (c == 13 || c == 10 || c == 26) { t_end = true; return 0; }
    return c;
}
// The n characters in line[] into field i, a number, date or logical value. What isn't one leaves it empty
static void t_field(byte i, byte n, byte x) {
    const Dbf::FieldDesc& d = Dbf::fields[i];
    char* to = Dbf::rec_buf + d.offset;
    byte len = d.length, k = 0;
    while (n && line[n - 1] == ' ') n--;
    while (k < n && line[k] == ' ') k++;
    if (k == n) return;
    if (d.type == 'N') {
        if (scan_number(line + k, n - k, x) != 255 && format(x, d.decimals) <= len) put_field(i, x);
    } else if (d.type == 'L') {
        char c = line[k] & 0xdf;
        if (c == 'T' || c == 'Y') *to = 'T';
        if (c == 'F' || c == 'N') *to = 'F';
    } else {
        byte m = 0;                                     // 20261231; also 2026-12-31
        for (; k < n; k++) if (line[k] >= '0' && line[k] <= '9') line[m++] = line[k];
        if (m != 8) return;
        for (byte i = 0; i < 8; i++) line[i] -= '0';
        word year = (line[0] * 10 + line[1]) * 100 + line[2] * 10 + line[3];
        byte month = line[4] * 10 + line[5], day = line[6] * 10 + line[7];
        byte last = 30 + ((month + (month >> 3)) & 1);
        if (month == 2) last = (year & 3) || (year % 100 == 0 && year % 400) ? 28 : 29;
        if (!year || !month || month > 12 || !day || day > last) return;
        for (byte i = 0; i < 8; i++) to[i] = line[i] + '0';
    }
}
// x + 1: the character around texts, a blank between the fields, or nothing for fixed columns. False: that was the last line
static bool text_get(byte x) {
    char mark = vD[x + 1] ? text_of(x + 1)[0] : 0, sep = mark == ' ' ? ' ' : ',';
    *(volatile byte*)0xd015 = 0;                        // no sprites: see serial_write()
    if (!krnio_chkin(LFN_TEXT)) return false;
    char c = 0;
    while (!c && !krnio_pstatus[LFN_TEXT]) { t_end = false; c = t_next(); }      // (LF after CR, and empty lines)
    bool got = c != 0;
    if (got) {
        memset(Dbf::rec_buf, ' ', tab.hdr.record_bytes);
        for (byte i = 0; i < fields_n; i++) {
            byte n = 0, len = Dbf::fields[i].length;
            char type = Dbf::fields[i].type;
            char* to = Dbf::rec_buf + Dbf::fields[i].offset;
            if (type == 'L') *to = '?';
            if (t_end) continue;
            if (type != 'C') { to = line; if (mark) len = 80; }         // (a text goes into the record at once)
            if (!mark) {
                while (n < len && !t_end) { to[n++] = c; c = t_next(); }
            } else {
                bool in = c == mark && mark != ' ';
                if (in) c = t_next();
                while (!t_end) {
                    if (in && c == mark) { c = t_next(); in = c == mark; if (!in) continue; }      // (twice: one of them is in the text)
                    else if (!in && c == sep) break;
                    if (n < len) to[n++] = c;
                    c = t_next();
                }
                if (!t_end) c = t_next();
            }
            if (type != 'C') t_field(i, n, x + 1);
        }
        while (!t_end) t_next();
    }
    krnio_clrchn();
    tab.invalidate();                                   // (the record that was there must be read again)
    return got;
}

static byte t_n = 0;
static void t_put(char c) {
    line[t_n++] = c;
    if (t_n == 80) { Dbf::serial_write(LFN_TEXT, line, t_n); t_n = 0; }
}
// The record as a line. x: the numbers of the names of fields, none: all of them; x + 1: as in text_get()
static void text_put(byte x) {
    char mark = vD[x + 1] ? text_of(x + 1)[0] : 0;
    byte n = vD[x] ? vD[x] : fields_n;
    t_n = 0;
    for (byte i = 0; i < n; i++) {
        byte f = vD[x] ? field_of(text_of(x)[i]) : i;
        if (f == 255) { error(ERR_NOFIELD); return; }
        const char* s = Dbf::rec_buf + Dbf::fields[f].offset;
        char type = Dbf::fields[f].type;
        byte len = Dbf::fields[f].length;
        if (mark) {
            if (i) t_put(',');
            while (len && s[len - 1] == ' ') len--;
            while (len && *s == ' ') { s++; len--; }
            if (type == 'C') t_put(mark);
        }
        for (; len; len--) {
            char c = *s++;
            if (type == 'L') c = c == 'T' || c == 't' || c == 'Y' || c == 'y' ? 'T' : 'F';
            if (mark && c == mark) t_put(c);
            t_put(c);
        }
        if (mark && type == 'C') t_put(mark);
    }
    t_put(13);
    t_put(10);
    Dbf::serial_write(LFN_TEXT, line, t_n);
}
static void text_close(byte x, bool writes) {
    char eof = 26;
    if (writes) Dbf::serial_write(LFN_TEXT, &eof, 1);
    krnio_close(LFN_TEXT);
    if (!writes || stopped || tab.drive_status(nullptr, 0) == 0) return;
    // the disk is full: take away what is there. (The message must stay)
    char keep[40], name[17];
    strcpy(keep, tab.last_status());
    if (text_name(x, ".TXT", name)) scratch(name);
    strcpy((char*)tab.last_status(), keep);
    disk_error();
}
// _TEXTFILE(a, b, what)
__noinline static void text_file() {
    byte x = sp - 3;
    bool more = false;
    switch (v0[x + 2]) {
    case T_READ: text_open(x, false); break;
    case T_WRITE: text_open(x, true); break;
    case T_PUT: text_put(x); break;
    case T_GET: more = text_get(x); break;
    case T_KEEP: Dbf::serial_write(DBF_LFN_WRITE, Dbf::rec_buf, tab.hdr.record_bytes); break;     // (into the file of APPEND_BEGIN)
    case T_END: text_close(x, false); break;
    case T_ENDWRITE: text_close(x, true); break;
    }
    set_logical(x, more);
    sp = x + 1;
}
#pragma code(code)
#pragma data(data)
