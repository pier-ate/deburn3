// Front-end screen C_vt_003ABEDC (g_screenMgr.m_s0D78, the message screen; config/tu_split.csv tu 183,
// 0x72810-0x72A30: headers H1 H2 H3 H5 H4 H6). Show (0x72600) is in screens_004.cpp.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/loadscreen.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/p17_fe.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "core/textbank.h"
#include "core/conv.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// esc66 (esc44 wrapper): Slot0's aligned body would take FeStartScreenForward 0x63A80's flag=DL away in the final link.
static __forceinline void MsgStartScreenForward(int result)
{
    FeStartScreenForward(&g_feFade, result, false);
}

// FUNCTION: 0x00072810 ?Slot0@C_vt_003ABEDC@@UAEXXZ
// h4l 27 -> MATCH: no `held` local, the flag and m_0c are read as members / global at every use (rule 5 of h2l), which gives
// `this` the first register. History before the match: esc394 122 -> 32: the `and esp,-8` frame is R7b's provider realign (no local: Slot0 calls >= 4 W callees), so the driver gives ALIGN_NEED to the SetHelp, Func_CCC90, Release and MenuBack stand-ins and calls Slot0 virtually, and the dead CONV_ALIGN_OBJ is gone (it added a `push ecx` local); SetHelp then keeps help=EBX and EBP is the button-id register as in the game; esc396 32 -> 27: the held arm reads the help string into a local and stores list.pos before text (the game's store order): the g_textBank load is no longer hoisted above the `je` (both arms now load it, ECX / EAX, as the game); left: a register rotation over the whole body (game this=ESI, text/Poll-4=EDI, button id=EBP; ours this=EBP, ESI, EDI) and ours pushes EDI with the others at entry (game after the phase test); esc396 tried: help load before the 0xC1 word store (43), local without pos-first (34 = pos-first alone), m_08 read after the button locals (31), `if (view->m_0c)` for `if (held)` (27); earlier tried: m_08 read before strings (32), list.pos stored before text (34), g_textBank escaped in the driver (34 -> 32, kept); earlier tried: CONV_ALIGN_NEED, CONV_ALIGN_OBJ, CVec4-holding SetPromptTexts stand-in (flips its convention))
// f9d: tools/regwebs.py shows the same webs on both sides, in other homes (this ESI / ours EBP; button id EBP / EDI;
// text and the constant 4 EDI / ESI): `this` is allocated first in the game and last in ours. Button ids in locals
// 37, text inline in the call 52, text read before `strings` 27, buttons declared first 31, if/else for the
// buttons 61.
// Per-frame update of the message screen (phase 5 only). While the fader flag is up it shows a
// one-line help instead of the prompt; otherwise it polls the prompt: button 4 leaves with the
// stored code, 5 or a back press leaves with the back cue.
void C_vt_003ABEDC::Slot0()
{
    CScreenView0D78 *view = (CScreenView0D78 *)this;
    g_widgetMgr.m_w0D80.Raw<bool>(0xAC) = view->m_0c;
    if (g_feFade.m_phase != 5)
        return;
    if (view->m_0c != g_feFade.m_19fd) {
        view->m_0c = g_feFade.m_19fd;
        if (view->m_0c) {
            g_widgetMgr.m_w0A98.Raw<short>(0x24) = 0xC1;
            const unsigned short *help = g_textBank->strings[0xC1];
            g_fe_46889C.list.pos = 0;   // esc396: pos stored before text keeps the g_textBank load in this arm
            g_fe_46889C.text = help;
            g_fe_46889C.list.count = 1;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[view->m_08];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[7].first <= 9)    // esc389: the game reads 0x3EBCD0 = [7] (prompt 7)
                button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
            if (g_promptButtons[7].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, true);
            g_widgetMgr.m_w0A98.Raw<int>(0x20) = 0;
            g_widgetMgr.m_w0D08.Release();
        }
    }
    if (view->m_0c)
        return;
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        MsgStartScreenForward(view->m_04);
        return;
    case 5:
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    default:
        if (!g_game.input.MenuBack(0))
            return;
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
}
