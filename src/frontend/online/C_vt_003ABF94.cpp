// The online lobby screen C_vt_003ABF94 (config/tu_split.csv tu 247, 0x92160-0x95F10, .CRT$XCU
// segment 236: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "net/netsession_min.h"

// FUNCTION: 0x00092160 ?AddEntry@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::AddEntry(int textId, int value, bool enabled)
{
    SEntry *entry = &m_entries[m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->enabled = enabled;
    m_values[m_numEntries] = value;
    m_numEntries++;
}

// The list's scroll bar height (a dynamically initialised value, 0x56E4C0).
static float s_scrollHeight = (float)kScreenWidth * 0.0f;

// FUNCTION: 0x00095430 ?EnterBrowse@COnlineScreen3ABF94@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF94::EnterBrowse()
{
    m_state = 2;
    if (!g_widgetMgr.m_w4BF0.m_active)
        g_widgetMgr.m_w4BF0.Func_BAB00((int)m_buf158);
    g_fe_5559A4 = true;
    if (g_fe_55599C == 0)
        g_fe_55599C = g_feTexDict.Alloc(g_widgetMgr.m_w4BF0.m_layer + 1, g_fe_555994);
    g_widgetMgr.m_w4BF0.Func_BC3E0();
    if (g_widgetMgr.m_w0C8C.m_active)
        g_widgetMgr.m_w0C8C.Func_E3980();
    if (!g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Init(&m_view, &g_feListPivot, &g_feListAnchor, s_scrollHeight);
    int style = 6;
    if (g_buddyClient.m_state != BUDDYSTATE_6)
        style = 5;
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, style, 3);
}

// FUNCTION: 0x00092e70 ?CloseBusyDialog@COnlineScreen3ABF94@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF94::CloseBusyDialog()
{
    switch (m_state) {
    case 7:
    case 9:
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        EnterBrowse();
        break;
    }
}

// FUNCTION: 0x00093890 ?PollDialog4@COnlineScreen3ABF94@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF94::PollDialog4()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// FUNCTION: 0x00093af0 ?PollDialog8@COnlineScreen3ABF94@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF94::PollDialog8()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00095ee0 ?PollDialog14@COnlineScreen3ABF94@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF94::PollDialog14()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 1) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// The result prompts of lobby requests: leave the previous dialog and ask `ok ? yes : no`.
// FUNCTION: 0x00094e90 ?LobbyPromptCb0@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb0(bool ok, void *user)
{
    const unsigned short *text;
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x49];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x4a];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x00094f10 ?LobbyPromptCb1@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb1(bool ok, void *user)
{
    const unsigned short *text;
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0xc2d];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0xc2e];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x00095010 ?LobbyPromptCb3@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb3(bool ok, void *user)
{
    const unsigned short *text;
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x39];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x3a];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x00095090 ?LobbyPromptCb4@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb4(bool ok, void *user)
{
    const unsigned short *text;
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x3d];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x3e];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x00095110 ?LobbyPromptCb5@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb5(bool ok, void *user)
{
    const unsigned short *text;
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x41];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x42];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x00095e60 ?LobbyPromptCb6@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb6(bool ok, void *user)
{
    const unsigned short *text;
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x93];
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        text = g_textBank->strings[0x94];
    }
    FeSetPrompt(2, text, 0, false);
}

// FUNCTION: 0x00094df0 ?LobbyPromptCb2@@YAX_NPAVCOnlineScreen3ABF94@@@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb2(bool ok, COnlineScreen3ABF94 *screen)
{
    screen->m_answer = ok;
    screen->m_answered = true;
    if (screen->m_state == 10) {
        const unsigned short *text;
        if (ok) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            text = g_textBank->strings[0x4c];
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            text = g_textBank->strings[0x4d];
        }
        FeSetPrompt(2, text, 0, false);
    }
}

// FUNCTION: 0x00094f90 ?LobbyPromptCb7@@YAX_NPAVCOnlineScreen3ABF94@@@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: cb(ok, user) takes two stack args and its address is taken in aligned mode); left: FeSetPrompt register choice/scheduling, shared by all its inliners: the game zeroes button2 (ECX) before button1 (declaring button2 first in FeSetPrompt fixes that) and loads `this`=0x550DA0 into ECX before `xor al,al; push 2`, and uses EDX for the else-branch text-bank load)
void LobbyPromptCb7(bool ok, COnlineScreen3ABF94 *screen)
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (ok) {
        screen->EnterBrowse();
        return;
    }
    FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
}
