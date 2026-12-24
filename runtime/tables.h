// tables.h - USE, SKIP, REPLACE ...: one open table, with lib/dbf. Part of ketch.cpp.
//
// WHERE CHANGES ARE. REPLACE changes the record in memory (tab.rec_buf). Leaving the record keeps
// it in the work buffer. The disk is written by COMMIT, CLOSE, USE and QUIT, when the work buffer is
// full, and after an error in the program.
//
// NAMES. In Clipper a field comes before a variable with the same name. The p-code only has numbers
// of names, so USE looks which names are fields of the table (fld_name[]). bind[] of those becomes
// 0, "no variable": the fast instructions then give up and the slow ones look here. The variable
// that is hidden this way is in fld_hide[]; bind_of() finds the right place.

Dbf::Table tab;

// MEMORY. The end of the text memory is lent to the table and its index while they are open:
//
//     text_start ... texts ... text_top   free   text_end | table | index | TEXT_END
//
// A table that fits is there as a whole (tab.cached()). Else, or when the texts need the room later
// (give_back()), it gets WORK_SIZE bytes for changed records and for records read ahead.
static const word WORK_SIZE = 2048;     // bytes for a table on the disk
word text_room;                         // free for texts and loaded code at least, after a table went into memory
static const byte NEW_ROOM = 8;         // and room for so many new records in it
word tab_size, idx_size;                // bytes lent
bool on_disk_only;                      // the texts needed the memory back

#pragma bss(low)
byte fld_name[DBF_MAX_FIELDS], fld_hide[DBF_MAX_FIELDS];
#pragma bss(bss)
byte fields_n;                  // 0: no table
word rec;                       // from 1; one more than there are: EOF
bool at_bof, rec_dirty;

// THE INDEX. Up to IDX_RAM records all of it is in memory; a bigger one stays in its file, of which
// a window of 64 entries is here. Its memory is taken from the end of the texts while it is open:
// text_end goes down.
// ipos is the place of the record in the order of the index, if ipos_ok; else it is looked up
// when it is needed.
static const word IDX_RAM = 200, IDX_SPARE = 24, IDX_NOTES = 64;
Dbf::Index index(nullptr, 0);
char idx_name[17];
bool idx_open, idx_on;          // there is one; it gives the order (SET ORDER)
bool ipos_ok, key_changed, is_found;
bool soft_seek, hide_deleted;    // SET SOFTSEEK, SET DELETED
word filter_at, locate_at;       // offsets in the p-code: the conditions of SET FILTER and LOCATE, or 0
byte locate_base, locate_depth;         // the LOCALs it uses, and the number of calls while they are there
word ipos;

// Where the cell of name s is noted
__noinline byte* bind_of(byte s) {
    for (byte i = 0; i < fields_n; i++)
        if (fld_name[i] == s) return fld_hide + i;
    return bind + s;
}
// The field with name s, or 255
__noinline byte field_of(byte s) {
    for (byte i = 0; i < fields_n; i++)
        if (fld_name[i] == s) return i;
    return 255;
}

static void disk_error() { error(ERR_DISK); }

// Delete a file
__noinline static void scratch(const char* name) {
    char cmd[20];
    cmd[0] = 'S'; cmd[1] = '0'; cmd[2] = ':';
    byte i = 0;
    do { cmd[i + 3] = name[i]; } while (name[i++]);
    tab.dos_command(cmd);
}

static void grow_index();
static void commit();
static void attach_table();

// The index needs so many bytes: move the table below them
__noinline static void lend(word for_index) {
    idx_size = for_index;
    text_end = (char*)TEXT_END - for_index - tab_size;
    tab.move_work_buffer(text_end);
}

// The record in memory goes to the work buffer, and to its new place in the index
static void keep_record() {
    if (!rec_dirty) return;
    rec_dirty = false;
    if (tab.write_record() != Dbf::OK) { disk_error(); return; }
    if (idx_open && !index.paged() && key_changed) {
        index.update(tab, rec - 1);             // (there is room: see append_blank())
        key_changed = false;
        ipos_ok = false;
    }
}

static void go_record(word n) {
    keep_record();
    if (stopped) return;
    word count = tab.record_count();
    ipos_ok = false;
    if (n < 1 || n > count) {
        rec = count + 1;
        ipos = count;
        ipos_ok = true;
        tab.new_record();                       // blanks
        tab.invalidate();
        return;
    }
    rec = n;
    if (tab.read_record(n - 1) != Dbf::OK) disk_error();
}

// The record at place p of the order
static void go_place(word p) {
    word count = tab.record_count();
    if (!idx_on) { go_record(p < count ? p + 1 : count + 1); return; }
    word r = count + 1;
    if (p < count) r = index.rec_no(p) + 1;
    go_record(r);
    ipos = p;
    ipos_ok = true;
}

// Where are we? (at EOF: the number of records)
static word my_place() {
    if (!idx_on) return rec - 1;
    if (!ipos_ok) {
        ipos = index.position_of(rec - 1);
        ipos_ok = true;
    }
    return ipos;
}

static void close_index() {
    if (!idx_open) return;
    commit();
    index.release();
    idx_open = idx_on = false;
    ipos_ok = false;
    lend(0);
}

static void close_table() {
    if (!fields_n) return;
    commit();
    close_index();
    for (byte i = 0; i < fields_n; i++)
        if (fld_name[i] != 255) bind[fld_name[i]] = fld_hide[i];
    fields_n = 0;
    tab.close();
    tab_size = idx_size = 0;
    text_end = (char*)TEXT_END;
    on_disk_only = false;
    filter_at = locate_at = 0;
}

static bool need_table() {
    if (!fields_n) { error(ERR_NO_TABLE); return false; }
    return true;
}

// Changes that a big index doesn't know yet: save them before anything is looked up in it
static void index_ready() {
    keep_record();
    if (idx_on && index.paged() && key_changed && !stopped) commit();
}

// Does the program see this record? (SET DELETED ON, SET FILTER)
void vm_call_at(word offset);
static bool visible() {
    if (hide_deleted && tab.is_deleted()) return false;
    if (!filter_at) return true;
    vm_call_at(filter_at);
    if (stopped) return true;
    sp--;
    if (vT[sp] != 'L') { error(ERR_TYPE); return true; }
    return v0[sp] != 0;
}

// From place p on, forward or back, to the first record that is seen. False: there is none; then the
// record is the last one looked at, or EOF
static bool go_visible(word p, bool back) {
    word count = tab.record_count();
    for (;;) {
        go_place(p);
        if (stopped || p >= count) return false;
        if (visible()) return !stopped;
        p = my_place();
        if (back) { if (!p) return false; p--; } else p++;
    }
}

static void go_end(bool bottom) {
    if (!need_table()) return;
    at_bof = false;
    index_ready();
    if (stopped) return;
    word count = tab.record_count();
    if (!go_visible(bottom && count ? count - 1 : 0, bottom) && !stopped) go_place(count);
}

static void skip_records(int n) {
    if (!need_table()) return;
    at_bof = false;
    keep_record();
    if (stopped) return;
    word count = tab.record_count(), p = my_place();
    if (hide_deleted || filter_at) {
        // One at a time: only those that are seen count
        while (n && !stopped) {
            if (n > 0) {
                if (p >= count || !go_visible(p + 1, false)) return;
                n--;
            } else {
                if (!p || !go_visible(p - 1, true)) {
                    go_end(false);
                    at_bof = true;
                    return;
                }
                n++;
            }
            p = my_place();
        }
        return;
    }
    if (n < 0) {
        word back = -n;
        if (back > p) { at_bof = true; go_place(0); return; }
        go_place(p - back);
    } else {
        word left = count - p;                  // how far to EOF
        go_place((word)n >= left ? count : p + n);
    }
}

// The number in s (n characters) goes to cell x. Blanks around it are allowed. False: no number
static bool parse_number(const char* s, byte n, byte x) {
    byte i = 0, dec = 0, digits = 0;
    while (i < n && s[i] == ' ') i++;
    while (n > i && s[n - 1] == ' ') n--;
    bool neg = false, point = false;
    if (i < n && (s[i] == '-' || s[i] == '+')) { neg = s[i] == '-'; i++; }
    long v = 0;
    for (; i < n; i++) {
        char c = s[i];
        if (c == '.' && !point) { point = true; continue; }
        if (c < '0' || c > '9') return false;
        digits++;
        if (point && dec == MAX_DEC) continue;
        if (v >= BIG10) return false;
        v = (v << 3) + (v << 1) + (c - '0');
        if (point) dec++;
    }
    vT[x] = 'N';
    set(x, neg ? -v : v);
    vD[x] = (dec << 4) | dec;
    return true;
}

// YYYYMMDD <-> a date in cell x: a long, 0 for an empty one
static void parse_ymd(const char* s, byte x) {
    long v = 0;
    for (byte i = 0; i < 8; i++) {
        byte c = s[i] - '0';
        if (c > 9) { v = 0; break; }
        v = (v << 3) + (v << 1) + c;
    }
    vT[x] = 'D';
    vD[x] = 0;
    set(x, v);
}
static void ymd_text(byte x, char* to) {
    unsigned long v = get(x);
    byte i = 8;
    to[8] = 0;
    if (!v) { while (i) to[--i] = ' '; return; }
    while (i) { to[--i] = '0' + (byte)(v % 10); v /= 10; }
}

// The value of field f goes to cell x. x must be sp or higher, or hold no text that is needed.
static void field_value(byte f, byte x) {
    const Dbf::FieldDesc& d = tab.fields[f];
    const char* s = tab.rec_buf + tab.field_offset[f];
    byte len = d.length;
    switch (d.type) {
    case 'C': {
        // (a copy: SKIP would change it)
        char* to = new_text(len);
        if (stopped) return;
        for (byte i = 0; i < len; i++) to[i] = s[i];
        vT[x] = 'C';
        vD[x] = len;
        set_text(x, to);
        break;
    }
    case 'N':
        if (!parse_number(s, len, x)) { error(ERR_BIG); return; }
        // (a blank field is 0, with the field's decimals)
        if (!vD[x] && !(v0[x] | v1[x] | v2[x] | v3[x])) {
            byte dec = d.decimals > MAX_DEC ? MAX_DEC : d.decimals;
            vD[x] = (dec << 4) | dec;
        }
        break;
    case 'D':
        parse_ymd(s, x);
        break;
    case 'L':
        set_logical(x, s[0] == 'T' || s[0] == 't' || s[0] == 'Y' || s[0] == 'y');
        break;
    default:
        error(ERR_TYPE);
    }
}

// Before the record is changed: is there room for one more?
static bool may_change() {
    if (!need_table() || rec > tab.record_count()) return false;    // at EOF nothing happens
    // (a table that is in memory as a whole always has room for this)
    if (!rec_dirty && !tab.cached() && !tab.changes_left()) commit();
    // (Now, not at COMMIT: if it can't be loaded, no work is lost)
    return !stopped && use_part(PART_SAVE);
}

// The value in cell x into field f of the record in memory
static void put_field(byte f, byte x) {
    const Dbf::FieldDesc& d = tab.fields[f];
    char* to = tab.rec_buf + tab.field_offset[f];
    byte len = d.length;
    if (vT[x] != d.type) { error(ERR_TYPE); return; }
    switch (d.type) {
    case 'C': {
        const char* s = text_of(x);
        byte n = vD[x];
        for (byte i = 0; i < len; i++) to[i] = i < n ? s[i] : ' ';
        break;
    }
    case 'N': {
        byte n = format(x, d.decimals);
        if (n > len) { error(ERR_BIG); return; }
        byte blanks = len - n;
        for (byte i = 0; i < blanks; i++) to[i] = ' ';
        to += blanks;
        for (byte i = 0; i < n; i++) to[i] = num[i];
        break;
    }
    case 'D': {
        char t[9];
        ymd_text(x, t);
        for (byte i = 0; i < 8; i++) to[i] = t[i];
        break;
    }
    case 'L':
        to[0] = v0[x] ? 'T' : 'F';
        break;
    }
}

// REPLACE field f WITH the value in cell x
static void replace(byte f, byte x) {
    if (!may_change()) return;
    put_field(f, x);
    if (stopped) return;
    rec_dirty = true;
    if (idx_open && f == index.field()) key_changed = true;
}

static void append_blank() {
    if (!need_table()) return;
    keep_record();
    if (!stopped && !tab.changes_left()) {
        commit();
        // A small table is in memory as a whole. When it has grown out of that, share it out anew
        if (!stopped && !tab.changes_left()) {
            if (!use_part(PART_OPEN)) return;
            attach_table();
        }
    }
    if (stopped || !use_part(PART_SAVE)) return;
    if (idx_open && !index.paged() && index.count() == index.max_entries()) grow_index();
    if (stopped) return;
    tab.new_record();
    if (tab.write_record() != Dbf::OK) { disk_error(); return; }
    rec = tab.record_count();
    at_bof = false;
    ipos_ok = false;
    if (idx_open) {
        if (index.paged()) key_changed = true;
        else index.update(tab, rec - 1);
    }
}

static void delete_record(bool del) {
    if (!may_change()) return;
    tab.set_deleted(del);
    rec_dirty = true;
}


// ---- KETCH.OPEN: opening tables, making indexes -------------------------------------------
// Nothing in here may call commit(), or anything else that loads the other part: it would be
// written over this one while it runs. The functions further down see to that first.
#pragma code(p1code)
#pragma data(p1data)

// The file name in cell x, for the drive; ext: what it ends with, if it has no ending. False: no name
static bool file_name(byte x, const char* ext, char* name) {
    if (vT[x] != 'C') { error(ERR_TYPE); return false; }
    byte n = vD[x];
    const char* s = text_of(x);
    bool dot = false;
    while (n && s[n - 1] == ' ') n--;
    if (!n || n > 16) { error(ERR_FILE_NAME); return false; }
    for (byte i = 0; i < n; i++) {
        char c = s[i];
        if (c >= 'a' && c <= 'z') c -= 32;      // (capitals are the same in PETSCII)
        if (c == '.') dot = true;
        name[i] = c;
    }
    if (!dot) {
        if (n > 12) { error(ERR_FILE_NAME); return false; }
        for (byte i = 0; i < 4; i++) name[n++] = ext[i];
    }
    name[n] = 0;
    return true;
}

// Give the table its memory: for all of it, if that fits. It must have no unsaved changes
static void attach_table() {
    collect();
    word room = (word)TEXT_END - idx_size - (word)text_top;
    word size = WORK_SIZE;
    unsigned long all = (unsigned long)(word)(tab.record_count() + NEW_ROOM) * tab.hdr.record_bytes;
    if (!on_disk_only && all > WORK_SIZE && all + text_room <= room) size = (word)all;
    if (room < size + 256) { error(ERR_MEMORY); return; }
    tab_size = size;
    text_end = (char*)TEXT_END - idx_size - size;
    if (tab.attach_work_buffer(text_end, size) != Dbf::OK) disk_error();
}

// The table with this name
static void open_table(const char* name) {
    if (tab.open(name, device) != Dbf::OK) disk_error(); else attach_table();
}

// USE: the name is in cell x
static void use_table(byte x) {
    char name[17];
    if (!file_name(x, ".DBF", name)) return;
    open_table(name);
    if (stopped) return;
    // Which names of the program are fields?
    fields_n = tab.field_count();
    for (byte i = 0; i < fields_n; i++) fld_name[i] = 255;
    word p = names_at;
    byte names = far(p++);
    for (byte k = 0; k < names; k++) {
        byte len = far(p++);
        char nm[10];
        for (byte i = 0; i < len; i++) nm[i] = far(p++);
        for (byte i = 0; i < fields_n; i++) {
            const char* f = tab.fields[i].name;
            byte j = 0;
            while (j < len && f[j] == nm[j]) j++;
            if (j == len && !f[j]) {
                fld_name[i] = k;
                fld_hide[i] = bind[k];
                bind[k] = 0;
                break;
            }
        }
    }
    rec_dirty = false;
    at_bof = false;
}

// Take memory for the index of this table from the texts
static bool index_memory() {
    word n = tab.record_count();
    bool paged = n > IDX_RAM;
    word cap = paged ? DBF_INDEX_WINDOW + IDX_NOTES : n + IDX_SPARE;
    word size = cap * sizeof(Dbf::IndexEntry);
    collect();
    if ((word)TEXT_END - (word)text_top < size + tab_size + 512) {
        // Not with all of the table in memory
        on_disk_only = true;
        idx_size = size;
        attach_table();
        if (stopped) return false;
    }
    lend(size);
    index.set_storage((Dbf::IndexEntry*)(TEXT_END - size), cap, paged);
    return true;
}

// Make the index over field f, in memory. (A big one: resident build_index())
static bool build_small(byte f) {
    if (index.paged()) return false;
    scratch(idx_name);
    if (index.build_file(tab, f, idx_name) != Dbf::OK) disk_error();
    return true;
}

// INDEX ON field s TO the name in cell x. how: 0 the field alone, 1 UPPER(), 2 DTOS()
static byte index_on(byte s, byte how, byte x) {
    byte f = field_of(s);
    if (f == 255) { error(ERR_NOFIELD); return 255; }
    char t = tab.fields[f].type;
    // The keys of the library are in capitals, so for a text it must be UPPER(). Numbers: 10 places
    if (how != (t == 'C' ? 1 : t == 'D' && how == 2 ? 2 : 0) || t == 'L' || t == 'M' || (t == 'N' && tab.fields[f].length > 10)) {
        error(ERR_INDEX_KEY);
        return 255;
    }
    if (!file_name(x, ".64X", idx_name) || !index_memory() || build_small(f)) return 255;
    return f;
}

// SET INDEX TO, USE ... INDEX: the name is in cell x. Returns the same as index_on()
static byte open_index(byte x) {
    if (!file_name(x, ".64X", idx_name) || !index_memory()) return 255;
    Dbf::Error e = index.load(tab, idx_name);
    if (e == Dbf::ERR_STALE) {                  // of an older state of the table: make it again
        byte f = index.field();
        return build_small(f) ? 255 : f;
    }
    if (e == Dbf::ERR_FORMAT) error(ERR_INDEX_KEY);
    else if (e != Dbf::OK) disk_error();
    return 255;
}


// ---- KETCH.SAVE: writing the changes ----------------------------------------------------------
#pragma code(p2code)
#pragma data(p2data)

// An index in memory is written after the table
static void save_small() {
    if (index.write_ram(tab, idx_name) != Dbf::OK) disk_error();
}

// True: a new file was written, which must be opened again
static bool save_table(bool pack) {
    // An old index would look good after the table has changed: away with it, until it is right
    if (idx_open && !index.paged()) scratch(idx_name);
    Dbf::Error e = tab.save(0, pack);
    if (e == Dbf::ERR_REOPEN) return true;
    if (e != Dbf::OK) disk_error(); else if (idx_open && !index.paged()) save_small();
    return false;
}

// ---- KETCH.BIG: indexes that stay on the disk ---------------------------------------------------
#pragma code(p3code)
#pragma data(p3data)

static bool go_on(byte pass, word done, word total) { return false; }

// Make one over field f. The free memory of the texts is lent for sorting, and that of the index and
// of a table that is on the disk: nothing is changed now.
static void build_big(byte f) {
    collect();
    word room = (tab.cached() ? text_end : (char*)TEXT_END) - text_top;
    if (index.build_big(tab, f, idx_name, text_top, room, go_on) != Dbf::OK) disk_error();
}

// Before the table is saved: note what changes. False: too much
static bool note_changes() { return index.prepare_save(tab) == Dbf::OK; }

static void save_big() {
    if (index.save_big(tab, idx_name) != Dbf::OK) disk_error();
}

#pragma code(code)
#pragma data(data)

// ---- Always in memory: loads the part that is needed, and calls it ------------------------------

// Make the index again
static void build_index(byte f) {
    if (index.paged()) { if (use_part(PART_BIG)) build_big(f); }
    else if (use_part(PART_OPEN)) build_small(f);
}

// After a new file was written
static void reopen() {
    char name[17];
    byte i = 0;
    do { name[i] = tab.name()[i]; } while (name[i++]);
    if (use_part(PART_OPEN)) open_table(name);
}

// COMMIT: everything to the disk, the index too
static void commit() {
    keep_record();
    if (stopped || !tab.modified()) return;
    word n = rec;
    bool big = idx_open && index.paged(), noted = false;
    index.release();
    if (big) {
        if (!use_part(PART_BIG)) return;
        noted = note_changes();
    }
    if (!use_part(PART_SAVE)) return;
    if (save_table(false)) {
        // The drive can't change a file in place, so there is a new one
        reopen();
        if (idx_open && !big && !stopped && use_part(PART_SAVE)) save_small();
    }
    if (big && !stopped) {
        if (!noted) build_index(index.field());         // too many changes to note
        else if (use_part(PART_BIG)) save_big();
    }
    if (stopped) return;
    rec_dirty = false;
    key_changed = false;
    go_record(n);
}

// A table that has grown needs a bigger index
static void grow_index() {
    byte f = index.field();
    bool on = idx_on;
    idx_open = idx_on = false;                  // (so that commit() leaves it alone)
    commit();
    if (stopped || !use_part(PART_OPEN) || !index_memory()) return;
    build_index(f);
    idx_open = true;
    idx_on = on;
}

// PACK: a new file without the deleted records. All numbers change, so the index is made again
static void pack() {
    if (!need_table()) return;
    commit();
    if (stopped || !use_part(PART_SAVE)) return;
    if (idx_open) index.release();
    if (!save_table(true)) return;
    reopen();
    if (stopped) return;
    if (idx_open && use_part(PART_OPEN) && index_memory()) build_index(index.field());
    if (!stopped) go_end(false);
}

// The texts are out of memory: can the table do with less? (From new_text(), at any moment.)
__noinline bool give_back() {
    if (!fields_n || tab_size <= WORK_SIZE) return false;
    on_disk_only = true;
    commit();
    if (stopped || !use_part(PART_OPEN)) return false;
    attach_table();
    return !stopped;
}

static void do_use(byte x) {
    close_table();
    if (stopped || !use_part(PART_OPEN)) return;
    use_table(x);
    if (!stopped) go_record(1);
}

// INDEX ON (how: see index_on()), or an existing index (how = 255)
static void do_index(byte s, byte how, byte x) {
    if (!need_table()) return;
    close_index();
    commit();                                   // (the table can have to give its memory to the index)
    if (stopped || !use_part(PART_OPEN)) return;
    byte f = how == 255 ? open_index(x) : index_on(s, how, x);
    if (f != 255) build_index(f);
    if (stopped) return;
    idx_open = idx_on = true;
    go_end(false);
}

static void reindex() {
    if (!idx_open) { error(ERR_NO_INDEX); return; }
    commit();
    if (!stopped) build_index(index.field());
    if (!stopped) go_end(false);
}

// SEEK the value in cell x, which is the top of the stack
static void seek(byte x) {
    if (!need_table()) return;
    if (!idx_on) { error(ERR_NO_INDEX); return; }
    index_ready();
    if (stopped) return;
    at_bof = false;
    byte f = index.field();
    char t = tab.fields[f].type;
    if (vT[x] != t) { error(ERR_TYPE); return; }
    bool exact = false;
    word p, count = tab.record_count();
    char key[DBF_KEY_LEN + 1];
    byte n = vD[x], len = tab.fields[f].length;
    if (t == 'C') {
        const char* s = text_of(x);
        while (n > len && s[n - 1] == ' ') n--;                 // (blanks after the end don't count)
        // "smith" isn't in an index with capitals: Clipper doesn't find it either
        bool small = n > len;
        for (byte i = 0; i < n; i++) {
            char c = s[i];
            if (c >= 'a' && c <= 'z') small = true;
            if (i < DBF_KEY_LEN) key[i] = c;
        }
        key[n < DBF_KEY_LEN ? n : DBF_KEY_LEN] = 0;
        p = index.find(key, exact);
        if (small) exact = false;
    } else {
        // Write it into an empty record: then the library compares fields
        tab.new_record();
        put_field(f, x);
        if (stopped) return;
        n = len;
        for (byte i = 0; i < n; i++) key[i] = (tab.rec_buf + tab.field_offset[f])[i];
        p = index.find_value(tab, exact);
        tab.invalidate();
    }
    // The first with this key can be one that isn't seen; and of a text longer than a key, the
    // record itself must be looked at
    if (exact && (n > DBF_KEY_LEN || hide_deleted || filter_at)) {
        for (;; p++) {
            go_place(p);
            if (stopped) return;
            if (rec > count) { exact = false; break; }
            const char* r = tab.rec_buf + tab.field_offset[f];
            const char* s = t == 'C' ? text_of(x) : key;
            byte i = 0;
            while (i < n) {
                char c = r[i];
                if (c >= 'a' && c <= 'z') c -= 32;
                if (c != s[i]) break;
                i++;
            }
            if (i < n) {
                if (i < DBF_KEY_LEN) { exact = false; break; }  // no more with this key
            } else if (visible()) break;
        }
        if (stopped) return;
    }
    is_found = exact;
    if (exact || soft_seek) {
        if (!go_visible(p, false) && !stopped) go_place(count);
    } else go_place(count);
}
