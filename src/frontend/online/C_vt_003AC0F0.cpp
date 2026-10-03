// Online screen C_vt_003AC0F0 (config/tu_split.csv tu 267, 0xAB850-0xADFE0, .CRT$XCU segment 253:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"
#include "frontend/online/screens_online_004.h"     // CloseEntryWidgets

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

// FUNCTION: 0x000adf10 ?PromptCallbackA@@YAXDPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
// Completion callback of a lobby request (cdecl, passed by address): shows its result as a prompt.
void PromptCallbackA(char flag, void *user)
{
    const unsigned short *text;
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x52];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x53];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x000ac920 ?PromptCallbackB@@YAXDPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void PromptCallbackB(char flag, void *user)
{
    const unsigned short *text;
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x45];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x46];
    }
    FeSetPrompt(2, text, 0, false);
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
