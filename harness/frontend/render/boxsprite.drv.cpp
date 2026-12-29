// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/boxsprite.cpp.
#include "frontend/feicons.h"
#include "frontend/fefade.h"
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };

// DrawFeTextSprite 0xF9CE0: the real draft body is in the source (p566); the stand-in is gone.

CFeSpriteDef g_spr[2];
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t)
{
    // 0xBC480: three CVec2 locals, the third argument a constant
    CVec2 size(x, y), pivot(0.0f, 0.0f), anchor(t, x);
    g_spr[0].SetupText(&anchor, &pivot, &size, (int)t, 32.0f);
    CVec2 size2(y, y), pivot2(0.5f, t), anchor2(x, 0.5f);
    g_spr[1].SetupText(&anchor2, &pivot2, &size2, (int)x, y);
}
