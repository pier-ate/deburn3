// Harness driver for src/render/eatrax.cpp (run with eatrax.twod.cpp and eatrax.texdict.cpp).
// Call sites: 0x163B1 InitEATraxSprite (sprite from AllocSprite in EDI), 0x16C77 CB3EATraxDisplay::Render
// (mov esi,0x45BAD0); DrawEATrax is the sprite's draw callback (cdecl through a pointer).
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

CB3EATraxDisplay g_eaTraxDisplay;
// The game takes the HUD dictionary pointer's address somewhere, so stores may alias it.
CTexDict **volatile g_pinHudTextures = &g_hudTextures;
CFont  *g_font;
int g_screenWidth, g_screenHeight, g_safeAreaRight, g_safeAreaLeft, g_safeAreaTop;
// The screen metrics sit in a mode structure whose address the game takes (load order in 0x2EB50).
void *volatile g_scrEsc[] = { &g_screenWidth, &g_screenHeight, &g_safeAreaRight, &g_safeAreaLeft, &g_safeAreaTop };
volatile float g_timeNow;

static void (*volatile g_fp)();
int g_viewSink[4];

// 0x1C67D0: this in ECX, first in EAX (both copied to EDI/ESI), count on the stack, ret 4.
// The body is free; only the interface matters: firstPool used first (EAX), `this` handed to a
// pinned thiscall (ECX), count pinned to the stack, and a real call's clobbers.
struct CViewTouch { int n; void Touch(CSpriteView *v); };
void CViewTouch::Touch(CSpriteView *v) { n += v->numPools; g_fp(); }
typedef void (CViewTouch::*PFN_Touch)(CSpriteView *);
PIN_METHOD(CViewTouch, Touch, PFN_Touch);

void CSpriteView::Render(int firstPool, int count)
{
    CONV_STACK(count);
    g_viewSink[0] = firstPool;
    ((CViewTouch *)this)->Touch(this);
    g_viewSink[1] = count;
}

// 0x1C6850 AllocSprite (this ECX, pool EAX, parent pushed): only its result matters here.
CEATraxSprite *(*g_allocHook)(int);

void (*g_alignHook)(CVec4 *);

// The game's callers keep the stack 8-byte aligned all the way down from an aligned frame, which
// lets LTCG drop the callees' `and esp` realignment (0x2EB50 has an EBP frame without it). R7b (esc5):
// a caller confers that only as a "provider" (four aligned callees), hence ALIGN_PROVIDER().
void RenderAligned()
{
    ALIGN_PROVIDER();
    g_eaTraxDisplay.Render();
}

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    if (which == 0) {
        CEATraxSprite *spr = g_allocHook(0);
        g_eaTraxDisplay.m_sprite = spr;
        InitEATraxSprite(spr);
        g_eaTraxDisplay.m_lastTime = g_timeNow;
    } else if (which == 1) {
        RenderAligned();
    } else {
        CEATraxSprite *spr = g_eaTraxDisplay.m_sprite;
        spr->draw(spr, &spr->info);
    }
}
