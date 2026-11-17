// esc487: the real bodies of SetItem 0xEF600's register-convention callees, which were opaque cdecl calls under
// /FORCE:UNRESOLVED (an opaque call clobbers every XMM, so x could not stay in XMM5 across them and went to the
// stack): CFeSpriteDef::SetupText 0xF9C00 (render_010), WStrCopy 0x1B2DF0 / IntToWStr 0x1B2EF0 (string_001),
// CTexDict::Find 0x2DDF0 (track_006; _stricmp is the CRT's, non-LTCG).
#include "../../../src/frontend/render/render_010.cpp"
#include "../../../src/cg1/string/string_001.cpp"
#include "track/texdict.h"

// esc690: _stricmp is in C_vt_003AB4C8.stricmp.nogl.cpp (was a naked /GL leaf here: SetItem 0xEF600 427 -> 412
// with the opaque non-LTCG copy, the other functions unchanged).

#include "../../../src/track/track_006.cpp"

float g_fe_408A40[2] = { 48.0f, 24.0f };    // 0x00408A40 the on/off value box (was unresolved)
