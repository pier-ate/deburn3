// The online lobby screen (CB3OnlineLobbyPage): the players of the joined game with rank, car and voice state, the
// pop-up menus for the game and for one player, and the start of the race.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

// The icons of the heading (the car, the two arrows of the signal column, the voice), of one signal bar and of a player who talks. The
// "mute" and "signal" icons have no user.
const float krCarIconWidth   = 21.0f;
const float krCarIconHeight  = 11.0f;
const float krSignalArrowWidth   = 9.0f;
const float krSignalArrowHeight  = 11.0f;
const float krVoiceIconWidth   = 21.0f;
const float krVoiceIconHeight  = 14.0f;
const float krMuteIconWidth    = 10.0f;
const float krMuteIconHeight   = 14.0f;
const float krSignalIconWidth  = 13.0f;
const float krSignalIconHeight = 13.0f;
const float krBarIconWidth     = 3.0f;
const float krBarIconHeight    = 12.0f;
const float krTalkIconWidth   = 14.0f;
const float krTalkIconHeight  = 14.0f;
const float krRowTextHeight    = 24.0f;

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
#include "core/inobject.h"
#include "net/sessionhost.h"         // IsSessionHost
#include <string.h>
#include "frontend/online/lobbypage.h"
#include "frontend/online/gameoptions.h"               // CB3OnlineGameOptionsPage::EMode
#include "core/conv.h"
#include "game/b3game.h"
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"             // g_timeStep
#include "frontend/raceresults.h"       // FeStartScreenForward
#include "core/textbank.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/friendslist.h"               // LobbyBlockMailDone
#include "frontend/online/messagereply.h"              // SentMailCallback
#include "frontend/online/boardinput.h"                // RawAt, g_frontEndShared.m_strings.m_next
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krHintDelay           = 2.0f;
const float krHintWidth           = 600.0f;
const float krRefreshDelay        = 1.0f;
const float krMenuTextHeight      = 26.0f;
const float krMenuRowHeight       = 34.0f;
const float krSmallMenuTextHeight = 22.0f;
const float krSmallMenuRowHeight  = 30.0f;
const float krColumnGap           = 1.0f;
const float krFriendColumnWidth    = 24.0f;
const float krHintPadding         = 2.0f;
const float krHintFrames          = 60.0f;
const float krHintTextWidth       = 500.0f;
const float krCarPictureWidth       = 42.0f;
const float krCarPictureHeight      = 21.0f;
const float krValueBoxSpacing     = 28.0f;
const float krValueBoxBorder      = 2.0f;

const float krActionsXInPixels = krMenuPageCentreX;                     // 0x0056EBB8 320 the middle of the menus
const CVec2 kListAnchor(48.0f, 192.0f);                                 // 0x00405480
const CVec2 kListSize(544.0f, 176.0f);                                  // 0x00405488
const CVec2 kOptionScrollAnchor(kListAnchor.x + kListSize.x + 8.0f, kListAnchor.y); // 0x0056EB68 600 192 the scroll bar
const float krScrollBoxHeight = kListSize.y;                            // 0x0056EB54 176
const float krMenuY = krTilePixels * 17.5f;                             // 0x0056EB20 280
const float krSmallPopupMiddleY = krTilePixels * 17.0f;                 // 0x0056EB48 272
const float krHostPixelWidthPixels = krTilePixels + 2.0f;               // 0x0056EBDC 18 the heading's signal icon
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405490
const CVec2 kHintPosition(krMenuPageCentreX, 176.0f);                   // 0x00405498 320 176 the owner's caption (UpdateHints)
const CVec2 kHintPivot(0.5f, 0.5f);                                     // 0x004054A0
// Row colours of the red team's players in a road rage: plain, selected, not ready.
// Must stay at this place in the file.
extern CVec4F g_redTeamRowColours[3];
CVec4F g_redTeamRowColours[3] = {                                            // 0x004054B0
    CVec4F(0.76862746f, 0.24705882f, 0.30588236f, 1.0f), CVec4F(0.8235294f, 0.43137255f, 0.47058824f, 1.0f),
    CVec4F(0.5019608f, 0.14509805f, 0.18039216f, 1.0f),
};
const CVec2 kPopupAnchor(48.0f, 192.0f);                                // 0x004054E0
const CVec2 kPopupSize(544.0f, 176.0f);                                 // 0x004054E8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants258(float r) { return r * krMuteIconWidth + r * krMuteIconHeight + r * krSignalIconWidth + r * krSignalIconHeight + r * krHintWidth + r * krColumnGap + r * krHintPadding + r * krHintFrames + r * krHintTextWidth + r * krValueBoxSpacing + r * krValueBoxBorder; }
#include "cg1/wstring.h"
#include "gamemodes/onlinemodeglobals.h"
#include "frontend/felist.h"
#include "frontend/barsprites.h"
#include "cg1/unicode.h"
#include "core/maths.h"
#include <math.h>
#include <stdio.h>
#include "vehicle/collisionhull.h"      // Vec4Min (inline-asm componentwise min)
#include "frontend/scrollbar.h"         // CFeSprite, g_iconRects
#include "frontend/screenmgr.h"         // g_frontEndShared
#include "hud/takedownswidget.h"
#include "frontend/fetextures.h"        // g_lobbyIconsTexture
#include "cg1/fenode.h"                 // SFeIconRect

struct CFeStyledCell;
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
#include "core/vec2init.h"
extern CVec2 g_lobbyListPivot;               // 0x004A2FD0

// Sets the lobby's chat callback. Must be a helper: with the address taken in Open itself ChatMessageCallback 0x9F790 gets
// another stack frame.
static __forceinline void SetChatCallback(void *screen)
{
    g_netSession.m_lobby.m_chatCb[0] = (int)ChatMessageCallback;
    g_netSession.m_lobby.m_chatCb[1] = (int)screen;
}

// FUNCTION: 0x0009ea20 ?Open@CB3OnlineLobbyPage@@QAE_NH@Z
// Opens the lobby screen: allocates its text buffers, shows the widgets, registers the chat callback, loads the game info and
// builds the rows. `arg` is the game's name as UTF-8: it becomes the title, and the chat opens with "Welcome to game ..".
bool CB3OnlineLobbyPage::Open(int arg)
{
    CPad *pad = &g_pads[g_padOfPlayer1];
    if (g_frontEndShared.m_screen == (void *)&g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_time = 0.0f;
    unsigned short **slots = m_rankBuffers;     // slots[-6] = m_nameBuffers
    unsigned short *text;
    int left = 6;
    do {
        text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        slots[-6] = text;
        text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        slots[0] = text;
        slots++;
    } while (--left);
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x10;
    m_workBuffer = text;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 3;
    m_talkBuffer = text;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_gameName = text;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x100;
    m_noCarBuffer = text;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 2;
    m_optionsText = text;
    m_allCarsAllowed = false;
    m_listBuilt = false;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_helpBar.Prepare();
    LayoutScreen();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        g_widgetMgr.m_chatDisplay.Prepare(2);
    else
        g_widgetMgr.m_chatDisplay.Prepare(3);
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    SetChatCallback(this);
    m_scroll.pos = 0;
    m_scroll.count = 1;
    m_cursor.pos = 0;
    m_cursor.count = ONLINE_VISIBLE_ROWS;
    m_state = STATE_PLAYERS;
    OnlineLoadGameInfo();
    BuildGameOptionsText();
    RebuildList();
    m_gameInfoChanged = false;
    ShowRows();
    UpdateHints();
    Utf8ToUnicode((const char *)arg, m_gameName, 0x20);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, m_gameName);
    m_voiceSentTime = -1.0f;
    bool isHost;
    if (!lobby->AmIInGame() && !g_onlineStage)
        isHost = false;
    else if (g_onlineMenus)
        isHost = lobby->IsGameOwner();
    else
        isHost = g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId;
    m_wasOwner = isHost;
    m_top = 0;

    struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 out[0x40]; } s;
    CTextBank *bank = g_textBank;
    s.out[0] = 0;
    const UTF16 *fmt = bank->strings[TEXT_WELCOME_TO_GAME];
    s.empty[0] = 0;
    s.name = m_gameName;
    WStrFormat(s.out, fmt, s.name ? s.name : s.empty, 0, 0, 0);
    g_widgetMgr.m_chatDisplay.AddNewMessage(s.out, "");
    pad->menu.rep[kMenuWhiteRepeat].held = 0;
    return true;
}

// FUNCTION: 0x0009ed10 ?HandleError@CB3OnlineLobbyPage@@
// Shows the lobby error `code` (state 0x10): closes the screen's open widgets, then shows the message with an OK
// (like creatinggame.cpp's ShowLobbyError). For -0x13, "the game has started already", ShowRows clears up first and sets
// the state back to STATE_PLAYERS: the lobby stays in use and the box is only shown.
void CB3OnlineLobbyPage::HandleError(int code)
{
    m_state = STATE_ERROR;
    if (code == -0x13)
        ShowRows();
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.DoRelease();
    FeReleaseBlockWidget(g_widgetMgr.m_tableSelect);
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.m_text);
        if (g_widgetMgr.m_text.m_panel) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.m_panel);
            g_widgetMgr.m_text.m_panel = 0;
        }
        g_widgetMgr.m_text.m_text = 0;
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    FeSetPrompt(MSGBOX_OK, g_textBank->strings[g_netSession.ErrorTextId(code)], ANSWER_OK, false);
}
unsigned OnlineAverageRank();
void OnlinePollCarNotAllowed();

// 0x102610 / 0x102730 (src/net/networkplayer.cpp).
void __fastcall SendPlayerList(int unused, CNetPlayer *p);
bool __stdcall AllPeersReady(CNetPlayer *p);
typedef void *(__fastcall *PFN_PlayerSlot2)(CNetPlayer *);

bool RedTeamIsSmaller(void *ctx, int id);           // 0xFEEA0 (src/net/redteamcount.cpp; ctx ECX, id EDX)

// FeStartScreenForward (0x63A80) as the game inlines it into the lobby screen's update: the
// fade phase and timer restart, and the start cue played once.
static __forceinline void LobbyStartForward(int result, bool flag)
{
    float restart = g_feFadeDuration;
    g_frontEndShared.m_result = result;
    g_frontEndShared.m_startFlag = flag;
    g_frontEndShared.m_timer = restart;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    if (result < 3)
        g_frontEndShared.m_pad = g_game.input.acceptPad;
    if (!g_sfx.m_selectStarted) {
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x0009ee60 ?Update@CB3OnlineLobbyPage@@UAEXXZ
// Per-frame update, in four steps: an open error message; the next request to the lobby server, one at a time, once the last one
// is answered; the table and the button prompts; then the input of the current state (EState).
void CB3OnlineLobbyPage::Update()
{
    CPad *pad = &g_pads[g_padOfPlayer1];
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    // Both reads must be volatile: the game loads the time step before it compares the state. The timer update must stay
    // in both arms.
    float dt = *(MATCH_VOLATILE float *)&g_timeStep;
    if (*(MATCH_VOLATILE unsigned char *)&m_state == STATE_ERROR) {
        m_time += dt;
        if (g_widgetMgr.m_messageBox.Poll(0, !g_netSession.IsGameOwner()))
            return;
        g_sfx.PlaySelect();
        g_widgetMgr.m_messageBox.DoRelease();
        if (g_inLobbyGame) {
            ShowRows();
            return;
        }
        LobbyStartForward(CFrontEndShared::RESULT_GAME_LEFT, false);
        return;
    }
    m_time += dt;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    // The last request has been answered: the next one follows, or the players' table is shown again.
    case LOBBYREQ_DONE:
        if (m_state == STATE_UPDATING_GAME) {
            lobby->CLobbyClient::GetGameParams(&m_params);
            m_params.m_params[2] |= PARAM_IN_LOBBY;
            lobby->CLobbyClient::SetGameParams(&m_params);
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            m_state = STATE_UPDATING_PLAYER;
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
            m_nextScreen = NEXT_NONE;
            return;
        } else if (m_state == STATE_UPDATING_PLAYER) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            if (m_nextScreen == NEXT_NONE) {
                ShowRows();
                return;
            }
            FeStartScreenForward(&g_frontEndShared, m_nextScreen, false);
            return;
        } else if (m_state == STATE_UPDATING_MEAN) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            if (m_paramsChanged) {
                m_paramsChanged = false;
                lobby->CLobbyClient::SetGameParams(&m_params);
                m_state = STATE_UPDATING_PLAYER;
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                m_nextScreen = NEXT_NONE;
                return;
            }
            if (m_returnToChat) {
                m_state = STATE_CHAT;
                return;
            }
            ShowRows();
            return;
        } else if (!m_gameInfoChanged && g_netSession.IsGameOwner() &&
                   ((unsigned char)(g_netSession.m_lobby.m_game->m_sysFlags >> 12) & 1) && m_state != STATE_LOCKING) {     // locked
            lobby->UnlockGame();
            m_state = STATE_UPDATING_GAME;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_GAME_OPTIONS], ANSWER_NONE, false);
        } else if (m_gameInfoChanged) {
            m_gameInfoChanged = false;
            if (g_netSession.IsGameOwner()) {
                g_netSession.m_lobby.ChangeGame((SLobbyCreateParams *)&m_gameInfo);
                m_state = STATE_UPDATING_GAME;
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_GAME_OPTIONS], ANSWER_NONE, false);
            }
        } else if (g_netSession.m_becameOwner) {
            g_netSession.m_becameOwner = false;
            if (g_netSession.IsGameOwner()) {
                lobby->CLobbyClient::GetGameInfo(&m_gameInfo);
                int rank = OnlineAverageRank();
                if (rank != m_gameInfo.m_rank) {
                    m_gameInfo.m_rank = rank;
                    g_netSession.m_lobby.ChangeGame((SLobbyCreateParams *)&m_gameInfo);
                    m_returnToChat = m_state == STATE_CHAT;
                    m_state = STATE_UPDATING_MEAN;
                    if (g_widgetMgr.m_messageBox.m_active)
                        g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_GAME_OPTIONS], ANSWER_NONE, false);
                }
            }
        } else if (m_paramsChanged) {
            if (m_chooseTeam) {
                m_chooseTeam = false;
                if (RedTeamIsSmaller(&g_netSession, -1))
                    m_params.m_params[2] |= PARAM_RED_TEAM;
            }
            m_paramsChanged = false;
            lobby->CLobbyClient::SetGameParams(&m_params);
            m_state = STATE_UPDATING_PLAYER;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
            m_nextScreen = NEXT_NONE;
        }
        break;
    case LOBBYREQ_FAILED: {
        int code = lobby->m_lastError;
        lobby->m_failed = false;
        lobby->m_busy = false;
        lobby->m_requestDone = true;
        HandleError(code);
        break;
    }
    }
    if (m_state != STATE_LEAVING) {
        // The table and its menus differ for the game's owner: start them again when that changes.
        if (!g_widgetMgr.m_messageBox.m_active) {
            if (m_wasOwner) {
                if (!g_netSession.IsGameOwner()) {
                    m_wasOwner = false;
                    goto showRows;
                }
            }
            if (!m_wasOwner && g_netSession.IsGameOwner()) {
                m_wasOwner = true;
            showRows:
                ShowRows();
            }
        }
        if (m_state != STATE_CAR_NOT_ALLOWED && lobby->GetLobbyStatus() == LOBBYREQ_DONE &&
            !CheckCarClassLimit(*(CgsID *)&g_onlineCarId, g_localPlayerKey.m_onRedTeam)) {
            m_state = STATE_CAR_NOT_ALLOWED;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_SERIES_CHANGED_NEW_CAR], ANSWER_OK, false);
            lobby->CLobbyClient::GetGameParams(&m_params);
            m_params.m_params[2] &= ~PARAM_IN_LOBBY;
            lobby->CLobbyClient::SetGameParams(&m_params);
        }
        BuildGameOptionsText();
        RebuildList();
        UpdateVoIP();
        UpdateHints();
        UpdateLatency();
        UpdateNATData();
        if (m_state != STATE_LAUNCHING && m_state != STATE_CAR_NOT_ALLOWED && m_state != STATE_LOCKING)
            UpdateLaunchGame();
    }
    switch (m_state) {
    case STATE_LOCKING:
        if (!((unsigned char)(g_netSession.m_lobby.m_game->m_sysFlags >> 12) & 1))
            return;
        if (m_allCarsAllowed && m_allLinked && g_netSession.m_numPlayers > 1) {
            g_netSession.m_lobby.StartGame();
            m_state = STATE_LAUNCHING;
            return;
        }
        m_state = STATE_UPDATING_GAME;
        return;
    case STATE_LAUNCHING:
        if (!m_allLinked)
            return;
        if (!g_netSession.m_playersFinal)
            return;
        if (lobby->GetLobbyStatus() != LOBBYREQ_DONE)
            return;
        LobbyStartForward(CFrontEndShared::RESULT_DONE, false);
        g_sfx.PlayGameStart();
        return;
    case STATE_LEAVING:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_DONE:
            g_netSession.ClearAllPlayers();
            LobbyStartForward(CFrontEndShared::RESULT_GAME_LEFT, false);
            g_sfx.PlayGameShut();
            break;
        }
        return;
    case STATE_LEAVE_QUESTION:
        UpdateConfirmLeave();
        return;
    case STATE_CAR_NOT_ALLOWED:
        OnlinePollCarNotAllowed();
        return;
    case STATE_MENU:
        UpdateNormalPageMode();
        return;
    case STATE_PLAYERS:
        UpdateSelectPlayerPageMode();
        return;
    case STATE_PLAYER_MENU:
        UpdateBuddyDetailsPageMode();
        return;
    case STATE_ADDING_FRIEND:
        ConfirmPrompt();
        return;
    case STATE_TYPING_MAIL:
        UpdateKeyboard();
        if (pad->menu.rep[kMenuBack].pressed != 0)
            ClosePopup();
        return;
    case STATE_MAIL_SENT:
        PollMailSentPrompt();
        return;
    case STATE_BLOCK_QUESTION:
        UpdateBuddyBanningMode();
        return;
    case STATE_KICK_QUESTION:
        PollKickPrompt();
        return;
    case STATE_CHAT:
        UpdateKeyboard();
        return;
    }
}

// FUNCTION: 0x0009f790 ?ChatMessageCallback@@
// The lobby's chat callback: adds a line to the chat. `sender` is the player's name.
bool ChatMessageCallback(const char *sender, const char *message)
{
    UTF16 text[0x80];
    Utf8ToUnicode(message, text, 0x80);
    g_widgetMgr.m_chatDisplay.AddNewMessage(text, sender);
    return true;
}
bool OnlineConfirmPressed();

// FUNCTION: 0x0009f7d0
// The on-screen keyboard's buttons (typing a chat line or a message): back, the four directions, select, the left trigger
// for shift, the right one for caps lock, then any pad's White button for the accents.
// Must stay one if / else-if chain without returns: the compiler merges its equal ends.
void CB3OnlineLobbyPage::UpdateKeyboard()
{
    CPad *in = &g_pads[g_padOfPlayer1];
    if (in->menu.rep[kMenuBack].pressed) {
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBDEL, 0.3f, 1.0f, false, 0.0f);
        if (m_state == STATE_CHAT) {
            g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
            ShowRows();
        } else if (m_state == STATE_TYPING_MAIL) {
            m_state = STATE_PLAYER_MENU;
            g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        }
    } else if (in->menu.rep[kMenuLeft].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (in->menu.rep[kMenuRight].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (in->menu.rep[kMenuUp].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (in->menu.rep[kMenuDown].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (OnlineConfirmPressed()) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
        w.PressKey(w.m_selectedKey);
        g_sfx.PlayKbSelect();
    } else if (in->menu.rep[kMenuLeftTrigger].pressed) {
        g_widgetMgr.m_onScreenKeyboard.PressShift();
        g_sfx.PlayKbSelect();
    } else if (in->menu.rep[kMenuRightTrigger].pressed) {
        g_widgetMgr.m_onScreenKeyboard.PressCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[kMenuWhite].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.PressAccents();
                return;
            }
        }
    }
}

// FUNCTION: 0x0009f9c0 ?PollMailSentPrompt@CB3OnlineLobbyPage@@
// STATE_MAIL_SENT: OK on the message about the sent mail goes back to the chosen player's menu.
void CB3OnlineLobbyPage::PollMailSentPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowPlayerMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x0009fa30 ?OnPlayerTalking@@
// Callback of CNetComms::ForEachTalker (cdecl): shows the "talking" icon in the row of player `id`.
bool OnPlayerTalking(int id, char valid, CB3OnlineLobbyPage *screen)
{
    if (valid)
        screen->SetPlayerTalking(g_netSession.FindPlayerSlot(id));
    return true;
}

// FUNCTION: 0x0009fa60 ?UpdateVoIP@CB3OnlineLobbyPage@@
// Per-frame voice chat upkeep: routes the voice to the TV speakers while no headset is plugged
// in (and back when one is), marks the rows of those who talk, changes the voice mode with the White button, takes over the
// others' voice states and sends them our own about once a second.
void CB3OnlineLobbyPage::UpdateVoIP()
{
    CPad *input = &g_pads[g_padOfPlayer1];
    bool posted = false;
    if (!g_netComms.HasHeadset()) {
        if (g_netComms.m_voiceMode == VOICE_HEADSET && g_netComms.m_voip != 0) {
            VoipControl(g_netComms.m_voip, VOIP_CTRL_SPKR, 1);
            g_netComms.m_voiceMode = VOICE_SPEAKERS;
        }
    } else if (g_netComms.m_voiceMode != VOICE_HEADSET && g_netComms.m_voiceModeWanted == VOICE_HEADSET &&
               g_netComms.m_voip != 0) {
        if (g_netComms.m_voiceMode == VOICE_OFF) {
            VoipSpeaker(g_netComms.m_voip, (unsigned)-1);
            VoipMicrophone(g_netComms.m_voip, (unsigned)-1);
        }
        VoipControl(g_netComms.m_voip, VOIP_CTRL_SPKR, 0);
        g_netComms.m_voiceMode = VOICE_HEADSET;
    }
    g_netComms.ForEachTalker((CNetComms::TalkerCb)OnPlayerTalking, this);
    if (input->menu.rep[kMenuWhiteRepeat].held != 0) {
        g_netComms.CycleVoiceMode();
        input->menu.rep[kMenuWhiteRepeat].held = 0;
    }
    int count = g_netSession.m_numPlayers;
    for (int i = 0; i < count; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player != 0) {
            unsigned char &flags = player->m_voiceStateMsgIn.flags;
            if (flags & 1) {
                unsigned char voice = player->m_voiceStateMsgInData[0];         // CNetMsgVoiceState::state
                flags &= 0xFE;
                player->m_lobbyInfo.voiceState = voice;
            }
            if (player->m_live && g_timeNow - m_voiceSentTime >= krRefreshDelay) {
                unsigned char state = 0;
                bool post = true;
                switch (g_netComms.GetVoiceIcon()) {
                case VOICEICON_NONE:
                case 1:                 // GetVoiceIcon never gives a 1 or a 3
                case 3:
                    state = NETVOICE_NONE;
                    break;
                case VOICEICON_OFF:
                    state = NETVOICE_OFF;
                    break;
                case VOICEICON_HEADSET:
                    state = NETVOICE_HEADSET;
                    break;
                case VOICEICON_SPEAKERS:
                    state = NETVOICE_SPEAKERS;
                    break;
                default:
                    post = false;
                    break;
                }
                if (post)
                    ((CNetMsgVoiceState *)&player->m_voiceStateMsg)->Post(state);
                // Must be a volatile store: it keeps `posted` in memory, as in the game.
                *(MATCH_VOLATILE bool *)&posted = true;
            }
        }
    }
    if (posted)
        m_voiceSentTime = g_timeNow;
}

// FUNCTION: 0x0009fc20 ?ShowRows@CB3OnlineLobbyPage@@QAEXXZ
// Back to the player table (state 1): closes the pop-up widgets, then measures the text "20" next to the "talking" icon to
// get the width of the voice column, and shows the table and its scroll bar.
// The block around the measuring and the volatile read of sz.x must stay: they decide which locals share a stack slot.
void CB3OnlineLobbyPage::ShowRows()
{
    m_state = STATE_PLAYERS;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *mem = g_widgetMgr.m_tableSelect.m_bar;
        g_widgetMgr.m_tableSelect.m_active = false;
        if (mem) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, mem);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    g_widgetMgr.m_table.PrepareSplitBackground(&kListAnchor, &g_lobbyListPivot, &kListSize, &m_table);
    char text[4];
    _snprintf(text, 3, "%d", (int)ceil(20.0));
    Utf8ToUnicode(text, m_talkBuffer, 3);
    float w, h, iconHeight;
    {
        int unused = (int)g_widgetMgr.m_table.m_text->node;
        CFeStyledCell *cell = &m_talkText;
        const SOnlineIconCtx *ctx = (const SOnlineIconCtx *)(cell + 1);     // m_talkIcon; must be reached from `cell`
        CVec2 sz(0.0f, 0.0f);           // the origin first, then the icon's size
        CFeSprite spr;
        spr.SetImage(&sz, &ctx->pivot, &ctx->size, &ctx->colour, ctx->texture, &ctx->uv0, &ctx->uv1, 0);
        sz = spr.size;
        CVec2 out;
        FeGetCellTextSize(&out, unused, cell);
        h = out.y;
        w = *(MATCH_VOLATILE float *)&sz.x + out.x + 3.0f;
        iconHeight = sz.y;
    }
    h = MaxF(iconHeight, h);
    w = MaxF(w, 21.0f);
    m_colTracks[PLAYER_COL_VOICE].size = w;
    g_widgetMgr.m_table.FitToText();
    g_widgetMgr.m_scrollBar.Init(&kOptionScrollAnchor, &kScrollBarPivot, &m_scroll, krScrollBoxHeight);
}

// The pivot of the pop-up's panel.
extern CVec2 g_lobbyPopupPivot;                              // 0x004A2FD8 (0, 0)

// FUNCTION: 0x0009fe30 ?ShowLobbyMenu@CB3OnlineLobbyPage@@
// Builds the pop-up menu of the lobby (state 0): closes the front end's other widgets, then lists the entries
// that apply to the joined game (only the host has "start game" and "game options") and shows them in the pop-up menu.
void CB3OnlineLobbyPage::ShowLobbyMenu()
{
    m_state = STATE_MENU;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.DoRelease();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *sprite = g_widgetMgr.m_tableSelect.m_bar;
        g_widgetMgr.m_tableSelect.m_active = false;
        if (sprite) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, sprite);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);

    SLobbyGameInfo info;
    g_netSession.m_lobby.GetGameInfo(&info);
    m_count = 0;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CMenuItem *item;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby)) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[TEXT_START_GAME];
        item->disabled = false;
        item->isNew = false;
        m_ids[m_count] = ENTRY_START_GAME;
        m_count++;
    }
    item = &m_items[m_count];
    item->text = g_textBank->strings[TEXT_CHANGE_VEHICLE];
    item->disabled = false;
    item->isNew = false;
    m_ids[m_count] = ENTRY_CHANGE_VEHICLE;
    m_count++;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby)) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[TEXT_GAME_OPTIONS];
        item->disabled = false;
        item->isNew = false;
        m_ids[m_count] = ENTRY_GAME_OPTIONS;
        m_count++;
    }
    if (info.m_mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[TEXT_SWITCH_TEAMS];
        item->disabled = false;
        item->isNew = false;
        m_ids[m_count] = ENTRY_SWITCH_TEAMS;
        m_count++;
    }
    item = &m_items[m_count];
    item->text = g_textBank->strings[TEXT_CHANGE_VOICE_OUTPUT];
    item->disabled = false;
    item->isNew = false;
    m_ids[m_count] = ENTRY_VOICE_OUTPUT;
    m_count++;
    if (g_buddyClient.m_connected) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[TEXT_FRIENDS_TITLE];
        item->disabled = false;
        item->isNew = false;
        m_ids[m_count] = ENTRY_FRIENDS;
        m_count++;
    }
    item = &m_items[m_count];
    item->text = g_textBank->strings[TEXT_LEAVE_GAME];
    item->disabled = false;
    item->isNew = false;
    m_ids[m_count] = ENTRY_LEAVE_GAME;
    m_count++;

    CFeListPos &list = m_menuPos;
    list.count = m_count;
    list.pos = 0;
    if (m_count == 7)
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krSmallMenuTextHeight, krSmallMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    else
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krMenuTextHeight, krMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_widgetMgr.m_vSelect.m_panel;
    int layer = g_widgetMgr.m_vSelect.m_layer;
    if (!panel) {
        panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc((int)g_widgetMgr.m_vSelect.m_root, layer);
        g_widgetMgr.m_vSelect.m_panel = panel;
    }
    panel->SetupPanelEx(&kPopupAnchor, &g_lobbyPopupPivot, &kPopupSize, 0x1F, 0);
}

// AddEntry as ShowPlayerMenu inlines it.
static __forceinline void OnlineAddItem(CB3OnlineLobbyPage *page, int text, int id, bool disabled)
{
    CMenuItem *item = &page->m_items[page->m_count];
    item->text = g_textBank->strings[text];
    item->disabled = disabled;
    item->isNew = false;
    page->m_ids[page->m_count] = id;
    page->m_count++;
}

// The same with the opposite flag: the entry is greyed when `on` is 0. The parameter must be a `char`: it keeps the
// compare although the caller has just tested the byte.
static __forceinline void OnlineAddItemOff(CB3OnlineLobbyPage *page, int text, int id, char on)
{
    CMenuItem *item = &page->m_items[page->m_count];
    item->text = g_textBank->strings[text];
    item->disabled = on == 0;
    item->isNew = false;
    page->m_ids[page->m_count] = id;
    page->m_count++;
}

// FUNCTION: 0x000a01f0 ?ShowPlayerMenu@CB3OnlineLobbyPage@@
// Builds the pop-up for the chosen player (state 3): closes the front end's other widgets, queries the
// buddy roster for the player's name, lists the entries that apply (add as friend, send mail, ..) and shows them. For the own
// row there is only "view profile".
void CB3OnlineLobbyPage::ShowPlayerMenu()
{
    m_state = STATE_PLAYER_MENU;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.DoRelease();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *sprite = g_widgetMgr.m_tableSelect.m_bar;
        g_widgetMgr.m_tableSelect.m_active = false;
        if (sprite) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, sprite);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);

    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_playerName);
    bool isFriend;
    if (!entry)
        isFriend = false;
    else
        isFriend = BuddyRosterIsFriend(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_playerName);
    bool muted;
    if (!entry)
        muted = false;
    else
        muted = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_playerName);
    bool askedUs;
    if (!entry)
        askedUs = false;
    else
        askedUs = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_playerName);
    bool asked;
    if (!entry)
        asked = false;
    else
        asked = BuddyRosterIsAsked(entry) == 1;

    m_count = 0;
    CNetPlayer *player = g_netSession.m_players[m_cursor.pos + m_top];
    if (!player) {
        CMenuItem *item = &m_items[m_count];
        item->text = g_textBank->strings[TEXT_VIEW_PROFILE];
        item->disabled = false;
        item->isNew = false;
        m_ids[m_count] = ENTRY_VIEW_PROFILE;
        m_count++;
    } else {
        if (!askedUs && !asked && !isFriend && g_buddyClient.m_connected)
            AddEntry(TEXT_ADD_AS_FRIEND, ENTRY_ADD_FRIEND, false);
        if (g_buddyClient.m_connected)
            OnlineAddItemOff(this, TEXT_SEND_MAIL, ENTRY_SEND_MAIL, g_buddyClient.m_connected);
        OnlineAddItem(this, TEXT_VIEW_PROFILE, ENTRY_VIEW_PROFILE, false);
        if (!muted && g_buddyClient.m_connected)
            AddEntry(TEXT_BLOCK_MAIL, ENTRY_BLOCK_MAIL, false);
        OnlineAddItem(this, TEXT_FEEDBACK, ENTRY_FEEDBACK, false);
        if (g_netSession.IsGameOwner()) {
            CMenuItem *item = &m_items[m_count];
            item->text = g_textBank->strings[TEXT_KICK];
            item->disabled = false;
            item->isNew = false;
            m_ids[m_count] = ENTRY_KICK;
            m_count++;
        }
    }
    CFeListPos &list = m_menuPos;
    unsigned char count;
    count = m_count;
    list.pos = 0;
    list.count = count;
    if (m_count == 7)
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krSmallMenuTextHeight, krSmallMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    else
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krMenuTextHeight, krMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_widgetMgr.m_vSelect.m_panel;
    int layer = g_widgetMgr.m_vSelect.m_layer;
    if (!panel) {
        panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc((int)g_widgetMgr.m_vSelect.m_root, layer);
        g_widgetMgr.m_vSelect.m_panel = panel;
    }
    panel->SetupPanelEx(&kPopupAnchor, &g_lobbyPopupPivot, &kPopupSize, 0x1F, 0);
}

// Has the lobby remove the player (slot 2 of the player's vtable gives the lobby name).
static __forceinline void KickUnlinkedPlayer(CNetPlayer *p)
{
    g_netSession.m_lobby.KickPlayer(((PFN_PlayerSlot2)((void **)p->vtable)[2])(p), KICKREASON_NO_LINK);
}

// FUNCTION: 0x000a05b0 ?UpdateNATData@CB3OnlineLobbyPage@@
// Per-frame NAT check of the lobby: sends every player our table of links, notes (m_allLinked) whether every console reaches
// every other one, and when this console is the host and that is not so, looks for pairs of players whose link has failed
// and kicks the later one in the list (never this console: in a pair with it, the other one). An empty slot is the local
// player. Each player has two tables of eight ids and link states (ENatState): m_peer.., how this console reaches the players,
// and m_receivedPeer.., how that player does.
void CB3OnlineLobbyPage::UpdateNATData()
{
    CONV_STACK_THIS();
    m_allLinked = true;
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p)
            SendPlayerList(0, p);
    }
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && p->m_natState != NATSTATE_CONNECTED) {
            m_allLinked = false;
            break;
        }
    }
    if (m_allLinked) {
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !AllPeersReady(p))
                m_allLinked = false;
        }
    }
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (!lobby->AmIInGame() && !g_onlineStage)
        return;
    if (!IsSessionHost(lobby))
        return;
    if (m_allLinked)
        return;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *a = g_netSession.m_players[i];
        if (!a)
            continue;
        for (int j = 0; j < g_netSession.m_numPlayers; j++) {
            if (i == j)
                continue;
            CNetPlayer *b = g_netSession.m_players[j];
            int k;
            if (b == 0) {
                for (k = 0; k < 8; k++) {
                    if ((a->m_peerIds[k] == a->id && a->m_peerStates[k] == NATSTATE_FAILED) ||
                        (a->m_receivedPeerIds[k] == g_netSession.m_localPlayerId && a->m_receivedPeerStates[k] == NATSTATE_FAILED)) {
                        k = -1;
                        break;
                    }
                }
            } else {
                for (k = 0; k < 8; k++) {
                    if ((a->m_receivedPeerIds[k] == b->id && a->m_receivedPeerStates[k] == NATSTATE_FAILED) ||
                        (b->m_receivedPeerIds[k] == a->id && b->m_receivedPeerStates[k] == NATSTATE_FAILED)) {
                        k = -1;
                        break;
                    }
                }
            }
            if (k == -1) {
                if (b == 0)
                    KickUnlinkedPlayer(a);
                else if (i > j)
                    KickUnlinkedPlayer(a);
                else
                    KickUnlinkedPlayer(b);
                break;
            }
        }
    }
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a07f0 ?UpdateNormalPageMode@CB3OnlineLobbyPage@@
// The lobby menu's input: up / down move the selection, accept runs the chosen entry (start the game, change
// the game's settings, switch teams, cycle the voice mode, ask whether to leave, ...); back closes it.
void CB3OnlineLobbyPage::UpdateNormalPageMode()
{
    CPad *input = &g_pads[g_padOfPlayer1];
    CLobbyClient *lobby = &g_netSession.m_lobby;
    {
        SLobbyGameInfo info;
        lobby->CLobbyClient::GetGameInfo(&info);
    }
    CFeListPos &list = m_menuPos;
    if (input->menu.rep[kMenuUp].pressed != 0) {
        unsigned short pos = list.pos;
        if (pos != 0) {
            list.pos = pos - 1;
            return;
        }
    }
    if (input->menu.rep[kMenuDown].pressed != 0) {
        unsigned short pos = list.pos;
        if (pos + 1 < list.count) {
            list.pos = pos + 1;
            return;
        }
    }
    if (OnlineConfirmPressed()) {
        unsigned short pos = list.pos;
        if (!m_items[pos].disabled) {
            g_sfx.PlaySelect();
            switch (m_ids[pos]) {
            case ENTRY_START_GAME:
                lobby->LockGame();
                m_state = STATE_LOCKING;
                return;
            case ENTRY_CHANGE_VEHICLE:
                lobby->CLobbyClient::GetGameParams(&m_params);
                m_params.m_params[2] &= ~PARAM_IN_LOBBY;
                lobby->CLobbyClient::SetGameParams(&m_params);
                m_state = STATE_UPDATING_PLAYER;
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                m_nextScreen = CFrontEndShared::RESULT_CHOOSE_CAR;
                return;
            case ENTRY_GAME_OPTIONS:
                lobby->CLobbyClient::GetGameInfo(&m_gameInfo);
                lobby->CLobbyClient::GetGameParams(&m_params);
                m_params.m_params[2] &= ~PARAM_IN_LOBBY;
                lobby->CLobbyClient::SetGameParams(&m_params);
                m_state = STATE_UPDATING_PLAYER;
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                m_nextScreen = CFrontEndShared::RESULT_GAME_OPTIONS;
                return;
            case ENTRY_SWITCH_TEAMS: {
                lobby->CLobbyClient::GetGameParams(&m_params);
                unsigned flags;
                if (g_localPlayerKey.m_onRedTeam)
                    flags = m_params.m_params[2] & ~PARAM_RED_TEAM;
                else
                    flags = m_params.m_params[2] | PARAM_RED_TEAM;
                m_params.m_params[2] = flags;
                lobby->CLobbyClient::SetGameParams(&m_params);
                m_state = STATE_UPDATING_PLAYER;
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                m_nextScreen = NEXT_NONE;
                return;
            }
            case ENTRY_VOICE_OUTPUT:
                g_netComms.CycleVoiceMode();
                ShowRows();
                return;
            case ENTRY_FRIENDS:
            {
                SLobbyGameParams params;
                lobby->CLobbyClient::GetGameParams(&params);
                params.m_params[2] &= ~PARAM_IN_LOBBY;
                lobby->CLobbyClient::SetGameParams(&params);
            }
                m_state = STATE_UPDATING_PLAYER;
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                m_nextScreen = CFrontEndShared::RESULT_FRIENDS_LIST;
                return;
            case ENTRY_LEAVE_GAME:
                // "Leave the lobby?" with another text for the owner. One call per arm must stay.
                m_state = STATE_LEAVE_QUESTION;
                if (g_netSession.IsGameOwner() == true)
                    FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_LEAVE_ENDS_SESSION], ANSWER_NO, false);
                else
                    FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_LEAVE_GAME], ANSWER_NO, false);
                return;
            default:
                return;
            }
        }
    }
    if (input->menu.rep[kMenuBack].pressed != 0 && lobby->GetLobbyStatus() == LOBBYREQ_DONE)
        ShowRows();
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a0bf0 ?UpdateSelectPlayerPageMode@CB3OnlineLobbyPage@@
// The player list's input: the active player's up / down move the selection (scrolling the window
// at the ends), accept copies the chosen player's name and opens that player's pop-up, back asks whether to leave,
// and Y opens the lobby menu; then sets the scroll bar's position.
void CB3OnlineLobbyPage::UpdateSelectPlayerPageMode()
{
    CPad *input = &g_pads[g_padOfPlayer1];
    if (!g_widgetMgr.m_tableSelect.m_active) {
        CB3TableSelectComponent &w = g_widgetMgr.m_tableSelect;
        g_widgetMgr.m_tableSelect.m_active = true;
        w.m_0B = false;
        w.m_list = &m_cursor;
        w.m_shown = -1;
        w.m_firstLine = 1;
        w.m_table = g_widgetMgr.m_table.m_text;
    }
    int total = g_extraLobbyPlayers + g_netSession.m_numPlayers;    // must be in this order
    if (input->menu.rep[kMenuUp].pressed != 0) {
        unsigned short pos = m_cursor.pos;
        if (pos != 0) {
            m_cursor.pos = pos - 1;
            if (!g_sfx.m_verticalStarted) {
                g_sfx.m_verticalStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
            }
            RebuildList();
        } else if (m_top > 0) {
            g_sfx.PlayVertical();
            m_top--;
            RebuildList();
        }
    }
    if (input->menu.rep[kMenuDown].pressed != 0) {
        unsigned short pos = m_cursor.pos;
        if (pos + 1 < m_cursor.count) {
            m_cursor.pos = pos + 1;
            if (!g_sfx.m_verticalStarted) {
                g_sfx.m_verticalStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
            }
            RebuildList();
        } else if (m_top < total - ONLINE_VISIBLE_ROWS) {
            g_sfx.PlayVertical();
            m_top++;
            RebuildList();
        }
    } else if (OnlineConfirmPressed()) {
        CNetPlayer *player = g_netSession.m_players[m_cursor.pos + m_top];
        g_sfx.PlaySelect();
        if (player)
            strncpy(m_playerName, player->m_lobbyInfo.name, 0x10);
        else
            strncpy(m_playerName, (const char *)&g_localPlayerKey, 0x10);
        ShowPlayerMenu();
    }
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (input->menu.rep[kMenuBack].pressed != 0 && lobby->GetLobbyStatus() == LOBBYREQ_DONE) {
        m_state = STATE_LEAVE_QUESTION;
        if (g_netSession.IsGameOwner() == true)
            FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_LEAVE_ENDS_SESSION], ANSWER_NO, false);
        else
            FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_LEAVE_GAME], ANSWER_NO, false);
    } else if (input->menu.rep[kMenuY].pressed != 0) {
        ShowLobbyMenu();
    }
    unsigned short sel = m_cursor.pos;
    int top = m_top;
    int count = m_numRows;
    // The store of the count must come after the clamp.
    if (sel + top >= count)
        m_scroll.pos = (unsigned short)(count - 1);
    else
        // ONLY-MATCHING: the ternary has equal arms and leaves no instruction; it makes the sum use the original's register.
        m_scroll.pos = input ? (unsigned short)(sel + top) : (unsigned short)(sel + top);
    m_scroll.count = (unsigned short)count;
}
bool OnlineConfirmPressed();

void FriendAddedCallback(char flag, void *user);        // 0xADF10 (src/frontend/online/playerlist.cpp)

// FUNCTION: 0x000a0ea0 ?UpdateBuddyDetailsPageMode@CB3OnlineLobbyPage@@
// The input of the menu of one player (m_playerName): up / down move the selection, accept runs the entry (ask to be
// friends, write a message, block messages, kick, ...), back closes it. Without a name (the player has left) it goes back to
// the rows.
void CB3OnlineLobbyPage::UpdateBuddyDetailsPageMode()
{
    SLobbyGameParams params;
    CPad *input = &g_pads[g_padOfPlayer1];
    if (m_playerName[0]) {
        CFeListPos &list = m_menuPos;
        if (input->menu.rep[kMenuUp].pressed != 0) {
            unsigned short pos = list.pos;
            if (pos != 0) {
                list.pos = pos - 1;
                return;
            }
        }
        if (input->menu.rep[kMenuDown].pressed != 0) {
            unsigned short pos = list.pos;
            if (pos + 1 < list.count) {
                list.pos = pos + 1;
                return;
            }
        }
        if (OnlineConfirmPressed()) {
            if (!m_items[list.pos].disabled) {
                g_sfx.PlaySelect();
                switch (m_ids[list.pos]) {
                case ENTRY_ADD_FRIEND: {
                    m_state = STATE_ADDING_FRIEND;
                    int busy = g_buddyClient.AskFriend(m_playerName, (BuddyDoneT)FriendAddedCallback, this);
                    if (busy == 0)
                        FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_ADDING_FRIEND], ANSWER_NONE, false);
                    else
                        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], ANSWER_OK, false);
                    return;
                }
                case ENTRY_SEND_MAIL:
                    m_state = STATE_TYPING_MAIL;
                    g_widgetMgr.m_onScreenKeyboard.Show(true, 1);
                    g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
                    return;
                case ENTRY_VIEW_PROFILE:
                    g_netSession.m_lobby.GetGameParams(&params);
                    params.m_params[2] &= ~PARAM_IN_LOBBY;
                    g_netSession.m_lobby.SetGameParams(&params);
                    m_state = STATE_UPDATING_PLAYER;
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                    m_nextScreen = CFrontEndShared::RESULT_PLAYER_STATS;
                    return;
                case ENTRY_BLOCK_MAIL:
                    m_state = STATE_BLOCK_QUESTION;
                    FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES], ANSWER_NO, false);
                    break;
                case ENTRY_KICK:
                    m_state = STATE_KICK_QUESTION;
                    FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_KICK_PLAYER], ANSWER_NO, false);
                    break;
                case ENTRY_FEEDBACK:
                    g_netSession.m_lobby.GetGameParams(&params);
                    params.m_params[2] &= ~PARAM_IN_LOBBY;
                    g_netSession.m_lobby.SetGameParams(&params);
                    m_state = STATE_UPDATING_PLAYER;
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UPDATING_PLAYER_OPTIONS], ANSWER_NONE, false);
                    m_nextScreen = CFrontEndShared::RESULT_REPORT_PLAYER;
                    return;
                }
                return;
            }
        }
        if (input->menu.rep[kMenuBack].pressed == 0)
            return;
    }
    ShowRows();
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a1220 ?ConfirmPrompt@CB3OnlineLobbyPage@@
// STATE_ADDING_FRIEND: accept on the message that tells how it went (MSGBOX_OK) goes back to the rows.
void CB3OnlineLobbyPage::ConfirmPrompt()
{
    if (FeMessageBoxKind() == MSGBOX_OK && OnlineConfirmPressed()) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowRows();
        g_sfx.PlaySelect();
    }
}

// FUNCTION: 0x000a1250 ?UpdateBuddyBanningMode@CB3OnlineLobbyPage@@
// STATE_BLOCK_QUESTION, "block messages from this person?": yes sends the request for m_playerName and shows the
// waiting or the error prompt (the buddy callback shows the result); no goes back to the player's menu; OK on the
// result goes back to the players.
void CB3OnlineLobbyPage::UpdateBuddyBanningMode()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, !OnlineIsController());
    if (result == ANSWER_YES) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_muteDone = (BuddyDoneT)LobbyBlockMailDone;
        g_buddyClient.m_muteUser = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, m_playerName, BuddyMuteCallback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_playerName);
            if (entry)
                BuddyRosterFreeMsgs(entry, error);
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_BLOCKING_MESSAGES];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_TEXT].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
            if (g_promptButtons[MSGBOX_TEXT].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, text, button1, button2, ANSWER_NONE, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_MESSAGES_NOT_BLOCKED];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            if (g_promptButtons[MSGBOX_OK].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
        }
    } else if (result == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        g_sfx.PlaySelect();
        ShowRows();
    } else if (result == ANSWER_NO) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_PLAYER_MENU;
        g_sfx.PlayBack();
    }
}

// FUNCTION: 0x000a1450 ?PollKickPrompt@CB3OnlineLobbyPage@@
// STATE_KICK_QUESTION: yes has the lobby remove m_playerName (reason 0) and
// goes back to the players, no goes back to the player's menu.
void CB3OnlineLobbyPage::PollKickPrompt()
{
    bool controller = OnlineIsController();
    int answer = g_widgetMgr.m_messageBox.Poll(0, !controller);
    if (answer == ANSWER_YES) {
        g_widgetMgr.m_messageBox.DoRelease();
        g_netSession.m_lobby.KickPlayer(m_playerName, KICKREASON_HOST);
        ShowRows();
        PlayFeStartSound();
    } else if (answer == ANSWER_NO) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_PLAYER_MENU;
        g_sfx.PlayBack();
    }
}
void OnlineLoadGameInfo();

// FUNCTION: 0x000a1560 ?UpdateLaunchGame@CB3OnlineLobbyPage@@
// The start of the race, in two halves. The owner presses Start when everybody is ready: the game is locked
// (STATE_LOCKING). On every console, once the lobby says that the game has started: takes over the players and the
// event and shows "PLEASE WAIT, THE GAME IS ABOUT TO LAUNCH..." (STATE_LAUNCHING).
void CB3OnlineLobbyPage::UpdateLaunchGame()
{
    CPad *pad = &g_pads[g_padOfPlayer1];
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby)) {
        if (pad->menu.rep[kMenuStart].pressed != 0 && m_allCarsAllowed && m_allLinked &&
            g_netSession.m_numPlayers > 1 && m_state != STATE_UPDATING_GAME && m_state != STATE_UPDATING_MEAN && m_state != STATE_UPDATING_PLAYER) {
            g_netSession.m_lobby.LockGame();
            m_state = STATE_LOCKING;
        }
    }
    if ((g_netSession.m_lobby.m_game->m_sysFlags & LOBBYGAME_SYSFLAG_STARTED) != 0 && m_state != STATE_UPDATING_GAME &&
        m_state != STATE_UPDATING_MEAN && m_state != STATE_UPDATING_PLAYER) {
        g_numEventPlayers = m_numRows;
        g_netSession.RebuildPlayerList();
        g_launchHostId = g_netSession.m_lobby.GetHostPlayerId();
        OnlineLoadGameInfo();
        m_state = STATE_LAUNCHING;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_GAME_ABOUT_TO_LAUNCH], ANSWER_NONE, false);
    }
}

// The number of other players: an empty slot is the local one (inlined twice in 0xA16E0).
static inline int OnlineCountPlayers()
{
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i] != 0)
            count++;
    }
    return count;
}

static __forceinline void OnlineNoBars(CB3OnlineLobbyPage *s, int row);

// SetPlayerLatency(row, -1) as ClearRow, UpdateLatency and RebuildList inline it. The form must stay: a helper without calls,
// every store computing its own address, the clears first, and the colour returned by value from another helper.
static __forceinline CVec4 OnlineBlack()
{
    CVec4 black;
    black.x = 0.0f; black.y = 0.0f; black.z = 0.0f; black.w = 1.0f;
    return black;
}
static __forceinline void OnlineNoBars(CB3OnlineLobbyPage *s, int row)
{
    if (row >= s->m_top && (row -= s->m_top) < ONLINE_VISIBLE_ROWS) {
        s->m_cells[row + 1][PLAYER_COL_SIGNAL].draw = 0;
        s->m_cells[row + 1][PLAYER_COL_SIGNAL].measure = 0;
        s->m_signalBars[row].count = -1;
        s->m_signalBars[row].icon.colour = OnlineBlack();
    }
}

// FUNCTION: 0x000a16e0 ?UpdateLatency@CB3OnlineLobbyPage@@
// Refreshes the signal bars of the player rows from each player's lag (60..500 ms mapped to 4..0)
// and of the own row from their mean; without other players the own row has none.
void CB3OnlineLobbyPage::UpdateLatency()
{
    CONV_STACK_THIS();
    float sum = 0.0f;
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CNetPlayer *player = g_netSession.m_players[i] ? g_netSession.m_players[i] : 0;     // must be this ternary
        if (player != 0) {
            float lag = OnlinePlayerLag(player);
            if (lag > 500.0f) {
                lag = 500.0f;
            } else if (60.0f > lag) {
                lag = 60.0f;
            }
            float scale = 1.0f / 440.0f;
            float level = (500.0f - lag) * scale;
            level = level * 4.0f;
            sum = level + sum;
            SetPlayerLatency(i, (int)level);
        }
    }
    if (OnlineCountPlayers() > 0) {
        SetPlayerLatency(m_ownRow, (int)(sum / OnlineCountPlayers()));
        return;
    }
    int slot = -1;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i] == 0) {
            slot = i;
            break;
        }
    }
    if (slot > -1)
        OnlineNoBars(this, m_ownRow);
}

// FUNCTION: 0x000a1870 ?UpdateConfirmLeave@CB3OnlineLobbyPage@@
// "ARE YOU SURE YOU WANT TO LEAVE THE GAME?": yes leaves it (STATE_LEAVING), no goes back to the players.
void CB3OnlineLobbyPage::UpdateConfirmLeave()
{
    bool controller = OnlineIsController();
    int answer = g_widgetMgr.m_messageBox.Poll(0, !controller);
    if (answer == ANSWER_YES) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_LEAVING_GAME], ANSWER_NONE, false);
        m_state = STATE_LEAVING;
        g_netSession.m_lobby.LeaveCurrentGame();
        PlayFeStartSound();
    } else if (answer == ANSWER_NO) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowRows();
        g_sfx.PlayBack();
    }
}

// FUNCTION: 0x000a19b0 ?OnlinePollCarNotAllowed@@
// STATE_CAR_NOT_ALLOWED: OK on the message that the allowed cars have changed leads to the choice of a car, once
// the lobby has answered.
void OnlinePollCarNotAllowed()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    bool controller = OnlineIsController();
    if (g_widgetMgr.m_messageBox.Poll(0, !controller) == ANSWER_OK && lobby->GetLobbyStatus() == LOBBYREQ_DONE) {
        g_widgetMgr.m_messageBox.DoRelease();
        g_frontEndShared.m_result = CFrontEndShared::RESULT_CHOOSE_CAR;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        g_sfx.PlaySelect();
    }
}

// FUNCTION: 0x000a1ab0 ?Release@CB3OnlineLobbyPage@@
// Slot 1: takes the chat callback back.
void CB3OnlineLobbyPage::Release()
{
    g_netSession.m_lobby.m_chatCb[0] = 0;
    g_netSession.m_lobby.m_chatCb[1] = 0;
}

#define g_sentFriendRequestTexture IN_OBJECT(g_carSlots, 0x600, int *)  // 0x00464618 (= g_carSlots+0x600)

// Copies an icon's UV rectangle. Must take the four CVec2 by reference: assigning or passing whole rectangles gives other
// code in 0xA1AC0.
static __forceinline void CopyUVPair(CVec2 &uv0, CVec2 &uv1, const CVec2 &src0, const CVec2 &src1)
{
    uv0 = src0;
    uv1 = src1;
}
#define CopyUV(dst, src) CopyUVPair((dst).uv0, (dst).uv1, (src).uv0, (src).uv1)

// FUNCTION: 0x000a1ac0 ?LayoutScreen@CB3OnlineLobbyPage@@
// Lays the player table out: the sizes of its rows and columns, the records of the heading and of the six visible
// rows, then the cells that draw them (row 0 is the heading).
void CB3OnlineLobbyPage::LayoutScreen()
{
    m_table.numRows = ONLINE_VISIBLE_ROWS + 1;
    m_table.numCols = PLAYER_COLS;
    m_table.rows = m_rowTracks;
    m_table.cols = m_colTracks;
    m_table.cells = &m_cells[0][0];
    m_table.workText = m_workBuffer;
    m_table.maxSize = CVec2(-1.0f, -1.0f);
    m_colTracks[PLAYER_COL_FRIEND].gap = 5.0f;
    m_colTracks[PLAYER_COL_FRIEND].size = krFriendColumnWidth;
    m_colTracks[PLAYER_COL_FRIEND].flexible = false;
    m_colTracks[PLAYER_COL_NAME].gap = 10.0f;
    m_colTracks[PLAYER_COL_NAME].size = 310.0f;
    m_colTracks[PLAYER_COL_NAME].flexible = false;
    m_colTracks[PLAYER_COL_RANK].gap = 5.0f;
    m_colTracks[PLAYER_COL_RANK].size = 74.0f;
    m_colTracks[PLAYER_COL_RANK].flexible = false;
    m_colTracks[PLAYER_COL_VOICE].gap = 10.0f;
    m_colTracks[PLAYER_COL_VOICE].size = 21.0f;
    m_colTracks[PLAYER_COL_VOICE].flexible = false;
    m_colTracks[PLAYER_COL_CAR].gap = 5.0f;
    m_colTracks[PLAYER_COL_CAR].size = 32.0f;
    m_colTracks[PLAYER_COL_CAR].flexible = false;
    m_colTracks[PLAYER_COL_SIGNAL].gap = 5.0f;
    m_colTracks[PLAYER_COL_SIGNAL].size = krHostPixelWidthPixels + 5.0f;
    m_colTracks[PLAYER_COL_SIGNAL].flexible = false;
    m_rowTracks[0].gap = 0.0f;
    m_rowTracks[0].size = 24.0f;
    m_rowTracks[0].flexible = false;
    m_rowTracks[1].gap = 1.0f;
    m_rowTracks[1].size = 24.0f;
    m_rowTracks[1].flexible = false;
    m_rowTracks[2].gap = 1.0f;
    m_rowTracks[2].size = 24.0f;
    m_rowTracks[2].flexible = false;
    m_rowTracks[3].gap = 1.0f;
    m_rowTracks[3].size = 24.0f;
    m_rowTracks[3].flexible = false;
    m_rowTracks[4].gap = 1.0f;
    m_rowTracks[4].size = 24.0f;
    m_rowTracks[4].flexible = false;
    m_rowTracks[5].gap = 1.0f;
    m_rowTracks[5].size = 24.0f;
    m_rowTracks[5].flexible = false;
    m_rowTracks[6].gap = 1.0f;
    m_rowTracks[6].size = 24.0f;
    m_rowTracks[6].flexible = false;

    // The heading.
    for (int i = 0; i < PLAYER_COLS; i++) {
        if (i == PLAYER_COL_NAME) {
            m_nameHeading.colour = g_frontEndShared.colour;
            m_nameHeading.height = 24.0f;
            m_nameHeading.pivot = CVec2(0.0f, 0.0f);
            m_nameHeading.font = g_graphicsManager.m_fontSmall;
            m_nameHeading.style = 0;
            m_nameHeading.text = g_textBank->strings[TEXT_PLAYER_LIST_NAME];
            m_nameHeading.text = g_textBank->strings[TEXT_PLAYER_LIST_NAME];
            m_nameHeading.pivot = CVec2(0.0f, 0.0f);
            continue;
        }
        if (i == PLAYER_COL_RANK) {
            m_rankHeading.colour = g_frontEndShared.colour;
            m_rankHeading.pivot = CVec2(0.0f, 0.0f);
            m_rankHeading.height = 24.0f;
            m_rankHeading.font = g_graphicsManager.m_fontSmall;
            m_rankHeading.style = 0;
            m_rankHeading.text = g_textBank->strings[TEXT_RANK];
            m_rankHeading.pivot = CVec2(1.0f, 0.0f);
            continue;
        }
        if (i == PLAYER_COL_VOICE) {
            m_headingIcons[PLAYER_COL_VOICE].size = CVec2(krVoiceIconWidth, krVoiceIconHeight);
            CopyUV(m_headingIcons[PLAYER_COL_VOICE], g_iconRects[4]);
        } else if (i == PLAYER_COL_CAR) {
            m_headingIcons[PLAYER_COL_CAR].size = CVec2(krCarIconWidth, krCarIconHeight);
            CopyUV(m_headingIcons[PLAYER_COL_CAR], g_iconRects[1]);
        } else if (i == PLAYER_COL_SIGNAL) {
            m_headingIcons[PLAYER_COL_SIGNAL].size = CVec2(krHostPixelWidthPixels, krSignalArrowHeight);
            CopyUV(m_headingIcons[PLAYER_COL_SIGNAL], g_iconRects[2]);
        }
        m_headingIcons[i].colour = g_frontEndShared.colour;
        m_headingIcons[i].texture = g_lobbyIconsTexture;
        m_headingIcons[i].pivot = CVec2(0.5f, 0.5f);
    }

    m_noCarText.colour = g_frontEndShared.colour;
    m_noCarText.pivot = CVec2(0.5f, 0.0f);
    m_noCarText.height = 24.0f;
    m_noCarText.font = g_graphicsManager.m_fontSmall;
    m_noCarText.style = 0;
    m_noCarText.text = m_noCarBuffer;
    Utf8ToUnicode("?", m_noCarBuffer, 2);
    m_talkIcon.size = CVec2(krTalkIconWidth, krTalkIconHeight);
    m_talkIcon.colour = g_frontEndShared.colour;
    m_talkIcon.texture = g_lobbyIconsTexture;
    CopyUV(m_talkIcon, g_iconRects[8]);
    m_talkIcon.pivot = CVec2(0.5f, 0.5f);
    m_talkText.colour = g_frontEndShared.colour;
    m_talkText.height = 24.0f;
    m_talkText.font = g_graphicsManager.m_fontSmall;
    m_talkText.style = 0;
    m_talkText.text = m_talkBuffer;
    m_talkText.pivot = CVec2(0.0f, 0.5f);

    // The six visible rows' records.
    for (int r = 0; r < ONLINE_VISIBLE_ROWS; r++) {
        m_nameTexts[r].colour = g_frontEndShared.colour;
        m_nameTexts[r].height = krRowTextHeight;
        m_nameTexts[r].font = g_graphicsManager.m_fontSmall;
        m_nameTexts[r].text = m_nameBuffers[r];
        m_nameTexts[r].pivot = CVec2(0.0f, 0.0f);
        m_nameTexts[r].style = 0;
        m_rankTexts[r].colour = g_frontEndShared.colour;
        m_rankTexts[r].height = krRowTextHeight;
        m_rankTexts[r].font = g_graphicsManager.m_fontSmall;
        m_rankTexts[r].text = m_rankBuffers[r];
        m_rankTexts[r].pivot = CVec2(1.0f, 0.0f);
        m_rankTexts[r].style = 0;
        m_carIcons[r].size = CVec2(krCarPictureWidth, krCarPictureHeight);
        m_carIcons[r].pivot = CVec2(0.5f, 0.5f);
        m_voiceIcons[r][VOICE_ICON_OFF].size = CVec2(13.0f, 15.0f);
        m_voiceIcons[r][VOICE_ICON_OFF].colour = g_frontEndShared.colour;
        m_voiceIcons[r][VOICE_ICON_OFF].texture = g_lobbyIconsTexture;
        CopyUV(m_voiceIcons[r][VOICE_ICON_OFF], g_iconRects[5]);
        m_voiceIcons[r][VOICE_ICON_OFF].pivot = CVec2(0.5f, 0.5f);
        m_voiceIcons[r][VOICE_ICON_SPEAKERS].size = CVec2(10.0f, 16.0f);
        m_voiceIcons[r][VOICE_ICON_SPEAKERS].colour = g_frontEndShared.colour;
        m_voiceIcons[r][VOICE_ICON_SPEAKERS].texture = g_lobbyIconsTexture;
        CopyUV(m_voiceIcons[r][VOICE_ICON_SPEAKERS], g_iconRects[6]);
        m_voiceIcons[r][VOICE_ICON_SPEAKERS].pivot = CVec2(0.5f, 0.5f);
        m_voiceIcons[r][VOICE_ICON_HEADSET].size = CVec2(21.0f, 16.0f);
        m_voiceIcons[r][VOICE_ICON_HEADSET].colour = g_frontEndShared.colour;
        m_voiceIcons[r][VOICE_ICON_HEADSET].texture = g_lobbyIconsTexture;
        CopyUV(m_voiceIcons[r][VOICE_ICON_HEADSET], g_iconRects[4]);
        m_voiceIcons[r][VOICE_ICON_HEADSET].pivot = CVec2(0.5f, 0.5f);
        m_friendIcons[r].size = CVec2(20.0f, 22.0f);
        m_friendIcons[r].colour = g_frontEndShared.m_white;
        m_friendIcons[r].texture = *(CTexture **)&g_sentFriendRequestTexture;
        CopyUV(m_friendIcons[r], g_iconRects[0]);
        m_friendIcons[r].pivot = CVec2(0.5f, 0.5f);
        m_signalBars[r].icon.size = CVec2(krBarIconWidth, krBarIconHeight);
        m_signalBars[r].icon.colour = g_frontEndShared.colour;
        m_signalBars[r].icon.texture = g_lobbyIconsTexture;
        CopyUV(m_signalBars[r].icon, g_iconRects[7]);
        m_signalBars[r].icon.pivot = CVec2(0.0f, 0.0f);
        m_signalBars[r].scale = CVec2(0.5f, 0.5f);
        m_signalBars[r].count = 0;
    }

    // The cells. `cell` must be the full path: a reference is computed once per pass.
#define cell m_cells[row][c]
    for (int row = 0; row < ONLINE_VISIBLE_ROWS + 1; row++) {
        for (int c = 0; c < PLAYER_COLS; c++) {
            if (row == 0) {
                if (c == PLAYER_COL_NAME) {
                    cell.draw = (PTableCellCb)DrawFeCellFitB;
                    cell.measure = (PTableCellCb)FeGetCellTextSize;
                    cell.record = &m_nameHeading;
                } else if (c == PLAYER_COL_FRIEND) {
                    cell.draw = 0;
                    cell.measure = 0;
                } else if (c == PLAYER_COL_RANK) {
                    cell.draw = (PTableCellCb)DrawFeCellFitB;
                    cell.measure = (PTableCellCb)FeGetCellTextSize;
                    cell.record = &m_rankHeading;
                } else if (c == PLAYER_COL_SIGNAL) {
                    cell.draw = (PTableCellCb)OnlineArrowsDraw;
                    cell.measure = (PTableCellCb)OnlineIconSize;
                    cell.record = &m_headingIcons[PLAYER_COL_SIGNAL];
                } else {
                    cell.draw = (PTableCellCb)DrawFeIcon;
                    cell.measure = (PTableCellCb)FeGetIconSize;
                    cell.record = &m_headingIcons[c];
                }
            } else {
                if (c == PLAYER_COL_FRIEND) {
                    cell.draw = 0;
                    cell.measure = 0;
                    cell.record = &m_friendIcons[row - 1];
                } else if (c == PLAYER_COL_NAME) {
                    cell.draw = (PTableCellCb)DrawFeCellFitB;
                    cell.measure = (PTableCellCb)FeGetCellTextSize;
                    cell.record = &m_nameTexts[row - 1];
                } else if (c == PLAYER_COL_RANK) {
                    cell.draw = (PTableCellCb)DrawFeCellFitB;
                    cell.measure = (PTableCellCb)FeGetCellTextSize;
                    cell.record = &m_rankTexts[row - 1];
                } else if (c == PLAYER_COL_CAR) {
                    cell.draw = 0;
                    cell.measure = 0;
                    cell.record = &m_carIcons[row - 1];
                } else if (c == PLAYER_COL_VOICE) {
                    cell.draw = 0;
                    cell.measure = 0;
                    cell.record = &m_voiceIcons[row - 1][VOICE_ICON_HEADSET];
                } else if (c == PLAYER_COL_SIGNAL) {
                    cell.draw = 0;
                    cell.measure = 0;
                    cell.record = &m_signalBars[row - 1];
                }
            }
        }
    }
#undef cell
}

// The game calls CVec4::operator= (0x116A0) out of line for most row colours: this wrapper and its pragma keep it a call.
#pragma inline_depth(0)
static __forceinline void OnlineCopyColour(CVec4 *dst, const CVec4 &src)
{
    *dst = src;
}
#pragma inline_depth()

// FUNCTION: 0x000a2640 ?SetPlayerName@CB3OnlineLobbyPage@@
// Sets the name in the visible row `row` and its colour: that of the chosen row while the table takes the input, else by
// `notReady` (the player is on another screen, or has a car that the game does not allow); `redTeam` = the red team's colours.
// Two of the six colour copies are expanded in the game, the others are calls: hence the two forms.
inline void CB3OnlineLobbyPage::SetPlayerName(int row, const char *name, bool notReady, bool redTeam)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(name, m_nameBuffers[row], 0x10);
        if (row == m_cursor.pos && m_state == STATE_PLAYERS) {
            if (redTeam)
                OnlineCopyColour(&m_nameTexts[row].colour, g_redTeamRowColours[1]);
            else
                OnlineCopyColour(&m_nameTexts[row].colour, g_frontEndShared.m_selected);
        } else if (notReady) {
            if (redTeam)
                m_nameTexts[row].colour.v = g_redTeamRowColours[2].v;      // must be `.v`: `=` stays a call
            else
                OnlineCopyColour(&m_nameTexts[row].colour, g_frontEndShared.m_dimmed);
        } else {
            if (redTeam)
                m_nameTexts[row].colour.v = g_redTeamRowColours[0].v;
            else
                OnlineCopyColour(&m_nameTexts[row].colour, g_frontEndShared.colour);
        }
    }
}

// SetPlayerName(row, name, notReady, false) as RebuildList 0xA3460 inlines it. Must be a copy: there the game expands every
// colour copy, in SetPlayerName's own body four of the six are calls.
static __forceinline void LobbySetRowLabelOff(CB3OnlineLobbyPage *p, int row, const char *name, bool notReady)
{
    if (row >= p->m_top && (row -= p->m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(name, p->m_nameBuffers[row], 0x10);
        if (row == p->m_cursor.pos && p->m_state == CB3OnlineLobbyPage::STATE_PLAYERS)
            p->m_nameTexts[row].colour = g_frontEndShared.m_selected;
        else if (notReady)
            p->m_nameTexts[row].colour = g_frontEndShared.m_dimmed;
        else
            p->m_nameTexts[row].colour = g_frontEndShared.colour;
    }
}

// IntToWStr must be called through this helper: called directly in SetRowRank it changes how IntToWStr takes
// its first parameter in the whole program.
static __forceinline void LobbyValueDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, 0);
}

// FUNCTION: 0x000a2760 ?SetRowRank@CB3OnlineLobbyPage@@
// Sets the rank in the visible row `row` (-1: none; 0: a dash; other negative values get a minus sign) and its colour like
// SetPlayerName's.
inline void CB3OnlineLobbyPage::SetRowRank(int row, int rank, bool notReady, bool redTeam)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (rank == -1) {
            m_cells[row + 1][PLAYER_COL_RANK].draw = 0;
            m_cells[row + 1][PLAYER_COL_RANK].measure = 0;
            return;
        }
        UTF16 *text = m_rankBuffers[row];
        if (rank == 0) {
            Utf8ToUnicode("-", text, 0x10);
        } else {
            if (rank < 0) {
                UTF16 sign = g_minusSign;
                rank = -rank;
                *text++ = sign;
            }
            LobbyValueDigits(text, rank);
        }
        m_cells[row + 1][PLAYER_COL_RANK].draw = (PTableCellCb)DrawFeCellFitB;
        m_cells[row + 1][PLAYER_COL_RANK].measure = (PTableCellCb)FeGetCellTextSize;
        if (row == m_cursor.pos && m_state == STATE_PLAYERS) {
            if (redTeam)
                m_rankTexts[row].colour = g_redTeamRowColours[1];
            else
                m_rankTexts[row].colour = g_frontEndShared.m_selected;
        } else if (notReady) {
            if (redTeam)
                m_rankTexts[row].colour = g_redTeamRowColours[2];
            else
                m_rankTexts[row].colour = g_frontEndShared.m_dimmed;
        } else {
            if (redTeam)
                m_rankTexts[row].colour = g_redTeamRowColours[0];
            else
                m_rankTexts[row].colour = g_frontEndShared.colour;
        }
    }
}

// FUNCTION: 0x000a28f0 ?SetPlayerHeadsetStatus@CB3OnlineLobbyPage@@
// Shows the voice icon of the visible row `row`; `flags` is a NETVOICE_ (none: no icon).
void CB3OnlineLobbyPage::SetPlayerHeadsetStatus(int row, unsigned char flags)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (flags & NETVOICE_OFF) {
            m_cells[row + 1][PLAYER_COL_VOICE].draw = (PTableCellCb)DrawFeIcon;
            m_cells[row + 1][PLAYER_COL_VOICE].measure = (PTableCellCb)FeGetIconSize;
            m_cells[row + 1][PLAYER_COL_VOICE].record = &m_voiceIcons[row][VOICE_ICON_OFF];
            return;
        }
        if (flags & NETVOICE_SPEAKERS) {
            m_cells[row + 1][PLAYER_COL_VOICE].draw = (PTableCellCb)DrawFeIcon;
            m_cells[row + 1][PLAYER_COL_VOICE].measure = (PTableCellCb)FeGetIconSize;
            m_cells[row + 1][PLAYER_COL_VOICE].record = &m_voiceIcons[row][VOICE_ICON_SPEAKERS];
            return;
        }
        if (flags & NETVOICE_HEADSET) {
            m_cells[row + 1][PLAYER_COL_VOICE].draw = (PTableCellCb)DrawFeIcon;
            m_cells[row + 1][PLAYER_COL_VOICE].measure = (PTableCellCb)FeGetIconSize;
            m_cells[row + 1][PLAYER_COL_VOICE].record = &m_voiceIcons[row][VOICE_ICON_HEADSET];
            return;
        }
        m_cells[row + 1][PLAYER_COL_VOICE].draw = 0;
        m_cells[row + 1][PLAYER_COL_VOICE].measure = 0;
        m_cells[row + 1][PLAYER_COL_VOICE].record = &m_voiceIcons[row][VOICE_ICON_OFF];
    }
}

// FUNCTION: 0x000a29c0 ?SetPlayerTalking@CB3OnlineLobbyPage@@
// The player in the visible row `row` is talking: shows m_talkIcon in place of the voice icon.
void CB3OnlineLobbyPage::SetPlayerTalking(int row)
{
    char blank[4];
    blank[0] = 0;
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(blank, m_talkBuffer, 3);
        m_cells[row + 1][PLAYER_COL_VOICE].draw = (PTableCellCb)DrawFeIcon;
        m_cells[row + 1][PLAYER_COL_VOICE].measure = (PTableCellCb)FeGetIconSize;
        m_cells[row + 1][PLAYER_COL_VOICE].record = &m_talkIcon;
    }
}

// FUNCTION: 0x000a2a20 ?SetPlayerCar@CB3OnlineLobbyPage@@
// Shows the picture of car `id` in colour number `colour` in the visible row `row` (0: "?", no car chosen yet; -1: nothing).
inline void CB3OnlineLobbyPage::SetPlayerCar(int row, CgsID id, int colour)
{
    if (row >= m_top) {
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            if (id == 0) {
                m_cells[row + 1][PLAYER_COL_CAR].draw = (PTableCellCb)DrawFeCellFitB;
                m_cells[row + 1][PLAYER_COL_CAR].measure = (PTableCellCb)FeGetCellTextSize;
                m_cells[row + 1][PLAYER_COL_CAR].record = &m_noCarText;
                return;
            }
            if (id == (CgsID) - 1) {
                m_cells[row + 1][PLAYER_COL_CAR].draw = 0;
                m_cells[row + 1][PLAYER_COL_CAR].measure = 0;
                return;
            }
            // The row of the table counted from this page's start: the cells' addresses must be computed before the icon's.
            CB3OnlineLobbyPage *r = (CB3OnlineLobbyPage *)((char *)this + row * sizeof(m_cells[0]));
            m_carIcons[row].id = id;
            r->m_cells[1][PLAYER_COL_CAR].record = &m_carIcons[row];
            r->m_cells[1][PLAYER_COL_CAR].draw = (PTableCellCb)DrawFeIconBox;
            r->m_cells[1][PLAYER_COL_CAR].measure = (PTableCellCb)SizeFeIconBox;
            m_carIcons[row].colour = colour;
        }
    }
}

static inline CVec4 OnlineColour(float red, float green, float blue, float alpha)
{
    CVec4 colour;
    colour.x = red;
    colour.y = green;
    colour.z = blue;
    colour.w = alpha;
    return colour;
}

#pragma inline_depth(0)
// FUNCTION: 0x000a2ae0 ?SetPlayerLatency@CB3OnlineLobbyPage@@
// Gives the visible row `row` as many signal bars as `level` says (0..4; -1: nothing): one is red, two or three yellow, four
// have the menu's colour.
inline void CB3OnlineLobbyPage::SetPlayerLatency(int row, int level)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (level > -1) {
            m_cells[row + 1][PLAYER_COL_SIGNAL].draw = (PTableCellCb)DrawFeIconRow;
            m_cells[row + 1][PLAYER_COL_SIGNAL].measure = (PTableCellCb)SizeFeIconRow;
        } else {
            m_cells[row + 1][PLAYER_COL_SIGNAL].draw = 0;
            m_cells[row + 1][PLAYER_COL_SIGNAL].measure = 0;
        }
        m_signalBars[row].count = level;
        if (level < 1) {
            CVec4 colour;
            colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 1.0f;
            m_signalBars[row].icon.colour.v = colour.v;
        } else if (level < 2) {
            CVec4 colour;
            colour.x = 0.8f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 1.0f;
            m_signalBars[row].icon.colour.v = colour.v;
        } else if (level < 4) {
            CVec4 colour;
            colour.x = 0.8f; colour.y = 0.8f; colour.z = 0.0f; colour.w = 1.0f;
            m_signalBars[row].icon.colour = colour;
        } else {
            m_signalBars[row].icon.colour = g_frontEndShared.colour;
        }
    }
}
#pragma inline_depth()

// SetPlayerHeadsetStatus(row, 0), no voice icon, as ClearRow inlines it (SetPlayerHeadsetStatus itself is a call everywhere else).
static __forceinline void OnlineClearVoiceIcon(CB3OnlineLobbyPage *s, int row)
{
    if (row >= s->m_top && (row -= s->m_top) < ONLINE_VISIBLE_ROWS) {
        s->m_cells[row + 1][PLAYER_COL_VOICE].draw = 0;
        s->m_cells[row + 1][PLAYER_COL_VOICE].measure = 0;
        s->m_cells[row + 1][PLAYER_COL_VOICE].record = &s->m_voiceIcons[row][CB3OnlineLobbyPage::VOICE_ICON_OFF];
    }
}

// FUNCTION: 0x000a2c20 ?ClearRow@CB3OnlineLobbyPage@@
// Empties the row `row`: no name, rank, car, voice icon, signal bars or friend icon (the helpers above, inlined with
// constant arguments).
// The CVec4::operator= of the name's colour is a call in the game: OnlineCopyColour and the pragma keep it one.
#pragma inline_depth(1)
void CB3OnlineLobbyPage::ClearRow(int row)
{
    if (row != -1) {
        // SetPlayerName(row, "", false, false), written out
        if (row >= m_top) {
            int r = row - m_top;
            if (r < ONLINE_VISIBLE_ROWS) {
                Utf8ToUnicode("", m_nameBuffers[r], 0x10);
                if (r == m_cursor.pos && m_state == STATE_PLAYERS)
                    OnlineCopyColour(&m_nameTexts[r].colour, g_frontEndShared.m_selected);
                else
                    OnlineCopyColour(&m_nameTexts[r].colour, g_frontEndShared.colour);
            }
        }
        SetRowRank(row, -1, false, false);
        SetPlayerCar(row, (CgsID)-1, 0);
        OnlineClearVoiceIcon(this, row);
        OnlineNoBars(this, row);
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            m_cells[row + 1][PLAYER_COL_FRIEND].draw = 0;
            m_cells[row + 1][PLAYER_COL_FRIEND].measure = 0;
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x000a2dc0 ?OnKeyboardDone@CB3OnlineLobbyPage@@
// The text entry was confirmed. STATE_CHAT: the typed line goes out as a lobby chat message (an empty
// line just closes the keyboard). STATE_TYPING_MAIL: the line is sent as a buddy message to m_playerName and "sending" or the
// error is shown (STATE_MAIL_SENT; SentMailCallback shows the result); an empty line returns to the rows.
void CB3OnlineLobbyPage::OnKeyboardDone()
{
    char chat[0x80];
    char text[200];
    if (m_state == STATE_CHAT) {
        const UTF16 *typed = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(typed) > 0) {
            UnicodeToUtf8(typed, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            ClosePopup();
        }
    } else if (m_state == STATE_TYPING_MAIL) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        const UTF16 *typed = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(typed) > 0) {
            UnicodeToUtf8(typed, text, 200);
            m_state = STATE_MAIL_SENT;
            g_buddyClient.m_sendDone = SentMailCallback;
            g_buddyClient.m_sendUser = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_playerName, text,
                                                             BuddySendCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_buddyDisplay.GetSelectedName(text);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_SENDING_MAIL], ANSWER_NONE, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], ANSWER_OK, false);
            }
        } else {
            ShowRows();
        }
    }
}

// FUNCTION: 0x000a2fc0 ?ClosePopup@CB3OnlineLobbyPage@@
// Leaves the on-screen keyboard: from a chat line back to the rows, from a message to the chosen player's menu.
void CB3OnlineLobbyPage::ClosePopup()
{
    if (m_state == STATE_CHAT) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        ShowRows();
    } else if (m_state == STATE_TYPING_MAIL) {
        m_state = STATE_PLAYER_MENU;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    }
}

// FUNCTION: 0x000a3000 ?OpenChatKeyboard@CB3OnlineLobbyPage@@
// State 1 to 2: opens the on-screen keyboard for a chat line (up to 0x40 characters) and closes the list widgets.
void CB3OnlineLobbyPage::OpenChatKeyboard()
{
    if (m_state == STATE_PLAYERS) {
        CB3OnScreenKeyboardComponent &panel = g_widgetMgr.m_onScreenKeyboard;
        m_state = STATE_CHAT;
        panel.Show(true, 1);
        panel.m_allowedTextId = TEXT_LETTERS_CHAT;
        panel.SetupKeys(panel.m_shift ^ panel.m_capsLock, panel.m_symbols, panel.m_accents);
        panel.m_maxLength = 0x40;
        g_widgetMgr.m_table.DoRelease();
        FeReleaseBlockWidget(g_widgetMgr.m_tableSelect);
        if (g_widgetMgr.m_vSelect.m_active)
            g_widgetMgr.m_vSelect.DoRelease();
        if (g_widgetMgr.m_scrollBar.m_active)
            g_widgetMgr.m_scrollBar.Release();
    }
}

// FUNCTION: 0x000a30d0 ?UpdateHints@CB3OnlineLobbyPage@@
// Chooses the button hints (HINT_ flags and the arrows of the direction pad, PADARROW_) for the lobby's state and shows them
// (rebuilt only when they changed). When the game can start, the owner reads "PRESS START BUTTON TO START GAME" and, a moment
// after the screen has opened (krHintDelay), the Start entry works; otherwise the caption tells the owner what is missing.
// The others get no caption.
void CB3OnlineLobbyPage::UpdateHints()
{
    SLobbyGameInfo info;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->CLobbyClient::GetGameInfo(&info);
    if (g_widgetMgr.m_messageBox.m_active)
        return;
    if (m_state == STATE_LAUNCHING)
        return;
    unsigned __int64 mask;
    int arrows;
    if (m_state == STATE_CHAT) {
        mask = HINT_CLOSE | HINT_CHANGE | HINT_SELECT;
        arrows = PADARROW_ALL;
    } else {
        mask = HINT_CHANGE;
        arrows = PADARROW_UP_DOWN;
        if ((m_state == STATE_MENU && !m_items[m_menuPos.pos].disabled) || m_state != STATE_MENU)
            mask = HINT_CHANGE | HINT_SELECT;
        if (m_state == STATE_PLAYERS) {
            mask |= HINT_OPTIONS;       // for Y: ShowLobbyMenu
            if (lobby->GetLobbyStatus() == LOBBYREQ_DONE)
                mask |= HINT_BACK;
        } else {
            if (m_state == STATE_MENU) {
                int item = FindEntry(ENTRY_LEAVE_GAME);
                if (item != -1) {
                    int status = lobby->GetLobbyStatus();
                    if (m_items[item].disabled == (status == LOBBYREQ_DONE))
                        g_widgetMgr.m_vSelect.SetItemEnabled(item, lobby->GetLobbyStatus() == LOBBYREQ_DONE);
                }
            }
            mask |= HINT_BACK;
        }
    }
    // The owner's caption: press START, or what is missing for a start. The menu's entry follows.
    int idx;        // `refresh` is reached from both branches
    if (m_allCarsAllowed && m_allLinked && g_netSession.IsGameOwner() &&
        g_netSession.m_numPlayers > 1 && !(lobby->m_game->m_sysFlags & LOBBYGAME_SYSFLAG_STARTED) && m_listBuilt &&
        m_state != STATE_UPDATING_GAME && m_state != STATE_UPDATING_MEAN && m_state != STATE_UPDATING_PLAYER) {
        mask |= HINT_START_GAME;
        g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, TEXT_PRESS_START_TO_START_GAME, 28.0f);
        idx = FindEntry(ENTRY_START_GAME);
        if (idx != -1) {
            bool disabled = m_items[idx].disabled;
            if (disabled && m_state == STATE_MENU && m_time > krHintDelay) {
                g_widgetMgr.m_vSelect.Items()[idx].disabled = false;
                goto refresh;
            }
            if (krHintDelay > m_time && m_state == STATE_MENU && !disabled) {
                g_widgetMgr.m_vSelect.Items()[idx].disabled = true;
                goto refresh;
            }
        }
    } else if (g_netSession.IsGameOwner()) {
        if (g_netSession.m_numPlayers >= 2 && !m_blueTeamHasPlayer)
            g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, TEXT_NEED_MORE_BLUE_PLAYERS, 28.0f);
        else if (g_netSession.m_numPlayers >= 2 && !m_redTeamHasPlayer)
            g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, TEXT_NEED_MORE_RED_PLAYERS, 28.0f);
        else
            g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, TEXT_WAITING_FOR_PLAYERS, 28.0f);
        idx = FindEntry(ENTRY_START_GAME);
        if (idx != -1 && !m_items[idx].disabled && m_state == STATE_MENU) {
            g_widgetMgr.m_vSelect.Items()[idx].disabled = true;
        refresh:
            g_widgetMgr.m_vSelect.RefreshItem(idx, g_widgetMgr.m_vSelect.Selected() == idx, g_widgetMgr.m_vSelect.X());
        }
    }
    {
        CB3PromptsComponent *hint = &g_widgetMgr.m_prompts;
        if (hint->m_active) {
            if (hint->m_prompts == mask && hint->m_dpadArrows == arrows)
                return;
        } else {
            hint->Prepare(0, PADARROW_UP_DOWN);
            if (!hint->m_active)
                goto show;
        }
        {
            CFeWidget *w = hint;
            w->Release();
        }
    show:
        hint->Prepare(mask, arrows);
    }
}

// FUNCTION: 0x000a3420 ?ScrollBack@CB3OnlineLobbyPage@@
// Scrolls the list back up while fewer than a full page of rows would be shown.
void CB3OnlineLobbyPage::ScrollBack()
{
    int total = g_extraLobbyPlayers + g_netSession.m_numPlayers;   // must be in this order
    int shown = total - m_top;
    while (m_top != 0 && shown < ONLINE_VISIBLE_ROWS) {
        m_top--;
        shown = total - m_top;
    }
}

// A player's lobby record (at +0x4B8 of a CNetPlayer; the local console uses g_localPlayerKey).
struct SLobbyEntry
{
    char  m_name[0x20];                 // +0x00
    CgsID m_id;                         // +0x20 the vehicle
    int   m_colour;                     // +0x28 of the car
    char  m_pad2C[4];
    unsigned char m_voiceState;              // +0x30 the voice state, NETVOICE_
    bool  m_inLobby;                      // +0x31 PARAM_IN_LOBBY: the player is on the lobby screen
    bool  m_redTeam;                    // +0x32
};

// The first empty player slot of the session, -1 if none.
static __forceinline int OnlineFreeSlot()
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i] == 0)
            return i;
    }
    return -1;
}

// A {cursor, count} pair for a list of `n` entries: the cursor is kept inside the list.
static __forceinline void OnlineSetCount(unsigned short *pos, int n)
{
    unsigned short cur = pos[0];
    pos[1] = (unsigned short)n;
    if (cur >= n)
        cur = (unsigned short)(n - 1);
    pos[0] = cur;
}

// The same, with an empty list shown as one entry.
static __forceinline void OnlineSetCountMin1(unsigned short *pos, int n)
{
    if (n == 0) {
        pos[0] = 0;
        pos[1] = 1;
    } else {
        OnlineSetCount(pos, n);
    }
}

// The draw callbacks of a visible row's friend cell.
static __forceinline void OnlineSetRowDraw(CB3OnlineLobbyPage *s, int row, PTableCellCb draw, PTableCellCb measure)
{
    s->m_cells[row + 1][PLAYER_COL_FRIEND].draw = draw;
    s->m_cells[row + 1][PLAYER_COL_FRIEND].measure = measure;
}

static __forceinline BuddyRosterT *OnlineFindBuddy(CBuddyClient *client, const char *name)
{
    return BuddyApiFind(client->m_ref, name);
}

// FUNCTION: 0x000a3460 ?RebuildList@CB3OnlineLobbyPage@@
// Rebuilds every visible row of the lobby list from the session's players: name, rank, car, voice icon and the icon of a
// friend request, then fixes the selection window and the scroll bar. On the way it finds out whether the race can start
// (m_allCarsAllowed). An empty slot is this console's own player. `notReady` = the player is on another screen, or has no car
// that the game allows; `asked` = we have asked the player to be a friend.
void CB3OnlineLobbyPage::RebuildList()
{
    SLobbyGameInfo info;
    bool menuPlayerHere = false;        // the player whose menu was opened (m_playerName) is still here
    bool asked = false;
    g_netSession.m_lobby.GetGameInfo(&info);
    ScrollBack();
    m_numRows = 0;
    m_allCarsAllowed = true;
    m_listBuilt = true;
    m_redTeamHasPlayer = false;
    m_blueTeamHasPlayer = false;
    for (int i = 0; i < ONLINE_VISIBLE_ROWS; i++)
        ClearRow(i);
    int i = 0;
    if (g_netSession.m_numPlayers > 0) do {
        CNetPlayer *player = g_netSession.m_players[i];
        bool notReady = false;
        SLobbyEntry *e;
        int rank;
        if (player != 0) {
            e = (SLobbyEntry *)&player->m_lobbyInfo;
            if (!g_netSession.m_lobby.GetPlayerRank(e->m_name, &rank))
                rank = 0;
        } else {
            e = (SLobbyEntry *)&g_localPlayerKey;
            rank = LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self')->m_rank;
            m_ownRow = i;
        }
        if (!e->m_inLobby || !CheckCarClassLimit(e->m_id, e->m_redTeam)) {
            m_allCarsAllowed = false;
            notReady = true;
        }
        if (_stricmp(e->m_name, m_playerName) == 0)
            menuPlayerHere = true;
        int iconColour;     // of the car's picture
        if (info.m_mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {      // the team's colour
            if (e->m_redTeam) {
                m_redTeamHasPlayer = true;
                iconColour = 6;
            } else {
                m_blueTeamHasPlayer = true;
                iconColour = 7;
            }
            SetPlayerName(m_numRows, e->m_name, notReady, e->m_redTeam);
            SetRowRank(m_numRows, rank, notReady, e->m_redTeam);
        } else {
            LobbySetRowLabelOff(this, m_numRows, e->m_name, notReady);
            SetRowRank(m_numRows, rank, notReady, false);
            iconColour = e->m_colour;
            m_blueTeamHasPlayer = true;
            m_redTeamHasPlayer = true;
        }
        SetPlayerCar(m_numRows, e->m_id, iconColour);
        OnlineNoBars(this, m_numRows);
        SetPlayerHeadsetStatus(m_numRows, e->m_voiceState);
        if (g_buddyClient.m_connected) {
            BuddyRosterT *buddy = OnlineFindBuddy(&g_buddyClient, e->m_name);
            if (buddy == 0)
                asked = false;
            else
                asked = BuddyRosterIsAsked(buddy) == 1;
        }
        int row = m_numRows;
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            if (asked)
                OnlineSetRowDraw(this, row, (PTableCellCb)DrawFeIcon, (PTableCellCb)FeGetIconSize);
            else
                OnlineSetRowDraw(this, row, 0, 0);
        }
        m_numRows++;
    } while (++i < g_netSession.m_numPlayers);
    int visible = Min(m_numRows - m_top, ONLINE_VISIBLE_ROWS);
    if (!(m_blueTeamHasPlayer && m_redTeamHasPlayer))
        m_allCarsAllowed = false;
    if (!menuPlayerHere)
        m_playerName[0] = 0;
    // The voice icon of the own row, from the headset and the chosen voice mode.
    int slot = OnlineFreeSlot();
    if (slot > -1) {
        int style;
        if (g_netComms.m_voip == 0) {
            style = VOICEICON_NONE;
        } else {
            int status = VoipLocal(g_netComms.m_voip);
            if (status & VOIP_LOCAL_HEADSETOK) {
                int mode = g_netComms.m_voiceMode;
                if (mode == VOICE_SPEAKERS)
                    style = VOICEICON_SPEAKERS;
                else
                    style = mode == VOICE_OFF ? VOICEICON_OFF : VOICEICON_HEADSET;
            } else if (!(status & VOIP_LOCAL_NOHEADSET)) {
                style = g_netComms.m_voiceMode == VOICE_SPEAKERS ? VOICEICON_SPEAKERS : VOICEICON_OFF;
            } else {
                style = VOICEICON_NONE;
            }
        }
        switch (style) {
        case VOICEICON_HEADSET:
            SetPlayerHeadsetStatus(m_ownRow, NETVOICE_HEADSET);
            break;
        case VOICEICON_OFF:
            SetPlayerHeadsetStatus(m_ownRow, NETVOICE_OFF);
            break;
        case VOICEICON_SPEAKERS:
            SetPlayerHeadsetStatus(m_ownRow, NETVOICE_SPEAKERS);
            break;
        default: {
            int row = m_ownRow;
            if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
                m_cells[row + 1][PLAYER_COL_VOICE].record = &m_voiceIcons[row][VOICE_ICON_OFF];
                m_cells[row + 1][PLAYER_COL_VOICE].draw = 0;
                m_cells[row + 1][PLAYER_COL_VOICE].measure = 0;
            }
            break;
        }
        }
    } else {
        int row = m_ownRow;
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            m_cells[row + 1][PLAYER_COL_VOICE].record = &m_voiceIcons[row][VOICE_ICON_OFF];
            m_cells[row + 1][PLAYER_COL_VOICE].draw = 0;
            m_cells[row + 1][PLAYER_COL_VOICE].measure = 0;
        }
    }
    if (m_state == STATE_PLAYERS && g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.FitToText();
    OnlineSetCountMin1(&m_scroll.pos, m_numRows);
    if (m_numRows == 0) {
        if (m_state == STATE_PLAYERS) {
            if (g_widgetMgr.m_tableSelect.m_active) {
                void *mem = g_widgetMgr.m_tableSelect.m_bar;
                g_widgetMgr.m_tableSelect.m_active = false;
                if (mem) {
                    g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, mem);
                    g_widgetMgr.m_tableSelect.m_bar = 0;
                }
            }
            m_cursor.pos = 0;
            m_cursor.count = 1;
        }
    } else {
        if (m_state == STATE_PLAYERS) {
            unsigned short *p = &m_cursor.pos;
            unsigned short cur = p[0];              // OnlineSetCount written out: the ternary below needs `cur`
            p[1] = (unsigned short)visible;
            if (cur >= visible)
                cur = (unsigned short)(visible - 1);
            p[0] = cur;
            CB3TableSelectComponent &w = g_widgetMgr.m_tableSelect;
            CFeSpriteDef *table = g_widgetMgr.m_table.m_text;
            g_widgetMgr.m_tableSelect.m_active = true;
            w.m_0B = false;
            w.m_list = (CFeListPos *)p;
            w.m_shown = -1;
            w.m_firstLine = 1;
            w.m_table = table;
            // ONLY-MATCHING: the ternary has equal arms and leaves no instruction; it keeps `cur` in its register up to here.
            int top = cur ? m_top : m_top;
            int count = m_numRows;
            unsigned short cursor = *p;
            m_scroll.count = (unsigned short)count;
            if (cursor + top >= count)
                cursor = (unsigned short)(count - 1);
            else
                cursor = (unsigned short)(cursor + top);
            m_scroll.pos = cursor;
        }
    }
}

// FUNCTION: 0x000a3aa0 ?OnlineLoadGameInfo@@
// Copies the joined game's mode, track or crash event and laps into the request that the race is loaded from.
void OnlineLoadGameInfo()
{
    SLobbyGameInfo info;
    g_netSession.m_lobby.GetGameInfo(&info);
    union { CgsID id; unsigned part[2]; } event, track;
    track.part[0] = info.m_trackLo;
    track.part[1] = info.m_trackHi;
    event.part[0] = info.m_eventLo;
    event.part[1] = info.m_eventHi;
    g_tourEvent = event.id;
    g_onlineRaceType = info.m_mode;
    g_tourTrack = track.id;
    g_redTeamInfiniteBoost = info.m_redTeamInfiniteBoost == 1;
    if (g_game.trackList.IsFlagged(track.id) &&
        (info.m_mode == CB3OnlineGameOptionsPage::MODE_RACE || info.m_mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE)) {
        g_onlineNumLaps = 1;
        return;
    }
    g_onlineNumLaps = info.m_numLaps;
}

// FUNCTION: 0x000a3b30 ?GetCarClass@CB3OnlineLobbyPage@@
// The class of a vehicle id (VCLASS_) by the first four characters of its name (see GetVehicleClass,
// 0x157300); an id of another class gives its own low word.
int CB3OnlineLobbyPage::GetCarClass(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    if (strncmp(name, "COMP", 4) == 0)
        return 0;
    if (strncmp(name, "MSCL", 4) == 0)
        return 1;
    if (strncmp(name, "CUPE", 4) == 0)
        return 2;
    if (strncmp(name, "SPRT", 4) == 0)
        return 3;
    if (strncmp(name, "SUPR", 4) == 0)
        return 4;
    if (strncmp(name, "HSPC", 4) == 0)
        return 5;
    if (strncmp(name, "HEVY", 4) == 0)
        return 6;
    return *(volatile int *)&id;   // ONLY-MATCHING: the volatile read of the id's low word
}

// FUNCTION: 0x000a3c40 ?CheckCarClassLimit@CB3OnlineLobbyPage@@
// Whether a player with the car `id` may race in the joined game: the game's series lock (0: any, 1: the class of the host's
// car, n: class n - 2), against the car's class. The red team of a road rage has a lock of its own.
// Also false, once, for a guest when a lock has just been lifted: that sends the guest to the choice of a car.
bool CB3OnlineLobbyPage::CheckCarClassLimit(CgsID id, bool redTeam)
{
    if (id == 0)
        return false;
    int vclass = GetCarClass(id);
    SLobbyGameInfo info;
    g_netSession.m_lobby.GetGameInfo(&info);
    bool owner = g_netSession.IsGameOwner();
    int mode = info.m_mode;
    unsigned char redLimit = info.m_redTeamSeriesLock;
    unsigned char limit = info.m_seriesLock;
    if (!owner && ((limit == 0 && m_seriesLock != 0) ||
                   (redLimit == 0 && m_redTeamSeriesLock != 0 && mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE &&
                    g_localPlayerKey.m_onRedTeam))) {
        m_seriesLock = limit;
        m_redTeamSeriesLock = redLimit;
        return false;
    }
    unsigned lock = limit;
    m_seriesLock = limit;
    m_redTeamSeriesLock = redLimit;
    if (mode == CB3OnlineGameOptionsPage::MODE_RACE || mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
        if (vclass > 5)                 // the heavy vehicles are for the crash modes only
            return false;
        if (mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE && redTeam)
            lock = redLimit;
    }
    if (lock == 0)
        return true;
    if (lock == 1) {
        if (!g_netSession.IsGameOwner()) {
            CNetPlayer *host = g_netSession.FindPlayer(g_netSession.GetHostId());
            if (host != 0 && OnlinePlayerVehicle(host) != 0)
            {
                if (vclass == GetCarClass(OnlinePlayerVehicle(host)))
                    return true;
                return false;
            }
        }
        return true;
    }
    if (vclass == (int)(lock - 2))
        return true;
    return false;
}

// .rdata text-id tables of the lobby game-options text (0xA3D80).
extern const int g_fe_modeTextIds[];        // 0x00393A8C (mode 0..4)
extern const int g_fe_limitTextIds[];       // 0x00393AA0 (vehicle limit: 0 any, 1 host's class (class + 2), n class n - 2)
extern const int g_trackTextIds[];         // 0x0039ED70 (.rdata: 36 text ids)

// GetHostId (0x29B20) as the game inlines it here.
static __forceinline int InlineHostId()
{
    if (g_onlineStage)
        return g_netSession.m_hostPlayerId;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    return lobby->GetHostPlayerId();
}

static __forceinline CgsID InfoId(unsigned lo, unsigned hi)
{
    union { CgsID id; unsigned part[2]; } u;
    u.part[0] = lo;
    u.part[1] = hi;
    return u.id;
}

// Appends `text` to the 0x100-character info line. The calls that go through this helper must keep it.
static __forceinline UTF16 *AppendText(UTF16 *p, const UTF16 *text)
{
    return WStrNCat(p, 0x100, text);
}

// Appends the vehicle limit's line. The empty string and the text pointer must be one 0x40-byte record: it shares its
// stack slot with the caller's SLobbyGameInfo, which has the same size.
static __forceinline void AppendLimitText(UTF16 *p, int limit)
{
    struct { UTF16 empty[0x1E]; const UTF16 *text; } s;
    UTF16 buf[0x80];
    const UTF16 *const *strings = g_textBank->strings;
    const UTF16 *format = strings[TEXT_CLASS_SERIES_LOCK];
    s.empty[0] = 0;
    s.text = strings[g_fe_limitTextIds[limit]];
    WStrFormat(buf, format, s.text ? s.text : s.empty, 0, 0, 0);
    WStrNCat(p, 0x100, buf);
}

// FUNCTION: 0x000a3d80 ?BuildGameOptionsText@CB3OnlineLobbyPage@@
// Builds the one-line description of the joined game in the text buffer at +0x1384 (own team, mode, track or crash event, laps
// or rounds, series lock) and shows it in the help bar.
void CB3OnlineLobbyPage::BuildGameOptionsText()
{
    CONV_STACK_THIS();
    UTF16 space[4] = { 0x20, 0 };
    UTF16 *p;
    int limit;
    int mode;
    {   // the lobby record's slot is reused by AppendLimitText's buffers
        SLobbyGameInfo info;
        g_netSession.m_lobby.GetGameInfo(&info);
        *m_optionsText = 0;
        mode = info.m_mode;
        // The own team in a road rage, and the mode.
        if (mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
            if (g_localPlayerKey.m_onRedTeam)
                p = AppendText(m_optionsText, g_textBank->strings[TEXT_YOU_ARE_ON_RED]);
            else
                p = AppendText(m_optionsText, g_textBank->strings[TEXT_YOU_ARE_ON_BLUE]);
            WStrNCat(p, 0x100, g_textBank->strings[TEXT_DASH]);
        }
        p = AppendText(m_optionsText, g_textBank->strings[g_fe_modeTextIds[mode]]);
        p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_DASH]);
        // The track or the crash event.
        if (mode == CB3OnlineGameOptionsPage::MODE_RACE || mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
            int index = FindTrackIndex(InfoId(info.m_trackLo, info.m_trackHi));
            int id;
            if (index > -1)
                id = g_trackTextIds[index];
            else
                id = TEXT_UNKNOWN_TRACK;
            p = WStrNCat(p, 0x100, g_textBank->strings[id]);
        } else {
            int id = FindCrashEventIndex(InfoId(info.m_eventLo, info.m_eventHi));
            if (id >= 0)
                id += TEXT_CRASH_EVENT_NAME;
            else
                id = TEXT_LOBBY_INVALID_GAME_ID;
            p = WStrNCat(p, 0x100, g_textBank->strings[id]);
        }
        p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_DASH]);
        bool trackEnabled = g_game.trackList.IsFlagged(InfoId(info.m_trackLo, info.m_trackHi));
        // The laps or rounds.
        if ((!trackEnabled || (mode != CB3OnlineGameOptionsPage::MODE_RACE && mode != CB3OnlineGameOptionsPage::MODE_ROAD_RAGE)) &&
            mode != CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH) {
            unsigned char count = info.m_numLaps;
            int laps = count;
            UTF16 *out = p;
            if (laps < 0) {
                UTF16 sign = g_minusSign;
                laps = -laps;
                *out++ = sign;
            }
            p = IntToWStr(out, laps, 1, 0);
            p = WStrNCat(p, 0x100, space);
            if (mode == CB3OnlineGameOptionsPage::MODE_RACE || mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
                if (count == 1)
                    p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_LAP_SINGULAR]);
                else
                    p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_LAP_PLURAL]);
            } else {
                if (count == 1)
                    p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_ROUND_SINGULAR]);
                else
                    p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_ROUND_PLURAL]);
            }
            p = WStrNCat(p, 0x100, g_textBank->strings[TEXT_DASH]);
        }
        if (mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE && g_localPlayerKey.m_onRedTeam)
            limit = (unsigned char)info.m_redTeamSeriesLock;
        else
            limit = (unsigned char)info.m_seriesLock;
    }
    // The cars allowed; with a lock on the owner's car, the class of that car.
    if (limit == 1) {
        CgsID vehicle;
        if (g_netSession.IsGameOwner()) {
            vehicle = *(CgsID *)&g_netSession.m_localPlayer.vehicleIdLow;
        } else if (InlineHostId() < 0) {
            vehicle = *(CgsID *)&g_netSession.m_localPlayer.vehicleIdLow;
        } else {
            CNetPlayer *host = g_netSession.FindPlayer(InlineHostId());
            vehicle = OnlinePlayerVehicle(host);
        }
        int vclass = vehicle != 0 ? GetCarClass(vehicle) : 0;
        AppendLimitText(p, vclass + 2);
    } else if (limit > 0) {
        AppendLimitText(p, limit);
    } else {
        WStrNCat(p, 0x100, g_textBank->strings[g_fe_limitTextIds[limit]]);
    }
    g_widgetMgr.m_helpBar.SetText(m_optionsText, false, false, krPopupTop);
}

// FUNCTION: 0x000a41b0 ?OnlineConfirmPressed@@
// The confirm button of the lobby: only A for the game's owner, whose START button starts the game, A or START for the others.
bool OnlineConfirmPressed()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        return g_game.input.MenuSelect(0);
    return g_game.input.MenuAccept(0);
}

// FUNCTION: 0x000a4220 ?OnlineArrowsDraw@@YAXPBUCVec2@@0HPBUSOnlineTint@@@Z
// Draw callback (cdecl) of the signal column's heading: two 9x11 icons (UV rectangles 2 and 3 of the icon sheet) just
// left and right of the cell centre, each laid out by SetImage and passed through the cell's placement
// (position, scale and a colour multiplied in, clamped to 1) to the sprite's draw callback.
// The blocks and the order of the stores must stay: they decide the stack slots.
void OnlineArrowsDraw(const CVec2 *origin, const CVec2 *extent, int unused, const SOnlineTint *tint)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    CFeSprite spr;
    SFeIconRect out;
    {
        CVec2 at;                   // one position for both arrows; its block ends in front of the second placement
        at = *origin + *extent * 0.5f;
        at.x -= 9.0f;
        at.x -= 1.0f;
        {
            SOnlineIconCtx ic;
            ic.size = CVec2(krSignalArrowWidth, krSignalArrowHeight);
            ic.uv0 = g_iconRects[2].uv0;
            ic.colour.v = g_frontEndShared.colour.v;
            ic.uv1 = g_iconRects[2].uv1;
            ic.texture = g_lobbyIconsTexture;
            ic.pivot = CVec2(0.0f, 0.5f);
            spr.SetImage(&at, &ic.pivot, &ic.size, &ic.colour, ic.texture, &ic.uv0, &ic.uv1, 0);
        }
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        CVec2 scaled;
        // ONLY-MATCHING: the volatile read makes the game's load order.
        scaled = CVec2(*(MATCH_VOLATILE float *)&out.pos.x * tint->size.x, tint->size.y * out.pos.y);
        out.pos = tint->pos + scaled;
        out.size = out.size * tint->size;
        out.colour = Vec4Min(out.colour * tint->colour, one);
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, spr.context);
        {
            at = *origin + *extent * 0.5f;
            at.x += 10.0f;
            SOnlineIconCtx ic;
            ic.size = CVec2(krSignalArrowWidth, krSignalArrowHeight);
            ic.uv0 = g_iconRects[3].uv0;
            ic.colour.v = g_frontEndShared.colour.v;
            ic.uv1 = g_iconRects[3].uv1;
            ic.texture = g_lobbyIconsTexture;
            ic.pivot = CVec2(1.0f, 0.5f);
            spr.SetImage(&at, &ic.pivot, &ic.size, &ic.colour, ic.texture, &ic.uv0, &ic.uv1, 0);
        }
    }
    {
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        CVec2 scaled;
        scaled = tint->size * out.pos;
        out.pos = scaled + tint->pos;
        out.size = out.size * tint->size;
        out.colour = Vec4Min(out.colour * tint->colour, one);
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, spr.context);
    }
}

// FUNCTION: 0x000a4790 ?OnlineIconSize@@
// Size callback (cdecl) of the signal column's heading: the size of two icons side by side with two pixels between them.
void OnlineIconSize(CVec2 *out, int unused, SOnlineIconCtx *ctx)
{
    CFeSprite spr;
    CVec2 origin(0.0f, 0.0f);
    spr.SetImage(&origin, &ctx->pivot, &ctx->size, &ctx->colour, ctx->texture, &ctx->uv0,
                 &ctx->uv1, 0);
    *out = spr.size;
    float w = out->x * 2.0f;            // must stay two steps: as one the compiler makes it (x + 1) * 2
    out->x = w + 2.0f;
}

// FUNCTION: 0x000a4800 ?OnlineAverageRank@@
// The mean rank of the session's players (an empty slot is the local player).
unsigned OnlineAverageRank()
{
    unsigned total = 0;
    int rank;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i] == 0) {
            rank = LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self')->m_rank;
        } else if (!g_netSession.m_lobby.GetPlayerRank(g_netSession.m_players[i]->LobbyName(), &rank)) {
            rank = 0;
        }
        total += rank;
    }
    return total / g_netSession.m_numPlayers;
}

// FUNCTION: 0x000a4880 ?AddEntry@CB3OnlineLobbyPage@@
// Appends a pop-up entry labelled with text `text`.
void CB3OnlineLobbyPage::AddEntry(int text, int id, bool disabled)
{
    CMenuItem *item = &m_items[m_count];
    item->text = g_textBank->strings[text];
    item->disabled = disabled;
    item->isNew = false;
    m_ids[m_count] = id;
    m_count++;
}

// FUNCTION: 0x000a48d0 ?FindEntry@CB3OnlineLobbyPage@@
// The index of the pop-up entry with `id`, or -1.
int CB3OnlineLobbyPage::FindEntry(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_ids[i] == id)
            return i;
    }
    return -1;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
extern const int g_fe_modeTextIds[5] = { TEXT_MODE_SINGLE_RACE, TEXT_MODE_ROAD_RAGE, TEXT_MODE_TEAM_CRUSH, TEXT_MODE_DOUBLE_IMPACT, TEXT_MODE_PARTY_CRASH }; // 0x00393A8C
extern const int g_fe_limitTextIds[11] = { TEXT_NO_SERIES_LOCK, TEXT_SERIES_SAME_AS_HOST, TEXT_COMPACT, TEXT_MUSCLE, TEXT_COUPE, TEXT_SPORT, TEXT_SUPER, TEXT_RACE_SPECIAL, TEXT_HEAVYWEIGHT, TEXT_SUPER_HEAVYWEIGHT, TEXT_HEAVYWEIGHT_SPECIAL }; // 0x00393AA0
int g_extraLobbyPlayers = 0;                                     // 0x004A1D4C
CVec2 g_lobbyListPivot(0.0f, 0.0f);                           // 0x004A2FD0 (must be set by the constructor)
CVec2 g_lobbyPopupPivot(0.0f, 0.0f);                           // 0x004A2FD8
// ==== end of data ====
