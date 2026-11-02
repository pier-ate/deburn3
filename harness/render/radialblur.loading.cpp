// Stand-ins and globals for RenderLoadingFrame (0x2F650, src/render/radialblur.cpp), shaped for the originals'
// conventions (as b3_app_discerror.screen.cpp / b3_game_gameobj.update.cpp). HudFontTextWidth and DrawFontString
// are the real ones (render2d_005, included by radialblur.init.cpp).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"

static void (*volatile g_ldFp)();
static volatile int g_ldS[4];

CB3Game g_game;                         // 0x004A71A0 (b2CE62; input at +0x706C = 0x004AE20C)
bool g_fe_5A3749;                       // 0x005A3749
struct CFont;
CFont *g_font;                          // 0x004D6180
bool g_loadingFrameDrawn;               // 0x004D6B30
// The game writes these elsewhere.
// esc329: re-escaped g_loadingFrameDrawn, g_fe_5A3749 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_ldEscape[] = { &g_game, &g_font, &g_loadingFrameDrawn, &g_fe_5A3749 };

// 0x21A50 CInput::Poll: this=EDI. Like the game's: PollDevices (0x1B57E0, this=EDI) first, then the rest on the
// same this.
// Shaped like the real ones (profile_003 / cg1_input_pad): the loops keep their pointers and counters in
// ESI/EBX/EBP, this stays in EDI, and Poll tail-calls Update (0x18170, this=EAX).
void CInput::PollDevices()
{
    for (int i = 0; i < kNumPads; i++) {
        if (active[i])
            g_ldFp();
    }
    g_ldS[0] = numActive;
}
void CInput::Update() { g_ldS[2] = numActive; }
void CInput::Poll()
{
    PollDevices();
    for (int i = 0; i < kNumPads; i++) {
        g_ldS[i & 3] = i;
        g_ldFp();
    }
    Update();
}

// 0x3D9E0 CGraphicsManager::RenderWater: this=ESI, pass=EDI (both arrive directly).
void CGraphicsManager::RenderWater(int pass)
{
    g_ldFp();
    if (pass == 0) {
        g_ldS[1] = m_trailPS;
        g_ldFp();
    }
    m_screenBlurPS = m_trailVS;
    g_ldFp();
    g_ldS[2] = pass + m_screenBlurPS2;
}

// 0x1C7EC0 DrawFeColouredQuad: corners=EAX, origin/count/colours on the stack (caller pops).
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{ ASM_OPAQUE();
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(colours);
    ALIGN_NEED();
    g_ldS[3] = (int)corners; g_ldFp(); g_ldS[3] = (int)origin + (int)colours + count;
}

// 0x2F650 is called from two other units (0x77B96, 0x156465): a standard stdcall.
void __stdcall RenderLoadingFrame(float progress);
PIN_FUNC(RenderLoadingFrame);
