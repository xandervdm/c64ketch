// Compiles lib/soft80 with our options, which must be the same as in ketch.cpp: Oscar64 compiles
// every source file with only its own #defines.
#define SOFT80_CUSTOM_BUILD
#define SOFT80_FONT_ADDR 0xDC00
#include <soft80/soft80.cpp>
