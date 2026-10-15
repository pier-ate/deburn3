// The online prompt screen C_vt_003ABE14 (g_screenMgr+0x6DF4) (config/tu_split.csv tu 271,
// 0xAF7B0-0xB0460, .CRT$XCU segment 256: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE14.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/menuflow.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "cg1/buddyclient.h"
#include "frontend/screenmgr.h"

// FUNCTION: 0x000af960 ?Slot0@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    switch (m_state) {
    case 0:
        State0();
        break;
    case 1:
        State1();
        break;
    case 2:
        PollAccept();
        break;
    case 4:
        State4();
        break;
    case 3:
        State3();
        break;
    case 5:
        PollPrompt();
        break;
    }
}

// FUNCTION: 0x000af7b0 ?Activate@COnlineScreen3ABE14@@
// Makes the screen current and builds the prompt: the title, the widgets, and a one- or
// four-button menu (one when the selected buddy's row is of kind 1).
bool COnlineScreen3ABE14::Activate()
{
    CONV_STACK_THIS();
    BuddyApiRefT *tmp7;
    CMenuItem *tmp5;
    SetCurrentScreen(this);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1A]);
    char single = false;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    BuddyRosterT *entry;
    {
        tmp7 = g_buddyClient.m_ref;
        entry = BuddyApiFind(tmp7, (char *)&g_menuFlow + 0x71E);
    }
    if (entry) {
        single = (BuddyRosterKind(entry) == 1);
    }
    if (single) {
        m_list.pos = 0;
        {
            CMenuItem *tmp1;
            m_list.count = 1;
            CMenuItem *c0 = m_items;
            c0[0].text = g_textBank->strings[0x2F];
            {
                tmp1 = ((CMenuItem *)c0);
            }
            {
                tmp5 = c0;
                tmp1[0].enabled = false;
                ((CMenuItem *)tmp5)[0].highlight = false;
            }
        }
    } else {
        m_list.pos = 1;
        m_list.count = 4;
        m_items[1].text = g_textBank->strings[0x2E];
        m_items[1].enabled = false;
        CMenuItem *tmp2 = m_items;
        m_items[1].highlight = false;
        tmp2[0].text = g_textBank->strings[0x2F];
        tmp2 = m_items;
        m_items[0].highlight = tmp2[0].enabled = false;
        m_items[2].text = g_textBank->strings[0x1F];
        m_items[2].enabled = false;
        m_items[2].highlight = false;
        m_items[3].text = g_textBank->strings[0x42B];
        m_items[3].enabled = false;
        m_items[3].highlight = false;
    }
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, 172.0f, false);
    g_widgetMgr.m_w5A80.Func_BC4F0((char *)&g_menuFlow + 0x71E, (char *)&g_menuFlow + 0x7F6,
                                   (char *)&g_menuFlow + 0x72E);
    m_state = 0;
    return true;
}

// FUNCTION: 0x000afcd0 ?State0@COnlineScreen3ABE14@@
// State 0 (the menu is shown): accept runs the highlighted entry (1 opens the page list, 0 and 2
// ask a two-button question, 3 leaves the screen); back asks the leave question; up/down move
// the cursor.
void COnlineScreen3ABE14::State0()
{
    if (g_race.input.MenuAccept(0)) {
        switch (m_list.pos) {
        case 1:
            m_state = 1;
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            break;
        case 0: {
            m_state = 3;
            const unsigned short *text = g_textBank->strings[0x32];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[4].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[4].first]];
            if (g_promptButtons[4].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[4].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(4, text, button1, button2, 1, false);
            break;
        }
        case 2: {
            m_state = 4;
            const unsigned short *text = g_textBank->strings[0x47];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[7].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[7].first]];
            if (g_promptButtons[7].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[7].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, false);
            break;
        }
        case 3:
            g_fe_557A68 = 0x26;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            break;
        }
    } else if (g_race.input.MenuBack(0)) {
        const unsigned short *text = g_textBank->strings[0x32];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[4].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[4].first]];
        if (g_promptButtons[4].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[4].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(4, text, button1, button2, 1, false);
        m_state = 3;
    } else if (g_race.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_race.input.MenuDown(0) && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    }
}

// FUNCTION: 0x000aff30 ?State1@COnlineScreen3ABE14@@ (NONMATCHING block layout: the original lays out the Right (CE140) arm, then the pad-hit CE080 arm, then the shared Play tail, then the Up arm (jumping back to Play); we place CE080+Play first; tried: hit||right merged, hit-first with goto, goto-left at the end, else-if chain with tail, !hit nesting; esc33: inline AnyPad bool helper (threaded) puts the Right arm before the hit arm like the game but the Play tail then follows the Up arm; toy build/agent_esc33/toy t3-t6: 12 source forms (gotos, per-arm calls, else-if, for(;;)+break, forceinline wrapper) all compile to the same code, IL-identical tails keep the LAST copy in source order; the game keeps the earlier copy, i.e. its Up copy was IL-different and cross-jumped late (see ltcg-matching esc33))
// State 1 (the page list is shown): navigation of the 0xF40 widget by the pads and the menu
// buttons, back returns to state 0.
void COnlineScreen3ABE14::State1()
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
        m_state = 0;
        w.Func_CDDD0(false, 0);
    }
}

// FUNCTION: 0x000afb60 ?PollPrompt@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::PollPrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        g_widgetMgr.m_w0E70.Func_CCC90();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000afbe0 ?CancelWait@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::CancelWait()
{
    switch (m_state) {
    case 1:
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        break;
    }
}

// FUNCTION: 0x000afc00 (NONMATCHING sv28_04 best score 20: scroll compare re-reads m_scroll (no local) -> index loaded first as in the game (26 -> 20); left: button2 hoisted zero takes EDI (game ECX; text EDI) and `push 2` before `mov ecx; xor al` (game after; same with FeSetPrompt+CONV_ALIGN_NEED, while 0xB01F0 via FeSetPrompt matches); without the hoist (text, b1=0, b2=0 after branches) registers = game but xor ecx/first load not hoisted; tried: decl orders, style/flag locals, widget pointer local (34), FeSetPrompt+CONV_ALIGN_NEED (28); suspect: a different inline wrapper shape around the call. Older notes: esc97: the pad is back (74 -> 26): SetPromptTexts is called directly (through the inline FeSetPrompt it is invisible to the NEED test), and the first button id is loaded before the text branches as in the game; left: register allocation only (game button2=ECX, text=EDI, button1=EDX; ours EDI/EDX/ECX) and `mov ecx,widget; xor al,al; push 2` order. esc96: under the driver's ONL_FAITHFUL_W model (CCC90 not W) ours had lost the entry pad (score 34 -> 74); before that, only scheduling: orig hoists the load of g_promptButtons[2].first and `xor ecx,ecx` above the text branches, and orders `mov ecx,widget`/`push 2` and the scroll loads differently; frame, branch layout and calls match; 4th param is unused (pads the aligned entry); tried: branch order, open-coded buttons (2 orders), ternary text)
void OnlineShowPrompt(bool online, int index, int mode, void *user)
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text;
    int first = g_promptButtons[2].first;
    const unsigned short *button2 = 0;
    text = !online ? (mode == 6 ? g_textBank->strings[0xBB] : g_textBank->strings[0xBA])
                   : g_textBank->strings[0x2D];
    const unsigned short *fe_text_ = text;
    const unsigned short *button1 = 0;
    if (first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[first]];
    if (g_promptButtons[2].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(2, fe_text_, button1, button2, 0, false);
    if (index >= g_widgetMgr.m_w4BF0.m_scroll && index < g_widgetMgr.m_w4BF0.m_scroll + 9)
        RawAt<int>(&g_widgetMgr.m_w4BF0, 0x11C + (index - g_widgetMgr.m_w4BF0.m_scroll) * 0x30) = 0;
}

// FUNCTION: 0x000b0160 ?PollAccept@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::PollAccept()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_feFlag_55927F = false;
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000b01f0 ?OnlineSetLeavePrompt@@YAX_NPAX@Z
// A callback (its address is stored in the lobby handler slot 0x57C2BC by 0xB0270): the two-button
// prompt 2 with one of two titles.
void OnlineSetLeavePrompt(bool variant, void *user)
{
    g_widgetMgr.m_w0E70.Func_CCC90();
    if (variant)
        FeSetPrompt(2, g_textBank->strings[0x49], 0, false);
    else
        FeSetPrompt(2, g_textBank->strings[0x4a], 0, false);
}

// FUNCTION: 0x000b03b0 ?State3@COnlineScreen3ABE14@@
// Not NEED (Poll, CCC90 and Play hold no aligned object), so Slot0 does not align for it: EDI is saved around the
// Poll call only and case 1 reloads the widget address for CCC90 (esc96).
void COnlineScreen3ABE14::State3()
{
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 0:
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        g_fe_557A6C = g_race.input.m_b38;
        PlayFeStartSound();
        break;
    case 1:
        m_state = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
        return;
    }
}

// FUNCTION: 0x000b0270
// State 4: the prompt was answered; sends the request for the selected buddy (name at
// g_menuFlow+0x71E) and shows the matching two-button prompt, or goes back on cancel.
void COnlineScreen3ABE14::State4()
{
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4: {
        g_buddyClient.m_F0Done = OnlineSetLeavePrompt;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(BuddyApiNamedRequest(g_buddyClient.m_ref,
                                                            (char *)&g_menuFlow + 0x71E,
                                                            BuddyF0Callback, &g_buddyClient));
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, (char *)&g_menuFlow + 0x71E);
            if (entry)
                BuddyRosterSetMark(entry, error);
            FeSetPrompt(0, g_textBank->strings[0x48], 0xF, false);
        } else {
            FeSetPrompt(2, g_textBank->strings[0x4A], 0, false);
        }
        m_state = 2;
        break;
    }
    case 5:
        m_state = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
        break;
    }
}

// FUNCTION: 0x000af9e0
// Name entered (this=EBX, called by the flow with g_screenMgr+0x6DF4): in state 1 sends the text
// to the selected buddy, then waits on the prompt (state 5); an empty text goes back to state 0.
void COnlineScreen3ABE14::SendEnteredText()
{
    switch (m_state) {
    case 1:
        break;
    default:
        return;
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
    if (WStrLen(name) > 0) {
        char buddyName[16];
        char text[200];
        UnicodeToUtf8(name, text, 200);
        g_widgetMgr.m_w4BF0.Func_BC490(buddyName);
        g_buddyClient.m_110Done = OnlineShowPrompt;
        g_buddyClient.m_110User = this;
        int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, buddyName, text,
                                                         BuddyErrorCallback, &g_buddyClient));
        if (error != 0) {
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
        } else {
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
        }
        m_state = 5;
    } else {
        m_state = 0;
    }
}
