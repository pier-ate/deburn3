// The real CTexDict::Find (0x2DDF0, track/texdict); _stricmp is a non-LTCG stub (carmeshdraw.stricmp.nogl.cpp)
// that clobbers every XMM register like the CRT's, so callers of Find keep no float in a register across it.
#include "track/texdict.h"


#include "../../src/track/texdict.cpp"
