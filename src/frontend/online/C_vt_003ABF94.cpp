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

// FUNCTION: 0x00094690 ?PollBlockPrompt@COnlineScreen3ABF94@@ (NONMATCHING only the `this` convention: the game takes this directly in EBX with no ebx push/pop, no ret N, called from the realigning Slot0 0x923F0; ours re-homes it on the stack (`push ebx; mov ebx,[esp+0xc]`, ret 4); the body is otherwise the same shape; tried: PromptCaller from HarnessEntry / via ALIGN_UNTRUSTED_CALL / with ALIGN_PROVIDER, this-copy local, name local first, m_state store before the sfx call. Same TU-wide this-register problem as PollBrowseInput 0x931B0)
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
            }
        }
        if (error == 0 && ready) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x44], 0xF, false);
            return;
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

// FUNCTION: 0x00094860 ?PollInvitePrompt0@COnlineScreen3ABF94@@ (NONMATCHING only the `this` convention: the game takes this directly in EBX with no ebx push/pop, no ret N, called from the realigning Slot0 0x923F0; ours re-homes it on the stack (`push ebx; mov ebx,[esp+0xc]`, ret 4); the body is otherwise the same shape; tried: PromptCaller from HarnessEntry / via ALIGN_UNTRUSTED_CALL / with ALIGN_PROVIDER, this-copy local, name local first, m_state store before the sfx call. Same TU-wide this-register problem as PollBrowseInput 0x931B0)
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
            }
        }
        if (error == 0 && ready) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x38], 0xF, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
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

// FUNCTION: 0x00094a30 ?PollInvitePrompt1@COnlineScreen3ABF94@@ (NONMATCHING only the `this` convention: the game takes this directly in EBX with no ebx push/pop, no ret N, called from the realigning Slot0 0x923F0; ours re-homes it on the stack (`push ebx; mov ebx,[esp+0xc]`, ret 4); the body is otherwise the same shape; tried: PromptCaller from HarnessEntry / via ALIGN_UNTRUSTED_CALL / with ALIGN_PROVIDER, this-copy local, name local first, m_state store before the sfx call. Same TU-wide this-register problem as PollBrowseInput 0x931B0)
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
            }
        }
        if (error == 0 && ready) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x3c], 0xF, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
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

// FUNCTION: 0x000944b0 ?PollUninvitePrompt@COnlineScreen3ABF94@@ (NONMATCHING only the `mov ecx,&g_widgetMgr.m_w0E70` before the BuddyTranslateError test: the game hoists it above the `jne` (success and fail both start with it; the ready==false path gets its own `mov ecx; jmp`), ours keeps it at the head of each block; EnterBrowse this reg is the TU-wide issue; tried: ready as if/else, ternary, &&, `if (!entry) ready=false`, error-int + `error==0 && ready` form, nested if)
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

// FUNCTION: 0x00094c00 ?PollInvitePrompt2@COnlineScreen3ABF94@@ (NONMATCHING only the `this` convention: the game takes this directly in EBX (no ebx push/pop, no ret N, called from the realigning Slot0 0x923F0); ours re-homes it on the stack; same TU-wide problem as PollBlockPrompt 0x94690, copied from its body)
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
            }
        }
        if (error == 0 && ready) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x40], 0xF, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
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

// FUNCTION: 0x00094f90 ?LobbyPromptCb7@@YAX_NPAVCOnlineScreen3ABF94@@@Z (NONMATCHING: only the `this` register of EnterBrowse (0x95430): the game passes the screen in EAX, ours in EDI. That is the TU-wide EnterBrowse convention problem (0x95430 itself differs the same way); pad and FeSetPrompt tail match (esc8))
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

// FUNCTION: 0x000931b0 ?PollBrowseInput@COnlineScreen3ABF94@@ (NONMATCHING body matches; the game takes `this` directly in EDI (only esi pushed), ours arrives in EAX and is copied (push edi; mov edi,eax). Same TU-wide `this` register problem as EnterBrowse; tried: ALIGN_UNTRUSTED_CALL, pointer-through-volatile caller, multi-call helper caller)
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
