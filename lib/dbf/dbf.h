// dbf - dBASE III .DBF tables plus simple ".64X" sorted key indexes.
//
// Reusable library for Oscar64 on Commodore machines (C64, C128, Plus/4 ...)
// using only the KERNAL file I/O (c64/kernalio.h), so it works with a 1541,
// 1571/1581, SD2IEC, CMD drives, Ultimate/IDE64, Pi1541 and emulators.
//
// The .DBF files are standard dBASE III (version byte 0x03, or 0x83 with memo;
// memo contents are not read). They are byte-for-byte the same files used by
// dBASE, Clipper, FoxPro, LibreOffice, Excel, Python's dbfread, etc.
//
// Reading: files are read through a KERNAL data channel. If the drive accepts
// the "P" (position) command on ordinary files (e.g. SD2IEC) it is used for
// random access. Otherwise (stock 1541/1571/1581, Pi1541, disk images)
// moving forward skips bytes and moving backward re-opens the file. This is
// detected automatically when a table is opened.
//
// Editing: give the table a work buffer with attach_work_buffer(). If the whole
// table fits, it is loaded into it (fast on every drive) and edits change that
// copy. Otherwise the buffer holds only changed and new records ("change
// slots"); reads check it before the disk. Nothing touches the disk until
// save().
//
// Saving on the same drive first tries to update the file in place: on a
// Commodore disk (1541/1571/1581, their disk images on Pi1541, SD2IEC or in an
// emulator) the library finds the file's blocks through the directory, rewrites
// only the blocks holding changed records (block read/write commands U1/U2),
// adds new records with the DOS append mode, and updates the record count in
// the header last. Where that isn't possible (SD2IEC/host folders with plain
// files, CMD partitions, pack, saving to another drive, too many changes to
// track) save() writes a complete new file instead - to a temporary file that
// replaces the original only once it is fully written, or to another drive.
// Records are never moved or removed except by save() with pack = true, which
// drops records marked as deleted (dBASE PACK).
//
// Indexes: a small table's index is kept in RAM. A big table's index
// ("paged") stays in its file and is read a window of DBF_INDEX_WINDOW
// entries at a time; it is built by sorting in runs that are merged through
// temporary files (DBFIX*) on the table's drive. Records added since then are
// listed after the indexed ones, and a record whose key changed keeps its old
// place, until the next save, which merges these changes into the file.
//
// .64X index file format (all little endian):
//   offset 0  word  magic 0x5836 ("6X")
//          2  word  DBF record count when the index was built
//          4  byte  DBF last-update year, month, day (3 bytes)
//          7  byte  indexed field number (0-based)
//          8  byte  key length (DBF_KEY_LEN)
//          9  byte  version (1); an older one is stale: built again
//         10  word  number of entries that follow
//         12  entries: key[DBF_KEY_LEN] (upper-cased, space padded), word rec_no
//             The characters of a negative number are turned round (0x3F - c,
//             '-' as 0x1F), so that it sorts before the others.
// All records are indexed, including ones marked as deleted. An index whose
// record count or date does not match the table is treated as stale.
// Note: saving keeps the table's date, so after Table::save() always rebuild
// and save the index (the application does this).

// A SMALL PROGRAM WITH IT, to list the first field of every record:
//
//     #include <dbf/dbf.h>
//     #include <stdio.h>
//     #pragma region(main, 0x0a00, 0xa000, , , {code, data, bss, heap, stack, dbf_fcode, dbf_fdata, dbf_scode, dbf_sdata})
//     Dbf::Table t;                        // global: it is over 2 KB, too big for the stack
//     char text[256];
//     int main(void) {
//         if (t.open("CUSTOMER.DBF", 8) != Dbf::OK) { printf("%s\n", t.last_status()); return 1; }
//         for (word r = 0; r < t.record_count(); r++) {
//             if (t.read_record(r) != Dbf::OK) break;
//             t.format_field(0, text);
//             printf("%s\n", text);
//         }
//         t.close();
//         return 0;
//     }
//
// To change something: attach_work_buffer() after open(), then for each change read_record(),
// set_field_text() and write_record(), and one save() at the end.
#ifndef DBF_H
#define DBF_H

#include <c64/types.h>

// SETTINGS. Each can be changed by defining it before this file is included ('#ifndef': only if the
// program hasn't). Since Oscar64 compiles dbf.cpp as a file of its own, the program must then set
// it there too; src/soft80_build.cpp shows that for the other library.
//
// Fields a table can have; each takes 34 bytes of memory (32 + 2 for its place).
#ifndef DBF_MAX_FIELDS
#define DBF_MAX_FIELDS   32
#endif
// Longest record, in bytes: the size of rec_buf.
#ifndef DBF_MAX_RECORD
#define DBF_MAX_RECORD   512        // (Ketch: 1024 in C64 BASE)
#endif
// How many characters of a field are used for sorting and finding. Two values that only differ
// after that are kept in the order of their record numbers.
#ifndef DBF_KEY_LEN
#define DBF_KEY_LEN      10
#endif
// The KERNAL knows open files by a number the program chooses. The same number is used here as the
// secondary address, the drive's own name for the channel, so there is only one to remember.
// KERNAL logical file numbers used by the library
#ifndef DBF_LFN_DATA
#define DBF_LFN_DATA     2
#endif
#ifndef DBF_LFN_INDEX
#define DBF_LFN_INDEX    3
#endif
#ifndef DBF_LFN_WRITE
#define DBF_LFN_WRITE    4
#endif
#ifndef DBF_LFN_RUN
#define DBF_LFN_RUN      6         // to 12: more inputs while merging a big index
#endif
// How many files a big index is merged from at once: 2 to 8 (the KERNAL can have 10 open).
// With a drive that allows less, it takes less.
#ifndef DBF_MERGE
#define DBF_MERGE        8
#endif
#ifndef DBF_LFN_CMD2
#define DBF_LFN_CMD2     14        // command channel of a second drive (save elsewhere)
#endif
#ifndef DBF_LFN_CMD
#define DBF_LFN_CMD      15
#endif
// The rarely used parts (open, save, index build/load/save) are compiled into
// their own sections, dbf_fcode and dbf_fdata. The program must place them in
// a region: in its main region, e.g.
//   #pragma region(main, 0x0a00, 0xa000, , , {code, data, bss, heap, stack, dbf_fcode, dbf_fdata})
// or in an overlay region, to keep them out of memory when not needed.
#pragma section(dbf_fcode, 0)
#pragma section(dbf_fdata, 0)
// Creating tables and changing their structure (create, restructure,
// check_field) are in dbf_scode/dbf_sdata, so they can go elsewhere again.
#pragma section(dbf_scode, 0)
#pragma section(dbf_sdata, 0)
// (Ketch: the parts of indexes that stay on the disk, and writing a new file with making small indexes)
#pragma section(dbf_bcode, 0)
#pragma section(dbf_mcode, 0)
#pragma section(dbf_mdata, 0)
#pragma section(dbf_wcode, 0)
#pragma section(dbf_wdata, 0)
#pragma section(dbf_ccode, 0)        // (Ketch) making tables
#pragma section(dbf_cdata, 0)
#pragma section(dbf_acode, 0)        // (Ketch) copying and appending records
#pragma section(dbf_adata, 0)
#pragma section(dbf_pcode, 0)
// (Ketch) parse_date(), in the RAM under the I/O chips: it is called with the chips and the ROMs switched off
#pragma section(dbf_rcode, 0)
extern void DbfStateStart, DbfStateEnd;
#pragma section(dbf_bdata, 0)

// Changed records of a table held in RAM are remembered in a bitmap so that
// save() can write just those in place; beyond this many records it rewrites
// the whole file instead.
#ifndef DBF_CHANGE_BITS
#define DBF_CHANGE_BITS  512         // (Ketch: 1024 in C64 BASE)
#endif

// The whole table is kept in the work buffer only if this many more records fit
#ifndef DBF_CACHE_SPARE
#define DBF_CACHE_SPARE 4
#endif

// Entries of a big (paged) index read at a time
#ifndef DBF_INDEX_WINDOW
#define DBF_INDEX_WINDOW 64
#endif

// (Ketch) How many places in a file are remembered for jumping on a 1541; each takes 2 bytes: at the end of the work
// buffer of a table on the disk, and where the notes of a paged index come when it is saved
#ifndef DBF_BLOCK_MAP
#define DBF_BLOCK_MAP    64
#endif

// Name of the temporary file used while saving to the same drive
#ifndef DBF_TEMP_NAME
#define DBF_TEMP_NAME    "DBFSAVE.TMP"
#endif

// (byte is unsigned char, word is unsigned int, 16 bits, and unsigned long has 32.)
namespace Dbf {

// dBASE III field descriptor: the first 18 of its 32 bytes on the disk
// (Ketch: C64 BASE keeps all of them. The rest isn't used, and with several tables it is copied often.)
struct FieldDesc {
    char name[11];         // zero padded, max 10 chars
    char type;             // 'C' char, 'N' numeric, 'D' date YYYYMMDD, 'L' logical, 'M' memo
    word offset;           // where it starts in rec_buf (not from the disk: worked out in open())
    byte name_no;          // for Ketch: the number of the name in the program, 255: it isn't used there
    char unused;
    byte length;
    byte decimals;
};

// dBASE III file header (32 bytes)
// The members are exactly where dBASE put them, so sizeof(Header) bytes can be read straight into
// it. This works because the compiler leaves no gaps, and because the 6502, like the PCs dBASE was
// written for, keeps the low byte of a number first.
struct Header {
    byte version;
    byte year;             // years since 1900
    byte month;
    byte day;
    unsigned long record_count;
    word header_bytes;     // offset of first record
    word record_bytes;     // including the deletion flag byte
    char reserved[20];
};

// A file read through one KERNAL channel (logical file number = secondary
// address): the table's records, a big index.
struct Reader {
    const char*   name;    // must stay valid while the file is used
    unsigned long pos;     // offset of the next byte the channel returns
    byte          ch;
    bool          is_open;
    // (Ketch) For jumping in a file on a 1541, see jump() in dbf.cpp. True: the channel is a buffer with one block of it
    bool          blocks;
    byte          next_t, next_s;       // track and sector of the block after the one in the buffer
    byte          left;                 // bytes in the buffer that were not read yet
    word          block;                // its number in the file, 0xFFFF: none yet
    byte          jumps;                // JUMP_...
    // Where some blocks are: number 0, step, 2 * step ... First all tracks (0: not known yet), then all sectors.
    byte          step;
    byte*         map;                  // DBF_BLOCK_MAP * 2 bytes
};

// The channel must have been opened with krnio_open(). These two are the only way in and out for
// all the data of tables and indexes, so they decide how fast the library is.
// Read up to n bytes from the open file lfn, fast; returns how many there were. dst nullptr:
// throw them away. krnio_pstatus[lfn] is KRNIO_EOF after the last byte of the file.
word serial_read(byte lfn, char* dst, word n);
int  serial_write(byte lfn, const char* src, int n);

// One line of an index: the start of the field's value, and the number of the record that has it.
// Sorting these 12 byte entries instead of whole records is the point of an index.
struct IndexEntry {
    char key[DBF_KEY_LEN];
    word rec_no;
};

// Nearly every function returns one of these. There are no exceptions: they cost too much memory.
enum Error {
    OK = 0,
    ERR_NOT_OPEN,
    ERR_FILE,              // file not found / drive error (see last_status())
    ERR_FORMAT,            // not a dBASE III file
    ERR_TOO_BIG,           // record longer than DBF_MAX_RECORD, or too many fields
    ERR_RANGE,
    ERR_STALE,             // index does not match table
    ERR_FULL,              // index or work buffer full: save first
    ERR_VALUE,             // set_field_text: value not valid for the field
    ERR_READONLY,          // field type cannot be edited (memo)
    ERR_REOPEN,            // (Ketch) rewrite() wrote a new file: open() it again
    ERR_REWRITE            // (Ketch) save() can't change this file in place: rewrite() it
};

static const word NEW_RECORD = 0xFFFE;   // current_record() while composing a new record

// ---- Dates ----
// dBASE stores dates as YYYYMMDD; this is how they are shown and typed.
enum { DATE_DMY, DATE_MDY, DATE_YMD };
extern byte date_order;                 // default DATE_DMY
// Typed date -> "YYYYMMDD" (9 bytes with the 0). Parts in date_order,
// separated by '/', '.' or '-'; also YYYY-MM-DD and YYYYMMDD in any order. Two-digit years:
// 00-29 are 20xx, 30-99 are 19xx. Checks the day against the month (leap
// years too). False if not a valid date.
bool parse_date(const char* text, byte n, char* ymd);
byte month_days_(word y, byte m);           // (in the RAM under the I/O chips)
// "YYYYMMDD" -> "DD/MM/YYYY", "MM/DD/YYYY" or "YYYY-MM-DD" (11 bytes).
void format_date(const char* ymd, char* out);
// The pattern for messages: "DD/MM/YYYY" etc.
const char* date_pattern();

// Check one field definition for create()/restructure(): name 1-10 letters,
// digits or _ starting with a letter (upper case, zero padded); type C
// (length 1-254), N (1-19, decimals 0-15 and at most length-2), D (8), L (1)
// or M (10, kept as it is). Returns OK or ERR_VALUE.
Error check_field(const FieldDesc& f);
// Bytes per record of a field list, including the deletion flag.
unsigned record_length(const FieldDesc* fields, byte n);

// (Ketch) ALL OF Table AND Index IS STATIC: there is one of each, at fixed places, which makes the code a third smaller
// and faster. For more tables the program copies the section dbf_state (all but fields and rec_buf) away and back.
#pragma section(dbf_state, 0, DbfStateStart, DbfStateEnd, bss)
// The two big things: not in that section, because usually only a part of them is in use. (And not in a class they could
// inherit from: then Oscar64 doesn't find the functions of this namespace any more in static methods.)
extern FieldDesc fields[DBF_MAX_FIELDS];
extern char      rec_buf[DBF_MAX_RECORD];       // the current record: byte 0 is the deletion flag ('*' = deleted)

#pragma bss(dbf_state)
// One open table. All of its memory is inside the object, apart from the work buffer; there is no
// malloc(). Records are numbered from 0 here (the program shows them from 1, like dBASE).
class Table {
public:
    static Header      hdr;               // hdr.record_count includes records added since opening
    static byte        num_fields;

    static void init();

    // Memory for the RAM copy of a small table, or the change slots of a big
    // one. Call after open() (and again after save(), which keeps the buffer
    // but may change the number of records). If the whole table fits it is
    // loaded into the buffer now. Fails with ERR_RANGE if there are unsaved
    // changes.
    static Error attach_work_buffer(char* buf, unsigned size);
    // (Ketch) Move the buffer with all that is in it to another place; they may overlap
    static void  move_work_buffer(char* to);
    // (Ketch) The program has moved the buffer itself, by d bytes
    static void  buffer_moved(word d);
    // (Ketch) The object has been copied away: make it one without a table
    static void  forget();
    static void  forget_places();              // (Ketch) where the blocks of the file are

    static Error open(const char* filename, byte device = 8);
    static void  close();

    static bool  is_open();
    static word  record_count();
    static byte  field_count();
    static word  current_record();
    static bool  fast_seek();            // drive supports the P command
    static bool  cached();               // whole table is in RAM
    static const FieldDesc& field(byte idx);
    static int   find_field(const char* name);   // case-insensitive, -1 if none
    static const char* name();
    static byte  device();

    // ---- Reading ----
    // Load record 'rec_no' (0-based) into rec_buf. ERR_FILE if it can't be read:
    // rec_buf then holds no record.
    static Error read_record(word rec_no);
    // Forget rec_buf so the next read_record() reloads it (e.g. to undo edits).
    static void  invalidate();
    static bool  is_deleted();

    // Copy a field from rec_buf to 'out' (needs length+1 bytes).
    // Character fields lose trailing blanks, numeric fields leading blanks.
    static void  get_field(byte idx, char* out);
    // Format a field for display/editing: dates as DD/MM/YYYY, logicals as Y/N.
    static void  format_field(byte idx, char* out);

    // ---- Editing (changes rec_buf; write_record() keeps them) ----
    // Store text as typed by the user (the format_field() form) into rec_buf.
    // Numbers are checked and right aligned with the field's decimals,
    // dates are DD/MM/YYYY (or empty), logicals Y/N/T/F (or empty).
    static Error set_field_text(byte idx, const char* text);
    static void  set_deleted(bool deleted);
    // Start a new, empty record in rec_buf (current_record() == NEW_RECORD).
    static void  new_record();
    // Keep rec_buf as the current record, or append it if it is a new one.
    // ERR_FULL when the work buffer has no room: save() first.
    static Error write_record();
    static bool  modified();             // unsaved changes exist
    static word  changes_left();         // how many more records can be changed/added

    // ---- Saving ----
    // Write the table with all changes. dest_device 0 = the same drive (via a
    // temporary file that replaces the original), otherwise the file is
    // (re)written on that drive and the table continues from there.
    // pack = true leaves out records marked as deleted.
    // On success the table is re-opened (record numbers may change after a pack).
    // (Ketch: in two parts, and only on the same drive. ERR_REWRITE: use rewrite(). That gives ERR_REOPEN if all went well)
    static Error save();
    static Error rewrite(byte pack);         // 1: without the deleted records, 2: without any
    // After a successful save(): true if the file was updated in place.
    static bool  saved_in_place();

    // ---- Structure ----
    // Write a new, empty table 'filename' on 'device' (fails if the file
    // exists). date: year since 1900, month, day for the header. Closes this
    // table first; open() the new file afterwards.
    static Error create(const char* filename, byte device, const FieldDesc* fields, byte n,
                 const byte* date);
    // (Ketch) The same in steps, while another table is open; see dbf.cpp
    static Error start_file(const char* filename, byte device, const FieldDesc* fields, byte n, word count);
    static Error end_file();
    static Error start_file2(const char* filename, byte device, const FieldDesc* fields, byte n, word count);   // (in the other part)
    static Error end_file2();
    static void  command_channel(byte device);
    static bool  take_temp();
    static void  convert(char* dst, const FieldDesc& nf, const char* src, const FieldDesc& of);
    // Rewrite the open table with new fields. from[i] is the number of the
    // current field whose values new field i takes (converted to its type and
    // size), or 0xFF for a new, empty field. *lost counts values that didn't
    // fit and were cut or cleared. Needs no unsaved changes (ERR_RANGE) and
    // room for a second copy on the drive: like save() it writes DBF_TEMP_NAME
    // first and only then replaces the original. 'buf' must hold a record of
    // the new structure; 'progress' (required; it may do nothing) is called now and then.
    // On success the table is closed: open() it again.
    static Error restructure(const FieldDesc* fields, const byte* from, byte n, char* buf,
                      word* lost, void (*progress)(word done, word total));

    // ---- Drive helpers ----
    // Read the drive's status message (e.g. "62,FILE NOT FOUND,00,00").
    // Returns the numeric error code (0 = OK, 255 = device not present).
    static byte  drive_status(char* msg, byte maxlen);
    // The most recent status message read by the library.
    static const char* last_status();
    // Send a DOS command (e.g. "S0:NAME") on the table's drive; returns the error code.
    static byte  dos_command(const char* cmd);

    // Low-level reading of the table file, and of other files on its drive
    // (with the P command where the drive has it, else by reading forward or
    // re-opening).
    static Error seek(unsigned long pos);
    static void  read_bytes(char* dst, word n);
    static Error seek_on(Reader& r, unsigned long pos);
    static void  read_on(Reader& r, char* dst, word n);
    static void  close_on(Reader& r);
    static bool  can_jump(Reader& r);          // (Ketch) going back in this file is quick
    // Close the table file's channel (re-opened when next needed), e.g. to
    // leave the drive's channels free for other files.
    static void  park();

    // Unsaved changes (used by Index::prepare_save): the next changed record
    // after 'after' (0xFFFF: the first) of those on disk, 0xFFFF if none;
    // where a record's current contents are; whether changes went untracked.
    static word  next_change(word after);
    static const char* record_source(word r);
    static word  next_change2(word after);           // (Ketch: the same, in another part)
    static const char* record_source2(word r);
    static word  next_change3(word after);
    static const char* record_source3(word r);
    static bool          change_overflow;
    // Set when the drive gave less than was asked for: what is missing is
    // blank and must not be written back. Reset it before a longer job; the
    // reason is in last_status(). (read_record() returns ERR_FILE then.)
    static bool          read_failed;

    // Records read ahead (see read_ahead_on()): how many there are, and room for how many
    static word          ahead_n, ahead_max;
    static char*         ahead_buf;

private:
    // ---- Private: the state of the table ----
    // open() succeeded and close() wasn't called
    static bool          opened;
    // the drive understood the P command, see try_position()
    static bool          can_position;
    // drive number, 8 to 11
    static byte          dev;
    // number of the record in rec_buf; NO_RECORD or NEW_RECORD if it is none from the table
    static word          cur_rec;
    static word          disk_count;  // records in the file on disk
    static Reader        data;        // the table file
    // the program's memory, see attach_work_buffer(), and its size in bytes
    static char*         work_buf;
    static unsigned      work_size;
    // true: work_buf holds the whole table. False: change slots, and records read ahead
    static bool          in_cache;
    static word          ahead_first;          // number of the first record read ahead
    // something was changed since the last save
    static bool          dirty;
    static word          slot_count;  // change slots in use (when not cached)
    // and how many there is room for
    static word          slot_max;
    // the file's name (at most 16 characters on a Commodore disk), and the drive's last message
    static char          fname[17];
    static char          status[40];
    static byte          changed[DBF_CHANGE_BITS / 8];   // records changed in RAM (cached tables)
    // how the last save() went, for saved_in_place()
    static bool          last_in_place;
    // save_in_place() has one block of the file in the drive's buffer. Which one: track and sector
    // (blk_t, blk_s) and its number in the file (blk_idx, from 0); nxt_t, nxt_s: the block after
    // it; blk_dirty: the buffer was changed and not written back yet.
    // in-place save state
    static byte          blk_t, blk_s, nxt_t, nxt_s;
    static word          blk_idx;
    static bool          blk_dirty;

    // What these do is described above each one in dbf.cpp.
    static bool  open_file();
    static bool  open_on(Reader& r);
    static bool  try_position(unsigned long pos);
    static bool  buffer_channel();
    static bool  get_block(byte t, byte s, word number);
    static void  find_start();
    static bool  jump(unsigned long pos);
    static char* slot_data(word slot);
    static void  read_ahead_on();
    static int   find_slot(word rec_no);
    static bool  fetch(word first, word cnt, char* to);
    static byte  read_status_on(byte lfn);
    static byte  command_on(byte lfn, const char* cmd);
    static Error write_file(byte lfn, byte pack);
    static byte  scratch_on(byte lfn, const char* file);
    static void  clear_changes();
    static bool  write_header(const FieldDesc* fields, byte n, unsigned long count, const byte* date);
    static byte  save_in_place();
    static bool  blk_command(char op, byte a, byte b);
    static bool  blk_load(byte t, byte s);
    static bool  blk_flush();
    static bool  blk_goto(word idx);
    static bool  blk_patch(unsigned long pos, const char* src, word n);

};

// (Ketch) Several tables on one drive share its command channel. It stays open until the program calls this
void close_command();
void command_ready(byte dev);

#pragma bss(dbf_state)
// The records of a table in the order of one field. It is a list of IndexEntry, sorted by key: to
// find a value, look in the middle, and go on with the half it must be in. 5,000 entries take 13
// steps that way.
class Index {
public:
    // 'storage' must hold 'cap' entries (12 bytes each with the default key length)
    static void init();
    // Use different memory (the index is emptied). paged = false: the whole
    // index is kept in 'cap' entries (the records plus room for added ones).
    // paged = true, for big tables: the index stays in its file; the storage
    // holds a window of DBF_INDEX_WINDOW entries, and room for noting the
    // records changed when saving (cap - DBF_INDEX_WINDOW of them, at most
    // 6 * DBF_INDEX_WINDOW).
    static void  set_storage(IndexEntry* storage, word cap, bool paged = false);
    static word  max_entries();
    static void  storage_moved(word d);        // (Ketch) as Table::buffer_moved()
    static bool  paged();

    // Build an index in RAM over field 'field_idx' and write it to 'filename'. ERR_FULL if
    // the table has more records than the capacity. ERR_FILE if the file can't be written:
    // the index in RAM is all right then, if count() is the number of records.
    static Error build_file(Table& t, byte field_idx, const char* filename);
    // The same for a paged index ('filename' must stay valid: it is read later). Parts of
    // the index are sorted in 'tmp' (as large as possible; it may be the memory of the index
    // and of the table's work buffer, if there are no unsaved changes) and merged through
    // temporary files. 'progress' (required; it may do nothing) gets pass 0 while the
    // records are read, then the merge passes; total can be 0 there. True: stop.
    // This is in dbf_scode, everything else about indexes in dbf_fcode or resident.
    static Error build_big(Table& t, byte field_idx, const char* filename, char* tmp,
                    unsigned tmp_size, bool (*progress)(byte pass, word done, word total));
    // Paged: call before saving the table (on the same drive, not packing):
    // notes the records added or whose key changed. ERR_FULL if there are too
    // many: build_file() again after saving instead.
    static Error prepare_save(Table& t);
    // In RAM: write the index. Paged: after the table was saved, merge what
    // prepare_save() noted into the file.
    // (Ketch: in RAM only write_ram(), paged only save_big(): they are in different parts)
    static Error save_big(Table& t, const char* filename);
    static Error write_ram(Table& t, const char* filename);
    // Load a saved index; ERR_STALE if it does not belong to the table's
    // current state. Paged: only the file's header is read.
    static Error load(Table& t, const char* filename);
    // Re-file record 'rec_no' after it changed or was added. Its current
    // contents must be in t.rec_buf. (Paged: until the next save, records
    // keep their place and added ones are listed after the others.)
    static Error update(Table& t, word rec_no);
    static void  clear();
    // Close the index file's channel (paged), e.g. before other files are used
    static void  release();

    static word  count();
    static byte  field();
    static word  rec_no(word pos);             // table record number of index position 'pos'
    // First index position whose key starts with 'prefix' (case-insensitive),
    // or the position where it would be inserted if not found.
    static word  find(const char* prefix, bool& exact);
    // The same for the value the indexed field has in t.rec_buf (numbers,
    // dates: put it there with new_record() and set_field_text()).
    static word  find_value(Table& t, bool& exact);
    // Index position of a given table record, or count() if none.
    static word  position_of(word rec_no);

private:
    static IndexEntry* entries;    // RAM: the index; paged: the window, then the notes
    // how many entries fit in the storage
    static word        capacity;
    static word        n;          // entries (paged: in the file)
    // the field, and whether the index is paged
    static byte        fld;
    static bool        pg;
    // paged
    // the table (for its drive), and the index file
    static Table*      tab;
    static Reader      file;
    static word        base;       // records when the file was written; higher ones are added
    // the window holds win_n entries of the file, from number win_first
    static word        win_first, win_n;
    static word        nd;         // notes: changed or added records with their new keys

    static bool  in_ram(word p);
    static void  begin(Table& t, byte f, const char* filename);
    static byte  key_span(word& off);
    static void  make_key(const char* src, byte klen, char* key);
    static void  original_key(word rec, char* key);
    static void  load_window(word p);
    static void  no_window();
    static void  key_at(word p, char* key);
    static word  lower_bound(const char* key, byte len);
    static Error merge(Table& t, const char* filename);
};
#pragma bss(bss)

} // namespace Dbf

#pragma compile("dbf.cpp")

#endif
