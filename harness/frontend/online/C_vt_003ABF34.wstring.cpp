// WStrFormat (0x1B2FF0, arg4 in EBX) as a stand-in: the real body gives the real convention (esc50).
// IntToWStr and WStrNCat keep their own stand-ins in this harness (cgsid/options files): rename
// this file's copies out of the way.
#define IntToWStr IntToWStr_esc50_unused
#define WStrNCat WStrNCat_esc50_unused
#include "../../../src/cg1/string/string_001.cpp"
