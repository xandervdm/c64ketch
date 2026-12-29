// files.h - KETCH.FILES: making, erasing and renaming tables, ADIR(); KETCH.COPY: COPY TO and APPEND FROM. Part of ketch.cpp.
//
// The compiler makes the loops (COPY TO, APPEND FROM); here is what happens for one record. A new file has the number of
// its records in front, and can only be written from start to end: so the records are counted first.

// (the numbers are in compiler/ketch.py too: FILES)
enum { NEW_FIELDS, NEW_FROM, NEW_SAME, NEW_LIST, FILE_ERASE, FILE_RENAME, FILE_COPY, FILE_ADIR_, FILE_THERE,       // KETCH.FILES
       COPY_BEGIN, COPY_RECORD, COPY_END, APPEND_BEGIN, APPEND_RECORD, APPEND_END };                    // KETCH.COPY
static const word FILES_ROOM = sizeof(Dbf::FieldDesc) * DBF_MAX_FIELDS;       // at text_top: a list of fields, or a record
#define NEW_F ((Dbf::FieldDesc*)text_top)

#pragma code(p7code)
#pragma data(p7data)

#define FILE_NAME new_name
#define INDEX_MEMORY new_no_index
#define INDEX_CAP new_no_cap
#include "filename.h"

byte nf_n = 0;                          // the fields of the new table; they stand at text_top. (With a value: so it is in this part)

static void bad_table() { error(fields_n ? ERR_ARGS : ERR_NO_TABLE); }
static word record_bytes() { word n = 1; for (byte i = 0; i < nf_n; i++) n += NEW_F[i].length; return n; }

// Add fields: a name of capitals, a 0, the type, the length, the decimals; and the next
static void add_fields(const char* s, byte n) {
    while (n && !stopped) {
        Dbf::FieldDesc* f = NEW_F + nf_n++;
        memset((char*)f, 0, sizeof(Dbf::FieldDesc));
        byte i = 0;
        while (s[i]) { f->name[i] = s[i]; i++; }
        f->type = s[i + 1];
        f->length = s[i + 2];
        f->decimals = s[i + 3];
        if (nf_n > DBF_MAX_FIELDS || Dbf::check_field(*f) != Dbf::OK) { nf_n = 0; bad_table(); }
        s += i + 4;
        n -= i + 4;
    }
}

// The number that stands in field f of the record
static byte small_number(byte f) {
    const char* s = Dbf::rec_buf + Dbf::fields[f].offset;
    byte v = 0;
    for (byte i = 0; i < Dbf::fields[f].length; i++) if (s[i] >= '0' && s[i] <= '9') v = v * 10 + (s[i] - '0');
    return v;
}

// CREATE ... FROM: every record of the selected table is a field: its name, type, length and decimals
static void fields_from() {
    if (fields_n < 4) { bad_table(); return; }
    word count = tab.record_count();
    for (word r = 0; r < count && !stopped; r++) {
        if (tab.read_record(r) != Dbf::OK) { disk_error(); return; }
        if (tab.is_deleted()) continue;
        char d[15];
        const char* s = Dbf::rec_buf + Dbf::fields[0].offset;
        byte i = 0;
        while (i < 10 && i < Dbf::fields[0].length && s[i] > ' ') { d[i] = s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]; i++; }
        d[i] = 0;
        char t = Dbf::rec_buf[Dbf::fields[1].offset] & 0xdf;
        d[i + 1] = t;
        d[i + 2] = t == 'D' ? 8 : t == 'L' ? 1 : small_number(2);
        d[i + 3] = t == 'N' ? small_number(3) : 0;
        add_fields(d, i + 4);
    }
}

// The new file, with its header. True: it is there, and records can be written
static bool begin_file(const char* name, word count) {
    if (stopped) return false;
    tab.park();                                 // (a 1541 can have three files open)
    if (tab.start_file(name, device, NEW_F, nf_n, count) == Dbf::OK) return true;
    disk_error();
    return false;
}
static void end_file(const char* name) {
    if (stopped || tab.end_file() == Dbf::OK) return;
    // the disk is full: take away what is there. (The message must stay)
    char keep[40];
    strcpy(keep, tab.last_status());
    scratch(name);
    strcpy((char*)tab.last_status(), keep);
    disk_error();
}

// COPY STRUCTURE EXTENDED: a table that tells what the fields of this one are
static void write_list(const char* name) {
    static const char four[] = "FIELD_NAME\0C\x0a\x00" "FIELD_TYPE\0C\x01\x00" "FIELD_LEN\0N\x03\x00" "FIELD_DEC\0N\x03";
    nf_n = 0;
    add_fields(four, sizeof(four));
    if (!begin_file(name, fields_n)) return;
    for (byte k = 0; k < fields_n; k++) {
        char r[18];
        memset(r, ' ', 18);
        Dbf::FieldDesc* f = Dbf::fields + k;
        for (byte i = 0; f->name[i]; i++) r[i + 1] = f->name[i];
        r[11] = f->type;
        byte v = f->length;
        for (byte i = 14; v; i--) { r[i] = '0' + v % 10; v /= 10; }
        v = f->decimals;
        r[17] = '0' + v % 10;
        if (v > 9) r[16] = '1';
        Dbf::serial_write(DBF_LFN_WRITE, r, 18);
    }
    end_file(name);
}

// Is this file open, as a table or an index, in some area?
static bool is_same(const char* a, const char* b) {
    while (*a == *b) { if (!*a) return true; a++; b++; }
    return false;
}
static bool file_open(const char* name) {
    word table_at = (word)tab.name() - (word)state_memory, index_at = (word)idx_name - (word)state_memory;
    bool found = false;
    for (byte k = 0; k < MAX_AREAS; k++) {
        const char* s = state_memory;
        if (k != area) {
            if (!a_size[k]) continue;
            s = a_end[k] - a_size[k] + a_record[k] + a_fields[k];
        } else if (!fields_n) continue;
        if (is_same(s + table_at, name)) found = true;
        if (s[(word)&idx_open - (word)state_memory] && is_same(s + index_at, name)) found = true;
    }
    if (found) error(ERR_OPEN);
    return found;
}

// R0:new=old and C0:new=old: the drive does it
static void two_names(char what, byte x) {
    char from[17], to[17], cmd[40];
    if (!new_name(x, "\0\0\0", from) || !new_name(x + 1, "\0\0\0", to) || file_open(from)) return;
    strcpy(cmd, "R0:");
    cmd[0] = what;
    strcat(cmd, to);
    strcat(cmd, "=");
    strcat(cmd, from);
    if (tab.dos_command(cmd)) disk_error();
}

// The names in the directory that fit the pattern, with * and ? in it. They go to the array in cell x + 1; the result is how many
static byte dir_len = 0, dir_at = 0;
static byte dir_byte() {
    if (dir_at == dir_len) { dir_len = Dbf::serial_read(LFN_PART, line, 64); dir_at = 0; if (!dir_len) return 0; }
    return line[dir_at++];
}
static void directory(byte x, byte n) {
    char mask[17];
    if (vT[x] != 'C' || (n > 1 && vT[x + 1] != 'A')) { error(ERR_TYPE); return; }
    byte m = vD[x];
    if (m > 16) { error(ERR_FILE_NAME); return; }
    for (byte i = 0; i < m; i++) {
        mask[i] = text_of(x)[i];
        if (mask[i] >= 'a' && mask[i] <= 'z') mask[i] -= 32;
    }
    if (m == 3 && mask[0] == '*' && mask[1] == '.' && mask[2] == '*') m = 1;   // all files, also those without a point
    mask[m] = 0;
    tab.park();
    index.release();
    krnio_setnam("$");
    if (!krnio_open(LFN_PART, device, 0)) { disk_error(); return; }
    dir_len = dir_at = 0;
    dir_byte(); dir_byte();                             // the address
    byte count = 0;
    bool title = true;
    while (dir_byte() | dir_byte()) {                   // the next line; 0: there is none
        dir_byte(); dir_byte();                         // blocks
        char name[17];
        byte k = 0, quotes = 0, c;
        while ((c = dir_byte()) != 0) {
            if (c == '"') quotes++;
            else if (quotes == 1 && k < 16) name[k++] = c;
        }
        bool fits = quotes > 1 && !title;
        title = false;
        // Go through both; if it goes wrong, the last * takes one character more
        byte i = 0, j = 0, star = 0, from = 0;
        name[k] = 0;
        while (fits && (name[j] || mask[i])) {
            if (mask[i] == '*') { star = ++i; from = j; }
            else if (name[j] && (mask[i] == '?' || mask[i] == name[j])) { i++; j++; }
            else if (star && name[from]) { i = star; j = ++from; }
            else fits = false;
        }
        if (!fits) continue;
        if (n > 1 && count < vD[x + 1]) {
            if ((word)text_end - (word)text_top < k + 2) { error(ERR_MEMORY); break; }
            byte e = v0[x + 1] + count;
            text_top[0] = k;
            text_top[1] = NONE;
            memcpy(text_top + 2, name, k);
            vT[e] = 'C';
            vD[e] = k;
            set_text(e, text_top + 2);
            text_top += k + 2;
        }
        count++;
    }
    krnio_close(LFN_PART);
    set_int(x, count);
}

// FILE(): is the file with the name in cell x on the disk?
static bool file_there(byte x) {
    char name[17];
    if (!new_name(x, ".DBF", name)) return false;
    index.release();                            // (a 1541 can have three files open)
    krnio_setnam(name);
    if (!krnio_open(LFN_PART, device, 0)) return false;
    bool there = Dbf::serial_read(LFN_PART, name, 2) == 2;
    krnio_close(LFN_PART);
    return there;
}

static void file_work(byte what, byte x) {
    char name[17];
    nf_n = 0;
    tab.command_channel(device);
    switch (what) {
    case NEW_FIELDS:
        add_fields(text_of(x + 1), vD[x + 1]);
        add_fields(text_of(x + 2), vD[x + 2]);
        break;
    case NEW_FROM: fields_from(); break;
    case NEW_SAME: while (nf_n < fields_n) { NEW_F[nf_n] = Dbf::fields[nf_n]; nf_n++; } break;
    case NEW_LIST: nf_n = fields_n; break;
    case FILE_ERASE: if (new_name(x, "\0\0\0", name) && !file_open(name)) scratch(name); return;
    case FILE_RENAME: two_names('R', x); return;
    case FILE_COPY: two_names('C', x); return;
    case FILE_ADIR_: directory(x, arg_n); return;
    case FILE_THERE: set_logical(x, file_there(x)); return;
    }
    if (stopped || !new_name(x, ".DBF", name)) return;
    if (!nf_n || (what != NEW_LIST && record_bytes() > DBF_MAX_RECORD)) { bad_table(); return; }
    if (what == NEW_LIST) { write_list(name); return; }
    if (begin_file(name, 0)) end_file(name);
}

// ---- KETCH.COPY -------------------------------------------------------------------
#pragma code(p8code)
#pragma data(p8data)

#define FILE_NAME copy_name
#define INDEX_MEMORY copy_no_index
#define INDEX_CAP copy_no_cap
#include "filename.h"

// The new file, with its header. True: it is there, and records can be written
static bool begin_copy(const char* name, byte n, word count) {
    if (stopped) return false;
    tab.park();                                 // (a 1541 can have three files open)
    if (tab.start_file2(name, device, NEW_F, n, count) == Dbf::OK) return true;
    disk_error();
    return false;
}
static void end_copy(const char* name) {
    if (stopped || tab.end_file2() == Dbf::OK) return;
    // the disk is full: take away what is there. (The message must stay)
    char keep[40];
    strcpy(keep, tab.last_status());
    scratch(name);
    strcpy((char*)tab.last_status(), keep);
    disk_error();
}

static bool same_name(const char* a, const char* b) {       // (is_same() is in the other part)
    while (*a == *b) { if (!*a) return true; a++; b++; }
    return false;
}

// The record of the selected table, as one for the table in area k: the fields with the same names
static void write_as(byte k) {
    const char* s = a_end[k] - a_size[k] + a_record[k];
    const Dbf::FieldDesc* f = (const Dbf::FieldDesc*)s;
    char* r = text_top;
    r[0] = Dbf::rec_buf[0];
    word at = 1;
    for (byte i = 0; i < a_fields[k] / sizeof(Dbf::FieldDesc); i++) {
        byte j = 0;
        while (j < fields_n && !same_name(Dbf::fields[j].name, f[i].name)) j++;
        tab.convert(r + at, f[i], j < fields_n ? Dbf::rec_buf + Dbf::fields[j].offset : nullptr, Dbf::fields[j]);
        at += f[i].length;
    }
    Dbf::serial_write(DBF_LFN_WRITE, r, at);
}

static void copy_work(byte what, byte x) {
    char name[17];
    byte len = vD[x];
    if (what == COPY_RECORD) {
        // x: the numbers of the names of fields; none: all fields
        if (!len) Dbf::serial_write(DBF_LFN_WRITE, Dbf::rec_buf, tab.hdr.record_bytes);
        else {
            Dbf::serial_write(DBF_LFN_WRITE, Dbf::rec_buf, 1);
            for (byte i = 0; i < len; i++) {
                const Dbf::FieldDesc& f = Dbf::fields[field_of(text_of(x)[i])];
                Dbf::serial_write(DBF_LFN_WRITE, Dbf::rec_buf + f.offset, f.length);
            }
        }
        return;
    }
    if (what == APPEND_RECORD) { write_as(v0[x] - 1); return; }
    if (what == APPEND_END) {
        end_copy(DBF_TEMP_NAME);
        if (!stopped && !tab.take_temp()) disk_error();
        return;
    }
    if (!fields_n) { error(ERR_NO_TABLE); return; }
    if (what == APPEND_BEGIN) {
        // The table goes to a temporary file, and the other records behind it
        word n = tab.record_count(), more = v0[x] | v1[x] << 8;
        for (byte i = 0; i < fields_n; i++) NEW_F[i] = Dbf::fields[i];
        scratch(DBF_TEMP_NAME);
        if (!begin_copy(DBF_TEMP_NAME, fields_n, n + more)) return;
        for (word r = 0; r < n; r++) {
            if (tab.read_record(r) != Dbf::OK) { disk_error(); return; }
            Dbf::serial_write(DBF_LFN_WRITE, Dbf::rec_buf, tab.hdr.record_bytes);
        }
        return;
    }
    if (!copy_name(x, ".DBF", name)) return;
    if (what == COPY_END) { end_copy(name); return; }
    byte n = vD[x + 2];                                 // COPY_BEGIN: the name, how many records, the fields
    if (!n) n = fields_n;
    for (byte i = 0; i < n; i++) {
        byte f = vD[x + 2] ? field_of(text_of(x + 2)[i]) : i;
        if (f == 255) { error(ERR_NOFIELD); return; }
        NEW_F[i] = Dbf::fields[f];
    }
    begin_copy(name, n, v0[x + 1] | v1[x + 1] << 8);
}
#pragma code(code)
#pragma data(data)

// FILES: n values are on the stack, the name of a new file first
__noinline static void files(byte n, byte what) {
    arg_n = n;
    if ((word)text_end - (word)text_top < FILES_ROOM && !make_room(FILES_ROOM, FOR_FILE)) return;
    if (what < COPY_BEGIN) { if (use_part(PART_FILES)) file_work(what, sp - n); }
    else if (use_part(PART_COPY)) copy_work(what, sp - n);
    still_there();
}
