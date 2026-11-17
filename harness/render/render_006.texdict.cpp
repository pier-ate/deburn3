// CTexDict::Find (0x2DDF0) is the real one from track_006; _stricmp is the CRT's (non-LTCG).
#include "track/texdict.h"

CTexDict *g_hudTextures;                // 0x004D1FE0

// esc690: _stricmp is in render_006.stricmp.nogl.cpp (was a naked /GL leaf here; neutral for this TU's scores).

#include "../../src/track/track_006.cpp"
