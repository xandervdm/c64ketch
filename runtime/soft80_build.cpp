// Compiles lib/soft80 with our options, which must be the same as in ketch.cpp: Oscar64 compiles
// every source file with only its own #defines.
#define SOFT80_CUSTOM_BUILD
#define SOFT80_FONT_ADDR 0xDC00
// init() and load_font() are only needed at the start: they are in KETCH.OPEN (see ketch.cpp)
#pragma section(soft80_icode, 0)
#define SOFT80_INIT_SECTION
#include <soft80/soft80.cpp>
