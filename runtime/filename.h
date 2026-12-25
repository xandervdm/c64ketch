// filename.h - included by tables.h in parts that are never in memory together, each with its own names

// The file name in cell x, for the drive; ext: what it ends with, if it has no ending. False: no name
static bool FILE_NAME(byte x, const char* ext, char* name) {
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

// Take memory for the index of this table from the texts. (index_room() has seen to it that there is enough)
static bool INDEX_MEMORY() {
    word n = tab.record_count();
    bool paged = n > IDX_RAM;
    word cap = paged ? DBF_INDEX_WINDOW + IDX_NOTES : n + IDX_SPARE;
    word size = cap * sizeof(Dbf::IndexEntry);
    lend(size);
    index.set_storage((Dbf::IndexEntry*)(area_end - size), cap, paged);
    return true;
}

#undef FILE_NAME
#undef INDEX_MEMORY
