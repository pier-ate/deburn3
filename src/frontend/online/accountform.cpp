// The first page of making an EA account, "CREATE NEW ACCOUNT - STEP 1" (CB3CreateAccount1MenuPage): name, password, its
// confirmation, e-mail address and two yes/no answers (may EA write to the player, may it pass the address on). The second page is
// online/accountdetails.cpp, the menu-flow state of both flow/newaccount.cpp. m_nameFixed marks an account that exists already: its name
// can't be changed (the only caller passes false).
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants246(float r) { return r * krPopupWidth; }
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

// FillBody without `shortened`, which the caller sets afterwards.
static __forceinline void FillBodyHead(COption *row, const unsigned short *label, const void *choices, unsigned char count, unsigned char kind, bool disabled)
{
    row->label = label;
    row->choices = choices;
    row->count = count;
    row->kind = kind;
    row->disabled = disabled;
    row->choiceDisabled = 0;
}

// A field was refused: closes the keyboard and shows the message `textId`.
static __forceinline void BadEntry(CB3CreateAccount1MenuPage *s, int textId)
{
    s->m_state = CB3CreateAccount1MenuPage::STATE_MESSAGE;
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    FeSetPrompt(MSGBOX_OK, g_textBank->strings[textId], ANSWER_OK, false);
}


// FUNCTION: 0x0008dc60 ?InitYesNo@COption@@
void COption::InitYesNo(int textId, bool disabled, const bool *choiceDisabled)
{
    label = g_textBank->strings[textId];
    choices = 0;
    this->disabled = disabled;
    count = 0;
    kind = OPTION_YES_NO;
    this->choiceDisabled = choiceDisabled;
    shortened = 0;
}

// FUNCTION: 0x0008dca0
// Makes the form the current screen: text buffers for the name, the masked password and confirmation and the
// e-mail, then the form's menu.
bool __stdcall EaFormShow(CB3CreateAccount1MenuPage *screen, bool nameFixed)
{
    CB3CreateAccount1MenuPage *s = screen;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = s;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    s->m_nameFixed = nameFixed;
    {
        unsigned short *t = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        s->m_texts[0] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        s->m_texts[1] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        s->m_texts[2] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x40;
        s->m_texts[3] = t;
        *t = 0;
    }
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    s->m_account = (SEaAccount *)&g_menuFlow.m_onlineCreateAccount.m_month;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_NEW_ACCOUNT_STEP_1]);
    // What the rows show of the present account; the passwords as stars.
    s->m_confirm[0] = 0;
    Utf8ToUnicode(s->m_account->name, s->m_texts[0], 0x20);
    unsigned i;
    for (i = 0; i < strlen(s->m_account->password); i++)
        s->m_texts[1][i] = '*';
    s->m_texts[1][i] = 0;
    for (i = 0; i < strlen(s->m_confirm); i++)
        s->m_texts[2][i] = '*';
    s->m_texts[2][i] = 0;
    Utf8ToUnicode(s->m_account->email, s->m_texts[3], 0x40);
    CFeListPos *header = (CFeListPos *)&s->m_list;
    header->pos = 0;
    header->count = 7;
    FillBody(&s->m_rows[0], g_textBank->strings[TEXT_ACCOUNT_NAME], s->m_texts[0], 1, OPTION_FIELD, false);
    FillBody(&s->m_rows[1], g_textBank->strings[TEXT_ACCOUNT_PASSWORD], s->m_texts[1], 1, OPTION_FIELD, false);
    FillBody(&s->m_rows[2], g_textBank->strings[TEXT_CONFIRM_PASSWORD], s->m_texts[2], 1, OPTION_FIELD, false);
    FillBody(&s->m_rows[3], g_textBank->strings[TEXT_EMAIL], s->m_texts[3], 1, OPTION_FIELD, false);
    FillBody(&s->m_rows[4], g_textBank->strings[TEXT_FORM_CONTACT_ME], 0, 0, OPTION_YES_NO, false);
    FillBody(&s->m_rows[5], g_textBank->strings[TEXT_FORM_SHARE_MY_INFO], 0, 0, OPTION_YES_NO, false);
    FillBodyHead(&s->m_rows[6], s->m_nameFixed ? g_textBank->strings[TEXT_SUBMIT] : g_textBank->strings[TEXT_CONTINUE], 0, 0, OPTION_ACTION, true);
    s->m_rows[6].shortened = 0;
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, s->m_rows);
    {
        int on = 0;
        if (g_widgetMgr.m_vOptionsSelect.Items()[4].kind == OPTION_YES_NO) {
            if (s->m_account->contactMe == 0)
                on = 1;
            g_widgetMgr.m_vOptionsSelect.SetItem(4, on, krValueColumnX[OPTION_YES_NO]);
        }
    }
    {
        int on = 0;
        if (g_widgetMgr.m_vOptionsSelect.Items()[5].kind == OPTION_YES_NO) {
            if (s->m_account->shareInfo == 0)
                on = 1;
            g_widgetMgr.m_vOptionsSelect.SetItem(5, on, krValueColumnX[OPTION_YES_NO]);
        }
    }
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, screen->IsFormValid());   // CheckForm, written out
    s->m_state = CB3CreateAccount1MenuPage::STATE_FORM;
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}

// FUNCTION: 0x0008e0c0 ?Update@CB3CreateAccount1MenuPage@@UAEXXZ
// Per-frame update while the screen is fully open: the form's rows (up/down move, left/right
// edit the row under the cursor, accept on the last row goes on, back goes back); the keyboard; a message
// about a refused entry; or the wait for an answer of the lobby server (nothing in this file enters it: the account is
// sent from the second page).
void CB3CreateAccount1MenuPage::Update()
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    CB3CreateAccount1MenuPage *s = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    switch ((unsigned char)s->m_state) {
    case STATE_MESSAGE:
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_OK)
            return;
        g_widgetMgr.m_messageBox.DoRelease();
        s->m_state = STATE_FORM;
        return;
    case STATE_FORM:
        if (g_game.input.MenuUp(0) && s->m_list.Prev()
            || g_game.input.MenuDown(0) && s->m_list.Next()) {
            g_sfx.PlayVertical();
            // The prompt for A only on CONTINUE, and only when the form is complete.
            if (s->m_list.pos == ROW_CONTINUE && s->m_rows[ROW_CONTINUE].disabled == 0) {
                unsigned __int64 *hints = &g_widgetMgr.m_prompts.m_prompts;
                g_widgetMgr.m_prompts.SetPrompts(*hints | HINT_SELECT, PADARROW_UP_DOWN);
            } else {
                unsigned __int64 *hints = &g_widgetMgr.m_prompts.m_prompts;
                g_widgetMgr.m_prompts.SetPrompts(*hints & ~(unsigned __int64)HINT_SELECT, PADARROW_UP_DOWN);
            }
            return;
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            // The first four rows open the keyboard (the password's rows masked), the two questions are switched here.
            switch (s->m_list.pos) {
            case ROW_NAME:
                if (s->m_nameFixed)
                    return;
                s->m_state = STATE_KEYBOARD;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(TEXT_LETTERS_NAME);
                w.SetTextUtf8(s->m_account->name, false);
                w.m_maxLength = 0x11;
                return;
            case ROW_PASSWORD:
                s->m_state = STATE_KEYBOARD;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(TEXT_LETTERS_PASSWORD);
                g_widgetMgr.m_onScreenKeyboard.m_masked = true;
                w.SetTextUtf8(s->m_account->password, false);
                w.m_maxLength = 0x11;
                return;
            case ROW_CONFIRM:
                s->m_state = STATE_KEYBOARD;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(TEXT_LETTERS_PASSWORD);
                g_widgetMgr.m_onScreenKeyboard.m_masked = true;
                w.SetTextUtf8(s->m_confirm, false);
                w.m_maxLength = 0x11;
                return;
            case ROW_EMAIL:
                s->m_state = STATE_KEYBOARD;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(TEXT_LETTERS_EMAIL);
                w.SetTextUtf8(s->m_account->email, false);
                return;
            case ROW_CONTACT_ME:
                s->m_account->contactMe = s->m_account->contactMe == 0;
                g_widgetMgr.m_vOptionsSelect.SetYesNo(ROW_CONTACT_ME, s->m_account->contactMe);
                return;
            case ROW_SHARE_INFO:
                s->m_account->shareInfo = s->m_account->shareInfo == 0;
                g_widgetMgr.m_vOptionsSelect.SetYesNo(ROW_SHARE_INFO, s->m_account->shareInfo);
                return;
            }
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            if (s->m_list.pos != ROW_CONTINUE)
                return;
            if (s->m_rows[ROW_CONTINUE].disabled != 0)  // the form is not complete
                return;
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
        }
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
        }
        return;
    case STATE_KEYBOARD: {              // its "done" key comes back through OnKeyboardDone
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
        CPad *pads[kNumPads];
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
            OnKeyboardCancel();
        }
        return;
    }
    case STATE_SENDING:
        CLobbyClient *lobby = &g_netSession.m_lobby;    // must stay a pointer: the call below stays virtual
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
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
        case LOBBYREQ_FAILED: {
            int code = g_netSession.m_lobby.m_lastError;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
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
        }
        return;
    }
}

// FUNCTION: 0x0008e8d0 ?OnKeyboardDone@CB3CreateAccount1MenuPage@@
// The typed text was accepted: stores it in the field the form is on and checks it. A bad entry shows a message;
// otherwise the form can go on.
// Every error must end in its own check and return.
void CB3CreateAccount1MenuPage::OnKeyboardDone()
{
    CB3CreateAccount1MenuPage *s = this;
    if (s->m_state != STATE_KEYBOARD)
        return;
    switch (s->m_list.pos) {
    case ROW_NAME:                      // 4 to 16 characters, the first no digit
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->m_account->name, 0x20);
        WStrNCpy(s->m_texts[ROW_NAME], g_widgetMgr.m_onScreenKeyboard.m_text, 0x20);
        g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_NAME, false);
        if (strlen(s->m_account->name) <= 16 && strlen(s->m_account->name) >= 4) {
            if (s->m_account->name[0] < '0' || s->m_account->name[0] > '9')
                goto ok;
            BadEntry(s, TEXT_ACCOUNT_NAME_INVALID);
            CheckForm();
            return;
        } else {
            BadEntry(s, TEXT_ACCOUNT_NAME_LENGTH);
            CheckForm();
            return;
        }
    case ROW_PASSWORD: {                // 4 to 16 characters, the same as the confirmation if that is there
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->m_account->password, 0x20);
        unsigned i;
        for (i = 0; i < strlen(s->m_account->password); i++)
            s->m_texts[ROW_PASSWORD][i] = '*';
        s->m_texts[ROW_PASSWORD][i] = 0;
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_PASSWORD].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_PASSWORD, false, krValueColumnX[type]);
        g_widgetMgr.m_onScreenKeyboard.m_masked = false;
        if (strlen(s->m_account->password) <= 16 && strlen(s->m_account->password) >= 4) {
            g_widgetMgr.m_onScreenKeyboard.m_masked = false;
            if (strlen(s->m_account->password) == 0)
                goto ok;
            if (strlen(s->m_confirm) == 0)
                goto ok;
            if (_stricmp(s->m_account->password, s->m_confirm) == 0)
                goto ok;
            BadEntry(s, TEXT_PASSWORDS_DIFFER);
            CheckForm();
            return;
        }
        BadEntry(s, TEXT_PASSWORD_LENGTH);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CONTINUE, IsFormValid());   // CheckForm, written out
        return;
    }
    case ROW_CONFIRM: {
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->m_confirm, 0x20);
        unsigned i;
        for (i = 0; i < strlen(s->m_confirm); i++)
            s->m_texts[ROW_CONFIRM][i] = '*';
        s->m_texts[ROW_CONFIRM][i] = 0;
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CONFIRM].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CONFIRM, false, krValueColumnX[type]);
        if (strlen(s->m_confirm) <= 16 && strlen(s->m_confirm) >= 4) {
            g_widgetMgr.m_onScreenKeyboard.m_masked = false;
            if (strlen(s->m_account->password) == 0)
                goto ok;
            if (strlen(s->m_confirm) == 0)
                goto ok;
            if (_stricmp(s->m_account->password, s->m_confirm) == 0)
                goto ok;
            BadEntry(s, TEXT_PASSWORDS_DIFFER);
            CheckForm();
            return;
        }
        BadEntry(s, TEXT_PASSWORD_LENGTH);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CONTINUE, IsFormValid());   // CheckForm, written out
        return;
    }
    case ROW_EMAIL: {                   // at least 6 characters, with a '.' and an '@', neither at the end
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->m_account->email, 0x40);
        WStrNCpy(s->m_texts[ROW_EMAIL], g_widgetMgr.m_onScreenKeyboard.m_text, 0x40);
        g_widgetMgr.m_vOptionsSelect.SetItemValue(ROW_EMAIL, false);
        if (strlen(s->m_account->email) < 6) {
            BadEntry(s, TEXT_EMAIL_LENGTH);
            CheckForm();
            return;
        }
        if (!strchr(s->m_account->email, '.') || !strchr(s->m_account->email, '@')) {
            BadEntry(s, TEXT_EMAIL_INVALID);
            CheckForm();
            return;
        }
        if (s->m_account->email[strlen(s->m_account->email) - 1] != '.' && s->m_account->email[strlen(s->m_account->email) - 1] != '@')
            goto ok;
        BadEntry(s, TEXT_EMAIL_INVALID);
        CheckForm();
        return;
    }
    default:
        goto ok;
    }
ok:
    s->m_state = STATE_FORM;
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CONTINUE, IsFormValid());       // CheckForm, written out
}

// FUNCTION: 0x0008eec0 ?OnKeyboardCancel@CB3CreateAccount1MenuPage@@
// The keyboard was left without accepting: back to the form, nothing stored.
void CB3CreateAccount1MenuPage::OnKeyboardCancel()
{
    if (m_state == STATE_KEYBOARD) {
        m_state = STATE_FORM;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        g_widgetMgr.m_onScreenKeyboard.m_masked = false;
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CONTINUE, IsFormValid());
    }
}

// FUNCTION: 0x0008ef10 ?CheckForm@CB3CreateAccount1MenuPage@@
// CONTINUE can be chosen only when all fields are acceptable.
void CB3CreateAccount1MenuPage::CheckForm()
{
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CONTINUE, IsFormValid());
}

// FUNCTION: 0x0008ef30 ?IsFormValid@CB3CreateAccount1MenuPage@@
// A name of 4-16 characters not starting with a digit, a password of 4-16 characters repeated in
// the confirmation field, and a plausible e-mail address.
bool CB3CreateAccount1MenuPage::IsFormValid()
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
