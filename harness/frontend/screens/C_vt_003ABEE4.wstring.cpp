// WStrFormat (0x1B2FF0, arg4 in EBX) as a stand-in: the real body gives the real convention.
#include "common/leafclob.h"
#define CG1_STR_CLOBBER() CLOB_XMM_ALL()   // esc512: IntToWStr's callers keep no XMM value across it
#include "../../../src/cg1/string/string_001.cpp"
