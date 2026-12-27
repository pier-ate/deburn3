// esc487: the real bodies of SetItem 0xEF600's register-convention callees, which were opaque cdecl calls under
// /FORCE:UNRESOLVED (an opaque call clobbers every XMM, so x could not stay in XMM5 across them and went to the
// stack): CFeSpriteDef::SetupText 0xF9C00 (render/boxsprite), WStrCopy 0x1B2DF0 / IntToWStr 0x1B2EF0 (string/wstring),
// CTexDict::Find 0x2DDF0 (track/texdict; _stricmp is the CRT's, non-LTCG).
#include "../../../src/frontend/render/boxsprite.cpp"
#include "../../../src/cg1/string/wstring.cpp"
#include "track/texdict.h"

// esc690: _stricmp is in voptionsselect.stricmp.nogl.cpp (was a naked /GL leaf here: SetItem 0xEF600 427 -> 412
// with the opaque non-LTCG copy, the other functions unchanged).

#include "../../../src/track/texdict.cpp"

extern float g_fe_408A40[];    // 0x00408A40 the on/off value box (was unresolved)
