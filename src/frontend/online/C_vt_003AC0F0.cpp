// Online screen C_vt_003AC0F0 (config/tu_split.csv tu 267, 0xAB850-0xADFE0, .CRT$XCU segment 253:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"
#include "frontend/online/screens_online_004.h"     // CloseEntryWidgets
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feTextHeap
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABE14.h"     // OnlineShowPrompt
#include "frontend/online/screens_C_vt_003ABF34.h"     // OnlineIsController
#include "frontend/online/screens_C_vt_003ABF94.h"     // LobbyPromptCb0

// The fields OnlineFriendsActivate fills (COnlineScreen3AC0F0 keeps them as padding).
struct CFriendsScreenView
{
    char     m_pad00[0xcf4];
    UTF16   *m_names[10];               // +0xCF4 the persona names, 0x10 characters each
    UTF16   *m_extra[10];               // +0xD1C
    UTF16   *m_d44;                     // +0xD44 0x10 characters
    UTF16   *m_d48;                     // +0xD48 0x20 characters
};

// FUNCTION: 0x000ab850 ?OnlineFriendsActivate@@YA_NPAX@Z (NONMATCHING all of it matches except the m_nameList count store (game: movzx eax,byte; mov [..+0xca6],ax then mov eax,esi; ours movzx cx,byte with mov eax,esi first) and the g_textBank load registers that follow (game ecx/edx/eax); tried: unsigned char/int/unsigned short/(unsigned short) count forms, pos/count store order)
// Makes the friends screen the current one: text buffers for the persona list, the title widgets
// and the first screen state (this=EAX, no stack arguments).
bool OnlineFriendsActivate(void *screen)
{
    COnlineScreen3AC0F0 *self = (COnlineScreen3AC0F0 *)screen;
    CFriendsScreenView *view = (CFriendsScreenView *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    int n = 0;
    do {
        UTF16 *text = g_feTextHeap;
        g_feTextHeap += 0x10;
        view->m_names[n] = text;
        text = g_feTextHeap;
        g_feTextHeap += 0x10;
        view->m_extra[n] = text;
        n++;
    } while (n < 10);
    UTF16 *text = g_feTextHeap;
    g_feTextHeap += 0x10;
    view->m_d44 = text;
    text = g_feTextHeap;
    g_feTextHeap += 0x20;
    view->m_d48 = text;
    for (int i = 0; i < g_fe_57C390; i++)
        Utf8ToUnicode((const char *)&g_netSession + 0x9970 + (unsigned char)i * 16, view->m_names[i], 0x10);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
    self->Func_ACB90();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    int count = g_fe_57C390;
    self->m_nameList.count = count;
    self->m_nameList.pos = 0;
    self->m_state = COnlineScreen3AC0F0::STATE_0;
    self->CloseWidgets();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x2AF]);
    return true;
}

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

// The online player's navigation flags (g_onlinePlayers[g_onlineActivePlayer], stride 0x188):
// only the ones the persona list reads.
struct COnlineNavView
{
    char  m_pad00[0x28];
    short m_up;                         // +0x28
    char  m_pad2a[0x34 - 0x2a];
    short m_down;                       // +0x34
    char  m_pad36[0x40 - 0x36];
    short m_accept;                     // +0x40
    char  m_pad42[0x58 - 0x42];
    short m_back;                       // +0x58
    char  m_pad5a[0x88 - 0x5a];
    short m_home;                       // +0x88
};

// FUNCTION: 0x000ac170 ?Func_AC170@COnlineScreen3AC0F0@@
// State 0: the persona list. Up/down move the cursor (CSfxPlayer's vertical cue is expanded at
// both sites), accept copies the persona's name and builds the menu, back/home leave the screen.
void COnlineScreen3AC0F0::Func_AC170()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    C_vt_003AB590 &bar = g_widgetMgr.m_w4A10;
    if (!bar.m_active) {
        bar.m_active = true;
        bar.m_0B = false;
        bar.Raw<CFeListPos *>(0x0C) = &m_nameList;
        bar.Raw<int>(0x18) = -1;
        bar.Raw<int>(0x1C) = 1;
        bar.Raw<void *>(0x10) = g_widgetMgr.m_w49D0.m_0c;
    }
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        Func_ACB90();
    if (nav->m_up && m_nameList.pos) {
        m_nameList.pos--;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
    if (nav->m_down && m_nameList.pos + 1 < m_nameList.count) {
        m_nameList.pos++;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    } else if (nav->m_accept) {
        PlayFeStartSound();
        strncpy(m_name, (const char *)&g_netSession + 0x9970 + (unsigned char)m_nameList.pos * 16, 0x10);
        BuildMenu();
    }
    if (nav->m_back)
        OnlineScreenBack(3);
    else if (nav->m_home) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac440 ?Func_AC440@COnlineScreen3AC0F0@@
// State 1: the persona's menu. Up/down move the cursor; accept runs the entry's action (block /
// text / report prompts, or leaves with a result code); back returns to the persona list.
void COnlineScreen3AC0F0::Func_AC440()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    if (!m_name[0]) {
        CloseWidgets();
        return;
    }
    if (nav->m_up && m_menuList.pos) {
        m_menuList.pos--;
        return;
    }
    if (nav->m_down && m_menuList.pos + 1 < m_menuList.count) {
        m_menuList.pos++;
        return;
    }
    if (nav->m_accept && !m_items[m_menuList.pos].enabled) {
        g_sfx.Func_141440();
        switch (m_values[m_menuList.pos]) {
        case 0:
            m_state = STATE_2;
            if (g_buddyClient.Block(m_name, (BuddyDoneT)PromptCallbackA, this) == 0)
                FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
            else
                FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
            return;
        case 1:
            m_state = STATE_7;
            FeSetPrompt(7, g_textBank->strings[0x43], 5, false);
            return;
        case 2:
            m_state = STATE_3;
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 1);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            return;
        case 3:
            g_fe_557A68 = 0x2C;
            break;
        case 4:
            m_state = STATE_5;
            FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
            return;
        case 5:
            g_fe_557A68 = 0x2A;
            break;
        default:
            return;
        }
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    } else if (nav->m_back) {
        CloseWidgets();
    } else if (nav->m_home) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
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

// FUNCTION: 0x000add60 ?Func_ADD60@COnlineScreen3AC0F0@@
// State 3 resume with the entered text: sends it to the buddy being looked at and waits on the
// result prompt (state 4); an empty text rebuilds the menu.
void COnlineScreen3AC0F0::Func_ADD60()
{
    if (m_state == STATE_3) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            char text[200];
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_4;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            BuildMenu();
        }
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

// FUNCTION: 0x000ac760 ?Func_AC760@COnlineScreen3AC0F0@@ (NONMATCHING the game hoists mov ecx,&g_widgetMgr.m_w0E70 above the BuddyTranslateError branch (both prompt arms start with it) and reaches the failure prompt from the null/not-blocked paths through a `mov ecx; jmp` stub; ours keeps the mov in the failure arm and jumps to it directly (+ the order of the following ops); the `blocked` bool living in the parameter slot ([esp+14h]) IS reproduced by using it in the final condition; tried: gotos to a fail label, nested if, error preset to 1, else-arm form, outer bool)
// State 7 (a lobby prompt is up): accepting it tries to block the buddy, back/other keys return to
// the menu. The start-cue helper of CSfxPlayer is expanded here (0x141440's body).
void COnlineScreen3AC0F0::Func_AC760()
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
        bool blocked = false;
        if (entry) {
            blocked = BuddyRosterIsBlocked(entry) == 1;
            if (blocked) {
                g_buddyClient.m_blockDone = (BuddyDoneT)PromptCallbackB;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiBlockEx(g_buddyClient.m_ref, m_name, 2, BuddyBlockCallback, &g_buddyClient));
            }
        }
        if (error == 0 && blocked) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x44];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[0x46];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
    } else {
        if (result == 5)
            g_sfx.Func_141480();
        else if (result == 0)
            g_sfx.Func_141440();
        else
            return;
        m_state = STATE_MENU;
        BuildMenu();
    }
}

// FUNCTION: 0x000ac9a0 ?Func_AC9A0@COnlineScreen3AC0F0@@
// State 5 (a request prompt is up): accepting it sends the request for the persona (the result
// prompt is shown by the buddy callback), back/other keys return to the menu. The start-cue helper
// of CSfxPlayer is expanded in the accept arm.
void COnlineScreen3AC0F0::Func_AC9A0()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, !OnlineIsController());
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_F0Done = (BuddyDoneT)LobbyPromptCb0;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiNamedRequest(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
            if (entry)
                BuddyRosterSetMark(entry, error);
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x4A];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
        }
    } else if (result == 0) {
        g_sfx.Func_141440();
        BuildMenu();
    } else if (result == 5) {
        BuildMenu();
        g_sfx.Func_141480();
    }
}
