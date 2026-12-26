// Front-end screen C_vt_003ABE24 (config/tu_split.csv tu 209, 0x7B730-0x7B970, .CRT$XCU segment 199:
// headers H1 H2 H3 H5 H4 H6). A message screen: title text, a button prompt bar and the shared widget.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x0007b8d0
// Rebuilds the prompt bar (prompt 7, style 5) with the two button names and shows the panel.
void ShowPromptBar()     // not static: the final link's /ORDER needs the name, LNK4037
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[0x8C4];                // +0x2310
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, true);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
}

// FUNCTION: 0x0007b730
bool C_vt_003ABE24::Activate()
{
    CONV_STACK_THIS();
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xBE3]);   // +0x2F8C
    ShowPromptBar();
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

static __forceinline void BackOut()
{
    g_feFade.m_result = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_fe_557838;
    g_feFade.m_phase = 4;
    PlayFeBackSound();
}

// FUNCTION: 0x0007b7c0 ?Slot0@C_vt_003ABE24@@
// esc375: matches with the back-out tail written twice (default arm and case 5) through the BackOut inline:
// constant registers are counted before identical tails merge, so the two copies give the game's EBX=0 / EDI=4
// (three copies, one per arm, don't merge: 87). Earlier notes: (constant registers only; the game holds 0 in EBX and 4 in EDI across the whole body (cmp byte [m_started],bl; push ebx; sub eax,edi; mov [phase],edi), ours uses immediates and test al,al; branch layout and call set-ups match once the answer switch has case 4 / default / case 5 in that order; tried: if-chain with ||, switch with fall-through default, header inline helpers PlayFeStartSound/PlayFeBackSound; Poll stand-in may differ in its clobber set from the real 0xCD2A0 (real callee not linked))
// The per-frame poll: while the prompt is up (phase 5), prompt answer 4 (accept) leaves the screen
// with the start jingle, 5 or the back button leaves it with the back cue.
void C_vt_003ABE24::Slot0()
{
    if (g_feFade.m_phase == 5) {
        switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
        case 4:
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            // fall through: the back button is polled too
        default:
            if (g_game.input.MenuBack(0))
                BackOut();
            break;
        case 5:
            BackOut();
            break;
        }
    }
}
