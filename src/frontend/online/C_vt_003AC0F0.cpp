// Online screen C_vt_003AC0F0 (config/tu_split.csv tu 267, 0xAB850-0xADFE0, .CRT$XCU segment 253:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"
#include "frontend/online/screens_online_004.h"     // CloseEntryWidgets
#include "frontend/fescreen.h"

// FUNCTION: 0x000ab9c0 ?Slot0@COnlineScreen3AC0F0@@UAEXXZ
// The per-frame state machine; only runs while the front end is in phase 5.
void COnlineScreen3AC0F0::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (m_state == STATE_LEAVE) {
        if (g_widgetMgr.m_w0E70.Poll(0, g_netSession.IsGameOwner() ? false : true) == 0) {
            g_feFlag_55927F = false;
            g_fe_557A68 = 3;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
        }
        return;
    }
    switch (m_state) {
    case STATE_0:
        Func_AC170();
        break;
    case STATE_MENU:
        Func_AC440();
        break;
    case STATE_2:
        PollTab2();
        break;
    case 3:
        Func_ABB90();
        break;
    case STATE_5:
        Func_AC9A0();
        break;
    case STATE_7:
        Func_AC760();
        break;
    case STATE_4:
        PollPrompt4();
        break;
    }
}

// FUNCTION: 0x000abb20 ?PollPrompt4@COnlineScreen3AC0F0@@
// State 4 (a prompt is up): accepting it rebuilds the menu.
void COnlineScreen3AC0F0::PollPrompt4()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        BuildMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000abd70 ?CloseWidgets@COnlineScreen3AC0F0@@
// Back to state 0: closes the widgets and shows the persona list again.
void COnlineScreen3AC0F0::CloseWidgets()
{
    m_state = STATE_0;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_fe_554954) {
            g_feTexDict.Free(g_fe_554954, g_widgetMgr.m_w4A10.m_layer);
            g_fe_554954 = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w49D0.Func_ECA20(&g_feTextBoxPos, &g_feTextBoxSize, &g_feTextBoxAlign, m_18);
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// FUNCTION: 0x000ac720 ?PollTab2@COnlineScreen3AC0F0@@
void COnlineScreen3AC0F0::PollTab2()
{
    if (PromptState() == 2) {
        if (g_race.input.MenuAccept(0)) {
            BuildMenu();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x000adf90 ?AddItem@COnlineScreen3AC0F0@@
// Appends an entry (this EAX, textId ESI, value and enabled flag on the stack).
void COnlineScreen3AC0F0::AddItem(int value, bool enabled, int textId)
{
    CMenuItem *item = &m_items[m_numItems];
    item->text = g_textBank->strings[textId];
    item->enabled = enabled;
    item->highlight = false;
    m_values[m_numItems] = value;
    m_numItems++;
}

// FUNCTION: 0x000adf10 ?PromptCallbackA@@YAXDPAX@Z
// Completion callback of a lobby request (cdecl, passed by address): shows its result as a prompt.
// One FeSetPrompt per branch: the inlined copies are tail-merged (esc8).
void PromptCallbackA(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
}

// FUNCTION: 0x000ac920 ?PromptCallbackB@@YAXDPAX@Z
void PromptCallbackB(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x45], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
    }
}

// FUNCTION: 0x000adee0 ?ResumeFromState3@COnlineScreen3AC0F0@@
// State 3 goes back to the menu and shows the g_widgetMgr+0xF40 widget.
void COnlineScreen3AC0F0::ResumeFromState3()
{
    if (m_state == STATE_3) {
        m_state = STATE_MENU;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    }
}
