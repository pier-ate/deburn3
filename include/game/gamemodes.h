// What the player has chosen to play, and what the program is doing: the numbers that the menus, the game modes and the program's main
// loop pass to each other. Only constants; included by game/eventrequest.h (and so by game/b3game.h), gamemodes/stagelogic.h and
// vehicle/snapshotbuffer.h, so nearly every file has them.
#ifndef GAME_GAMEMODES_H
#define GAME_GAMEMODES_H

// CEventRequest::m_mode, also called g_gameMode. Set by the main menu (frontend/flow/mainmenu.cpp).
enum EGameMode
{
    GAMEMODE_WORLD_TOUR   = 0,
    GAMEMODE_SINGLE_EVENT = 1,
    GAMEMODE_MULTIPLAYER  = 2,          // several players at this console
    GAMEMODE_ONLINE       = 3,
    GAMEMODE_CAR_VIEWER   = 4
};

// CEventRequest::m_rules[0], also called g_gameSubMode: the kind of a single event (the switch of SetupSingleEvent, eventrecords.cpp).
enum ESingleEvent
{
    SINGLE_RACE        = 0,
    SINGLE_BURNING_LAP = 1,
    SINGLE_ROAD_RAGE   = 2,
    SINGLE_CRASH       = 3
};

// CEventRequest::m_rules[1] (g_twoPlayerMode) and m_rules[2] (online). The page of the online options has the same numbers as
// CB3OnlineGameOptionsPage::MODE_RACE .. MODE_PARTY_CRASH.
enum EMultiEvent
{
    MULTI_RACE          = 0,
    MULTI_ROAD_RAGE     = 1,
    MULTI_TEAM_CRUSH    = 2,
    MULTI_DOUBLE_IMPACT = 3,
    MULTI_PARTY_CRASH   = 4
};

// CEventRequest::m_state, also called g_eventState.
enum EEventState
{
    EVENTSTATE_BOOT    = 0,             // the game starts
    EVENTSTATE_MENUS   = 1,
    EVENTSTATE_STARTED = 2,             // an event was started
    EVENTSTATE_ENDED   = 3
};

// CB3StageLogic::GetOfflineGameModeType. No mode answers 2 or 5.
enum EOfflineType
{
    OFFLINETYPE_RACE        = 0,
    OFFLINETYPE_ELIMINATOR  = 1,
    OFFLINETYPE_ROAD_RAGE   = 3,
    OFFLINETYPE_BURNING_LAP = 4,
    OFFLINETYPE_CRASH       = 6,
    OFFLINETYPE_ONLINE      = 7         // an online game
};

// CB3StageLogic::GetOnlineGameModeType. No mode answers 1.
enum EOnlineType
{
    ONLINETYPE_RACE              = 0,
    ONLINETYPE_ROAD_RAGE         = 2,
    ONLINETYPE_CRASH_TURNS       = 3,   // Crash Party: one after the other
    ONLINETYPE_CRASH_COMPETITIVE = 4,   // Double Impact
    ONLINETYPE_CRASH_COOPERATIVE = 5,   // Team Crush
    ONLINETYPE_OFFLINE           = 6    // not an online game
};

// CB3Game::mode, what the program does in this frame, and CB3Game::state, what it shall do in the next. Three more numbers are stored
// but read by nothing: 0 before the start-up is done, 2 and 3 when the program ends (assets/main.cpp, ShutDownGame).
enum EGameState
{
    GAMESTATE_BOOTED       = 1,         // start-up is done, make `nextTask` the stage
    GAMESTATE_LOAD_WORLD   = 4,         // PrepareWorld
    GAMESTATE_RUN          = 5,         // the stage runs
    GAMESTATE_LEAVE_STAGE  = 6,         // for `nextTask`
    GAMESTATE_START_STAGE  = 7,         // BeginTask, then 4
    GAMESTATE_NEXT_TRACK   = 8,         // the same stage with another track: 9 (BeginTask), then 4
    GAMESTATE_LOAD_NEXT_TRACK = 9,
    GAMESTATE_NEXT_REPLAY  = 10,        // the same for an online replay with another track or other racers: 11 (BeginTask), then 12
    GAMESTATE_LOAD_NEXT_REPLAY = 11,
    GAMESTATE_START_REPLAY = 12         // the race is over: the stage sets up its replay (StartReplay), then 4
};

#endif
