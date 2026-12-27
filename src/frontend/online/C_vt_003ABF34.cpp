// Online lobby screen C_vt_003ABF34 (config/tu_split.csv tu 258, 0x9EA20-0xA4900, .CRT$XCU
// segment 245: headers H1 H2 H3 H5 H4 H6).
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
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include <string.h>
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"             // g_timeStep
#include "frontend/loadscreen.h"        // FeStartScreenForward
#include "core/textbank.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF94.h"     // LobbyPromptCb0
#include "frontend/online/screens_C_vt_003ABE14.h"     // OnlineShowPrompt
#include "frontend/online/screens_C_vt_003ABF04.h"     // RawAt, g_feFade.m_strings.m_next
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 258 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405490 (q38x: in the order of the addresses)
const CVec2 kHintPosition(krMenuPageCentreX, 176.0f);                   // 0x00405498 320
const CVec2 kHintPivot(0.5f, 0.5f);                                     // 0x004054A0
// The three row colours (dp1: here, between the hint's and the popup's place, by their address).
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
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite, g_iconRects
#include "frontend/screenmgr.h"         // g_feFade
#include "hud/awardswidget.h"
#include "frontend/fetextures.h"        // g_feTexture46469C
#include "cg1/fenode.h"                 // SFeIconRect

struct CFeStyledCell;
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
#include "core/vec2init.h"
extern CVec2 g_fe_4A2FD0;               // 0x004A2FD0

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// The lobby's name callback. In a helper of its own because Open has an aligned entry in the whole-program link: with the
// address taken in Open itself OnPlayerName 0x9F790 gets one too and pads its frame by 4.
static __forceinline void SetNameCallback(void *screen)
{
    g_netSession.m_lobby.m_buddyCb[0] = (int)OnPlayerName;
    g_netSession.m_lobby.m_buddyCb[1] = (int)screen;
}

// FUNCTION: 0x0009ea20 ?Open@CB3OnlineLobbyPage@@QAE_NH@Z
// Title tail: the null-name fallback is a ternary in the WStrFormat argument (struct slot keeps the raw pointer),
// the bank pointer is read first and the format string after the out[0] store.
// Opens the lobby screen: allocates its text blocks, shows the widgets, registers the buddy callback,
// loads the game info and builds the rows, and shows the title (`arg` is the title as UTF-8).
bool CB3OnlineLobbyPage::Open(int arg)
{
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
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
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D08.Func_C9F50();
    Func_A1AC0();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        g_widgetMgr.m_w4160.Func_C1970(2);
    else
        g_widgetMgr.m_w4160.Func_C1970(3);
    g_widgetMgr.m_w0F40.Func_CD7F0();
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
    g_widgetMgr.m_w0A98.SetText(0xE, RawAt<UTF16 *>(this, 0x137C));
    RawAt<float>(this, 0x139C) = -1.0f;
    bool isHost;
    if (!lobby->IsConnected() && !g_fe_5A3759)
        isHost = false;
    else if (g_fe_5A375A)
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
    g_widgetMgr.m_w4160.Func_C1ED0(s.out, "");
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
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Func_F1DB0();
    FeReleaseBlockWidget(g_widgetMgr.m_w4A10);
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
        if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}
unsigned OnlineAveragePing();
void OnlineCheckLobbyReady();

// 0x102610 / 0x102730 (src/net/C_vt_003AC6E8.cpp).
void __fastcall SendPlayerList(int unused, CNetPlayer *p);
bool __stdcall AllPeersReady(CNetPlayer *p);
typedef void *(__fastcall *PFN_PlayerSlot2)(CNetPlayer *);

bool FewerThanHalfFlagged(void *ctx, int id);           // 0xFEEA0 (src/net/net_016.cpp; ctx ECX, id EDX)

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

// FUNCTION: 0x0009ee60 ?Slot0@CB3OnlineLobbyPage@@UAEXXZ (k3o MATCH 6 -> 0: the first two reads are volatile)
// Older notes: (2 moved: cmp of m_state scheduled before the dt load; tried: see below, sv45_03 no new attempts; suspect: scheduler tie, maybe volatile-read `x = g + x` form or a switch on m_state; esc213: `timer = g + timer` once before the test (6), a `float *timer` local (90), an int state local (6); best score 6)
// w54a: `At<float>(0xC) = g_timeStep + At<float>(0xC);` once before the test (6, same two rows) and a
// `switch (m_state) { case 0x10: .. }` for the test (500: the layout changes) tried; still 6.
// 2 lines of 644 differ: the game loads g_timeStep, then `cmp byte [this+0x13ac],0x10`, then the timer
// addss/store; ours has the cmp first. The timer update is written in both arms (state 0x10 and the rest,
// the compiler hoists the shared add/store before the branch), which got 3 lines down to 2.
// Tried: += g directly, dt local first, state in a bool / byte local (worse), update once before the test.
// k2o (6, unchanged): the timer update through four inline helpers, the state test in five forms (19 builds).
// f38t (6, unchanged): `float timer = g_timeStep + At<float>(0xC)` before the test with `At<float>(0xC) = timer` in
// both arms: the same two rows (the cmp is still emitted before the load).
// Per-frame update of the lobby screen (CB3OnlineLobbyPage): follows the lobby request status
// (join / create / error prompts), refreshes the rows, hints and NAT data, then runs the page
// handler for the current state (+0x13AC).
void CB3OnlineLobbyPage::Slot0()
{
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (g_feFade.m_phase != 5)
        return;
    // k3o: MATCH_VOLATILE on both reads: the game loads the step before it compares the state; every plain form
    // (about 50, see above) and either one alone compares first (6).
    float dt = *(MATCH_VOLATILE float *)&g_timeStep;
    if (*(MATCH_VOLATILE unsigned char *)&m_state == 0x10) {
        At<float>(0xC) += dt;
        if (g_widgetMgr.m_w0E70.Poll(0, !g_netSession.IsGameOwner()))
            return;
        g_sfx.Func_141440();
        g_widgetMgr.m_w0E70.Func_CCC90();
        if (g_fe_57BD1C) {
            ShowRows();
            return;
        }
        LobbyStartForward(0x1D, false);
        return;
    }
    At<float>(0xC) += dt;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case 2:
        if (m_state == 0xC) {
            lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
            At<int>(0x1330) |= 1;
            lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            m_state = 0xD;
            FeSetPrompt(0, g_textBank->strings[0x39E], 0xF, false);
            At<int>(0x13A0) = 0x4E;
            return;
        } else if (m_state == 0xD) {
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            if (At<int>(0x13A0) == 0x4E) {
                ShowRows();
                return;
            }
            FeStartScreenForward(&g_feFade, At<int>(0x13A0), false);
            return;
        } else if (m_state == 0xE) {
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            if (At<char>(0x13A8)) {
                At<char>(0x13A8) = 0;
                lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
                m_state = 0xD;
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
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
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x39D], 0xF, false);
        } else if (At<char>(8)) {
            At<char>(8) = 0;
            if (g_netSession.IsGameOwner()) {
                g_netSession.m_lobby.CreateGame((SLobbyCreateParams *)&At<SLobbyGameInfo>(0x12E0));
                m_state = 0xC;
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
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
                    if (g_widgetMgr.m_w0E70.m_active)
                        g_widgetMgr.m_w0E70.Func_CCC90();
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
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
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
        if (!g_widgetMgr.m_w0E70.m_active) {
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
        if (m_state != 0xF && lobby->GetRequestStatus() == 2 &&
            !CheckCarClassLimit(*(CgsID *)&g_fe_463B70, g_localPlayerKey.m_32)) {
            m_state = 0xF;
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x3A0], 0, false);
            lobby->CLobbyClient::GetGameParams(&At<SLobbyGameParams>(0x131C));
            At<int>(0x1330) &= ~1;
            lobby->CLobbyClient::SetGameParams(&At<SLobbyGameParams>(0x131C));
        }
        BuildGameOptionsText();
        RebuildList();
        Func_9FA60();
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
        if (lobby->GetRequestStatus() != 2)
            return;
        LobbyStartForward(1, false);
        g_sfx.PlayGameStart();
        return;
    case 0xA:
        switch (lobby->GetRequestStatus()) {
        case 2:
            g_netSession.Func_1B7CC0();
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
        Func_9F7D0();
        if (player->m_58 != 0)
            ClosePopup();
        return;
    case 6:
        PollPrompt();
        return;
    case 7:
        UpdateBuddyBanningMode();
        return;
    case 8:
        Func_A1450();
        return;
    case 2:
        Func_9F7D0();
        return;
    }
}

// FUNCTION: 0x0009f790 ?OnPlayerName@@
// Lobby callback: shows a player's name in the detail box.
bool OnPlayerName(const char *tag, const char *name)
{
    UTF16 text[0x80];
    Utf8ToUnicode(name, text, 0x80);
    g_widgetMgr.m_w4160.Func_C1ED0(text, tag);
    return true;
}
bool OnlineConfirmPressed();

// The button flags of a player's input record that the lobby menu reads (shorts; placeholders).
struct COnlineButtons
{
    char  m_pad00[0x10];
    short m_10;                         // +0x10
    char  m_pad12[0x1C - 0x12];
    short m_1C;                         // +0x1C
    char  m_pad1E[0x28 - 0x1E];
    short m_28;                         // +0x28
    char  m_pad2A[0x34 - 0x2A];
    short m_34;                         // +0x34
    char  m_pad36[0x58 - 0x36];
    short m_58;                         // +0x58
    char  m_pad5A[0xA0 - 0x5A];
    short m_A0;                         // +0xA0
    char  m_padA2[0xAC - 0xA2];
    short m_AC;                         // +0xAC
};

// FUNCTION: 0x0009f7d0
// Lobby menu buttons: back, the widget's own navigation and select, then any pad's page-4 button.
// One if/else-if chain with no returns (esc108): the m_10 and m_1C arms' identical Play tails then
// merge at the m_10 copy, as in the game (early returns and a goto put it after the m_1C arm).
void CB3OnlineLobbyPage::Func_9F7D0()
{
    COnlineButtons *in = (COnlineButtons *)&g_onlinePlayers[g_onlineActivePlayer];
    if (in->m_58) {
        g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
        if (m_state == 2) {
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
            ShowRows();
        } else if (m_state == 5) {
            m_state = 3;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        }
    } else if (in->m_10) {
        g_widgetMgr.m_w0F40.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_1C) {
        g_widgetMgr.m_w0F40.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_28) {
        g_widgetMgr.m_w0F40.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (in->m_34) {
        g_widgetMgr.m_w0F40.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (OnlineConfirmPressed()) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
        w.Func_CF2E0(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (in->m_A0) {
        g_widgetMgr.m_w0F40.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (in->m_AC) {
        g_widgetMgr.m_w0F40.SelectPage2();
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
                g_widgetMgr.m_w0F40.SelectPage4();
                return;
            }
        }
    }
}

// FUNCTION: 0x0009f9c0 ?PollPrompt@CB3OnlineLobbyPage@@
// Polls the prompt: once it is answered "yes" (0) runs the chosen pop-up entry.
void CB3OnlineLobbyPage::PollPrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        Func_A01F0();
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

// FUNCTION: 0x0009fa60 ?Func_9FA60@CB3OnlineLobbyPage@@ (k3o MATCH 3 -> 0: only the store to `posted` is volatile)
// Older notes: (the loop guard's jle goes straight to the pops in the game, ours repeats `test ebx,ebx; jle` after the loop before testing posted; tried: `count > 0 &&` on the posted test (25->10), plain bool (60), early return on count<=0 (20), block/float temporary, count local forms, struct/array instead of volatile; suspect: the loop + posted test sit inside one `if (count > 0)` block, or a different loop form; esc213: do-while inside `if (count > 0)` with the posted test inside (62) or after (62), for inside `if (count > 0)` (78, posted goes to BL), `i > 0 &&` (63), `posted && count > 0` (65), `count >= 1 &&` (39); esc280: the loop + posted test in a forceinline local helper with count and posted as its locals threads the guard's jle to the end like the game (38: posted then lives in DL, not the game's stack byte, which the game zeroes at entry), posted by reference/pointer into that helper (60, = plain `if (posted)`), char flag (10), while loop (26); esc576: plain `if (posted)` re-tried (60), `posted == true` (64), `posted & (count > 0)` (86), `count <= 0 || !posted` early return (10), nested `if (count > 0) if (posted)` (10); best score 10)
// k1o 10 -> 3: `posted |= true` with a plain `if (posted)`: the read-modify-write keeps posted in memory and count in
// EBX, and the guard's jle goes to the pops as in the game. Left: `or byte [esp+0x12],1`, game `mov byte [esp+0x12],1`.
// 60 more forms (each switch arm setting posted, post / posted combined, nested loops, guards on i or count): none 0.
// w54a (cause of the 10): with `posted` declared after `count` and a plain `if (posted)` the structure is
// the game's exactly (one guard, its jle straight to the pops, no second test; 38) and only `posted` differs:
// ours holds it in DL (dead across every call, so VC enregisters it), the game keeps a stack byte [esp+0x12].
// A MATCH_VOLATILE posted at the top + plain test: the guard's jle goes to the posted test (25: volatile
// stops VC knowing posted == 0 on the no-loop path; so the game's byte is not volatile); volatile + the
// `count > 0 &&` test is the old 10. A forceinline helper with `if (count <= 0) return false;` (44), `char`
// posted (38), nested `if (count > 0) { for..; if (posted) .. }` (20/25). What makes VC keep a bool in memory
// (as the dead HasHeadset result byte [esp+0x13] is) is still unknown.
// f38t (10, unchanged; corrects w54a): `posted` is NOT volatile in the current source; it is a plain bool that VC
// spills to [esp+0x12] by itself, because the `count > 0 &&` test gives count one more use and with it EBX. With a
// plain `if (posted)` (60) posted takes BL for the whole function and count is the one spilled ([esp+0x14], frame
// 8): the remaining difference is a spill-priority choice between count and posted, not a memory-homed bool.
// Tried at 60: `int count;` declared before posted, the whole body as a forceinline helper returning posted with
// the timer store in the caller; `if (count <= 0) return;` before the loop 78 (posted still BL: not a plain
// reference count, the late `count > 0` use after the loop is what flips it). `i < g_netSession.m_numPlayers` with no local 41 (re-read after the calls, the
// harness callees are opaque; the game's single load into EBX could be an LTCG-hoisted global read).
// Per-frame voice chat upkeep: routes the voice to the TV speakers while no headset is plugged
// in (and back when one is), reports the talkers, cycles the voice mode on request and posts every
// player's voice state about once a second.
void CB3OnlineLobbyPage::Func_9FA60()
{
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    bool posted = false;                // the game keeps it in memory (a stack byte)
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
                // k3o: MATCH_VOLATILE: a plain `= true` puts posted in BL and count on the stack (60), `|= true` keeps
                // it in memory but stores with `or` (3); about 150 plain forms tried, none 0.
                *(MATCH_VOLATILE bool *)&posted = true;
            }
        }
    }
    if (posted)
        At<float>(0x139C) = g_timeNow;
}

// FUNCTION: 0x0009fc20 ?ShowRows@CB3OnlineLobbyPage@@QAEXXZ
// l2s 13 -> 0: text[] at function scope, every other local in one block, and the width summed inside that block. Without
// the volatile read of sz.x VC sinks the sum to its use behind the block, which keeps sz / out alive there, so the
// MaxF temporaries cannot take the block's slots (the game's reuse +0xC and +0x10). One vector is the origin
// argument and then the size (k3o).
// Back to the row list (state 1): closes the pop-up widgets and the heap block of the box widget, then
// shows the page number "20" in the title text and re-lays the box and the scroll bar out around it.
void CB3OnlineLobbyPage::ShowRows()
{
    m_state = 1;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        void *mem = g_widgetMgr.m_w4A10.Raw<void *>(0x14);
        g_widgetMgr.m_w4A10.m_active = false;
        if (mem) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, mem);
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    g_widgetMgr.m_w49D0.Func_ECA20(&kListAnchor, &g_fe_4A2FD0, &kListSize, &At<char>(0x60));
    char text[4];
    _snprintf(text, 3, "%d", (int)ceil(20.0));
    Utf8ToUnicode(text, m_title, 3);
    float w, h, iconHeight;
    {
        int unused = *(int *)((char *)g_widgetMgr.m_w49D0.m_0c + 0x38);
        CFeStyledCell *cell = &At<CFeStyledCell>(0xE90);
        const SOnlineIconCtx *ctx = (SOnlineIconCtx *)((char *)cell + 0x50);
        CVec2 sz(0.0f, 0.0f);           // the origin first, then the icon's size (one slot in the game, k3o)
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
    g_widgetMgr.m_w49D0.Func_ED6C0();
    g_widgetMgr.m_w6078.Init(&kOptionScrollAnchor, &kScrollBarPivot, &At<CFeListPos>(0x1280), krScrollBoxHeight);
}

// The buddy pop-up's panel (pivot 0x4A2FD8). g2: the two names were exchanged; SetupPanelEx 0xFAD30 takes the anchor in ESI, the size in ECX.
extern CVec2 g_fe_4A2FD8;                              // 0x004A2FD8 (0, 0)

// FUNCTION: 0x0009fe30 ?Func_9FE30@CB3OnlineLobbyPage@@
// (esc123: the late g_fe_56EB58 load and push came from the harness, which put the three pop-up
// float globals' addresses in an escape array, so ours treated them as aliased by the list stores;
// the game never takes their address.)
// Builds the in-game pop-up (state 3): closes the front end's other widgets, then lists the entries
// that apply to the joined game (the host-only ones first) and shows them in the pop-up menu.
void CB3OnlineLobbyPage::Func_9FE30()
{
    m_state = 0;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Func_F1DB0();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        void *sprite = g_widgetMgr.m_w4A10.Raw<void *>(0x14);
        g_widgetMgr.m_w4A10.m_active = false;
        if (sprite) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, sprite);
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);

    SLobbyGameInfo info;
    g_netSession.m_lobby.GetGameInfo(&info);
    m_count = 0;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CMenuItem *item;
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby)) {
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
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby)) {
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
        g_widgetMgr.m_w0AC4.Setup(krActionsXInPixels, krMenuY, krSmallMenuTextHeight, krSmallMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    else
        g_widgetMgr.m_w0AC4.Setup(krActionsXInPixels, krMenuY, krMenuTextHeight, krMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    CFeSpriteSetup *panel = g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60);
    int layer = g_widgetMgr.m_w0AC4.m_layer;
    if (!panel) {
        panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(g_widgetMgr.m_w0AC4.Raw<int>(0xA8), layer);
        g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60) = panel;
    }
    panel->SetupPanelEx(&kPopupAnchor, &g_fe_4A2FD8, &kPopupSize, 0x1F, 0);
}

// AddEntry as Func_A01F0 inlines it.
static __forceinline void OnlineAddItem(CB3OnlineLobbyPage *page, int text, int id, bool enabled)
{
    CMenuItem *item = &page->m_items[page->m_count];
    item->text = g_textBank->strings[text];
    item->enabled = enabled;
    item->highlight = false;
    page->m_ids[page->m_count] = id;
    page->m_count++;
}

// The same with the opposite flag: the entry is enabled when `off` is 0. The `char` parameter keeps the compare
// (`sete cl`) although the caller has just tested the byte.
static __forceinline void OnlineAddItemOff(CB3OnlineLobbyPage *page, int text, int id, char off)
{
    CMenuItem *item = &page->m_items[page->m_count];
    item->text = g_textBank->strings[text];
    item->enabled = off == 0;
    item->highlight = false;
    page->m_ids[page->m_count] = id;
    page->m_count++;
}

// FUNCTION: 0x000a01f0 ?Func_A01F0@CB3OnlineLobbyPage@@
// i2o 43 -> MATCH: three entries through the inline helpers above, the count in a byte local stored after `pos`, the
// panel's layer read before the test.
// Builds the pop-up for the chosen player (state 3): closes the front end's other widgets, queries the
// buddy roster for the player's name, lists the entries that apply (add buddy, ...) and shows them.
void CB3OnlineLobbyPage::Func_A01F0()
{
    m_state = 3;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Func_F1DB0();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        void *sprite = g_widgetMgr.m_w4A10.Raw<void *>(0x14);
        g_widgetMgr.m_w4A10.m_active = false;
        if (sprite) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, sprite);
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);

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
        g_widgetMgr.m_w0AC4.Setup(krActionsXInPixels, krMenuY, krSmallMenuTextHeight, krSmallMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    else
        g_widgetMgr.m_w0AC4.Setup(krActionsXInPixels, krMenuY, krMenuTextHeight, krMenuRowHeight, &list, m_items, true, krMenuTotalWidth, false);
    CFeSpriteSetup *panel = g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60);
    int layer = g_widgetMgr.m_w0AC4.m_layer;
    if (!panel) {
        panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(g_widgetMgr.m_w0AC4.Raw<int>(0xA8), layer);
        g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60) = panel;
    }
    panel->SetupPanelEx(&kPopupAnchor, &g_fe_4A2FD8, &kPopupSize, 0x1F, 0);
}

// Reports the player (its vtable slot 2: the lobby id) to the lobby with reason 3.
static __forceinline void NatReportPlayer(CNetPlayer *p)
{
    g_netSession.m_lobby.Func_1BC900(((PFN_PlayerSlot2)((void **)p->vtable)[2])(p), 3);
}

// FUNCTION: 0x000a05b0 ?UpdateNATData@CB3OnlineLobbyPage@@
// i2o 238 -> MATCH: the pair searches leave with `k = -1` and one report after both; the host test is IsSessionHost
// (net/sessionhost.h: its `if (==) return true; return false;` puts the compare after the first pair loop); the search
// with a second player reads +0x580/+0x5A0 of both (it read +0x500/+0x520 of `a` before: a behaviour bug).
// Earlier notes (w55a 302 -> 238): the player's two 8-int tables at +0x500 and +0x520 are INLINE arrays (`PlayerAt<int[8]>(a, 0x500)[k]`, game `lea edx,[ecx+0x520]; cmp [edx-0x20], ..; cmp [edx],4`), not pointers read from those offsets (a stale `PlayerAt<int *>`: it loaded `mov ecx,[esi+0x500]` per iteration; CNetPlayer in net/netsession_min.h still has pad500[0x80], merge item: declare int m_ids500[8] / m_state520[8]); the `isHost` ternary for the owner/host guard 241 (not kept); left: the else (host id) guard's early `pop..ret` sits in the middle of the pair loops in the game, the `push 3` before the i>j choice. Earlier notes: register homes and block layout: the game keeps this in EBP and the first player count in EBX (the re-read count in EDI), compares the state with an immediate 3 (ours hoists 3 into ESI and keeps this in EBX), and shares one `push 3` before the i>j choice; structure and calls agree; tried: CONV_STACK_THIS, who-pointer vs ternary slot-2 call, per-arm Func_1BC900 calls, found-flag vs break forms; esc213: AllPeersReady pinned (__stdcall) and SendPlayerList's dummy dropped (p=EDX) in the driver: 330 -> 302; left: the second loop's `!= 3` hoisted into EDX in ours and the g_fe_5A375A/host-id block order; best score 302)
// Per-frame NAT check of the lobby: sends every player the player list, notes (+0x13A4) whether
// all are ready, and when this machine is the host and not everyone is, reports every pair of
// players that has no confirmed link yet to the lobby.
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
        if (p && p->m_4F0 != 3) {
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
    if (!lobby->IsConnected() && !g_fe_5A3759)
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
// (formerly NONMATCHING 49; esc213: the head's lobby info and case 5's params are locals of disjoint
// blocks (they share the frame's bottom slot, the 4 spare bytes above), not one union; the kick
// prompt is one inline FeSetPrompt per owner arm, tail-merged)
// The pop-up list's input: up / down move the selection, accept runs the chosen entry (join, ask a
// confirmation about the game's settings, cycle the voice mode, ...); also the kick prompt request.
void CB3OnlineLobbyPage::UpdateNormalPageMode()
{
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    CLobbyClient *lobby = &g_netSession.m_lobby;
    {
        SLobbyGameInfo info;
        lobby->CLobbyClient::GetGameInfo(&info);
    }
    CFeListPos &list = At<CFeListPos>(0x1284);
    if (input->m_28 != 0) {
        unsigned short pos = list.pos;
        if (pos != 0) {
            list.pos = pos - 1;
            return;
        }
    }
    if (input->m_34 != 0) {
        unsigned short pos = list.pos;
        if (pos + 1 < list.count) {
            list.pos = pos + 1;
            return;
        }
    }
    if (OnlineConfirmPressed()) {
        unsigned short pos = list.pos;
        if (!m_items[pos].enabled) {
            g_sfx.Func_141440();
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
                // Kick prompt: one inline FeSetPrompt per owner arm, tail-merged by c2 (esc213: 49 -> 5).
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
    if (input->m_58 != 0 && lobby->GetRequestStatus() == 2)
        ShowRows();
}
bool OnlineConfirmPressed();

// FUNCTION: 0x000a0bf0 ?UpdateSelectPlayerPageMode@CB3OnlineLobbyPage@@ (MATCH m1p 2 -> 0: the else arm's sum behind a ternary with equal arms (rule 24 of wave i). Before: the else arm's 16-bit sum is `add ecx,edx` (sel's register) in the game, ours `add edx,ecx`; esc213: the 0x1282 count store after the if/else (hoisted back by c2) gave the game's `lea edx,[eax-1]` (7 -> 2); tried at 2: top+sel / ushort casts / sel += top / CFeListPos reference / count <= sum / ternary (12) / one local v (9-12) / m_top or At<>(4) re-read (6-14) / top declared first (4); esc576: `<` with the arms swapped (21), `sel + (unsigned short)top`, `s = sel; s += top`, count declared first, `&& this` (all 2), int sel (13), m_top direct (14), sel by reference (6), permuter 600 s mix (2); class: commutative-add destination tie; best score 2)
// k2o (2, unchanged): 14 forms with the position set through an inline member or helper.
// w54a: also tried `short sel` (5: movsx), still 2.
// f38t (2, unchanged): `sel = sel + top; m_1280 = sel` in the else arm, an `int pos = sel + top` local for the test
// with `top + sel` stored: both 2. Both arms store DX in ours (one value web for the two stores); the game's else arm
// stores CX.
// The player list's input: the active player's up / down move the selection (scrolling the window
// at the ends), accept copies the chosen player's name and runs the pop-up; also the host's
// kick prompt and the page footer.
void CB3OnlineLobbyPage::UpdateSelectPlayerPageMode()
{
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    if (!g_widgetMgr.m_w4A10.m_active) {
        C_vt_003AB590 &w = g_widgetMgr.m_w4A10;
        g_widgetMgr.m_w4A10.m_active = true;
        w.Raw<bool>(0xB) = false;
        w.Raw<void *>(0xC) = &At<unsigned short>(4);
        w.Raw<int>(0x18) = -1;
        w.Raw<int>(0x1C) = 1;
        w.Raw<void *>(0x10) = g_widgetMgr.m_w49D0.Raw<void *>(0xC);
    }
    int total = g_fe_4A1D4C + g_netSession.m_numPlayers;    // g1: the game's load order (0xA0C4A)
    if (input->m_28 != 0) {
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
            g_sfx.Func_141400();
            m_top--;
            RebuildList();
        }
    }
    if (input->m_34 != 0) {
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
            g_sfx.Func_141400();
            m_top++;
            RebuildList();
        }
    } else if (OnlineConfirmPressed()) {
        CNetPlayer *player = g_netSession.m_players[At<unsigned short>(4) + m_top];
        g_sfx.Func_141440();
        if (player)
            strncpy(&At<char>(0x50), &PlayerAt<char>(player, 0x4B8), 0x10);
        else
            strncpy(&At<char>(0x50), (const char *)&g_localPlayerKey, 0x10);
        Func_A01F0();
    }
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (input->m_58 != 0 && lobby->GetRequestStatus() == 2) {
        m_state = 9;
        if (g_netSession.IsGameOwner() == true)
            FeSetPrompt(7, g_textBank->strings[0x64], 5, false);
        else
            FeSetPrompt(7, g_textBank->strings[0x3A1], 5, false);
    } else if (input->m_88 != 0) {
        Func_9FE30();
    }
    unsigned short sel = At<unsigned short>(4);
    int top = m_top;
    int count = At<int>(0x1388);
    // esc213: the count store comes after the clamp (keeps count live across it: `lea edx,[eax-1]`);
    // c2 hoists the identical store above the branch.
    if (sel + top >= count)
        At<unsigned short>(0x1280) = (unsigned short)(count - 1);
    else
        // m1p: the ternary decides nothing (equal arms, no memory read) and leaves no instruction; it only makes the sum
        // use sel's register as in the original.
        At<unsigned short>(0x1280) = input ? (unsigned short)(sel + top) : (unsigned short)(sel + top);
    At<unsigned short>(0x1282) = (unsigned short)count;
}
bool OnlineConfirmPressed();

void PromptCallbackA(char flag, void *user);        // 0xADF10 (src/frontend/online/C_vt_003AC0F0.cpp)

// FUNCTION: 0x000a0ea0 ?UpdateBuddyDetailsPageMode@CB3OnlineLobbyPage@@
// The buddy details page's input (state at +0x50 is the buddy name): up / down move the selection,
// accept runs the entry (block the buddy, report text, game-parameter prompts, ...).
void CB3OnlineLobbyPage::UpdateBuddyDetailsPageMode()
{
    SLobbyGameParams params;
    COnlinePlayerInput *input = &g_onlinePlayers[g_onlineActivePlayer];
    if (At<char>(0x50)) {
        CFeListPos &list = At<CFeListPos>(0x1284);
        if (input->m_28 != 0) {
            unsigned short pos = list.pos;
            if (pos != 0) {
                list.pos = pos - 1;
                return;
            }
        }
        if (input->m_34 != 0) {
            unsigned short pos = list.pos;
            if (pos + 1 < list.count) {
                list.pos = pos + 1;
                return;
            }
        }
        if (OnlineConfirmPressed()) {
            if (!m_items[list.pos].enabled) {
                g_sfx.Func_141440();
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
                    g_widgetMgr.m_w0F40.Func_CDDD0(true, 1);
                    g_widgetMgr.m_w0F40.Func_D0120(0x27E);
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
        if (input->m_58 == 0)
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
        g_widgetMgr.m_w0E70.Func_CCC90();
        ShowRows();
        g_sfx.Func_141440();
    }
}

// FUNCTION: 0x000a1250 ?UpdateBuddyBanningMode@CB3OnlineLobbyPage@@
// State 5 (a request prompt is up): accepting it sends the request for the name at +0x50 (the
// result prompt is shown by the buddy callback); back returns to the rows, any answer 0 reshows
// them. The start-cue helper of CSfxPlayer is expanded in the accept arm.
void CB3OnlineLobbyPage::UpdateBuddyBanningMode()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, !OnlineIsController());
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
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x4A];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
        }
    } else if (result == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_sfx.Func_141440();
        ShowRows();
    } else if (result == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 3;
        g_sfx.Func_141480();
    }
}

// FUNCTION: 0x000a1450 ?Func_A1450@CB3OnlineLobbyPage@@
// Polls the prompt: answered 4 rebuilds the rows (and hands the lobby the game record), answered 5
// goes back to state 3.
void CB3OnlineLobbyPage::Func_A1450()
{
    bool controller = OnlineIsController();
    int answer = g_widgetMgr.m_w0E70.Poll(0, !controller);
    if (answer == 4) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_netSession.m_lobby.Func_1BC900((char *)this + 0x50, 0);
        ShowRows();
        PlayFeStartSound();
    } else if (answer == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 3;
        g_sfx.Func_141480();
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
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby)) {
        if (player->m_7C != 0 && At<char>(0x13A5) != 0 && At<char>(0x13A4) != 0 &&
            g_netSession.m_numPlayers > 1 && m_state != 0xC && m_state != 0xE && m_state != 0xD) {
            g_netSession.m_lobby.LockGame();
            m_state = 0x11;
        }
    }
    if ((g_netSession.m_lobby.m_game->m_sysFlags & 0x80000) != 0 && m_state != 0xC &&
        m_state != 0xE && m_state != 0xD) {
        g_fe_463B0C = At<int>(5000);
        g_netSession.Func_FD6B0();
        g_fe_5A3740 = g_netSession.m_lobby.GetHostPlayerId();
        OnlineLoadGameInfo();
        m_state = 0xB;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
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

// SetRowBars(row, -1) as ClearRow, UpdateLatency and RebuildList inline it. A call-free forceinline helper,
// so the CVec4 does not count as the caller's own aligned object (esc198, R11: SetRowStyle /
// SetPlayerHeadsetStatus / CheckCarClassLimit keep their register params; written out they lose their MATCH).
// i2o: every store computes its own address (no `bar` / `r` pointer local) and the clears come first in the
// source: that puts the clears after the colour build.
// i9o: the colour comes from a helper that returns it by value; with a local built in place `shl eax,4` slips
// below the first three component stores (ClearRow 8 -> 0, UpdateLatency 8 -> 0, RebuildList 10 -> 2).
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

// FUNCTION: 0x000a16e0 ?UpdateLatency@CB3OnlineLobbyPage@@ (MATCH i9o, 8 -> 0: OnlineNoBars takes black by value from
// OnlineBlack(). Older: esc337 26 -> 14: the no-player tail is
// SetRowBars(row, -1) through the shared OnlineNoBars helper; tried: bar offset first / `(row*5)<<4` helper (worse),
// level as one expression with `sum +=` (worse); esc259 56 -> 26 with ddc's body (8 moved rows left, no register or operand diffs); earlier: depends on SetRowBars' convention (level=ESI in the game); loop/count/divide structure and the inlined SetRowBars(row,-1) tail match, but we keep `this` and the float constants in registers across the calls (the game reloads `this` from [ebp+8] and the constants each time) and the inlined tail copies the colour with four integer moves instead of movaps)
// w54a: same `shl eax,4` residue as ClearRow; `int off = row * 0x50` first and a `char *r` row pointer in
// OnlineClearBars changed nothing (VC re-schedules both to the same order).
// Refreshes the signal bars of the player rows from each player's lag (60..500 ms mapped to 4..0)
// and of the own row from their mean; without players the own row has none.
void CB3OnlineLobbyPage::UpdateLatency()
{
    CONV_STACK_THIS();
    float sum = 0.0f;
    int n = g_netSession.m_numPlayers;
    for (int i = 0; i < n; i++) {
        CNetPlayer *player = g_netSession.m_players[i] ? g_netSession.m_players[i] : 0;     // i8a's form (14 -> 8)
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
    int answer = g_widgetMgr.m_w0E70.Poll(0, !controller);
    if (answer == 4) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(0, g_textBank->strings[0x3A2], 0xF, false);
        m_state = 10;
        g_netSession.m_lobby.Func_1BAF70();
        PlayFeStartSound();
    } else if (answer == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        ShowRows();
        g_sfx.Func_141480();
    }
}

// FUNCTION: 0x000a19b0 ?OnlineCheckLobbyReady@@
// Polls the prompt and, once it is answered and the lobby request is done (2), leaves the screen
// with result 0x1E.
void OnlineCheckLobbyReady()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    bool controller = OnlineIsController();
    if (g_widgetMgr.m_w0E70.Poll(0, !controller) == 0 && lobby->GetRequestStatus() == 2) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_feFade.m_result = 0x1E;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        g_sfx.Func_141440();
    }
}

// FUNCTION: 0x000a1ab0 ?Slot1@CB3OnlineLobbyPage@@
// Slot 1: forgets the lobby client's buddy callback.
void CB3OnlineLobbyPage::Slot1()
{
    g_netSession.m_lobby.m_buddyCb[0] = 0;
    g_netSession.m_lobby.m_buddyCb[1] = 0;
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
#define g_fe_464618 IN_OBJECT(g_carSlots, 0x600, int *)  // 0x00464618 (= g_carSlots+0x600; TODO(merge): a member of g_carSlots)

// The icon UV rectangle as four dword copies (a whole CFeUVRect assignment compiles to a `lea` pointer copy; w34a).
// i6o: the four CVec2 references are what lets VC move the stores past the next vector (0xA1AC0 63 -> 0 against
// a helper taking the two rectangles).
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
struct SLobbyBar { SLobbyIcon icon; CVec2 pivot40; int m_48; int pad4c; };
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

// FUNCTION: 0x000a1ac0 ?Func_A1AC0@CB3OnlineLobbyPage@@ (i6o MATCH 518 -> 0: the row records as arrays of typed structs (base registers of the strength-reduced loop), the widths written cell by cell in memory order, `int` counters, the grid through its full path instead of a reference, CopyUV on component references. Older: &g_fontSmall escaped in the driver)
// Lays the screen out: the list widget parameters at +0x60..+0x118, the cell sprites (text at +0x750/+0x7A0,
// icons from +0x890) and the six rows' sprite records (+0x390.., +0x7E0.., +0xA10.., +0x1100.., +0xF20..),
// then the 7x6 grid of column callbacks at +0x11C.
// i2o (values found by i3n, read again at 0xA200E..0xA2099, one push deep before the `add esp,4` at 0xA20A7): the row
// pivot +0x580 is (1, 0) and the icon sizes +0x7E8 / +0xA20 / +0xA60 / +0xAA0 are 42x21, 13x15, 10x16, 21x16.
void CB3OnlineLobbyPage::Func_A1AC0()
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
        RawAt<int>(this, 0x8C0 + 0x40 * i) = (int)g_feTexture46469C;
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
    RawAt<int>(this, 0xF10) = (int)g_feTexture46469C;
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
        VIEW->icons[r].i[0].tex = (void *)g_feTexture46469C;
        CopyUV(VIEW->icons[r].i[0].uv, g_iconRects[5]);
        VIEW->icons[r].i[0].pivot = CVec2(0.5f, 0.5f);
        VIEW->icons[r].i[1].size = CVec2(10.0f, 16.0f);
        VIEW->icons[r].i[1].colour = g_feFade.colour;
        VIEW->icons[r].i[1].tex = (void *)g_feTexture46469C;
        CopyUV(VIEW->icons[r].i[1].uv, g_iconRects[6]);
        VIEW->icons[r].i[1].pivot = CVec2(0.5f, 0.5f);
        VIEW->icons[r].i[2].size = CVec2(21.0f, 16.0f);
        VIEW->icons[r].i[2].colour = g_feFade.colour;
        VIEW->icons[r].i[2].tex = (void *)g_feTexture46469C;
        CopyUV(VIEW->icons[r].i[2].uv, g_iconRects[4]);
        VIEW->icons[r].i[2].pivot = CVec2(0.5f, 0.5f);
        VIEW->arrow[r].size = CVec2(20.0f, 22.0f);
        VIEW->arrow[r].colour = g_feFade.m_white;
        VIEW->arrow[r].tex = *(void **)&g_fe_464618;
        CopyUV(VIEW->arrow[r].uv, g_iconRects[0]);
        VIEW->arrow[r].pivot = CVec2(0.5f, 0.5f);
        VIEW->bar[r].icon.size = CVec2(krBarIconWidth, krBarIconHeight);
        VIEW->bar[r].icon.colour = g_feFade.colour;
        VIEW->bar[r].icon.tex = (void *)g_feTexture46469C;
        CopyUV(VIEW->bar[r].icon.uv, g_iconRects[7]);
        VIEW->bar[r].icon.pivot = CVec2(0.0f, 0.0f);
        VIEW->bar[r].pivot40 = CVec2(0.5f, 0.5f);
        VIEW->bar[r].m_48 = 0;
    }

    // The 7x6 grid of column callbacks. `col` is the full path on purpose: a reference is computed once per pass.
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

// The game calls CVec4::operator= (0x116A0) out of line for most row colours: inlined from an
// inline_depth(1) caller, this wrapper keeps the operator one level down as a call (esc254 from ddc).
#pragma inline_depth(0)
static __forceinline void OnlineCopyColour(CVec4 *dst, const CVec4 &src)
{
    *dst = src;
}
#pragma inline_depth()

// FUNCTION: 0x000a2640 ?SetRowLabel@CB3OnlineLobbyPage@@
// esc375: matches with the four out-of-line colour copies through the forceinline, inline_depth(0)
// OnlineCopyColour (plain `inline` left one copy as an out-of-line OnlineCopyColour: 17) and plain `=` for
// g_feRowColours[0]/[2]; RebuildList's inlined flagB=false call is written out (LobbySetRowLabelOff, plain
// copies as the game expands them there), else it costs 0xA3460 68 points. Earlier notes: (convention and prologue match (this=EDI, name=EDX, flagB=BL, flagA on the stack, ret 4) and so does the first colour arm; in the other five colour copies the game inlines operator= only for g_feRowColours[0] and [2] and calls 0x116A0 for the rest, we inline all but one; tried: shared vs per-arm destination reference, named globals vs (&g_feFade.colour)[n], const rows, flagB-outer, pointer select, dummy copies)
// Sets the label of the visible row `row` to `name` and its colour: the highlighted row of the
// list state, else by `flagA` (marked) and `flagB` (own).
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
                At<CVec4>(0x390 + row * 0x50).v = g_feRowColours[2].v;      // (i7o) `.v`: `=` stays a call in the link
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

// esc375: SetRowLabel(row, name, flagA, false) as RebuildList 0xA3460 inlines it: there the game expands every
// colour copy (movaps), while SetRowLabel's own body calls operator= for four of its six (OnlineCopyColour).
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

// esc600: IntToWStr written in an inline candidate. SetPlayerHeadsetStatus's CVec4 colour copies (by-value
// operator= temporaries) make it a 16-class holder; its direct IntToWStr call took IntToWStr's dst out of EAX for
// the whole program (sublink string_001 + this TU: dst on the stack; the game keeps EAX). Same rule as worldtime's
// RaceMsgDigits (esc598, esc568).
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

// SetRowStyle(row, 0) as ClearRow inlines it (SetRowStyle itself is called out of line everywhere else, i2o).
static __forceinline void OnlineClearStyle(CB3OnlineLobbyPage *s, int row)
{
    if (row >= s->m_top && (row -= s->m_top) < ONLINE_VISIBLE_ROWS) {
        s->m_rows[row].m_draw = 0;
        s->m_rows[row].m_drawText = 0;
        s->m_rows[row].m_ctx = (char *)s + row * 0xC0 + 0xA10;
    }
}

// FUNCTION: 0x000a2c20 ?ClearRow@CB3OnlineLobbyPage@@ (MATCH i9o, 8 -> 0: OnlineNoBars takes black by value from OnlineBlack(). Older: esc301 24 -> 12: SetRowBars(row, -1) through the call-free OnlineClearBars helper (colour built first, `.v` copy) puts the callback clears after the colour build; written out in ClearRow's body the CVec4 is ClearRow's own aligned object and SetRowStyle 0xA28F0 / SetPlayerHeadsetStatus 0xA2760 lose their MATCH (esc198); left: `shl eax,4` of row*0x50 scheduled after the lea ecx (game right after lea eax*5) and ECX/EAX swapped in the final flag clears; tried: bar pointer first (35), flag stores swapped (19), the flags as a SetRowBlocked-style helper (12, reverted); earlier, best 24 (esc254 from ddc, was 67): SetRowLabel written out with the colour copy through the inline_depth(0) OnlineCopyColour wrapper under inline_depth(1) gives the game's one operator= call; left: SetRowBars' +0x1A0/+0x1A4 stores scheduled before the colour build (game after) and ECX/EAX swapped in the flag clears (pointer-copy form same 24))
// f38w (12, unchanged): the two clears at the end are the row's draw callbacks (the pair RebuildList sets to
// DrawFeIcon / FeDrawIconTextAt), typed void * now; `row * 0x48 + K` operand order 12; one 64-bit store of 0 over
// both 17 (a single lea: the game's two index forms, row*9 and row*9+0x2d, mean two separate stores).
// Empties the row `row`: no label, value, icon, bars or draw callbacks (the helpers above, inlined
// with constant arguments), and its two flags cleared.
// The game calls CVec4::operator= (0x116A0) out of line for the label colour: OnlineCopyColour (above
// SetRowLabel) keeps the operator one level down as a call (esc254 from ddc).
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

// FUNCTION: 0x000a2dc0 ?Func_A2DC0@CB3OnlineLobbyPage@@
// The text entry was confirmed. State 2: the typed line goes out as a lobby chat message (an empty
// line just closes the pop-up). State 5: the line is sent as a buddy message to the name at +0x50
// (state 6) and the result prompt is shown; an empty line returns to the rows.
void CB3OnlineLobbyPage::Func_A2DC0()
{
    char chat[0x80];
    char text[200];
    if (m_state == 2) {
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            ClosePopup();
        }
    } else if (m_state == 5) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, text, 200);
            m_state = 6;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, &At<char>(0x50), text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_w4BF0.Func_BC490(text);
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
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
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        ShowRows();
    } else if (m_state == 5) {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    }
}

// FUNCTION: 0x000a3000 ?ShowDetail@CB3OnlineLobbyPage@@
// Pad + non-tail last call: Func_CDDD0 0xCDDD0 is a W (8-aligned) callee; its harness stand-in needs ALIGN_NEED.
// State 1 to 2: opens the detail panel and closes the list widgets.
void CB3OnlineLobbyPage::ShowDetail()
{
    if (m_state == 1) {
        CB3OnScreenKeyboardComponent &panel = g_widgetMgr.m_w0F40;
        m_state = 2;
        panel.Func_CDDD0(true, 1);
        panel.Raw<int>(0x3208) = 0x27E;
        panel.Func_CED80B(panel.Raw<bool>(0x18) ^ panel.Raw<bool>(0x19), panel.Raw<bool>(0x1A),
                         panel.Raw<bool>(0x1B));
        panel.Raw<int>(0x320C) = 0x40;
        g_widgetMgr.m_w49D0.Func_ED140();
        FeReleaseBlockWidget(g_widgetMgr.m_w4A10);
        if (g_widgetMgr.m_w0AC4.m_active)
            g_widgetMgr.m_w0AC4.Func_F1DB0();
        if (g_widgetMgr.m_w6078.m_active)
            g_widgetMgr.m_w6078.Release();
    }
}

// FUNCTION: 0x000a30d0 ?UpdateHints@CB3OnlineLobbyPage@@ (i5o MATCH 172 -> 0: the prompt mask is one unsigned __int64
// changed in place, no halves; `(state == 0 && !enabled) || state != 0` gives the second m_state test; the status in an int
// before the compare; one idx for both branches (the old draft's `goto refresh` jumped into a second, unset idx); the
// active branch goes straight to the release.)
// Older notes: (NONMATCHING 172; w55a 191 -> 172: the two flag words are the halves of the 64-bit prompt mask the function ends by passing (`push ebx(hi); push ecx(lo)` to Func_D4700), so they are one SHintFlags union (a, b) and the tail passes `flags.mask`; the frame becomes the game's 0x40+ layout with b in memory at +0x14. Still left: the game keeps b in EBX and a (with `mov [esp+0x10],0x104; mov edi,[esp+0x10]`, i.e. a memory-homed word) at [esp+0x10]; ours keeps a in EBX and b in memory; a plain `unsigned __int64 flags` with `flags.mask = 0` / `= 0x104` puts both halves in memory (178). Earlier notes: register homes and frame: the game keeps this in EBP, flagsB in EBX and base in EDI, flagsA at [esp+0x10] and kind in the dead `this` argument slot (frame 0x48, the 0x3C-byte lobby info above 12 spare bytes); ours puts flagsA in EBX/EBP and frames 0x3C-0x44, so the registers, the status==2 compare (game: xor edx,edx / sete dl / cmp ecx,edx; ours bool or sbb idiom) and the extra test al,al after the entry test differ; structure, calls and conventions agree; tried: separate base local, volatile flagsA/kind (slots swapped, frame 0x40), unsigned short selector, bool vs int locked, one EDC70 call per arm. esc163: ALIGN_NEED() in the Func_D4700 stand-in (callsiteaudit alignfix `callee`; its plain callers 0x70400/0x70ED0 pad for it) gives the game's entry pushes, 248 -> 218; the status==2 compare written inline twice (`enabled == (GetRequestStatus() == 2)`, then SetItemDisabled(idx, GetRequestStatus() == 2)) gives the game's sete form, 203. Left: the frame (0x48 vs 0x40: kind in the dead `this` slot, flagsA at [esp+0x10]) and the selector test (game: m_state, enabled, then m_state again, `test al,al; je` to the m_state == 1 test); best score 203; esc417: CONV_STACK_THIS dropped (this stays on the stack anyway; the dead asm pinned its slot, without it ours reuses the dead this slot for a local like the game, which puts kind there; ours puts flagsB): 191; condition forms (bool flag, triple test, nested, `en` set under if then `!en || m_state`) 191, int en 186 (not kept))
// Chooses the button hints (a 64-bit button mask and a caption kind) for the lobby's state and shows them on the hint
// widget at g_widgetMgr+0xD80 (rebuilt only when they changed); in a game with two or more players the host
// also gets the "start" caption and the Start entry enabled or disabled by the countdown (+0xC).
void CB3OnlineLobbyPage::UpdateHints()
{
    SLobbyGameInfo info;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->CLobbyClient::GetGameInfo(&info);
    if (g_widgetMgr.m_w0E70.m_active)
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
            if (lobby->GetRequestStatus() == 2)
                mask |= 1;
        } else {
            if (m_state == 0) {
                int item = FindEntry(6);
                if (item != -1) {
                    int status = lobby->GetRequestStatus();
                    if (m_items[item].enabled == (status == 2))
                        g_widgetMgr.m_w0AC4.SetItemDisabled(item, lobby->GetRequestStatus() == 2);
                }
            }
            mask |= 1;
        }
    }
    int idx;        // one variable: `refresh` is reached from both branches
    if (RawAt<char>(this, 0x13A5) && RawAt<char>(this, 0x13A4) && g_netSession.IsGameOwner() &&
        g_netSession.m_numPlayers > 1 && !(lobby->m_game->m_sysFlags & 0x80000) && RawAt<char>(this, 0x13A6) &&
        m_state != 0xC && m_state != 0xE && m_state != 0xD) {
        mask |= 0x400;
        g_widgetMgr.m_w4A30.Func_EDC70(&kHintPosition, &kHintPivot, 0xBEE, 28.0f);
        idx = FindEntry(0);
        if (idx != -1) {
            bool enabled = m_items[idx].enabled;
            if (enabled && m_state == 0 && RawAt<float>(this, 0xC) > krHintDelay) {
                g_widgetMgr.m_w0AC4.Items()[idx].enabled = false;
                goto refresh;
            }
            if (krHintDelay > RawAt<float>(this, 0xC) && m_state == 0 && !enabled) {
                g_widgetMgr.m_w0AC4.Items()[idx].enabled = true;
                goto refresh;
            }
        }
    } else if (g_netSession.IsGameOwner()) {
        if (g_netSession.m_numPlayers >= 2 && !RawAt<char>(this, 0x13AB))
            g_widgetMgr.m_w4A30.Func_EDC70(&kHintPosition, &kHintPivot, 0xC19, 28.0f);
        else if (g_netSession.m_numPlayers >= 2 && !RawAt<char>(this, 0x13AA))
            g_widgetMgr.m_w4A30.Func_EDC70(&kHintPosition, &kHintPivot, 0xC1A, 28.0f);
        else
            g_widgetMgr.m_w4A30.Func_EDC70(&kHintPosition, &kHintPivot, 0xBFF, 28.0f);
        idx = FindEntry(0);
        if (idx != -1 && !m_items[idx].enabled && m_state == 0) {
            g_widgetMgr.m_w0AC4.Items()[idx].enabled = true;
        refresh:
            g_widgetMgr.m_w0AC4.RefreshItem(idx, g_widgetMgr.m_w0AC4.Selected() == idx, g_widgetMgr.m_w0AC4.Width());
        }
    }
    {
        CB3PromptsComponent *hint = &g_widgetMgr.m_w0D80;
        if (hint->m_active) {
            if (RawAt<unsigned __int64>(hint, 0x10) == mask && RawAt<int>(hint, 0x18) == kind)
                return;
        } else {
            hint->Func_D4700(0, 3);
            if (!hint->m_active)
                goto show;
        }
        {
            CFeWidget *w = hint;
            w->Release();
        }
    show:
        hint->Func_D4700(mask, kind);
    }
}

// FUNCTION: 0x000a3420 ?ScrollBack@CB3OnlineLobbyPage@@
// Scrolls the list back up while fewer than a full page of rows would be shown.
void CB3OnlineLobbyPage::ScrollBack()
{
    int total = g_fe_4A1D4C + g_netSession.m_numPlayers;   // esc62: the game loads 0x4A1D4C first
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

// m4p (2): clamp helper and block pointer forms, 19, 2-12.
// m12l (2): 32 forms: the clamp written out, equal arms 2-16; the block pointer read before the store 11.
// m10l (2): the block pointer or the cursor copied out with memcpy: 2; 6 forms.
// FUNCTION: 0x000a3460 ?RebuildList@CB3OnlineLobbyPage@@ (MATCH m13l 2 -> 0: the clamped cursor kept busy up to the next load, see
// `cur ? m_top : m_top`. i9o 10 -> 2: black by value (OnlineBlack). i2o 399 -> 10: SetRowStyle not `inline` (called at all four
// sites, as in the game), the player loop bottom-tested with its counter in memory, the slot search / count clamp / buddy cell /
// BuddyApiFind call in inline helpers (each arm then computes its own cell addresses), the found-slot arm first, the cursor sum in
// one local)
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
    if (m_state == 1 && g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED6C0();
    OnlineSetCountMin1(&At<unsigned short>(0x1280), At<int>(0x1388));
    if (At<int>(0x1388) == 0) {
        if (m_state == 1) {
            if (g_widgetMgr.m_w4A10.m_active) {
                void *mem = g_widgetMgr.m_w4A10.Raw<void *>(0x14);
                g_widgetMgr.m_w4A10.m_active = false;
                if (mem) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, mem);
                    g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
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
            C_vt_003AB590 &w = g_widgetMgr.m_w4A10;
            void *block = g_widgetMgr.m_w49D0.Raw<void *>(0xC);
            g_widgetMgr.m_w4A10.m_active = true;
            w.Raw<bool>(0xB) = false;
            w.Raw<void *>(0xC) = p;
            w.Raw<int>(0x18) = -1;
            w.Raw<int>(0x1C) = 1;
            w.Raw<void *>(0x10) = block;
            // m13l: the ternary decides nothing (equal arms) and leaves no instruction; it keeps `cur` in ECX up to here, so
            // the block pointer above takes EDX as in the original.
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
    g_fe_463B00 = info.m_mode;
    g_tourTrack = track.id;
    g_fe_463C65 = info.m_ranked == 1;
    if (g_game.trackList.IsEnabled(track.id) && (info.m_mode == 0 || info.m_mode == 1)) {
        g_fe_4D4B34 = 1;
        return;
    }
    g_fe_4D4B34 = info.m_1f;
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
    return *(volatile int *)&id;   // only-matching form: the game reloads the id's low word from its slot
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
    if (g_fe_5A3759)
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

// Appends `text` to the 0x100-character info line (its parameter temporaries matter below).
static __forceinline UTF16 *AppendText(UTF16 *p, const UTF16 *text)
{
    return WStrNCat(p, 0x100, text);
}

// Appends the vehicle limit's line. The empty string and the text pointer are one 0x40-byte record, the size of
// SLobbyGameInfo: VC shares a slot only between blocks' objects of about the same size.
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

// FUNCTION: 0x000a3d80 ?BuildGameOptionsText@CB3OnlineLobbyPage@@ (k1o MATCH 54 -> 0. The harness GetGameInfo let `info`
// escape (CONV_STACK on its pointer): that hid every other difference. Then: the vehicle's text id in one variable with the
// table read once behind the if / else (VC copies the read into both arms), the first three appends through an inline
// AppendText (WStrNCat directly puts `this` in ESI and caches m_trackLo in EBX), the lap condition as one test.
// i5o 300 -> 66: SetText 0xCAD00's stand-in
// is an 8-aligned callee (the call-by-call `add esp,4` is the alignment mode, not a source form); the record in its own block
// shares its slot with the limit line's 0x40-byte { empty, text } (the 0x80 buffer is separate); each WStrNCat whole in its
// arm; the limit test is signed.)
// Older notes: (NONMATCHING 300; w55a: the real WStrNCat body (string_001.cpp) instead of the opaque stand-in in the harness: same 300, per-call `add esp,4` unchanged (stand-in restored); register homes now follow the game (esc50: this in EBX reloaded after WStrFormat, constant 0 in EBP from the real WStrFormat arg4=EBX plus the zero-filled space[4]; frame 0x148); left: every local sits 4 bytes higher than the game's, the game pops cdecl args after every WStrNCat (ours batches add esp,8) and hoists the common push 0x100 above the first branch; tried: lazy CgsID construction, ternary on string pointers, early vs late info reads; esc157: the game's limit block is the esc155 struct { empty[0x1E] [esp+0x18]; name [esp+0x54]; buf[0x80] } overlapping `info` (frame 0x148 = 0x140 + space), but per-arm or function-scope struct, with `info` in its own block, all score the same (306 in tryfn context) with frame 0x184: the harness WStrFormat takes dst/fmt differently here, fix that first; esc170: WStrFormat's arg4 is EBX in ours too (no R11 symptom). Ours tail-merges the two limit arms into one WStrFormat call (264 insns vs 286), the game keeps both (text in ECX vs EAX); the esc155 struct with fmt read first in both arms 314 (more merging), with the WStrFormat1 wrapper 314, WStrNCat through a forceinline wrapper (to get the game's per-call `add esp,4`) 300; best score 300)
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
            int id = FindVehicleIndex(InfoId(info.m_eventLo, info.m_eventHi));
            if (id >= 0)
                id += 0x5AD;
            else
                id = 0x47B;     // "unknown"
            p = WStrNCat(p, 0x100, g_textBank->strings[id]);
        }
        p = WStrNCat(p, 0x100, g_textBank->strings[0xE9C / 4]);
        bool trackEnabled = g_game.trackList.IsEnabled(InfoId(info.m_trackLo, info.m_trackHi));
        if ((!trackEnabled || (mode != 0 && mode != 1)) && mode != 2) {
            unsigned char count = info.m_1f;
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
    g_widgetMgr.m_w0D08.SetText(At<UTF16 *>(0x1384), false, false, krPopupTop);
}

// FUNCTION: 0x000a41b0 ?OnlineConfirmPressed@@
// Confirm button for the lobby: the "select" input when the pad may act on the session (connected
// or in a game, and the host or the owner), else the plain accept input.
bool OnlineConfirmPressed()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        return g_game.input.MenuSelect(0);
    return g_game.input.MenuAccept(0);
}

// FUNCTION: 0x000a4220 ?OnlineArrowsDraw@@YAXPBUCVec2@@0HPBUSOnlineTint@@@Z
// m14s 18 -> MATCH: the slots tell the scopes. In the second centre the product temporary keeps off `at` (0x20): `at` is the first
// arrow's variable, whose address has escaped by then; in the second placement 0x20 is free again: the block of `at` ends behind
// the second SetImage, so spr and out belong to the function. First product: m9l's form.
// i4o 266 -> 18: `at` is the centre moved in place (`at.x -= 9; at.x -= 1` / `at.x += 10`); the ic stores in the game's order.
// w55a: 418 -> 308 with the placement written as DrawFeIcon (0x1C4320, MATCH) does: `out` is a copy of the sprite's
// pos/size/colour, then transformed in place (`scaled = out.pos * tint->size; out.pos = scaled + tint->pos`,
// `out.colour = Vec4Min(out.colour * tint->colour, one)`; the game's `movaps [0x40], xmm0` is that copy of the colour);
// 308 -> 287 with each SOnlineIconCtx in a block closed after SetImage, next to `CFeSprite spr` (the game's slot order is
// min result 0x50, one 0x60, product 0x70, ic 0x80: with ic live to the end of the block the product temp went above it);
// 287 -> 266 with `CVec2 centre;` declared, then assigned `centre = *origin + *extent * 0.5f` (the game's sum temp is a
// separate pair slot from centre). No change: operand order of the two products and of `scaled + tint->pos`, a named
// `tinted` product, the ic stores in another order; worse: centre at function scope (353), `at` declared then assigned
// (374), ic.colour stored last (275). Left (266, 290 insns vs 286): the CVec2 temporary pair slots of the centre sum
// (game +0x28/+0x2c then copied to +0x20/+0x24, ours the sum in +0x20/+0x24), the order of the ic stores, delayed `add esp, 8`.
// Frame (0xF4), calls and instruction mix agree. Before w55a: the game's local slots sat 0x10 higher (its SOnlineIconCtx at +0x80, `one` +0x60,
// product +0x70; ours ic +0x70) and the CVec2 temporaries (centre, at) go through different scratch slots (+0x28 vs +0x20).
// Tried earlier: scalar vs operator forms, CVec2/CVec4 assignment vs field/.v stores of the ctx, SFeIconRect vs CFeSprite for `out`,
// product hoisted to function scope.
// Draw callback (cdecl) of a row's arrow pair: two 9x11 icons (UV rectangles 2 and 3 of the icon sheet) just
// left and right of the cell centre, each laid out by SetImage and passed through the cell's placement
// (position, scale and a colour multiplied in, clamped to 1) to the sprite's draw callback.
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
            ic.texture = g_feTexture46469C;
            ic.pivot = CVec2(0.0f, 0.5f);
            spr.SetImage(&at, &ic.pivot, &ic.size, &ic.colour, ic.texture, &ic.uv0, &ic.uv1, 0);
        }
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        CVec2 scaled;
        // Volatile read only for the match: the game loads out.pos.x in front of tint->size.x (without it 6).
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
            ic.texture = g_feTexture46469C;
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
    float w = out->x * 2.0f;            // (kept apart: fused it becomes (x + 1) * 2)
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
CVec2 g_fe_4A2FD0(0.0f, 0.0f);                           // 0x004A2FD0 (q33x: zeros through the constructor: a block of their own in .bss)
CVec2 g_fe_4A2FD8(0.0f, 0.0f);                           // 0x004A2FD8
// ==== end of data ====
