// idxtools.h - small helpers for making index files. dbf.cpp includes this twice, because the
// two parts that need them can be in different overlays: a function can only call what is
// in memory at the same time.

// The order of entries: by key, and for equal keys by record number.
static bool entry_less(const IndexEntry& a, const IndexEntry& b) {
    // (byte by byte: mostly the first few tell, and calling memcmp() takes longer)
    for (byte i = 0; i < DBF_KEY_LEN; i++)
        if (a.key[i] != b.key[i]) return (byte)a.key[i] < (byte)b.key[i];
    return a.rec_no < b.rec_no;
}

// Shell sort: like insertion sort, but first over big distances and then over smaller
// ones. Little code, no extra memory, and fast enough for the few hundred entries that
// fit in RAM.
static void sort(IndexEntry* e, word cnt) {
    if (cnt < 2) return;
    // gap: how far apart the entries are that are compared: 1, 4, 13, 40 ...; begin with the
    // largest that is of use. The last round, with 1, is a normal insertion sort, but by then
    // nearly everything is close to its place.
    word gap = 1;
    while (gap < cnt / 3) gap = gap * 3 + 1;
    for (; gap; gap /= 3) {
        IndexEntry* start = e + gap;
        IndexEntry* end = e + cnt;
        for (IndexEntry* p = start; p != end; p++) {
            // (with pointers: calculating places takes a 6502 longer than comparing)
            IndexEntry* from = p - gap;
            if (!entry_less(*p, *from)) continue;
            // t: the entry being moved down; to: where the hole is; from: the one before it, 'gap'
            // lower
            IndexEntry t = *p;
            IndexEntry* to = p;
            do {
                *to = *from;
                to = from;
                if (to < start) break;
                from = to - gap;
            } while (entry_less(t, *from));
            *to = t;
        }
    }
}

// Send a DOS command made of two parts and read the status (0 = OK).
static byte idx_cmd(Table& t, const char* a, const char* b) {
    char cmd[40];
    strcpy(cmd, a);
    strcat(cmd, b);
    return t.dos_command(cmd);
}

// Open 'name' for writing on DBF_LFN_WRITE, replacing an older file
static bool idx_create(Table& t, const char* name) {
    idx_cmd(t, "S0:", name);
    // ("S0:" first, because DOS refuses to write a file that is there already)
    char nm[28];
    strcpy(nm, "0:");
    strcat(nm, name);
    strcat(nm, ",P,W");
    krnio_setnam(nm);
    if (!krnio_open(DBF_LFN_WRITE, t.device(), DBF_LFN_WRITE)) return false;
    if (t.drive_status(nullptr, 0) == 0) return true;
    krnio_close(DBF_LFN_WRITE);
    return false;
}

// ... and with the index file header first
static bool idx_create_index(Table& t, const char* name, byte fld, word entries) {
    if (!idx_create(t, name)) return false;
    IndexHeader h;
    h.magic = INDEX_MAGIC;
    h.record_count = t.record_count();
    h.year = t.hdr.year;
    h.month = t.hdr.month;
    h.day = t.hdr.day;
    h.field = fld;
    h.key_len = DBF_KEY_LEN;
    h.version = INDEX_VERSION;
    h.entries = entries;
    serial_write(DBF_LFN_WRITE, (const char*)&h, sizeof(h));
    return true;
}

// Close the file written and check the drive's answer
static bool idx_close(Table& t) {
    krnio_close(DBF_LFN_WRITE);
    return t.drive_status(nullptr, 0) == 0;
}
