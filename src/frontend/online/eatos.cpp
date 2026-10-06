// EA account terms and date-of-birth screens (config/tu_split.csv tu 245, 0x8DC60-0x90FC0,
// .CRT$XCU segment 234: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <string.h>
#include "frontend/online/screens_eatos.h"
#include "net/netsession_min.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB4C8.h"

// FUNCTION: 0x0008dc60 ?Init@SEaEntry@@
void SEaEntry::Init(int textId, char flag, int v)
{
    text = g_textBank->strings[textId];
    m_08 = 0;
    m_0e = flag;
    m_0c = 0;
    kind = 6;
    value = v;
    m_04 = 0;
}

// FUNCTION: 0x00090a80 ?Slot1@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::Slot1()
{
    if (g_fe_57C1C4) {
        g_onlineFree(g_fe_57C1C4);
        g_fe_57C1C4 = 0;
    }
    if (g_fe_57C1B8) {
        ProtoHttpDestroy(g_fe_57C1B8);
        g_fe_57C1B8 = 0;
    }
    if (m_text)
        g_onlineFree(m_text);
}

// FUNCTION: 0x00090ad0 ?ClampDay@COnlineScreen3ABF3C@@
// Wraps the entered day into the shown month (a leap February has one day more).
void COnlineScreen3ABF3C::ClampDay()
{
    SEaDate *date = m_date;
    int year = date->year;
    if (year % 400 == 0 || (year % 100 != 0 && year % 4 == 0)) {
        if (date->month - 1 == 1) {
            if (date->day < m_minDay) {
                date->day = m_maxDay + 1;
                return;
            }
            if (date->day > (unsigned)(m_maxDay + 1))
                date->day = m_minDay;
            return;
        }
    }
    if (date->day < m_minDay) {
        date->day = m_maxDay;
        return;
    }
    if (m_date->day > g_eaMonthDays[m_date->month])
        date->day = m_minDay;
}

// FUNCTION: 0x00090b80 ?ClampMonth@COnlineScreen3ABF3C@@
// Wraps the entered month into 1-12 and loads the month's length.
void COnlineScreen3ABF3C::ClampMonth()
{
    if (m_date->month < 1)
        m_date->month = 12;
    if (m_date->month > 12)
        m_date->month = 1;
    m_maxDay = g_eaMonthDays[m_date->month];
}

// FUNCTION: 0x00090f20 ?IsEmailValid@COnlineScreen3ABF3C@@
// At least six characters, containing a '.' and an '@', and ending in neither.
bool COnlineScreen3ABF3C::IsEmailValid()
{
    if (strlen(m_date->email) >= 6) {
        if (strchr(m_date->email, '.')) {
            if (strchr(m_date->email, '@')) {
                if (m_date->email[strlen(m_date->email) - 1] != '.') {
                    if (m_date->email[strlen(m_date->email) - 1] != '@')
                        return true;
                }
            }
        }
    }
    return false;
}

// FUNCTION: 0x00090f00 ?CheckEmail@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::CheckEmail()
{
    g_widgetMgr.m_w0B9C.SetItemEnabled(IsEmailValid(), 1);
}

// FUNCTION: 0x00090eb0 ?FinishEmail@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::FinishEmail()
{
    if (m_state == 1) {
        m_state = 6;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        g_fe_550E8C = false;
        g_widgetMgr.m_w0B9C.SetItemEnabled(IsEmailValid(), 1);
    }
}

// FUNCTION: 0x0008ef30 ?IsFormValid@COnlineScreen3AC02C@@
// A name of 4-16 characters not starting with a digit, a password of 4-16 characters repeated in
// the confirmation field, and a plausible e-mail address.
bool COnlineScreen3AC02C::IsFormValid()
{
    if (strlen(m_account->name) >= 4) {
        if (strlen(m_account->name) <= 16) {
            if (m_account->name[0] < '0' || m_account->name[0] > '9') {
                if (strlen(m_account->password) <= 16) {
                    if (strlen(m_account->password) >= 4) {
                        if (strlen(m_confirm) <= 16) {
                            if (strlen(m_confirm) >= 4) {
                                if (_stricmp(m_account->password, m_confirm) == 0) {
                                    if (strlen(m_account->email) >= 6) {
                                        if (strchr(m_account->email, '.')) {
                                            if (strchr(m_account->email, '@')) {
                                                if (m_account->email[strlen(m_account->email) - 1] != '.') {
                                                    if (m_account->email[strlen(m_account->email) - 1] != '@')
                                                        return true;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

// FUNCTION: 0x0008ef10 ?CheckForm@COnlineScreen3AC02C@@ (NONMATCHING: the game's copy keeps the stack aligned (push ecx / esi / edi) and calls 0x8EF30 with this in EBX; the harness gives it the push ecx pad only in aligned-stack mode, where IsFormValid then takes this on the stack and stops matching; tried: aligned callers, with and without a direct unaligned caller)
void COnlineScreen3AC02C::CheckForm()
{
    g_widgetMgr.m_w0B9C.SetItemEnabled(IsFormValid(), 6);
}

// FUNCTION: 0x0008eec0 ?FinishForm@COnlineScreen3AC02C@@ (NONMATCHING: as CheckForm: the game's copy pushes ebx/esi/edi before the state test; the harness only shrink-wraps them)
void COnlineScreen3AC02C::FinishForm()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        g_fe_550E8C = false;
        g_widgetMgr.m_w0B9C.SetItemEnabled(IsFormValid(), 6);
    }
}

// FUNCTION: 0x00090bc0
// Starts downloading the terms text: from the URL in the lobby configuration, or the default.
void StartEaTosDownload()
{
    char url[0x100] = "";
    const char *source = "http://msgconn.beta.ea.com/easo/cso05/pub/TOSAC.txt";
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->GetTosUrl(url, sizeof(url));
    if (url[0])
        source = url;
    g_fe_57C1B8 = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpGet(g_fe_57C1B8, source, 3);
    g_fe_57C1C4 = 0;
}

extern const unsigned short *g_fe_553F44;       // 0x00553F44 the text being typed (UTF-16)
extern float g_fe_572104[];                     // 0x00572104 the scale per item type

// FUNCTION: 0x00090c50 ?Func_90C50@COnlineScreen3ABF3C@@ (NONMATCHING block layout now equal; differs only in register allocation: shared prompt tail has text in EBX/button idx in EDI (game: EDI/EBX), strchr args in EAX (game EDX); tried: CheckEmail call vs expanded, text local shared vs duplicated, goto layouts)
// The e-mail was typed: copies it into the date record and checks it. Too short, no '.' or '@', or ending
// in one of them shows a message; otherwise the form can go on.
void COnlineScreen3ABF3C::Func_90C50()
{
    const unsigned short *text;
    if (m_state != 1)
        return;
    if (m_phase != 0)
        goto valid;
    UnicodeToUtf8(g_fe_553F44, m_date->email, 0x40);
    WStrNCpy(m_typed, g_fe_553F44, 0x40);
    {
        // SetItemOn(0, false), expanded in the game's copy
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(0, false, g_fe_572104[type]);
    }
    if (strlen(m_date->email) < 6) {
        m_state = 3;
        m_dd = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        text = g_textBank->strings[0x3D8];
        goto prompt;
    }
    if (strchr(m_date->email, '.')) {
        if (strchr(m_date->email, '@')) {
            if (m_date->email[strlen(m_date->email) - 1] != '.') {
                if (m_date->email[strlen(m_date->email) - 1] != '@') {
                valid:
                    m_state = 6;
                    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                    goto check;
                }
            }
            {
                m_state = 3;
                m_dd = 3;
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                const unsigned short *const *strings = g_textBank->strings;
                const unsigned short *text2 = strings[0x3D9];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text2, button1, button2, 0, false);
                CheckEmail();
                return;
            }
        }
    }
    m_state = 3;
    m_dd = 3;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    text = g_textBank->strings[0x3D9];
prompt: {
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
    }
check:
    g_widgetMgr.m_w0B9C.SetItemEnabled(IsEmailValid(), 1);      // CheckEmail, expanded here
}
