// The screen of a message from another player (CB3OnlineReadMailMenuPage, g_screenMgr+0x6DF4): answer it on the keyboard, block
// the sender's messages, report them (RESULT_REPORT_SENDER) or leave. The sender's name and the text are in g_menuFlow.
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
inline float UnplacedConstants269(float r) { return r * krPopupWidth; }
#include "frontend/online/messagereply.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"
#include "frontend/menuflow.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "game/b3game.h"
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "cg1/buddyclient.h"
#include "frontend/screenmgr.h"

// FUNCTION: 0x000af7b0 ?Activate@CB3OnlineReadMailMenuPage@@
// Makes the screen current: the title, the message, and a menu of four entries, or of one (leave) when the
// message can't be answered. The odd temporaries in both arms must stay.
bool CB3OnlineReadMailMenuPage::Activate()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    BuddyApiRefT *buddyApi;
    CMenuItem *closeItemB;
    SetCurrentScreen(this);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_FRIENDS]);
    char single = false;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    BuddyRosterT *entry;
    {
        buddyApi = g_buddyClient.m_ref;
        entry = BuddyApiFind(buddyApi, g_menuFlow.m_onlineBuddies.m_name);
    }
    if (entry) {
        single = (BuddyRosterIsNoReply(entry) == 1);
    }
    if (single) {
        m_list.pos = ROW_CLOSE;
        {
            CMenuItem *closeItem;
            m_list.count = 1;
            CMenuItem *items = m_items;
            items[ROW_CLOSE].text = g_textBank->strings[TEXT_CLOSE];
            {
                closeItem = ((CMenuItem *)items);
            }
            {
                closeItemB = items;
                closeItem[0].disabled = false;
                ((CMenuItem *)closeItemB)[0].isNew = false;
            }
        }
    } else {
        m_list.pos = ROW_REPLY;
        m_list.count = ROWS;
        m_items[ROW_REPLY].text = g_textBank->strings[TEXT_REPLY];
        m_items[ROW_REPLY].disabled = false;
        CMenuItem *items = m_items;
        m_items[ROW_REPLY].isNew = false;
        items[ROW_CLOSE].text = g_textBank->strings[TEXT_CLOSE];
        items = m_items;
        m_items[ROW_CLOSE].isNew = items[ROW_CLOSE].disabled = false;
        m_items[ROW_BLOCK].text = g_textBank->strings[TEXT_BLOCK_MAIL];
        m_items[ROW_BLOCK].disabled = false;
        m_items[ROW_BLOCK].isNew = false;
        m_items[ROW_REPORT].text = g_textBank->strings[TEXT_FEEDBACK];
        m_items[ROW_REPORT].disabled = false;
        m_items[ROW_REPORT].isNew = false;
    }
    g_widgetMgr.m_vSelect.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, &m_list, m_items, false, 172.0f, false);
    g_widgetMgr.m_buddyReadMail.Prepare(g_menuFlow.m_onlineBuddies.m_name, g_menuFlow.m_onlineBuddies.m_date,
                                   g_menuFlow.m_onlineBuddies.m_text);
    m_state = STATE_MENU;
    return true;
}

// FUNCTION: 0x000af960 ?Update@CB3OnlineReadMailMenuPage@@
void CB3OnlineReadMailMenuPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    switch (m_state) {
    case STATE_MENU:
        UpdateMenu();
        break;
    case STATE_KEYBOARD:
        UpdateKeyboard();
        break;
    case STATE_BLOCKED:
        PollResultPrompt();
        break;
    case STATE_ASK_BLOCK:
        PollBlockQuestion();
        break;
    case STATE_ASK_CLOSE:
        PollLeavePrompt();
        break;
    case STATE_SENDING:
        PollPrompt();
        break;
    }
}
void SentMailCallback(bool sent, int index, int error, void *user);

// FUNCTION: 0x000af9e0
// The answer was typed (called by the flow): sends the text to the selected player, then waits on
// the prompt; an empty text goes back to the menu. The two texts are the wrong way round: "sending the mail" (without a
// button) when it could not be sent, "not delivered" while it is under way (SentMailCallback then replaces it).
void CB3OnlineReadMailMenuPage::SendEnteredText()
{
    switch (m_state) {
    case STATE_KEYBOARD:
        break;
    default:
        return;
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    const UTF16 *typed = g_widgetMgr.m_onScreenKeyboard.m_text;
    if (WStrLen(typed) > 0) {
        char buddyName[16];
        char text[200];
        UnicodeToUtf8(typed, text, 200);
        g_widgetMgr.m_buddyDisplay.GetSelectedName(buddyName);
        g_buddyClient.m_sendDone = SentMailCallback;
        g_buddyClient.m_sendUser = this;
        int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, buddyName, text,
                                                         BuddySendCallback, &g_buddyClient));
        if (error != 0) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_SENDING_MAIL], ANSWER_NONE, false);
        } else {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], ANSWER_OK, false);
        }
        m_state = STATE_SENDING;
    } else {
        m_state = STATE_MENU;
    }
}

// FUNCTION: 0x000afb60 ?PollPrompt@CB3OnlineReadMailMenuPage@@
// The message about the answer: OK goes back to the menu.
void CB3OnlineReadMailMenuPage::PollPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        m_state = STATE_MENU;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        g_widgetMgr.m_messageBox.DoRelease();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000afbe0 ?CloseKeyboard@CB3OnlineReadMailMenuPage@@
// Closes the keyboard, back to the menu; nothing is waited for here.
void CB3OnlineReadMailMenuPage::CloseKeyboard()
{
    switch (m_state) {
    case STATE_KEYBOARD:
        m_state = STATE_MENU;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        break;
    }
}

// FUNCTION: 0x000afc00
// The message was sent, or not (callback of BuddyApiSendText): says so and clears the row flag of `index` in the
// friends list if it is on screen. Each arm must keep its own FeSetPrompt call.
void SentMailCallback(bool sent, int index, int error, void *user)
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (!sent) {
        if (error == ONLINEERROR_NO_SLOTS)      // here: the receiver's mailbox is full
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAILBOX_FULL], ANSWER_OK, false);
        else
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], ANSWER_OK, false);
    } else {
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAIL_SENT], ANSWER_OK, false);
    }
    if (index >= g_widgetMgr.m_buddyDisplay.m_scroll && index < g_widgetMgr.m_buddyDisplay.m_scroll + 9)
        g_widgetMgr.m_buddyDisplay.m_rows[index - g_widgetMgr.m_buddyDisplay.m_scroll].cell[1].draw = 0;
}

// FUNCTION: 0x000afcd0 ?UpdateMenu@CB3OnlineReadMailMenuPage@@
// The menu: accept runs the highlighted entry; back asks the leave question; up/down move the
// cursor.
void CB3OnlineReadMailMenuPage::UpdateMenu()
{
    if (g_game.input.MenuAccept(0)) {
        switch (m_list.pos) {
        case ROW_REPLY:
            m_state = STATE_KEYBOARD;
            g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
            break;
        case ROW_CLOSE: {
            m_state = STATE_ASK_CLOSE;
            const unsigned short *text = g_textBank->strings[TEXT_CLOSING_DELETES_MAIL];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK_CANCEL].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK_CANCEL].first]];
            if (g_promptButtons[MSGBOX_OK_CANCEL].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK_CANCEL].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK_CANCEL, text, button1, button2, ANSWER_CANCEL, false);
            break;
        }
        case ROW_BLOCK: {
            m_state = STATE_ASK_BLOCK;
            const unsigned short *text = g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
            if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, ANSWER_NO, false);
            break;
        }
        case ROW_REPORT:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_REPORT_SENDER;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        }
    } else if (g_game.input.MenuBack(0)) {
        const unsigned short *text = g_textBank->strings[TEXT_CLOSING_DELETES_MAIL];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_OK_CANCEL].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK_CANCEL].first]];
        if (g_promptButtons[MSGBOX_OK_CANCEL].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK_CANCEL].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK_CANCEL, text, button1, button2, ANSWER_CANCEL, false);
        m_state = STATE_ASK_CLOSE;
    } else if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    }
}

// FUNCTION: 0x000aff30 ?UpdateKeyboard@CB3OnlineReadMailMenuPage@@
// The keyboard's input; back returns to the menu. Left must be this loop, and the rest
// one else-if chain without `return` in its arms.
void CB3OnlineReadMailMenuPage::UpdateKeyboard()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad && pad->menu.rep[kMenuLeft].pressed) {
            keyboard.SelectNextLeft();
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
            return;
        }
    }
    if (g_game.input.MenuRight(0)) {
        keyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        keyboard.SelectNextUp();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuDown(0)) {
        keyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        keyboard.PressKey(keyboard.m_selectedKey);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        keyboard.PressShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
        keyboard.PressCapsLock();
        g_sfx.PlayKbSelect();
    } else {
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        bool pressed = false;
        if (pad)
            pressed = pad->menu.rep[kMenuBlack].pressed != 0;
        if (pressed) {
            keyboard.PressSymbols();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        bool pressed = false;
        if (pad)
            pressed = pad->menu.rep[kMenuWhite].pressed != 0;
        if (pressed) {
            g_sfx.PlayKbSelect();
            keyboard.PressAccents();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        m_state = STATE_MENU;
        keyboard.Show(false, 0);
    }
    }
}

// FUNCTION: 0x000b0160 ?PollResultPrompt@CB3OnlineReadMailMenuPage@@
// Whether the sender's messages are blocked now: OK leaves the screen.
void CB3OnlineReadMailMenuPage::PollResultPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000b01f0 ?MailBanBuddyCallback@@YAX_NPAX@Z
// The sender's messages are blocked now, or not (0xB0270 stores this callback at 0x57C2BC): says so.
void MailBanBuddyCallback(bool worked, void *user)
{
    g_widgetMgr.m_messageBox.DoRelease();
    if (worked)
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_BLOCKED], ANSWER_OK, false);
    else
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], ANSWER_OK, false);
}

// FUNCTION: 0x000b0270
// "Block messages from this person?": yes asks the server for it (the sender's name is at g_menuFlow+0x71E) and waits for the
// answer, no goes back to the menu.
void CB3OnlineReadMailMenuPage::PollBlockQuestion()
{
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case ANSWER_YES: {
        g_buddyClient.m_muteDone = MailBanBuddyCallback;
        g_buddyClient.m_muteUser = this;
        int error = BuddyTranslateError(BuddyApiMute(g_buddyClient.m_ref,
                                                            g_menuFlow.m_onlineBuddies.m_name,
                                                            BuddyMuteCallback, &g_buddyClient));
        g_widgetMgr.m_messageBox.DoRelease();
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, g_menuFlow.m_onlineBuddies.m_name);
            if (entry)
                BuddyRosterFreeMsgs(entry, error);
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_BLOCKING_MESSAGES], ANSWER_NONE, false);
        } else {
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], ANSWER_OK, false);
        }
        m_state = STATE_BLOCKED;
        break;
    }
    case ANSWER_NO:
        m_state = STATE_MENU;
        g_widgetMgr.m_messageBox.DoRelease();
        break;
    }
}

// FUNCTION: 0x000b03b0 ?PollLeavePrompt@CB3OnlineReadMailMenuPage@@
// The leave question: OK leaves the screen, cancel goes back to the menu.
void CB3OnlineReadMailMenuPage::PollLeavePrompt()
{
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case ANSWER_OK:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        PlayFeStartSound();
        break;
    case ANSWER_CANCEL:
        m_state = STATE_MENU;
        g_widgetMgr.m_messageBox.DoRelease();
        return;
    }
}
