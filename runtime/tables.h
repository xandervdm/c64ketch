// tables.h - USE, SKIP, REPLACE ...: the open tables, with lib/dbf. Part of ketch.cpp.
//
// WHERE CHANGES ARE. REPLACE changes the record in memory (Dbf::rec_buf). Leaving the record keeps
// it in the work buffer. The disk is written by COMMIT, CLOSE, USE and QUIT, when the work buffer is
// full, and after an error in the program.
//
// NAMES. In Clipper a field comes before a variable with the same name. The p-code only has numbers
// of names, so USE looks which names are fields of the table (fld_name[]). bind[] of those becomes
// 0, "no variable": the fast instructions then give up and the slow ones look here. The variable
// that is hidden this way is in fld_hide[]; bind_of() finds the right place.

// WORK AREAS. Nearly all of this file knows one table: that of the selected area. Its state is in the variables of
// the section dbf_state (now in area.h, and those of the library). SELECT copies them to a place below the records of the table (state_size), and brings
// in those of the other area: see select_area(). `customer->name` reads from there, without SELECT.
static const byte MAX_AREAS = 6;
static const byte NO_ALIAS = 255;
#pragma bss(low)
__zeropage byte area;                              // the selected one, from 0
byte a_alias[MAX_AREAS];                // number of the name, or NO_ALIAS
word a_record[MAX_AREAS], a_fields[MAX_AREAS];  // how long two parts of its state are
word a_size[MAX_AREAS];                 // bytes for state, records and index (not right for the selected one). 0: no table
char* a_end[MAX_AREAS];                 // and where they end (also)

// MEMORY. The end of the text memory is lent to the tables and their indexes while they are open:
//
//     text_start ... texts ... text_top   free   text_end | (state) | table | index | TEXT_END
//
// More areas come below that. Only the lowest one can become bigger or smaller: to_bottom() makes the selected one that.
//
// A table that fits is there as a whole (tab.cached()). Else, or when the texts need the room later
// (give_back()), it gets WORK_SIZE bytes for changed records and for records read ahead.
static const word WORK_SIZE = 2048, WORK_LEAST = 1024;     // bytes for a table on the disk; the second if there is little room
// (With short records half of that will do, if memory gets really scarce)
static word work_least() { return tab.hdr.record_bytes < 128 ? WORK_LEAST / 2 : WORK_LEAST; }
static const byte NEW_ROOM = 8;         // room for so many new records in a table in memory
word text_room;                         // free for texts and loaded code at least, after a table went into memory

byte fld_name[DBF_MAX_FIELDS];
byte fld_hide[DBF_MAX_FIELDS];

// THE INDEX. Up to IDX_RAM records all of it is in memory; a bigger one stays in its file, of which
// a window of 64 entries is here. Its memory is taken from the end of the texts while it is open:
// text_end goes down.
// ipos is the place of the record in the order of the index, if ipos_ok; else it is looked up
// when it is needed.
// index_cap() decides how many entries it gets (idx_cap), and by that also if it is a big one: that happens from 70 records on
// too, if there is little memory. Behind the window a big one notes the changes that are saved: as many as the table can hold.
static const word IDX_RAM = 200, IDX_SPARE = 12, IDX_NOTES = 64, IDX_NOTES_LEAST = 12;
word idx_cap;
bool soft_seek, hide_deleted;    // SET SOFTSEEK, SET DELETED
#pragma bss(bss)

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

#pragma code(ram_code)
// Make the memory of this area the lowest one
__noinline static void to_bottom_() {
    word size = state_size + tab_size + idx_size;
    if (!size) { area_end = text_end; return; }
    char* from = area_end - size;
    word d = from - text_end;
    if (!d) return;
    // The two pieces change places: turn each round, then all of it
    reverse(text_end, from);
    reverse(from, area_end);
    reverse(text_end, area_end);
    for (byte k = 0; k < MAX_AREAS; k++)
        if (k != area && a_end[k] <= from) a_end[k] += size;
    area_end -= d;
    tab.buffer_moved(-d);
    index.storage_moved(-d);
}
#pragma code(code)
__noinline static void to_bottom() { IN_RAM(to_bottom_()); }

// The index needs so many bytes: move the table below them
__noinline static void lend(word for_index) {
    to_bottom();
    idx_size = for_index;
    text_end = area_end - state_size - for_index - tab_size;
    tab.move_work_buffer(text_end + state_size);
}

// The record in memory goes to the work buffer, and to its new place in the index
static void keep_record() {
    if (!rec_dirty) return;
    rec_dirty = false;
    if (!use_part(PART_SAVE)) return;           // (it is there since may_change())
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

// The fields of this area hide variables, or no longer
static void hide_fields(bool hide) {
    for (byte i = 0; i < fields_n; i++) {
        byte s = Dbf::fields[i].name_no;
        fld_name[i] = s;
        if (s == 255) continue;
        if (hide) { fld_hide[i] = bind[s]; bind[s] = 0; } else bind[s] = fld_hide[i];
    }
}

// Make it an area without a table
static void clear_area() {
    memset(&now, 0, sizeof(now));
    area_end = text_end;
    tab.forget();
}

// RELATIONS. For each area: the area that leads it + 1 (0: none), where the p-code of its key is, and the record of the other
// area it was looked up for. Nothing happens when that one moves: only when somebody wants to know something of this area,
// sync() looks if the other one is at another record now. (In the colour memory, see forms.h)
static byte nibbles(byte i);
static void set_nibbles(byte i, byte b);
static word nib_word(byte i);
static void set_nib_word(byte i, word w);
// (6 bytes for the first number of each area, then 6 words, and 6 words more)
static const byte REL = 152, REL_KEY = 158, REL_LAST = 170;
// The selected area leads no other one any more
static void no_relations() {
    for (byte i = REL; i < REL + MAX_AREAS; i++) if (nibbles(i) == area + 1) set_nibbles(i, 0);
}

static void close_table() {
    if (!fields_n) return;
    no_relations();
    set_nibbles(REL + area, 0);
    commit();
    close_index();
    hide_fields(false);
    to_bottom();
    text_end = area_end;
    a_alias[area] = NO_ALIAS;
    a_size[area] = 0;
    tab.close();
    clear_area();
}

// Copy the state of this area to its place, or back: three pieces, one behind the other
#pragma code(ram_code)
#pragma bss(low)
static char* state_at;
static bool state_back;
#pragma bss(bss)
__noinline static void copy_piece(char* here, word n) {
    char* there = state_at;
    state_at = there + n;
    if (state_back) memcpy(here, there, n); else memcpy(there, here, n);
}
__noinline static void copy_state_(byte k, bool back) {
    state_back = back;
    state_at = a_end[k] - a_size[k];
    copy_piece(Dbf::rec_buf, a_record[k]);
    copy_piece((char*)Dbf::fields, a_fields[k]);
    copy_piece(state_memory, STATE_SIZE);
}
#pragma code(code)
__noinline static void copy_state(byte k, bool back) { IN_RAM(copy_state_(k, back)); }

// Room for the state of this area below its table. (Not before there is a second table)
static bool state_room() {
    if (!fields_n || state_size) return true;
    a_fields[area] = fields_n * (word)sizeof(Dbf::FieldDesc);
    a_record[area] = tab.hdr.record_bytes;
    word n = a_fields[area] + a_record[area] + STATE_SIZE;
    if (!make_room(n, FOR_TEXT)) return false;
    to_bottom();
    state_size = n;
    text_end -= n;
    return true;
}

// Before the state is copied away
__noinline static void leave_area() {
    hide_fields(false);
    tab.park();                             // (a 1541 can have three files open)
    index.release();
    if (locate_depth) locate_at = locate_depth = 0;         // (its LOCALs can be gone when we come back)
    a_size[area] = state_size + tab_size + idx_size;
    a_end[area] = area_end;
}
// After that of area k was brought in
__noinline static void enter_area(byte k) {
    char* end = a_end[k];
    word d = end - area_end;                    // its memory has moved?
    area_end = end;
    tab.buffer_moved(d);
    index.storage_moved(d);
    hide_fields(true);
}

// SELECT: put the state of this area away, and get that of area k.
// (In steps that are functions of their own: Oscar64 doesn't see that memcpy() changes these variables, and would
// use what it knew before, or write something too early or too late.)
__noinline static void select_area(byte k) {
    if (k == area) return;
    keep_record();
    if (stopped || !state_room()) return;
    if (fields_n) {
        leave_area();
        copy_state(area, false);
    }
    area = k;
    if (!a_size[k]) { clear_area(); return; }
    copy_state(k, true);
    enter_area(k);
}

// The area with this alias (from 250 on: the letters F to A), or 255
static byte find_area(byte alias) {
    byte k = 254 - alias;
    if (k < MAX_AREAS) return a_size[k] ? k : 255;
    k = MAX_AREAS;
    while (k--) if (a_alias[k] == alias) return k;
    return 255;
}

static void sync(byte k);
// SELECT n: from 1; 0: the first that is free
static void do_select(int n) {
    byte k = n - 1;
    if (!n) { k = 0; while (k < MAX_AREAS && a_size[k]) k++; }
    if (n < 0 || n > MAX_AREAS || k == MAX_AREAS) { error(ERR_AREAS); return; }
    select_area(k);
    sync(k);
}

// Do something in every area that has a table. For DO_LESS: until one could give memory back, which it returns
enum { DO_COMMIT, DO_CLOSE, DO_LESS };
static bool less_memory();
__noinline static bool all_areas(byte what) {
    byte home = area;
    bool done = false;
    for (byte k = 0; k < MAX_AREAS && !done; k++)
        if (a_size[k]) {
            select_area(k);
            if (what == DO_COMMIT) commit();
            else if (what == DO_CLOSE) { close_table(); report(); }
            else done = less_memory();
        }
    select_area(home);
    return done;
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
    while (n && s[n - 1] == ' ') n--;
    return scan_number(s, n, x) == n;
}

// YYYYMMDD <-> a date in cell x: a long, 0 for an empty one
static void parse_ymd(const char* s, byte x) {
    long v = 0;
    for (byte i = 0; i < 8; i++) {
        byte c = s[i] - '0';
        if (c > 9) { v = 0; break; }
        v = ten(v, c);
    }
    vT[x] = 'D';
    vD[x] = 0;
    set(x, v);
}
static void ymd_text(byte x, char* to) {
    cell_digits(x);
    for (byte i = 0; i < 8; i++) to[i] = get(x) ? digits[i + 2] : ' ';
    to[8] = 0;
}

// The value of field d, which is at s, goes to cell x. x must be sp or higher, or hold no text that is needed.
static void value_of(const Dbf::FieldDesc& d, const char* s, byte x) {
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
static void field_value(byte f, byte x) { value_of(Dbf::fields[f], Dbf::rec_buf + Dbf::fields[f].offset, x); }

// alias->name, on top of the stack
static void alias_value(byte alias, byte s) {
    byte k = find_area(alias);
    if (k == 255) { error(ERR_ALIAS); return; }
    sync(k);
    // Make room for a long text now: later that could move the state of the other table
    if ((word)text_end - (word)text_top < 257 && !make_room(257, FOR_TEXT)) return;
    // Where its fields and its record are: here, or where they were copied to
    const Dbf::FieldDesc* f = Dbf::fields;
    const char* r = Dbf::rec_buf;
    byte n = fields_n;
    if (k != area) {
        r = a_end[k] - a_size[k];
        n = a_fields[k] / sizeof(Dbf::FieldDesc);
        f = (const Dbf::FieldDesc*)(r + a_record[k]);
    }
    while (n--) {
        if (f->name_no == s) {
            value_of(*f, r + f->offset, sp);
            if (!stopped) sp++;
            return;
        }
        f++;
    }
    error(ERR_NOFIELD);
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
    const Dbf::FieldDesc& d = Dbf::fields[f];
    char* to = Dbf::rec_buf + Dbf::fields[f].offset;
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
    if (stopped) return;
    if (idx_open && !index.paged() && index.count() == index.max_entries()) grow_index();
    if (stopped || !use_part(PART_SAVE)) return;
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


// ---- KETCH.OPEN: opening tables -------------------------------------------
// Nothing in here may call commit(), or anything else that loads the other part: it would be
// written over this one while it runs. The functions further down see to that first.
#pragma code(p1code)
#pragma data(p1data)

#define FILE_NAME file_name
#define INDEX_MEMORY no_index
#define INDEX_CAP no_cap
#include "filename.h"

// Give the table its memory: for all of it, if that fits (or if it hardly costs more). It must have no unsaved changes
static void attach_table() {
    collect();
    to_bottom();
    word room = (word)area_end - state_size - idx_size - (word)text_top;
    unsigned long all = (unsigned long)(word)(tab.record_count() + NEW_ROOM) * tab.hdr.record_bytes;
    word size = all < 512 ? 512 : (word)all;
    if (on_disk_only) {
        if (all > work_least()) size = tab_size > WORK_LEAST ? WORK_LEAST : work_least();       // (one step less each time)
    } else if (all > WORK_LEAST && (all > room || (all > WORK_LEAST + 512 && all + text_room > room))) size = room > WORK_SIZE + 3072 + text_room ? WORK_SIZE : WORK_LEAST;
    if (room < size) { error(ERR_MEMORY); return; }
    tab_size = size;
    text_end = area_end - state_size - idx_size - size;
    if (tab.attach_work_buffer(text_end + state_size, size) != Dbf::OK) disk_error();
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
    a_size[area] = 1;
    word p = names_at;
    byte names = far(p++);
    // (those that aren't get a number above the names, so that a macro can use them; 248 and up are for other things)
    for (byte i = 0; i < fields_n; i++) Dbf::fields[i].name_no = names + i < 248 ? names + i : 255;
    for (byte k = 0; k < names; k++) {
        byte len = far(p++);
        char nm[10];
        for (byte i = 0; i < len; i++) nm[i] = far(p++);
        for (byte i = 0; i < fields_n; i++) {
            const char* f = Dbf::fields[i].name;
            byte j = 0;
            while (j < len && f[j] == nm[j]) j++;
            if (j == len && !f[j]) {
                Dbf::fields[i].name_no = k;
                break;
            }
        }
    }
    hide_fields(true);
}

// ---- KETCH.SAVE: writing the changes ----------------------------------------------------------
#pragma code(p2code)
#pragma data(p2data)

// An index in memory is written after the table
static void save_small() {
    if (index.write_ram(tab, idx_name) != Dbf::OK) disk_error();
}

// True: the drive can't change a file in place, so a new one must be written
static bool save_table() {
    // An old index would look good after the table has changed: away with it, until it is right
    if (idx_open && !index.paged()) scratch(idx_name);
    Dbf::Error e = tab.save();
    if (e == Dbf::ERR_REWRITE) return true;
    if (e != Dbf::OK) disk_error(); else if (idx_open && !index.paged()) save_small();
    return false;
}

// ---- KETCH.BIG: making an index that stays on the disk ---------------------------------------------------
#pragma code(p3code)
#pragma data(p3data)

static bool go_on(byte pass, word done, word total) { return false; }

// Make one over field f. The free memory of the texts is lent for sorting, and that of the index and
// of a table that is on the disk: nothing is changed now.
static void build_big(byte f) {
    collect();
    word room = (tab.cached() ? text_end : area_end) - text_top;     // (this area is the lowest: see build_index())
    if (index.build_big(tab, f, idx_name, text_top, room, go_on) != Dbf::OK) disk_error();
}

// ---- KETCH.MERGE: putting the changes in such an index -------------------------------------------
#pragma code(p5code)
#pragma data(p5data)

// Before the table is saved: note what changes. False: too much
static bool note_changes() { return index.prepare_save(tab) == Dbf::OK; }

static void save_big() {
    if (index.save_big(tab, idx_name) != Dbf::OK) disk_error();
}

// (And because there is room here: opening an index)
#define FILE_NAME old_name
#define INDEX_MEMORY old_memory
#define INDEX_CAP old_cap
#include "filename.h"

// An index in memory can stay on the disk from now on, if that makes it smaller. (Everything was saved)
static bool to_disk() {
    idx_cap = DBF_INDEX_WINDOW + (tab.cached() ? IDX_NOTES : tab.changes_left() + IDX_NOTES_LEAST);
    if (idx_cap * sizeof(Dbf::IndexEntry) >= idx_size) return false;
    old_memory();
    ipos_ok = false;
    if (index.load(tab, idx_name) != Dbf::OK) disk_error();
    return !stopped;
}

// SET INDEX TO, USE ... INDEX: the name is in cell x. Returns the same as index_on()
static byte open_index(byte x) {
    if (!old_name(x, ".64X", idx_name) || !old_memory()) return 255;
    Dbf::Error e = index.load(tab, idx_name);
    if (e == Dbf::ERR_STALE) return index.field();      // of an older state of the table: make it again
    if (e == Dbf::ERR_FORMAT) error(ERR_INDEX_KEY);
    else if (e != Dbf::OK) disk_error();
    return 255;
}

// ---- KETCH.INDEX: small indexes, and writing a table to a new file -------------------------------
#pragma code(p4code)
#pragma data(p4data)

#define FILE_NAME index_name
#define INDEX_MEMORY index_memory
#define INDEX_CAP index_cap
#include "filename.h"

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
    char t = Dbf::fields[f].type;
    // The keys of the library are in capitals, so for a text it must be UPPER(). Numbers: 10 places
    if (how != (t == 'C' ? 1 : t == 'D' && how == 2 ? 2 : 0) || t == 'L' || t == 'M' || (t == 'N' && Dbf::fields[f].length > 10)) {
        error(ERR_INDEX_KEY);
        return 255;
    }
    if (!index_name(x, ".64X", idx_name) || !index_memory() || build_small(f)) return 255;
    return f;
}

// Write the table to a new file, which must be opened again. False: that didn't work
static bool write_new(byte pack) {
    if (idx_open) { index.release(); if (!index.paged()) scratch(idx_name); }
    if (tab.rewrite(pack) == Dbf::ERR_REOPEN) return true;
    disk_error();
    return false;
}

#pragma code(code)
#pragma data(data)

// ---- Always in memory: loads the part that is needed, and calls it ------------------------------

// Make the index again
static void build_index(byte f) {
    to_bottom();
    if (index.paged()) { if (use_part(PART_BIG)) build_big(f); }
    else if (use_part(PART_INDEX)) build_small(f);
}

// After a new file was written
static void reopen() {
    char name[17];
    byte i = 0;
    do { name[i] = tab.name()[i]; } while (name[i++]);
    if (use_part(PART_OPEN)) open_table(name);
    for (i = 0; i < fields_n; i++) Dbf::fields[i].name_no = fld_name[i];     // (the fields were read again)
}

// COMMIT: everything to the disk, the index too
static void commit() {
    keep_record();
    if (stopped || !tab.modified()) return;
    word n = rec;
    bool big = idx_open && index.paged(), noted = false;
    index.release();
    if (big) {
        if (!use_part(PART_MERGE)) return;
        noted = note_changes();
    }
    if (!use_part(PART_SAVE)) return;
    if (save_table()) {
        if (!use_part(PART_INDEX) || !write_new(false)) return;
        reopen();
        if (idx_open && !big && !stopped && use_part(PART_SAVE)) save_small();
    }
    if (big && !stopped) {
        if (!noted) build_index(index.field());         // too many changes to note
        else if (use_part(PART_MERGE)) save_big();
    }
    if (stopped) return;
    rec_dirty = false;
    key_changed = false;
    go_record(n);
}

// See to it that there is room for an index, and load the part that makes it
static bool index_room(byte p) {
    if (!use_part(p)) return false;
    if (p == PART_INDEX) index_cap(); else old_cap();
    word n = idx_cap * sizeof(Dbf::IndexEntry) + 256;
    if (n > idx_size && !make_room(n - idx_size, FOR_TEXT)) return false;       // (the old one, if any, gives its memory)
    return use_part(p);
}

// A table that has grown needs a bigger index
static void grow_index() {
    byte f = index.field();
    bool on = idx_on;
    idx_open = idx_on = false;                  // (so that commit() leaves it alone)
    commit();
    if (stopped || !index_room(PART_INDEX) || !index_memory()) return;
    build_index(f);
    idx_open = true;
    idx_on = on;
}

// PACK: a new file without the deleted records. All numbers change, so the index is made again
// how: 1 PACK; 2 ZAP: without any record; 0 APPEND FROM has written the new file already
static void pack(byte how) {
    if (!need_table()) return;
    if (how) {
        commit();
        if (stopped || !use_part(PART_INDEX) || !write_new(how)) return;
    }
    reopen();
    if (stopped) return;
    if (idx_open && index_room(PART_INDEX) && index_memory()) build_index(index.field());
    if (!stopped) go_end(false);
}

// Can this table do with less memory?
__noinline static bool less_memory() {
    word old = tab_size;
    if (!fields_n) return false;
    if (old <= work_least()) {
        if (!idx_open || index.paged()) return false;
        commit();
        return !stopped && use_part(PART_MERGE) && to_disk();
    }
    on_disk_only = true;
    commit();
    if (stopped || !use_part(PART_OPEN)) return false;
    attach_table();
    return tab_size < old;
}

// The texts are out of memory: can a table do with less? (From new_text(), at any moment.)
// (Only if this one can be put away for a moment)
__noinline bool give_back() { return less_memory() || ((state_size || !fields_n) && all_areas(DO_LESS)); }

static void do_use(byte x) {
    close_table();
    // Are there other tables? Then this one needs room to be put away, and at once: later there could be too little left
    // for it, and then the others couldn't be reached any more, to give memory back or to be saved
    byte more = 0;
    for (byte k = 0; k < MAX_AREAS; k++) more |= a_size[k] >> 8;
    if (stopped || !make_room(WORK_LEAST + (more ? 1024 : 256), FOR_FILE) || !use_part(PART_OPEN)) return;
    use_table(x);
    if (!stopped && (!more || state_room())) go_record(1);
    still_there();
}

// INDEX ON (how: see index_on()), or an existing index (how = 255)
static void do_index(byte s, byte how, byte x) {
    if (!need_table()) return;
    close_index();
    commit();                                   // (the table can have to give its memory to the index)
    if (stopped || !index_room(how == 255 ? PART_MERGE : PART_INDEX)) return;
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
    char t = Dbf::fields[f].type;
    if (vT[x] != t) { error(ERR_TYPE); return; }
    bool exact = false;
    word p, count = tab.record_count();
    char key[DBF_KEY_LEN + 1];
    byte n = vD[x], len = Dbf::fields[f].length;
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
        for (byte i = 0; i < n; i++) key[i] = (Dbf::rec_buf + Dbf::fields[f].offset)[i];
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
            const char* r = Dbf::rec_buf + Dbf::fields[f].offset;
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

// Area k follows another one: bring it to the record that belongs to that one's now. (That one can follow another too:
// begin with the first)
__noinline static void sync(byte k) {
    byte path[MAX_AREAS], n = 0, home = area;
    for (;;) {
        byte p = nibbles(REL + k);
        if (!p || n == MAX_AREAS) break;
        path[n++] = k;
        k = p - 1;
    }
    if (!n) return;
    do {                                        // (k: the one before the last on the path)
        select_area(k);
        k = path[--n];
        byte i = k * 2;
        if (stopped || nib_word(REL_LAST + i) == rec) continue;
        set_nib_word(REL_LAST + i, rec);
        vm_call_at(nib_word(REL_KEY + i));
        select_area(k);
        if (stopped) return;
        if (idx_on) seek(sp - 1); else go_record(int_of(sp - 1));
        sp--;
    } while (n);
    select_area(home);
}

// SET RELATION: the area whose number is in cell x follows this one, with the key that the p-code at this offset gives
static void relate(byte x, word to) {
    byte k = v0[x] - 1;
    if (!need_table()) return;
    if (k == area) { error(ERR_ALIAS); return; }
    set_nibbles(REL + k, area + 1);
    k <<= 1;
    set_nib_word(REL_KEY + k, to);
    set_nib_word(REL_LAST + k, 0);
}
