// The harness of src/frontend/render/buttonsprite.cpp, which this file was part of (q2x, tools/filesplit.py).
// HARNESS-LINK: /FORCE:UNRESOLVED
// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/buttonsprite.cpp.
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"
#include "frontend/fefade.h"

static volatile int g_sink;

CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
extern C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
static void (*volatile g_clob)();
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink = (int)palette + stage;
    g_clob();
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C7430: corners=EAX, colour=ECX, origin/count/uvs on the stack; `and esp,-8` frame.
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
// esc676: Draw2DRects = the real batch2d.cpp body (r2d6 case file).
CFeSpriteDef g_spr[8];
float g_feFlagBoxSize = 32.0f;          // 0x00572428
// 0xF2570 DrawFeDirectionPad: the real body in src (p560); its callee and data are unresolved (/FORCE).
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, int id)
{
    CVec2 pivot(x, x), anchor(y, x);
    g_spr[id].SetupButton(&anchor, &pivot, id);
    g_spr[1].SetupButton(&anchor, &pivot, 3);
    g_spr[2].SetupDirectionPad(&anchor, &pivot, id);         // 0xD46EC
    InitFeGlyphUvs();
}
