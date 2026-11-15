// Harness driver for src/game/game_010.cpp.
#include "hud/hudwidget.h"
#include "common/align.h"
#include "common/conv.h"
#include "common/pin.h"

struct CUiFadeEntry { float a, b; };
float g_hudPromptTable[8];
CUiFadeEntry g_uiFadeTable[8];
void *volatile harness_escape_g010[] = { g_hudPromptTable, g_uiFadeTable };
static void (*volatile g_g010Fp)();
volatile int g_g010Sink;

struct CPromptTextView;
// 0x48680 stand-in (PromptDrawA). esc497: the angle is named in asm so it stays on the stack as in the game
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
    s->SetPromptText(font, text, pos, pivot, colour, a, b, c, height, d, maxWidth);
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
#ifdef G010_OLD_STANDINS    // esc675: the real render2d_006.cpp bodies (game_010.r2d6.cpp)
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_g010Sink = (int)corners;
    g_g010ColourShift <<= (int)colour;
    g_g010Fp();
    g_g010Sink = (int)origin + (int)uvs + count;
}
#endif
void DrawFadeQuads(const CVec4 *base, const CVec2 *span, const CVec2 *dir, const CVec4 *from, const CVec4 *to,
                   const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs, int count, float fade);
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
    DrawFadeQuads(g_gqBase, g_gqSpan, g_gqDir, g_gqFrom, g_gqTo, g_gqOrigin, g_gqCorners, g_gqUvs, g_gqCount, g_gqFade);
}
extern "C" __declspec(dllexport) void HarnessEntryFade() { CallFade(); }

// ---- StrikeSpriteDraw (0x5C380) / MeasurePromptText (0x5DFD0): globals and stand-ins of the 2D library.
CVec4 g_strikeColours[2];
float g_strikeSlide[2];
float g_breakerRandScale;
CB3HUDManager g_hudManager;
CVec2 g_2dCorners[508];                 // 0x0049FAD0
CVec2 g_2dUVs[508];                     // 0x004A0AB0
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
D3DPalette *g_2dLastPalette;
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_2dLastPalette = palette;
    (void)stage;
}
void *g_keep2dSetPalette = (void *)&D3DDevice_SetPalette;
#ifdef G010_OLD_STANDINS
void Set2DMode(int mode) { g_g010Sink = mode; g_g010Fp(); g_g010Sink += mode; }   // 0x1C82E0 (mode=ESI)
void Flush2D()
{
    g_g010Fp();
    g_2dBatchCount = 0;
}
#endif
void *volatile harness_escape_g010b[] = { g_2dCorners, g_2dUVs, g_strikeSlide};
void StrikeSpriteDraw(CHudSprite *spr, void *ctx);
void *volatile g_keepStrike = (void *)&StrikeSpriteDraw;

// ---- DrawGradientQuads (0x5CA10): called from PromptDrawA with its locals; arguments from globals.
CVec4 g_promptPalette[3][4];
// g_promptPalette is not escaped: the game never writes it (esc38 NEVER-WRITTEN).
#ifdef G010_OLD_STANDINS
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs); CONV_STACK(colours);
    ALIGN_NEED();
    g_g010Sink = (int)pts;
    g_g010Fp();
    g_g010Sink = (int)origin + (int)uvs + count + (int)colours;
}
#endif
void DrawGradientQuads(const CVec2 *dir, const CVec2 *span, const CVec2 *uvs, const CVec4 *base, const CVec2 *origin,
                       const CVec2 *corners, int count, int style, float fade);
volatile int g_ggStyle;
// esc497: no aligned object here (R11): the game's only caller, PromptDrawA, calls it through an esc44 wrapper.
static __declspec(noinline) void CallGradient()
{
    DrawGradientQuads(g_gqDir, g_gqSpan, g_gqUvs, g_gqBase, g_gqOrigin, g_gqCorners, g_gqCount, g_ggStyle, g_gqFade);
}
extern "C" __declspec(dllexport) void HarnessEntryGradient() { CallGradient(); }
