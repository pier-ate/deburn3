// Harness driver for src/hud/stylisedtext2d.cpp.
// HARNESS-ORDER: drv-first
// (o1x) This file is linked in front of the TU: g_2dScratch's number in the program is then given by the names of this file alone, and 0x5C380's two loads
// at the loop end (view, rng.b) stand in the game's order while (number & 3Fh) is 2Ah..3Fh (now 36h: `python build/agent_n14x/hz.py 0x5C380 now=`, ltcg-matching.md "n14x" 6).
// With the TU in front every name of its own moved it.
// The names in the headers below count too: when one of them grows, change the number of members here until 0x5C380 matches
// again (22 of 64 numbers are right).
struct SNumberPad { int a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15; };
#include "hud/hudwidget.h"
#include "common/align.h"
#include "common/conv.h"
#include "common/pin.h"

extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile harness_escape_g010[] = { (void *)krPromptSizeTable, 0 };        // (q35x) g_uiFadeTable stood here; 0x5C380 matches without it too
static void (*volatile g_g010Fp)();
volatile int g_g010Sink;

struct CPromptTextView;
// 0x48680 stand-in (PromptDrawPlain). esc497: the angle is named in asm so it stays on the stack as in the game
// (`fld [ebp+8]`; the old opaque stand-in never read it, so LTCG dropped the push at the call site).
// esc519: a COMDAT like SinCosVec2 (esc516): `extern inline __declspec(noinline)`.
extern inline __declspec(noinline) CVec4 SinCosVec(float angle)
{
    CVec4 r;
    float s;
    __asm { fld angle }
    __asm { fsin }
    __asm { fstp s }
    r.x = s;
    r.y = s;
    return r;
}

extern "C" __declspec(dllexport) void HarnessEntry(CHudSprite *s, CFont *font, const wchar_t *text, const CVec2 *pos,
                                                   const CVec2 *pivot, const CVec4 *colour, int a, int b, int c,
                                                   float height, int d, float maxWidth)
{
    s->SetPromptText(font, pos, pivot, colour, a, b, c, height, text, d, maxWidth);
}

#include "game/eventrequest.h"
extern "C" __declspec(dllexport) void HarnessEntryReset(CEventRequest *r) { r->Reset(); }
typedef bool (CEventRequest::*PFN_Reset)();
PIN_METHOD(CEventRequest, Reset, PFN_Reset);

// ---- DrawFadeQuads (0x5DD40): called from the prompt draw callbacks with their locals; arguments here
// come from globals so the driver itself holds no vectors.
#include "core/vec4.h"
CVec4 g_colourWhite;
// 0x1C7710 in the game's order (esc99/esc100): corners=EAX (stored first), colour=ECX (pinned by a shift count).
int g_g010ColourShift;
// esc675: the real batch2d.cpp bodies (stylisedtext2d.r2d6.cpp)
void DrawFadeQuads(const CVec4 *base, const CVec4 *from, const CVec4 *to, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs, int count, const CVec2 *span, const CVec2 *dir, float fade);
const CVec2 *volatile g_gqDir, *volatile g_gqSpan, *volatile g_gqOrigin, *volatile g_gqCorners, *volatile g_gqUvs;
const CVec4 *volatile g_gqBase, *volatile g_gqFrom, *volatile g_gqTo;
volatile int g_gqCount;
volatile float g_gqFade;
CVec4 *volatile g_gqEsc;
// The prompt draw callbacks hold CVec2/CVec4 locals: a written CVec4 here limits DrawFadeQuads to two register parameters.
static __declspec(noinline) void CallFade()
{
    CVec4 v;
    v = *g_gqBase;
    g_gqEsc = &v;
    DrawFadeQuads(g_gqBase, g_gqFrom, g_gqTo, g_gqOrigin, g_gqCorners, g_gqUvs, g_gqCount, g_gqSpan, g_gqDir, g_gqFade);
}
extern "C" __declspec(dllexport) void HarnessEntryFade() { CallFade(); }
// ---- PromptDrawDissolving (0x5C380) / MeasurePromptText (0x5DFD0): globals and stand-ins of the 2D library.
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508] (first of this block: see the note at the top)
CVec4 g_strikeColours[2];
float g_breakerRandScale;
CB3HUDManager g_hudManager;
extern C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
D3DPalette *g_2dLastPalette;
// h7d: opaque, not a leaf: a call-free body let LTCG keep XMM values across the 2D draws' flush path (0x5C380 232 -> 193,
// the whole-program link's registers).
static void (*volatile g_palFp)();
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_2dLastPalette = palette;
    g_palFp();
    (void)stage;
}
void *g_keep2dSetPalette = (void *)&D3DDevice_SetPalette;
void *volatile harness_escape_g010b[] = { g_2dCorners, g_2dUVs };
void PromptDrawDissolving(CHudSprite *spr, void *ctx);
void *volatile g_keepStrike = (void *)&PromptDrawDissolving;

// ---- DrawGradientQuads (0x5CA10): called from PromptDrawPlain with its locals; arguments from globals.
CVec4 g_promptPalette[3][4];
// g_promptPalette is not escaped: the game never writes it (esc38 NEVER-WRITTEN).
void DrawGradientQuads(const CVec4 *base, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs, int count, const CVec2 &dir, const CVec2 &span, int style, float fade);
volatile int g_ggStyle;
// esc497: no aligned object here (R11): the game's only caller, PromptDrawPlain, calls it through an esc44 wrapper.
static __declspec(noinline) void CallGradient()
{
    DrawGradientQuads(g_gqBase, g_gqOrigin, g_gqCorners, g_gqUvs, g_gqCount, *g_gqDir, *g_gqSpan, g_ggStyle, g_gqFade);
}
extern "C" __declspec(dllexport) void HarnessEntryGradient() { CallGradient(); }
