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

// FUNCTION: 0x00092140 ?CloseCursor@COnlineScreen3ABFAC@@
// Called by Slot0 (this in EBP) and the flow state 0x6CC60 (this = g_screenMgr+0x...).
void COnlineScreen3ABFAC::CloseCursor()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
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
