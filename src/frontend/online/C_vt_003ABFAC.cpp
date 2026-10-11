// Online screen C_vt_003ABFAC (config/tu_split.csv tu 246, 0x90FC0-0x92160, .CRT$XCU segment 235:
// headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABFAC.h"
#include <stdio.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"          // SLobbyAccount
#include "frontend/menuflow.h"          // g_menuFlow (the account form is its state at +0x830)
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"

// FUNCTION: 0x00092140 ?CloseCursor@COnlineScreen3ABFAC@@
// Called by Slot0 (this in EBP) and the flow state 0x6CC60 (this = g_screenMgr+0x...).
void COnlineScreen3ABFAC::CloseCursor()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}

// FUNCTION: 0x000919f0 ?Slot0@COnlineScreen3ABFAC@@UAEXXZ
// Per-frame update in phase 5. State 0: the keyboard cursor (up/down move, accept on the last entry opens
// the keyboard, back leaves); 1: the keyboard (d-pad moves, accept selects, the shoulder buttons change
// page, back closes it); 2: waits for the lobby request (success leaves, failure shows the error prompt);
// 3: the error prompt. this = EBP.
void COnlineScreen3ABFAC::Slot0()
{
    CONV_ALIGN_NEED();                  // the original realigns (`and esp,-8`) with no local of its own
    if (g_feScreenPhase != 5)
        return;
    C_vt_003AB5A8 &w = g_widgetMgr.m_w0F40;
    switch ((unsigned char)m_state) {
    case 3:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 0;
        return;
    case 0:
        if (g_race.input.MenuUp(0) && ((CFeListPos *)&m_pos)->Prev())
            return;
        if (g_race.input.MenuDown(0) && ((CFeListPos *)&m_pos)->Next())
            return;
        if (g_race.input.MenuAccept(0)) {
            if (m_pos != 5)
                return;
            m_state = 1;
            w.Func_CDDD0(true, 0);
            w.Func_D0120(0x280);
            w.SetText(m_name, false);
            *(int *)&w.m_320C[0] = 0x11;
            return;
        }
        if (g_race.input.MenuBack(0))
            OnlineScreenBack(3);
        return;
    case 1: {
        if (g_race.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_race.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_race.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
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
            g_sfx.PlayKbSelect();
            w.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_race.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage3();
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
            g_sfx.PlayKbDelete();
            CloseCursor();
        }
        return;
    }
    case 2:
        CLobbyClient *lobby = &g_netSession.m_lobby;    // a virtual call (slot 3), not devirtualised
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            OnlineScreenAccept();
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            if (code != -7) {
                m_state = 3;
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
            g_fe_557A68 = 0x22;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
        }
        return;
    }
}

// FUNCTION: 0x00091f10 ?ConfirmName@COnlineScreen3ABFAC@@
// The name was typed (state 1): converts it, checks its length (4..16) and that it does not start with
// a digit, then registers the account (when the form was filled in) and waits (state 2), or shows the
// error prompt (state 3). this = EBX.
void COnlineScreen3ABFAC::ConfirmName()
{
    if (m_state != 1)
        return;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    char gender[2];
    char born[9];
    char name[0x10];
    UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4), name, 0x10);
    Utf8ToUnicode(name, m_name, 0x20);
    if (strlen(name) > 0x10 || strlen(name) < 4) {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        FeSetPrompt(2, g_textBank->strings[0x3D4], 0, false);
        return;
    }
    if (name[0] >= '0' && name[0] <= '9') {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        FeSetPrompt(2, g_textBank->strings[0x3D5], 0, false);
        return;
    }
    if (m_flag) {
        char *form = (char *)&g_menuFlow;
        _snprintf(born, 9, "%4d%02d%02d", *(int *)(form + 0x850), *(int *)(form + 0x848), *(int *)(form + 0x84C));
        *(short *)gender = *(unsigned char *)(form + 0x91C) ? 0x4D : 0x46;
        strncpy(form + 0x854, name, 0x20);
        SLobbyAccount account;
        account.m_name = form + 0x854;
        account.m_password = form + 0x874;
        account.m_mail = form + 0x894;
        account.m_parentMail = form + 0x8D4;
        account.m_born = born;
        account.m_gender = gender;
        account.m_spamA = *(bool *)(form + 0x91A);
        account.m_spamB = *(bool *)(form + 0x91B);
        account.m_from = form + 0x914;
        account.m_lang = form + 0x917;
        g_netSession.m_lobby.RegisterAccount(&account);
    }
    m_state = 2;
    FeSetPrompt(0, g_textBank->strings[0xA2], 0xF, false);
}
