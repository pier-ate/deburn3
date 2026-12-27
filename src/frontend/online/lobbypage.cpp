// The online lobby screen (CB3OnlineLobbyPage): the players of the joined game with ping, car and voice state, the
// pop-up menus for the game and for one player, and the start of the race.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krReadyIconWidth   = 21.0f;
const float krReadyIconHeight  = 11.0f;
const float krHintArrowWidth   = 9.0f;
const float krHintArrowHeight  = 11.0f;
const float krVoiceIconWidth   = 21.0f;
const float krVoiceIconHeight  = 14.0f;
const float krMuteIconWidth    = 10.0f;
const float krMuteIconHeight   = 14.0f;
const float krSignalIconWidth  = 13.0f;
const float krSignalIconHeight = 13.0f;
const float krBarIconWidth     = 3.0f;
const float krBarIconHeight    = 12.0f;
const float krTitleIconWidth   = 14.0f;
const float krTitleIconHeight  = 14.0f;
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
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"             // g_timeStep
#include "frontend/loadscreen.h"        // FeStartScreenForward
#include "core/textbank.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/friendslist.h"               // LobbyPromptCb0
#include "frontend/online/messagereply.h"              // OnlineShowPrompt
#include "frontend/online/boardinput.h"                // RawAt, g_feFade.m_strings.m_next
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
const float krColumnTextHeight    = 24.0f;
const float krHintPadding         = 2.0f;
const float krHintFrames          = 60.0f;
const float krHintTextWidth       = 500.0f;
const float krValueBoxWidth       = 42.0f;
const float krValueBoxHeight      = 21.0f;
const float krValueBoxSpacing     = 28.0f;
const float krValueBoxBorder      = 2.0f;

const float krActionsXInPixels = krMenuPageCentreX;                     // 0x0056EBB8 320
const CVec2 kListAnchor(48.0f, 192.0f);                                 // 0x00405480
const CVec2 kListSize(544.0f, 176.0f);                                  // 0x00405488
const CVec2 kOptionScrollAnchor(kListAnchor.x + kListSize.x + 8.0f, kListAnchor.y); // 0x0056EB68 600 192
const float krScrollBoxHeight = kListSize.y;                            // 0x0056EB54 176
const float krMenuY = krTilePixels * 17.5f;                             // 0x0056EB20 280
const float krSmallPopupMiddleY = krTilePixels * 17.0f;                 // 0x0056EB48 272
const float krHostPixelWidthPixels = krTilePixels + 2.0f;               // 0x0056EBDC 18
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405490
const CVec2 kHintPosition(krMenuPageCentreX, 176.0f);                   // 0x00405498 320
const CVec2 kHintPivot(0.5f, 0.5f);                                     // 0x004054A0
// Row colours of the players whose flag +0x32 is set (in mode 1, probably the second team): plain, selected, may not race.
// Must stay at this place in the file.
extern CVec4F g_feRowColours[3];
CVec4F g_feRowColours[3] = {                                            // 0x004054B0
    CVec4F(0.76862746f, 0.24705882f, 0.30588236f, 1.0f), CVec4F(0.8235294f, 0.43137255f, 0.47058824f, 1.0f),
    CVec4F(0.5019608f, 0.14509805f, 0.18039216f, 1.0f),
};
const CVec2 kPopupAnchor(48.0f, 192.0f);                                // 0x004054E0
const CVec2 kPopupSize(544.0f, 176.0f);                                 // 0x004054E8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants258(float r) { return r * krMuteIconWidth + r * krMuteIconHeight + r * krSignalIconWidth + r * krSignalIconHeight + r * krHintWidth + r * krColumnGap + r * krHintPadding + r * krHintFrames + r * krHintTextWidth + r * krValueBoxSpacing + r * krValueBoxBorder; }
#include "cg1/wstring.h"
#include "gamemodes/modec.h"
#include "frontend/felist.h"
#include "net/fesprites.h"
#include "cg1/unicode.h"
#include "core/maths.h"
#include <math.h>
#include <stdio.h>
#include "vehicle/collisionhull.h"      // Vec4Min (inline-asm componentwise min)
#include "frontend/scrollbar.h"         // CFeSprite, g_iconRects
#include "frontend/screenmgr.h"         // g_feFade
#include "hud/awardswidget.h"
#include "frontend/fetextures.h"        // g_lobbyIconsTexture
#include "cg1/fenode.h"                 // SFeIconRect

struct CFeStyledCell;
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
#include "core/vec2init.h"
extern CVec2 g_lobbyListPivot;               // 0x004A2FD0

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// Sets the lobby's name callback. Must be a helper: with the address taken in Open itself OnPlayerName 0x9F790 gets
// another stack frame.
static __forceinline void SetNameCallback(void *screen)
{
    g_netSession.m_lobby.m_chatCb[0] = (int)OnPlayerName;
    g_netSession.m_lobby.m_chatCb[1] = (int)screen;
}

// FUNCTION: 0x0009ea20 ?Open@CB3OnlineLobbyPage@@QAE_NH@Z
// Opens the lobby screen: allocates its text blocks, shows the widgets, registers the buddy callback,
// loads the game info and builds the rows, and shows the title (`arg` is the title as UTF-8).
bool CB3OnlineLobbyPage::Open(int arg)
{
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    RawAt<float>(this, 0xC) = 0.0f;
    unsigned short **slots = &RawAt<unsigned short *>(this, 0x135C);
    unsigned short *text;
    int left = 6;
    do {
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        slots[-6] = text;
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        slots[0] = text;
        slots++;
    } while (--left);
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    RawAt<unsigned short *>(this, 0x1374) = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 3;
    RawAt<unsigned short *>(this, 0x1378) = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    RawAt<unsigned short *>(this, 0x137C) = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    RawAt<unsigned short *>(this, 0x1380) = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 2;
    RawAt<unsigned short *>(this, 0x1384) = text;
    RawAt<char>(this, 0x13A5) = 0;
    RawAt<char>(this, 0x13A6) = 0;
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_helpBar.Prepare();
    LayoutScreen();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        g_widgetMgr.m_chatDisplay.Prepare(2);
    else
        g_widgetMgr.m_chatDisplay.Prepare(3);
    g_widgetMgr.m_onScreenKeyboard.Func_CD7F0();
    SetNameCallback(this);
    RawAt<short>(this, 0x1280) = 0;
    RawAt<short>(this, 0x1282) = 1;
    RawAt<short>(this, 4) = 0;
    RawAt<short>(this, 6) = 6;
    RawAt<char>(this, 0x13AC) = 1;
    OnlineLoadGameInfo();
    BuildGameOptionsText();
    RebuildList();
    RawAt<char>(this, 8) = 0;
    ShowRows();
    UpdateHints();
    Utf8ToUnicode((const char *)arg, RawAt<UTF16 *>(this, 0x137C), 0x20);
    g_widgetMgr.m_heading.SetText(0xE, RawAt<UTF16 *>(this, 0x137C));
    RawAt<float>(this, 0x139C) = -1.0f;
    bool isHost;
    if (!lobby->AmIInGame() && !g_onlineStage)
        isHost = false;
    else if (g_onlineMenus)
        isHost = lobby->IsGameOwner();
    else
        isHost = g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId;
    RawAt<char>(this, 0x13A7) = isHost;
    RawAt<int>(this, 0x1390) = 0;

    struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 out[0x40]; } s;
    CTextBank *bank = g_textBank;
    s.out[0] = 0;
    const UTF16 *fmt = bank->strings[0xEA0 / 4];
    s.empty[0] = 0;
    s.name = RawAt<UTF16 *>(this, 0x137C);
    WStrFormat(s.out, fmt, s.name ? s.name : s.empty, 0, 0, 0);
    g_widgetMgr.m_chatDisplay.AddNewMessage(s.out, "");
    player->m_72 = 0;
    return true;
}

// FUNCTION: 0x0009ed10 ?HandleError@CB3OnlineLobbyPage@@
// Shows the lobby error `code` (state 0x10): closes the screen's open widgets and the entry
// blocks, then raises the prompt (like password.cpp's ShowLobbyError).
void CB3OnlineLobbyPage::HandleError(int code)
{
    m_state = 0x10;
    if (code == -0x13)
        ShowRows();
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Func_F1DB0();
    FeReleaseBlockWidget(g_widgetMgr.m_tableSelect);
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.Raw<void *>(0x30));
        if (g_widgetMgr.m_text.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.Raw<void *>(0x34));
            g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_text.Raw<void *>(0x30) = 0;
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}
unsigned OnlineAveragePing();
void OnlineCheckLobbyReady();

// 0x102610 / 0x102730 (src/net/networkplayer.cpp).
void __fastcall SendPlayerList(int unused, CNetPlayer *p);
bool __stdcall AllPeersReady(CNetPlayer *p);
typedef void *(__fastcall *PFN_PlayerSlot2)(CNetPlayer *);

bool FewerThanHalfFlagged(void *ctx, int id);           // 0xFEEA0 (src/net/votecount.cpp; ctx ECX, id EDX)

// FeStartScreenForward (0x63A80) as the game inlines it into the lobby screen's update: the
// fade phase and timer restart, and the start cue played once.
static __forceinline void LobbyStartForward(int result, bool flag)
{
    float restart = g_feFadeDuration;
    g_feFade.m_result = result;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = restart;
    g_feFade.m_phase = 3;
    if (result < 3)
        g_feFade.m_pad = g_game.input.m_b38;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x0009ee60 ?Update@CB3OnlineLobbyPage@@UAEXXZ
// Per-frame update of the lobby screen (CB3OnlineLobbyPage): follows the lobby request status
// (join / create / error prompts), refreshes the rows, hints and NAT data, then runs the page
// handler for the current state (+0x13AC).
void CB3OnlineLobbyPage::Update()
{
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (g_feFade.m_phase != 5)
        return;
    // Both reads must be volatile: the game loads the time step before it compares the state. The timer update must stay
    // in both arms.
    float dt = *(MATCH_VOLATILE float *)&g_timeStep;
    if (*(MATCH_VOLATILE unsigned char *)&m_state == 0x10) {
        At<float>(0xC) += dt;
        if (g_widgetMgr.m_messageBox.Poll(0, !g_netSession.IsGameOwner()))
            return;
        g_sfx.PlaySelect();
        g_widgetMgr.m_messageBox.DoRelease();
        if (g_inLobbyGame) {
            ShowRows();
            return;
        }
        LobbyStartForward(0x1D, false);
        return;
    }
    At<float>(0xC) += dt;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    case 2:
        if (m_state == 0xC) {
            lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
            At<int>(0x1330) |= 1;
            lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            m_state = 0xD;
            FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
            At<int>(0x13A0) = 0x4E;
            return;
        } else if (m_state == 0xD) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            if (At<int>(0x13A0) == 0x4E) {
                ShowRows();
                return;
            }
            FeStartScreenForward(&g_feFade, At<int>(0x13A0), false);
            return;
        } else if (m_state == 0xE) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            if (At<char>(0x13A8)) {
                At<char>(0x13A8) = 0;
                lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
                m_state = 0xD;
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                At<int>(0x13A0) = 0x4E;
                return;
            }
            if (At<char>(0x13A9)) {
                m_state = 2;
                return;
            }
            ShowRows();
            return;
        } else if (!At<char>(8) && g_netSession.IsGameOwner() &&
                   ((unsigned char)(g_netSession.m_lobby.m_game->m_sysFlags >> 12) & 1) && m_state != 0x11) {
            lobby->UnlockGame();
            m_state = 0xC;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(0, g_textBank->strings[0x39D], 0xF, false);
        } else if (At<char>(8)) {
            At<char>(8) = 0;
            if (g_netSession.IsGameOwner()) {
                g_netSession.m_lobby.CreateGame((SLobbyCreateParams *)&At<SLobbyGameInfo>(0x12E0));
                m_state = 0xC;
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[0x39D], 0xF, false);
            }
        } else if (*((char *)&g_netSession + 0x9A56)) {
            *((char *)&g_netSession + 0x9A56) = 0;
            if (g_netSession.IsGameOwner()) {
                lobby->CLobbyClient::GetGameInfo(&At<SLobbyGameInfo>(0x12E0));
                int ping = OnlineAveragePing();
                if (ping != At<int>(0x12F0)) {
                    At<int>(0x12F0) = ping;
                    g_netSession.m_lobby.CreateGame((SLobbyCreateParams *)&At<SLobbyGameInfo>(0x12E0));
                    At<char>(0x13A9) = m_state == 2;
                    m_state = 0xE;
                    if (g_widgetMgr.m_messageBox.m_active)
                        g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(0, g_textBank->strings[0x39D], 0xF, false);
                }
            }
        } else if (At<char>(0x13A8)) {
            if (At<char>(9)) {
                At<char>(9) = 0;
                if (FewerThanHalfFlagged(&g_netSession, -1))
                    At<int>(0x1330) |= 2;
            }
            At<char>(0x13A8) = 0;
            lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
            m_state = 0xD;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
            At<int>(0x13A0) = 0x4E;
        }
        break;
    case 1: {
        int code = lobby->m_resultCount;
        lobby->m_failed = false;
        lobby->m_busy = false;
        lobby->m_aborted = true;
        HandleError(code);
        break;
    }
    }
    if (m_state != 0xA) {
        if (!g_widgetMgr.m_messageBox.m_active) {
            if (At<char>(0x13A7)) {
                if (!g_netSession.IsGameOwner()) {
                    At<char>(0x13A7) = 0;
                    goto showRows;
                }
            }
            if (!At<char>(0x13A7) && g_netSession.IsGameOwner()) {
                At<char>(0x13A7) = 1;
            showRows:
                ShowRows();
            }
        }
        if (m_state != 0xF && lobby->GetLobbyStatus() == 2 &&
            !CheckCarClassLimit(*(CgsID *)&g_onlineCarId, g_localPlayerKey.m_32)) {
            m_state = 0xF;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[0x3A0], 0, false);
            lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
            At<int>(0x1330) &= ~1;
            lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
        }
        BuildGameOptionsText();
        RebuildList();
        UpdateVoIP();
        UpdateHints();
        UpdateLatency();
        UpdateNATData();
        if (m_state != 0xB && m_state != 0xF && m_state != 0x11)
            UpdateLaunchGame();
    }
    switch (m_state) {
    case 0x11:
        if (!((unsigned char)(g_netSession.m_lobby.m_game->m_sysFlags >> 12) & 1))
            return;
        if (At<char>(0x13A5) && At<char>(0x13A4) && g_netSession.m_numPlayers > 1) {
            g_netSession.m_lobby.StartGame();
            m_state = 0xB;
            return;
        }
        m_state = 0xC;
        return;
    case 0xB:
        if (!At<char>(0x13A4))
            return;
        if (!*((char *)&g_netSession + 5))
            return;
        if (lobby->GetLobbyStatus() != 2)
            return;
        LobbyStartForward(1, false);
        g_sfx.PlayGameStart();
        return;
    case 0xA:
        switch (lobby->GetLobbyStatus()) {
        case 2:
            g_netSession.ClearAllPlayers();
            LobbyStartForward(0x1D, false);
            g_sfx.PlayGameShut();
            break;
        }
        return;
    case 9:
        UpdateConfirmLeave();
        return;
    case 0xF:
        OnlineCheckLobbyReady();
        return;
    case 0:
        UpdateNormalPageMode();
        return;
    case 1:
        UpdateSelectPlayerPageMode();
        return;
    case 3:
        UpdateBuddyDetailsPageMode();
        return;
    case 4:
        ConfirmPrompt();
        return;
    case 5:
        UpdateKeyboard();
        if (player->m_back != 0)
            ClosePopup();
        return;
    case 6:
        PollPrompt();
        return;
    case 7:
        UpdateBuddyBanningMode();
        return;
    case 8:
        PollKickPrompt();
        return;
    case 2:
        UpdateKeyboard();
        return;
    }
}

// FUNCTION: 0x0009f790 ?OnPlayerName@@
// Lobby callback: shows a player's name in the detail box.
bool OnPlayerName(const char *tag, const char *name)
{
    UTF16 text[0x80];
    Utf8ToUnicode(name, text, 0x80);
    g_widgetMgr.m_chatDisplay.AddNewMessage(text, tag);
    return true;
}
bool OnlineConfirmPressed();

// The button flags of a player's input record that the lobby menu reads (shorts; placeholders).
struct COnlineButtons
{
    char  m_pad00[0x10];
    short m_left;                         // +0x10
    char  m_pad12[0x1C - 0x12];
    short m_right;                         // +0x1C
    char  m_pad1E[0x28 - 0x1E];
    short m_up;                         // +0x28
    char  m_pad2A[0x34 - 0x2A];
    short m_down;                         // +0x34
    char  m_pad36[0x58 - 0x36];
    short m_back;                         // +0x58
    char  m_pad5A[0xA0 - 0x5A];
    short m_A0;                         // +0xA0
    char  m_padA2[0xAC - 0xA2];
    short m_AC;                         // +0xAC
};

// FUNCTION: 0x0009f7d0
// The on-screen keyboard's buttons (typing a chat line or a message): back, the four directions, select, page changes,
// then any pad's page-4 button. Must stay one if / else-if chain without returns: the compiler merges its equal ends.
void CB3OnlineLobbyPage::UpdateKeyboard()
{
    COnlineButtons *in = (COnlineButtons *)&g_onlinePlayers[g_onlineActivePlayer];
    if (in->m_back) {
        g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
        if (m_state == 2) {
            g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
            ShowRows();
        } else if (m_state == 5) {
            m_state = 3;
            g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        }
    } else if (in->m_left) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_right) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_up) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (in->m_down) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (OnlineConfirmPressed()) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
        w.PressKey(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (in->m_A0) {
        g_widgetMgr.m_onScreenKeyboard.SelectShift();
        g_sfx.PlayKbSelect();
    } else if (in->m_AC) {
        g_widgetMgr.m_onScreenKeyboard.SelectCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[15].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_onScreenKeyboard.SelectAccents();
                return;
            }
        }
    }
}

// FUNCTION: 0x0009f9c0 ?PollPrompt@CB3OnlineLobbyPage@@
// Polls the prompt: once it is answered "yes" (0) runs the chosen pop-up entry.
void CB3OnlineLobbyPage::PollPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowPlayerMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x0009fa30 ?OnPlayerListEvent@@
// Lobby callback (the library calls it cdecl): a player's row changes.
bool OnPlayerListEvent(int id, char valid, CB3OnlineLobbyPage *screen)
{
    if (valid)
        screen->SetRowCallbacks(g_netSession.FindPlayerSlot(id));
    return true;
}

// FUNCTION: 0x0009fa60 ?UpdateVoIP@CB3OnlineLobbyPage@@
// Per-frame voice chat upkeep: routes the voice to the TV speakers while no headset is plugged
// in (and back when one is), reports the talkers, cycles the voice mode on request and posts every
// player's voice state about once a second.
void CB3OnlineLobbyPage::UpdateVoIP()
{
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    bool posted = false;
    if (!g_netComms.HasHeadset()) {
        if (g_netComms.m_voiceMode == 0 && g_netComms.m_voip != 0) {
            VoipControl(g_netComms.m_voip, VOIP_CTRL_SPKR, 1);
            g_netComms.m_voiceMode = VOICE_SPEAKERS;
        }
    } else if (g_netComms.m_voiceMode != 0 && g_netComms.m_voiceModeWanted == 0 &&
               g_netComms.m_voip != 0) {
        if (g_netComms.m_voiceMode == VOICE_OFF) {
            VoipSpeaker(g_netComms.m_voip, (unsigned)-1);
            VoipMicrophone(g_netComms.m_voip, (unsigned)-1);
        }
        VoipControl(g_netComms.m_voip, VOIP_CTRL_SPKR, 0);
        g_netComms.m_voiceMode = VOICE_HEADSET;
    }
    g_netComms.ForEachTalker((CNetComms::TalkerCb)OnPlayerListEvent, this);
    if (input->m_72 != 0) {
        g_netComms.CycleVoiceMode();
        input->m_72 = 0;
    }
    int count = g_netSession.m_numPlayers;
    for (int i = 0; i < count; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player != 0) {
            unsigned char &flags = PlayerAt<unsigned char>(player, 0xC6C);
            if (flags & 1) {
                unsigned char voice = PlayerAt<unsigned char>(player, 0xC7C);
                flags &= 0xFE;
                PlayerAt<unsigned char>(player, 0x4E8) = voice;
            }
            if (PlayerAt<char>(player, 0x4B0) != 0 && g_timeNow - At<float>(0x139C) >= krRefreshDelay) {
                unsigned char state = 0;
                bool post = true;
                switch (g_netComms.GetVoiceIcon()) {
                case 0:
                case 1:
                case 3:
                    state = 0;
                    break;
                case 4:
                    state = 4;
                    break;
                case 2:
                    state = 1;
                    break;
                case 5:
                    state = 2;
                    break;
                default:
                    post = false;
                    break;
                }
                if (post)
                    PlayerAt<CNetMsgVoiceState>(player, 0xC58).Post(state);
                // Must be a volatile store: it keeps `posted` in memory, as in the game.
                *(MATCH_VOLATILE bool *)&posted = true;
            }
        }
    }
    if (posted)
        At<float>(0x139C) = g_timeNow;
}

// FUNCTION: 0x0009fc20 ?ShowRows@CB3OnlineLobbyPage@@QAEXXZ
// Back to the row list (state 1): closes the pop-up widgets and the heap block of the box widget, then
// measures the text "20" next to the row icon to get the width of that column, and shows the list and its scroll bar.
// The block around the measuring and the volatile read of sz.x must stay: they decide which locals share a stack slot.
void CB3OnlineLobbyPage::ShowRows()
{
    m_state = 1;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *mem = g_widgetMgr.m_tableSelect.Raw<void *>(0x14);
        g_widgetMgr.m_tableSelect.m_active = false;
        if (mem) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, mem);
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    g_widgetMgr.m_table.PrepareSplitBackground(&kListAnchor, &g_lobbyListPivot, &kListSize, &At<char>(0x60));
    char text[4];
    _snprintf(text, 3, "%d", (int)ceil(20.0));
    Utf8ToUnicode(text, m_title, 3);
    float w, h, iconHeight;
    {
        int unused = *(int *)((char *)g_widgetMgr.m_table.m_text + 0x38);
        CFeStyledCell *cell = &At<CFeStyledCell>(0xE90);
        const SOnlineIconCtx *ctx = (SOnlineIconCtx *)((char *)cell + 0x50);
        CVec2 sz(0.0f, 0.0f);           // the origin first, then the icon's size
        CFeSprite spr;
        spr.SetImage(&sz, &ctx->pivot, &ctx->size, &ctx->colour, ctx->texture, &ctx->uv0, &ctx->uv1, 0);
        sz = spr.size;
        CVec2 out;
        FeDrawCellText(&out, unused, cell);
        h = out.y;
        w = *(MATCH_VOLATILE float *)&sz.x + out.x + 3.0f;
        iconHeight = sz.y;
    }
    h = MaxF(iconHeight, h);
    w = MaxF(w, 21.0f);
    At<float>(0xFC) = w;
    g_widgetMgr.m_table.FitToText();
    g_widgetMgr.m_scrollBar.Init(&kOptionScrollAnchor, &kScrollBarPivot, &At<CFeListPos>(0x1280), krScrollBoxHeight);
}

// The pivot of the pop-up's panel.
extern CVec2 g_lobbyPopupPivot;                              // 0x004A2FD8 (0, 0)

// FUNCTION: 0x0009fe30 ?ShowLobbyMenu@CB3OnlineLobbyPage@@
// Builds the pop-up menu of the lobby (state 0): closes the front end's other widgets, then lists the entries
// that apply to the joined game (the host-only ones first) and shows them in the pop-up menu.
void CB3OnlineLobbyPage::ShowLobbyMenu()
{
    m_state = 0;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Func_F1DB0();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *sprite = g_widgetMgr.m_tableSelect.Raw<void *>(0x14);
        g_widgetMgr.m_tableSelect.m_active = false;
        if (sprite) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, sprite);
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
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
        item->text = g_textBank->strings[0x3A5];
        item->enabled = false;
        item->highlight = false;
        m_ids[m_count] = 0;
        m_count++;
    }
    item = &m_items[m_count];
    item->text = g_textBank->strings[0x39C];
    item->enabled = false;
    item->highlight = false;
    m_ids[m_count] = 1;
    m_count++;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby)) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[0x39B];
        item->enabled = false;
        item->highlight = false;
        m_ids[m_count] = 2;
        m_count++;
    }
    if (info.m_mode == 1) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[0x147];
        item->enabled = false;
        item->highlight = false;
        m_ids[m_count] = 3;
        m_count++;
    }
    item = &m_items[m_count];
    item->text = g_textBank->strings[0x14];
    item->enabled = false;
    item->highlight = false;
    m_ids[m_count] = 4;
    m_count++;
    if (g_buddyClient.m_connected) {
        item = &m_items[m_count];
        item->text = g_textBank->strings[0x99];
        item->enabled = false;
        item->highlight = false;
        m_ids[m_count] = 5;
        m_count++;
    }
    item = &m_items[m_count];
    item->text = g_textBank->strings[0x3A6];
    item->enabled = false;
    item->highlight = false;
    m_ids[m_count] = 6;
    m_count++;

    CFeListPos &list = At<CFeListPos>(0x1284);
    list.count = m_count;
    list.pos = 0;
    if (m_count == 7)
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krSmallMenuTextHeight, krSmallMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    else
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krMenuTextHeight, krMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    CFeSpriteSetup *panel = g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60);
    int layer = g_widgetMgr.m_vSelect.m_layer;
    if (!panel) {
        panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(g_widgetMgr.m_vSelect.Raw<int>(0xA8), layer);
        g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60) = panel;
    }
    panel->SetupPanelEx(&kPopupAnchor, &g_lobbyPopupPivot, &kPopupSize, 0x1F, 0);
}

// AddEntry as ShowPlayerMenu inlines it.
static __forceinline void OnlineAddItem(CB3OnlineLobbyPage *page, int text, int id, bool enabled)
{
    CMenuItem *item = &page->m_items[page->m_count];
    item->text = g_textBank->strings[text];
    item->enabled = enabled;
    item->highlight = false;
    page->m_ids[page->m_count] = id;
    page->m_count++;
}

// The same with the opposite flag: `enabled` is set when `off` is 0. The parameter must be a `char`: it keeps the
// compare although the caller has just tested the byte.
static __forceinline void OnlineAddItemOff(CB3OnlineLobbyPage *page, int text, int id, char off)
{
    CMenuItem *item = &page->m_items[page->m_count];
    item->text = g_textBank->strings[text];
    item->enabled = off == 0;
    item->highlight = false;
    page->m_ids[page->m_count] = id;
    page->m_count++;
}

// FUNCTION: 0x000a01f0 ?ShowPlayerMenu@CB3OnlineLobbyPage@@
// Builds the pop-up for the chosen player (state 3): closes the front end's other widgets, queries the
// buddy roster for the player's name, lists the entries that apply (add buddy, ...) and shows them.
void CB3OnlineLobbyPage::ShowPlayerMenu()
{
    m_state = 3;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Func_F1DB0();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *sprite = g_widgetMgr.m_tableSelect.Raw<void *>(0x14);
        g_widgetMgr.m_tableSelect.m_active = false;
        if (sprite) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, sprite);
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_onScreenKeyboard.Show(false, 1);

    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, &At<char>(0x50));
    bool pending;
    if (!entry)
        pending = false;
    else
        pending = BuddyRosterIsFriend(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, &At<char>(0x50));
    bool flagged;
    if (!entry)
        flagged = false;
    else
        flagged = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, &At<char>(0x50));
    bool invited;
    if (!entry)
        invited = false;
    else
        invited = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, &At<char>(0x50));
    bool blocked;
    if (!entry)
        blocked = false;
    else
        blocked = BuddyRosterIsAsked(entry) == 1;

    m_count = 0;
    CNetPlayer *player = g_netSession.m_players[At<unsigned short>(4) + m_top];
    if (!player) {
        CMenuItem *item = &m_items[m_count];
        item->text = g_textBank->strings[0x4F];
        item->enabled = false;
        item->highlight = false;
        m_ids[m_count] = 9;
        m_count++;
    } else {
        if (!invited && !blocked && !pending && g_buddyClient.m_connected)
            AddEntry(0x4E, 7, false);
        if (g_buddyClient.m_connected)
            OnlineAddItemOff(this, 0x1C, 8, g_buddyClient.m_connected);
        OnlineAddItem(this, 0x4F, 9, false);
        if (!flagged && g_buddyClient.m_connected)
            AddEntry(0x1F, 0xA, false);
        OnlineAddItem(this, 0x42B, 0xB, false);
        if (g_netSession.IsGameOwner()) {
            CMenuItem *item = &m_items[m_count];
            item->text = g_textBank->strings[0x398];
            item->enabled = false;
            item->highlight = false;
            m_ids[m_count] = 0xC;
            m_count++;
        }
    }
    CFeListPos &list = At<CFeListPos>(0x1284);
    unsigned char count;
    count = m_count;
    list.pos = 0;
    list.count = count;
    if (m_count == 7)
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krSmallMenuTextHeight, krSmallMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    else
        g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krMenuY, krMenuTextHeight, krMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    CFeSpriteSetup *panel = g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60);
    int layer = g_widgetMgr.m_vSelect.m_layer;
    if (!panel) {
        panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(g_widgetMgr.m_vSelect.Raw<int>(0xA8), layer);
        g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60) = panel;
    }
    panel->SetupPanelEx(&kPopupAnchor, &g_lobbyPopupPivot, &kPopupSize, 0x1F, 0);
}

// Reports the player (its vtable slot 2: the lobby id) to the lobby with reason 3.
static __forceinline void NatReportPlayer(CNetPlayer *p)
{
    g_netSession.m_lobby.KickPlayer(((PFN_PlayerSlot2)((void **)p->vtable)[2])(p), 3);
}

// FUNCTION: 0x000a05b0 ?UpdateNATData@CB3OnlineLobbyPage@@
// Per-frame NAT check of the lobby: sends every player the player list, notes (+0x13A4) whether
// all are ready, and when this machine is the host and not everyone is, looks for pairs of players whose link has
// state 4 (probably: failed) and reports the later one to the lobby. An empty slot is the local player. The tables
// are eight player ids (+0x500, m_blockA +0x580) and eight link states (+0x520, m_blockB +0x5A0).
void CB3OnlineLobbyPage::UpdateNATData()
{
    CONV_STACK_THIS();
    At<char>(0x13A4) = 1;
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p)
            SendPlayerList(0, p);
    }
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && p->m_lookupState != 3) {
            At<char>(0x13A4) = 0;
            break;
        }
    }
    if (At<char>(0x13A4)) {
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !AllPeersReady(p))
                At<char>(0x13A4) = 0;
        }
    }
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (!lobby->AmIInGame() && !g_onlineStage)
        return;
    if (!IsSessionHost(lobby))
        return;
    if (At<char>(0x13A4))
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
                    if ((PlayerAt<int[8]>(a, 0x500)[k] == a->id && PlayerAt<int[8]>(a, 0x520)[k] == 4) ||
                        (a->m_blockA[k] == g_netSession.m_localPlayerId && a->m_blockB[k] == 4)) {
                        k = -1;
                        break;
                    }
                }
            } else {
                for (k = 0; k < 8; k++) {
                    if ((a->m_blockA[k] == b->id && a->m_blockB[k] == 4) ||
                        (b->m_blockA[k] == a->id && b->m_blockB[k] == 4)) {
                        k = -1;
                        break;
                    }
                }
            }
            if (k == -1) {
                if (b == 0)
                    NatReportPlayer(a);
                else if (i > j)
                    NatReportPlayer(a);
                else
                    NatReportPlayer(b);
                break;
            }
        }
    }
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a07f0 ?UpdateNormalPageMode@CB3OnlineLobbyPage@@
// The lobby menu's input: up / down move the selection, accept runs the chosen entry (start the game, change
// the game's settings, swap sides, cycle the voice mode, ask whether to leave, ...).
void CB3OnlineLobbyPage::UpdateNormalPageMode()
{
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    CLobbyClient *lobby = &g_netSession.m_lobby;
    {
        SLobbyGameInfo info;
        lobby->CLobbyClient::GetGameInfo(&info);
    }
    CFeListPos &list = At<CFeListPos>(0x1284);
    if (input->m_up != 0) {
        unsigned short pos = list.pos;
        if (pos != 0) {
            list.pos = pos - 1;
            return;
        }
    }
    if (input->m_down != 0) {
        unsigned short pos = list.pos;
        if (pos + 1 < list.count) {
            list.pos = pos + 1;
            return;
        }
    }
    if (OnlineConfirmPressed()) {
        unsigned short pos = list.pos;
        if (!m_items[pos].enabled) {
            g_sfx.PlaySelect();
            switch (m_ids[pos]) {
            case 0:
                lobby->LockGame();
                m_state = 0x11;
                return;
            case 1:
                lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
                At<int>(0x1330) &= ~1;
                lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
                m_state = 0xD;
                FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                At<int>(0x13A0) = 0x1E;
                return;
            case 2:
                lobby->CLobbyClient::GetGameInfo(&At<SLobbyGameInfo>(0x12E0));
                lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
                At<int>(0x1330) &= ~1;
                lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
                m_state = 0xD;
                FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                At<int>(0x13A0) = 0x23;
                return;
            case 3: {
                lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
                unsigned flags;
                if (g_localPlayerKey.m_32)
                    flags = At<unsigned>(0x1330) & ~2u;
                else
                    flags = At<unsigned>(0x1330) | 2u;
                At<unsigned>(0x1330) = flags;
                lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
                m_state = 0xD;
                FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                At<int>(0x13A0) = 0x4E;
                return;
            }
            case 4:
                g_netComms.CycleVoiceMode();
                ShowRows();
                return;
            case 5:
            {
                SLobbyGameParams params;
                lobby->CLobbyClient::GetGameParams(&params);
                params.m_params[2] &= ~1;
                lobby->CLobbyClient::SetGameParams(&params);
            }
                m_state = 0xD;
                FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                At<int>(0x13A0) = 0x24;
                return;
            case 6:
                // "Leave the lobby?" with another text for the owner. One call per arm must stay.
                m_state = 9;
                if (g_netSession.IsGameOwner() == true)
                    FeSetPrompt(7, g_textBank->strings[0x64], 5, false);
                else
                    FeSetPrompt(7, g_textBank->strings[0x3A1], 5, false);
                return;
            default:
                return;
            }
        }
    }
    if (input->m_back != 0 && lobby->GetLobbyStatus() == 2)
        ShowRows();
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a0bf0 ?UpdateSelectPlayerPageMode@CB3OnlineLobbyPage@@
// The player list's input: the active player's up / down move the selection (scrolling the window
// at the ends), accept copies the chosen player's name and opens that player's pop-up, back asks whether to leave,
// and another button opens the lobby menu; then sets the scroll bar's position.
void CB3OnlineLobbyPage::UpdateSelectPlayerPageMode()
{
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    if (!g_widgetMgr.m_tableSelect.m_active) {
        CB3TableSelectComponent &w = g_widgetMgr.m_tableSelect;
        g_widgetMgr.m_tableSelect.m_active = true;
        w.Raw<bool>(0xB) = false;
        w.Raw<void *>(0xC) = &At<unsigned short>(4);
        w.Raw<int>(0x18) = -1;
        w.Raw<int>(0x1C) = 1;
        w.Raw<void *>(0x10) = g_widgetMgr.m_table.Raw<void *>(0xC);
    }
    int total = g_fe_4A1D4C + g_netSession.m_numPlayers;    // must be in this order
    if (input->m_up != 0) {
        unsigned short pos = At<unsigned short>(4);
        if (pos != 0) {
            At<unsigned short>(4) = pos - 1;
            if (!g_sfx.m_verticalStarted) {
                g_sfx.m_verticalStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
            }
            RebuildList();
        } else if (m_top > 0) {
            g_sfx.PlayVertical();
            m_top--;
            RebuildList();
        }
    }
    if (input->m_down != 0) {
        unsigned short pos = At<unsigned short>(4);
        if (pos + 1 < At<unsigned short>(6)) {
            At<unsigned short>(4) = pos + 1;
            if (!g_sfx.m_verticalStarted) {
                g_sfx.m_verticalStarted = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
            }
            RebuildList();
        } else if (m_top < total - ONLINE_VISIBLE_ROWS) {
            g_sfx.PlayVertical();
            m_top++;
            RebuildList();
        }
    } else if (OnlineConfirmPressed()) {
        CNetPlayer *player = g_netSession.m_players[At<unsigned short>(4) + m_top];
        g_sfx.PlaySelect();
        if (player)
            strncpy(&At<char>(0x50), &PlayerAt<char>(player, 0x4B8), 0x10);
        else
            strncpy(&At<char>(0x50), (const char *)&g_localPlayerKey, 0x10);
        ShowPlayerMenu();
    }
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (input->m_back != 0 && lobby->GetLobbyStatus() == 2) {
        m_state = 9;
        if (g_netSession.IsGameOwner() == true)
            FeSetPrompt(7, g_textBank->strings[0x64], 5, false);
        else
            FeSetPrompt(7, g_textBank->strings[0x3A1], 5, false);
    } else if (input->m_88 != 0) {
        ShowLobbyMenu();
    }
    unsigned short sel = At<unsigned short>(4);
    int top = m_top;
    int count = At<int>(0x1388);
    // The store of the count must come after the clamp.
    if (sel + top >= count)
        At<unsigned short>(0x1280) = (unsigned short)(count - 1);
    else
        // ONLY-MATCHING: the ternary has equal arms and leaves no instruction; it makes the sum use the original's register.
        At<unsigned short>(0x1280) = input ? (unsigned short)(sel + top) : (unsigned short)(sel + top);
    At<unsigned short>(0x1282) = (unsigned short)count;
}
bool OnlineConfirmPressed();

void PromptCallbackA(char flag, void *user);        // 0xADF10 (src/frontend/online/playerlist.cpp)

// FUNCTION: 0x000a0ea0 ?UpdateBuddyDetailsPageMode@CB3OnlineLobbyPage@@
// The input of one player's pop-up (the player's name is at +0x50): up / down move the selection,
// accept runs the entry (ask to be friends, write a message, mute, kick, ...). Without a name it goes back to the rows.
void CB3OnlineLobbyPage::UpdateBuddyDetailsPageMode()
{
    SLobbyGameParams params;
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    if (At<char>(0x50)) {
        CFeListPos &list = At<CFeListPos>(0x1284);
        if (input->m_up != 0) {
            unsigned short pos = list.pos;
            if (pos != 0) {
                list.pos = pos - 1;
                return;
            }
        }
        if (input->m_down != 0) {
            unsigned short pos = list.pos;
            if (pos + 1 < list.count) {
                list.pos = pos + 1;
                return;
            }
        }
        if (OnlineConfirmPressed()) {
            if (!m_items[list.pos].enabled) {
                g_sfx.PlaySelect();
                switch (m_ids[list.pos]) {
                case 7: {
                    m_state = 4;
                    int busy = g_buddyClient.AskFriend(&At<char>(0x50), (BuddyDoneT)PromptCallbackA, this);
                    if (busy == 0)
                        FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
                    else
                        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
                    return;
                }
                case 8:
                    m_state = 5;
                    g_widgetMgr.m_onScreenKeyboard.Show(true, 1);
                    g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(0x27E);
                    return;
                case 9:
                    g_netSession.m_lobby.GetGameParams(&params);
                    params.m_params[2] &= ~1;
                    g_netSession.m_lobby.SetGameParams(&params);
                    m_state = 0xD;
                    FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                    At<int>(0x13A0) = 0x2C;
                    return;
                case 10:
                    m_state = 7;
                    FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
                    break;
                case 12:
                    m_state = 8;
                    FeSetPrompt(7, g_textBank->strings[0x3A4], 5, false);
                    break;
                case 11:
                    g_netSession.m_lobby.GetGameParams(&params);
                    params.m_params[2] &= ~1;
                    g_netSession.m_lobby.SetGameParams(&params);
                    m_state = 0xD;
                    FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
                    At<int>(0x13A0) = 0x2A;
                    return;
                }
                return;
            }
        }
        if (input->m_back == 0)
            return;
    }
    ShowRows();
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a1220 ?ConfirmPrompt@CB3OnlineLobbyPage@@
// Confirm on a waiting prompt: dismisses it, rebuilds the rows and plays the confirm sound.
void CB3OnlineLobbyPage::ConfirmPrompt()
{
    if (FePromptState() == 2 && OnlineConfirmPressed()) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowRows();
        g_sfx.PlaySelect();
    }
}

// FUNCTION: 0x000a1250 ?UpdateBuddyBanningMode@CB3OnlineLobbyPage@@
// State 7 (the "mute this player?" prompt is up): yes (4) sends the mute request for the name at +0x50 and shows the
// waiting or the error prompt (the buddy callback shows the result); no (5) goes back to the player's pop-up; 0 (the
// result was confirmed) goes back to the rows.
void CB3OnlineLobbyPage::UpdateBuddyBanningMode()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, !OnlineIsController());
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_F0Done = (BuddyDoneT)LobbyPromptCb0;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, &At<char>(0x50), BuddyF0Callback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, &At<char>(0x50));
            if (entry)
                BuddyRosterSetMark(entry, error);
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(0, text, button1, button2, 0xF, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x4A];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
        }
    } else if (result == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        g_sfx.PlaySelect();
        ShowRows();
    } else if (result == 5) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = 3;
        g_sfx.PlayBack();
    }
}

// FUNCTION: 0x000a1450 ?PollKickPrompt@CB3OnlineLobbyPage@@
// State 8 (the "kick this player?" prompt is up): yes (4) reports the name at +0x50 to the lobby with reason 0 and goes
// back to the rows, no (5) goes back to the player's pop-up.
void CB3OnlineLobbyPage::PollKickPrompt()
{
    bool controller = OnlineIsController();
    int answer = g_widgetMgr.m_messageBox.Poll(0, !controller);
    if (answer == 4) {
        g_widgetMgr.m_messageBox.DoRelease();
        g_netSession.m_lobby.KickPlayer((char *)this + 0x50, 0);
        ShowRows();
        PlayFeStartSound();
    } else if (answer == 5) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = 3;
        g_sfx.PlayBack();
    }
}
void OnlineLoadGameInfo();

// FUNCTION: 0x000a1560 ?UpdateLaunchGame@CB3OnlineLobbyPage@@
// Locks the game once the controller may start it (state 0x11); a ranked game being set up
// (flags bit 19) opens the "waiting" prompt instead (state 0xB).
void CB3OnlineLobbyPage::UpdateLaunchGame()
{
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby)) {
        if (player->m_7C != 0 && At<char>(0x13A5) != 0 && At<char>(0x13A4) != 0 &&
            g_netSession.m_numPlayers > 1 && m_state != 0xC && m_state != 0xE && m_state != 0xD) {
            g_netSession.m_lobby.LockGame();
            m_state = 0x11;
        }
    }
    if ((g_netSession.m_lobby.m_game->m_sysFlags & 0x80000) != 0 && m_state != 0xC &&
        m_state != 0xE && m_state != 0xD) {
        g_numEventPlayers = At<int>(5000);
        g_netSession.RebuildPlayerList();
        g_hostPlayerId = g_netSession.m_lobby.GetHostPlayerId();
        OnlineLoadGameInfo();
        m_state = 0xB;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(0, g_textBank->strings[0x3A3], 0xF, false);
    }
}

// The number of occupied player slots (inlined twice in 0xA16E0).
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

// SetRowBars(row, -1) as ClearRow, UpdateLatency and RebuildList inline it. The form must stay: a helper without calls,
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
        *(void **)((char *)s + row * 0x48 + 0x1A0) = 0;
        *(void **)((char *)s + row * 0x48 + 0x1A4) = 0;
        *(int *)((char *)s + row * 0x50 + 0xF68) = -1;
        *(CVec4 *)((char *)s + row * 0x50 + 0xF20) = OnlineBlack();
    }
}

// FUNCTION: 0x000a16e0 ?UpdateLatency@CB3OnlineLobbyPage@@
// Refreshes the signal bars of the player rows from each player's lag (60..500 ms mapped to 4..0)
// and of the own row from their mean; without players the own row has none.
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
            SetRowBars(i, (int)level);
        }
    }
    if (OnlineCountPlayers() > 0) {
        SetRowBars(At<int>(0x138C), (int)(sum / OnlineCountPlayers()));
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
        OnlineNoBars(this, At<int>(0x138C));
}

// FUNCTION: 0x000a1870 ?UpdateConfirmLeave@CB3OnlineLobbyPage@@
// Polls the prompt: answered 4 asks again (state 10), answered 5 goes back to the rows.
void CB3OnlineLobbyPage::UpdateConfirmLeave()
{
    bool controller = OnlineIsController();
    int answer = g_widgetMgr.m_messageBox.Poll(0, !controller);
    if (answer == 4) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(0, g_textBank->strings[0x3A2], 0xF, false);
        m_state = 10;
        g_netSession.m_lobby.LeaveCurrentGame();
        PlayFeStartSound();
    } else if (answer == 5) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowRows();
        g_sfx.PlayBack();
    }
}

// FUNCTION: 0x000a19b0 ?OnlineCheckLobbyReady@@
// Polls the prompt and, once it is answered and the lobby request is done (2), leaves the screen
// with result 0x1E.
void OnlineCheckLobbyReady()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    bool controller = OnlineIsController();
    if (g_widgetMgr.m_messageBox.Poll(0, !controller) == 0 && lobby->GetLobbyStatus() == 2) {
        g_widgetMgr.m_messageBox.DoRelease();
        g_feFade.m_result = 0x1E;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        g_sfx.PlaySelect();
    }
}

// FUNCTION: 0x000a1ab0 ?Release@CB3OnlineLobbyPage@@
// Slot 1: forgets the lobby client's buddy callback.
void CB3OnlineLobbyPage::Release()
{
    g_netSession.m_lobby.m_chatCb[0] = 0;
    g_netSession.m_lobby.m_chatCb[1] = 0;
}

// One column of a list row: the two draw callbacks and their context (0xC bytes; a row is six of them).
struct SOnlineCol
{
    void (*m_draw)(void *, void *);
    void (*m_text)(void *, void *);
    void *m_ctx;
};
typedef void (*PFeColumnCb)(void *, void *);
struct CFont;
#define g_sentFriendRequestTexture IN_OBJECT(g_carSlots, 0x600, int *)  // 0x00464618 (= g_carSlots+0x600)

// Copies an icon's UV rectangle. Must take the four CVec2 by reference: assigning or passing whole rectangles gives other
// code in 0xA1AC0.
static __forceinline void CopyUVPair(CVec2 &uv0, CVec2 &uv1, const CVec2 &src0, const CVec2 &src1)
{
    uv0 = src0;
    uv1 = src1;
}
#define CopyUV(dst, src) CopyUVPair((dst).uv0, (dst).uv1, (src).uv0, (src).uv1)

// The records 0xA1AC0 sets up, laid over the page (typed view; the class declares most of them as padding).
struct SLobbyText { CVec4 colour; CVec2 pos; CVec2 pad18; float size; CFont *font; UTF16 *text; int flag; char pad30[0x20]; };
struct SLobbyIcon { CVec4 colour; CVec2 size; CVec2 pivot; CFeUVRect uv; void *tex; char pad34[0xC]; };
struct SLobbyBox { CVec2 pivot, size; char pad10[0x10]; };
struct SLobbyBar { SLobbyIcon icon; CVec2 pivot40; int level; int pad4c; };
struct SLobbyCell { float gap; float size; char flag; };
struct SLobbyView
{
    char        pad00[0x60];
    CVec2       pos;                    // +0x60
    int         rowCount, colCount;     // +0x68
    SLobbyCell *rowCells, *colCells;    // +0x70
    SOnlineCol *grid;                   // +0x78
    int         m_7c;
    SLobbyCell  rowCell[7];             // +0x80
    SLobbyCell  colCell[6];             // +0xD4
    SOnlineCol  gridCell[7][6];         // +0x11C
    char        pad314[0x390 - 0x314];
    SLobbyText  label[6];               // +0x390
    SLobbyText  value[6];               // +0x570
    char        pad750[0x7e0 - 0x750];
    SLobbyBox   box[6];                 // +0x7E0
    char        pad8a0[0xa10 - 0x8a0];
    struct { SLobbyIcon i[3]; } icons[6];   // +0xA10
    char        pade90[0xf20 - 0xe90];
    SLobbyBar   bar[6];                 // +0xF20
    SLobbyIcon  arrow[6];               // +0x1100
    char        pad1280[0x1344 - 0x1280];
    UTF16      *labelText[6];           // +0x1344
    UTF16      *valueText[6];           // +0x135C
};

// FUNCTION: 0x000a1ac0 ?LayoutScreen@CB3OnlineLobbyPage@@
// Lays the screen out: the list widget parameters at +0x60..+0x118, the cell sprites (text at +0x750/+0x7A0,
// icons from +0x890) and the six rows' sprite records (+0x390.., +0x7E0.., +0xA10.., +0x1100.., +0xF20..),
// then the 7x6 grid of column callbacks at +0x11C (row 0 is the heading).
void CB3OnlineLobbyPage::LayoutScreen()
{
    // The list widget parameters.
#define VIEW ((SLobbyView *)this)
    VIEW->rowCount = 7;
    VIEW->colCount = 6;
    VIEW->rowCells = VIEW->rowCell;
    VIEW->colCells = VIEW->colCell;
    VIEW->grid = &VIEW->gridCell[0][0];
    VIEW->m_7c = RawAt<int>(this, 0x1374);
    VIEW->pos = CVec2(-1.0f, -1.0f);
    RawAt<float>(this, 0xD4) = 5.0f;
    RawAt<float>(this, 0xD8) = krColumnTextHeight;
    RawAt<char>(this, 0xDC) = 0;
    RawAt<float>(this, 0xE0) = 10.0f;
    RawAt<float>(this, 0xE4) = 310.0f;
    RawAt<char>(this, 0xE8) = 0;
    RawAt<float>(this, 0xEC) = 5.0f;
    RawAt<float>(this, 0xF0) = 74.0f;
    RawAt<char>(this, 0xF4) = 0;
    RawAt<float>(this, 0xF8) = 10.0f;
    RawAt<float>(this, 0xFC) = 21.0f;
    RawAt<char>(this, 0x100) = 0;
    RawAt<float>(this, 0x104) = 5.0f;
    RawAt<float>(this, 0x108) = 32.0f;
    RawAt<char>(this, 0x10C) = 0;
    RawAt<float>(this, 0x110) = 5.0f;
    RawAt<float>(this, 0x114) = krHostPixelWidthPixels + 5.0f;
    RawAt<char>(this, 0x118) = 0;
    RawAt<float>(this, 0x80) = 0.0f;
    RawAt<float>(this, 0x84) = 24.0f;
    RawAt<char>(this, 0x88) = 0;
    RawAt<float>(this, 0x8C) = 1.0f;
    RawAt<float>(this, 0x90) = 24.0f;
    RawAt<char>(this, 0x94) = 0;
    RawAt<float>(this, 0x98) = 1.0f;
    RawAt<float>(this, 0x9C) = 24.0f;
    RawAt<char>(this, 0xA0) = 0;
    RawAt<float>(this, 0xA4) = 1.0f;
    RawAt<float>(this, 0xA8) = 24.0f;
    RawAt<char>(this, 0xAC) = 0;
    RawAt<float>(this, 0xB0) = 1.0f;
    RawAt<float>(this, 0xB4) = 24.0f;
    RawAt<char>(this, 0xB8) = 0;
    RawAt<float>(this, 0xBC) = 1.0f;
    RawAt<float>(this, 0xC0) = 24.0f;
    RawAt<char>(this, 0xC4) = 0;
    RawAt<float>(this, 0xC8) = 1.0f;
    RawAt<float>(this, 0xCC) = 24.0f;
    RawAt<char>(this, 0xD0) = 0;

    // The cell sprites.
    for (int i = 0; i < 6; i++) {
        if (i == 1) {
            RawAt<CVec4>(this, 0x750) = g_feFade.colour;
            RawAt<float>(this, 0x770) = 24.0f;
            RawAt<CVec2>(this, 0x760) = CVec2(0.0f, 0.0f);
            RawAt<CFont *>(this, 0x774) = g_graphicsManager.m_fontSmall;
            RawAt<int>(this, 0x77C) = 0;
            RawAt<const unsigned short *>(this, 0x778) = g_textBank->strings[0xE50 / 4];
            RawAt<const unsigned short *>(this, 0x778) = g_textBank->strings[0xE50 / 4];
            RawAt<CVec2>(this, 0x760) = CVec2(0.0f, 0.0f);
            continue;
        }
        if (i == 2) {
            RawAt<CVec4>(this, 0x7A0) = g_feFade.colour;
            RawAt<CVec2>(this, 0x7B0) = CVec2(0.0f, 0.0f);
            RawAt<float>(this, 0x7C0) = 24.0f;
            RawAt<CFont *>(this, 0x7C4) = g_graphicsManager.m_fontSmall;
            RawAt<int>(this, 0x7CC) = 0;
            RawAt<const unsigned short *>(this, 0x7C8) = g_textBank->strings[0x2FBC / 4];
            RawAt<CVec2>(this, 0x7B0) = CVec2(1.0f, 0.0f);
            continue;
        }
        if (i == 3) {
            RawAt<CVec2>(this, 0x960) = CVec2(krVoiceIconWidth, krVoiceIconHeight);
            CopyUV(RawAt<CFeUVRect>(this, 0x970), g_iconRects[4]);
        } else if (i == 4) {
            RawAt<CVec2>(this, 0x9A0) = CVec2(krReadyIconWidth, krReadyIconHeight);
            CopyUV(RawAt<CFeUVRect>(this, 0x9B0), g_iconRects[1]);
        } else if (i == 5) {
            RawAt<CVec2>(this, 0x9E0) = CVec2(krHostPixelWidthPixels, krHintArrowHeight);
            CopyUV(RawAt<CFeUVRect>(this, 0x9F0), g_iconRects[2]);
        }
        RawAt<CVec4>(this, 0x890 + 0x40 * i) = g_feFade.colour;
        RawAt<int>(this, 0x8C0 + 0x40 * i) = (int)g_lobbyIconsTexture;
        RawAt<CVec2>(this, 0x8A8 + 0x40 * i) = CVec2(0.5f, 0.5f);
    }

    RawAt<CVec4>(this, 0x340) = g_feFade.colour;
    RawAt<CVec2>(this, 0x350) = CVec2(0.5f, 0.0f);
    RawAt<float>(this, 0x360) = 24.0f;
    RawAt<CFont *>(this, 0x364) = g_graphicsManager.m_fontSmall;
    RawAt<int>(this, 0x36C) = 0;
    RawAt<int>(this, 0x368) = RawAt<int>(this, 0x1380);
    Utf8ToUnicode("?", RawAt<UTF16 *>(this, 0x1380), 2);
    RawAt<CVec2>(this, 0xEF0) = CVec2(krTitleIconWidth, krTitleIconHeight);
    RawAt<CVec4>(this, 0xEE0) = g_feFade.colour;
    RawAt<int>(this, 0xF10) = (int)g_lobbyIconsTexture;
    CopyUV(RawAt<CFeUVRect>(this, 0xF00), g_iconRects[8]);
    RawAt<CVec2>(this, 0xEF8) = CVec2(0.5f, 0.5f);
    RawAt<CVec4>(this, 0xEB0) = g_feFade.colour;
    RawAt<float>(this, 0xED0) = 24.0f;
    RawAt<CFont *>(this, 0xED4) = g_graphicsManager.m_fontSmall;
    RawAt<int>(this, 0xEDC) = 0;
    RawAt<UTF16 *>(this, 0xED8) = m_title;
    RawAt<CVec2>(this, 0xEC0) = CVec2(0.0f, 0.5f);

    // The six visible rows' sprite records.
    for (int r = 0; r < ONLINE_VISIBLE_ROWS; r++) {
        VIEW->label[r].colour = g_feFade.colour;
        VIEW->label[r].size = krRowTextHeight;
        VIEW->label[r].font = g_graphicsManager.m_fontSmall;
        VIEW->label[r].text = VIEW->labelText[r];
        VIEW->label[r].pos = CVec2(0.0f, 0.0f);
        VIEW->label[r].flag = 0;
        VIEW->value[r].colour = g_feFade.colour;
        VIEW->value[r].size = krRowTextHeight;
        VIEW->value[r].font = g_graphicsManager.m_fontSmall;
        VIEW->value[r].text = VIEW->valueText[r];
        VIEW->value[r].pos = CVec2(1.0f, 0.0f);
        VIEW->value[r].flag = 0;
        VIEW->box[r].size = CVec2(krValueBoxWidth, krValueBoxHeight);
        VIEW->box[r].pivot = CVec2(0.5f, 0.5f);
        VIEW->icons[r].i[0].size = CVec2(13.0f, 15.0f);
        VIEW->icons[r].i[0].colour = g_feFade.colour;
        VIEW->icons[r].i[0].tex = (void *)g_lobbyIconsTexture;
        CopyUV(VIEW->icons[r].i[0].uv, g_iconRects[5]);
        VIEW->icons[r].i[0].pivot = CVec2(0.5f, 0.5f);
        VIEW->icons[r].i[1].size = CVec2(10.0f, 16.0f);
        VIEW->icons[r].i[1].colour = g_feFade.colour;
        VIEW->icons[r].i[1].tex = (void *)g_lobbyIconsTexture;
        CopyUV(VIEW->icons[r].i[1].uv, g_iconRects[6]);
        VIEW->icons[r].i[1].pivot = CVec2(0.5f, 0.5f);
        VIEW->icons[r].i[2].size = CVec2(21.0f, 16.0f);
        VIEW->icons[r].i[2].colour = g_feFade.colour;
        VIEW->icons[r].i[2].tex = (void *)g_lobbyIconsTexture;
        CopyUV(VIEW->icons[r].i[2].uv, g_iconRects[4]);
        VIEW->icons[r].i[2].pivot = CVec2(0.5f, 0.5f);
        VIEW->arrow[r].size = CVec2(20.0f, 22.0f);
        VIEW->arrow[r].colour = g_feFade.m_white;
        VIEW->arrow[r].tex = *(void **)&g_sentFriendRequestTexture;
        CopyUV(VIEW->arrow[r].uv, g_iconRects[0]);
        VIEW->arrow[r].pivot = CVec2(0.5f, 0.5f);
        VIEW->bar[r].icon.size = CVec2(krBarIconWidth, krBarIconHeight);
        VIEW->bar[r].icon.colour = g_feFade.colour;
        VIEW->bar[r].icon.tex = (void *)g_lobbyIconsTexture;
        CopyUV(VIEW->bar[r].icon.uv, g_iconRects[7]);
        VIEW->bar[r].icon.pivot = CVec2(0.0f, 0.0f);
        VIEW->bar[r].pivot40 = CVec2(0.5f, 0.5f);
        VIEW->bar[r].level = 0;
    }

    // The 7x6 grid of column callbacks. `col` must be the full path: a reference is computed once per pass.
#define col VIEW->gridCell[a][c]
    for (int a = 0; a < ONLINE_MAX_ENTRIES; a++) {
        for (int c = 0; c < 6; c++) {
            if (a == 0) {
                if (c == 1) {
                    col.m_draw = (PFeColumnCb)DrawFeCellFitB;
                    col.m_text = (PFeColumnCb)FeDrawCellText;
                    col.m_ctx = &RawAt<char>(this, 0x730);
                } else if (c == 0) {
                    col.m_draw = 0;
                    col.m_text = 0;
                } else if (c == 2) {
                    col.m_draw = (PFeColumnCb)DrawFeCellFitB;
                    col.m_text = (PFeColumnCb)FeDrawCellText;
                    col.m_ctx = &RawAt<char>(this, 0x780);
                } else if (c == 5) {
                    col.m_draw = (PFeColumnCb)OnlineArrowsDraw;
                    col.m_text = (PFeColumnCb)OnlineIconSize;
                    col.m_ctx = &RawAt<char>(this, 0x9D0);
                } else {
                    col.m_draw = (PFeColumnCb)DrawFeIcon;
                    col.m_text = (PFeColumnCb)FeDrawIconTextAt;
                    col.m_ctx = &RawAt<char>(this, 0x890 + 0x40 * c);
                }
            } else {
                if (c == 0) {
                    col.m_draw = 0;
                    col.m_text = 0;
                    col.m_ctx = &RawAt<char>(this, 0x10C0 + 0x40 * a);
                } else if (c == 1) {
                    col.m_draw = (PFeColumnCb)DrawFeCellFitB;
                    col.m_text = (PFeColumnCb)FeDrawCellText;
                    col.m_ctx = &RawAt<char>(this, 0x320 + 0x50 * a);
                } else if (c == 2) {
                    col.m_draw = (PFeColumnCb)DrawFeCellFitB;
                    col.m_text = (PFeColumnCb)FeDrawCellText;
                    col.m_ctx = &RawAt<char>(this, 0x500 + 0x50 * a);
                } else if (c == 4) {
                    col.m_draw = 0;
                    col.m_text = 0;
                    col.m_ctx = &RawAt<char>(this, 0x7B0 + 0x20 * a);
                } else if (c == 3) {
                    col.m_draw = 0;
                    col.m_text = 0;
                    col.m_ctx = &RawAt<char>(this, 0x9D0 + 0xC0 * a);
                } else if (c == 5) {
                    col.m_draw = 0;
                    col.m_text = 0;
                    col.m_ctx = &RawAt<char>(this, 0xED0 + 0x50 * a);
                }
            }
        }
    }
#undef col
#undef VIEW
}

// The game calls CVec4::operator= (0x116A0) out of line for most row colours: this wrapper and its pragma keep it a call.
#pragma inline_depth(0)
static __forceinline void OnlineCopyColour(CVec4 *dst, const CVec4 &src)
{
    *dst = src;
}
#pragma inline_depth()

// FUNCTION: 0x000a2640 ?SetRowLabel@CB3OnlineLobbyPage@@
// Sets the label of the visible row `row` to `name` and its colour: the highlighted row of the
// list state, else by `flagA` (the player may not race: no car, or one the game does not allow) and `flagB` (the
// second side's row colours). Two of the six colour copies are expanded in the game, the others are calls: hence the
// two forms.
inline void CB3OnlineLobbyPage::SetRowLabel(int row, const char *name, bool flagA, bool flagB)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(name, At<UTF16 *>(0x1344 + row * 4), 0x10);
        if (row == At<unsigned short>(4) && m_state == 1) {
            if (flagB)
                OnlineCopyColour(&At<CVec4>(0x390 + row * 0x50), g_feRowColours[1]);
            else
                OnlineCopyColour(&At<CVec4>(0x390 + row * 0x50), g_feFade.m_selected);
        } else if (flagA) {
            if (flagB)
                At<CVec4>(0x390 + row * 0x50).v = g_feRowColours[2].v;      // must be `.v`: `=` stays a call
            else
                OnlineCopyColour(&At<CVec4>(0x390 + row * 0x50), g_feFade.m_highlight);
        } else {
            if (flagB)
                At<CVec4>(0x390 + row * 0x50).v = g_feRowColours[0].v;
            else
                OnlineCopyColour(&At<CVec4>(0x390 + row * 0x50), g_feFade.colour);
        }
    }
}

// SetRowLabel(row, name, flagA, false) as RebuildList 0xA3460 inlines it. Must be a copy: there the game expands every
// colour copy, in SetRowLabel's own body four of the six are calls.
static __forceinline void LobbySetRowLabelOff(CB3OnlineLobbyPage *p, int row, const char *name, bool flagA)
{
    if (row >= p->m_top && (row -= p->m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(name, p->At<UTF16 *>(0x1344 + row * 4), 0x10);
        if (row == p->At<unsigned short>(4) && p->m_state == 1)
            p->At<CVec4>(0x390 + row * 0x50) = g_feFade.m_selected;
        else if (flagA)
            p->At<CVec4>(0x390 + row * 0x50) = g_feFade.m_highlight;
        else
            p->At<CVec4>(0x390 + row * 0x50) = g_feFade.colour;
    }
}

// IntToWStr must be called through this helper: called directly in SetPlayerHeadsetStatus it changes how IntToWStr takes
// its first parameter in the whole program.
static __forceinline void LobbyValueDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, 0);
}

// FUNCTION: 0x000a2760 ?SetPlayerHeadsetStatus@CB3OnlineLobbyPage@@
// Sets the value text of the visible row `row` (-1: none; 0: a dash; negative values get a minus
// sign) and its colour like SetRowLabel's.
inline void CB3OnlineLobbyPage::SetPlayerHeadsetStatus(int row, int value, bool flagA, bool flagB)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (value == -1) {
            char *r = (char *)this + row * 0x48;
            *(void **)(r + 0x17C) = 0;
            *(void **)(r + 0x180) = 0;
            return;
        }
        UTF16 *text = At<UTF16 *>(0x135C + row * 4);
        if (value == 0) {
            Utf8ToUnicode("-", text, 0x10);
        } else {
            if (value < 0) {
                UTF16 sign = g_minusSign;
                value = -value;
                *text++ = sign;
            }
            LobbyValueDigits(text, value);
        }
        char *r = (char *)this + row * 0x48;
        *(void **)(r + 0x17C) = (void *)DrawFeCellFitB;
        *(void **)(r + 0x180) = (void *)FeDrawCellText;
        if (row == At<unsigned short>(4) && m_state == 1) {
            if (flagB)
                At<CVec4>(0x570 + row * 0x50) = g_feRowColours[1];
            else
                At<CVec4>(0x570 + row * 0x50) = g_feFade.m_selected;
        } else if (flagA) {
            if (flagB)
                At<CVec4>(0x570 + row * 0x50) = g_feRowColours[2];
            else
                At<CVec4>(0x570 + row * 0x50) = g_feFade.m_highlight;
        } else {
            if (flagB)
                At<CVec4>(0x570 + row * 0x50) = g_feRowColours[0];
            else
                At<CVec4>(0x570 + row * 0x50) = g_feFade.colour;
        }
    }
}

// FUNCTION: 0x000a28f0 ?SetRowStyle@CB3OnlineLobbyPage@@
// Gives the visible row `row` its draw callbacks and the colour block for `flags` (4, 2 or 1; none
// clears the callbacks).
void CB3OnlineLobbyPage::SetRowStyle(int row, unsigned char flags)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (flags & 4) {
            m_rows[row].m_draw = (void (*)(void *, void *))DrawFeIcon;
            m_rows[row].m_drawText = (void (*)(void *, void *))FeDrawIconTextAt;
            m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA10;
            return;
        }
        if (flags & 2) {
            m_rows[row].m_draw = (void (*)(void *, void *))DrawFeIcon;
            m_rows[row].m_drawText = (void (*)(void *, void *))FeDrawIconTextAt;
            m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA50;
            return;
        }
        if (flags & 1) {
            m_rows[row].m_draw = (void (*)(void *, void *))DrawFeIcon;
            m_rows[row].m_drawText = (void (*)(void *, void *))FeDrawIconTextAt;
            m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA90;
            return;
        }
        m_rows[row].m_draw = 0;
        m_rows[row].m_drawText = 0;
        m_rows[row].m_ctx = (char *)this + row * 0xC0 + 0xA10;
    }
}

// FUNCTION: 0x000a29c0 ?SetRowCallbacks@CB3OnlineLobbyPage@@
// Blanks the title and gives the visible row `row` its draw callbacks.
void CB3OnlineLobbyPage::SetRowCallbacks(int row)
{
    char blank[4];
    blank[0] = 0;
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        Utf8ToUnicode(blank, m_title, 3);
        m_rows[row].m_draw = (void (*)(void *, void *))DrawFeIcon;
        m_rows[row].m_drawText = (void (*)(void *, void *))FeDrawIconTextAt;
        m_rows[row].m_ctx = (char *)this + 0xEE0;
    }
}

// FUNCTION: 0x000a2a20 ?SetRowIcon@CB3OnlineLobbyPage@@
// Gives the visible row `row` the icon `id` (0: the blank icon, -1: none).
inline void CB3OnlineLobbyPage::SetRowIcon(int row, CgsID id, int param)
{
    if (row >= m_top) {
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            if (id == 0) {
                m_rows[row].m_iconDraw = (void (*)(void *, void *))DrawFeCellFitB;
                m_rows[row].m_iconText = (void (*)(void *, void *))FeDrawCellText;
                m_rows[row].m_iconCtx = (char *)this + 0x320;
                return;
            }
            if (id == (CgsID) - 1) {
                m_rows[row].m_iconDraw = 0;
                m_rows[row].m_iconText = 0;
                return;
            }
            SOnlineRow *r = (SOnlineRow *)((char *)this + row * 0x48);
            *(CgsID *)(((char *)this + row * 0x20) + 0x7D0) = id;
            *(void * *)(((char *)(char *)r) + 0x19C) = ((char *)this + row * 0x20) + 0x7D0;
            *(void * *)((char *)r + 0x194) = (void *)DrawFeIconBox;
            *(void * *)((char *)r + 0x198) = (void *)SizeFeIconBox;
            *(int *)(((char *)this + row * 0x20) + 0x7D8) = param;
        }
    }
}

static inline CVec4 OnlineColour(float r, float g, float b, float a)
{
    CVec4 c;
    c.x = r;
    c.y = g;
    c.z = b;
    c.w = a;
    return c;
}

#pragma inline_depth(0)
// FUNCTION: 0x000a2ae0 ?SetRowBars@CB3OnlineLobbyPage@@
// Gives the visible row `row` its signal bars: `level` 0..3 picks the colour (a negative level
// has none).
inline void CB3OnlineLobbyPage::SetRowBars(int row, int level)
{
    if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
        if (level > -1) {
            *(void **)((char *)this + row * 0x48 + 0x1A0) = (void *)DrawFeIconRow;
            *(void **)((char *)this + row * 0x48 + 0x1A4) = (void *)SizeFeIconRow;
        } else {
            *(void **)((char *)this + row * 0x48 + 0x1A0) = 0;
            *(void **)((char *)this + row * 0x48 + 0x1A4) = 0;
        }
        char *rowBars = (char *)this + row * 0x50;
        *(int *)(rowBars + 0xF68) = level;
        if (level < 1) {
            CVec4 colour;
            colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 1.0f;
            ((CVec4 *)(rowBars + 0xF20))->v = colour.v;
        } else if (level < 2) {
            CVec4 colour;
            colour.x = 0.8f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 1.0f;
            ((CVec4 *)(rowBars + 0xF20))->v = colour.v;
        } else if (level < 4) {
            CVec4 colour;
            colour.x = 0.8f; colour.y = 0.8f; colour.z = 0.0f; colour.w = 1.0f;
            *(CVec4 *)(rowBars + 0xF20) = colour;
        } else {
            *(CVec4 *)(rowBars + 0xF20) = g_feFade.colour;
        }
    }
}
#pragma inline_depth()

// SetRowStyle(row, 0) as ClearRow inlines it (SetRowStyle itself is a call everywhere else).
static __forceinline void OnlineClearStyle(CB3OnlineLobbyPage *s, int row)
{
    if (row >= s->m_top && (row -= s->m_top) < ONLINE_VISIBLE_ROWS) {
        s->m_rows[row].m_draw = 0;
        s->m_rows[row].m_drawText = 0;
        s->m_rows[row].m_ctx = (char *)s + row * 0xC0 + 0xA10;
    }
}

// FUNCTION: 0x000a2c20 ?ClearRow@CB3OnlineLobbyPage@@
// Empties the row `row`: no label, value, icon, bars or draw callbacks (the helpers above, inlined
// with constant arguments). The last two clears are the callbacks of the buddy icon.
// The label colour's CVec4::operator= is a call in the game: OnlineCopyColour and the pragma keep it one.
#pragma inline_depth(1)
void CB3OnlineLobbyPage::ClearRow(int row)
{
    if (row != -1) {
        // SetRowLabel(row, "", false, false), written out
        if (row >= m_top) {
            int r = row - m_top;
            if (r < ONLINE_VISIBLE_ROWS) {
                Utf8ToUnicode("", At<UTF16 *>(0x1344 + r * 4), 0x10);
                if (r == At<unsigned short>(4) && m_state == 1)
                    OnlineCopyColour(&At<CVec4>(r * 0x50 + 0x390), g_feFade.m_selected);
                else
                    OnlineCopyColour(&At<CVec4>(0x390 + r * 0x50), g_feFade.colour);
            }
        }
        SetPlayerHeadsetStatus(row, -1, false, false);
        SetRowIcon(row, (CgsID)-1, 0);
        OnlineClearStyle(this, row);
        OnlineNoBars(this, row);
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            At<void *>(row * 0x48 + 0x164) = 0;
            At<void *>(row * 0x48 + 0x168) = 0;
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x000a2dc0 ?OnKeyboardDone@CB3OnlineLobbyPage@@
// The text entry was confirmed. State 2: the typed line goes out as a lobby chat message (an empty
// line just closes the pop-up). State 5: the line is sent as a buddy message to the name at +0x50
// (state 6) and the result prompt is shown; an empty line returns to the rows.
void CB3OnlineLobbyPage::OnKeyboardDone()
{
    char chat[0x80];
    char text[200];
    if (m_state == 2) {
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            ClosePopup();
        }
    } else if (m_state == 5) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, text, 200);
            m_state = 6;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, &At<char>(0x50), text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_buddyDisplay.GetSelectedName(text);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            ShowRows();
        }
    }
}

// FUNCTION: 0x000a2fc0 ?ClosePopup@CB3OnlineLobbyPage@@
// Closes the pop-up: from the list state back to the rows, from the answered state to state 3.
void CB3OnlineLobbyPage::ClosePopup()
{
    if (m_state == 2) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        ShowRows();
    } else if (m_state == 5) {
        m_state = 3;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    }
}

// FUNCTION: 0x000a3000 ?ShowDetail@CB3OnlineLobbyPage@@
// State 1 to 2: opens the on-screen keyboard for a chat line (up to 0x40 characters) and closes the list widgets.
void CB3OnlineLobbyPage::ShowDetail()
{
    if (m_state == 1) {
        CB3OnScreenKeyboardComponent &panel = g_widgetMgr.m_onScreenKeyboard;
        m_state = 2;
        panel.Show(true, 1);
        panel.Raw<int>(0x3208) = 0x27E;
        panel.SetupKeys(panel.Raw<bool>(0x18) ^ panel.Raw<bool>(0x19), panel.Raw<bool>(0x1A),
                         panel.Raw<bool>(0x1B));
        panel.Raw<int>(0x320C) = 0x40;
        g_widgetMgr.m_table.DoRelease();
        FeReleaseBlockWidget(g_widgetMgr.m_tableSelect);
        if (g_widgetMgr.m_vSelect.m_active)
            g_widgetMgr.m_vSelect.Func_F1DB0();
        if (g_widgetMgr.m_scrollBar.m_active)
            g_widgetMgr.m_scrollBar.Release();
    }
}

// FUNCTION: 0x000a30d0 ?UpdateHints@CB3OnlineLobbyPage@@
// Chooses the button hints (a 64-bit button mask and a caption kind) for the lobby's state and shows them on the hint
// widget at g_widgetMgr+0xD80 (rebuilt only when they changed); in a game with two or more players the host
// also gets the "start" caption and the Start entry enabled or disabled by the countdown (+0xC).
void CB3OnlineLobbyPage::UpdateHints()
{
    SLobbyGameInfo info;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->CLobbyClient::GetGameInfo(&info);
    if (g_widgetMgr.m_messageBox.m_active)
        return;
    if (m_state == 0xB)
        return;
    unsigned __int64 mask;
    int kind;
    if (m_state == 2) {
        mask = 0x40000104;
        kind = 0xF;
    } else {
        mask = 0x100;
        kind = 3;
        if ((m_state == 0 && !m_items[RawAt<unsigned short>(this, 0x1284)].enabled) || m_state != 0)
            mask = 0x104;
        if (m_state == 1) {
            mask |= 0x1000000000ui64;
            if (lobby->GetLobbyStatus() == 2)
                mask |= 1;
        } else {
            if (m_state == 0) {
                int item = FindEntry(6);
                if (item != -1) {
                    int status = lobby->GetLobbyStatus();
                    if (m_items[item].enabled == (status == 2))
                        g_widgetMgr.m_vSelect.SetItemDisabled(item, lobby->GetLobbyStatus() == 2);
                }
            }
            mask |= 1;
        }
    }
    int idx;        // `refresh` is reached from both branches
    if (RawAt<char>(this, 0x13A5) && RawAt<char>(this, 0x13A4) && g_netSession.IsGameOwner() &&
        g_netSession.m_numPlayers > 1 && !(lobby->m_game->m_sysFlags & 0x80000) && RawAt<char>(this, 0x13A6) &&
        m_state != 0xC && m_state != 0xE && m_state != 0xD) {
        mask |= 0x400;
        g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, 0xBEE, 28.0f);
        idx = FindEntry(0);
        if (idx != -1) {
            bool enabled = m_items[idx].enabled;
            if (enabled && m_state == 0 && RawAt<float>(this, 0xC) > krHintDelay) {
                g_widgetMgr.m_vSelect.Items()[idx].enabled = false;
                goto refresh;
            }
            if (krHintDelay > RawAt<float>(this, 0xC) && m_state == 0 && !enabled) {
                g_widgetMgr.m_vSelect.Items()[idx].enabled = true;
                goto refresh;
            }
        }
    } else if (g_netSession.IsGameOwner()) {
        if (g_netSession.m_numPlayers >= 2 && !RawAt<char>(this, 0x13AB))
            g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, 0xC19, 28.0f);
        else if (g_netSession.m_numPlayers >= 2 && !RawAt<char>(this, 0x13AA))
            g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, 0xC1A, 28.0f);
        else
            g_widgetMgr.m_text.ShowCaption(&kHintPosition, &kHintPivot, 0xBFF, 28.0f);
        idx = FindEntry(0);
        if (idx != -1 && !m_items[idx].enabled && m_state == 0) {
            g_widgetMgr.m_vSelect.Items()[idx].enabled = true;
        refresh:
            g_widgetMgr.m_vSelect.RefreshItem(idx, g_widgetMgr.m_vSelect.Selected() == idx, g_widgetMgr.m_vSelect.Width());
        }
    }
    {
        CB3PromptsComponent *hint = &g_widgetMgr.m_prompts;
        if (hint->m_active) {
            if (RawAt<unsigned __int64>(hint, 0x10) == mask && RawAt<int>(hint, 0x18) == kind)
                return;
        } else {
            hint->Prepare(0, 3);
            if (!hint->m_active)
                goto show;
        }
        {
            CFeWidget *w = hint;
            w->Release();
        }
    show:
        hint->Prepare(mask, kind);
    }
}

// FUNCTION: 0x000a3420 ?ScrollBack@CB3OnlineLobbyPage@@
// Scrolls the list back up while fewer than a full page of rows would be shown.
void CB3OnlineLobbyPage::ScrollBack()
{
    int total = g_fe_4A1D4C + g_netSession.m_numPlayers;   // must be in this order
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
    int   m_28;                         // +0x28
    char  m_2c[4];
    unsigned char m_style;              // +0x30
    bool  m_valid;                      // +0x31
    bool  m_flag;                       // +0x32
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

// The draw callbacks of a visible row's buddy cell.
static __forceinline void OnlineSetRowDraw(CB3OnlineLobbyPage *s, int row, void *draw, void *text)
{
    *(void **)((char *)s + row * 0x48 + 0x164) = draw;
    *(void **)((char *)s + row * 0x48 + 0x168) = text;
}

static __forceinline BuddyRosterT *OnlineFindBuddy(CBuddyClient *client, const char *name)
{
    return BuddyApiFind(client->m_ref, name);
}

// FUNCTION: 0x000a3460 ?RebuildList@CB3OnlineLobbyPage@@
// Rebuilds every visible row of the lobby list from the session's players: label, value (ping),
// vehicle icon, style, buddy-block icon and voice cell, then fixes the selection window and the
// scroll widget.
void CB3OnlineLobbyPage::RebuildList()
{
    SLobbyGameInfo info;
    bool foundSelf = false;
    bool blocked = false;
    g_netSession.m_lobby.GetGameInfo(&info);
    ScrollBack();
    At<int>(0x1388) = 0;
    At<char>(0x13A5) = 1;
    At<char>(0x13A6) = 1;
    At<char>(0x13AA) = 0;
    At<char>(0x13AB) = 0;
    for (int i = 0; i < ONLINE_VISIBLE_ROWS; i++)
        ClearRow(i);
    int i = 0;
    if (g_netSession.m_numPlayers > 0) do {
        CNetPlayer *player = g_netSession.m_players[i];
        bool flagA = false;
        SLobbyEntry *e;
        int ping;
        if (player != 0) {
            e = (SLobbyEntry *)((char *)player + 0x4B8);
            if (!g_netSession.m_lobby.GetPlayerPing(e->m_name, &ping))
                ping = 0;
        } else {
            e = (SLobbyEntry *)&g_localPlayerKey;
            ping = LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 0x73656C66)->m_ping;
            At<int>(0x138C) = i;
        }
        if (!e->m_valid || !CheckCarClassLimit(e->m_id, e->m_flag)) {
            At<char>(0x13A5) = 0;
            flagA = true;
        }
        if (_stricmp(e->m_name, &At<char>(0x50)) == 0)
            foundSelf = true;
        int iconParam;
        if (info.m_mode == 1) {
            if (e->m_flag) {
                At<char>(0x13AA) = 1;
                iconParam = 6;
            } else {
                At<char>(0x13AB) = 1;
                iconParam = 7;
            }
            SetRowLabel(At<int>(0x1388), e->m_name, flagA, e->m_flag);
            SetPlayerHeadsetStatus(At<int>(0x1388), ping, flagA, e->m_flag);
        } else {
            LobbySetRowLabelOff(this, At<int>(0x1388), e->m_name, flagA);
            SetPlayerHeadsetStatus(At<int>(0x1388), ping, flagA, false);
            iconParam = e->m_28;
            At<char>(0x13AB) = 1;
            At<char>(0x13AA) = 1;
        }
        SetRowIcon(At<int>(0x1388), e->m_id, iconParam);
        OnlineNoBars(this, At<int>(0x1388));
        SetRowStyle(At<int>(0x1388), e->m_style);
        if (g_buddyClient.m_connected) {
            BuddyRosterT *buddy = OnlineFindBuddy(&g_buddyClient, e->m_name);
            if (buddy == 0)
                blocked = false;
            else
                blocked = BuddyRosterIsAsked(buddy) == 1;
        }
        int row = At<int>(0x1388);
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            if (blocked)
                OnlineSetRowDraw(this, row, (void *)DrawFeIcon, (void *)FeDrawIconTextAt);
            else
                OnlineSetRowDraw(this, row, 0, 0);
        }
        At<int>(0x1388)++;
    } while (++i < g_netSession.m_numPlayers);
    int visible = Min(At<int>(0x1388) - m_top, ONLINE_VISIBLE_ROWS);
    if (!(At<char>(0x13AB) && At<char>(0x13AA)))
        At<char>(0x13A5) = 0;
    if (!foundSelf)
        At<char>(0x50) = 0;
    int slot = OnlineFreeSlot();
    if (slot > -1) {
        int style;
        if (g_netComms.m_voip == 0) {
            style = 0;
        } else {
            int status = VoipLocal(g_netComms.m_voip);
            if (status & VOIP_LOCAL_HEADSETOK) {
                int mode = g_netComms.m_voiceMode;
                if (mode == 1)
                    style = 5;
                else
                    style = mode == 2 ? 4 : 2;
            } else if (!(status & VOIP_LOCAL_NOHEADSET)) {
                style = g_netComms.m_voiceMode == 1 ? 5 : 4;
            } else {
                style = 0;
            }
        }
        switch (style) {
        case 2:
            SetRowStyle(At<int>(0x138C), 1);
            break;
        case 4:
            SetRowStyle(At<int>(0x138C), 4);
            break;
        case 5:
            SetRowStyle(At<int>(0x138C), 2);
            break;
        default: {
            int row = At<int>(0x138C);
            if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
                m_rows[row].m_ctx = (char *)this + 0xA10 + row * 0xC0;
                m_rows[row].m_draw = 0;
                m_rows[row].m_drawText = 0;
            }
            break;
        }
        }
    } else {
        int row = At<int>(0x138C);
        if (row >= m_top && (row -= m_top) < ONLINE_VISIBLE_ROWS) {
            m_rows[row].m_ctx = (char *)this + 0xA10 + row * 0xC0;
            m_rows[row].m_draw = 0;
            m_rows[row].m_drawText = 0;
        }
    }
    if (m_state == 1 && g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.FitToText();
    OnlineSetCountMin1(&At<unsigned short>(0x1280), At<int>(0x1388));
    if (At<int>(0x1388) == 0) {
        if (m_state == 1) {
            if (g_widgetMgr.m_tableSelect.m_active) {
                void *mem = g_widgetMgr.m_tableSelect.Raw<void *>(0x14);
                g_widgetMgr.m_tableSelect.m_active = false;
                if (mem) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, mem);
                    g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
                }
            }
            At<unsigned short>(4) = 0;
            At<unsigned short>(6) = 1;
        }
    } else {
        if (m_state == 1) {
            unsigned short *p = &At<unsigned short>(4);
            unsigned short cur = p[0];              // OnlineSetCount written out: the ternary below needs `cur`
            p[1] = (unsigned short)visible;
            if (cur >= visible)
                cur = (unsigned short)(visible - 1);
            p[0] = cur;
            CB3TableSelectComponent &w = g_widgetMgr.m_tableSelect;
            void *block = g_widgetMgr.m_table.Raw<void *>(0xC);
            g_widgetMgr.m_tableSelect.m_active = true;
            w.Raw<bool>(0xB) = false;
            w.Raw<void *>(0xC) = p;
            w.Raw<int>(0x18) = -1;
            w.Raw<int>(0x1C) = 1;
            w.Raw<void *>(0x10) = block;
            // ONLY-MATCHING: the ternary has equal arms and leaves no instruction; it keeps `cur` in its register up to here.
            int top = cur ? m_top : m_top;
            int count = At<int>(0x1388);
            unsigned short cursor = *p;
            At<short>(0x1282) = (short)count;
            if (cursor + top >= count)
                cursor = (unsigned short)(count - 1);
            else
                cursor = (unsigned short)(cursor + top);
            At<unsigned short>(0x1280) = cursor;
        }
    }
}

// FUNCTION: 0x000a3aa0 ?OnlineLoadGameInfo@@
// Copies the joined game's event and track into the tour settings.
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
    if (g_game.trackList.IsEnabled(track.id) && (info.m_mode == 0 || info.m_mode == 1)) {
        g_onlineNumLaps = 1;
        return;
    }
    g_onlineNumLaps = info.m_numLaps;
}

// FUNCTION: 0x000a3b30 ?GetCarClass@CB3OnlineLobbyPage@@
// The class of a vehicle id is the first four characters of its name (see GetVehicleClass,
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
// Whether the vehicle `id` is acceptable for the joined game: the game's class limit (0: any, 1:
// the host's vehicle class, n: class n - 2), against the vehicle's class.
bool CB3OnlineLobbyPage::CheckCarClassLimit(CgsID id, bool flag)
{
    if (id == 0)
        return false;
    int vclass = GetCarClass(id);
    SLobbyGameInfo info;
    g_netSession.m_lobby.GetGameInfo(&info);
    bool owner = g_netSession.IsGameOwner();
    int mode = info.m_mode;
    unsigned char limit2 = info.m_18[1];
    unsigned char limit = info.m_1b[2];
    if (!owner && ((limit == 0 && At<int>(0x1394) != 0) ||
                   (limit2 == 0 && At<int>(0x1398) != 0 && mode == 1 && g_localPlayerKey.m_32))) {
        At<int>(0x1394) = limit;
        At<int>(0x1398) = limit2;
        return false;
    }
    unsigned sel = limit;
    At<int>(0x1394) = limit;
    At<int>(0x1398) = limit2;
    if (mode == 0 || mode == 1) {
        if (vclass > 5)
            return false;
        if (mode == 1 && flag)
            sel = limit2;
    }
    if (sel == 0)
        return true;
    if (sel == 1) {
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
    if (vclass == (int)(sel - 2))
        return true;
    return false;
}

// .rdata text-id tables of the lobby game-options text (0xA3D80).
extern const int g_fe_modeTextIds[];        // 0x00393A8C (mode 0..4)
extern const int g_fe_limitTextIds[];       // 0x00393AA0 (vehicle limit: 0 any, 1 host's class (class + 2), n class n - 2)
extern const int g_optionTextIds[];         // 0x0039ED70 (.rdata: 36 text ids)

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
    const UTF16 *format = strings[0xEBC / 4];
    s.empty[0] = 0;
    s.text = strings[g_fe_limitTextIds[limit]];
    WStrFormat(buf, format, s.text ? s.text : s.empty, 0, 0, 0);
    WStrNCat(p, 0x100, buf);
}

// FUNCTION: 0x000a3d80 ?BuildGameOptionsText@CB3OnlineLobbyPage@@
// Builds the one-line description of the joined game in the text buffer at +0x1384 (mode, track
// or vehicle, laps, vehicle limit) and shows it in the info widget.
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
        *At<UTF16 *>(0x1384) = 0;
        mode = info.m_mode;
        if (mode == 1) {
            if (g_localPlayerKey.m_32)
                p = AppendText(At<UTF16 *>(0x1384), g_textBank->strings[0xEC4 / 4]);
            else
                p = AppendText(At<UTF16 *>(0x1384), g_textBank->strings[0xEC0 / 4]);
            WStrNCat(p, 0x100, g_textBank->strings[0xE9C / 4]);
        }
        p = AppendText(At<UTF16 *>(0x1384), g_textBank->strings[g_fe_modeTextIds[mode]]);
        p = WStrNCat(p, 0x100, g_textBank->strings[0xE9C / 4]);
        if (mode == 0 || mode == 1) {
            int index = FindTrackIndex(InfoId(info.m_trackLo, info.m_trackHi));
            int id;
            if (index > -1)
                id = g_optionTextIds[index];
            else
                id = 0x4E9;
            p = WStrNCat(p, 0x100, g_textBank->strings[id]);
        } else {
            int id = FindCrashEventIndex(InfoId(info.m_eventLo, info.m_eventHi));
            if (id >= 0)
                id += 0x5AD;
            else
                id = 0x47B;     // "unknown"
            p = WStrNCat(p, 0x100, g_textBank->strings[id]);
        }
        p = WStrNCat(p, 0x100, g_textBank->strings[0xE9C / 4]);
        bool trackEnabled = g_game.trackList.IsEnabled(InfoId(info.m_trackLo, info.m_trackHi));
        if ((!trackEnabled || (mode != 0 && mode != 1)) && mode != 2) {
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
            if (mode == 0 || mode == 1) {
                if (count == 1)
                    p = WStrNCat(p, 0x100, g_textBank->strings[0xEA4 / 4]);
                else
                    p = WStrNCat(p, 0x100, g_textBank->strings[0xEA8 / 4]);
            } else {
                if (count == 1)
                    p = WStrNCat(p, 0x100, g_textBank->strings[0xEAC / 4]);
                else
                    p = WStrNCat(p, 0x100, g_textBank->strings[0xEB0 / 4]);
            }
            p = WStrNCat(p, 0x100, g_textBank->strings[0xE9C / 4]);
        }
        if (mode == 1 && g_localPlayerKey.m_32)
            limit = (unsigned char)info.m_18[1];
        else
            limit = (unsigned char)info.m_1b[2];
    }
    if (limit == 1) {
        CgsID vehicle;
        if (g_netSession.IsGameOwner()) {
            vehicle = *(CgsID *)((char *)&g_netSession + 0x9A38);
        } else if (InlineHostId() < 0) {
            vehicle = *(CgsID *)((char *)&g_netSession + 0x9A38);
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
    g_widgetMgr.m_helpBar.SetText(At<UTF16 *>(0x1384), false, false, krPopupTop);
}

// FUNCTION: 0x000a41b0 ?OnlineConfirmPressed@@
// Confirm button for the lobby: the "select" input when the pad may act on the session (connected
// or in a game, and the host or the owner), else the plain accept input.
bool OnlineConfirmPressed()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        return g_game.input.MenuSelect(0);
    return g_game.input.MenuAccept(0);
}

// FUNCTION: 0x000a4220 ?OnlineArrowsDraw@@YAXPBUCVec2@@0HPBUSOnlineTint@@@Z
// Draw callback (cdecl) of a row's arrow pair: two 9x11 icons (UV rectangles 2 and 3 of the icon sheet) just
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
            ic.size = CVec2(krHintArrowWidth, krHintArrowHeight);
            ic.uv0 = g_iconRects[2].uv0;
            ic.colour.v = g_feFade.colour.v;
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
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, (char *)&spr + 0x20);
        {
            at = *origin + *extent * 0.5f;
            at.x += 10.0f;
            SOnlineIconCtx ic;
            ic.size = CVec2(krHintArrowWidth, krHintArrowHeight);
            ic.uv0 = g_iconRects[3].uv0;
            ic.colour.v = g_feFade.colour.v;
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
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, (char *)&spr + 0x20);
    }
}

// FUNCTION: 0x000a4790 ?OnlineIconSize@@
// Text-size callback (cdecl) of a row icon: lays the icon out at the origin and reports its size,
// doubled in x plus a two-pixel margin.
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

// FUNCTION: 0x000a4800 ?OnlineAveragePing@@
// The mean ping over the session's players (an empty slot is the local player).
unsigned OnlineAveragePing()
{
    unsigned total = 0;
    int ping;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i] == 0) {
            ping = LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self')->m_ping;
        } else if (!g_netSession.m_lobby.GetPlayerPing(g_netSession.m_players[i]->Name4B8(), &ping)) {
            ping = 0;
        }
        total += ping;
    }
    return total / g_netSession.m_numPlayers;
}

// FUNCTION: 0x000a4880 ?AddEntry@CB3OnlineLobbyPage@@
// Appends a pop-up entry labelled with text `text`.
void CB3OnlineLobbyPage::AddEntry(int text, int id, bool enabled)
{
    CMenuItem *item = &m_items[m_count];
    item->text = g_textBank->strings[text];
    item->enabled = enabled;
    item->highlight = false;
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
extern const int g_fe_modeTextIds[5] = { 709, 712, 714, 710, 713 }; // 0x00393A8C
extern const int g_fe_limitTextIds[11] = { 3181, 958, 350, 351, 352, 353, 354, 355, 356, 357, 358 }; // 0x00393AA0
int g_fe_4A1D4C = 0;                                     // 0x004A1D4C
CVec2 g_lobbyListPivot(0.0f, 0.0f);                           // 0x004A2FD0 (must be set by the constructor)
CVec2 g_lobbyPopupPivot(0.0f, 0.0f);                           // 0x004A2FD8
// ==== end of data ====
