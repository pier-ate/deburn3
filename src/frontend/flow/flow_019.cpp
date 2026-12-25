// Menu-flow helpers (config/tu_split.csv, 0x6D100-0x6E0C0: headers H1 H2 H3 H5 H4 H6 H7).
#include "frontend/toursetup.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/flowscreens.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "cg1/xnetlink.h"               // SetTitleKey
#include "game/eventrequest.h"
#include "frontend/flow_p15.h"             // OnlineListOpenOn
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "gamemodes/modetext.h"             // FormatWithText (0x6D4C0)
#include "gamemodes/modec.h"                // g_feObject
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"                  // GetEventTrack, FindTrackIndex
#include "camera/tracktables.h"             // GetTrackRegion
#include "frontend/randomunlock.h"          // PickRandomUnlocked

static inline CB3OnlineLobbyPage *LobbyScreen() { return (CB3OnlineLobbyPage *)&g_screenMgr.m_s3810; }

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

struct SFlowState144 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState144 *View144(C_vt_003AC144 *s)
{
    return static_cast<SFlowState144 *>(static_cast<CState *>(s));
}

extern int g_tourRaceArgs[];            // 0x00463BB0 (src/track/C_vt_003AA0F8.cpp)

// The online race block 0x463B0C-0x463BCF as the game addresses it: the player count, then one CgsID
// (two ints) and one race argument per player. The game treats it as one object: HandleResult
// (0x6DAC0) reloads the player count after every per-player store. TU-private view over
// g_fe_463B0C until the separate globals (g_fe_463B70/74, g_tourRaceArgs) become one shared aggregate.
struct SLobbyRaceBlock
{
    int m_numPlayers;                   // +0x00 0x463B0C
    int m_04[24];                       // +0x04
    int m_ids[8][2];                    // +0x64 0x463B70 a CgsID per player
    int m_raceArgs[8];                  // +0xA4 0x463BB0
};
#define g_lobbyRace (*(SLobbyRaceBlock *)&g_fe_463B0C)

struct SFlowState1A8 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState1A8 *View1A8(C_vt_003AC1A8 *s)
{
    return static_cast<SFlowState1A8 *>(static_cast<CState *>(s));
}

extern unsigned char g_fe_564900[];     // 0x00564900 the game-setup screen (g_screenMgr.m_sB570, C_vt_003ABECC)

// 0x003A69E8 (.rdata; its strings, 0x3AC204..0x3AC22C, follow this file's vtable 0x3AC1E4): locale codes by g_language.
extern const char *const g_onlineLocales[12] = {
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};

// A 64-bit id from its two halves (stored apart in the lobby records). The union form matters: a shift / or composes
// the value in registers, dword stores into the target schedule differently (0x6D100 22 -> 0).
static __forceinline CgsID JoinId(unsigned lo, unsigned hi)
{
    union { CgsID id; unsigned half[2]; } r;
    r.half[0] = lo;
    r.half[1] = hi;
    return r.id;
}

// FUNCTION: 0x0006d100 ?OnMessage@C_vt_003AC1A8@@ (h15c 22 -> 0: both ids through JoinId, m_mode stored first. Tried before: esc301, with m_mode = 2 right after the g_fe_463B00 store: track as two dword stores into g_tourTrack 26, all four as dword stores 26, track+event as two CgsID locals 29 (no extra insns, the event copy takes EDX/ESI), 64-bit compose 52/54, patched-hi copy 39; m_mode late + dword stores 25; frame, dispatch, jump table and every call match; only the state-1 arm's four tour stores schedule differently: game loads 9C/B0, stores track.lo, loads B4, stores track.hi, loads B8, pushes the two screen constants, then stores event.lo/hi; ours interleaves with three registers and sinks the m_mode store to the call; tried: CgsID 64-bit compose (track: worse), lo/hi locals per pair, direct dword stores, event as one CgsID copy (same), m_mode=2 after the tour stores (26->25), escaping g_tourTrack/g_tourEvent/g_fe_463B00; suspect: scheduling/aliasing of the request block view; best score 25. esc110: the game's eax/ecx-only sequence is two back-to-back 64-bit copies (lo/hi load, store, next pair); the track built in a CgsID local and copied whole gives 22; with m_mode=2 right after the g_fe_463B00 store (where the game has it) the m_mode store lands right but the copies spread to EDX (26), and the local + early m_mode moves the msg-0 arm's registers (35))
// Message handler of the keyboard-result state: msg 0 clears the request block (g_screenMgr.m_s4BFC+4),
// msg 3 resets the lobby session and reopens the keyboard, msg 5 acts on a screen result (a) by the
// sub-state (m_mode): 0..2 go through the lobby list set-up, 3 returns to the previous screen.
void C_vt_003AC1A8::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    COnlineScreen3ABE54 *kbd = (COnlineScreen3ABE54 *)&g_screenMgr.m_s4BFC;
    char *req = (char *)&g_screenMgr.m_s4BFC + 4;
    switch (msg) {
    case 5:
        switch (a) {
        case 0:
        case 1:
        case 2:
            switch (View1A8(this)->m_mode) {
            case 2:
                g_netSession.Func_1B7AB0(g_netSession.m_lobby.m_userId);
                g_netSession.Func_1B81B0();
                {
                    const char *info = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
                    SetTitleKey(info == 0 ? 0 : info + 0x198);
                }
                g_menuFlow.SetState(kState_590, 0);
                break;
            case 1:
                g_fe_463B00 = FieldAt<int>(req, 0x14);
                View1A8(this)->m_mode = 2;
                g_tourTrack = JoinId(FieldAt<unsigned>(req, 0xC), FieldAt<unsigned>(req, 0x20));
                g_tourEvent = JoinId(FieldAt<unsigned>(req, 0x24), FieldAt<unsigned>(req, 0x28));
                OpenOnlineScreen98E80(&g_screenMgr.m_s4CEC, req);
                break;
            case 0:
                View1A8(this)->m_mode = 1;
                g_fe_564900[0x701] = 0;
                g_fe_564900[0x702] = 0;
                OpenOnlineScreen995F0(req, g_fe_564900, true);
                break;
            }
            break;
        case 3:
            switch (View1A8(this)->m_mode) {
            case 0:
            case 2:
                g_menuFlow.SetState(kState_928, 0);
                break;
            case 1:
                View1A8(this)->m_mode = 0;
                kbd->Activate();
                break;
            }
            break;
        case 0x1B:
            if (View1A8(this)->m_mode == 0)
                kbd->Func_989F0();
            break;
        case 0x1A:
            if (View1A8(this)->m_mode == 0)
                kbd->ClearResult();
            break;
        case 0x19:
            return;
        }
        break;
    case 3:
        View1A8(this)->m_mode = 0;
        g_netSession.Func_1B7CC0();
        g_netSession.Func_FDAC0();
        kbd->Activate();
        break;
    case 0:
        memset(req, 0, 0x3C);
        FieldAt<int>(req, 8) = 6;
        FieldAt<unsigned char>(req, 0x1F) = 3;
        FieldAt<unsigned>(req, 0x18) = (FieldAt<unsigned>(req, 0x18) & 0xFF01FFFF) | 0x10000;
        break;
    }
}

// FUNCTION: 0x0006d360 ?OnMessage@C_vt_003AC144@@
// Message handler of the lobby-result state: msg 3 resets the sub-state and the lobby screen's dialog,
// msg 5 maps a result code (a) to the next state or a dialog action.
void C_vt_003AC144::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    COnlineScreen3ABE7C *scr = (COnlineScreen3ABE7C *)&g_screenMgr.m_s4D20;
    switch (msg) {
    case 3:
        View144(this)->m_mode = 0;
        g_fe_463B70 = 0;
        g_fe_463B74 = 0;
        ((COnlineScreen3ABE7C *)&g_screenMgr.m_s4D20)->Func_9C360(0, 0, 0, -1);
        break;
    case 5:
        switch (a) {
        case 1:
            if (View144(this)->m_mode == 0) {
                ((unsigned *)&g_tourTrack)[0] = FieldAt<unsigned>(scr, 8);
                ((unsigned *)&g_tourTrack)[1] = FieldAt<unsigned>(scr, 0xC);
                g_fe_463B00 = FieldAt<int>(scr, 0x34);
                g_menuFlow.SetState(kState_590, 0);
            }
            break;
        case 3:
            if (View144(this)->m_mode != 0)
                break;
            // fall through
        case 0x18:
            g_menuFlow.SetState(kState_928, 0);
            break;
        case 0x1B:
            scr->Func_9E880();
            break;
        case 0x1A:
            scr->HideDialog();
            break;
        case 0x24:
            g_menuFlow.SetState(kState_6F8, 1);
            break;
        case 0x19:
            return;
        }
        break;
    }
}

// A second function with JoinResult's body: OnMessage's case 5 calls it (the game keeps the case 4 and
// case 5 blocks apart, so their calls were different functions), and the linker's identical-code folding
// gave both the one address 0x6E060.
void CLobbyFlowState::RejoinResult(int result)
{
    CONV_STACK_THIS();
    switch (result) {
    case 1:
    case 3: {
        struct { int pad; SLobbyGameInfo info; } w;
        SLobbyGameInfo &info = w.info;
        CB3OnlineLobbyPage *scr = LobbyScreen();
        g_netSession.m_lobby.GetGameInfo(&info);
        g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
        scr->At<unsigned>(0x1330) |= 1;
        scr->At<char>(0x13A8) = 1;
        m_done = 1;
        scr->Open((int)info.m_name);
        break;
    }
    }
}

CgsID PickRandomTrackB();                               // 0x9AC40 (C_vt_003ABECC)
CgsID __stdcall PickRandomTrackInRegion(int region);    // 0x9ADB0

// Opens the lobby screen on the joined game's parameters. OnMessage expands it in three arms; VC merges two of them.
static __forceinline void OpenJoinedGame(CLobbyFlowState *st, CB3OnlineLobbyPage *scr, const SLobbyGameInfo &info)
{
    g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
    scr->At<unsigned>(0x1330) |= 1;
    scr->At<char>(0x13A8) = 1;
    st->m_done = 1;
    scr->Open((int)info.m_name);
}

// The text by value: the game reads the text bank before it stores the name on its stack slot (0x6D8BF).
static __forceinline void FormatUserName(CUtf8Text name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// FUNCTION: 0x0006d4c0 ?OnMessage@C_vt_003AC1E4@@ (k2s 79 -> MATCH: the joined-game block written in each of its three
// arms, both ids through JoinId, the name by value. h15c: 79, about 1,000 climbed forms (with both arms storing +0x13A8
// before m_done the arms merge as in the game, but the scratch registers rotate from +0x27F: 114); h12c: 80 holds, 366 climbed forms; h11c 122 -> 80: `prev` is the CState pointer, its id read at each
// compare (the game's `cmp [esi+8]`); both g_tourEvent words stored before Open; the 64-bit id tested as `!= 0`. Left: ApplyResult's
// this in ECX (game EDX), EAX / ECX / EDX rotations, Joined's split load/or/store. esc420 193 -> 122: the c==2 arm ends in its own `return;` (143 -> 122: the game keeps the c==0 copy of Show(0x44F) and jumps back from c==2; without the return both arms are one block placed at c==2);case 5 calls RejoinResult, a second function with JoinResult's body (the game keeps the case 4 and 5 blocks apart; the linker folded the callees) 193 -> 156; the Joined block's m_done/0x13A8 stores written in the other order so it no longer merges whole with the first arm 156 -> 143 (the game cross-jumps only the tail from the 0x13A8 store; ours now keeps two full copies; either block reordered scores the same). Left: the game's Joined does load/or/store around the push where ours does `or [mem],1`; prev in ESI vs EAX in the kState compares; ApplyResult's this in ECX (game EDX; it is NONMATCHING in this TU). Tried for the c chain: goto into the c==0 arm (same), switch (jump table, worse). Before:
// frame (and esp,-8, sub esp,0x1dc) and dispatch match; the game merges the c==2 Show(0x44F) into the c==0 block (je back), ours keeps a second copy; the lobby-record stores/loads schedule differs around GetGameParams (game: push before mov ecx; or [mem],1 directly in the first arm), all stand-in conventions read the same; tried: CONV_ALIGN_NEED, text[92]->[100] (frame size), CgsID without 64-bit compose, unsigned char info bytes)
// Message handler of the online lobby-flow state: msg 5 forwards a screen result (b) to the handler of
// the sub-state in the byte at +0x18 (CLobbyFlowState); msg 3 (enter) opens the lobby screen for the
// game that was joined (or re-shows its car pick) and logs the buddy client in; msg 4 (update) opens it
// once the lobby game turns system-owned.
void C_vt_003AC1E4::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    CLobbyFlowState *st = reinterpret_cast<CLobbyFlowState *>(this);
    CB3OnlineLobbyPage *scr = LobbyScreen();
    switch (msg) {
    case STATEMSG_NOTIFY:
        if (b == 0x28) {
            if (g_feCurrentScreen)
                g_feFade.Reset();
            g_sfx.Play(g_sfx.m_channelB, 0x709430F4887C8000ui64, 0.35f, 1.0f, false, 0.0f);   // GAMESHUT
            st->m_done = 3;
            if (c == 0) {
                g_screenMgr.m_s0F0C.Show(0x81, 0x44F, 2);
            } else if (c == 1) {
                g_screenMgr.m_s0F0C.Show(0x81, 0x63, 2);
            } else if (c == 2) {
                g_screenMgr.m_s0F0C.Show(0x81, 0x44F, 2);
                return;
            } else if (c == 3) {
                g_screenMgr.m_s0F0C.Show(0x81, 0x3AD, 2);
            }
            return;
        }
        switch (st->m_done) {
        case 0:
            st->ApplyHostResult(b);
            break;
        case 1:
            st->HandleResult(b);
            break;
        case 2:
            st->ApplyResult(b);
            break;
        case 3:
            LobbyFlowStartGame(b);
            break;
        case 4:
            st->JoinResult(b);
            break;
        case 5:
            st->RejoinResult(b);
            break;
        }
        break;

    case STATEMSG_ENTER:
        {
            FieldAt<int>(&g_sfx, 0x70) = g_netSession.m_numPlayers;
            if (!g_fe_57BD1C) {
                // the pair 0x463B70 / 74, through the block's one name here and below (esc696)
                g_lobbyRace.m_ids[0][0] = 0;
                g_lobbyRace.m_ids[0][1] = 0;
                g_netSession.Func_1B7CC0();
                g_menuFlow.SetState(kState_928, 0);
                return;
            }
            SLobbyGameInfo info;
            g_netSession.m_lobby.GetGameInfo(&info);
            CState *prev = reinterpret_cast<CState *>(b);
            if (prev->m_id == kState_018 || c != 0) {
                if (_stricmp(g_netSession.m_lobby.m_game->m_owner, g_netSession.m_lobby.m_userName) != 0
                    || prev->m_id != kState_630) {
                    OpenJoinedGame(st, scr, info);
                } else if (g_fe_564900[0x701] == 0 && g_fe_564900[0x702] == 0) {
                    OpenJoinedGame(st, scr, info);
                } else {
                    CgsID track;
                    if (info.m_mode >= 2 && info.m_mode <= 4) {
                        CgsID ev = PickRandomUnlocked();
                        info.m_eventLo = (unsigned)ev;
                        info.m_eventHi = (unsigned)(ev >> 32);
                        track = GetEventTrack(ev);
                    } else if (g_fe_564900[0x701] != 0) {
                        track = PickRandomTrackB();
                    } else {
                        CgsID cur;
                        ((unsigned *)&cur)[0] = info.m_trackLo;
                        ((unsigned *)&cur)[1] = info.m_trackHi;
                        track = PickRandomTrackInRegion(GetTrackRegion(FindTrackIndex(cur)));
                    }
                    info.m_trackLo = (unsigned)track;
                    info.m_trackHi = (unsigned)(track >> 32);
                    SLobbyGameInfo &rec = scr->At<SLobbyGameInfo>(0x12E0);
                    rec = info;
                    g_tourTrack = JoinId(rec.m_trackLo, rec.m_trackHi);
                    g_tourEvent = JoinId(rec.m_eventLo, rec.m_eventHi);
                    scr->Open((int)rec.m_name);
                    scr->At<char>(8) = 1;
                    st->m_done = 1;
                }
            } else if (prev->m_id == kState_6F8 && *(CgsID *)g_lobbyRace.m_ids[0] != 0) {
                OpenJoinedGame(st, scr, info);
            } else {
                scr->At<int>(0x1394) = (unsigned char)info.m_1b[2];
                scr->At<int>(0x1398) = (unsigned char)info.m_18[1];
                st->m_done = 0;
                scr->At<char>(9) = 1;
                st->ShowLobbyCar();
            }
            CUtf8Text name;
            name.text = info.m_name;
            UTF16 text[100];
            FormatUserName(name, text, g_textBank->strings[0xBF2]);
            char user[104];
            char password[104];
            UnicodeToUtf8(text, user, 100);
            UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
            g_buddyClient.SetLogin(user, password, g_onlineLocales[g_language]);
            FeBuddyLogin(&g_buddyClient);
            g_netSession.Func_FE410();
        }
        break;

    case STATEMSG_UPDATE:
        if (st->m_done != 1 && g_fe_57BD1C && (g_netSession.m_lobby.m_game->m_sysFlags & 0x80000) != 0) {
            st->m_done = 1;
            ((CFeObject *)&g_feFade)->CloseScreen();        // g_feObject: one object, one name in this function
            g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
            scr->At<unsigned>(0x1330) |= 1;
            scr->At<char>(0x13A8) = 1;
            SLobbyGameInfo info;
            g_netSession.m_lobby.GetGameInfo(&info);
            scr->Open((int)info.m_name);
        }
        break;
    }
}

// FUNCTION: 0x0006d9c0 ?ApplyHostResult@CLobbyFlowState@@
// esc168: the three staged copies are written b70, b74, tourRaceArgs: c2 emits the last of the three
// independent global copies first (written tourRaceArgs first, the game's order came out b74, tour, b70:
// score 12, address mapping only). esc158: push ebx at entry (Open stand-in ALIGN_NEED: the game's frame
// is aligned) and a plain `SLobbyGameInfo info` (frame 0x40).
// Applies a hosted-lobby request's result: 0..2 takes the staged settings, 3 reads the game parameters;
// both then open the lobby screen.
void CLobbyFlowState::ApplyHostResult(int result)
{
    CB3OnlineLobbyPage *scr = LobbyScreen();
    if (result >= 0) {
        if (result > 2) {
            if (result == 3) {
                g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
                scr->At<unsigned>(0x1330) |= 1;
                scr->At<char>(0x13A8) = 1;
                SLobbyGameInfo info;
                g_netSession.m_lobby.GetGameInfo(&info);
                scr->Open((int)info.m_name);
                m_done = 1;
            }
        } else {
            m_done = 1;
            void *staged = &g_screenMgr.m_s02B8;
            g_fe_463B70 = FieldAt<int>(staged, 8);
            g_fe_463B74 = FieldAt<int>(staged, 0xC);
            g_tourRaceArgs[0] = FieldAt<int>(staged, 0x28);
            SLobbyGameParams *p = (SLobbyGameParams *)&scr->At<char>(0x131C);
            g_netSession.m_lobby.GetGameParams(p);
            p->m_params[0] = g_fe_463B70;
            p->m_params[1] = g_fe_463B74;
            ((char *)&p->m_params[2])[3] = 0;
            p->m_params[2] |= (g_tourRaceArgs[0] << 24) | 1;
            scr->At<char>(0x13A8) = 1;
            SLobbyGameInfo info;
            g_netSession.m_lobby.GetGameInfo(&info);
            scr->Open((int)info.m_name);
        }
    }
}

extern bool g_fe_463C67;                // 0x00463C67
extern int  g_fe_463AF0;                // 0x00463AF0 (frontend/flow.h)

// FUNCTION: 0x0006dac0 ?HandleResult@CLobbyFlowState@@
// (esc84: standalone `info` then `bool found` gives the game's frame. esc88: the per-player stores go
// through the SLobbyRaceBlock view of 0x463B0C, so the loop bound reloads the count after each store.)
// Acts on a result code of the lobby screen (this=EAX, result=ECX): 0..2 collects the lobby's players
// into the tour tables and leaves the lobby, the rest open the next screen or state.
void CLobbyFlowState::HandleResult(int result)
{
    // esc696: every access of the block goes through the one g_lobbyRace view (m_ids[0] = g_fe_463B70/74,
    // m_raceArgs = g_tourRaceArgs): two names for one game object in one function are two objects in the
    // whole-program link (esc694 rule 2).
    switch (result) {
    case 29:
        g_lobbyRace.m_ids[0][0] = 0;
        g_lobbyRace.m_ids[0][1] = 0;
        g_netSession.Func_1B7CC0();
        g_menuFlow.SetState(kState_928, 0);
        break;
    case 0:
    case 1:
    case 2: {
        SLobbyGameInfo info;
        bool found = false;
        g_netSession.m_lobby.GetGameInfo(&info);
        int mode = info.m_mode;
        g_fe_463B0C = g_netSession.m_numPlayers;
        for (int i = 0; i < g_fe_463B0C; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (player == 0) {
                found = true;
                g_lobbyRace.m_ids[0][0] = *(int *)((char *)&g_netSession + 0x9A38);
                g_lobbyRace.m_ids[0][1] = *(int *)((char *)&g_netSession + 0x9A3C);
                if (mode == 1)
                    g_lobbyRace.m_raceArgs[0] = g_localPlayerKey.m_32 ? 6 : 7;
                else
                    g_lobbyRace.m_raceArgs[0] = *(int *)((char *)&g_netSession + 0x9A40);
            } else {
                int slot = found ? i : i + 1;
                g_lobbyRace.m_ids[slot][0] = PlayerAt<int>(player, 0x4D8);
                g_lobbyRace.m_ids[slot][1] = PlayerAt<int>(player, 0x4DC);
                if (mode == 1)
                    g_lobbyRace.m_raceArgs[slot] = PlayerAt<char>(player, 0x4EA) ? 6 : 7;
                else
                    g_lobbyRace.m_raceArgs[slot] = PlayerAt<int>(player, 0x4E0);
            }
        }
        LobbyApiDestroySession(g_netSession.m_lobby.m_session);
        g_netSession.m_lobby.m_session = 0;
        LobbyApiLogout(g_netSession.m_lobby.m_lobby, 0);
        CLobbyClient *lobby = &g_netSession.m_lobby;
        lobby->m_loggedIn = false;
        lobby->GetRequestStatus();
        g_fe_463C67 = true;
        g_netSession.Func_FE4D0(true);
        ((CEventRequest *)&g_fe_463AF0)->Start();
        break;
    }
    case 30:
        m_done = 0;
        ShowLobbyCar();
        break;
    case 27:
        LobbyScreen()->Func_A2DC0();
        break;
    case 25:
        LobbyScreen()->ShowDetail();
        break;
    case 26:
        LobbyScreen()->ClosePopup();
        break;
    case 35:
        m_done = 2;
        // BEHAVIOUR FIX (b2x): the page's game record is at +0x12E0 (0x6DCAC passes 0x55DE80), not +0x1270
        OpenOnlineScreen995F0(&LobbyScreen()->At<char>(0x12E0), g_fe_564900, false);
        break;
    case 36:
        g_menuFlow.SetState(kState_6F8, 0);
        break;
    case 42:
        m_done = 4;
        ((COnlineScreen3ABE04 *)&g_screenMgr.m_s6BE0)->Activate((const unsigned short *)&LobbyScreen()->At<char>(0x50), 0);
        break;
    case 44:
        m_done = 4;
        OnlineListOpenOn(&g_screenMgr.m_sBDA0, &LobbyScreen()->At<char>(0x50));
        break;
    }
}

// FUNCTION: 0x0006dd70 (h15c 21 -> 0: both ids through JoinId, which also moves `this` to EDX. Before: this arrives in ECX not EDX, so the m_done store is scheduled before the GetGameParams arg setup and push ebx is shrink-wrapped; tried: swapped params, dummy param, member, store order, asm clobber stand-in, > 2 / == 3 order, sv59_08: no copy local, lobby/params pointer locals (28), extra folded scr param (67); suspect: something live in ECX across the m_done store in the original arm 3; best score 28; esc298 at 21: removing the driver's extra direct g_state.ApplyResult call (the game has one site, in 0x6D4C0) changes nothing; m_done stored after GetGameParams (39))
// Applies a lobby request's result: 0..2 copies the tour settings, 3 reads the game parameters.
void CLobbyFlowState::ApplyResult(int result)
{
    CB3OnlineLobbyPage *scr = LobbyScreen();
    if (result >= 0) {
        if (result > 2) {
            if (result == 3) {
                m_done = 1;
                g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
                scr->At<unsigned>(0x1330) |= 1;
                scr->At<char>(0x13A8) = 1;
                scr->Open(scr->At<int>(0x12E0));
            }
        } else {
            g_fe_463B00 = scr->At<int>(0x12F4);
            g_tourTrack = JoinId(scr->At<unsigned>(0x12EC), scr->At<unsigned>(0x1300));
            g_tourEvent = JoinId(scr->At<unsigned>(0x1304), scr->At<unsigned>(0x1308));
            m_done = 1;
            scr->Open(scr->At<int>(0x12E0));
            scr->At<char>(8) = 1;
        }
    }
}

// FUNCTION: 0x0006de20
// Starts the hosted game when the result is 0..2.
void LobbyFlowStartGame(int result)
{
    if (result >= 0 && result <= 2) {
        g_fe_463B70 = 0;
        g_fe_463B74 = 0;
        g_menuFlow.SetState(kState_928, 0);
    }
}

extern const int g_fe_38DF64[];         // 0x0038DF64 vehicle class -> list class
extern bool g_fe_5A3759;                // 0x005A3759

// FUNCTION: 0x0006de50 ?ShowLobbyCar@CLobbyFlowState@@
// h11c 217 -> 0. Driver: the GetGameInfo stand-in kept its `out` pointer (CONV_STACK(out)), which the real body does not, so
// info.m_mode got a second home; OpenCarShow takes all ten arguments on the stack. Source: one `lobby` pointer, info.m_mode read
// at each use, the car lookup whole in each arm, the 64-bit id tested in the argument itself.
// Picks the vehicle class the lobby game uses (the host's, or ours) and opens the car-show screen on it.
void CLobbyFlowState::ShowLobbyCar()
{
    SLobbyGameInfo info;
    int cls = 7;
    g_netSession.m_lobby.GetGameInfo(&info);
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int sel;
    if (info.m_mode == 1 && g_localPlayerKey.m_32)
        sel = ((unsigned char *)&info)[0x19];
    else
        sel = ((unsigned char *)&info)[0x1D];
    if (sel == 0) {
        cls = 7;
    } else if (sel == 1) {
        if (!g_netSession.IsGameOwner()) {
            int id;
            if (g_fe_5A3759)
                id = g_netSession.m_hostPlayerId;
            else
                id = lobby->GetHostPlayerId();
            if (id < 0) {
                CgsID car = *(CgsID *)((char *)lobby + 0x6BC);
                if (car)
                    cls = g_vehicleCategory[FindCarIndex(car)];
            } else {
                CNetPlayer *player = g_netSession.FindPlayer(g_netSession.GetHostId());
                CgsID car = *(CgsID *)((char *)player + 0x4D8);
                if (car)
                    cls = g_vehicleCategory[FindCarIndex(car)];
            }
        } else if (g_netSession.IsGameOwner()) {
            cls = 7;
            m_done = 0;
        }
    } else {
        cls = sel - 2;
    }
    m_done = 0;
    g_tourSetup.cls[g_tourSetup.index] = g_fe_38DF64[cls];
    CgsID owner;
    bool isTeam;
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        goto none;
    if (cls != 7) {
        for (int i = 0; i < ONL_NUM_VEHICLE_CLASSES; i++)
            if (g_vehicleCategory[i] == cls && g_vehicleUnlocked[i])
                goto none;
        owner = g_vehicleList.GetNthOfClass(g_fe_38DF64[cls], 0);
        goto show;
    }
none:
    owner = 0;
show:
    if (info.m_mode == 2 || info.m_mode == 3 || info.m_mode == 4)
        isTeam = true;
    else
        isTeam = false;
    CarShow().m_phase = 0;
    // The flag: the first player's car id (0x463B70, 64 bits) is set.
    ::OpenCarShow(&CarShow(), g_fe_38DF64[cls], owner, isTeam, 1, *(CgsID *)&g_fe_463B70 != 0, 0, 0);
}

// FUNCTION: 0x0006e060
// Joins the lobby game: reads its info and parameters, then opens the lobby screen.
void CLobbyFlowState::JoinResult(int result)
{
    CONV_STACK_THIS();
    switch (result) {
    case 1:
    case 3: {
        struct { int pad; SLobbyGameInfo info; } w;
        SLobbyGameInfo &info = w.info;
        CB3OnlineLobbyPage *scr = LobbyScreen();
        g_netSession.m_lobby.GetGameInfo(&info);
        g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
        scr->At<unsigned>(0x1330) |= 1;
        scr->At<char>(0x13A8) = 1;
        m_done = 1;
        scr->Open((int)info.m_name);
        break;
    }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_fe_38DF64[8] = { 0, 1, 2, 3, 4, 5, 6, 9 }; // 0x0038DF64
int g_fe_463B00;                                         // 0x00463B00
int g_fe_463B0C;                                         // 0x00463B0C
int g_fe_463B74;                                         // 0x00463B74
int g_tourRaceArgs[10];                                  // 0x00463BB0
CgsID g_tourTrack;                                       // 0x00463BD8
CgsID g_tourEvent;                                       // 0x00463C30
bool g_fe_463C67;                                        // 0x00463C67
// ==== end of data ====
