// The real CTexDict::Find (0x2DDF0, track_006); _stricmp is a non-LTCG stub (radialblur.stricmp.nogl.cpp)
// that clobbers every XMM register like the CRT's, so callers of Find keep no float in a register across it.
#include "track/texdict.h"

CTexDict *g_hudTextures;                // 0x004D1FE0

#include "../../src/track/track_006.cpp"
