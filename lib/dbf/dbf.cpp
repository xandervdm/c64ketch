// dbf.cpp - reading, changing and saving dBASE III tables, and their .64X indexes.
// dbf.h explains the ideas and describes every public function: read that first.
//
// THE FILE, as dBASE defined it. Numbers are stored with the low byte first, like on
// the 6502, so the structs in dbf.h can be read straight from the file.
//
//   32 bytes            Header: version, date, number of records, where they start
//   32 bytes per field  FieldDesc: name, type, length, decimals
//   1 byte              0x0D ends the list of fields
//   records             all of the same length, all as text: first a blank or '*'
//                       (deleted), then the fields one after another without gaps
//   1 byte              0x1A, the end of the file
//
// Because all records have the same length, record r starts at header_bytes + r *
// record_bytes. Everything here is built on that.
//
// WHERE A RECORD COMES FROM (read_record). One of three places:
//
//   1. the RAM copy, if the whole table fits in the work buffer ("cached")
//   2. a change slot, if the table is too big for that and the record was changed
//   3. the file on disk
//
// WHERE A CHANGE GOES (write_record). To the RAM copy or to a change slot, never to the
// disk. Only save() writes to the disk.
//
// THE PARTS OF THIS FILE. Sections of code marked "#pragma code(dbf_fcode)" (opening,
// saving, building indexes) and "dbf_scode" (new tables, changing the structure) can be
// put in overlays by the program; what is in "code" is needed all the time.
//
//   dates                      parse_date, format_date
//   Table: opening, reading    open, attach_work_buffer, seek_on, read_record
//   Table: editing             set_field_text, new_record, write_record
//   Table: saving              save, save_in_place (blk_...), write_file
//   Table: structure           create, restructure
//   Index                      find and update (always there); build, merge, save, load
// READING GUIDE. If you want to learn from this file, a good order is: open() (what a .DBF looks
// like), take_bytes() (fast reading, in assembler), seek_on() and read_record() (making the best of
// a drive that can only read forward), set_field_text() and write_record() (changing), and
// then save_in_place(), which works on the blocks of a disk directly.
//
// WORDS USED. "cached": the whole table is in RAM. "slot": a changed record waiting in RAM to be
// saved. "paged": an index too big for RAM. "lfn": the KERNAL's logical file number.
#include "dbf.h"
#include <c64/kernalio.h>
#include <string.h>
#include <c64/memmap.h>
#include <stdlib.h>

namespace Dbf {

// cur_rec when rec_buf holds no record.
static const word NO_RECORD = 0xFFFF;
static const word INDEX_MAGIC = 0x5836;        // "6X"
static const byte INDEX_VERSION = 1;           // 1: negative numbers sort before the others

// The first 12 bytes of a .64X file (described in dbf.h).
struct IndexHeader {
    word magic;
    word record_count;
    byte year, month, day;
    byte field;
    byte key_len;
    byte version;
    word entries;
};

// Capital letter; only a-z change, accented letters don't.
static char upcase(char c) {
    return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

// Is it one of 0-9?
// (Our own instead of isdigit(), which would bring in a table.)
static bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

// ---- Dates ------------------------------------------------------------------------

byte date_order;                         // 0 = DATE_DMY (left uninitialised: it stays in bss)

// What to tell the user when a date is wrong.
const char* date_pattern() {
    return date_order == DATE_MDY ? "MM/DD/YYYY" : date_order == DATE_YMD ? "YYYY-MM-DD" : "DD/MM/YYYY";
}

// Copy a 1 or 2 digit part as 2 digits; returns its value.
static byte put2(char* d, const char* s, byte len) {
    d[0] = len == 2 ? s[0] : '0';
    d[1] = s[len - 1];
    return (byte)((d[0] - '0') * 10 + (d[1] - '0'));
}

// Splits the text at the separators into up to three parts, remembering where each
// begins (part[]) and how many digits it has (len[]). Then finds out which part is the
// year, the month and the day, and checks them.
#pragma code(dbf_rcode)
__noinline static bool parse_date_(const char* s, byte n, char* ymd) {
    while (n && *s == ' ') { s++; n--; }
    while (n && s[n - 1] == ' ') n--;
    // part/len as above; p: the part we are in
    const char* part[3];
    byte len[3] = {0, 0, 0};
    byte p = 0;
    part[0] = s;
    for (byte i = 0; i < n; i++) {
        char c = s[i];
        if (is_digit(c)) {
            len[p]++;
        } else if ((c == '/' || c == '.' || c == '-') && p < 2 && len[p]) {
            part[++p] = s + i + 1;
        } else {
            return false;
        }
    }
    // year, month, day: where each is in the text, and its number of digits
    const char *yp, *mp, *dp;
    byte yl, ml, dl;
    if (p == 0 && len[0] == 8) {                    // YYYYMMDD
        yp = s; mp = s + 4; dp = s + 6;
        yl = 4; ml = dl = 2;
    } else {
        if (p != 2) return false;
        // a 4 digit first part can only be a year: YYYY-MM-DD in any order setting
        byte order = len[0] == 4 ? DATE_YMD : date_order;
        byte yi = order == DATE_YMD ? 0 : 2;
        byte mi = order == DATE_MDY ? 0 : 1;
        byte di = order == DATE_DMY ? 0 : order == DATE_MDY ? 1 : 2;
        yp = part[yi]; yl = len[yi];
        mp = part[mi]; ml = len[mi];
        dp = part[di]; dl = len[di];
    }
    if (ml > 2 || dl > 2 || !ml || !dl) return false;
    if (yl == 2) {                                  // 00-29 = 20xx, 30-99 = 19xx
        bool c21 = yp[0] < '3';
        ymd[0] = c21 ? '2' : '1';
        ymd[1] = c21 ? '0' : '9';
        ymd[2] = yp[0];
        ymd[3] = yp[1];
    } else if (yl == 4) {
        memcpy(ymd, yp, 4);
    } else {
        return false;
    }
    byte m = put2(ymd + 4, mp, ml);
    byte d = put2(ymd + 6, dp, dl);
    ymd[8] = 0;
    // (yy: last two digits of the year, cc: the first two. "& 3" is the remainder by 4 without a
    // division, which a 6502 can't do itself.)
    // leap year: by 4, but not 1800/1900/2100... (by 100 and not by 400)
    byte yy = (byte)((ymd[2] - '0') * 10 + (ymd[3] - '0'));
    byte cc = (byte)((ymd[0] - '0') * 10 + (ymd[1] - '0'));
    bool leap = yy ? (yy & 3) == 0 : (cc & 3) == 0;
    byte most = m == 2 ? (leap ? 29 : 28) : (m == 4 || m == 6 || m == 9 || m == 11) ? 30 : 31;
    return m >= 1 && m <= 12 && d >= 1 && d <= most;
}
#pragma code(code)
bool parse_date(const char* s, byte n, char* ymd) {
    char old = mmap_set(MMAP_RAM);
    bool good = parse_date_(s, n, ymd);
    mmap_set(old);
    return good;
}

// The stored order is always year, month, day; this only moves the pieces.
void format_date(const char* ymd, char* o) {
    // a, b: whichever of day and month comes first and second
    const char* y = ymd;
    const char* m = ymd + 4;
    const char* d = ymd + 6;
    if (date_order == DATE_YMD) {
        memcpy(o, y, 4); o[4] = '-'; o[5] = m[0]; o[6] = m[1]; o[7] = '-'; o[8] = d[0]; o[9] = d[1];
    } else {
        const char* a = date_order == DATE_MDY ? m : d;
        const char* b = date_order == DATE_MDY ? d : m;
        o[0] = a[0]; o[1] = a[1]; o[2] = '/'; o[3] = b[0]; o[4] = b[1]; o[5] = '/'; memcpy(o + 6, y, 4);
    }
    o[10] = 0;
}

// ---- The command channel ----------------------------------------------------
// (Ketch) Closing it makes a drive close all its other files too, so it stays open once there was a table.
static bool command_open;
void close_command() {
    if (command_open) krnio_close(DBF_LFN_CMD);
    command_open = false;
}

// ---- The file that is used now ------------------------------------------------
// (Ketch) Its Reader is kept here, at a fixed place, which makes the code for it much smaller and faster.
enum { JUMP_UNKNOWN, JUMP_YES, JUMP_NO };
#pragma bss(dbf_state)
static Reader rd;
static Reader* rd_of;                           // whose it is
#pragma bss(bss)
static void reader_home() {
    if (rd_of) *rd_of = rd;
    rd_of = nullptr;
}
__noinline static void use(Reader& r) {
    if (rd_of == &r) return;
    reader_home();
    rd_of = &r;
    rd = r;
}
// It is another file from now on
static void new_file(Reader& r, const char* name) {
    use(r);
    rd.name = name;
    rd.jumps = JUMP_UNKNOWN;
}

static void close_file() {
    if (rd.is_open) krnio_close(rd.ch);
    rd.is_open = rd.blocks = false;
}

FieldDesc fields[DBF_MAX_FIELDS];
char rec_buf[DBF_MAX_RECORD];

// ---- Table: basics ----------------------------------------------------------

// (Ketch: the program calls this at the start, after it has cleared the section dbf_state)
void Table::init() {
    dev = 8;
    cur_rec = NO_RECORD;
    // the table's own file is read through channel DBF_LFN_DATA under its own name
    data.name = fname;
    data.ch = DBF_LFN_DATA;
}

bool Table::is_open()          { return opened; }
word Table::record_count()     { return (word)hdr.record_count; }
byte Table::field_count()      { return num_fields; }
word Table::current_record()   { return cur_rec; }
bool Table::fast_seek()        { return can_position; }
bool Table::cached()           { return in_cache; }
bool Table::modified()         { return dirty; }
bool Table::saved_in_place()   { return last_in_place; }

// Forget which records of a cached table were changed (after saving or closing).
void Table::clear_changes() {
    // (one bit per record)
    memset(changed, 0, sizeof(changed));
    change_overflow = false;
    ahead_max = ahead_n = 0;
}
byte Table::device()           { return dev; }
const char* Table::name()      { return fname; }
const char* Table::last_status() { return status; }
const FieldDesc& Table::field(byte idx) { return fields[idx]; }
bool Table::is_deleted()       { return rec_buf[0] == '*'; }
void Table::invalidate()             { cur_rec = NO_RECORD; }

// How many more records can be added or changed before save() is needed. A cached table
// can grow until the buffer is full; otherwise it is the number of free slots.
word Table::changes_left() {
    if (in_cache) {
        unsigned used = (unsigned)hdr.record_count * hdr.record_bytes;
        return (word)((work_size - used) / hdr.record_bytes);
    }
    return slot_max - slot_count;
}

// ---- Drive status and commands ------------------------------------------------

// Every Commodore drive has a command channel (secondary address 15). Reading it gives
// a message such as "62,FILE NOT FOUND,00,00" and clears the error. We keep the text in
// 'status' and return its number. Below 20 is no error on most drives; we only accept
// 0.
byte Table::read_status_on(byte lfn) {
    // KERNAL calls behind these: CHKIN (this file is the input now), CHRIN (get a byte), READST
    // (how did that go), CLRCHN (keyboard and screen again)
    char* buf = status;
    byte i = 0;
    if (krnio_chkin(lfn)) {
        for (;;) {
            char c = krnio_chrin();
            krnioerr st = krnio_status();
            if (st & ~KRNIO_EOF) break;           // timeout / device not present
            if (c == 13) break;
            // (a longer message is read to its end all the same, so that the drive is done with it)
            if (i < sizeof(status) - 1) buf[i++] = c;
            if (st) break;
        }
        krnio_clrchn();
    }
    buf[i] = 0;
    if (i >= 2 && is_digit(buf[0]) && is_digit(buf[1]))
        return (buf[0] - '0') * 10 + (buf[1] - '0');
    return 255;
}

// The drive's status, with its text for the caller (msg may be null).
byte Table::drive_status(char* msg, byte maxlen) {
    byte code = read_status_on(DBF_LFN_CMD);
    if (msg && maxlen) {
        strncpy(msg, status, maxlen - 1);
        msg[maxlen - 1] = 0;
    }
    return code;
}

// Send a command and read the drive's answer.
byte Table::command_on(byte lfn, const char* cmd) {
    serial_write(lfn, cmd, (int)strlen(cmd));
    return read_status_on(lfn);
}

// A command for the table's drive.
byte Table::dos_command(const char* cmd) {
    return command_on(DBF_LFN_CMD, cmd);
}

// ---- Opening ------------------------------------------------------------------

// Open a file for reading on the channel r.ch. KERNAL OPEN succeeds even if there is no
// such file, so the drive must be asked how it went.
bool Table::open_file() {
    krnio_setnam(rd.name);
    rd.pos = 0;
    // (logical file number, drive, secondary address)
    rd.is_open = krnio_open(rd.ch, dev, rd.ch);
    if (rd.is_open && drive_status(nullptr, 0) == 0) return true;
    close_file();                                 // e.g. 62 FILE NOT FOUND
    return false;
}
bool Table::open_on(Reader& r) {
    use(r);
    return open_file();
}

// Close a file opened with open_on(); nothing happens if it isn't open.
void Table::close_on(Reader& r) {
    use(r);
    close_file();
}

// From here on small code matters more than fast code. "outline" looks for pieces of code that
// occur more than once and turns them into subroutines.
#pragma optimize(size, outline)
// (Ketch: dbf_scode has all that opens tables and makes small indexes, dbf_fcode all that saves
// them, dbf_bcode the big indexes. Only one of the three is in memory at a time.)
// A table on a drive that can't jump to a place in a file: use the top three quarters of
// the work buffer for records read ahead, see read_record(). The change slots fill it from
// the bottom; write_record() gives this up when they get there.
void Table::read_ahead_on() {
    ahead_n = 0;
    ahead_max = 0;
    if (in_cache || can_position || !work_buf) return;
    // bytes at the bottom that stay free for change slots
    word first = work_size >> 2;
    ahead_buf = work_buf + first;
    ahead_max = (work_size - first) / hdr.record_bytes;
}
#pragma code(dbf_scode)
#pragma data(dbf_sdata)

// Decides how the table is kept (see "WHERE A RECORD COMES FROM" at the top) and loads
// it if it fits.
Error Table::attach_work_buffer(char* buf, unsigned size) {
    if (dirty) return ERR_RANGE;
    ahead_max = ahead_n = 0;
    work_buf = buf;
    work_size = size;
    in_cache = false;
    slot_count = 0;
    slot_max = 0;
    if (!opened || !work_buf) return OK;

    // Load the whole data area if it fits (with room for some new records:
    // else none could ever be added); otherwise the buffer becomes
    // change slots (record number + record data each).
    // keep: the record to have in rec_buf again at the end
    word keep = cur_rec;
    unsigned long data_bytes = (unsigned long)disk_count * hdr.record_bytes;
    if (data_bytes + DBF_CACHE_SPARE * hdr.record_bytes <= work_size) {
        if (seek(hdr.header_bytes) != OK) return ERR_FILE;
        read_failed = false;
        char* p = work_buf;
        word left = (word)data_bytes;            // (it fits, so it is below 64 KB)
        while (left && !read_failed) {
            word chunk = left > 4096 ? 4096 : left;
            read_bytes(p, chunk);
            p += chunk;
            left -= chunk;
        }
        // (if some of it can't be read, leave the table on the disk: a RAM copy
        // with holes would look like good data when it is saved)
        in_cache = !read_failed;
    }
    forget_places();
    rd.map = nullptr;
    if (!in_cache) {
        work_size -= 2 * DBF_BLOCK_MAP;         // (Ketch: for jumping, see Reader)
        rd.map = (byte*)work_buf + work_size;
        slot_max = (word)(work_size / (hdr.record_bytes + 2));
        read_ahead_on();
    }
    cur_rec = NO_RECORD;
    if (keep != NO_RECORD && keep < record_count()) read_record(keep);
    return OK;
}

// Opens the command channel and the file, reads the header and the fields, and tries
// out whether the drive can jump to a place in the file. Leaves record 0 in rec_buf.
// The program should call attach_work_buffer() afterwards: without it the table can
// only be read.
Error Table::open(const char* filename, byte device) {
    close();
    dev = device;
    strncpy(fname, filename, sizeof(fname) - 1);
    fname[sizeof(fname) - 1] = 0;
    new_file(data, fname);

    // (An empty name: only the channel is opened, no command is sent.)
    // Command channel stays open while the table is open
    strcpy(status, "DEVICE NOT PRESENT");
    krnio_setnam("");
    if (!command_open) {
        if (!krnio_open(DBF_LFN_CMD, dev, 15))
            return ERR_FILE;
        command_open = true;
        if (krnio_status() & KRNIO_NODEVICE) {
            close_command();
            return ERR_FILE;
        }
    }
    status[0] = 0;
    if (!open_on(data)) {
        close_command();
        return ERR_FILE;
    }
    opened = true;

    read_failed = false;
    read_bytes((char*)&hdr, sizeof(Header));
    // Is this a dBASE file at all? The lower three bits of the first byte are 3 in all
    // dBASE III files (0x83: with a memo file). 65 bytes is a header with one field.
    if ((hdr.version & 0x07) != 0x03 || hdr.header_bytes < 65 || hdr.record_bytes < 2 ||
        hdr.record_count > 65000) {
        close();
        return ERR_FORMAT;
    }
    if (hdr.record_bytes > DBF_MAX_RECORD) {
        close();
        return ERR_TOO_BIG;
    }

    // Field descriptors follow the header and end with a 0x0D byte
    // offset: where the next field starts in a record
    word offset = 1;                       // byte 0 of a record is the deletion flag
    num_fields = 0;
    for (;;) {
        if (rd.pos + 32 >= hdr.header_bytes) break;
        // The list can end anywhere, so the first byte of each 32 is looked at alone.
        char first;
        read_bytes(&first, 1);
        if (first == 0x0D) break;
        if (num_fields == DBF_MAX_FIELDS) {    // more fields than we can handle
            close();
            return ERR_TOO_BIG;
        }
        FieldDesc& f = fields[num_fields];
        f.name[0] = first;
        read_bytes((char*)&f + 1, sizeof(FieldDesc) - 1);
        read_bytes(nullptr, 32 - sizeof(FieldDesc));
        f.name[10] = 0;
        fields[num_fields].offset = offset;
        offset += f.length;
        num_fields++;
    }
    if (num_fields == 0 || offset > hdr.record_bytes || read_failed) {
        close();
        return ERR_FORMAT;
    }

    // Rather than asking the drive which model it is, just try: this also works with drives that
    // didn't exist when this was written.
    // Can this drive position inside an ordinary file?
    can_position = try_position(hdr.header_bytes);
    if (!can_position) {
        // the failed command may have disturbed the channel: start again
        close_on(data);
        if (!open_on(data)) {
            close();
            return ERR_FILE;
        }
    }

    disk_count = (word)hdr.record_count;
    dirty = false;
    slot_count = 0;
    slot_max = 0;
    in_cache = false;
    cur_rec = NO_RECORD;
    work_buf = nullptr;          // attach_work_buffer() again after (re)opening
    work_size = 0;

    if (disk_count > 0)
        read_record(0);
    return OK;
}

#pragma code(code)
#pragma data(data)
// Unsaved changes are lost: asking the user is up to the program.
void Table::move_work_buffer(char* to) {
    if (to == work_buf) return;
    memmove(to, work_buf, work_size + (in_cache ? 0 : 2 * DBF_BLOCK_MAP));
    reader_home();
    if (data.map) data.map = (byte*)to + work_size;
    ahead_buf = to + (ahead_buf - work_buf);
    work_buf = to;
}

void Table::buffer_moved(word d) {
    reader_home();
    if (data.map) data.map += d;
    work_buf += d;
    ahead_buf += d;
}

void Table::forget_places() { new_file(data, fname); }

void Table::forget() {
    opened = false;
    close();
}

void Table::close() {
    if (opened) {
        krnio_clrchn();
        close_on(data);
        opened = false;
    }
    num_fields = 0;
    cur_rec = NO_RECORD;
    in_cache = false;
    dirty = false;
    slot_count = 0;
    clear_changes();
}

// ---- Low level reading --------------------------------------------------------

#ifndef DBF_PLAIN_READ
// Take up to 'left' (not 0) bytes from the drive that is talking, to dst, or nowhere if that
// is nullptr. Stops after the last byte of the file or at an error, see the KERNAL's status
// byte at $90; returns how many are missing.
__noinline static word take_bytes(char* dst, word left) {
    return __asm {
        lda dst                 // (in the compiler's work registers: changing dst and left
        sta __addr              // themselves is undefined)
        lda dst + 1
        sta __addr + 1
        ldy #0
        ldx left + 1
        lda left
        sta __accu
        beq even                // the high byte counts the parts of 256 still to begin,
        inx                     // so that both can simply count down to 0
    even:
        stx __accu + 1
    next:
        jsr $ffa5               // ACPTR: a byte from the serial bus (leaves Y alone)
        ldx $90
        bne special
        ldx __addr + 1
        beq count
        sta (__addr), y
        iny
        bne count
        inc __addr + 1
    count:
        dec __accu
        bne next
        dec __accu + 1
        bne next
        beq end
    special:
        cpx #$40                // the last byte of the file?
        bne end                 // no, an error: the byte is not good
        ldx __addr + 1
        beq last
        sta (__addr), y
    last:
        dec __accu
        bne end
        dec __accu + 1
    end:                        // the result is what is left, in accu
        lda __accu
        beq done
        dec __accu + 1
    done:
    };
}

#endif

// Read up to n bytes from the open file lfn; returns how many there were. Without dst
// (nullptr) they are thrown away. Like krnio_read(), but it takes the bytes straight from
// the serial bus routine instead of through CHRIN and three functions, which is several times
// as fast with a quick drive. (DBF_PLAIN_READ: without assembler, for the tests.)
word serial_read(byte lfn, char* dst, word n) {
    if (!n || krnio_pstatus[lfn] == KRNIO_EOF || !krnio_chkin(lfn)) return 0;
    word left = n;
#ifdef DBF_PLAIN_READ
    krnioerr st;
    do {
        char ch = krnio_chrin();
        st = krnio_status();
        if (st && st != KRNIO_EOF) break;
        if (dst) *dst++ = ch;
        left--;
    } while (left && !st);
#else
    left = take_bytes(dst, left);
    krnioerr st = krnio_status();
#endif
    krnio_clrchn();
    krnio_pstatus[lfn] = st;
    return n - left;
}

// Write n bytes to the open file lfn. Like krnio_write(), but several times as fast with a
// quick drive: straight to the serial bus routine. Returns n, or 0 if the file isn't open.
__noinline int serial_write(byte lfn, const char* src, int n) {
#ifdef DBF_PLAIN_READ
    return krnio_write(lfn, src, n) == n ? n : 0;
#else
    return __asm {
        ldx lfn
        jsr $ffc9               // CHKOUT
        lda #0
        sta __accu
        sta __accu + 1
        bcs end
        lda src
        sta __addr
        lda src + 1
        sta __addr + 1
        ldy #0
        ldx n + 1               // count down like take_bytes(), in __tmp and X
        lda n
        sta __tmp
        beq even
        inx
    even:
        txa
        beq sent                // n is 0
    next:
        lda (__addr), y
        jsr $ffa8               // CIOUT: a byte to the serial bus (leaves X and Y alone)
        iny
        bne count
        inc __addr + 1
    count:
        dec __tmp
        bne next
        dex
        bne next
    sent:
        jsr $ffcc               // CLRCHN
        lda n
        sta __accu
        lda n + 1
        sta __accu + 1
    end:
    };
#endif
}

// Ask the drive to go to a place in the file. False if it doesn't know how.
bool Table::try_position(unsigned long pos) {
    // "P" + channel (secondary address) + 32 bit little endian byte offset.
    // Understood for ordinary files by SD2IEC; a stock 1541 only accepts it
    // for REL files.
    // (serial_write() and not a text function, because the offset can contain 0 bytes)
    char cmd[6];
    cmd[0] = 'P';
    cmd[1] = rd.ch;
    *(unsigned long*)(cmd + 2) = pos;
    if (serial_write(DBF_LFN_CMD, cmd, 6) != 6)
        return false;
    if (drive_status(nullptr, 0) != 0)
        return false;
    rd.pos = pos;
    krnio_pstatus[rd.ch] = KRNIO_OK;            // clear a previous end-of-file
    return true;
}

// JUMPING ON A 1541 (Ketch). The drive can read any single block, see save_in_place(). So: find the first block of the
// file in the directory, follow the links to the right one, and note where some of them are for the next time.
// Following a link takes about 0.2 seconds, reading the block 0.6: the KERNAL is slow, so only what is needed is read.

static byte blk_channel;                        // for the block commands: the secondary address of the buffer
// Send one of the block commands (see save_in_place()): '1' or '2' for U1 and U2, with a track and a sector, or 'P' for B-P
// with a position. True: 00, OK.
static char cmd_u[] = "U1:0 0 000 000", cmd_p[] = "B-P:0 000";
static void three_digits(char* to, byte n) {
    byte i = 3;
    while (i) { to[--i] = '0' + n % 10; n /= 10; }
}
__noinline bool Table::blk_command(char op, byte a, byte b) {
    char* c = cmd_p;
    if (op == 'P') {
        cmd_p[4] = '0' + blk_channel;
        three_digits(cmd_p + 6, a);
    } else {
        c = cmd_u;
        cmd_u[1] = op;
        cmd_u[3] = '0' + blk_channel;
        three_digits(cmd_u + 7, a);
        three_digits(cmd_u + 11, b);
    }
    return command_on(DBF_LFN_CMD, c) == 0;
}

// Make the channel a buffer
bool Table::buffer_channel() {
    if (rd.blocks) return true;
    close_file();
    krnio_setnam("#");
    rd.is_open = rd.blocks = krnio_open(rd.ch, dev, rd.ch);
    rd.block = 0xFFFF;
    rd.pos = 0xFFFFFFFF;                        // (nowhere yet)
    return rd.blocks && read_status_on(DBF_LFN_CMD) == 0;
}

static byte buffer_read(char* to, byte n) {
    krnio_pstatus[rd.ch] = KRNIO_OK;               // (the end of the buffer isn't that of the file)
    return serial_read(rd.ch, to, n);
}

// Read block t/s, which has this number in the file, into the buffer
bool Table::get_block(byte t, byte s, word number) {
    blk_channel = rd.ch;
    if (!t || !blk_command('1', t, s) || buffer_read((char*)&rd.next_t, 2) != 2) return false;
    rd.left = rd.next_t ? 254 : rd.next_s - 1;  // (the last one: up to where it is used)
    rd.block = number;
    byte k = (byte)(number / rd.step);
    if (k < DBF_BLOCK_MAP && k * rd.step == number) { rd.map[k] = t; rd.map[k + DBF_BLOCK_MAP] = s; }
    return true;
}

// Look for the file in the directory. A block of that is a link too, and then 8 times 30 bytes, with 2 between them.
void Table::find_start() {
    char e[32];
    const char* name = rd.name;
    byte t = 18, s = 1;
    rd.step = 255;
    memset(rd.map, 0, DBF_BLOCK_MAP);
    if (!buffer_channel()) t = 0;
    else if (get_block(40, 0, 1) && rd.next_t == 40) { t = 40; s = 3; }     // a 1581
    bool found = false;
    while (!found && get_block(t, s, 1)) {
        t = rd.next_t;
        s = rd.next_s;
        for (byte k = 0; k < 8 && !found; k++) {
            buffer_read(e, 30);
            if (k < 7) buffer_read(e + 30, 2);
            found = true;
            for (byte i = 0; i < 16; i++) {
                char c = name[i];
                if (e[i + 3] != (c ? c : 0xA0)) { found = false; break; }
                if (!c) break;
            }
            if (!(e[0] & 0x80)) found = false;
        }
    }
    rd.jumps = JUMP_NO;
    if (found) {
        rd.step = (byte)(*(word*)(e + 28) / DBF_BLOCK_MAP) + 1;     // (its number of blocks)
        if (get_block(e[1], e[2], 0)) rd.jumps = JUMP_YES;
        // Is it really the table? (On a 1581 there could be another one with this name in the main directory)
        if (rd_of == &data && (buffer_read(e, 12) != 12 || *(word*)(e + 8) != hdr.header_bytes || *(word*)(e + 10) != hdr.record_bytes))
            rd.jumps = JUMP_NO;
    }
    rd.block = 0xFFFF;
}

bool Table::can_jump(Reader& r) {
    if (can_position) return true;
    use(r);
    if (rd.jumps == JUMP_UNKNOWN && rd.map) find_start();
    return rd.jumps == JUMP_YES;
}

// Get the block with byte pos of the file, and go to that byte
bool Table::jump(unsigned long pos) {
    if (!buffer_channel()) return false;
    word want = (word)(pos / 254);
    byte off = (byte)pos + 2 * (byte)want;      // (pos % 254)
    // Begin at the nearest block that is known: the one in the buffer, or one of the map
    word k = want / rd.step;
    if (k >= DBF_BLOCK_MAP) k = DBF_BLOCK_MAP - 1;
    byte m = (byte)k;
    while (!rd.map[m]) m--;
    word near = m * rd.step;
    if (rd.block == 0xFFFF || want < rd.block || near > rd.block)
        if (!get_block(rd.map[m], rd.map[m + DBF_BLOCK_MAP], near)) return false;
    while (rd.block != want) if (!get_block(rd.next_t, rd.next_s, rd.block + 1)) return false;
    rd.left = (rd.next_t ? 254 : rd.next_s - 1) - off;
    blk_channel = rd.ch;
    return blk_command('P', off + 2, 0);
}

// Make sure that the next byte read from r is the one at 'pos'. Three ways, best first:
// we are already there; the drive can jump (P command); read and throw away what is in
// between. Without the P command, going back means opening the file again and reading
// from the start, which is why big tables are slow on a 1541.
Error Table::seek_on(Reader& r, unsigned long pos) {
    if (!opened) return ERR_NOT_OPEN;
    use(r);
    // skip: how far to go on from here; negative: back
    long skip = pos - rd.pos;
    if (rd.is_open && !skip) return OK;
    if (can_position) {
        if (rd.is_open && try_position(pos)) return OK;
    } else if (pos >= (&r == &data ? 1000 : 13) && (!rd.is_open || rd.blocks || skip < 0 || skip > 1000) && can_jump(r) && jump(pos)) {
        // (A 1541. Not for the first records of a table: when it is read from the beginning, reading on is quicker than
        // block after block. Nor for the first entry of an index, from where all of it is read.)
        rd.pos = pos;
        return OK;
    }
    if (!rd.is_open || rd.blocks || skip < 0) {
        // (re)open; without the P command the only way back is from the start
        close_file();
        if (!open_file()) return ERR_FILE;
        if (can_position && pos && try_position(pos)) return OK;
        skip = pos;
    }
    // Bytes to throw away; the drive has to send them all the same
    while (skip) {
        word k = skip > 0x7000 ? 0x7000 : (word)skip;
        // An error, or the end of the file: the drive has closed the channel, and asking a
        // 1541 for more could make the C64 wait for ever. With the file closed here too,
        // read_on() fails and gets the drive's message.
        if (serial_read(rd.ch, nullptr, k) != k || krnio_pstatus[rd.ch]) {
            close_file();
            break;
        }
        skip -= k;
    }
    rd.pos = pos;
    return OK;
}

// Read n bytes from where the channel is. If the drive gives less (a bad sector, a drive
// switched off, a file shorter than its header says), the rest is blank and read_failed
// is set: such data must never be written back. The drive's own answer can't be relied
// on for this: some just end the file and report "00, OK".
void Table::read_on(Reader& r, char* dst, word n) {
    use(r);
    rd.pos += n;
    if (rd.blocks) {
        while (n) {
            if (!rd.left && !get_block(rd.next_t, rd.next_s, rd.block + 1)) break;
            byte k = rd.left;
            if (n < k) k = (byte)n;
            if (buffer_read(dst, k) != k) break;
            dst += k;
            n -= k;
            rd.left -= k;
        }
    } else if (rd.is_open) {
        word got = serial_read(rd.ch, dst, n);
        if (dst) dst += got;
        n -= got;
    }
    if (n) {                                     // not all of it came
        if (dst) memset(dst, ' ', n);
        read_failed = true;
        if (drive_status(nullptr, 0) == 0) status[0] = 0;    // ("00, OK" would mislead)
        close_file();                            // (opened again for the next record)
    }
}

// The same for the table's own file.
Error Table::seek(unsigned long pos) {
    return seek_on(data, pos);
}

// Read from the table's own file.
void Table::read_bytes(char* dst, word n) {
    read_on(data, dst, n);
}

// Close the table's file for now; seek_on() opens it again when needed.
void Table::park() {
    close_on(data);
}

// ---- Records -------------------------------------------------------------------

// A change slot is the record's number (2 bytes), then its new contents. This gives the
// address of the contents.
char* Table::slot_data(word slot) {
    return work_buf + slot * (hdr.record_bytes + 2) + 2;
}

// The slot holding a record, or -1. The slots are in the order the changes were made,
// so all of them may have to be looked at.
int Table::find_slot(word rec_no) {
    // (stepping through, not slot_data(i): a multiplication per slot is slow)
    // p: the start of slot i, where its record number is
    const char* p = work_buf;
    for (word i = 0; i < slot_count; i++) {
        if (*(const word*)p == rec_no) return (int)i;
        p += hdr.record_bytes + 2;
    }
    return -1;
}

// Read cnt records from the file. False if not all of them could be read.
__noinline bool Table::fetch(word first, word cnt, char* to) {
    word rb = hdr.record_bytes;
    if (seek(hdr.header_bytes + (unsigned long)first * rb) != OK) return false;
    read_failed = false;
    read_bytes(to, cnt * rb);
    return !read_failed;
}

// Get a record into rec_buf, from wherever it is. Costs nothing if it is there already.
Error Table::read_record(word rec_no) {
    if (!opened) return ERR_NOT_OPEN;
    if (rec_no >= record_count()) return ERR_RANGE;
    if (rec_no == cur_rec) return OK;

    word rb = hdr.record_bytes;
    if (in_cache) {
        memcpy(rec_buf, work_buf + rec_no * rb, rb);
    } else {
        int s = find_slot(rec_no);
        if (s >= 0) {
            memcpy(rec_buf, slot_data((word)s), rb);
        } else {
            // Going back on a drive that can't jump means reading from the start of the file.
            // So as many records as fit are read at once: from here on, or, when jumping back
            // or far ahead, most of them before this one (see read_ahead_on()).
            // One test instead of two: is rec_no outside ahead_first ... ahead_first + ahead_n - 1?
            // If it is before ahead_first, the subtraction goes below 0, which for a word is a
            // number near 65535, and so also too big. The other tests with (word) here use the same
            // trick.
            if ((word)(rec_no - ahead_first) >= ahead_n) {
                cur_rec = NO_RECORD;
                word cnt = ahead_max;
                if (cnt) {
                    word first = rec_no;
                    // Reading on just after what we have? Then start at this record. Otherwise the
                    // user jumped: take three quarters before the record and a quarter after it, so
                    // that paging back from here is quick too.
                    if ((word)(first - ahead_first - ahead_n) >= cnt) {   // (back: wraps round)
                        // (Ketch: only this one if jumping is quick; then 2, 4 ... as long as it goes on)
                        if (can_jump(data)) cnt = 1;
                        else {
                            first -= cnt - (cnt >> 2) - 1;       // (this one included)
                            if (first > rec_no) first = 0;       // (wrapped round)
                        }
                    } else if (ahead_n && cnt > 2 * ahead_n) cnt = 2 * ahead_n;
                    ahead_first = first;
                    ahead_n = 0;
                    first = disk_count - first;
                    if (cnt > first) cnt = first;
                    if (fetch(ahead_first, cnt, ahead_buf)) ahead_n = cnt;
                    else ahead_max = 0;                  // one by one, to find the bad one
                }
                if (!ahead_n && !fetch(rec_no, 1, rec_buf)) return ERR_FILE;
            }
            if (ahead_n) memcpy(rec_buf, ahead_buf + (rec_no - ahead_first) * rb, rb);
        }
    }
    cur_rec = rec_no;
    return OK;
}

// Compares the names without looking at capitals.
int Table::find_field(const char* fieldname) {
    for (byte i = 0; i < num_fields; i++) {
        const char* a = fields[i].name;
        const char* b = fieldname;
        // a stops at the end of the field's name or at the first difference
        while (*a && upcase(*a) == upcase(*b)) { a++; b++; }
        if (*a == 0 && *b == 0) return i;
    }
    return -1;
}

// The field's text without the blanks that only fill up the field.
void Table::get_field(byte idx, char* out) {
    if (idx >= num_fields) { out[0] = 0; return; }
    // src: the field in the record; there is no 0 at its end, only its length says where it stops
    const char* src = rec_buf + fields[idx].offset;
    byte len = fields[idx].length;

    if (fields[idx].type == 'N' || fields[idx].type == 'F') {
        while (len && *src == ' ') { src++; len--; }
    }
    memcpy(out, src, len);
    while (len && out[len - 1] == ' ') len--;
    out[len] = 0;
}

// The field's text the way the user sees it.
void Table::format_field(byte idx, char* out) {
    get_field(idx, out);
    char t = fields[idx].type;
    if (t == 'D' && strlen(out) == 8) {
        char d[11];
        format_date(out, d);
        strcpy(out, d);
    } else if (t == 'L') {
        char c = upcase(out[0]);
        if (c == 'T' || c == 'Y')      out[0] = 'Y';
        else if (c == 'F' || c == 'N') out[0] = 'N';
        else                           out[0] = 0;
        out[1] = 0;
    }
}

// ---- Editing ---------------------------------------------------------------------

// Check what the user typed and store it the way dBASE does. Nothing is changed in
// rec_buf if the text isn't valid.
Error Table::set_field_text(byte idx, const char* text) {
    if (idx >= num_fields) return ERR_RANGE;
    const FieldDesc& f = fields[idx];
    char* dst = rec_buf + fields[idx].offset;
    byte len = f.length;

    // trim surrounding blanks
    while (*text == ' ') text++;
    byte tl = (byte)strlen(text);
    while (tl && text[tl - 1] == ' ') tl--;

    char t = f.type;
    if (t == 'M') return ERR_READONLY;

    if (t == 'N' || t == 'F') {
        // num: the number being put together, n characters so far; i: place in the typed text;
        // int_digits and frac: digits before and after the point
        // [-]digits[.digits], stored right aligned with exactly 'decimals' places
        char num[32];
        byte n = 0, i = 0;
        if (tl == 0) {
            memset(dst, ' ', len);
            return OK;
        }
        if (text[i] == '-' || text[i] == '+') {
            if (text[i] == '-') num[n++] = '-';
            i++;
        }
        byte int_digits = 0;
        while (i < tl && is_digit(text[i])) {
            if (n >= 30) return ERR_VALUE;
            num[n++] = text[i++];
            int_digits++;
        }
        // The length with all decimals: must fit the field, and num[] too
        word full = n;
        if (f.decimals) full += f.decimals + 1;
        if (full > len || full > sizeof(num)) return ERR_VALUE;
        byte frac = 0;
        // (the point is always stored, whether it was typed or not: "12", "12." and "12.0")
        if (f.decimals) num[n++] = '.';
        if (i < tl && text[i] == '.') {
            i++;
            while (i < tl && is_digit(text[i])) {
                if (frac < f.decimals) num[n++] = text[i];
                else if (text[i] != '0') return ERR_VALUE;   // too many decimals
                frac++;
                i++;
            }
        }
        if (i != tl || (int_digits == 0 && frac == 0)) return ERR_VALUE;
        for (byte k = frac; k < f.decimals; k++) num[n++] = '0';
        memset(dst, ' ', len - n);
        memcpy(dst + len - n, num, n);
        return OK;
    }

    if (t == 'D') {
        if (tl == 0) {                        // no date
            memset(dst, ' ', len);
            return OK;
        }
        if (len < 8) return ERR_VALUE;
        char ymd[9];
        if (!parse_date(text, tl, ymd)) return ERR_VALUE;
        memcpy(dst, ymd, 8);
        return OK;
    }

    if (t == 'L') {
        char c = tl ? upcase(text[0]) : 0;
        if (tl > 1) return ERR_VALUE;
        if (c == 'Y' || c == 'T')      dst[0] = 'T';
        else if (c == 'N' || c == 'F') dst[0] = 'F';
        else if (c == 0 || c == '?')   dst[0] = '?';
        else return ERR_VALUE;
        return OK;
    }

    // character (and anything unknown): left aligned, blank padded
    if (tl > len) return ERR_VALUE;
    memcpy(dst, text, tl);
    memset(dst + tl, ' ', len - tl);
    return OK;
}

// Only marks the record; it is really removed by save() with pack = true.
void Table::set_deleted(bool deleted) {
    rec_buf[0] = deleted ? '*' : ' ';
}

// The record doesn't exist until write_record().
void Table::new_record() {
    memset(rec_buf, ' ', hdr.record_bytes);
    // logical fields start as '?' (unknown), like dBASE
    for (byte i = 0; i < num_fields; i++)
        if (fields[i].type == 'L') rec_buf[fields[i].offset] = '?';
    cur_rec = NEW_RECORD;
}

#pragma code(dbf_fcode)
// Keep rec_buf as the current record, or add it as a new one, in memory.
// (Ketch: with what saves, because it is only needed after a change)
Error Table::write_record() {
    if (!opened) return ERR_NOT_OPEN;
    word rb = hdr.record_bytes;
    word rec = cur_rec;
    // adding: a new record; rec: the number it has, or will get
    bool adding = (rec == NEW_RECORD);
    if (!adding && rec >= record_count()) return ERR_RANGE;
    if (adding) {
        if (record_count() >= 65000) return ERR_FULL;
        rec = record_count();
    }

    // In the RAM copy. A bit in changed[] notes which records differ from the disk, so
    // that an in-place save can write just those. Added records need no note: they are
    // the ones from disk_count on.
    if (in_cache) {
        if (adding && changes_left() == 0) return ERR_FULL;
        memcpy(work_buf + rec * rb, rec_buf, rb);
        if (rec < disk_count) {               // remember it for an in-place save
            // One bit per record: rec >> 3 (divided by 8) is the byte, rec & 7 (the remainder) the
            // bit.
            if (rec < DBF_CHANGE_BITS) changed[rec >> 3] |= (byte)(1 << (rec & 7));
            else change_overflow = true;
        }
    // In a change slot: the record's own if it has one, else a new one.
    } else {
        int s = adding ? -1 : find_slot(rec);
        if (s < 0) {
            if (slot_count >= slot_max) return ERR_FULL;
            s = (int)slot_count++;
            *(word*)(slot_data((word)s) - 2) = rec;
            // The slots have grown into the records read ahead: give those up, changes matter more
            if (slot_data(slot_count) > ahead_buf) ahead_max = ahead_n = 0;
        }
        memcpy(slot_data((word)s), rec_buf, rb);
    }
    if (adding) hdr.record_count++;
    cur_rec = rec;
    dirty = true;
    return OK;
}
#pragma code(code)

#pragma code(dbf_fcode)
#pragma data(dbf_fdata)
// ---- Saving ----------------------------------------------------------------------

// Write the complete table to the file opened as 'lfn': the way to save when it can't
// be done in place. rec_buf is used to carry the data, a piece at a time.
// ERR_FILE if the old file can't be read completely.
Error Table::write_file(byte lfn, bool pack) {
    read_failed = false;
    word rb = hdr.record_bytes;
    word total = record_count();

    // count the records that will be written
    // keep: how many records the new file will have. It must be known first, because it is in the
    // header, and a file on these drives can only be written from start to end.
    word keep = total;
    if (pack) {
        keep = 0;
        for (word r = 0; r < total; r++) {
            if (read_record(r) != OK) return ERR_FILE;
            if (!is_deleted()) keep++;
        }
    }

    // 1. Header: copied byte for byte from the file, with the new record count
    if (seek(0) != OK) return ERR_FILE;
    // (The header is copied and not made again, so that anything another program keeps in its
    // unused bytes survives.)
    word left = hdr.header_bytes;
    bool first = true;
    while (left) {
        word chunk = left > DBF_MAX_RECORD ? DBF_MAX_RECORD : left;
        read_bytes(rec_buf, chunk);
        if (first) {
            rec_buf[4] = (char)keep;
            rec_buf[5] = (char)(keep >> 8);
            rec_buf[6] = 0;
            rec_buf[7] = 0;
            first = false;
        }
        serial_write(lfn, rec_buf, chunk);
        left -= chunk;
    }
    if (read_failed) return ERR_FILE;
    cur_rec = NO_RECORD;          // rec_buf was used as a transfer buffer

    // 2. Records: the RAM copy, or the unchanged ones from the file in order. As many as
    // fit in rec_buf at a time: changing between reading and writing takes a while.
    if (!in_cache && disk_count && seek(hdr.header_bytes) != OK) return ERR_FILE;
    // per: records that fit in rec_buf at a time; change: the next record that has a change slot
    word per = DBF_MAX_RECORD / rb;
    word change = in_cache ? 0xFFFF : next_change(0xFFFF);
    for (word r = 0; r < total;) {
        // k: records to do in this round
        word k = total - r;
        if (k > per) k = per;
        if (!in_cache && r < disk_count) {
            // d: how many of them the file has; the rest were added since
            word d = disk_count - r;
            read_bytes(rec_buf, (d < k ? d : k) * rb);       // also the changed ones
            if (read_failed) return ERR_FILE;
        }
        // at: the next record that was read; to: where the next record to be written goes. They
        // only differ after a deleted record was left out (or was added, so not read at all).
        const char* at = rec_buf;
        char* to = rec_buf;
        for (; k; k--) {
            const char* src = at;
            if (in_cache || r >= disk_count || r == change) {
                src = record_source(r);
                if (r == change) change = next_change(r);
            }
            if (!pack || src[0] != '*') {
                if (src != to) memcpy(to, src, rb);
                to += rb;
            }
            at += rb;
            r++;
        }
        serial_write(lfn, rec_buf, (int)(to - rec_buf));
    }
    cur_rec = NO_RECORD;

    // 3. dBASE end-of-file marker
    char eof = 0x1A;
    serial_write(lfn, &eof, 1);

    return OK;
}

// ---- Saving in place (Commodore disk formats) ---------------------------------
//
// The file's blocks are reached with the drive's block commands through a
// buffer channel ("#", secondary address 4 on DBF_LFN_WRITE):
//   U1:4 0 t s   read block t/s into the buffer
//   B-P:4 n      set the buffer pointer
//   U2:4 0 t s   write the buffer back to block t/s
// Each block holds a 2 byte link (next track/sector, or 0 and the index of the
// last used byte) and 254 bytes of the file. (With spaces: VICE's virtual drives don't
// take commas here, as real drives do.)

// WHY THIS IS WORTH THE TROUBLE: DOS can read a file, write a new one, or add to the end of one,
// but not change something in the middle. Changing one record of a big table would mean copying all
// of it: 50 seconds instead of one, in one test, and on a 1541 many minutes.
//
// A 1541 or 1581 can also read and write any single block of the disk, whatever it is part of. So
// we find the file in the directory ourselves, follow its chain of blocks to the right one, change
// the bytes and write it back. DOS doesn't need to know: the length of the file, its blocks and the
// directory stay the same. (New records do make it longer; for that DOS's own "append" is used.)
//
// This needs care: a mistake here can damage other files. Hence the checks at every step, and the
// rule that only bytes inside the existing file are ever changed.
//
// Our secondary address for the buffer channel; it is also the first number in the commands.
static const byte BLK_SA = DBF_LFN_WRITE;

// Read from the buffer channel. The drive may flag end-of-data at the end of a buffer;
// that must not stop the next read after a new B-P, so the flag that the kernalio
// library remembers is cleared first.
int dbf_blk_read(char* dst, int n) {
    krnio_pstatus[DBF_LFN_WRITE] = KRNIO_OK;
    return (int)serial_read(DBF_LFN_WRITE, dst, n);
}
// What save_in_place() reports. NO: this isn't a Commodore disk, or the file isn't as
// expected; nothing was changed, so write a complete file instead. FAILED: an error
// after something may have been written.
enum { INPLACE_DONE = 0, INPLACE_NO = 1, INPLACE_FAILED = 2 };


// Read block t/s into the drive's buffer. The first two bytes, the link to the next
// block, are remembered in nxt_t/nxt_s.
bool Table::blk_load(byte t, byte s) {
    if (!blk_command('1', t, s)) return false;
    if (!blk_command('P', 0, 0)) return false;
    // the link: track and sector of the next block. In the last block the track is 0, and the
    // sector is the position of the last byte used.
    char lnk[2];
    if (dbf_blk_read(lnk, 2) != 2) return false;
    blk_t = t;
    blk_s = s;
    nxt_t = (byte)lnk[0];
    nxt_s = (byte)lnk[1];
    blk_dirty = false;
    return true;
}

// Write the buffer back to its block, if anything in it was changed.
bool Table::blk_flush() {
    if (!blk_dirty) return true;
    blk_dirty = false;
    return blk_command('2', blk_t, blk_s);
}

// Go on to block number 'idx' of the file, counted from 0, by following the links. Only
// forward: the changes are made in ascending order. False if the file ends earlier.
bool Table::blk_goto(word idx) {
    while (blk_idx < idx) {
        if (!blk_flush() || nxt_t == 0) return false;
        if (!blk_load(nxt_t, nxt_s)) return false;
        blk_idx++;
    }
    return blk_idx == idx;
}

// Overwrite n bytes at file offset pos. All must be inside the existing file, but they
// may be spread over several blocks, each holding 254 bytes of the file.
bool Table::blk_patch(unsigned long pos, const char* src, word n) {
    while (n) {
        // idx: which block of the file; off: the place in its 254 bytes; k: how many go into this
        // one. The first two bytes of a block are the link, hence off + 2.
        word idx = (word)(pos / 254);
        byte off = (byte)(pos % 254);
        if (!blk_goto(idx)) return false;
        word k = 254 - off;
        if (k > n) k = n;
        if (nxt_t == 0 && off + k + 1 > nxt_s) return false;   // past the end of the file
        if (!blk_command('P', off + 2, 0)) return false;
        if (serial_write(DBF_LFN_WRITE, src, k) != (int)k) return false;
        blk_dirty = true;
        pos += k;
        src += k;
        n -= k;
    }
    return true;
}

// Goes through the changed records in ascending order: the next one after 'after'
// (0xFFFF = start), or 0xFFFF if there are no more. Added records are not included.
word Table::next_change(word after) {
    // start: the lowest number that will do
    word start = after == 0xFFFF ? 0 : after + 1;
    if (in_cache) {
        // The bitmap is in order already, so the first bit found is the answer.
        word end = disk_count < DBF_CHANGE_BITS ? disk_count : DBF_CHANGE_BITS;
        for (word r = start; r < end; r++)
            if (changed[r >> 3] & (1 << (r & 7))) return r;
        return 0xFFFF;
    }
    // The slots are in the order the changes were made, so all are looked at for the lowest one.
    word best = 0xFFFF;
    const char* p = work_buf;
    for (word i = 0; i < slot_count; i++) {
        word r = *(const word*)p;
        if (r >= start && r < disk_count && r < best) best = r;
        p += hdr.record_bytes + 2;
    }
    return best;
}

// Where the current contents of a changed or added record are in RAM; null if the
// record wasn't changed (then it is only on disk).
const char* Table::record_source(word r) {
    if (in_cache) return work_buf + r * hdr.record_bytes;
    int s = find_slot(r);
    return s >= 0 ? slot_data((word)s) : nullptr;
}

// Update the file where it is on the disk, rather than writing all of it again. The
// order of the steps matters: at no moment is there a table on the disk that can't be
// read. Changed records first; then the new ones are appended, where nobody sees them
// yet; the record count in the header comes last and makes them part of the table.
//
// (The labels are here because every way out must close the buffer channel and open the
// data channel again.)
byte Table::save_in_place() {
    if (in_cache && change_overflow) return INPLACE_NO;
    word rb = hdr.record_bytes;
    word total = record_count();

    // The data channel's drive buffer may hold a block we are about to change.
    close_on(data);
    krnio_setnam("#");
    if (!krnio_open(DBF_LFN_WRITE, dev, BLK_SA)) return INPLACE_NO;
    blk_channel = BLK_SA;
    byte result = INPLACE_NO;
    char* buf = rec_buf;                       // used as a block buffer
    cur_rec = NO_RECORD;

    // 1. Directory: 1581 header at 40/0 ("D"), 1541/1571 at 18/0 ("A"). The 1581 first: a
    //    big file on it can have a block at 18/0 that also goes on at 18/1, while a 1541
    //    has no track 40. Anything else (FAT, host folders, CMD native) fails here.
    byte dt = 0, ds = 0;
    if (blk_load(40, 0) && nxt_t == 40 && nxt_s == 3 && dbf_blk_read(buf, 1) == 1 && buf[0] == 'D') {
        dt = 40; ds = 3;
    } else if (blk_load(18, 0) && nxt_t == 18 && nxt_s == 1 && dbf_blk_read(buf, 1) == 1 && buf[0] == 'A') {
        dt = 18; ds = 1;
    }
    // start_t, start_s: the file's first block; ftype: 1 SEQ, 2 PRG, 3 USR (DOS wants to be told
    // when adding to it)
    byte start_t = 0, start_s = 0, ftype = 0;
    byte ent_t = 0, ent_s = 0, ent_off = 0;    // the file's directory entry
    // dt, ds: the directory block to look at. Each has 8 entries of 32 bytes:
    //
    //     +0  link to the next directory block (only in the first entry)
    //     +2  type: bit 7 set = properly closed, bits 0-2 = SEQ, PRG, USR, REL
    //     +3  track and sector of the file's first block
    //     +5  name, 16 characters, filled up with $A0 (shifted space)
    //     +30 number of blocks, low byte first
    //
    // 'guard' stops us on a damaged disk whose directory goes round in circles.
    byte nlen = (byte)strlen(fname);
    for (byte guard = 0; dt && guard < 40 && !start_t; guard++) {
        if (!blk_command('1', dt, ds) || !blk_command('P', 0, 0)) break;
        if (dbf_blk_read(buf, 256) != 256) break;
        for (word e = 0; e < 256; e += 32) {
            byte type = (byte)buf[e + 2];
            if (!(type & 0x80) || (type & 7) == 0 || (type & 7) > 3) continue;
            const char* n = buf + e + 5;
            byte i = 0;
            while (i < nlen && i < 16 && n[i] == fname[i]) i++;
            if (i == nlen && (i == 16 || (byte)n[i] == 0xA0)) {
                start_t = (byte)buf[e + 3];
                start_s = (byte)buf[e + 4];
                ftype = type & 7;
                ent_t = dt;
                ent_s = ds;
                ent_off = (byte)e;
                break;
            }
        }
        dt = (byte)buf[0];
        ds = (byte)buf[1];
    }
    if (!start_t) goto done;

    // In ascending order, because the chain of blocks can only be followed forward.
    // 2. Changed records that are already in the file
    result = INPLACE_FAILED;                   // from here on the disk may change
    blk_idx = 0;
    if (!blk_load(start_t, start_s)) goto done;
    for (word r = next_change(0xFFFF); r != 0xFFFF; r = next_change(r)) {
        const char* src = record_source(r);
        if (src && !blk_patch(hdr.header_bytes + (unsigned long)r * rb, src, rb)) goto done;
    }

    // 3. New records: append them, then replace the old end marker and
    //    finally the record count, so the file stays valid at every step.
    if (total > disk_count) {
        unsigned long end = hdr.header_bytes + (unsigned long)disk_count * rb;
        // end: where the records end now; len: how long the file really is. Usually there is one
        // more byte, the end marker 0x1A; not all programs write it. Anything else is too strange
        // to touch. (blk_goto() can't reach block 65535, so it stops at the last one, whose link
        // has track 0.)
        if (!blk_goto(0xFFFF) && nxt_t != 0) goto done;   // walk to the last block
        if (!blk_flush()) goto done;
        unsigned long len = (unsigned long)blk_idx * 254 + nxt_s - 1;
        byte last_t = blk_t, last_s = blk_s;
        bool has_eof = false;
        if (len == end + 1) {
            if (!blk_command('P', (byte)(end % 254) + 2, 0)) goto done;
            char c;
            if (dbf_blk_read(&c, 1) != 1 || c != 0x1A) { result = INPLACE_NO; goto done; }
            has_eof = true;
        } else if (len != end) {
            result = INPLACE_NO;               // unexpected bytes after the records
            goto done;
        }
        krnio_close(DBF_LFN_WRITE);

        // last_t, last_s: the block with the old end, to come back to
        // append everything after the first byte (which replaces the 0x1A)
        char cmd[28];
        strcpy(cmd, "0:");
        strcat(cmd, fname);
        strcat(cmd, ftype == 1 ? ",S,A" : ftype == 3 ? ",U,A" : ",P,A");
        krnio_setnam(cmd);
        if (!krnio_open(DBF_LFN_WRITE, dev, BLK_SA)) goto reopen_fail;
        if (read_status_on(DBF_LFN_CMD) != 0) { krnio_close(DBF_LFN_WRITE); goto reopen_fail; }
        for (word r = disk_count; r < total; r++) {
            const char* src = record_source(r);
            if (!src) { krnio_close(DBF_LFN_WRITE); goto reopen_fail; }
            if (r == disk_count && has_eof) serial_write(DBF_LFN_WRITE, src + 1, rb - 1);
            else serial_write(DBF_LFN_WRITE, src, rb);
        }
        char eof = 0x1A;
        serial_write(DBF_LFN_WRITE, &eof, 1);
        krnio_close(DBF_LFN_WRITE);
        if (read_status_on(DBF_LFN_CMD) != 0) goto reopen_fail;

        krnio_setnam("#");
        if (!krnio_open(DBF_LFN_WRITE, dev, BLK_SA)) goto reopen_fail;
        if (has_eof) {
            blk_idx = (word)(end / 254);
            if (!blk_load(last_t, last_s)) goto done;
            if (!blk_patch(end, record_source(disk_count), 1) || !blk_flush()) goto done;
        }
        // This is the moment the new records come to exist: before it, a reader sees the old table.
        // record count in the header (block 0)
        blk_idx = 0;
        if (!blk_load(start_t, start_s)) goto done;
        unsigned long count = total;
        if (!blk_patch(4, (const char*)&count, 4) || !blk_flush()) goto done;

        // The block count in the directory: the 1541's append mode can leave
        // it one too high, so set it from the real length.
        unsigned long bytes = hdr.header_bytes + (unsigned long)total * rb + 1;
        word blocks = (word)((bytes + 253) / 254);
        if (!blk_load(ent_t, ent_s)) goto done;
        if (!blk_command('P', ent_off + 30, 0)) goto done;
        if (serial_write(DBF_LFN_WRITE, (const char*)&blocks, 2) != 2) goto done;
        blk_dirty = true;
    }
    if (!blk_flush()) goto done;
    result = INPLACE_DONE;

done:
    krnio_close(DBF_LFN_WRITE);
reopen_fail:
    char err[40];
    strcpy(err, status);
    read_status_on(DBF_LFN_CMD);               // clears the drive's error state
    if (result == INPLACE_DONE) {
        disk_count = total;
        hdr.record_count = total;
        slot_count = 0;
        clear_changes();
        read_ahead_on();
        dirty = false;
    }
    // The table stays open and keeps its changes even if its file can't be found any more: perhaps
    // another disk is in the drive, and the user can put the right one back and save again.
    if (!open_on(data) && result == INPLACE_NO) return INPLACE_FAILED;
    if (result == INPLACE_FAILED) strcpy(status, err);     // (opening asked for the status)
    return result;
}

// Delete a file on the drive whose command channel is 'lfn'.
byte Table::scratch_on(byte lfn, const char* file) {
    char cmd[24];
    // (S = scratch, the Commodore word for deleting. "0:" is the drive number, from the days of
    // drives with two disks.)
    strcpy(cmd, "S0:");
    strcat(cmd, file);
    return command_on(lfn, cmd);
}

// First tries to save in place. If that isn't possible, writes the whole table to a new
// file. On the same drive that is a temporary file, which only takes the place of the
// original when it is complete: an error or a full disk never costs the user the table.
Error Table::save(byte dest_device, bool pack) {
    if (!opened) return ERR_NOT_OPEN;
    last_in_place = false;
    // Same drive and not packing: only the changes have to be written, if the disk allows it.
    if ((dest_device == 0 || dest_device == dev) && !pack) {
        if (!dirty) return OK;
        byte r = save_in_place();
        if (r == INPLACE_DONE) {
            last_in_place = true;
            if (disk_count) read_record(0);
            return OK;
        }
        if (r == INPLACE_FAILED) return ERR_FILE;
        // INPLACE_NO: not a Commodore disk format - write a new file below
    }
    // same: replace the table where it is; cmd_lfn: the command channel of the drive written to
    bool same = (dest_device == 0 || dest_device == dev);
    byte target_dev = same ? dev : dest_device;
    byte cmd_lfn = DBF_LFN_CMD;
    char cmd[40];

    if (!same) {
        // command channel of the other drive
        krnio_setnam("");
        strcpy(status, "DEVICE NOT PRESENT");
        if (!krnio_open(DBF_LFN_CMD2, target_dev, 15)) return ERR_FILE;
        if (krnio_status() & KRNIO_NODEVICE) {
            krnio_close(DBF_LFN_CMD2);
            return ERR_FILE;
        }
        cmd_lfn = DBF_LFN_CMD2;
        read_status_on(cmd_lfn);      // clear the power-on message
    }

    const char* out_name = same ? DBF_TEMP_NAME : fname;

    // remove an old copy of the output file
    scratch_on(cmd_lfn, out_name);

    strcpy(cmd, "0:");
    strcat(cmd, out_name);
    // "0:NAME,P,W": a program file (PRG), for writing
    strcat(cmd, ",P,W");
    krnio_setnam(cmd);
    Error result = OK;
    if (!krnio_open(DBF_LFN_WRITE, target_dev, 4)) {
        result = ERR_FILE;
    } else if (read_status_on(cmd_lfn) != 0) {
        krnio_close(DBF_LFN_WRITE);
        result = ERR_FILE;
    } else {
        result = write_file(DBF_LFN_WRITE, pack);
        krnio_close(DBF_LFN_WRITE);
        // a full disk or write error shows up in the status after closing
        if (result == OK && read_status_on(cmd_lfn) != 0)
            result = ERR_FILE;
        // (after a failed read, 'status' still has the reason, if the drive gave one)
        if (!status[0]) strcpy(status, "PART OF THE FILE IS UNREADABLE");
    }

    if (result != OK) {
        // keep the error text, remove the incomplete output, keep editing
        char err[40];
        strcpy(err, status);
        scratch_on(cmd_lfn, out_name);
        strcpy(status, err);
        if (!same) krnio_close(DBF_LFN_CMD2);
        return result;
    }

    char work_status[40];

    if (same) {
        // The new file is complete: now replace the original with it.
        // Close our read channel first - a drive won't scratch an open file.
        close_on(data);
        scratch_on(DBF_LFN_CMD, fname);
        strcpy(cmd, "R0:");
        strcat(cmd, fname);
        strcat(cmd, "=");
        strcat(cmd, DBF_TEMP_NAME);
        if (command_on(DBF_LFN_CMD, cmd) != 0) {
            // Should not happen; the data is safe in the temporary file.
            strcpy(work_status, "SAVED AS " DBF_TEMP_NAME " - RENAME FAILED");
            close_command();
            opened = false;
            strcpy(status, work_status);
            return ERR_FILE;
        }
    } else {
        krnio_close(DBF_LFN_CMD2);
    }

    // (Ketch: the program must open the file again; the code for that isn't in memory now)
    // (as close() does: open() needs this channel again)
    close_command();
    opened = false;
    return ERR_REOPEN;
}


#pragma code(dbf_scode)
#pragma data(dbf_sdata)
// ---- Creating tables and changing their structure -------------------------------

// The rules are in dbf.h.
Error check_field(const FieldDesc& f) {
    byte i = 0;
    for (; i < 10 && f.name[i]; i++) {
        char c = f.name[i];
        bool letter = c >= 'A' && c <= 'Z';
        if (!(letter || (i && ((c >= '0' && c <= '9') || c == '_')))) return ERR_VALUE;
    }
    if (i == 0) return ERR_VALUE;
    for (; i < 11; i++) if (f.name[i]) return ERR_VALUE;
    switch (f.type) {
    case 'C': if (f.length < 1 || f.length > 254 || f.decimals) return ERR_VALUE; break;
    case 'N': if (f.length < 1 || f.length > 19 || f.decimals > 15 ||
                  (f.decimals && f.decimals + 2 > f.length)) return ERR_VALUE; break;
    case 'D': if (f.length != 8 || f.decimals) return ERR_VALUE; break;
    case 'L': if (f.length != 1 || f.decimals) return ERR_VALUE; break;
    case 'M': if (f.length != 10) return ERR_VALUE; break;
    default:  return ERR_VALUE;
    }
    return OK;
}

// The deletion flag, and the lengths of all fields.
unsigned record_length(const FieldDesc* fields, byte n) {
    unsigned len = 1;
    for (byte i = 0; i < n; i++) len += fields[i].length;
    return len;
}

// Header, field descriptors and the 0x0D terminator, to DBF_LFN_WRITE. Table files with
// a memo field have version 0x83.
bool Table::write_header(const FieldDesc* f, byte n, unsigned long count, const byte* date) {
    Header h;
    memset(&h, 0, sizeof(h));
    // (year counts from 1900, so 126 is 2026)
    h.version = 0x03;
    for (byte i = 0; i < n; i++)
        if (f[i].type == 'M') h.version = 0x83;
    h.year = date[0];
    h.month = date[1];
    h.day = date[2];
    h.record_count = count;
    h.header_bytes = 32 + 32 * n + 1;
    h.record_bytes = record_length(f, n);
    serial_write(DBF_LFN_WRITE, (const char*)&h, 32);
    for (byte i = 0; i < n; i++) {
        char d[32];
        memset(d, 0, 32);
        memcpy(d, f + i, 12);
        d[16] = f[i].length;
        d[17] = f[i].decimals;
        serial_write(DBF_LFN_WRITE, d, 32);
    }
    char cr = 0x0D;
    return serial_write(DBF_LFN_WRITE, &cr, 1) == 1;
}

// Open a new program file (type P) for writing.
static bool open_write(const char* name, byte dev) {
    char cmd[28];
    strcpy(cmd, "0:");
    strcat(cmd, name);
    strcat(cmd, ",P,W");
    krnio_setnam(cmd);
    return krnio_open(DBF_LFN_WRITE, dev, 4);
}

// A table without records: header, fields, end marker.
Error Table::create(const char* filename, byte device, const FieldDesc* f, byte n,
                    const byte* date) {
    close();
    if (n == 0 || n > DBF_MAX_FIELDS || record_length(f, n) > DBF_MAX_RECORD) return ERR_TOO_BIG;
    for (byte i = 0; i < n; i++)
        if (check_field(f[i]) != OK) return ERR_VALUE;
    strcpy(status, "DEVICE NOT PRESENT");
    krnio_setnam("");
    if (!krnio_open(DBF_LFN_CMD, device, 15)) return ERR_FILE;
    if (krnio_status() & KRNIO_NODEVICE) { krnio_close(DBF_LFN_CMD); return ERR_FILE; }
    read_status_on(DBF_LFN_CMD);                 // clear the power-on message
    Error e = ERR_FILE;
    if (open_write(filename, device)) {
        if (read_status_on(DBF_LFN_CMD) == 0) {  // 63 FILE EXISTS, 72 DISK FULL ...
            char eof = 0x1A;
            if (write_header(f, n, 0, date)) serial_write(DBF_LFN_WRITE, &eof, 1);
            krnio_close(DBF_LFN_WRITE);
            if (read_status_on(DBF_LFN_CMD) == 0) e = OK;
        } else {
            char err[40];
            strcpy(err, status);
            krnio_close(DBF_LFN_WRITE);
            strcpy(status, err);
        }
    }
    krnio_close(DBF_LFN_CMD);
    return e;
}

// Nothing but blanks?
static bool is_blank(const char* s, byte n) {
    for (byte i = 0; i < n; i++) if (s[i] != ' ') return false;
    return true;
}

// Number text to a right aligned number with 'dec' decimals in 'len' bytes, for changed
// field sizes. Decimals that don't fit are rounded, digit by digit on the text: there
// is no floating point here. False if it isn't a number or doesn't fit.
static bool put_number(char* dst, byte len, byte dec, const char* src, byte n) {
    while (n && *src == ' ') { src++; n--; }
    while (n && src[n - 1] == ' ') n--;
    // out: the new text, o characters so far; i: place in the old one; d: decimals done
    char out[24];
    byte o = 0, i = 0, digits = 0;
    if (i < n && (src[i] == '-' || src[i] == '+')) { if (src[i] == '-') out[o++] = '-'; i++; }
    while (i < n && src[i] >= '0' && src[i] <= '9') {
        if (o + dec + 3 > sizeof(out)) return false;     // too long for any field
        out[o++] = src[i++];
        digits++;
    }
    if (!digits) out[o++] = '0';
    if (dec) out[o++] = '.';
    byte d = 0;
    bool round_up = false;
    if (i < n && src[i] == '.') {
        i++;
        bool first_cut = true;
        while (i < n && src[i] >= '0' && src[i] <= '9') {
            if (d < dec) { out[o++] = src[i]; d++; }
            else if (first_cut) { round_up = src[i] >= '5'; first_cut = false; }
            i++;
            digits++;
        }
    }
    if (i != n || !digits) return false;
    while (d < dec) { out[o++] = '0'; d++; }
    // Adding 1 to the last digit, as on paper: a 9 becomes 0 and carries to the digit before it.
    if (round_up) {                              // 19.95 -> 20 with no decimals
        byte first = out[0] == '-' ? 1 : 0;
        int j = o - 1;
        for (; j >= first; j--) {
            if (out[j] == '.') continue;
            if (out[j] == '9') { out[j] = '0'; continue; }
            out[j]++;
            break;
        }
        if (j < first) {                         // 99.5 -> 100
            memmove(out + first + 1, out + first, o - first);
            out[first] = '1';
            o++;
        }
    }
    if (o > len) return false;
    memset(dst, ' ', len - o);
    memcpy(dst + len - o, out, o);
    return true;
}

// Convert one value from an old field (src, of) to a new one (dst, nf). Returns false
// if a value was cut or cleared, so that the user can be told. Empty values stay empty
// in every type.
static bool convert_value(char* dst, const FieldDesc& nf, const char* src, const FieldDesc& of) {
    byte nl = nf.length, ol = of.length;
    if (nf.type == 'L') *dst = '?';
    else memset(dst, ' ', nl);
    if (is_blank(src, ol) || (of.type == 'L' && *src == '?')) return true;

    if (nf.type == of.type && nl == ol && nf.decimals == of.decimals) {
        memcpy(dst, src, nl);
        return true;
    }
    // s, e: start and end of it; t, n: the same as pointer and length
    // the source as trimmed text
    byte s = 0, e = ol;
    while (src[s] == ' ') s++;
    while (e > s && src[e - 1] == ' ') e--;
    byte n = e - s;
    const char* t = src + s;

    switch (nf.type) {
    case 'C':
        if (of.type == 'C') { t = src; n = e; }      // keep leading blanks of text
        if (of.type == 'D' && n == 8) {             // as shown: DD/MM/YYYY etc.
            if (nl < 10) { memcpy(dst, t, nl < 8 ? nl : 8); return nl >= 8; }
            char shown[11];
            format_date(t, shown);
            memcpy(dst, shown, 10);
            return true;
        }
        memcpy(dst, t, n < nl ? n : nl);
        return n <= nl;
    case 'N':
        return put_number(dst, nl, nf.decimals, t, n);
    case 'D': {
        char ymd[9];
        if (!parse_date(t, n, ymd)) return false;
        memcpy(dst, ymd, 8);
        return true;
    }
    case 'L': {
        // (a quick way to a capital letter: clears the one bit that small letters have more)
        char c = t[0] & 0xDF;
        if (c == 'Y' || c == 'T') { *dst = 'T'; return true; }
        if (c == 'N' || c == 'F') { *dst = 'F'; return true; }
        return false;
    }
    }
    return false;                    // nothing can become a memo (one that stays is done above)
}

// Like a full save: all records go to a temporary file in the new layout, which then
// replaces the original.
Error Table::restructure(const FieldDesc* f, const byte* from, byte n, char* buf,
                         word* lost, void (*progress)(word done, word total)) {
    if (!opened) return ERR_NOT_OPEN;
    if (dirty) return ERR_RANGE;
    if (n == 0 || n > DBF_MAX_FIELDS || record_length(f, n) > DBF_MAX_RECORD) return ERR_TOO_BIG;
    for (byte i = 0; i < n; i++)
        if (check_field(f[i]) != OK || (from[i] != 0xFF && from[i] >= num_fields)) return ERR_VALUE;

    word total = record_count();
    *lost = 0;
    // report: is there a progress function to call?
    char cmd[40];
    strcpy(cmd, "S0:" DBF_TEMP_NAME);
    command_on(DBF_LFN_CMD, cmd);
    if (!open_write(DBF_TEMP_NAME, dev)) return ERR_FILE;
    if (read_status_on(DBF_LFN_CMD) != 0) { krnio_close(DBF_LFN_WRITE); return ERR_FILE; }

    // (the new file keeps the old date)
    byte date[3] = { hdr.year, hdr.month, hdr.day };
    write_header(f, n, total, date);
    char err[40];
    bool bad = false;
    for (word r = 0; r < total; r++) {
        // (every 16 records: showing it takes time too)
        if ((r & 15) == 0) progress(r, total);
        if (read_record(r) != OK) {                      // the original must stay
            bad = true;
            strcpy(err, status[0] ? status : "PART OF THE FILE IS UNREADABLE");
            break;
        }
        buf[0] = rec_buf[0];                         // deletion flag
        // d: where the next field goes in the new record
        char* d = buf + 1;
        for (byte i = 0; i < n; i++) {
            if (from[i] == 0xFF) {
                if (f[i].type == 'L') *d = '?';
                else memset(d, ' ', f[i].length);
            } else if (!convert_value(d, f[i], rec_buf + fields[from[i]].offset, fields[from[i]])) {
                (*lost)++;
            }
            d += f[i].length;
        }
        serial_write(DBF_LFN_WRITE, buf, record_length(f, n));
    }
    char eof = 0x1A;
    serial_write(DBF_LFN_WRITE, &eof, 1);
    krnio_close(DBF_LFN_WRITE);
    if (!bad) progress(total, total);
    if (read_status_on(DBF_LFN_CMD) != 0 && !bad) {  // e.g. 72 DISK FULL
        bad = true;
        strcpy(err, status);
    }
    if (bad) {
        strcpy(cmd, "S0:" DBF_TEMP_NAME);
        command_on(DBF_LFN_CMD, cmd);
        strcpy(status, err);
        return ERR_FILE;
    }

    // replace the original (our read channel must be closed first)
    close_on(data);
    strcpy(cmd, "S0:");
    strcat(cmd, fname);
    command_on(DBF_LFN_CMD, cmd);
    strcpy(cmd, "R0:");
    strcat(cmd, fname);
    strcat(cmd, "=" DBF_TEMP_NAME);
    Error e = command_on(DBF_LFN_CMD, cmd) == 0 ? OK : ERR_FILE;
    if (e != OK) strcpy(status, "SAVED AS " DBF_TEMP_NAME " - RENAME FAILED");
    char keep[40];
    strcpy(keep, status);
    dirty = false;
    close();
    strcpy(status, keep);
    return e;
}

#pragma code(code)
#pragma data(data)
// An index is a sorted list of (key, record number). With it the table can be shown in
// order, and a value found by halving the list again and again (binary search): 10
// steps for 1,000 records, 14 for 16,000.
//
// Two kinds, chosen by the program with set_storage():
//
//   in RAM  all entries are in 'entries', and changes are filed at once.
//   paged   for big tables: the entries stay in the .64X file. 'entries' holds a
//           "window" of DBF_INDEX_WINDOW of them, read around the place last
//           used, and behind it room for the notes made by prepare_save().
//           The file only changes when the table is saved. Until then, added
//           records are simply shown after all others.
//
// A "position" is a place in this order, from 0. rec_no(position) gives the record, and
// position_of(record) the opposite.
// ---- Index -----------------------------------------------------------------------

void Index::init() {
    file.ch = DBF_LFN_INDEX;
}

// The old contents are of no use in another kind of memory, so the index is emptied.
void Index::set_storage(IndexEntry* storage, word cap, bool paged) {
    release();
    reader_home();
    file.map = (byte*)(storage + DBF_INDEX_WINDOW);
    entries = storage;
    capacity = cap;
    pg = paged;
    clear();
}
void Index::storage_moved(word d) {
    reader_home();
    entries = (IndexEntry*)((char*)entries + d);
    file.map += d;
}
word Index::max_entries()         { return capacity; }
bool Index::paged()               { return pg; }
byte Index::field()               { return fld; }

// How many positions there are.
word Index::count() {
    // paged: records added since the file was written follow the indexed ones
    return pg ? n + Table::record_count() - base : n;
}

// No entries, no notes, nothing in the window.
void Index::clear() {
    n = 0;
    nd = 0;
    win_first = 0;
    no_window();
}

// (Ketch) Nothing of the file is in memory, see lower_bound()
void Index::no_window() {
    win_n = 0;
    if (pg) for (byte i = 16; i < 64; i++) entries[i].rec_no = 0xFFFF;
}

// Close the index file's channel; it is opened again when needed.
void Index::release() {
    Table::close_on(file);
}

// Start building an index over field f.
void Index::begin(Table& t, byte f, const char* filename) {
    release();
    clear();
    fld = f;
    new_file(file, filename);
    base = t.record_count();
}

// Compare two keys: less than 0, 0, or more than 0.
static int key_cmp(const char* a, const char* b) {
    return memcmp(a, b, DBF_KEY_LEN);
}

// Where the key is in a record: returns its length, 'off' its offset. Of a field longer
// than the key, the first characters are used. Numbers are right aligned, so of a
// number field the last characters are used: values with more digits than that are not
// in order.
byte Index::key_span(word& off) {
    const FieldDesc& f = Table::field(fld);
    off = f.offset;
    byte flen = f.length;
    if (flen > DBF_KEY_LEN && (f.type == 'N' || f.type == 'F')) {
        off += flen - DBF_KEY_LEN;
        flen = DBF_KEY_LEN;
    }
    return flen < DBF_KEY_LEN ? flen : DBF_KEY_LEN;
}

// Turn a field's contents into a key, such that comparing keys byte by byte gives the
// right order. Text: capital letters. Positive numbers and dates are fine as they are:
// right aligned digits, and year before month before day. Negative numbers must come
// before the others, the biggest amount first: their characters are turned round, to
// codes below the blank ('9' becomes 0x06, '0' becomes 0x0F, the leading blanks 0x1F).
void Index::make_key(const char* src, byte klen, char* key) {
    memset(key, ' ', DBF_KEY_LEN);
    bool neg = false;
    if (Table::field(fld).type == 'N' || Table::field(fld).type == 'F')
        for (byte k = 0; k < klen; k++) if (src[k] == '-') neg = true;
    for (byte k = 0; k < klen; k++) {
        char c = upcase(src[k]);
        if (neg) c = c == '-' ? 0x1F : 0x3F - c;
        key[k] = c;
    }
}

// Paged: the key of record 'rec' as the index file has it, that is from the table file
// (changes not saved yet are only in RAM).
void Index::original_key(word rec, char* key) {
    word off;
    byte klen = key_span(off);
    // raw: the field's bytes as they are in the file, not yet turned into a key
    char raw[DBF_KEY_LEN];
    Table::seek(Table::hdr.header_bytes + (unsigned long)rec * Table::hdr.record_bytes + off);
    Table::read_bytes(raw, klen);
    make_key(raw, klen, key);
}

// Paged: read the window that holds position p. Windows start at multiples of their
// size, which must be a power of two.
void Index::load_window(word p) {
    // With 64: clears the lowest six bits, so p = 200 gives 192.
    // (Ketch: 16 where jumping is possible, but reading slow)
    byte size = Table::can_jump(file) ? 16 : DBF_INDEX_WINDOW;
    win_first = p & ~(word)(size - 1);
    word left = n - win_first;
    win_n = left < size ? left : size;
    if (Table::seek_on(file, sizeof(IndexHeader) + (unsigned long)win_first * sizeof(IndexEntry)) == OK)
        Table::read_on(file, (char*)entries, win_n * sizeof(IndexEntry));
}

// Is the entry at position p (< n) in RAM? (The subtraction wraps round to a big number
// for p < win_first, so one comparison is enough.)
bool Index::in_ram(word p) {
    return !pg || p - win_first < win_n;
}

// The key at position p (< n): from RAM if it is there, else straight from the file. A
// binary search jumps around too much for loading a window each time.
void Index::key_at(word p, char* key) {
    if (in_ram(p)) {
        memcpy(key, entries[p - win_first].key, DBF_KEY_LEN);
    } else {
        Table::seek_on(file, sizeof(IndexHeader) + (unsigned long)p * sizeof(IndexEntry));
        Table::read_on(file, key, DBF_KEY_LEN);
    }
}

// The record at position p. Loads another window if necessary.
word Index::rec_no(word p) {
    if (pg) {
        if (p >= n) return base + (p - n);         // an added record
        if (!in_ram(p)) load_window(p);
    }
    return entries[p - win_first].rec_no;
}

static const byte SEARCH_KEYS = 48;             // (the window has room for 64 entries: 16 + these)
// Binary search: the first position whose key's first 'len' characters are not less
// than those of 'key'; n if there is none.
word Index::lower_bound(const char* key, byte len) {
    char k[DBF_KEY_LEN];
    // The answer is always in lo ... hi. Each step looks in the middle and drops the half it can't
    // be in, until lo and hi meet.
    word lo = 0, hi = n;
    // A drive that can't jump to a place in the file would have to read it from the start
    // again for most steps. There, first go forward through the file, looking only at the
    // last key of each window; then load the right window and go on in memory.
    bool jumps = pg && Table::can_jump(file);
    bool forward = pg && !jumps;
    // (Ketch) The search always begins at the same places. The keys there are kept behind the window, which is smaller
    // when jumping is possible. step: 1, then 2 or 3, then 4 to 7 ...: which one of the places it is
    byte step = 1;
    while (lo < hi) {
        word mid = (lo + hi) >> 1;
        if (forward) {
            // (sets the lowest six bits: the last entry of the window lo is in)
            mid = lo | (DBF_INDEX_WINDOW - 1);
            // (Ketch: load the window now. Skipping it would take as long, and then the right one
            // had to be read again, from the start of the file.)
            if (!in_ram(lo)) load_window(lo);
            if (mid >= hi) {
                forward = false;
                continue;
            }
        }
        IndexEntry* e = entries + 16 + step;
        if (jumps && step < SEARCH_KEYS) {
            if (e->rec_no != mid) {
                key_at(mid, e->key);
                e->rec_no = mid;
            }
            memcpy(k, e->key, DBF_KEY_LEN);
        } else key_at(mid, k);
        step <<= 1;
        if (memcmp(k, key, len) < 0) { lo = mid + 1; step |= 1; } else hi = mid;
        if (step >= SEARCH_KEYS) step = SEARCH_KEYS;
    }
    return lo;
}

// Binary search for the first key that begins with 'prefix'.
word Index::find(const char* prefix, bool& exact) {
    // target: the text looked for, as a key; only len characters are compared, so "Sm" finds Smith
    char target[DBF_KEY_LEN];
    byte len = 0;
    while (prefix[len] && len < DBF_KEY_LEN) {
        target[len] = upcase(prefix[len]);
        len++;
    }
    word p = lower_bound(target, len);
    exact = false;
    if (p < n) {
        char k[DBF_KEY_LEN];
        key_at(p, k);
        exact = memcmp(k, target, len) == 0;
    }
    return p;
}

// Binary search for the value that is in rec_buf.
word Index::find_value(Table& t, bool& exact) {
    word off;
    byte klen = key_span(off);
    char key[DBF_KEY_LEN], k[DBF_KEY_LEN];
    make_key(rec_buf + off, klen, key);
    word p = lower_bound(key, DBF_KEY_LEN);
    exact = false;
    if (p < n) {
        key_at(p, k);
        exact = key_cmp(k, key) == 0;
    }
    return p;
}

// Where a record is. In RAM simply by looking through the entries; in a file by
// searching for the record's key.
word Index::position_of(word rec) {
    if (!pg) {
        for (word i = 0; i < n; i++)
            if (entries[i].rec_no == rec) return i;
        return n;
    }
    if (rec >= base) return n + (rec - base);      // added: after the indexed ones
    // (several records can have the same key)
    // its key in the file, then through the entries with that key
    char key[DBF_KEY_LEN];
    original_key(rec, key);
    for (word p = lower_bound(key, DBF_KEY_LEN); p < n; p++) {
        if (rec_no(p) == rec) return p;
        if (key_cmp(entries[p - win_first].key, key)) break;
    }
    return count();
}

// After a record was changed or added: move its entry to the right place.
Error Index::update(Table& t, word rec) {
    if (pg) return OK;                  // the file is brought up to date by save()

    // Everything behind the place moves one entry down or up. That is up to 12 KB of memory, but a
    // 6502 copies some 60 KB a second, so it isn't noticed.
    // take the record out ...
    word pos = position_of(rec);
    if (pos < n) {
        memmove(entries + pos, entries + pos + 1, (n - pos - 1) * sizeof(IndexEntry));
        n--;
    }
    if (n >= capacity) return ERR_FULL;
    // ... and put it back where its (new) key belongs, after equal keys
    char key[DBF_KEY_LEN];
    word off;
    byte klen = key_span(off);
    make_key(rec_buf + off, klen, key);
    word lo = 0, hi = n;
    while (lo < hi) {
        word mid = (lo + hi) >> 1;
        int c = key_cmp(entries[mid].key, key);
        if (c < 0 || (c == 0 && entries[mid].rec_no < rec)) lo = mid + 1;
        else hi = mid;
    }
    memmove(entries + lo + 1, entries + lo, (n - lo) * sizeof(IndexEntry));
    memcpy(entries[lo].key, key, DBF_KEY_LEN);
    entries[lo].rec_no = rec;
    n++;
    return OK;
}

#pragma code(dbf_fcode)
#pragma data(dbf_fdata)
namespace Idx {                     // for the parts in dbf_fcode
#include "idxtools.h"
}






// Write an index that is in memory to its file.
Error Index::write_ram(Table& t, const char* filename) {
    if (!Idx::idx_create_index(t, filename, fld, n)) return ERR_FILE;
    serial_write(DBF_LFN_WRITE, (const char*)entries, (int)(n * sizeof(IndexEntry)));
    if (Idx::idx_close(t)) return OK;
    Idx::idx_cmd(t, "S0:", filename);              // half an index would look like a good one
    return ERR_FILE;
}


// ---- Building big indexes: with the rarely used parts ---------------------------

#pragma code(dbf_scode)
#pragma data(dbf_sdata)
// (The same helpers as in namespace Idx once more: the two parts are never in memory together.)
namespace Big {
#include "idxtools.h"
}

// Make an index in memory over field 'field_idx', and write it to 'filename'.
Error Index::build_file(Table& t, byte field_idx, const char* filename) {
    if (!t.is_open()) return ERR_NOT_OPEN;
    if (pg || field_idx >= t.field_count()) return ERR_RANGE;
    begin(t, field_idx, filename);
    if (base > capacity) return ERR_FULL;
    word off;
    byte klen = key_span(off);
    for (word r = 0; r < base; r++) {
        if (t.read_record(r) != OK) return ERR_FILE;
        make_key(rec_buf + off, klen, entries[r].key);
        entries[r].rec_no = r;
    }
    Big::sort(entries, base);
    n = base;                       // (it can be used even if it can't be written)
    if (!Big::idx_create_index(t, filename, fld, n)) return ERR_FILE;
    serial_write(DBF_LFN_WRITE, (const char*)entries, (int)(n * sizeof(IndexEntry)));
    if (Big::idx_close(t)) return OK;
    Big::idx_cmd(t, "S0:", filename);
    return ERR_FILE;
}

// The index must belong to exactly this state of the table: the number of records and
// the date in the header must be the same. (A change to the table made by another
// program that alters neither isn't noticed.)
Error Index::load(Table& t, const char* filename) {
    release();
    clear();
    if (!t.is_open()) return ERR_NOT_OPEN;
    new_file(file, filename);
    base = t.record_count();

    // Only the header at first: it tells whether the rest is worth reading.
    if (t.seek_on(file, 0) != OK) return ERR_FILE;
    IndexHeader h;
    t.read_on(file, (char*)&h, sizeof(h));
    Error result = OK;
    if (h.magic != INDEX_MAGIC || h.key_len != DBF_KEY_LEN || h.field >= t.field_count()) {
        result = ERR_FORMAT;
    } else if (h.version != INDEX_VERSION || h.record_count != t.record_count() || h.entries != t.record_count() ||
               h.year != t.hdr.year || h.month != t.hdr.month || h.day != t.hdr.day) {
        result = ERR_STALE;
    } else if (pg) {
        n = h.entries;
    } else if (h.entries > capacity) {
        result = ERR_FULL;
    } else {
        t.read_on(file, (char*)entries, h.entries * sizeof(IndexEntry));
        n = h.entries;
    }
    if (result != ERR_FORMAT) fld = h.field;      // also of a stale one, to build it again
    if (!pg || result != OK) t.close_on(file);
    return result;
}

// ---- Everything for indexes that stay on the disk (Ketch: a part of its own) ----------

#pragma code(dbf_bcode)
#pragma data(dbf_bdata)
namespace Huge {
#include "idxtools.h"
}

// (Copies of next_change() and record_source(), which are in the part that saves)
word Table::next_change2(word after) {
    // start: the lowest number that will do
    word start = after == 0xFFFF ? 0 : after + 1;
    if (in_cache) {
        // The bitmap is in order already, so the first bit found is the answer.
        word end = disk_count < DBF_CHANGE_BITS ? disk_count : DBF_CHANGE_BITS;
        for (word r = start; r < end; r++)
            if (changed[r >> 3] & (1 << (r & 7))) return r;
        return 0xFFFF;
    }
    // The slots are in the order the changes were made, so all are looked at for the lowest one.
    word best = 0xFFFF;
    const char* p = work_buf;
    for (word i = 0; i < slot_count; i++) {
        word r = *(const word*)p;
        if (r >= start && r < disk_count && r < best) best = r;
        p += hdr.record_bytes + 2;
    }
    return best;
}

const char* Table::record_source2(word r) {
    if (in_cache) return work_buf + r * hdr.record_bytes;
    int s = find_slot(r);
    return s >= 0 ? slot_data((word)s) : nullptr;
}

// Merge the index file, open as DBF_LFN_INDEX, with the sorted entries b[0..nb) into
// DBF_LFN_WRITE: take the smaller of the two first ones, again and again. Entries of the
// file whose record is in gone[0..ng), which must be sorted, are left out.
//
// ea is the entry at the front of the file's; ha tells whether there is one.
static void merge_changes(const IndexEntry* b, word nb, const word* gone, word ng) {
    IndexEntry ea;
    const IndexEntry* end = b + nb;
    bool ha;
    do {
        ha = serial_read(DBF_LFN_INDEX, (char*)&ea, sizeof(IndexEntry)) == sizeof(IndexEntry);
        if (ha && ng) {
            word lo = 0, hi = ng;
            while (lo < hi) {
                word mid = (lo + hi) >> 1;
                if (gone[mid] < ea.rec_no) lo = mid + 1; else hi = mid;
            }
            if (lo < ng && gone[lo] == ea.rec_no) continue;
        }
        while (b != end && (!ha || Huge::entry_less(*b, ea)))
            serial_write(DBF_LFN_WRITE, (const char*)b++, sizeof(IndexEntry));
        if (ha) serial_write(DBF_LFN_WRITE, (const char*)&ea, sizeof(IndexEntry));
    } while (ha);
}

// Paged, before the table is saved: note the records added, and those whose key changed
// (with the new key, from RAM). save() then merges the notes into the file. This has to
// happen before saving, while the old values are still in the table file. ERR_FULL if
// there are too many to note: build_file() again instead.
Error Index::prepare_save(Table& t) {
    nd = 0;
    if (!pg) return OK;
    new_file(file, file.name);          // (Ketch: the notes come where the places of its blocks were)
    if (t.change_overflow) return ERR_FULL;
    // The notes go behind the window. e: the first one, nd: how many there are, room: how many fit
    IndexEntry* e = entries + DBF_INDEX_WINDOW;
    word room = capacity - DBF_INDEX_WINDOW;
    word off;
    byte klen = key_span(off);
    word total = t.record_count();
    word r = t.next_change2(0xFFFF);
    for (;;) {
        // First the changed records of those in the index, then all that were added.
        if (r == 0xFFFF) r = base;                   // then the added ones
        if (r >= total) break;
        const char* src = t.record_source2(r);
        if (src) {
            if (nd == room) return ERR_FULL;
            make_key(src + off, klen, e[nd].key);
            // Changing another field of a record leaves its place in the index as it is.
            bool note = true;
            if (r < base) {
                char old[DBF_KEY_LEN];
                original_key(r, old);
                note = key_cmp(old, e[nd].key) != 0;
            }
            if (note) e[nd++].rec_no = r;
        }
        r = r < base ? t.next_change2(r) : r + 1;
    }
    return OK;
}

// Paged: write a new index file from the old one and the notes. The old entries of
// changed records are left out, their new ones are merged in.
Error Index::merge(Table& t, const char* filename) {
    IndexEntry* e = entries + DBF_INDEX_WINDOW;
    // Two sorted lists are merged by always taking the smaller of the two front entries, which
    // needs almost no memory: one entry of the file and the notes.
    Huge::sort(e, nd);
    // the changed records (whose old entries are left out), sorted, in the window
    // (an insertion sort: simple, and good enough for the few hundred there can be)
    word* gone = (word*)entries;
    word ng = 0;
    for (word i = 0; i < nd; i++) {
        word r = e[i].rec_no;
        if (r >= base) continue;
        word j = ng++;
        while (j && gone[j - 1] > r) { gone[j] = gone[j - 1]; j--; }
        gone[j] = r;
    }
    win_n = 0;

    t.park();
    word total = n - ng + nd;
    if (!Huge::idx_create_index(t, "DBFIX.TMP", fld, total)) return ERR_FILE;
    Error result = ERR_FILE;
    if (t.seek_on(file, sizeof(IndexHeader)) == OK) {
        merge_changes(e, nd, gone, ng);
        result = OK;
    }
    t.close_on(file);
    if (!Huge::idx_close(t)) result = ERR_FILE;
    if (result == OK) {
        Huge::idx_cmd(t, "S0:", filename);
        char* cmd = (char*)entries;                // (free again now)
        strcpy(cmd, "R0:");
        strcat(cmd, filename);
        strcat(cmd, "=");
        if (Huge::idx_cmd(t, cmd, "DBFIX.TMP")) result = ERR_FILE;
    }
    if (result == OK) {
        n = total;
        base = t.record_count();
        nd = 0;
    } else {
        Huge::idx_cmd(t, "S0:", "DBFIX.TMP");
    }
    return result;
}

// Paged, after the table was saved: only if prepare_save() noted something, or records were added.
Error Index::save_big(Table& t, const char* filename) {
    release();
    new_file(file, filename);
    if (!nd && t.record_count() == base) return OK;   // nothing to change
    Error e = merge(t, filename);
    new_file(file, filename);
    no_window();
    if (e != OK) Huge::idx_cmd(t, "S0:", filename);   // don't leave a wrong one
    return e;
}

// The names of the temporary files: DBFIXA0, DBFIXA1, ... DBFIXB0, ...
static char run_nm[10] = "DBFIXA0";
static const char* run_name(byte i) {
    run_nm[5] = 'A' + i / 10;
    run_nm[6] = '0' + i % 10;
    return run_nm;
}

// One of the files being merged: a part of it is in memory
struct Run {
    IndexEntry* at;          // the first entry not used yet
    IndexEntry* end;         // after the last one in memory; at == end: the file is empty
};
// the inputs of the merge going on
static Run runs_in[DBF_MERGE];

// Get the next part of input i; 'part' entries fit. False on an error of the drive.
static bool fill_run(byte i, IndexEntry* buf, word part) {
    // Input 0 uses the index file's channel, the others 6, 7, 8 ...
    byte lfn = i ? DBF_LFN_RUN + i - 1 : DBF_LFN_INDEX;
    word got = serial_read(lfn, (char*)buf, part * sizeof(IndexEntry));
    runs_in[i].at = buf;
    runs_in[i].end = buf + got / sizeof(IndexEntry);
    // (only the end of the file is a good reason for getting less)
    return krnio_pstatus[lfn] == KRNIO_EOF || got == part * sizeof(IndexEntry);
}

// Close the first k inputs.
static void close_runs(byte k) {
    while (k--) krnio_close(k ? DBF_LFN_RUN + k - 1 : DBF_LFN_INDEX);
}

// WHY NOT JUST SORT? 5,000 entries of 12 bytes are 60 KB: more than the C64 has free. This is how
// mainframes sorted tapes: many small sorted pieces, then merge them. Merging only looks at the
// front of each piece, so it needs little memory however long the pieces are.
// Building an index that doesn't fit in memory ("external sort"): sort as many records
// as fit, write them to a file (a "run"), and go on with the next ones. Then merge the
// runs, as many at a time as the drive allows (it is asked by trying), until one is left.
// The first time only so many are merged that all others can go together at the end.
// Example with 9 runs, 8 at a time: 2 of them into a new one; then these 8 into the index.
Error Index::build_big(Table& t, byte field_idx, const char* filename, char* tmp,
                       unsigned tmp_size, bool (*progress)(byte pass, word done, word total)) {
    if (!t.is_open()) return ERR_NOT_OPEN;
    if (!pg || field_idx >= t.field_count()) return ERR_RANGE;
    begin(t, field_idx, filename);
    // ('tmp' may be the memory of the window, and of the records read ahead)
    word ahead = t.ahead_max;
    t.ahead_max = t.ahead_n = 0;

    // The end of it is for reading several records at once; it is free again for the merging
    // extra: an eighth of it
    word extra = tmp_size >> 3;
    char* ahead_at = t.ahead_buf;
    t.ahead_buf = tmp + (tmp_size - extra);
    t.ahead_max = extra / t.hdr.record_bytes;

    // buf, cap: the rest, as room for entries to sort; total: records in the table
    IndexEntry* buf = (IndexEntry*)tmp;
    word cap = (word)((tmp_size - extra) / sizeof(IndexEntry));
    word total = base;
    word off;
    byte klen = key_span(off);
    Error result = ERR_FILE;
    Huge::idx_cmd(t, "S0:", "DBFIX*");

    // Pass 0: sorted runs of 'cap' records, each in a file (or, if they all fit,
    // straight into the index file)
    // runs: files made so far; r: the next record; k: entries in memory
    byte runs = 0;
    word r = 0;
    do {
        word k = 0;
        while (k < cap && r < total) {
            if ((r & 31) == 0 && progress(0, r, total)) goto failed;
            if (t.read_record(r) != OK) goto failed;
            make_key(rec_buf + off, klen, buf[k].key);
            buf[k].rec_no = r;
            k++;
            r++;
        }
        Huge::sort(buf, k);
        bool last = (runs == 0 && r >= total);
        bool ok = last ? Huge::idx_create_index(t, filename, fld, k) : Huge::idx_create(t, run_name(runs));
        if (ok) {
            serial_write(DBF_LFN_WRITE, (const char*)buf, (int)(k * sizeof(IndexEntry)));
            ok = Huge::idx_close(t);
        }
        if (!ok) {
            if (last) Huge::idx_cmd(t, "S0:", filename);
            goto failed;
        }
        if (last) goto done;
        if (++runs == 100) goto failed;            // (needs over 50000 records)
    } while (r < total);

    {
        t.park();                                  // its channel is needed
        cap = (word)(tmp_size / sizeof(IndexEntry));
        byte first = 0, most = DBF_MERGE, pass = 1;      // runs 'first' to 'runs' - 1 are left
        bool final = false;
        while (!final) {
            // left: files still to be merged; want: how many of them this time. If they don't all
            // fit in one go, this many leaves a number for which every later round is full.
            byte left = runs - first;
            byte want = left <= most ? left : (left - 2) % (most - 1) + 2;
            // k: files opened. The drive decides: a 1541 can have fewer open than an SD card, and
            // there is no way to ask, so 'most' goes down each time it refuses.
            byte k = 0;
            while (k < want) {
                byte lfn = k ? DBF_LFN_RUN + k - 1 : DBF_LFN_INDEX;
                krnio_setnam(run_name(first + k));
                if (!krnio_open(lfn, t.device(), lfn)) {
                    most = k;                       // no drive, or too many for the KERNAL
                    break;
                }
                k++;
                if (t.drive_status(nullptr, 0) != 0) {
                    close_runs(k);                  // (this one too)
                    most = k - 1;
                    k = 0;
                    break;
                }
            }
            // The result can need a channel that an input has now
            final = k == left;
            if (k && !(final ? Huge::idx_create_index(t, filename, fld, total) : Huge::idx_create(t, run_name(runs)))) {
                close_runs(k);
                most = k - 1;
                k = 0;
            }
            if (k < 2) {
                final = false;
                if (k) { close_runs(k); goto failed; }
                if (most < 2) goto failed;
                continue;                           // with fewer files
            }
            // Memory: one part for each input, and one for the output
            word part = cap / (k + 1);
            // out: entries on their way to the output file, on: how many; done: how many were
            // written
            IndexEntry* out = buf + k * part;
            word on = 0, done = 0;
            bool ok = true;
            for (byte i = 0; i < k; i++) if (!fill_run(i, buf + i * part, part)) ok = false;
            while (ok) {
                // low: the input with the smallest entry at its front. With 8 inputs that takes up
                // to 7 comparisons per entry, quick next to getting it from the disk.
                Run* low = nullptr;
                for (byte i = 0; i < k; i++) {
                    Run* q = runs_in + i;
                    if (q->at != q->end && (!low || Huge::entry_less(*q->at, *low->at))) low = q;
                }
                if (low) out[on++] = *low->at++;
                if (on == part || (!low && on)) {
                    if (progress(pass, done, final ? total : 0)) ok = false;
                    serial_write(DBF_LFN_WRITE, (const char*)out, (int)(on * sizeof(IndexEntry)));
                    done += on;
                    on = 0;
                }
                if (!low) break;
                byte i = (byte)(low - runs_in);
                if (low->at == low->end && !fill_run(i, buf + i * part, part)) ok = false;
            }
            if (final && done != total) ok = false;       // (some are missing)
            close_runs(k);
            if (!Huge::idx_close(t) || !ok) {
                if (final) Huge::idx_cmd(t, "S0:", filename);
                goto failed;
            }
            while (k--) Huge::idx_cmd(t, "S0:", run_name(first++));
            runs++;
            pass++;
        }
    }
done:
    n = total;
    result = OK;
    no_window();
// (Ketch: the places of blocks were in this memory too)
// Good or bad, tidy up: no temporary files stay behind, and what was borrowed goes back.
failed:
    Huge::idx_cmd(t, "S0:", "DBFIX*");
    t.ahead_buf = ahead_at;
    t.ahead_max = ahead;
    t.ahead_n = 0;
    t.invalidate();
    t.forget_places();
    return result;
}



#pragma code(code)
#pragma data(data)
} // namespace Dbf
