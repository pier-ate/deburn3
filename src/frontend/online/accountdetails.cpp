// The screen on which a new EA account is made (CB3CreateAccount2MenuPage): date of birth, gender, country, language, the terms
// of service (downloaded). A form for a parent's e-mail address is here too, but the game never opens it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include "frontend/online/createaccount.h"
#include "frontend/scrolltext.h"
#include "frontend/scrollbar.h"
#include "frontend/menuoption.h"
#include "frontend/widgetmgr.h"
#include "net/netsession.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/voptionsselect.h"
#include "frontend/menudesc.h"
#include "frontend/menuflow.h"
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "frontend/onscreenkeyboard.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 184.0f);   // 0x00404C50 320
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00404C58
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00404C60
const CVec2 kPanelSize(513.0f, 145.0f);                                 // 0x00404C68
const CVec2 kTermsAnchor(48.0f, 96.0f);                                 // 0x00404C70
const CVec2 kTermsSize(544.0f, 304.0f);                                 // 0x00404C78
const float krTextWidth = 512.0f - krTilePixels;                        // 0x0056E318 496
const float krMenuSizeY = krTilePixels * 21.0f;                         // 0x0056E340 336
const CVec2 kTermsListStart(kTermsAnchor.x + kTermsSize.x + 8.0f, kTermsAnchor.y); // 0x0056E370 600 96
const float krScrollTrackExtentY = kTermsSize.y;                        // 0x0056E398 304
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00404C80

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants247(float r) { return r * krPopupWidth; }

extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

static __forceinline void FillBody(COption *row, const unsigned short *label, const void *choices, unsigned char count, unsigned char kind, bool disabled)
{
    row->label = label;
    row->choices = choices;
    row->count = count;
    row->kind = kind;
    row->disabled = disabled;
    row->choiceDisabled = 0;
    row->shortened = 0;
}

// The choices of the form's rows, as text ids and as the codes sent to the server (.rdata 0x392C60-0x392D5C).
// The countries' names, in the order of s_countryCodes.
static const int s_countryIds[11]= { 0x3e2, 0x3e3, 0x3e4, 0x3e5, 0x3e6, 0x3e7, 0x3e8, 0x3e9, 0x3ea, 0x3eb, 0x3ec };
static const char s_countryCodes[11][3] = { "us", "uk", "nl", "fr", "de", "it", "ja", "ko", "pt", "es", "sv" };
static const int s_languageIds[10] = {
    TEXT_LANGUAGE_DUTCH, TEXT_LANGUAGE_ENGLISH, TEXT_LANGUAGE_FRENCH, TEXT_LANGUAGE_GERMAN, TEXT_LANGUAGE_ITALIAN,
    TEXT_LANGUAGE_JAPANESE, TEXT_LANGUAGE_KOREAN, TEXT_LANGUAGE_PORTUGUESE, TEXT_LANGUAGE_SPANISH, TEXT_LANGUAGE_SWEDISH
};
static const char s_languageCodes[10][3] = { "nl", "en", "fr", "de", "it", "ja", "ko", "pt", "es", "sv" };
static const unsigned s_daysOfMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };    // 0x00392CF8 by month - 1
static const int s_monthIds[12] = { 0x3ff, 0x400, 0x401, 0x402, 0x403, 0x404, 0x405, 0x406, 0x407, 0x408, 0x409, 0x40a };
static const int s_genderTexts[2] = { TEXT_MALE, TEXT_FEMALE };        // the row's value is 0 for a man

void StartEaTosDownload();

// A number's row: choices = {min, max}, count = the span.
static __forceinline void FillRangeBody(COption *row, const unsigned short *label, unsigned short *range)
{
    row->label = label;
    row->choices = range;
    row->count = (unsigned char)(range[1] - range[0]);
    row->kind = OPTION_RANGE;
    row->disabled = false;
    row->choiceDisabled = 0;
    row->shortened = 0;
}


// FUNCTION: 0x0008f080
// Makes the date-of-birth screen current and fills its menu: month, day, year, gender, country, language
// (preselected from the codes in the account record), the terms, the consent and the last row. The day and
// year rows must be filled through FillRangeBody.
bool __stdcall EaDobShow(CB3CreateAccount2MenuPage *screen)
{
    CB3CreateAccount2MenuPage *s = screen;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = s;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    s->m_termsText = 0;
    s->m_termsUtf8 = 0;
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x40;
        s->m_typed = text;
        *text = 0;
    }
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_NEW_ACCOUNT_STEP_2]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    s->m_account = (SEaAccount *)&g_menuFlow.m_onlineCreateAccount.m_month;
    s->m_account->parentEmail[0] = 0;
    s->m_list.pos = 0;
    s->m_list.count = 9;
    FillBody(&s->m_rows[0], g_textBank->strings[TEXT_BIRTH_MONTH], s_monthIds, 12, OPTION_CHOICE, false);
    s->m_minDay = 1;
    s->m_maxDay = (unsigned short)s_daysOfMonth[s->m_account->month - 1];
    s->m_minYear = 1900;
    s->m_maxYear = 2004;
    FillRangeBody(&s->m_rows[1], g_textBank->strings[TEXT_BIRTH_DAY], &s->m_minDay);
    FillRangeBody(&s->m_rows[2], g_textBank->strings[TEXT_BIRTH_YEAR], &s->m_minYear);
    FillBody(&s->m_rows[3], g_textBank->strings[TEXT_GENDER], s_genderTexts, 2, OPTION_CHOICE, false);
    FillBody(&s->m_rows[4], g_textBank->strings[TEXT_COUNTRY], s_countryIds, 11, OPTION_CHOICE, false);
    FillBody(&s->m_rows[5], g_textBank->strings[TEXT_LANGUAGE], s_languageIds, 10, OPTION_CHOICE, false);
    FillBody(&s->m_rows[6], g_textBank->strings[TEXT_VIEW_AGREEMENT], 0, 0, OPTION_ACTION, false);
    FillBody(&s->m_rows[7], g_textBank->strings[TEXT_ASK_ACCEPT_AGREEMENT], 0, 0, OPTION_YES_NO, false);
    FillBody(&s->m_rows[8], g_textBank->strings[TEXT_SUBMIT], 0, 0, OPTION_ACTION, s->m_account->termsAccepted == 0);
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)&s->m_list, 240.0f, &s->m_rows[0]);
    {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(0, (int)s->m_account->month - 1, krValueColumnX[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, (int)s->m_account->day, krValueColumnX[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[2].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(2, s->m_account->year, krValueColumnX[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[3].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, (int)(s->m_account->male == 0), krValueColumnX[type]);
    }
    for (int i = 0; i < 11; i++) {
        if (_stricmp(s->m_account->country, s_countryCodes[i]) == 0) {
            s->m_country = (char)i;
            break;
        }
    }
    for (int i = 0; i < 10; i++) {
        if (_stricmp(s->m_account->language, s_languageCodes[i]) == 0) {
            s->m_language = (char)i;
            break;
        }
    }
    {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[4].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(4, s->m_country, krValueColumnX[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[5].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(5, s->m_language, krValueColumnX[type]);
    }
    {
        int on = 0;
        if (g_widgetMgr.m_vOptionsSelect.Items()[7].kind == OPTION_YES_NO) {
            if (s->m_account->termsAccepted == 0)
                on = 1;
            g_widgetMgr.m_vOptionsSelect.SetItem(7, on, krValueColumnX[OPTION_YES_NO]);
        }
    }
    // The terms are fetched while the player fills in the form.
    s->m_state = CB3CreateAccount2MenuPage::STATE_FORM;
    s->m_termsArrived = 0;
    StartEaTosDownload();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}

char *SkipBlockHeader(char *text);                      // 0x00104800

// Rewrites the menu's rows from the entered date (0xF0170 lays the bodies out again).
static __forceinline void RefreshDobMenu(CB3CreateAccount2MenuPage *s)
{
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)&s->m_list, 240.0f, &s->m_rows[0]);
    g_widgetMgr.m_vOptionsSelect.SetItemValue(0, (int)s->m_account->month - 1);
    g_widgetMgr.m_vOptionsSelect.SetItemValue(1, (int)s->m_account->day);
    g_widgetMgr.m_vOptionsSelect.SetItemValue(2, s->m_account->year);
    g_widgetMgr.m_vOptionsSelect.SetItemValue(3, (int)(s->m_account->male == 0));
    g_widgetMgr.m_vOptionsSelect.SetItemValue(4, (int)s->m_country);
    g_widgetMgr.m_vOptionsSelect.SetItemValue(5, (int)s->m_language);
    g_widgetMgr.m_vOptionsSelect.SetYesNo(7, s->m_account->termsAccepted);
}

static __forceinline void SetViewRows(CFeListPos *v, unsigned short pos, unsigned short count)
{
    v->pos = pos;
    v->count = count;
}

// Builds the menu bodies again and shows them.
static __forceinline void RebuildDobMenu(CB3CreateAccount2MenuPage *s)
{
    s->m_rows[0].InitChoice(TEXT_BIRTH_MONTH, s_monthIds, 12, false, 0);
    s->m_rows[1].InitRange((const COptionRange *)&s->m_minDay, TEXT_BIRTH_DAY, false, 0);
    s->m_rows[2].InitRange((const COptionRange *)&s->m_minYear, TEXT_BIRTH_YEAR, false, 0);
    s->m_rows[3].InitChoice(TEXT_GENDER, s_genderTexts, 2, false, 0);
    s->m_rows[4].InitChoice(TEXT_COUNTRY, s_countryIds, 11, false, 0);
    s->m_rows[5].InitChoice(TEXT_LANGUAGE, s_languageIds, 10, false, 0);
    s->m_rows[6].InitAction(TEXT_VIEW_AGREEMENT, false, 0);
    s->m_rows[7].InitYesNo(TEXT_ASK_ACCEPT_AGREEMENT, false, 0);
    s->m_rows[8].InitAction(TEXT_SUBMIT, s->m_account->termsAccepted == 0, 0);
    SetViewRows(&s->m_list, 0, 9);
    RefreshDobMenu(s);
}

// Registers the entered account (the date-of-birth screen's accept): the birth date as YYYYMMDD, the
// gender letter, the country and language codes and the two opt-in flags.
// The record and the two strings must be locals of Update, not of this helper.
static __forceinline void RegisterEaAccount(CB3CreateAccount2MenuPage *s, SLobbyAccount &account, char *born, char *gender, bool withParent)
{
    SEaAccount *entered = s->m_account;
    _snprintf(born, 9, "%4d%02d%02d", entered->year, entered->month, entered->day);
    if (s->m_account->male)
        strcpy(gender, "M");                            // the compiler writes both as one 2-byte store; the text "F" (0x3AC3EC) is this file's
    else
        strcpy(gender, "F");
    account.m_name = s->m_account->name;
    account.m_password = s->m_account->password;
    account.m_mail = s->m_account->email;
    account.m_parentMail = withParent ? s->m_account->parentEmail : 0;
    account.m_born = born;
    account.m_gender = gender;
    account.m_from = s->m_account->country;
    account.m_lang = s->m_account->language;
    account.m_contactMe = s->m_account->contactMe;
    account.m_shareInfo = s->m_account->shareInfo;
    g_netSession.m_lobby.RegisterAccount(&account);
}

// FUNCTION: 0x0008f580 ?Update@CB3CreateAccount2MenuPage@@UAEXXZ
// Per-frame update while the screen is fully open. First the terms download is polled; then by
// state: the form (up/down move, left/right change the row's value, accept opens the agreement or sends
// the account), the keyboard, the wait for the lobby's answer, the error message, the wait for the
// terms, the terms, the form for the parent's e-mail address. The keyboard and the parent's form are entered only
// from each other: the question for a parent's address is never asked.
void CB3CreateAccount2MenuPage::Update()
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    CB3CreateAccount2MenuPage *s = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (s->m_termsArrived == 0) {
        int length = g_netSession.m_lobby.ReceiveWebText();     // 0 = not all here yet, below 0 = failed
        if (length < 0) {
            s->m_termsArrived = 1;
        } else if (length > 0) {
            s->m_termsUtf8 = (char *)g_termsBuffer;
            s->m_termsUtf8[length - 1] = 0;
            if (*s->m_termsUtf8 != 0) {
                char *body = SkipBlockHeader(s->m_termsUtf8);
                s->m_termsText = (unsigned short *)g_onlineAlloc(length * 2 + 2, 0);
                Utf8ToUnicode(body, s->m_termsText, length + 1);
            }
            s->m_termsArrived = 1;
        }
        if (length != 0)
            g_netSession.m_lobby.FreeWebText();
    }
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    SLobbyAccount account;
    char born[9];
    char gender[2];
    switch (s->m_state) {
    case STATE_FORM:
        if (g_game.input.MenuUp(0) && s->m_list.Prev()
            || g_game.input.MenuDown(0) && s->m_list.Next()) {
            g_sfx.PlayVertical();
            unsigned __int64 *hints = &g_widgetMgr.m_prompts.m_prompts;
            if (s->m_list.pos == ROW_SUBMIT && s->m_rows[ROW_SUBMIT].disabled == 0 || s->m_list.pos == ROW_VIEW_TERMS)
                g_widgetMgr.m_prompts.SetPrompts(*hints | HINT_SELECT, PADARROW_UP_DOWN);
            else
                g_widgetMgr.m_prompts.SetPrompts(*hints & ~(unsigned __int64)HINT_SELECT, PADARROW_UP_DOWN);
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            switch (s->m_list.pos) {
            case ROW_SUBMIT: {
                if (s->m_rows[ROW_SUBMIT].disabled != 0)
                    return;
                RegisterEaAccount(s, account, born, gender, false);
                s->m_state = STATE_SENDING;
                s->m_messageState = STATE_SENDING;
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[TEXT_SIGNING_IN_TO_EA_DOTS];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[MSGBOX_TEXT].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
                if (g_promptButtons[MSGBOX_TEXT].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
                g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, text, button1, button2, ANSWER_NONE, false);
                g_widgetMgr.m_prompts.Release();
                s->m_messageState = STATE_FORM;
                return;
            }
            case ROW_VIEW_TERMS: {      // the terms, or "retrieving" until they are here
                g_widgetMgr.m_vOptionsSelect.Release();
                if (s->m_termsArrived != 0) {
                    s->m_state = STATE_TERMS;
                    if (s->m_termsUtf8 != 0 && *s->m_termsUtf8 != 0)
                        g_widgetMgr.m_pageText.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize, s->m_termsText, 0x65);
                    else
                        g_widgetMgr.m_pageText.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize, g_textBank->strings[TEXT_NEWS_FAILED], 0x65);
                    SetViewRows(&s->m_termsList, 0, g_widgetMgr.m_pageText.NumTextLines());
                    g_widgetMgr.m_scrollBar.Init(&kTermsListStart, &kScrollBarPivot, &s->m_termsList, krScrollTrackExtentY);
                    g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
                    g_widgetMgr.m_pageText.PlaceCursor();
                    return;
                }
                s->m_state = STATE_LOADING_TERMS;
                g_widgetMgr.m_pageText.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize, g_textBank->strings[TEXT_RETRIEVING_TERMS], 0x65);
                SetViewRows(&s->m_termsList, 0, g_widgetMgr.m_pageText.NumTextLines());
                g_widgetMgr.m_scrollBar.Init(&kTermsListStart, &kScrollBarPivot, &s->m_termsList, krScrollTrackExtentY);
                g_widgetMgr.m_prompts.SetPrompts(HINT_BACK, PADARROW_UP_DOWN);
                return;
            }
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            return;
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            switch (s->m_list.pos) {
            case ROW_MONTH:
                if (g_game.input.MenuLeft(0))
                    s->m_account->month--;
                else if (g_game.input.MenuRight(0))
                    s->m_account->month++;
                WrapMonth();
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_MONTH, (int)s->m_account->month - 1);
                WrapDay();
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_DAY, (int)s->m_account->day);
                return;
            case ROW_DAY:
                if (g_game.input.MenuLeft(0))
                    s->m_account->day--;
                else if (g_game.input.MenuRight(0))
                    s->m_account->day++;
                WrapDay();
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_DAY, (int)s->m_account->day);
                return;
            case ROW_YEAR:
                if (g_game.input.MenuLeft(0)) {
                    s->m_account->year--;
                    if ((unsigned)s->m_account->year < (unsigned)s->m_minYear)
                        s->m_account->year = s->m_maxYear;
                } else if (g_game.input.MenuRight(0)) {
                    s->m_account->year++;
                    if ((unsigned)s->m_account->year > (unsigned)s->m_maxYear)
                        s->m_account->year = s->m_minYear;
                }
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_YEAR, s->m_account->year);
                WrapDay();
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_DAY, (int)s->m_account->day);
                return;
            case ROW_GENDER:
                if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
                    s->m_account->male = s->m_account->male == 0;
                if (s->m_account->male)
                    g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_GENDER, false);
                else
                    g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_GENDER, true);
                return;
            case ROW_COUNTRY:
                if (g_game.input.MenuLeft(0)) {
                    if (--s->m_country < 0)
                        s->m_country = 10;
                } else if (g_game.input.MenuRight(0)) {
                    s->m_country = (s->m_country + 1) % 11;
                }
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_COUNTRY, (int)s->m_country);
                strncpy(s->m_account->country, s_countryCodes[s->m_country], 3);
                return;
            case ROW_LANGUAGE:
                if (g_game.input.MenuLeft(0)) {
                    if (--s->m_language < 0)
                        s->m_language = 9;
                } else if (g_game.input.MenuRight(0)) {
                    s->m_language = (s->m_language + 1) % 10;
                }
                g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_LANGUAGE, (int)s->m_language);
                strncpy(s->m_account->language, s_languageCodes[s->m_language], 3);
                return;
            case ROW_ACCEPT_TERMS:      // only with it the account can be sent
                s->m_account->termsAccepted = s->m_account->termsAccepted == 0;
                g_widgetMgr.m_vOptionsSelect.SetYesNo(ROW_ACCEPT_TERMS, s->m_account->termsAccepted);
                g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_SUBMIT, s->m_account->termsAccepted);
                return;
            }
        }
        return;
    case STATE_SENDING: {               // done = the account is made
        CLobbyClient *lobby = &g_netSession.m_lobby;    // must stay a pointer: the call below stays virtual
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            if (!g_sfx.m_selectStarted) {
                g_sfx.m_selectStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            if (code != -7) {
                s->m_state = STATE_MESSAGE;
                g_widgetMgr.m_messageBox.DoRelease();
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[MSGBOX_OK].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
                if (g_promptButtons[MSGBOX_OK].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
                g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
                return;
            }
            g_frontEndShared.m_result = CFrontEndShared::RESULT_NAME_TAKEN;  // on to the choice of another (nameentry.cpp)
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            if (!g_sfx.m_selectStarted) {
                g_sfx.m_selectStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        }
        }
        return;
    }
    case STATE_MESSAGE:                 // then the form again
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_OK)
            return;
        g_widgetMgr.m_messageBox.DoRelease();
        g_widgetMgr.m_vOptionsSelect.Release();
        RebuildDobMenu(s);
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        s->m_state = STATE_FORM;
        return;
    case STATE_LOADING_TERMS:           // (a failed download leaves m_termsUtf8 0, which is read below)
        if (g_game.input.MenuBack(0)) {
            RefreshDobMenu(s);
            s->m_state = STATE_FORM;
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_CHANGE, PADARROW_UP_DOWN);
            g_widgetMgr.m_pageText.Release();
            g_widgetMgr.m_scrollBar.Release();
            return;
        }
        if (s->m_termsArrived != 0) {
            s->m_state = STATE_TERMS;
            g_widgetMgr.m_pageText.Release();
            if (*s->m_termsUtf8 == 0)
                g_widgetMgr.m_pageText.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize, g_textBank->strings[TEXT_NEWS_FAILED], 0x65);
            else
                g_widgetMgr.m_pageText.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize, s->m_termsText, 0x65);
            g_widgetMgr.m_pageText.PlaceCursor();
            SetViewRows(&s->m_termsList, 0, g_widgetMgr.m_pageText.NumTextLines());
            g_widgetMgr.m_scrollBar.Release();
            g_widgetMgr.m_scrollBar.Init(&kTermsListStart, &kScrollBarPivot, &s->m_termsList, krScrollTrackExtentY);
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        }
        return;
    case STATE_TERMS:
        if (g_game.input.MenuBack(0) || g_game.input.MenuAccept(0)) {
            g_netSession.m_lobby.FreeWebText();
            RefreshDobMenu(s);
            g_widgetMgr.m_pageText.Release();
            s->m_state = STATE_FORM;
            g_widgetMgr.m_scrollBar.Release();
            return;
        }
        if (g_game.input.MenuUp(0) && g_widgetMgr.m_pageText.ScrollUp()) {
            int pos = s->m_termsList.pos;
            SetViewRows(&s->m_termsList, pos - 1, g_widgetMgr.m_pageText.NumTextLines());
            return;
        }
        if (g_game.input.MenuDown(0) && g_widgetMgr.m_pageText.ScrollDown()) {
            int pos = s->m_termsList.pos;
            SetViewRows(&s->m_termsList, pos + 1, g_widgetMgr.m_pageText.NumTextLines());
        }
        return;
    case STATE_PARENT_FORM:             // the parent's e-mail address and SUBMIT
        if (g_game.input.MenuUp(0) && s->m_list.Prev()
            || g_game.input.MenuDown(0) && s->m_list.Next()) {
            g_sfx.PlayVertical();
            unsigned __int64 *hints = &g_widgetMgr.m_prompts.m_prompts;
            if (s->m_list.pos == ROW_PARENT_SUBMIT && s->m_rows[ROW_PARENT_SUBMIT].disabled == 0)
                g_widgetMgr.m_prompts.SetPrompts(*hints | HINT_SELECT, PADARROW_UP_DOWN);
            else
                g_widgetMgr.m_prompts.SetPrompts(*hints & ~(unsigned __int64)HINT_SELECT, PADARROW_UP_DOWN);
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            switch (s->m_list.pos) {
            case ROW_PARENT_SUBMIT: {
                if (s->m_rows[ROW_PARENT_SUBMIT].disabled != 0)
                    return;
                RegisterEaAccount(s, account, born, gender, true);
                s->m_state = STATE_SENDING;
                s->m_messageState = STATE_SENDING;
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[TEXT_SIGNING_IN_TO_EA_DOTS];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[MSGBOX_TEXT].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
                if (g_promptButtons[MSGBOX_TEXT].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
                g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, text, button1, button2, ANSWER_NONE, false);
                g_widgetMgr.m_prompts.Release();
                return;
            }
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_widgetMgr.m_vOptionsSelect.Release();
            RebuildDobMenu(s);
            g_widgetMgr.m_text.Release();
            s->m_state = STATE_FORM;
            break;                      // must be break, not return
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            if (s->m_list.pos != ROW_PARENT_EMAIL)
                return;
            s->m_state = STATE_KEYBOARD;
            if (g_widgetMgr.m_vSelect.m_active)
                g_widgetMgr.m_vSelect.Release();
            w.Show(true, 0);
            w.SetAllowableCharacters(TEXT_LETTERS_EMAIL);
            w.SetTextUtf8(s->m_account->parentEmail, false);
            return;
        }
        return;
    case STATE_KEYBOARD: {
        if (g_game.input.MenuLeft(0)) {
            w.SelectNextLeft();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.PressKey(w.m_selectedKey);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            w.PressShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            w.PressCapsLock();
            return;
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuBlack].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.PressSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuWhite].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            FinishEmail();
        }
        return;
    }
    }
}

// FUNCTION: 0x00090a80 ?Release@CB3CreateAccount2MenuPage@@
// Leaving: frees the downloaded terms and the HTTP connection.
void CB3CreateAccount2MenuPage::Release()
{
    if (g_termsBuffer) {
        g_onlineFree(g_termsBuffer);
        g_termsBuffer = 0;
    }
    if (g_termsRequest) {
        ProtoHttpDestroy(g_termsRequest);
        g_termsRequest = 0;
    }
    if (m_termsText)
        g_onlineFree(m_termsText);
}

// FUNCTION: 0x00090ad0 ?WrapDay@CB3CreateAccount2MenuPage@@
// Wraps the entered day into the shown month (a leap February has one day more).
void CB3CreateAccount2MenuPage::WrapDay()
{
    SEaAccount *date = m_account;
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
    if (m_account->day > s_daysOfMonth[m_account->month - 1])
        date->day = m_minDay;
}

// FUNCTION: 0x00090b80 ?WrapMonth@CB3CreateAccount2MenuPage@@
// Wraps the entered month into 1-12 and loads the month's length.
void CB3CreateAccount2MenuPage::WrapMonth()
{
    if (m_account->month < 1)
        m_account->month = 12;
    if (m_account->month > 12)
        m_account->month = 1;
    m_maxDay = s_daysOfMonth[m_account->month - 1];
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
    g_termsRequest = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpRequest(g_termsRequest, source, HTTPMODE_BODY);
    g_termsBuffer = 0;
}

// The e-mail check's message box (text with the prompt's two buttons). Must stay two helpers, one with the text and one
// with its number.
static __forceinline void ShowEmailPrompt(const unsigned short *text)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_OK].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
    if (g_promptButtons[MSGBOX_OK].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
}

static __forceinline void ShowEmailPromptId(int id)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[id];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_OK].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
    if (g_promptButtons[MSGBOX_OK].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
}

// FUNCTION: 0x00090c50 ?OnKeyboardDone@CB3CreateAccount2MenuPage@@
// The parent's e-mail address was typed: copies it into the account record and checks it. Too short, no '.' or '@', or ending
// in one of them shows a message; otherwise the form can go on. Every arm must end in its own check and return.
void CB3CreateAccount2MenuPage::OnKeyboardDone()
{
    if (m_state != STATE_KEYBOARD)
        return;
    if (m_list.pos != ROW_PARENT_EMAIL)
        goto valid;
    UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, m_account->parentEmail, 0x40);
    WStrNCpy(m_typed, g_widgetMgr.m_onScreenKeyboard.m_text, 0x40);
    {
        // SetItemValue(0, false), written out
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(0, false, krValueColumnX[type]);
    }
    if (strlen(m_account->parentEmail) < 6) {
        m_state = STATE_MESSAGE;
        m_messageState = STATE_MESSAGE;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        ShowEmailPrompt(g_textBank->strings[TEXT_EMAIL_LENGTH]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_PARENT_SUBMIT, IsEmailValid());      // CheckEmail, written out
        return;
    } else if (strchr(m_account->parentEmail, '.') && strchr(m_account->parentEmail, '@')) {
        if (m_account->parentEmail[strlen(m_account->parentEmail) - 1] != '.' && m_account->parentEmail[strlen(m_account->parentEmail) - 1] != '@') {
        valid:
            m_state = STATE_PARENT_FORM;
            g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
            g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_PARENT_SUBMIT, IsEmailValid());
            return;
        } else {
            m_state = STATE_MESSAGE;
            m_messageState = STATE_MESSAGE;
            g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
            ShowEmailPromptId(TEXT_EMAIL_INVALID);
            CheckEmail();
            return;
        }
    } else {
        m_state = STATE_MESSAGE;
        m_messageState = STATE_MESSAGE;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        ShowEmailPrompt(g_textBank->strings[TEXT_EMAIL_INVALID]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_PARENT_SUBMIT, IsEmailValid());
        return;
    }
}

// FUNCTION: 0x00090eb0 ?FinishEmail@CB3CreateAccount2MenuPage@@
// The keyboard was left without accepting: back to the form for the parent's e-mail address.
void CB3CreateAccount2MenuPage::FinishEmail()
{
    if (m_state == STATE_KEYBOARD) {
        m_state = STATE_PARENT_FORM;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        g_widgetMgr.m_onScreenKeyboard.m_masked = false;
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_PARENT_SUBMIT, IsEmailValid());
    }
}

// FUNCTION: 0x00090f00 ?CheckEmail@CB3CreateAccount2MenuPage@@
// SUBMIT, the second row, can be chosen only when the address is acceptable.
void CB3CreateAccount2MenuPage::CheckEmail()
{
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_PARENT_SUBMIT, IsEmailValid());
}

// FUNCTION: 0x00090f20 ?IsEmailValid@CB3CreateAccount2MenuPage@@
// At least six characters, containing a '.' and an '@', and ending in neither.
bool CB3CreateAccount2MenuPage::IsEmailValid()
{
    if (strlen(m_account->parentEmail) >= 6) {
        if (strchr(m_account->parentEmail, '.')) {
            if (strchr(m_account->parentEmail, '@')) {
                if (m_account->parentEmail[strlen(m_account->parentEmail) - 1] != '.') {
                    if (m_account->parentEmail[strlen(m_account->parentEmail) - 1] != '@')
                        return true;
                }
            }
        }
    }
    return false;
}
