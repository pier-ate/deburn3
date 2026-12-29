// The "creating game" screen (CB3OnlineGameCreatePage, g_screenMgr+0x4CEC): asks the lobby to make the game, waits until
// the player is in it and tells the friends which game that is.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "frontend/online/onlinescreens.h"
#include "net/netsession.h"
#include "cg1/unicode.h"
#include "gamemodes/modetext.h"
#include "core/inobject.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/online/lobbyflow.h"
#include "cg1/wstring.h"
#include "frontend/online/onlinefe.h"
#include "cg1/xnetlink.h"
#include "core/textbank.h"
#include "cg1/lobbyclient.h"
#include "render/graphicsmgr.h"
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next, RawAt
#include "frontend/online/lobbypage.h"                  // g_tourTrack, g_tourEvent
#include "frontend/online/terms.h"                      // g_feTextBoxParams
#include "frontend/helpbar.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/screenmgr.h"
#include "frontend/carpictures.h"
#include "frontend/barsprites.h"
#include "frontend/textpanel.h"
#include "core/vec2init.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krMessageTextHeight = 32.0f;

const float krBoxPixelWidth = 512.0f - krTilePixels;                    // 0x0056E914 496
const CVec2 kMessagePosition(72.0f, 168.0f);                            // 0x00405230
const CVec2 kMessagePivot(0.0f, 0.5f);                                  // 0x00405238
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405240
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405248

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants255(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry
extern CVec2 g_feOpenPivot;                     // 0x004A2F70

// A 64-bit id as the two dword parameters the lobby request carries it in. The id must be taken by value, the low half
// first.
static __forceinline void SplitId(int &hi, int &lo, CgsID id)
{
    lo = (int)id;
    hi = (int)(id >> 32);
}

// FUNCTION: 0x00098e80 ?PrepareGameCreatePage@@YG_NPAX0@Z
// Opens the online "creating game" screen: shows the title and the help bar, formats the game name
// into the screen's text block, shows it in a text box with a panel, resets the net session and
// asks the lobby to create the game described by `request` (an SLobbyCreateParams whose flags, callbacks and track and
// crash event are filled in here); the game name is copied into the screen.
bool __stdcall PrepareGameCreatePage(void *screen, void *MATCH_VOLATILE request)   // ONLY-MATCHING: volatile
{
    CONV_STACK(screen);
    // `request` must be read again at each use: with a copy, WStrFormat takes its parameters in other registers.
#define params ((SLobbyCreateParams *)request)
#define page ((CB3OnlineGameCreatePage *)screen)
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    page->m_text = text;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CREATE_GAME]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();

    struct { UTF16 buf[0x40]; UTF16 empty[0x1E]; UTF16 *name; } s;
    Utf8ToUnicode(params->m_name, s.buf, 0x40);
    const UTF16 *fmt = g_textBank->strings[TEXT_CREATING_GAME];
    UTF16 *dst = page->m_text;
    s.empty[0] = 0;
    s.name = s.buf;
    WStrFormat(dst, fmt, s.name ? s.name : s.empty, 0, 0, 0);

    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_feOpenPivot,
                                      &kPanelSize, (int)page->m_text, krMessageTextHeight, true,
                                      krBoxPixelWidth, 0x67, 0);

    const unsigned short *help = page->m_text;
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);

    page->m_state = GAMECREATE_STATE_WAIT_LOBBY;
    g_netSession.ClearBufferedMessages();
    g_titleKeySet = false;
    g_netSession.ResetNATStatusData();
    g_netSession.ClearAllPlayers();

    // The game's flags: the video format of this console, and 4: the lists of games leave out a game whose low three bits are
    // not 4 (OnlineListGameCb in joingame.cpp). Probably the version or the console.
    SLobbyCreateParams *p = params;
    if (g_graphicsManager.m_pal50) {
        *(char *)&p->m_params[3] = 0;
        p->m_params[3] |= GAMEFLAG_50HZ | 4;
    } else {
        SLobbyCreateParams *q = params;
        *(char *)&q->m_params[3] = 0;
        q->m_params[3] |= GAMEFLAG_60HZ | 4;
    }
    p->m_playersCb = (LobbyListenerT)NetSessionLobbyCallbackA;
    p->m_leaveCb = (LobbyListenerT)NetSessionLobbyCallbackB;
    p->m_playersArg = (int)&g_netSession;
    p->m_leaveArg = (int)&g_netSession;
    SplitId(p->m_params[5], p->m_params[0], g_tourTrack);
    SplitId(p->m_params[7], p->m_params[6], g_tourEvent);
    g_netSession.m_becameOwner = false;
    g_netSession.m_lobby.CreateGame(p);
    strncpy(page->m_gameName, p->m_name, 0x20);
    return true;
#undef page
#undef params
}
CVec2 g_feOpenPivot(0.0f, 0.0f);                         // 0x004A2F70
// ==== end of data ====

// FUNCTION: 0x00099130 ?ShowLobbyError@CB3OnlineGameCreatePage@@
// Closes the text box and its panel and shows the lobby error `code` as a prompt. Called from Update (0x991F0) after the
// lobby client reports a failure.
void CB3OnlineGameCreatePage::ShowLobbyError(int code)
{
    m_state = GAMECREATE_STATE_ERROR;
    g_widgetMgr.m_text.m_active = false;
    g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.m_text);
    if (g_widgetMgr.m_text.m_panel) {
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.m_panel);
        g_widgetMgr.m_text.m_panel = 0;
    }
    g_widgetMgr.m_text.m_text = 0;
    FeSetPrompt(MSGBOX_OK, g_textBank->strings[g_netSession.ErrorTextId(code)], ANSWER_OK, false);
}

// Tells friends what we do: "Playing <game's name>". The format string must be a parameter.
static __forceinline void BuddyShowStatus(const char *name, const UTF16 *fmt)
{
    unsigned short wideStatus[100];
    char sameGame[100];
    char otherGame[100];
    CUtf8Text text;
    text.text = name;
    FormatWithText(text, wideStatus, fmt);
    UnicodeToUtf8(wideStatus, sameGame, 100);
    UnicodeToUtf8(g_textBank->strings[TEXT_PLAYING_BURNOUT_3], otherGame, 100);
    g_buddyClient.SetStatusTexts(sameGame, otherGame, g_onlineLocales[g_language]);
    FeBuddySendPresence(&g_buddyClient);
}

// FUNCTION: 0x000991f0 ?Update@CB3OnlineGameCreatePage@@
// Waits until the lobby has made the game, then sends it the player's car; waits until the list of players is complete and has
// this player in it (FindFreeSlot: the entry without a CNetPlayer is ours), tells the friends and leaves the screen. Or waits for
// the answer to the error prompt.
void CB3OnlineGameCreatePage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (m_state) {
    case GAMECREATE_STATE_WAIT_LOBBY:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_requestDone = true;
            ShowLobbyError(lobby->m_lastError);
            return;
        case LOBBYREQ_DONE: {
            // The maker of a game is in it already. With a number below 0 Join only sends the lobby this player's car
            // for that game; it never reads the password (nor the name, which is not set).
            SLobbyRequest request;
            request.gameId = -1;
            request.carIdLow = g_onlineCarId;
            request.carIdHigh = g_onlineCarIdHi;
            request.flagsAndColour = 0;
            request.password = "password";
            request.playersCallback = NetSessionLobbyCallbackA;
            request.userA = &g_netSession;
            request.eventCallback = NetSessionLobbyCallbackB;
            request.userB = &g_netSession;
            lobby->CLobbyClient::Join(&request);
            m_state = GAMECREATE_STATE_WAIT_LOGIN;
            return;
        }
        }
        return;
    case GAMECREATE_STATE_WAIT_LOGIN:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_requestDone = true;
            ShowLobbyError(lobby->m_lastError);
            return;
        case LOBBYREQ_DONE:
            if (g_netSession.ArePlayersFinal() && g_netSession.FindFreeSlot() > -1) {
                g_sfx.PlayGameMade();
                g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                g_frontEndShared.m_pad = g_game.input.acceptPad;
                PlayFeStartSound();

                BuddyShowStatus(m_gameName, g_textBank->strings[TEXT_PLAYING]);
            }
            return;
        }
        return;
    case GAMECREATE_STATE_ERROR:
        if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK)
            OnlineScreenBack(CFrontEndShared::RESULT_BACK);
        return;
    }
}
