// Harness driver for src/render/eatrax.cpp (run with eatrax.twod.cpp and eatrax.texdict.cpp).
// Call sites: 0x163B1 InitEATraxSprite (sprite from AllocSprite in EDI), 0x16C77 CB3EATraxDisplay::Render
// (mov esi,0x45BAD0); DrawEATrax is the sprite's draw callback (cdecl through a pointer).
#include "core/inobject.h"
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

CB3EATraxDisplay g_eaTraxDisplay;
// The game takes the HUD dictionary pointer's address somewhere, so stores may alias it.
CTexDict **volatile g_pinHudTextures = &g_hudTextures;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
// The screen metrics sit in a mode structure whose address the game takes (load order in 0x2EB50).
void *volatile g_scrEsc[] = { &g_graphicsManager.m_displayWidth, &g_graphicsManager.m_displayHeight, &g_graphicsManager.m_safeAreaRight, &g_graphicsManager.m_safeAreaLeft, &g_graphicsManager.m_safeAreaTop };
#define g_timeNow IN_OBJECT(g_game, 0x7060, volatile float *)  // 0x004AE200

static void (*volatile g_fp)();
int g_viewSink[4];

// 0x1C67D0: this in ECX, first in EAX (both copied to EDI/ESI), count on the stack, ret 4.
// The body is free; only the interface matters: firstPool used first (EAX), `this` handed to a
// pinned thiscall (ECX), count pinned to the stack, and a real call's clobbers.
struct CViewTouch { int n; void Touch(CSpriteView *v); };
void CViewTouch::Touch(CSpriteView *v) { n += v->numPools; g_fp(); }
typedef void (CViewTouch::*PFN_Touch)(CSpriteView *);
PIN_METHOD(CViewTouch, Touch, PFN_Touch);

// esc676: CSpriteView::Render = the real render2d_006.cpp body (r2d6 case file).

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
