// The Xbox Live sign-in screen (CB3OnlineSignInPage): choose an account, type its passcode with the pad, wait for the
// sign-in, and the messages when it fails.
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
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "frontend/online/signin.h"
#include "net/netsession.h"
#include "audio/musicplayerdata.h"
#include "frontend/online/boardinput.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "cg1/netconn.h"
#include "frontend/online/lobbypage.h"                 // g_pads
#include "frontend/online/creategame.h"
#include "frontend/fecommon.h"
#include "game/b3game.h"                 // g_game.input
#include "cg1/xnetlink.h"
#include "frontend/felist.h"           // CFeListPos
#include "frontend/screenmgr.h"         // CMenuItem
#include "cg1/unicode.h"
#include "frontend/feheap.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
// The kError.. ones belong to the entry of the pass code (ShowPasscode); an error has a message box.
const float krPassCodeTextHeight   = 32.0f;
const float krMessageTextHeight = 32.0f;

const CVec2 kErrorPosition(krMenuTotalWidth * 0.5f, 168.0f);            // 0x00405E90 320
const CVec2 kPassCodePivot(0.5f, 0.5f);                                    // 0x00405E98
const CVec2 kPassCodePanelAnchor(64.0f, 112.0f);                           // 0x00405EA0
const CVec2 kPassCodePanelSize(513.0f, 225.0f);                            // 0x00405EA8
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405EB0 320
const float krMessageBoxPixelWidth = 512.0f - krTilePixels;             // 0x0056F598 496
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405EB8
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405EC0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405EC8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants272(float r) { return r * krPopupWidth; }

// ONLY-MATCHING: these addresses must be taken somewhere, so that the two members are read again after other stores. The
// linker drops the array.
__declspec(selectany) void *volatile g_linkEscapeOnlineFe[] = { &g_frontEndShared.m_startFlag, &g_frontEndShared.m_result };
#include "frontend/feicons.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/terms.h"                    // g_feTextBoxParams
#include "frontend/barsprites.h"
#include "frontend/online/connecting.h"           // g_xnetLink
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// 0x31AAD1 (XONLINE library): starts the download of a title update; 0x210CC0: XlUserLaunch of the online library
// (eaonline/xluserxbox.h), leaves the game for the Dashboard's page that fits the sign-in's message.
extern "C" int __stdcall XOnlineTitleUpdate(int arg);
extern void SessionHelper_210CC0(int users, int arg);

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000b2fb0 ?OnlineMessageGroup@@
// The message (entry of g_onlineMessages) for a kind of sign-in error.
int OnlineMessageGroup(unsigned kind)
{
    switch (kind) {
    case ACCOUNTERROR_SERVICE:
        return CB3OnlineSignInPage::MESSAGE_CANNOT_CONNECT;
    case ACCOUNTERROR_UPDATE:
        return CB3OnlineSignInPage::MESSAGE_UPDATE_REQUIRED;
    case ACCOUNTERROR_MUST_READ:
        return CB3OnlineSignInPage::MESSAGE_MUST_READ;
    case ACCOUNTERROR_NEW_MESSAGE:
        return CB3OnlineSignInPage::MESSAGE_NEW_MESSAGE;
    case ACCOUNTERROR_NOT_CURRENT:
        return CB3OnlineSignInPage::MESSAGE_NOT_CURRENT;
    case ACCOUNTERROR_PASS_CODE:
        return CB3OnlineSignInPage::MESSAGE_WRONG_PASS_CODE;
    case ACCOUNTERROR_ELSEWHERE:
        return CB3OnlineSignInPage::MESSAGE_SIGNED_IN_ELSEWHERE;
    case ACCOUNTERROR_NO_ACCOUNTS:
        return CB3OnlineSignInPage::MESSAGE_LOAD_FAILED;
    default:
        return CB3OnlineSignInPage::MESSAGE_SERVICE_BUSY;
    }
}

// FUNCTION: 0x000b3020 ?Activate@CB3OnlineSignInPage@@
// Makes this the current screen: text buffers, the title widgets and help line, then the list of accounts when the console is
// connected already, else only the title until it is.
bool CB3OnlineSignInPage::Activate()
{
    CB3OnlineSignInPage *view = this;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    for (int i = 0; i < 0x28; i++) {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        view->m_texts[i] = text;
    }
    unsigned short *buffer = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x200;
    view->m_promptText = buffer;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *help = g_textBank->strings[TEXT_RETRIEVING_GAMERTAG];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);
    view->m_error = -1;
    view->m_accountName[0] = 0;
    view->m_password[0] = 0;
    m_waitFrames = 0;
    m_exitAction = EXIT_MESSAGE;
    if (g_netSession.m_link.m_connected) {
        ShowAccountList();
        m_state = STATE_ACCOUNTS;
    } else {
        m_state = STATE_CONNECTING;
        if (g_widgetMgr.m_heading.m_active)
            g_widgetMgr.m_heading.Release();
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SELECT_GAMERTAG]);
    }
    view->m_passcodeFailures = 0;
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
    }
    return true;
}

// FUNCTION: 0x000b31d0 ?Update@CB3OnlineSignInPage@@UAEXXZ
// The screen's update, by state. The wait for the sign-in is given up after 720 updates (12 seconds). Only Activate sets the
// count back, so a second try, after a wrong pass code for example, has what the first one left.
void CB3OnlineSignInPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch (m_state) {
    case STATE_CONNECTING:
        UpdateSessionStart();
        return;
    case STATE_ACCOUNTS:
        UpdateAccountList();
        return;
    case STATE_SIGNING_IN:
        m_waitFrames++;
        if (m_waitFrames > 720) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
        } else {
            PollUserState();
        }
        return;
    case STATE_PROMPT: {
        int answer = g_widgetMgr.m_messageBox.Poll(0, true);
        if (answer == ANSWER_OK || answer == ANSWER_YES)
            ShowAccountList();
        return;
    }
    case STATE_ERROR:
        PollErrorPrompt();
        return;
    case STATE_PASS_CODE:
        UpdatePasscode();
        return;
    case STATE_ASK_LEAVE:
        PollExitPrompt();
        return;
    }
}

// FUNCTION: 0x000b3340 ?ShowAccountList@CB3OnlineSignInPage@@
// Starts the sign-in list: closes the open widgets, has the library read the accounts (unless it waits for the choice already),
// and builds the menu: "create new account", "manage accounts", then one entry per account. Without accounts only the first can
// be reached. `list` must be set in each arm.
void CB3OnlineSignInPage::ShowAccountList()
{
    if (g_widgetMgr.m_heading.m_active) {
        g_widgetMgr.m_heading.Release();
    }
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SELECT_GAMERTAG]);
    m_state = STATE_ACCOUNTS;
    if (g_widgetMgr.m_scrollVSelect.m_active) {
        g_widgetMgr.m_scrollVSelect.DoRelease();
    }
    if (g_widgetMgr.m_vOptionsSelect.m_active) {
        g_widgetMgr.m_vOptionsSelect.Release();
    }
    if (g_widgetMgr.m_messageBox.m_active) {
        g_widgetMgr.m_messageBox.DoRelease();
    }
    XlUserRefT *ref = (XlUserRefT *) RawAt < void * > (&g_netSession, 0x9344);     // g_netSession.m_link.m_users
    if (XlUserGetState(ref) != XLUSER_CHOOSE) {
        XlUserSetState(ref, XLUSER_READING);
    }
    m_users.m_count = 0;
    g_xnetLink.UpdateUsers(&m_users);
    CFeListPos *list;
    if (m_users.m_count > 0) {
        int count = m_users.m_count + 2;
        list = &m_list;
        list->pos = 2;
        list->count = count;
        for (int i = 0; i < m_users.m_count; i++) {
            Utf8ToUnicode(m_users.m_names[i], m_texts[i], 0x32);
            CMenuItem *item = &m_items[i + 2];
            item->text = m_texts[i];
            item->disabled = false;
        }
    } else {
        list = &m_list;
        list->pos = 0;
        list->count = 1;
    }
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[TEXT_CREATE_NEW_ACCOUNT];
    items->disabled = false;
    m_items[1].text = g_textBank->strings[TEXT_MANAGE_ACCOUNTS];
    m_items[1].disabled = false;
    g_widgetMgr.m_scrollVSelect.Setup(list, items);
    g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_SELECT_GAMERTAG], false, false, 80.0f);
}

// 0xB4100: polls the pads for a typed character (0 when none); 0xB3840: shows "signing in to Xbox Live".
int  OnlineReadPadChar();
void OnlineEnterWait();

// FUNCTION: 0x000b34f0 ?UpdateAccountList@CB3OnlineSignInPage@@
// The sign-in list's state: rebuilds the list when the
// accounts change, then up/down move the cursor, accept picks the entry (an account: starts signing it
// in; the first two: the prompt before leaving for the dashboard) and back leaves the screen.
// The names must be read through `v`, the count through `users`, and `flags` before the stores.
void CB3OnlineSignInPage::UpdateAccountList()
{
    CB3OnlineSignInPage *v = this;
    SXlUserList *users = &v->m_users;
    if (!g_xnetLink.UpdateUsers(users)) {
        g_widgetMgr.m_scrollVSelect.DoRelease();
        int n = users->m_count;
        if (n > 0) {
            v->m_list.pos = 2;
            v->m_list.count = (unsigned short)(n + 2);
            for (int i = 0; i < users->m_count; i++) {
                Utf8ToUnicode(v->m_users.m_names[i], v->m_texts[i], 0x32);
                CMenuItem &item = v->m_items[2 + i];
                item.text = v->m_texts[i];
                item.disabled = false;
            }
        } else {
            v->m_list.pos = 0;
            v->m_list.count = 1;
        }
        CMenuItem &newAccount = v->m_items[0];
        newAccount.text = g_textBank->strings[TEXT_CREATE_NEW_ACCOUNT];
        newAccount.disabled = false;
        CMenuItem &manage = v->m_items[1];
        manage.text = g_textBank->strings[TEXT_MANAGE_ACCOUNTS];
        manage.disabled = false;
        g_widgetMgr.m_scrollVSelect.Setup(&v->m_list, v->m_items);
    }
    // Up and down.
    CFeListPos *list = &v->m_list;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            if (list->pos != 0) {
                list->pos--;
                return;
            }
            break;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuDown].pressed) {
            if (list->pos + 1 < list->count) {
                list->pos++;
                return;
            }
            break;
        }
    }
    if (g_game.input.MenuAccept(0)) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        if (list->pos == 0 || list->pos == 1) {
            m_exitAction = list->pos != 0;          // EXIT_NEW_ACCOUNT or EXIT_MANAGE_ACCOUNTS
            OnlineAskLeaveForDashboard();
            m_state = STATE_ASK_LEAVE;
            m_exitResult = CFrontEndShared::RESULT_BACK;
        } else {
            // The game that the player may create later starts with six players and three laps.
            SLobbyGameInfo *game = &((CB3OnlineGameCreateOptionsPage *)&g_screenMgr.m_onlineGameCreateOptions)->m_game;
            memset(game, 0, sizeof(SLobbyGameInfo));
            unsigned flags = game->m_word18;
            game->m_maxPlayers = 6;
            game->m_numLaps = 3;
            game->m_word18 = (flags & 0xFF01FFFF) | 0x10000;    // m_redTeamInfiniteBoost = 1
            strcpy(m_accountName, v->m_users.m_names[list->pos - 2]);
            g_xnetLink.SelectUser(m_accountName);
            m_account = list->pos - 2;
            m_state = STATE_SIGNING_IN;
            OnlineEnterWait();
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuBack].pressed) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
            break;
        }
    }
}

extern CVec2 g_signInWaitPanelPivot;               // 0x004A30F8 (0, 0)
extern CVec2 g_passcodePanelPivot;               // 0x004A30F0 (0, 0)

// The vector must be made in this helper, not in OnlineEnterWait itself: else functions further down (AddHint 0xD3F30,
// AddDpadHint 0xD45E0) take their parameters in other registers.
static __forceinline void WaitTextBoxOffset()
{
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
}

// FUNCTION: 0x000b3840 ?OnlineEnterWait@@YAXXZ
// Closes the open prompts and the passcode widget for the waiting state: replaces the text box and its panel
// by "signing in to Xbox Live", under the title "select gamertag".
void OnlineEnterWait()
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.m_text);
        if (g_widgetMgr.m_text.m_panel) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.m_panel);
            g_widgetMgr.m_text.m_panel = 0;
        }
        g_widgetMgr.m_text.m_text = 0;
    }
    // ShowTextPanel (frontend/textpanel.h) written out; the texture must be read twice (`texture`, `root`).
    const unsigned short *text = g_textBank->strings[TEXT_SIGNING_IN_TO_LIVE];
    int texture = g_frontEndShared.m_spritePool.m_rootNode;
    g_widgetMgr.m_text.m_active = true;
    g_widgetMgr.m_text.m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    WaitTextBoxOffset();
    g_feTextBoxParams.lineGap = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krMessageTextHeight;
    g_feTextBoxParams.firstLine = -1;
    g_feTextBoxParams.lastLine = -1;
    // Must be stored and then called through the member, no local.
    g_widgetMgr.m_text.m_text = g_frontEndShared.m_spritePool.Alloc(root, g_widgetMgr.m_text.m_layer + 1);
    g_widgetMgr.m_text.m_text->SetupTextBox(krMessageBoxPixelWidth, &kMessagePosition, &kMessagePivot, &g_frontEndShared,
                                                                 text, &g_feTextBoxParams, 3, 0);
    g_widgetMgr.m_text.m_panel = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(texture, g_widgetMgr.m_text.m_layer);
    g_widgetMgr.m_text.m_panel = panel;
    panel->SetupPanelEx(&kPanelAnchor, &g_signInWaitPanelPivot, &kPanelSize, 0x1b, 0);
    g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_SIGNING_IN_TO_LIVE], false, false, 80.0f);
    if (g_widgetMgr.m_heading.m_active)
        g_widgetMgr.m_heading.Release();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SELECT_GAMERTAG]);
    if (g_widgetMgr.m_scrollVSelect.m_active)
        g_widgetMgr.m_scrollVSelect.DoRelease();
    if (g_widgetMgr.m_passCode.m_active) {
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_passCode.m_layer, g_widgetMgr.m_passCode.m_panel);
        g_widgetMgr.m_passCode.m_panel = 0;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_passCode.m_layer + 1, g_widgetMgr.m_passCode.m_textSprite);
        g_widgetMgr.m_passCode.m_active = false;
    }
    if (g_widgetMgr.m_prompts.m_active) {
        CFeWidget *w = &g_widgetMgr.m_prompts;
        w->Release();
    }
    g_widgetMgr.m_prompts.Prepare(0, 0);
}

// Per EMessage: the text id and the kind of message box, MSGBOX_ (0x003EB0D0, 8 bytes each).
struct SOnlineMessage { int textId; int prompt; };
extern SOnlineMessage g_onlineMessages[];   // 0x003EB0D0

// FUNCTION: 0x000b3a80 ?PollUserState@CB3OnlineSignInPage@@
// Asks how the sign-in goes: when it is done it leaves for the next screen, when a passcode is wanted it
// opens that, on an error it shows that error's message (after the third wrong passcode another one).
void CB3OnlineSignInPage::PollUserState()
{
    XlUserRefT *ref = g_netSession.m_link.m_users;
    int state = XlUserGetState(ref);
    switch (XlUserGetError(ref, state)) {
    case XLUSERERROR_NONE:
    case XLUSERERROR_OTHER_STATE:       // the state has just changed
        switch (state) {
        case XLUSER_SIGNED_IN:
            OnlineScreenAccept();
            break;
        case XLUSER_PASS_CODE:
            ShowPasscode();
            break;
        }
        return;
    case XLUSERERROR_FAILED: {
        int kind = XlUserMessageIndex(ref, XlUserGetMessage(ref, state));
        int group = OnlineMessageGroup(kind);
        m_error = group;
        if (group == MESSAGE_WRONG_PASS_CODE) {
            m_passcodeFailures++;
            if (m_passcodeFailures >= 3)
                m_error = MESSAGE_TOO_MANY_PASS_CODES;
        }
        const unsigned short *text = g_textBank->strings[g_onlineMessages[m_error].textId];
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        int prompt = g_onlineMessages[m_error].prompt;
        if (prompt == MSGBOX_CUSTOM)
            g_widgetMgr.m_messageBox.SetPromptTexts(prompt, text, g_textBank->strings[TEXT_START_TROUBLESHOOTER],
                                               g_textBank->strings[TEXT_PROMPT_CANCEL], ANSWER_CUSTOM_2, false);
        else
            g_widgetMgr.m_messageBox.SetPrompt(prompt, text, ANSWER_NONE, false);
        m_state = STATE_ERROR;
        return;
    }
    }
}

// FUNCTION: 0x000b3c40 ?PollErrorPrompt@CB3OnlineSignInPage@@
// The error message was answered. What follows depends on the message: a prompt before leaving the game for the
// dashboard (the troubleshooter, the title update, a Live message), signing in again, typing the passcode again, or back.
void CB3OnlineSignInPage::PollErrorPrompt()
{
    int answer = g_widgetMgr.m_messageBox.Poll(0, true);
    switch (m_error) {
    case MESSAGE_CANNOT_CONNECT:
    case MESSAGE_MUST_READ:
    case MESSAGE_NOT_CURRENT:
        if (answer == ANSWER_OK || answer == ANSWER_YES || answer == ANSWER_CUSTOM_1) {
            OnlineAskLeaveForDashboard();
            m_exitResult = CFrontEndShared::RESULT_BACK;
            m_exitAction = EXIT_MESSAGE;
            m_state = STATE_ASK_LEAVE;
        } else if (answer == ANSWER_CANCEL || answer == ANSWER_NO || answer == ANSWER_CUSTOM_2) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
        }
        return;
    case MESSAGE_NEW_MESSAGE:
        if (answer == ANSWER_OK || answer == ANSWER_YES) {
            OnlineAskLeaveForDashboard();
            m_exitResult = CFrontEndShared::RESULT_DONE;
            m_exitAction = EXIT_MESSAGE;
            m_state = STATE_ASK_LEAVE;
        } else if (answer == ANSWER_CANCEL || answer == ANSWER_NO) {
            g_xnetLink.SelectUser(m_accountName);
            m_state = STATE_SIGNING_IN;
            OnlineEnterWait();
        }
        return;
    case MESSAGE_WRONG_PASS_CODE:
        if (answer == ANSWER_OK)
            ShowPasscode();
        return;
    case MESSAGE_SERVICE_BUSY:
    case MESSAGE_TOO_MANY_PASS_CODES:
    case MESSAGE_SIGNED_IN_ELSEWHERE:
    case MESSAGE_LOAD_FAILED:
        if (answer == ANSWER_OK || answer == ANSWER_YES)
            goto backSound;
        return;
    case MESSAGE_UPDATE_REQUIRED:
        if (answer == ANSWER_OK || answer == ANSWER_YES) {
            OnlineAskLeaveForDashboard();
            m_exitResult = CFrontEndShared::RESULT_BACK;
            m_exitAction = EXIT_TITLE_UPDATE;
            m_state = STATE_ASK_LEAVE;
            return;
        }
        if (answer != ANSWER_CANCEL && answer != ANSWER_NO)
            return;
    backSound:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
}

// The same for ShowPasscode. The vector must be made in this helper.
static __forceinline void ClearTextBoxOffset()
{
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
}

// FUNCTION: 0x000b3e70 ?ShowPasscode@CB3OnlineSignInPage@@
// Shows the passcode entry for the chosen account: formats the prompt text with the account's name, puts
// it in the text box with its panel (like OnlineEnterWait) and empties the passcode ("0000" with length 0).
__declspec(noinline) void CB3OnlineSignInPage::ShowPasscode()
{
    CONV_STACK_THIS();
    CB3OnlineSignInPage *view = this;
    const unsigned short *format = g_textBank->strings[TEXT_ENTER_PASS_CODE_FOR];
    const unsigned short *title = g_textBank->strings[TEXT_ENTER_PASS_CODE];
    unsigned short *buffer = view->m_promptText;
    struct { unsigned short empty[0x1E]; const unsigned short *name; } s;   // must be one struct
    s.empty[0] = 0;
    s.name = view->m_texts[view->m_account];
    WStrFormat(buffer, format, s.name ? s.name : s.empty, 0, 0, 0);
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_heading.m_active)
        g_widgetMgr.m_heading.Release();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, title);
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.m_text);
        if (g_widgetMgr.m_text.m_panel) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.m_panel);
            g_widgetMgr.m_text.m_panel = 0;
        }
        g_widgetMgr.m_text.m_text = 0;
    }
    const unsigned short *text = view->m_promptText;
    int texture = g_frontEndShared.m_spritePool.m_rootNode;
    g_widgetMgr.m_text.m_active = true;
    g_widgetMgr.m_text.m_0B = false;
    ClearTextBoxOffset();
    g_feTextBoxParams.lineGap = 1.0f;
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.size = krPassCodeTextHeight;
    g_feTextBoxParams.firstLine = -1;
    g_feTextBoxParams.lastLine = -1;
    g_widgetMgr.m_text.m_text = g_frontEndShared.m_spritePool.Alloc(g_frontEndShared.m_spritePool.m_rootNode,
                                                                       g_widgetMgr.m_text.m_layer + 1);
    g_widgetMgr.m_text.m_text->SetupTextBox(krMessageBoxPixelWidth, &kErrorPosition, &kPassCodePivot, &g_frontEndShared,
                                                                 text, &g_feTextBoxParams, 3, 0);
    g_widgetMgr.m_text.m_panel = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(texture, g_widgetMgr.m_text.m_layer);
    g_widgetMgr.m_text.m_panel = panel;
    panel->SetupPanelEx(&kPassCodePanelAnchor, &g_passcodePanelPivot, &kPassCodePanelSize, 0x1b, 0);
    if (g_widgetMgr.m_passCode.m_active) {
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_passCode.m_layer, g_widgetMgr.m_passCode.m_panel);
        g_widgetMgr.m_passCode.m_panel = 0;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_passCode.m_layer + 1, g_widgetMgr.m_passCode.m_textSprite);
        g_widgetMgr.m_passCode.m_active = false;
    }
    g_widgetMgr.m_passCode.Init();
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK, 0);
    g_widgetMgr.m_helpBar.SetText(title, true, false, 80.0f);
    strcpy(m_passcode, "0000");
    m_passcodeLength = 0;
    m_state = STATE_PASS_CODE;
}

// True when any pad has the menu repeat slot `slot` pressed (0xB4100 uses it eight times).
static __forceinline bool AnyPadPressed(int slot)
{
    CPad *list[kNumPads];
    for (char i = 0; i < kNumPads; i++)
        list[i] = &g_game.input.pads[i];
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = list[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[slot].pressed != 0;
        if (pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000b4100 ?OnlineReadPadChar@@YAHXZ
// The character the pads type on the passcode screen (the menu slots 23-30 of any pad), 0 for none. The values are the XDK's
// XONLINE_PASSCODE_TYPE: 1-4 d-pad up, down, left, right, 5 X, 6 Y, 9 and 10 the left and right trigger.
int OnlineReadPadChar()
{
    if (AnyPadPressed(23))
        return 1;
    if (AnyPadPressed(24))
        return 2;
    if (AnyPadPressed(25))
        return 3;
    if (AnyPadPressed(26))
        return 4;
    if (AnyPadPressed(27))
        return 9;
    if (AnyPadPressed(28))
        return 10;
    if (AnyPadPressed(29))
        return 5;
    if (AnyPadPressed(30))
        return 6;
    return 0;
}

// FUNCTION: 0x000b4350 ?UpdatePasscode@CB3OnlineSignInPage@@
// Passcode entry: appends the typed pad character (shown as `*`), sends the four-character
// code with A, and removes the last character with B, or leaves when there is none.
void CB3OnlineSignInPage::UpdatePasscode()
{
    int typed = OnlineReadPadChar();
    int &count = m_passcodeLength;
    if (count < 4 && typed != 0) {
        m_passcode[count] = (char)typed;
        count++;
        if (g_widgetMgr.m_passCode.m_numTyped < 4) {
            g_widgetMgr.m_passCode.m_text.c[g_widgetMgr.m_passCode.m_numTyped] = '*';
            g_widgetMgr.m_passCode.m_numTyped++;
        }
        if (count != 4)
            goto back;
        g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_OK | HINT_BACK, 0);
    }
    if (count == 4 && g_game.input.MenuAccept(0)) {
        g_xnetLink.SendPassCode(m_passcode);
        m_state = STATE_SIGNING_IN;
        OnlineEnterWait();
        return;
    }
back:
    if (g_game.input.MenuBack(0)) {
        if (count > 0) {
            if (count == 4) {
                g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(HINT_BACK, 0);
            }
            count--;
            m_passcode[count] = 0;
            if (g_widgetMgr.m_passCode.m_numTyped > 0) {
                g_widgetMgr.m_passCode.m_numTyped--;
                g_widgetMgr.m_passCode.m_text.c[g_widgetMgr.m_passCode.m_numTyped] = ' ';
                return;
            }
        } else {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            if (!g_sfx.m_backStarted) {
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            }
        }
    }
}

// FUNCTION: 0x000b44d0 ?UpdateSessionStart@CB3OnlineSignInPage@@
// Once the network is up: prepares the lobby client (the connecting screen connects it, after the sign-in) and opens the
// list of accounts.
void CB3OnlineSignInPage::UpdateSessionStart()
{
    if (g_netSession.Prepare(1) == 1) {         // the network is up
        m_state = STATE_ACCOUNTS;
        g_netSession.m_lobby.Prepare(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                         NetSessionLobbyCallbackB, &g_netSession, g_language);
        ShowAccountList();
    }
}

// FUNCTION: 0x000b4520 ?OnlineAskLeaveForDashboard@@
// Not about going back: asks "continuing to the Xbox Dashboard will lose the game's progress, are you sure?", see PollExitPrompt.
// Must use FE_SET_PROMPT_DIRECT, not FeSetPrompt.
void OnlineAskLeaveForDashboard()
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    FE_SET_PROMPT_DIRECT(MSGBOX_YES_NO, g_textBank->strings[TEXT_DASHBOARD_LOSES_GAME], ANSWER_NO, false);
}

// FUNCTION: 0x000b4590 ?PollExitPrompt@CB3OnlineSignInPage@@
// Polls the exit prompt: yes leaves the game for what m_exitAction says; no leaves the screen with the stored result.
void CB3OnlineSignInPage::PollExitPrompt()
{
    int answer = g_widgetMgr.m_messageBox.Poll(0, true);
    if (answer == ANSWER_YES) {
        switch (m_exitAction) {
        case EXIT_NEW_ACCOUNT: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = XLD_LAUNCH_DASHBOARD_NEW_ACCOUNT_SIGNUP;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case EXIT_MANAGE_ACCOUNTS: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = XLD_LAUNCH_DASHBOARD_ONLINE_MENU;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case EXIT_TITLE_UPDATE:
            XOnlineTitleUpdate(0);
            break;
        default:
            SessionHelper_210CC0((int)g_netSession.m_link.m_users, 0);
            break;
        }
    } else if (answer == ANSWER_NO) {
        FeStartScreenBack(&g_frontEndShared, m_exitResult, false);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
SOnlineMessage g_onlineMessages[10] = {                  // 0x003EB0D0
    { TEXT_CANNOT_CONNECT_TO_LIVE, MSGBOX_CUSTOM }, { TEXT_LIVE_UPDATE_REQUIRED, MSGBOX_OK_CANCEL },
    { TEXT_LIVE_BUSY, MSGBOX_OK }, { TEXT_LIVE_MESSAGE_MUST_READ, MSGBOX_OK_CANCEL },
    { TEXT_LIVE_NEW_MESSAGE, MSGBOX_YES_NO }, { TEXT_LIVE_ACCOUNT_NOT_CURRENT, MSGBOX_OK_CANCEL },
    { TEXT_WRONG_PASS_CODE, MSGBOX_OK }, { TEXT_TOO_MANY_PASS_CODES, MSGBOX_OK },
    { TEXT_ACCOUNT_USED_ELSEWHERE, MSGBOX_OK }, { TEXT_LIVE_LOAD_FAILED, MSGBOX_OK },
};
CVec2 g_passcodePanelPivot(0.0f, 0.0f);                           // 0x004A30F0
CVec2 g_signInWaitPanelPivot(0.0f, 0.0f);                           // 0x004A30F8
// ==== end of data ====
