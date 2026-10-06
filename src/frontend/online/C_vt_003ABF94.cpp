// The online lobby screen C_vt_003ABF94 (config/tu_split.csv tu 247, 0x92160-0x95F10, .CRT$XCU
// segment 236: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feTextHeap
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "render/graphicsmgr.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB5A8.h"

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

// FUNCTION: 0x00095430 ?EnterBrowse@COnlineScreen3ABF94@@ (NONMATCHING: this now arrives in EAX like the game (esc29: stand-in conventions fixed); left: the game is entry-aligned (`push ecx` pad, then push esi/edi at entry), ours has no pad, so the push order and the Alloc argument registers differ. No driver caller gives it an aligned entry yet (alignscan: its callers 0x923F0/0x92B30/0x931B0 align at the call))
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
    CFeWidget *prompt = &g_widgetMgr.m_w0D80;  // released through the vtable (`call [edx+4]`)
    if (g_widgetMgr.m_w0D80.m_active)
        prompt->Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, style, 3);
}

extern const char g_lobbyRequestData[];         // 0x003830E0 (screens_C_vt_003ABE74.h)

// FUNCTION: 0x000921a0 ?Activate@COnlineScreen3ABF94@@ (NONMATCHING only the Func_D4700 argument set-up: game loads the buddy state into EAX, 6 into ECX, then `mov eax,0x105` after the compare and pushes ecx/eax (the same shape as 0x95430's, which keeps 0x105 in ESI); ours has state=ECX, style=EAX and `push 0x105`; everything else identical; tried: if/!= form, ternary (setcc), two full calls in an if/else)
// Makes this the current screen: the text buffers, the title widgets and the list, then either
// shows the sign-in-less prompt and connects to the buddy server (when not connected yet) or
// just browses.
bool COnlineScreen3ABF94::Activate()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    unsigned short *heap = g_feTextHeap;
    g_feTextHeap += 0x300 / 2;
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    *(unsigned short **)((char *)this + 0x138) = heap;
    m_textBase = 0x454;
    void *buf = g_feTextHeap;
    g_feTextHeap += 0x8A8 / 2;
    m_buf158 = buf;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1A]);
    g_widgetMgr.m_w0000.Open(0);
    int style = 6;
    if (g_buddyClient.m_state != BUDDYSTATE_6)
        style = 5;
    g_widgetMgr.m_w0D80.Func_D4700(0x105, style, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4BF0.Func_BAB00((int)m_buf158);
    m_view.pos = 0;
    m_view.count = 1;
    g_widgetMgr.m_w6078.Init(&m_view, &g_feListPivot, &g_feListAnchor, s_scrollHeight);
    g_widgetMgr.m_w0F40.Func_CD7F0();
    m_state = 2;
    g_fe_5559A4 = true;
    if (g_fe_55599C == 0)
        g_fe_55599C = g_feTexDict.Alloc(g_widgetMgr.m_w4BF0.m_layer + 1, g_fe_555994);
    g_widgetMgr.m_w4BF0.Func_BC3E0();
    m_150 = false;
    m_answer = false;
    m_answered = false;
    m_152 = false;
    if (!g_buddyClient.m_connected) {
        m_state = 0;
        const unsigned short *text = g_textBank->strings[0x60];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[3].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
        if (g_promptButtons[3].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(3, text, button1, button2, 1, false);
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        g_buddyClient.Connect(g_lobbyRequestData, g_netSession.m_lobby.m_gameList, (int)host, port);
        g_fe_5559A4 = false;
        if (g_fe_55599C) {
            g_feTexDict.Free(g_fe_55599C, g_widgetMgr.m_w4BF0.m_layer + 1);
            g_fe_55599C = 0;
        }
    }
    return true;
}

// FUNCTION: 0x00092e70 ?CloseBusyDialog@COnlineScreen3ABF94@@ (NONMATCHING: only the argument set-up order of the Func_CDDD0 call (game `mov ecx; xor al,al; push 0`, ours `push 0; xor al,al; mov ecx`): the ONL_CDDD0 stand-in in online_standins.h, shared)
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

// FUNCTION: 0x00093890 ?PollDialog4@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollDialog4()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// FUNCTION: 0x000938c0 ?PollPageInput@COnlineScreen3ABF94@@ (NONMATCHING block layout only, same as COnlineScreen3ABE14::State1: the original lays out the Right (CE140) arm, then the pad-hit CE080 arm, then the shared Play tail, then the Up arm (jmp back to Play); we place the Play tail after the Up arm; tried: hit variable + goto, goto into an `if (0)` block after the Right arm)
// The page list's navigation of the 0xF40 widget by the pads and the menu buttons; back closes the
// busy dialog.
void COnlineScreen3ABF94::PollPageInput()
{
    CONV_STACK_THIS();
    C_vt_003AB5A8 &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    bool hit = false;
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[0].pressed) {
            hit = true;
            break;
        }
    }
    if (hit) {
        w.Func_CE080();
    playBack:
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_race.input.MenuRight(0)) {
        w.Func_CE140();
        goto playBack;
    }
    if (g_race.input.MenuUp(0)) {
        w.Func_CE200();
        goto playBack;
    }
    if (g_race.input.MenuDown(0)) {
        w.Func_CE250();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_race.input.MenuAccept(0)) {
        w.Func_CF2E0(w.m_page.type, w.m_page.index);
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed12(0)) {
        w.Func_CDF80();
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_race.input.MenuPressed13(0)) {
        w.SelectPage2();
        g_sfx.PlayKbSelect();
        return;
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[14].pressed != 0;
        if (pressed) {
            w.SelectPage3();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[15].pressed != 0;
        if (pressed) {
            g_sfx.PlayKbSelect();
            w.SelectPage4();
            return;
        }
    }
    if (g_race.input.MenuBack(0)) {
        CloseBusyDialog();
        g_sfx.PlayKbDelete();
    }
}

// FUNCTION: 0x00093af0 ?PollDialog8@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollDialog8()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00095ee0 ?PollDialog14@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollDialog14()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 1) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// FUNCTION: 0x00094690 ?PollBlockPrompt@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollBlockPrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool ready = false;
        if (entry) {
            ready = BuddyRosterIsBlocked(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)PromptCallbackB;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiBlockEx(g_buddyClient.m_ref, m_name, 2, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x44], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
        } else if (result == 0) {
            g_sfx.Func_141440();
            EnterBrowse();
        } else
            return;
        g_widgetMgr.m_w0E70.Func_CCC90();
    }
}

// FUNCTION: 0x00094860 ?PollInvitePrompt0@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollInvitePrompt0()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool ready = false;
        if (entry) {
            ready = BuddyRosterIsInvited(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)LobbyPromptCb3;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiBlockEx(g_buddyClient.m_ref, m_name, 0, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x38], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x00094a30 ?PollInvitePrompt1@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollInvitePrompt1()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool ready = false;
        if (entry) {
            ready = BuddyRosterIsInvited(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)LobbyPromptCb4;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiBlockEx(g_buddyClient.m_ref, m_name, 1, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x3c], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            g_sfx.Func_141440();
            EnterBrowse();
        }
    }
}

// FUNCTION: 0x000942b0 ?PollMarkPrompt@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollMarkPrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool ready;
        if (!entry)
            ready = false;
        else
            ready = BuddyRosterFlag(entry) == 1;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        if (!ready) {
            g_buddyClient.m_F0Done = (BuddyDoneT)LobbyPromptCb0;
            g_buddyClient.m_F0User = this;
            if (BuddyTranslateError(BuddyApiNamedRequest(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient)) == 0) {
                entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
                if (entry)
                    BuddyRosterSetMark(entry, 0);
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x48], 0xF, false);
                return;
            }
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x4A], 0, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4A], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x000944b0 ?PollUninvitePrompt@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollUninvitePrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool ready;
        if (!entry)
            ready = false;
        else
            ready = BuddyRosterFlag(entry) == 1;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        if (ready) {
            g_buddyClient.m_F8Done = (BuddyDoneT)LobbyPromptCb1;
            g_buddyClient.m_FC = (int)this;
            if (BuddyTranslateError(BuddyApiUninvite(g_buddyClient.m_ref, m_name, BuddyF8Callback, &g_buddyClient)) == 0) {
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0xc2c], 0xF, false);
                return;
            }
            g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
            FeSetPrompt(2, g_textBank->strings[0xc2e], 0, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0xc2e], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x00094c00 ?PollInvitePrompt2@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollInvitePrompt2()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool ready = false;
        if (entry) {
            ready = BuddyRosterIsInvited(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)LobbyPromptCb5;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiBlockEx(g_buddyClient.m_ref, m_name, 3, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x40], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            g_sfx.Func_141440();
            EnterBrowse();
        }
    }
}

// The result prompts of lobby requests: leave the previous dialog and ask `ok ? yes : no`.
// Each branch makes its own FeSetPrompt call; the compiler tail-merges the two inlined copies, which gives the
// game's register choice in the shared tail (esc8; one call after the if/else does not match).
// FUNCTION: 0x00094e90 ?LobbyPromptCb0@@YAX_NPAX@Z
void LobbyPromptCb0(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x49], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4a], 0, false);
    }
}

// FUNCTION: 0x00094f10 ?LobbyPromptCb1@@YAX_NPAX@Z
void LobbyPromptCb1(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0xc2d], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0xc2e], 0, false);
    }
}

// FUNCTION: 0x00095010 ?LobbyPromptCb3@@YAX_NPAX@Z
void LobbyPromptCb3(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x39], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
    }
}

// FUNCTION: 0x00095090 ?LobbyPromptCb4@@YAX_NPAX@Z
void LobbyPromptCb4(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3d], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
    }
}

// FUNCTION: 0x00095110 ?LobbyPromptCb5@@YAX_NPAX@Z
void LobbyPromptCb5(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x41], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
    }
}

// FUNCTION: 0x00095190 ?LobbyGameInfoCb@@YA_N_NPBDHHH0IPAVCOnlineScreen3ABF94@@@Z (NONMATCHING the game has no frame (no push ebp/and esp, flags/ok read straight from [esp+N], bl=flags bit 4, edi holds the prompt text into one shared SetPromptTexts tail); ours becomes an `and esp,-8` provider (ebp frame, push ecx) because the shared ONL_ALIGNED_CALLEE stand-ins (CCC90, CDDD0, EnterBrowse) make >= 4 W callees, so everything shifts; tried: ternary/nested-if/goto-to-shared-prompt shapes; alignscan says the game function is not aligned)
// The lobby's answer for a game lookup: shows an error prompt, or stores the host and session ids in
// the screen and moves it to its next state.
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB,
                     unsigned flags, COnlineScreen3ABF94 *screen)
{
    const unsigned short *text;
    bool alt = (flags >> 4) & 1;
    if (!ok) {
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        goto errorPrompt;
    }
    if (userId != 0) {
        if (alt) {
            if (!g_graphicsManager.m_pal50) {
                g_widgetMgr.m_w0E70.Func_CCC90();
                text = g_textBank->strings[0xB28];
                goto prompt;
            }
        } else if (g_graphicsManager.m_pal50) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            text = g_textBank->strings[0xB27];
            goto prompt;
        }
        if (userId > 0) {
            strncpy(screen->m_hostName, name, 0x20);
            screen->m_userId = userId;
            screen->m_sessionId = sessionId;
            if (g_fe_57BD1C) {
                if (g_netSession.m_lobby.m_userId == userId) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    screen->EnterBrowse();
                    return true;
                }
                g_netSession.Func_1B7CC0();
                g_netSession.m_lobby.Func_1BAF70();
            }
            if (!flagB) {
                screen->m_34 = false;
                screen->m_state = 5;
                return true;
            }
            screen->m_state = 6;
            g_widgetMgr.m_w0E70.Func_CCC90();
            C_vt_003AB5A8 &panel = g_widgetMgr.m_w0F40;
            panel.Func_CDDD0(true, 0);
            panel.m_3208 = 0xC43;
            panel.Func_CED80(panel.m_18 ^ panel.m_19, panel.m_1A, panel.m_1B);
            panel.Raw<int>(0x320C) = 0x11;
            panel.SetText(g_textBank->strings[0x9AA], true);
            return true;
        }
    }
    if (sessionId > 0) {
        strncpy(screen->m_hostName, g_lobbyRequestData, 0x20);
        screen->m_sessionId = sessionId;
        screen->m_34 = false;
        g_fe_557A68 = 0x1F;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return true;
    }
errorPrompt:
    g_widgetMgr.m_w0E70.Func_CCC90();
    text = g_textBank->strings[0x2B];
prompt:
    FeSetPrompt(2, text, 0, false);
    return true;
}

// FUNCTION: 0x00095e60 ?LobbyPromptCb6@@YAX_NPAX@Z
void LobbyPromptCb6(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x93], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x94], 0, false);
    }
}

// FUNCTION: 0x00094df0 ?LobbyPromptCb2@@YAX_NPAVCOnlineScreen3ABF94@@@Z
void LobbyPromptCb2(bool ok, COnlineScreen3ABF94 *screen)
{
    screen->m_answer = ok;
    screen->m_answered = true;
    if (screen->m_state == 10) {
        if (ok) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x4c], 0, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x4d], 0, false);
        }
    }
}

// FUNCTION: 0x00094f90 ?LobbyPromptCb7@@YAX_NPAVCOnlineScreen3ABF94@@@Z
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

// FUNCTION: 0x000931b0 ?PollBrowseInput@COnlineScreen3ABF94@@ (NONMATCHING: `this` now arrives directly in EDI like the game (esc29: driver). Left: the game keeps ESI (MenuAccept\'s this) saved to every exit, ours shrink-wraps it (`pop esi` right after the MenuAccept test); ltcg-matching.md "does *not* shrink-wrap", unsolved; tried a named `CInput *in` local)
void COnlineScreen3ABF94::PollBrowseInput()
{
    if (g_race.input.MenuAccept(0) && !m_entries[m_pos].enabled) {
        g_sfx.Func_141440();
        Func_932B0();
        return;
    }
    if (g_race.input.MenuBack(0)) {
        EnterBrowse();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_race.input.MenuUp(0) && m_pos != 0) {
        m_pos--;
        return;
    }
    if (g_race.input.MenuDown(0) && (int)m_pos + 1 < (int)m_count)
        m_pos++;
}
