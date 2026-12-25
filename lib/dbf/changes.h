// changes.h - which records were changed, and where they are in RAM. Included by dbf.cpp once for each part that needs
// it, because these are never in memory together; CHANGES() gives the functions another name each time.

// Goes through the changed records in ascending order: the next one after 'after'
// (0xFFFF = start), or 0xFFFF if there are no more. Added records are not included.
word Table::CHANGES(next_change)(word after) {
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
const char* Table::CHANGES(record_source)(word r) {
    if (in_cache) return work_buf + r * hdr.record_bytes;
    int s = find_slot(r);
    return s >= 0 ? slot_data((word)s) : nullptr;
}
#undef CHANGES
