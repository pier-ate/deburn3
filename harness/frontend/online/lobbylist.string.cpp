// The matched wide-string TU (src/cg1/string/wstring.cpp) as a stand-in, except IntToWStr,
// whose harness convention is still wrong there; formattext.drv.cpp supplies a shaped stand-in.
#define IntToWStr IntToWStr_string001
#include "../../../src/cg1/string/wstring.cpp"
