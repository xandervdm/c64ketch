// newfile.h - (Ketch) included by dbf.cpp in two parts that are never in memory together, each with its own names

// create() in steps, while another table can stay open: the header for 'count' records, which the program then writes itself to
// DBF_LFN_WRITE; then end_file(). The fields must be good ones.
Error Table::NEWFILE(start_file)(const char* filename, byte device, const FieldDesc* f, byte n, word count) {
    char d[40];
    if (!command_open) {
        krnio_setnam("");
        command_open = krnio_open(DBF_LFN_CMD, device, 15);
    }
    strcpy(d, "0:");
    strcat(d, filename);
    strcat(d, ",P,W");
    krnio_setnam(d);
    if (!krnio_open(DBF_LFN_WRITE, device, 4)) return ERR_FILE;
    if (read_status_on(DBF_LFN_CMD) != 0) {             // 63 FILE EXISTS, 72 DISK FULL ...
        strcpy(d, status);
        krnio_close(DBF_LFN_WRITE);
        strcpy(status, d);
        return ERR_FILE;
    }
    // The header, a field and the end: see write_header()
    word bytes = 1;
    byte i;
    for (i = 0; i < n; i++) bytes += f[i].length;
    memset(d, 0, 32);
    d[0] = 0x03;
    for (i = 0; i < n; i++) if (f[i].type == 'M') d[0] = 0x83;
    d[1] = 126;                                         // (a C64 doesn't know what day it is: 1 January 2026)
    d[2] = d[3] = 1;
    d[4] = (char)count;
    d[5] = count >> 8;
    word head = 32 * (word)n + 33;
    d[8] = (char)head;
    d[9] = head >> 8;
    d[10] = (char)bytes;
    d[11] = bytes >> 8;
    serial_write(DBF_LFN_WRITE, d, 32);
    for (i = 0; i < n; i++) {
        memset(d, 0, 32);
        memcpy(d, f + i, 12);
        d[16] = f[i].length;
        d[17] = f[i].decimals;
        serial_write(DBF_LFN_WRITE, d, 32);
    }
    d[0] = 0x0d;
    serial_write(DBF_LFN_WRITE, d, 1);
    return OK;
}
Error Table::NEWFILE(end_file)() {
    char eof = 0x1A;
    serial_write(DBF_LFN_WRITE, &eof, 1);
    krnio_close(DBF_LFN_WRITE);
    return read_status_on(DBF_LFN_CMD) == 0 ? OK : ERR_FILE;
}
