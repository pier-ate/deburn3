// The options of an online game, CB3OnlineGameOptionsPage (0x99510-0x9C330): race type, region, track or crash event, laps or rounds,
// and the car classes allowed. Opened when a game is made and, by its owner, from the lobby.
#ifndef FRONTEND_ONLINE_GAMEOPTIONS_H
#define FRONTEND_ONLINE_GAMEOPTIONS_H

#include "frontend/online/onlinescreens.h"
#include "frontend/felist.h"            // CFeListPos
#include "frontend/menuoption.h"        // COption
#include "profile/calculateddata.h"

enum { ONL_NUM_VEHICLES = 0x43 };
extern const int g_vehicleCategory[ONL_NUM_VEHICLES];    // 0x0039FEA8 category 0-6 per vehicle
extern const int g_categoryTextIds[];                    // 0x0039376C none, as the host, then the car classes

struct SLobbyGameInfo;                  // frontend/online/lobbypage.h

class CB3OnlineGameOptionsPage : public CScreen
{
public:
    // The game modes, in the order of g_raceTypeTextIds.
    enum EMode
    {
        MODE_RACE, MODE_ROAD_RAGE, MODE_TEAM_CRUSH, MODE_DOUBLE_IMPACT, MODE_PARTY_CRASH, MODES,
        MODE_ANY  = 5,                  // among the wishes of an OPTIMATCH (SLobbyFilter::gameMode)
        MODE_NONE = 5                   // an empty row of a list of games
    };

    // The rows of the menu: a single race has the first five and a road rage all seven; the crash modes have rows of their own.
    enum ERow
    {
        ROW_MODE, ROW_REGION, ROW_TRACK, ROW_LAPS, ROW_CAR_CLASS, ROW_RED_TEAM_CAR_CLASS, ROW_RED_TEAM_BOOST, ROWS,
        CRASH_ROW_EVENT = 1, CRASH_ROW_ROUNDS, CRASH_ROW_CAR_CLASS, CRASH_ROWS
    };

    // The values of m_state. STATE_SCROLL reads left and right for the chosen row again; no code sets it.
    enum EState { STATE_MENU, STATE_SCROLL };

    void Update();
    void Release();
    void BuildOptionList();             // 0x99510 (this EAX)
    void UpdateRaceMenu();                  // 0x99B90 (this EAX)
    void UpdateCrashMenu();                  // 0x99E20 (this EAX)
    void UpdateRoadRageMenu();                  // 0x9A0D0 (this EAX)
    void ChangeTrackOption();                  // 0x9A3A0 (this EAX)
    void ChangeCrashOption();                  // 0x9A8D0 (this EAX)
    void SetupRaceOptions();                  // 0x9AFE0 (this on the stack, ret 4)
    void SetupRoadRageOptions();                  // 0x9B530 (this on the stack, ret 4)
    void SetupCrashOptions();                  // 0x9BBA0 (this EAX)

    CFeListPos m_list;                  // +0x04 the selected row and the number of rows
    COption    m_options[ROWS];         // +0x08 the rows; the first one's m_choiceDisabled is m_modeDisabled
    unsigned short m_minLaps;           // +0x94 the bounds of the laps' (rounds') row, a COptionRange
    unsigned short m_maxLaps;           // +0x96
    bool m_modeDisabled[MODES];         // +0x98 the game's limit of players does not fit the mode
    int  m_carClassTexts[9];            // +0xA0 the cars allowed: text and SLobbyGameInfo::m_seriesLock value
    int  m_carClasses[9];               // +0xC4
    int  m_numCarClasses;               // +0xE8
    unsigned short *m_unusedText;               // +0xEC three characters, taken at opening
    SLobbyGameInfo *m_game;             // +0xF0 the game being set up; the choices go into it
    signed char m_state;                // +0xF4 EState
    int  m_acceptText;                  // +0xF8 "CREATE" or "CONFIRM"; nothing reads it
    int  m_regions[4];                  // +0xFC ERegion; [0] = REGION_NONE, "random"
    int  m_regionTexts[4];              // +0x10C
    int  m_numRegions;                  // +0x11C
    CgsID m_tracks[20];                 // +0x120 those of the chosen region; [0] = a random one
    int  m_trackTexts[20];              // +0x1C0
    int  m_numTracks;                   // +0x210
    CgsID m_crashEvents[102];           // +0x218 [0] = a random one
    int  m_crashEventTexts[102];        // +0x548
    int  m_numCrashEvents;              // +0x6E0
    int  m_mode;                        // +0x6E4 EMode
    int  m_region;                      // +0x6E8 index into m_regions
    int  m_trackChoice;                 // +0x6EC index into m_tracks or m_crashEvents
    int  m_numLaps;                     // +0x6F0
    int  m_carClass;                    // +0x6F4 index into m_carClasses
    int  m_redTeamCarClass;             // +0x6F8 index into m_carClasses
    int  m_infiniteBoost;               // +0x6FC of the red team
    unsigned char m_oldMode;                // +0x700 only read, as the mode before a change; nothing writes it, so it is always 0
    bool m_randomRegion;                // +0x701
    bool m_randomTrack;                 // +0x702 also: a random crash event
    char m_pad703[0x708 - 0x703];       // (up to the next screen of g_screenMgr)
};
typedef char CheckLayout_CB3OnlineGameOptionsPage[sizeof(CB3OnlineGameOptionsPage) == 0x708 &&
                                                  offsetof(CB3OnlineGameOptionsPage, m_minLaps) == 0x94 &&
                                                  offsetof(CB3OnlineGameOptionsPage, m_tracks) == 0x120 &&
                                                  offsetof(CB3OnlineGameOptionsPage, m_crashEvents) == 0x218 &&
                                                  offsetof(CB3OnlineGameOptionsPage, m_randomRegion) == 0x701 ? 1 : -1];
void __stdcall SelectOnlineTrack(CB3OnlineGameOptionsPage *screen, CgsID id);   // 0x9BF20 (ret 0xC; id as two stack dwords)
#endif
