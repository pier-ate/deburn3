// The "connecting" screen (CB3OnlineConnectingPage): waits for Xbox Live, starts the net session and connects to EA's lobby server.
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
#include "core/inobject.h"
#include "frontend/online/connecting.h"
#include "net/netsession.h"
#include "net/netmsg.h"
#include "frontend/barsprites.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/terms.h"
#include "core/textbank.h"
#include "frontend/online/boardinput.h"
#include "frontend/feicons.h"
#include "frontend/online/onlinefe.h"
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/helpbar.h"
#include "frontend/textpanel.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const char kLobbyServer[] = "xblburnout05.ea.com";   // 0x00393090
const float krMessageTextHeight = 32.0f;

const float krConnectListExtent = krListWidth;                          // 0x0056E5F4 384
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00404EA0 320
const float krBoxPixelWidth = 512.0f - krTilePixels;                    // 0x0056E574 496
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00404EA8
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00404EB0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00404EB8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants250(float r) { return r * krPopupWidth; }

extern CVec2 g_connectPanelPivot;               // 0x004A2F00 (0, 0)

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// The one-entry help box of this screen. SetHelp must be called through this helper: called directly, it takes its
// parameters in other registers. The text must be stored after the list fields.
static __forceinline void ShowHelpOne(const unsigned short *text)
{
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = text;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);
}

// FUNCTION: 0x00095F10 ?Activate@CB3OnlineConnectingPage@@
// Makes this the current screen with "CONNECTING..." in a box; Update then starts the net session's manager first and connects
// after that (ActivateConnecting connects at once).
bool CB3OnlineConnectingPage::Activate()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    unsigned short *heap = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x32;
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_text = heap;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CONNECTING_TO_EA]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    m_state = STATE_STARTING_NETWORK;
    m_phase = PHASE_MANAGER;
    m_text = g_textBank->strings[TEXT_CONNECTING];
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_connectPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_CONNECTING], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    if (g_widgetMgr.m_helpBar.m_active) {
        g_widgetMgr.m_helpBar.SetText(m_text, 0, 0, 80.0f);
    } else {
        ShowHelpOne(m_text);
    }
    return true;
}

// FUNCTION: 0x00096120 ?ActivateConnecting@CB3OnlineConnectingPage@@
// Makes this the current screen, shows the title and its text box on a panel and starts connecting.
bool CB3OnlineConnectingPage::ActivateConnecting()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    unsigned short *heap = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x32;
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_text = heap;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CONNECTING_TO_EA]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_connectPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_CONNECTING_TO_EA_DOTS], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    m_state = STATE_CONNECTING;
    StartConnect();
    return true;
}

// FUNCTION: 0x000962C0 ?StartConnect@CB3OnlineConnectingPage@@
// Rebuilds the text box and panel, starts connecting to the lobby server and creates the friends' client with the two texts
// that friends see: "Online" in this game, "Playing Burnout 3: Takedown" in others.
bool CB3OnlineConnectingPage::StartConnect()
{
    if (g_widgetMgr.m_text.m_active) {
        g_widgetMgr.m_text.m_active = false;
        g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer + 1, g_widgetMgr.m_text.m_text);
        if (g_widgetMgr.m_text.m_panel) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_text.m_layer, g_widgetMgr.m_text.m_panel);
            g_widgetMgr.m_text.m_panel = 0;
        }
        g_widgetMgr.m_text.m_text = 0;
    }
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_connectPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_CONNECTING], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    g_netSession.m_lobby.ConnectToServer(kLobbyServer, 0x5532);
    char sameGame[100];
    char otherGame[100];
    UnicodeToUtf8(g_textBank->strings[TEXT_ONLINE], sameGame, 100);
    UnicodeToUtf8(g_textBank->strings[TEXT_PLAYING_BURNOUT_3], otherGame, 100);
    g_buddyClient.Create(sameGame, otherGame,g_onlineLocales[g_language], g_language);
    m_text = g_textBank->strings[TEXT_CONNECTING];
    if (g_widgetMgr.m_helpBar.m_active) {
        g_widgetMgr.m_helpBar.SetText(m_text, 0, 0, 80.0f);
    } else {
        ShowHelpOne(m_text);
    }
    return true;
}

// FUNCTION: 0x000964f0 ?Update@CB3OnlineConnectingPage@@
void CB3OnlineConnectingPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch (m_state) {
    case STATE_STARTING_NETWORK:
        PollStartNetwork();
        break;
    case STATE_CONNECTING:
        PollConnected();
        break;
    }
}

// Polls the network link: stamps the low 16 bits of the net clock (0 while it reads 0xFFFF) and returns
// the link state.
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200 (audio/soundmgr.h)

static __forceinline int PollLinkState()
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    NetConnIdle();
    g_xnetLink.m_pollClock = clock;
    return g_xnetLink.m_status;
}

// The same poll with its result dropped. ONLY-MATCHING: volatile, because the game still reads m_status (0x966BF).
static __forceinline int PollLinkDrop()
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    NetConnIdle();
    g_xnetLink.m_pollClock = clock;
    int status = *(MATCH_VOLATILE int *)&g_xnetLink.m_status;
    return status;
}

// FUNCTION: 0x00096520 ?PollStartNetwork@CB3OnlineConnectingPage@@QAEXXZ
// Before the connection, by m_phase: waits for the Xbox Live link and prepares the lobby client, prepares the net
// session, starts its manager and then connects to the lobby server. Activate begins with the manager and nothing sets
// PHASE_LINK: the first two steps never run, and RESULT_LINK_FAILED never comes from here.
void CB3OnlineConnectingPage::PollStartNetwork()
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    if (m_phase == PHASE_LINK) {
        switch (PollLinkState()) {
        case XNETLINK_BUSY:
            return;
        case XNETLINK_READY:
            g_netConnecting = false;
            g_netSession.m_lobby.Prepare(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                             NetSessionLobbyCallbackB, &g_netSession, g_language);
            m_phase = PHASE_SESSION;
            return;
        case XNETLINK_FAILED:
            g_netConnecting = false;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_LINK_FAILED;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
    } else if (m_phase == PHASE_SESSION) {
        if (g_netSession.Prepare(0)) {
            m_phase = PHASE_MANAGER;
            g_widgetMgr.m_helpBar.SetText(g_textBank->strings[TEXT_ACCESSING_NETWORK], 0, 0, 80.0f);
        }
    } else if (m_phase == PHASE_MANAGER) {
        bool started = g_netSession.PrepareManager(&g_xnetLink, 0x102B50, 0, g_audioTime);
        PollLinkDrop();
        if (started) {
            m_phase = PHASE_STARTED;
            g_netConnecting = false;
            m_state = STATE_CONNECTING;
            StartConnect();
        }
    }
}

// FUNCTION: 0x000966f0 ?PollConnected@CB3OnlineConnectingPage@@
// Waits for the lobby server and leaves when connected or when that failed.
void CB3OnlineConnectingPage::PollConnected()
{
    // Called through a pointer: the game's call is virtual (g_netSession.m_lobby.f() would be direct).
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    case LOBBYREQ_PENDING:
        return;
    case LOBBYREQ_FAILED:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_CONNECT_FAILED;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        return;
    case LOBBYREQ_DONE:
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        return;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
CVec2 g_connectPanelPivot(0.0f, 0.0f);                           // 0x004A2F00
// ==== end of data ====
