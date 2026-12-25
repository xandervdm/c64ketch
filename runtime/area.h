// area.h - the state of one open table with its index: what SELECT copies away and back (tables.h). Part of ketch.cpp.
struct Area {
    char* m_area_end;             // where the memory of this area ends (the first one: TEXT_END)
    word m_state_size, m_tab_size, m_idx_size;  // bytes lent: for all this when it is put away, the records, the index
    bool m_on_disk_only;          // the texts needed the memory back
    byte m_fields_n;              // 0: no table
    word m_rec;                   // from 1; one more than there are: EOF
    bool m_at_bof, m_rec_dirty;
    char m_idx_name[17];
    bool m_idx_open, m_idx_on;      // there is an index; it gives the order (SET ORDER)
    bool m_ipos_ok, m_key_changed, m_is_found;
    word m_filter_at, m_locate_at;  // offsets in the p-code: the conditions of SET FILTER and LOCATE, or 0
    byte m_locate_base, m_locate_depth;     // the LOCALs it uses, and the number of calls while they are there
    word m_ipos;                  // the place in the index
};                              // (all 0 for an area without a table)
#pragma bss(dbf_state)
Area now;                       // the selected area
#pragma bss(bss)
// Where that section is. Volatile, so that Oscar64 knows nothing about it: else it doesn't see that writing there changes these
// variables, and keeps old values or puts new ones there too early.
char* volatile state_memory = (char*)&DbfStateStart;
#define STATE_SIZE ((word)&DbfStateEnd - (word)&DbfStateStart)
// The table and its index. (All their variables are static, in the same section: what SELECT copies)
Dbf::Index index;
Dbf::Table tab;

// The rest of the runtime uses these names. (Not the same ones: Oscar64 would go on replacing them for ever)
#define area_end now.m_area_end
#define state_size now.m_state_size
#define tab_size now.m_tab_size
#define idx_size now.m_idx_size
#define on_disk_only now.m_on_disk_only
#define fields_n now.m_fields_n
#define rec now.m_rec
#define at_bof now.m_at_bof
#define rec_dirty now.m_rec_dirty
#define idx_name now.m_idx_name
#define idx_open now.m_idx_open
#define idx_on now.m_idx_on
#define ipos_ok now.m_ipos_ok
#define key_changed now.m_key_changed
#define is_found now.m_is_found
#define filter_at now.m_filter_at
#define locate_at now.m_locate_at
#define locate_base now.m_locate_base
#define locate_depth now.m_locate_depth
#define ipos now.m_ipos
