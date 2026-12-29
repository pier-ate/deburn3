// The menu flow's state for an online game's lobby (CB3OnlineLobbyState): the lobby page, the car
// choice, the game options, the statistics of a player or a report on him, and the start of the race.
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
#include "frontend/toursetup.h"
#include "net/sessionhost.h"         // IsSessionHost
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/flowscreens.h"
#include "frontend/online/gameoptions.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/creategame.h"
#include "cg1/xnetlink.h"               // SetTitleKey
#include "game/eventrequest.h"
#include "frontend/onlineflowscreens.h"    // OpenPlayerStats
#include "frontend/online/reportplayer.h"
#include "gamemodes/modetext.h"             // FormatWithText (0x6D4C0)
#include "gamemodes/onlinemodeglobals.h"    // g_frontEndShared
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"                  // GetEventTrack, FindTrackIndex
#include "camera/tracktables.h"             // GetTrackRegion
#include "frontend/randomunlock.h"          // PickRandomCrashEvent

static inline CB3OnlineLobbyPage *LobbyScreen() { return (CB3OnlineLobbyPage *)&g_screenMgr.m_onlineLobby; }

#define g_tourCarColours IN_OBJECT(g_eventRequest, 0xc0, int (*)[])  // 0x00463BB0 (src/track/tournament.cpp)

// The part of g_eventRequest at 0x463B0C-0x463BCF that says who drives what: the player count, then one car id
// (two ints) and one colour per player (NumPlayers at +0x1C, m_cars at +0x80, m_colours at +0xC0 there).
// It must be reached as this one object: HandleResult (0x6DAC0) reads the count again after every store.
struct SLobbyRaceBlock
{
    int m_numPlayers;                   // +0x00 0x463B0C
    int m_pad04[24];                       // +0x04
    int m_ids[8][2];                    // +0x64 0x463B70 a CgsID per player
    int m_carColours[8];                  // +0xA4 0x463BB0 the colour of each player's car
};
#define g_lobbyRace (*(SLobbyRaceBlock *)&g_numEventPlayers)

#define g_gameOptionsScreen (*(CB3OnlineGameOptionsPage *)&g_screenMgr.m_onlineGameOptions)     // 0x00564900 the game-setup screen

extern const int g_listClassOfCategory[8] = { 0, 1, 2, 3, 4, 5, 6, 9 }; // 0x0038DF64 vehicle class -> list class
// A 64-bit id from its two halves (stored apart in the lobby records). Must go through the union.
static __forceinline CgsID JoinId(unsigned lo, unsigned hi)
{
    union { CgsID id; unsigned half[2]; } r;
    r.half[0] = lo;
    r.half[1] = hi;
    return r.id;
}

// A second function with PlayerScreenResult's body, called for SCREEN_PLAYER_5. The original had two as well: the linker folded them
// into the one at 0x6E060.
void CB3OnlineLobbyState::PlayerScreenResult2(int result)
{
    CONV_STACK_THIS();
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK: {
        struct { int pad; SLobbyGameInfo info; } padded;
        SLobbyGameInfo &info = padded.info;
        CB3OnlineLobbyPage *scr = LobbyScreen();
        g_netSession.m_lobby.GetGameInfo(&info);
        g_netSession.m_lobby.GetGameParams(&scr->m_params);
        scr->m_params.m_params[2] |= CB3OnlineLobbyPage::PARAM_IN_LOBBY;
        scr->m_paramsChanged = true;
        m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
        scr->Open((int)info.m_name);
        break;
    }
    }
}

CgsID PickRandomTrackB();                               // 0x9AC40 (CB3OnlineGameOptionsPage)
CgsID __stdcall PickRandomTrackInRegion(int region);    // 0x9ADB0

// Opens the lobby screen on the joined game's parameters. OnMessage must have it in each of its three arms.
static __forceinline void OpenJoinedGame(CB3OnlineLobbyState *st, CB3OnlineLobbyPage *scr, const SLobbyGameInfo &info)
{
    g_netSession.m_lobby.GetGameParams(&scr->m_params);
    scr->m_params.m_params[2] |= CB3OnlineLobbyPage::PARAM_IN_LOBBY;
    scr->m_paramsChanged = true;
    st->m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
    scr->Open((int)info.m_name);
}

// The name must come in by value.
static __forceinline void FormatUserName(CUtf8Text name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// FUNCTION: 0x0006d4c0 ?OnMessage@CB3OnlineLobbyState@@
// Entering opens the lobby screen for the game that was joined, or first the choice of a car. After a race in the player's own
// game it draws a new track or crash junction, if that is set to random. When the game is gone a message says why; any other
// result goes to the handler of the open screen. Every frame: once the game's owner has started it,
// any other screen is closed for the lobby. The `return` of the c == 2 arm must stay.
void CB3OnlineLobbyState::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3OnlineLobbyState *st = this;
    CB3OnlineLobbyPage *scr = LobbyScreen();
    switch (msg) {
    case STATEMSG_NOTIFY:
        if (b == CFrontEndShared::RESULT_GAME_GONE) {
            // `c` is the reason: 0 and 2 = thrown out of the game, 1 = the session has ended, 3 = the other players cannot be
            // reached.
            if (g_frontEndShared.m_screen)
                g_frontEndShared.Reset();
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_GAMESHUT, 0.35f, 1.0f, false, 0.0f);
            st->m_openScreen = CB3OnlineLobbyState::SCREEN_MESSAGE;
            if (c == 0) {
                g_screenMgr.m_error.Show(TEXT_ERROR_TITLE, TEXT_LOBBY_KICKED_FROM_ROOM, MSGBOX_OK);
            } else if (c == 1) {
                g_screenMgr.m_error.Show(TEXT_ERROR_TITLE, TEXT_SESSION_GONE, MSGBOX_OK);
            } else if (c == 2) {
                g_screenMgr.m_error.Show(TEXT_ERROR_TITLE, TEXT_LOBBY_KICKED_FROM_ROOM, MSGBOX_OK);
                return;
            } else if (c == 3) {
                g_screenMgr.m_error.Show(TEXT_ERROR_TITLE, TEXT_CANNOT_REACH_PLAYERS, MSGBOX_OK);
            }
            return;
        }
        switch (st->m_openScreen) {
        case CB3OnlineLobbyState::SCREEN_CAR:
            st->ApplyCarResult(b);
            break;
        case CB3OnlineLobbyState::SCREEN_LOBBY:
            st->HandleResult(b);
            break;
        case CB3OnlineLobbyState::SCREEN_GAME_OPTIONS:
            st->ApplyOptionsResult(b);
            break;
        case CB3OnlineLobbyState::SCREEN_MESSAGE:
            LobbyFlowBackToLobby(b);
            break;
        case CB3OnlineLobbyState::SCREEN_PLAYER:
            st->PlayerScreenResult(b);
            break;
        case CB3OnlineLobbyState::SCREEN_PLAYER_5:
            st->PlayerScreenResult2(b);
            break;
        }
        break;

    case STATEMSG_ENTER:
        {
            g_sfx.m_lastPlayers = g_netSession.m_numPlayers;
            if (!g_inLobbyGame) {
                // 0x463B70 / 74, must go through g_lobbyRace here and below
                g_lobbyRace.m_ids[0][0] = 0;
                g_lobbyRace.m_ids[0][1] = 0;
                g_netSession.ClearAllPlayers();
                g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
                return;
            }
            SLobbyGameInfo info;
            g_netSession.m_lobby.GetGameInfo(&info);
            CState *prev = reinterpret_cast<CState *>(b);
            if (prev->m_id == kMenuStateLoading || c != 0) {
                if (_stricmp(g_netSession.m_lobby.m_game->m_owner, g_netSession.m_lobby.m_userName) != 0
                    || prev->m_id != kMenuStateOnlineLoginToLobby) {
                    OpenJoinedGame(st, scr, info);
                } else if (!g_gameOptionsScreen.m_randomRegion && !g_gameOptionsScreen.m_randomTrack) {
                    OpenJoinedGame(st, scr, info);
                } else {
                    // The host draws the next track or crash junction and tells the lobby.
                    CgsID track;
                    if (info.m_mode >= CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH && info.m_mode <= CB3OnlineGameOptionsPage::MODE_PARTY_CRASH) {
                        CgsID ev = PickRandomCrashEvent();
                        info.m_eventLo = (unsigned)ev;
                        info.m_eventHi = (unsigned)(ev >> 32);
                        track = GetEventTrack(ev);
                    } else if (g_gameOptionsScreen.m_randomRegion) {
                        track = PickRandomTrackB();
                    } else {
                        CgsID cur;
                        ((unsigned *)&cur)[0] = info.m_trackLo;
                        ((unsigned *)&cur)[1] = info.m_trackHi;
                        track = PickRandomTrackInRegion(GetTrackRegion(FindTrackIndex(cur)));
                    }
                    info.m_trackLo = (unsigned)track;
                    info.m_trackHi = (unsigned)(track >> 32);
                    SLobbyGameInfo &rec = scr->m_gameInfo;
                    rec = info;
                    g_tourTrack = JoinId(rec.m_trackLo, rec.m_trackHi);
                    g_tourEvent = JoinId(rec.m_eventLo, rec.m_eventHi);
                    scr->Open((int)rec.m_name);
                    scr->m_gameInfoChanged = true;
                    st->m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
                }
            } else if (prev->m_id == kMenuStateOnlineBuddies && *(CgsID *)g_lobbyRace.m_ids[0] != 0) {
                OpenJoinedGame(st, scr, info);
            } else {
                // Just joined: the player chooses a car first.
                scr->m_seriesLock = (unsigned char)info.m_seriesLock;
                scr->m_redTeamSeriesLock = (unsigned char)info.m_redTeamSeriesLock;
                st->m_openScreen = CB3OnlineLobbyState::SCREEN_CAR;
                scr->m_chooseTeam = true;
                st->ShowLobbyCar();
            }
            // Tells the player's friends which game this is.
            CUtf8Text name;
            name.text = info.m_name;
            UTF16 text[100];
            FormatUserName(name, text, g_textBank->strings[TEXT_PLAYING]);
            char sameGame[104];
            char otherGame[104];
            UnicodeToUtf8(text, sameGame, 100);
            UnicodeToUtf8(g_textBank->strings[TEXT_PLAYING_BURNOUT_3], otherGame, 100);
            g_buddyClient.SetStatusTexts(sameGame, otherGame,g_onlineLocales[g_language]);
            FeBuddySendPresence(&g_buddyClient);
            g_netSession.ResetForNewEvent();
        }
        break;

    case STATEMSG_UPDATE:
        if (st->m_openScreen != CB3OnlineLobbyState::SCREEN_LOBBY && g_inLobbyGame && (g_netSession.m_lobby.m_game->m_sysFlags & LOBBYGAME_SYSFLAG_STARTED) != 0) {
            st->m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
            g_frontEndShared.CloseScreen();
            g_netSession.m_lobby.GetGameParams(&scr->m_params);
            scr->m_params.m_params[2] |= CB3OnlineLobbyPage::PARAM_IN_LOBBY;
            scr->m_paramsChanged = true;
            SLobbyGameInfo info;
            g_netSession.m_lobby.GetGameInfo(&info);
            scr->Open((int)info.m_name);
        }
        break;
    }
}

// FUNCTION: 0x0006d9c0 ?ApplyCarResult@CB3OnlineLobbyState@@
// The car choice has ended: accept takes the chosen car and colour into the player's lobby parameters, back keeps the old
// ones; both then open the lobby screen.
void CB3OnlineLobbyState::ApplyCarResult(int result)
{
    CB3OnlineLobbyPage *scr = LobbyScreen();
    if (result >= 0) {
        if (result > CFrontEndShared::RESULT_DONE_2) {
            if (result == CFrontEndShared::RESULT_BACK) {
                g_netSession.m_lobby.GetGameParams(&scr->m_params);
                scr->m_params.m_params[2] |= CB3OnlineLobbyPage::PARAM_IN_LOBBY;
                scr->m_paramsChanged = true;
                SLobbyGameInfo info;
                g_netSession.m_lobby.GetGameInfo(&info);
                scr->Open((int)info.m_name);
                m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
            }
        } else {
            m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
            CB3CarSelectPage *staged = &g_screenMgr.m_carSelect;
            g_onlineCarId = ((SCarId &)staged->m_car).lo;
            g_onlineCarIdHi = ((SCarId &)staged->m_car).hi;
            g_tourCarColours[0] = staged->m_colour;
            SLobbyGameParams *params = &scr->m_params;
            g_netSession.m_lobby.GetGameParams(params);
            params->m_params[0] = g_onlineCarId;
            params->m_params[1] = g_onlineCarIdHi;
            ((char *)&params->m_params[2])[3] = 0;
            params->m_params[2] |= (g_tourCarColours[0] << 24) | CB3OnlineLobbyPage::PARAM_IN_LOBBY;
            scr->m_paramsChanged = true;
            SLobbyGameInfo info;
            g_netSession.m_lobby.GetGameInfo(&info);
            scr->Open((int)info.m_name);
        }
    }
}

#define g_leaveLobbyPending IN_OBJECT(g_eventRequest, 0x177, bool *)  // 0x00463C67

// FUNCTION: 0x0006dac0 ?HandleResult@CB3OnlineLobbyState@@
// Acts on a result of the lobby screen: "done" starts the race, the rest open the next screen or state.
// m_ids[0] / m_carColours[0] are this console's player; every access must go through g_lobbyRace.
void CB3OnlineLobbyState::HandleResult(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_GAME_LEFT:
        g_lobbyRace.m_ids[0][0] = 0;
        g_lobbyRace.m_ids[0][1] = 0;
        g_netSession.ClearAllPlayers();
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
        break;
    case CFrontEndShared::RESULT_DONE_0:
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_DONE_2: {
        // The players' cars and colours go into the event request, this console's player first.
        SLobbyGameInfo info;
        bool found = false;             // this console's player has come up in the list
        g_netSession.m_lobby.GetGameInfo(&info);
        int mode = info.m_mode;
        g_numEventPlayers = g_netSession.m_numPlayers;
        for (int i = 0; i < g_numEventPlayers; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (player == 0) {
                found = true;
                g_lobbyRace.m_ids[0][0] = g_netSession.m_localPlayer.vehicleIdLow;
                g_lobbyRace.m_ids[0][1] = g_netSession.m_localPlayer.vehicleIdHigh;
                if (mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE)
                    g_lobbyRace.m_carColours[0] = g_localPlayerKey.m_onRedTeam ? 6 : 7;   // the colours of the two teams
                else
                    g_lobbyRace.m_carColours[0] = g_netSession.m_localPlayer.carColour;
            } else {
                int slot = found ? i : i + 1;
                g_lobbyRace.m_ids[slot][0] = player->m_lobbyInfo.vehicleIdLow;
                g_lobbyRace.m_ids[slot][1] = player->m_lobbyInfo.vehicleIdHigh;
                if (mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE)
                    g_lobbyRace.m_carColours[slot] = player->m_lobbyInfo.onRedTeam ? 6 : 7;
                else
                    g_lobbyRace.m_carColours[slot] = player->m_lobbyInfo.carColour;
            }
        }
        // Leaves the lobby's server: from here on the consoles talk to each other. Then starts the race.
        LobbyApiDestroySession(g_netSession.m_lobby.m_session);
        g_netSession.m_lobby.m_session = 0;
        LobbyApiDisconnect(g_netSession.m_lobby.m_lobby, 0);
        CLobbyClient *lobby = &g_netSession.m_lobby;
        lobby->m_loggedIn = false;
        lobby->GetLobbyStatus();
        g_leaveLobbyPending = true;
        g_netSession.ClearPendingMessages(true);
        ((CEventRequest *)&g_eventState)->Start();
        break;
    }
    case CFrontEndShared::RESULT_CHOOSE_CAR:
        m_openScreen = CB3OnlineLobbyState::SCREEN_CAR;
        ShowLobbyCar();
        break;
    case CFrontEndShared::RESULT_KEYBOARD_DONE:
        LobbyScreen()->OnKeyboardDone();
        break;
    case CFrontEndShared::RESULT_OPEN_KEYBOARD:
        LobbyScreen()->OpenChatKeyboard();
        break;
    case CFrontEndShared::RESULT_KEYBOARD_LEFT:
        LobbyScreen()->ClosePopup();
        break;
    case CFrontEndShared::RESULT_GAME_OPTIONS:
        m_openScreen = SCREEN_GAME_OPTIONS;
        OpenOnlineGameOptions(&LobbyScreen()->m_gameInfo, &g_gameOptionsScreen, false);
        break;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 0);
        break;
    case CFrontEndShared::RESULT_REPORT_PLAYER:
        m_openScreen = SCREEN_PLAYER;
        ((CB3OnlineFeedbackPage *)&g_screenMgr.m_onlineFeedback)->Activate((const unsigned short *)LobbyScreen()->m_playerName,
                                                                                CB3OnlineFeedbackPage::MODE_PLAYER);
        break;
    case CFrontEndShared::RESULT_PLAYER_STATS:
        m_openScreen = SCREEN_PLAYER;
        OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, LobbyScreen()->m_playerName);
        break;
    }
}

// FUNCTION: 0x0006dd70
// The game options screen has ended: accept takes the changed settings over, back reads the player's parameters again; both then
// open the lobby screen.
void CB3OnlineLobbyState::ApplyOptionsResult(int result)
{
    CB3OnlineLobbyPage *scr = LobbyScreen();
    if (result >= 0) {
        if (result > CFrontEndShared::RESULT_DONE_2) {
            if (result == CFrontEndShared::RESULT_BACK) {
                m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
                g_netSession.m_lobby.GetGameParams(&scr->m_params);
                scr->m_params.m_params[2] |= CB3OnlineLobbyPage::PARAM_IN_LOBBY;
                scr->m_paramsChanged = true;
                scr->Open((int)scr->m_gameInfo.m_name);
            }
        } else {
            g_onlineRaceType = scr->m_gameInfo.m_mode;
            g_tourTrack = JoinId(scr->m_gameInfo.m_trackLo, scr->m_gameInfo.m_trackHi);
            g_tourEvent = JoinId(scr->m_gameInfo.m_eventLo, scr->m_gameInfo.m_eventHi);
            m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
            scr->Open((int)scr->m_gameInfo.m_name);
            scr->m_gameInfoChanged = true;
        }
    }
}

// FUNCTION: 0x0006de20
// The "game is gone" message was answered: goes back to the lobby's room.
void LobbyFlowBackToLobby(int result)
{
    if (result >= CFrontEndShared::RESULT_DONE_0 && result <= CFrontEndShared::RESULT_DONE_2) {
        g_onlineCarId = 0;
        g_onlineCarIdHi = 0;
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
    }
}


// FUNCTION: 0x0006de50 ?ShowLobbyCar@CB3OnlineLobbyState@@
// Picks the vehicle class the lobby game uses (any = 7, the host's, or a fixed one) and opens the car select screen on
// it; when none of the class is unlocked, its first car is offered.
// The car lookup must be written whole in each arm.
void CB3OnlineLobbyState::ShowLobbyCar()
{
    SLobbyGameInfo info;
    int cls = 7;
    g_netSession.m_lobby.GetGameInfo(&info);
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int lock;                           // 0 any class, 1 the class of the host's car, from 2 on a fixed one
    if (info.m_mode == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE && g_localPlayerKey.m_onRedTeam)
        lock = (unsigned char)info.m_redTeamSeriesLock;
    else
        lock = (unsigned char)info.m_seriesLock;
    if (lock == 0) {
        cls = 7;
    } else if (lock == 1) {
        // The host has a free choice; the others get the class of the host's car, if it is known already.
        if (!g_netSession.IsGameOwner()) {
            int id;
            if (g_onlineStage)
                id = g_netSession.m_hostPlayerId;
            else
                id = lobby->GetHostPlayerId();
            if (id < 0) {
                CgsID car = *(CgsID *)&g_netSession.m_localPlayer.vehicleIdLow;
                if (car)
                    cls = g_vehicleCategory[FindCarIndex(car)];
            } else {
                CNetPlayer *player = g_netSession.FindPlayer(g_netSession.GetHostId());
                CgsID car = OnlinePlayerVehicle(player);
                if (car)
                    cls = g_vehicleCategory[FindCarIndex(car)];
            }
        } else if (g_netSession.IsGameOwner()) {
            cls = 7;
            m_openScreen = CB3OnlineLobbyState::SCREEN_CAR;
        }
    } else {
        cls = lock - 2;
    }
    m_openScreen = CB3OnlineLobbyState::SCREEN_CAR;
    g_tourSetup.cls[g_tourSetup.index] = g_listClassOfCategory[cls];
    // Does the player have a car of the class? If not, only its first car is offered. The host may choose any.
    CgsID onlyCar;                      // the only car that can be chosen, 0 = any
    bool heavyweights;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        goto none;
    if (cls != 7) {
        for (int i = 0; i < ONL_NUM_VEHICLES; i++)
            if (g_vehicleCategory[i] == cls && g_calculatedData.m_carUnlocked[i])
                goto none;
        onlyCar = g_vehicleList.GetNthOfClass(g_listClassOfCategory[cls], 0);
        goto show;
    }
none:
    onlyCar = 0;
show:
    if (info.m_mode == CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH || info.m_mode == CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT
        || info.m_mode == CB3OnlineGameOptionsPage::MODE_PARTY_CRASH)
        heavyweights = true;            // the crash modes
    else
        heavyweights = false;
    CarShow().m_player = 0;
    // Back works only when the first player has a car already (its id at 0x463B70, 64 bits).
    ::OpenCarShow(&CarShow(), g_listClassOfCategory[cls], onlyCar, heavyweights, 1, *(CgsID *)&g_onlineCarId != 0, 0, 0);
}

// FUNCTION: 0x0006e060
// The report on a player or his statistics have ended: reads the game's info and parameters, then opens the lobby screen.
void CB3OnlineLobbyState::PlayerScreenResult(int result)
{
    CONV_STACK_THIS();
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
    case CFrontEndShared::RESULT_BACK: {
        struct { int pad; SLobbyGameInfo info; } padded;
        SLobbyGameInfo &info = padded.info;
        CB3OnlineLobbyPage *scr = LobbyScreen();
        g_netSession.m_lobby.GetGameInfo(&info);
        g_netSession.m_lobby.GetGameParams(&scr->m_params);
        scr->m_params.m_params[2] |= CB3OnlineLobbyPage::PARAM_IN_LOBBY;
        scr->m_paramsChanged = true;
        m_openScreen = CB3OnlineLobbyState::SCREEN_LOBBY;
        scr->Open((int)info.m_name);
        break;
    }
    }
}
