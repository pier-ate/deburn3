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
// 0x5DFD0 (scale=EAX, view on the stack): holds an 8-aligned frame in the original.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    CONV_STACK(view);
    ALIGN_NEED();
    int x = (int)scale->x;
    g_g010Sink = (int)view;
    g_g010Fp();
    return x + g_g010Sink;
}
void PromptDrawA(CHudSprite *spr, void *ctx) { g_g010Sink = 1; }
void PromptDrawB(CHudSprite *spr, void *ctx) { g_g010Sink = 2; }
void PromptDrawC(CHudSprite *spr, void *ctx) { g_g010Sink = 3; }

extern "C" __declspec(dllexport) void HarnessEntry(CHudSprite *s, CFont *font, const wchar_t *text, const CVec2 *pos,
                                                   const CVec2 *pivot, const CVec4 *colour, int a, int b, int c,
                                                   float height, int d, float maxWidth)
{
    s->SetPromptText(font, text, pos, pivot, colour, a, b, c, height, d, maxWidth);
}

#include "game/eventrequest.h"
extern "C" __declspec(dllexport) void HarnessEntryReset(CEventRequest *r) { r->Reset(); }
typedef void (CEventRequest::*PFN_Reset)();
PIN_METHOD(CEventRequest, Reset, PFN_Reset);

// ---- DrawFadeQuads (0x5DD40): called from the prompt draw callbacks with their locals; arguments here
// come from globals so the driver itself holds no vectors.
#include "core/vec4.h"
CVec4 g_colourWhite;
void Draw2DPoly(const CVec2 *corners, const CVec4 *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_g010Sink = (int)corners + (int)colour;
    g_g010Fp();
    g_g010Sink = (int)origin + (int)uvs + count;
}
void DrawFadeQuads(const CVec4 *base, const CVec2 *dir, const CVec2 *span, const CVec4 *from, const CVec4 *to,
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
    DrawFadeQuads(g_gqBase, g_gqDir, g_gqSpan, g_gqFrom, g_gqTo, g_gqOrigin, g_gqCorners, g_gqUvs, g_gqCount, g_gqFade);
}
extern "C" __declspec(dllexport) void HarnessEntryFade() { CallFade(); }
