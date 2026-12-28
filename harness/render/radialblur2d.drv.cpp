// The harness of src/frontend/render/panelsprite.cpp, which this file was part of (q2x, tools/filesplit.py).
// Harness driver for src/frontend/render/panelsprite.cpp (shaped like render/boxsprite's driver).
#include "frontend/barsprites.h"
#include "frontend/feview.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "frontend/scrollbar.h"

CVec2 g_barTipSize;
static volatile int g_sink;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink = (int)spr - (int)ctx; }
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr ^ (int)ctx; }

CFeSpriteSetup g_spr[2];
CVec4 g_colour;
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t)
{
    CVec2 size(x, y), pivot(0.0f, 0.0f), anchor(t, x);
    g_spr[0].SetupPanel(&anchor, &pivot, &size);
    CVec2 size2(y, y), pivot2(0.5f, t), anchor2(x, 0.5f);
    g_spr[1].SetupPanel(&anchor2, &pivot2, &size2);
}

// Stand-ins for the 2D library and the 3D passes the view end calls.
static void (*volatile g_clob)();
static volatile int g_sink2;
CB3Game       g_game;
CGraphicsManager g_graphicsManager;
C2DTexture    *g_2dTexture;
unsigned int   g_2dBatchCount;
C2DTexture    *g_2dBoundTexture;
void *volatile harness_escape_view[] = { &g_graphicsManager.m_feViewPasses, &g_feViewRecord, &g_feView };
void CLink::Reset() {}
void CLink::Start() {}
void CLink::Update() {}
void CLink::Render() {}
void CLink::Stop() {}
void CLink::IsFinished() {}
int  CLink::GetLapCount() { return 0; }
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
// esc676: HudEndBatch = the real batch2d.cpp body (r2d6 case file).
// 0x41480: record in EBX (used twice after the opaque call, so it arrives in a callee-saved register)
static int g_passArr[8];
static int g_passN;
void FeViewPassA(CFeViewRecord *rec)
{
    ALIGN_NEED();
    g_clob();
    int *p = g_passArr;
    for (int n = g_passN; n; n--, p++) { g_clob(); *p = n; }
    g_sink2 = (int)rec;
    g_sink2 += rec->m_2C;
}
// 0x41EC0: record in ESI
// esc160: 0x41480 and 0x41EC0 are NEED in the game (0x42AD0 pads for them), so FeEndView is NEED too.
void FeViewPassB(CFeViewRecord *rec) { ALIGN_NEED(); g_clob(); g_sink2 = (int)rec; g_clob(); g_sink2 += rec->m_2C; }
void RwObjectRelease(int handle) { g_sink2 = handle; g_clob(); }     // esc230: was FeReleaseHandle
PIN_FUNC(RwObjectRelease);
// esc676: Set2DRenderStates = the real batch2d.cpp body (r2d6 case file).
// 0x3D9E0: this=ESI, pass=EDI (both direct), same shape as harness/app/oneplayerstage.standins.cpp
void CGraphicsManager::RenderWater(int pass)
{
    g_clob();
    if (pass == 0) {
        g_sink2 = m_trailPS;
        g_clob();
    }
    m_screenBlurPS = m_trailVS;
    g_clob();
    g_sink2 = pass + m_screenBlurPS2;
}
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink2 = (int)palette + stage;
    g_clob();
    return;
}
PIN_FUNC(D3DDevice_SetPalette);

// The game stores FeEndView's address as a sprite draw callback in aligned-mode code (CB3SatNavComponent), so it
// keeps the declared stack convention and gets an aligned entry (R7c; esc160: saves EBX at entry).
void *volatile g_feEndViewTaken;
extern "C" __declspec(dllexport) void HarnessEndView(int a, const CFeBounds *b)
{
    ALIGN_TAKE(g_feEndViewTaken = (void *)&FeEndView);
    ((void (*)(int, const CFeBounds *))g_feEndViewTaken)(a, b);
}

// Panel draw callback dependencies.
static void *volatile g_esc2;
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
CFeUVRect g_iconRects[16];
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
// esc676: Draw2DRects = the real batch2d.cpp body (r2d6 case file).
// esc676: DrawFeColouredQuad = the real batch2d.cpp body (r2d6 case file).
extern "C" __declspec(dllexport) void HarnessPanel(CFeSpriteDef *spr, void *ctx)
{
    DrawFePanel(spr, ctx);
}
