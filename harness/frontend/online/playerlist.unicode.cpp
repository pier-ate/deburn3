// UnicodeToUtf8 (0x1B2B90, src=EAX, dst=ECX) as a stand-in: the real body gives the real convention.
// The driver already stands in for Utf8ToUnicode, so rename the real one out of the way.
#define Utf8ToUnicode Utf8ToUnicode_real
#include "../../../src/cg1/string/unicode.cpp"
