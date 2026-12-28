// Stand-ins for src/frontend/online/accountdetails.cpp's OnKeyboardDone (p366_fron): real UnicodeToUtf8 / WStrNCpy bodies.
// Utf8ToUnicode (0x1B2C60) is a stand-in in accountdetails.drv.cpp (dst=EAX, src=EDX, size on the stack).
#define Utf8ToUnicode Utf8ToUnicode_real
#include "../../../src/cg1/string/unicode.cpp"
#include "common/utf8tables.h"
#undef Utf8ToUnicode
#include "../../../src/cg1/string/wstring.cpp"
