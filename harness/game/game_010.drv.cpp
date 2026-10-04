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
