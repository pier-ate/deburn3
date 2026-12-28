// The first page of making an EA account, "CREATE NEW ACCOUNT - STEP 1" (CB3CreateAccount1MenuPage): name, password, its
// confirmation, e-mail address and two yes/no answers (may EA write to the player, may it pass the address on). The second page is
// online/accountdetails.cpp, the menu-flow state of both flow/newaccount.cpp. `flag` marks an account that exists already: its name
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
#include "net/netsession_min.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/voptionsselect.h"
#include "frontend/menudesc.h"
#include "frontend/menuflow.h"
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/onscreenkeyboard.h"

extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

// The form's fields.
struct SEaFormView
{
    char           m_pad00[4];
    char           confirm[0x20];       // +0x04
    COption        body[7];             // +0x24 the menu's rows
    unsigned short *text[4];            // +0xB0 name, password, confirmation, e-mail (UTF-16)
    unsigned short count;               // +0xC0 the menu's header: this is the chosen row, not a count
    unsigned short columns;             // +0xC2 the number of rows
    SEaAccount     *account;            // +0xC4
    char           state;               // +0xC8 see Update
    bool           flag;                // +0xC9
};

static __forceinline void FillBody(COption *b, const unsigned short *label, const void *choices, unsigned char count, unsigned char kind, bool disabled)
{
    b->label = label;
    b->choices = choices;
    b->count = count;
    b->kind = kind;
    b->disabled = disabled;
    b->choiceDisabled = 0;
    b->shortened = 0;
}

// FillBody without `shortened`, which the caller sets afterwards.
static __forceinline void FillBodyHead(COption *b, const unsigned short *label, const void *choices, unsigned char count, unsigned char kind, bool disabled)
{
    b->label = label;
    b->choices = choices;
    b->count = count;
    b->kind = kind;
    b->disabled = disabled;
    b->choiceDisabled = 0;
}

// A field was refused: closes the keyboard and shows message `id`.
static __forceinline void BadEntry(SEaFormView *s, int id)
{
    s->state = 2;
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    FeSetPrompt(2, g_textBank->strings[id], 0, false);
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
bool __stdcall EaFormShow(CB3CreateAccount1MenuPage *screen, bool flag)
{
    SEaFormView *s = (SEaFormView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = s;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    s->flag = flag;
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        s->text[0] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        s->text[1] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        s->text[2] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x40;
        s->text[3] = t;
        *t = 0;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x101, 3);
    g_widgetMgr.m_promptBar.Refresh();
    s->account = (SEaAccount *)&g_menuFlow.m_onlineCreateAccount.m_month;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x3CD]);
    s->confirm[0] = 0;
    Utf8ToUnicode(s->account->name, s->text[0], 0x20);
    unsigned i;
    for (i = 0; i < strlen(s->account->password); i++)
        s->text[1][i] = '*';
    s->text[1][i] = 0;
    for (i = 0; i < strlen(s->confirm); i++)
        s->text[2][i] = '*';
    s->text[2][i] = 0;
    Utf8ToUnicode(s->account->email, s->text[3], 0x40);
    SMenuHeader *header = (SMenuHeader *)&s->count;
    header->row = 0;
    header->numRows = 7;
    FillBody(&s->body[0], g_textBank->strings[0x3CE], s->text[0], 1, OPTION_FIELD, false);
    FillBody(&s->body[1], g_textBank->strings[0x3CF], s->text[1], 1, OPTION_FIELD, false);
    FillBody(&s->body[2], g_textBank->strings[0x3D0], s->text[2], 1, OPTION_FIELD, false);
    FillBody(&s->body[3], g_textBank->strings[0x3D1], s->text[3], 1, OPTION_FIELD, false);
    FillBody(&s->body[4], g_textBank->strings[0x3D2], 0, 0, OPTION_YES_NO, false);
    FillBody(&s->body[5], g_textBank->strings[0x3D3], 0, 0, OPTION_YES_NO, false);
    FillBodyHead(&s->body[6], s->flag ? g_textBank->strings[0x3F9] : g_textBank->strings[0x11E], 0, 0, OPTION_ACTION, true);
    s->body[6].shortened = 0;
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, s->body);
    {
        int on = 0;
        if (g_widgetMgr.m_vOptionsSelect.Items()[4].kind == 6) {
            if (s->account->spamA == 0)
                on = 1;
            g_widgetMgr.m_vOptionsSelect.SetItem(4, on, krItemTextCentreX[6]);
        }
    }
    {
        int on = 0;
        if (g_widgetMgr.m_vOptionsSelect.Items()[5].kind == 6) {
            if (s->account->spamB == 0)
                on = 1;
            g_widgetMgr.m_vOptionsSelect.SetItem(5, on, krItemTextCentreX[6]);
        }
    }
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, screen->IsFormValid());   // CheckForm, written out
    s->state = 0;
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}

// FUNCTION: 0x0008e0c0 ?Update@CB3CreateAccount1MenuPage@@UAEXXZ
// Per-frame update while the screen is fully open (phase 5). State 0: the form's rows (up/down move, left/right
// edit the row under the cursor, accept on the last row goes on, back goes back); 1: the keyboard; 2: a message
// about a refused entry; 3: waits for an answer of the lobby server (nothing in this file enters it: the account is
// sent from the second page).
void CB3CreateAccount1MenuPage::Update()
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    SEaFormView *s = (SEaFormView *)this;
    if (g_feFade.m_phase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    switch ((unsigned char)s->state) {
    case 2:                             // the message about a refused entry
        if (g_widgetMgr.m_messageBox.Poll(0, true) != 0)
            return;
        g_widgetMgr.m_messageBox.DoRelease();
        s->state = 0;
        return;
    case 0:                             // the form
        if (g_game.input.MenuUp(0) && ((CFeListPos *)&s->count)->Prev()
            || g_game.input.MenuDown(0) && ((CFeListPos *)&s->count)->Next()) {
            g_sfx.PlayVertical();
            // The prompt for A only on CONTINUE, and only when the form is complete.
            if (s->count == 6 && s->body[6].disabled == 0) {
                unsigned __int64 *d = &g_widgetMgr.m_prompts.m_prompts;
                g_widgetMgr.m_prompts.SetPrompts(*d | 4, 3);
            } else {
                unsigned __int64 *d = &g_widgetMgr.m_prompts.m_prompts;
                g_widgetMgr.m_prompts.SetPrompts(*d & ~4ULL, 3);
            }
            return;
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            // Rows 0 to 3 open the keyboard (the password's rows masked), 4 and 5 are switched here.
            switch (s->count) {
            case 0:
                if (s->flag)
                    return;
                s->state = 1;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(0x280);
                w.SetTextUtf8(s->account->name, false);
                w.m_maxLength = 0x11;
                return;
            case 1:
                s->state = 1;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(0xC43);
                g_widgetMgr.m_onScreenKeyboard.m_masked = true;
                w.SetTextUtf8(s->account->password, false);
                w.m_maxLength = 0x11;
                return;
            case 2:
                s->state = 1;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(0xC43);
                g_widgetMgr.m_onScreenKeyboard.m_masked = true;
                w.SetTextUtf8(s->confirm, false);
                w.m_maxLength = 0x11;
                return;
            case 3:
                s->state = 1;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                w.Show(true, 0);
                w.SetAllowableCharacters(0x281);
                w.SetTextUtf8(s->account->email, false);
                return;
            case 4:
                s->account->spamA = s->account->spamA == 0;
                g_widgetMgr.m_vOptionsSelect.SetSeparatorOn(4, s->account->spamA);
                return;
            case 5:
                s->account->spamB = s->account->spamB == 0;
                g_widgetMgr.m_vOptionsSelect.SetSeparatorOn(5, s->account->spamB);
                return;
            }
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            if (s->count != 6)
                return;
            if (((char *)s)[0xAA] != 0) // body[6].disabled: the form is not complete
                return;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.acceptPad;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    case 1: {                           // the keyboard; its "done" key comes back through OnKeyboardDone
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
            w.PressKey(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            w.SelectShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            w.SelectCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectSymbols();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            FinishForm();
        }
        return;
    }
    case 3:                             // the lobby's answer: 0 none yet, 1 an error, 2 done
        CLobbyClient *lobby = &g_netSession.m_lobby;    // must stay a pointer: the call below stays virtual
        switch (lobby->GetLobbyStatus()) {
        case 0:
            return;
        case 2:
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            s->state = 2;
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short **strings = g_textBank->strings;
            const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
            return;
        }
        }
        return;
    }
}

// FUNCTION: 0x0008e8d0 ?OnKeyboardDone@CB3CreateAccount1MenuPage@@
// The typed text was accepted: stores it in the field the form is on (0 name, 1 password, 2 its
// confirmation, 3 e-mail) and checks it. A bad entry shows a message; otherwise the form can go on.
// Every error must end in its own check and return.
void CB3CreateAccount1MenuPage::OnKeyboardDone()
{
    SEaFormView *s = (SEaFormView *)this;
    if (s->state != 1)
        return;
    switch (s->count) {
    case 0:
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->account->name, 0x20);
        WStrNCpy(s->text[0], g_widgetMgr.m_onScreenKeyboard.m_text, 0x20);
        g_widgetMgr.m_vOptionsSelect.SetItemOn(0, false);
        if (strlen(s->account->name) <= 16 && strlen(s->account->name) >= 4) {
            if (s->account->name[0] < '0' || s->account->name[0] > '9')
                goto ok;
            BadEntry(s, 0x3D5);
            CheckForm();
            return;
        } else {
            BadEntry(s, 0x3D4);
            CheckForm();
            return;
        }
    case 1: {
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->account->password, 0x20);
        unsigned i;
        for (i = 0; i < strlen(s->account->password); i++)
            s->text[1][i] = '*';
        s->text[1][i] = 0;
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, false, krItemTextCentreX[type]);
        g_widgetMgr.m_onScreenKeyboard.m_masked = false;
        if (strlen(s->account->password) <= 16 && strlen(s->account->password) >= 4) {
            g_widgetMgr.m_onScreenKeyboard.m_masked = false;
            if (strlen(s->account->password) == 0)
                goto ok;
            if (strlen(s->confirm) == 0)
                goto ok;
            if (_stricmp(s->account->password, s->confirm) == 0)
                goto ok;
            BadEntry(s, 0x3D7);
            CheckForm();
            return;
        }
        BadEntry(s, 0x3D6);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, IsFormValid());   // CheckForm, written out
        return;
    }
    case 2: {
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->confirm, 0x20);
        unsigned i;
        for (i = 0; i < strlen(s->confirm); i++)
            s->text[2][i] = '*';
        s->text[2][i] = 0;
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[2].kind;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(2, false, krItemTextCentreX[type]);
        if (strlen(s->confirm) <= 16 && strlen(s->confirm) >= 4) {
            g_widgetMgr.m_onScreenKeyboard.m_masked = false;
            if (strlen(s->account->password) == 0)
                goto ok;
            if (strlen(s->confirm) == 0)
                goto ok;
            if (_stricmp(s->account->password, s->confirm) == 0)
                goto ok;
            BadEntry(s, 0x3D7);
            CheckForm();
            return;
        }
        BadEntry(s, 0x3D6);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, IsFormValid());   // CheckForm, written out
        return;
    }
    case 3: {
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, s->account->email, 0x40);
        WStrNCpy(s->text[3], g_widgetMgr.m_onScreenKeyboard.m_text, 0x40);
        g_widgetMgr.m_vOptionsSelect.SetItemOn(3, false);
        if (strlen(s->account->email) < 6) {
            BadEntry(s, 0x3D8);
            CheckForm();
            return;
        }
        if (!strchr(s->account->email, '.') || !strchr(s->account->email, '@')) {
            BadEntry(s, 0x3D9);
            CheckForm();
            return;
        }
        if (s->account->email[strlen(s->account->email) - 1] != '.' && s->account->email[strlen(s->account->email) - 1] != '@')
            goto ok;
        BadEntry(s, 0x3D9);
        CheckForm();
        return;
    }
    default:
        goto ok;
    }
ok:
    s->state = 0;
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, IsFormValid());       // CheckForm, written out
}

// FUNCTION: 0x0008eec0 ?FinishForm@CB3CreateAccount1MenuPage@@
// The keyboard was left without accepting: back to the form, nothing stored.
void CB3CreateAccount1MenuPage::FinishForm()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        g_widgetMgr.m_onScreenKeyboard.m_masked = false;
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, IsFormValid());
    }
}

// FUNCTION: 0x0008ef10 ?CheckForm@CB3CreateAccount1MenuPage@@
// CONTINUE can be chosen only when all fields are acceptable.
void CB3CreateAccount1MenuPage::CheckForm()
{
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(6, IsFormValid());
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
