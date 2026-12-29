// report.h - tells what is wrong, and where. Included twice by ketch.cpp:
//
// In KETCH.OPEN for a program in one file. That part is in memory from the start, so this works without a disk. The line
// numbers are in the program: a table behind its name (empty here).
// In KETCH.BIG, where there is room, for a program with files on the disk. All line numbers together would be too big for
// the memory, so they are on the disk too, in NAME.KL: a number that belongs to this program, and a table for each file.
//
// A table: bytes of code, and lines, since the statement before; 0, 0 at the end.

__noinline static void TELL() {
    byte k = part_at(err_at);
    word p = source_files[k].name;
#ifdef LINES_ON_DISK
    // In a macro (the file &) or in _EVAL()? Then the user wants to know where the macro stands
    for (byte c = calls; c;) {
        word end = p + far(p);
        if (far(end) != '&' && (far(end) != 'V' || far(end - 2) != '-')) break;
        c--;
        err_at = (f_lo[c] | f_hi[c] << 8) - 1;
        k = part_at(err_at);
        p = source_files[k].name;
    }
#endif
    word pc = start_of(k), line = 0;
    byte two[2];
    print("\rError in ");
#ifdef LINES_ON_DISK
    if (k) {
        for (byte n = far(p); n; n--) put(far(++p));
        print(", ");
    }
    char name[17];
    file_of(name, 0, 'L');
    release_index();                                    // (a 1541 can have three files open)
    krnio_setnam(name);
    if (krnio_open(LFN_PART, device, 0)) {
        if (Dbf::serial_read(LFN_PART, two, 2) == 2 && *(word*)two == (word)(file_stamp - 1)) {
            for (;;) {
                if (Dbf::serial_read(LFN_PART, two, 2) != 2) { line = 0; break; }
                if (!two[0] && !two[1]) {
                    if (!k--) break;
                } else if (!k) {
                    if (pc + two[0] > err_at) break;
                    pc += two[0];
                    line += two[1];
                }
            }
        }
        krnio_close(LFN_PART);
    }
#else
    for (p++;; p += 2) {
        two[0] = far(p);
        two[1] = far(p + 1);
        if ((!two[0] && !two[1]) || pc + two[0] > err_at) break;
        pc += two[0];
        line += two[1];
    }
#endif
    print(line ? "line " : "place ");                   // (ketch.py -l shows the places)
    print_word(line ? line : err_at);
    print(": ");
    print(error_text(err_code));
    put(13);
}
