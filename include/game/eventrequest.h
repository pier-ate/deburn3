// The event request (0x00463AF0): what the front end asks the game to start (mode, event, cars),
// and the race set-ups built from it (src/game/eventrecords.cpp).
#ifndef GAME_EVENTREQUEST_H
#define GAME_EVENTREQUEST_H

#include "core/inobject.h"
#include "core/defs.h"

enum { kMaxEventCars = 8 };

class CRaceSetup;

// A car id as the car slots take it: two words, passed by value (CgsID's layout).
struct SCarId
{
    unsigned lo;
    unsigned hi;
};

// What the player chose in the menus. One object of 0x178 bytes; Reset 0x5E6C0 clears it. The front end's names for its parts
// (g_gameMode, g_gameSubMode, g_tourSetup, g_tourTrack, g_tourEvent, g_tourPairs, g_onlineCarId, g_flowMessage, ..) are IN_OBJECT
// macros in the headers of their users: never define them as globals of their own.
class CEventRequest
{
public:
    void Start();                       // 0x5E8C0 (this=EAX)
    bool Reset();                       // 0x5E6C0 (returns true; the one caller ignores it) (this=ECX; clears the request to its defaults)

    int   m_state;                      // +0x00 (2 = started; flow.h's g_eventState)
    int   m_mode;                       // +0x04 0..4 (netsnapshot.h's g_gameMode 0x463AF4)
    int   m_rules[3];                   // +0x08 per-mode rule (the team modes test 2, 3 and 4)
    int   m_used;                       // +0x14
    int   m_numOpponents;               // +0x18 (race modes: second-team cars)
    int   m_numPlayers;                 // +0x1C (online)
    int   m_pad20;                         // +0x20
    int   m_numCars;                    // +0x24
    int   m_numEvents;                  // +0x28 (team crash)
    int   m_pad2C;                         // +0x2C
    int   m_slot;                       // +0x30 the car slot being picked (0x463B20)
    int   m_pad34;                         // +0x34
    int   m_startDamage;                // +0x38 the damage in percent a player's car starts with (g_startDamagePercent)
    int   m_carClasses[kMaxEventCars];  // +0x3C the class each slot's car is picked from
    int   m_pad5C[8];                      // +0x5C
    char  pad7C[0x80 - 0x7C];
    SCarId m_cars[kMaxEventCars];       // +0x80
    int   m_colours[kMaxEventCars];     // +0xC0
    // Used by the team-crash and online set-ups (0x5FB20, 0x5FD30).
    int   m_region;                     // +0xE0 the region shown on the World Tour map
    int   m_padE4;                         // +0xE4
    CgsID m_track;                      // +0xE8 track of the first event
    CgsID m_events[5];                  // +0xF0 the crash events in order (m_numEvents)
    struct CSeriesInfo *m_series;       // +0x118 the event picked on the map (series.h's g_seriesInfo, flowscreens.h's g_pickedSeriesSlot)
    int   m_pad11C[4];                     // +0x11C
    struct CSeriesStage *m_stages[5];   // +0x12C its stages (series.h's g_seriesTable)
    CgsID m_firstEvent;                 // +0x140 (g_tourEvent)
    int   m_pad148;                        // +0x148
    int   m_worldEnv;                   // +0x14C (CB3GameData::Configure's value)
    char  pad150[0x170 - 0x150];        // +0x158 flow.h's g_flowMessage
    unsigned char m_takedownTarget;     // +0x170 10 by default (g_takedownTarget)
    bool  m_trafficOn;                        // +0x171
    bool  m_pad172;                        // +0x172
    bool  m_sameCar;                    // +0x173 team crash: the car picked first is used in all rounds
    bool  m_twoPlayers;                 // +0x174 a second local player
    bool  m_redTeamInfiniteBoost;       // +0x175
    bool  m_languagePicked;                        // +0x176 set when a language is picked (0x463C66)
    bool  m_leaveLobby;                        // +0x177 (online: the mode's slot 51 is called once)

    int  &NumPlayers() { return m_numPlayers; }
    int  &NumEvents() { return m_numEvents; }
    int  &NumOpponents() { return m_numOpponents; }
    int  &WorldEnvValue() { return m_worldEnv; }
};
typedef char CheckSize_CEventRequest[sizeof(CEventRequest) == 0x178 ? 1 : -1];

// The data part of a race set-up (CRaceSetup+0x08, 0x1B0 bytes), cleared as a whole and filled
// through a pointer by the mode handlers (0x5FB20, 0x5FD30, 0x5FF80).
struct SRaceSetupData
{
    CgsID  track;                       // +0x000 (set-up +0x08)
    SCarId cars[12];                    // +0x008 (+0x10)
    CgsID  event;                       // +0x068 (+0x70)
    int    colours[12];                 // +0x070 (+0x78)
    int    numA;                        // +0x0A0 (+0xA8)
    int    numB;                        // +0x0A4 (+0xAC)
    int    numOpponents;                // +0x0A8 (+0xB0)
    char   trackPath[0x1AC - 0xAC];     // +0x0AC (+0xB4) "tracks/../Gamedata.bgd"
    bool   flag;                        // +0x1AC (+0x1B4)
};
typedef char CheckSize_SRaceSetupData[sizeof(SRaceSetupData) == 0x1B0 ? 1 : -1];

// A race set-up the mode handlers fill (the tracker 0x4D4290 is one). +0x00 is a vtable in the
// game; only the data is declared here.
class CRaceSetup
{
public:
    void ApplyCars(CEventRequest *request);     // 0x5EA00 (this=EAX, request on the stack)

    int   m_vtbl;                       // +0x00
    int   m_id;                         // +0x04
    int   m_trackLo;                         // +0x08
    int   m_trackHi;                         // +0x0C
    SCarId m_cars[12];                  // +0x10 team A from [0], team B from [2] (12 as SRaceSetupData: 0x17450 reads [7 + i])
    int   m_eventLo;                         // +0x70
    int   m_eventHi;                         // +0x74
    int   m_colours[12];                // +0x78
    int   m_numA;                       // +0xA8
    int   m_numB;                       // +0xAC
    char  padB0[0x1B8 - 0xB0];
    // Added for 0x5FB20/0x5FD30 (the set-ups are stages: CStageBase, app/stagebase.h).
    class CB3StageLogic *m_mode;            // +0x1B8 the mode's rules object
    void       *m_owner;                // +0x1BC the owning task
    // m_trackLo..padB0 are an SRaceSetupData.
    SRaceSetupData *Data() { return (SRaceSetupData *)&m_trackLo; }
};

// One entry of the directory of Data\LoadScrn.bin, the pictures of the loading screen.
struct SLoadScrnEntry
{
    int m_pad00;                           // +0x00
    int m_pad04;                           // +0x04
    int m_size;                         // +0x08 bytes to read
    int m_offset;                       // +0x0C file offset (without the 0x800 bytes of the header)
};

// The car slots of the race being set up (0x00464018).
class CCarSlots
{
public:
    SLoadScrnEntry m_directory[0x40];                    // +0x000 m_numEntries entries
    char  pad400[0x6B4 - 0x400];                         // +0x400 the menu's and the race displays' pictures (SCarSlotTextures)
    int   m_loadStep;                                    // +0x6B4 step of LoadDirectory
    int   m_pictureStep;                                 // +0x6B8 step of UpdateLoadPicture
    struct CPackedTexture *m_tex[8];                     // +0x6BC packed copy of each slot's car texture
    int   m_colour[8];                                   // +0x6DC colour index, wrapped to the texture's surface count
    struct CPackedTable *m_table;                        // +0x6FC the loaded LoadScrn.bin image
    void *m_image;                                       // +0x700 its first texture
    class IFile *m_file;                                 // +0x704 the open file while a load runs
    signed char m_numEntries;                            // +0x708
    signed char m_cur;                                   // +0x709 the entry being loaded (-1 none)
    bool Set(int index, SCarId car, int colour);         // 0x62DE0 (all on the stack, ret 0x14)
    bool LoadDirectory();                                   // 0x62BD0 (this=EDI; loadscreen.cpp)
    bool UpdateLoadPicture();                                   // 0x62EE0 (this=EDI; loadscreen.cpp)
};
typedef char CheckOffset_CCarSlots_m_tex[(unsigned)&((CCarSlots *)0)->m_tex == 0x6BC ? 1 : -1];

// The online lobby's event list (g_eventList 0x4D41D4 points at it).
struct SEventEntry                      // 0x3E0 bytes
{
    char  pad000[0x390];
    CgsID m_event;                      // +0x390
    CgsID m_track;                      // +0x398
    char  pad3A0[0x3E0 - 0x3A0];
};
struct SEventList
{
    char        pad000[0x260];
    int         m_count;                // +0x260
    char        pad264[0x278 - 0x264];
    SEventEntry m_entries[1];           // +0x278
};

// The key FindEvent searches for: an event and a track id.
struct SEventKey
{
    CgsID m_event;
    CgsID m_track;
};

extern CEventRequest g_eventRequest;    // 0x00463AF0
extern CCarSlots     g_carSlots;        // 0x00464018
#define g_eventList IN_OBJECT(g_game, 0x2d034, SEventList **)  // 0x004D41D4
#define g_tracker IN_OBJECT(g_game, 0x2d0f0, CRaceSetup *)  // 0x004D4290 (= g_game+0x2D0F0)

// The team-crash set-ups for one and two local players (0x004D45D0; 0x004D4798, which is also
// game/raceobj.h's g_special) and their rules objects; the online set-up (0x004D4968).
// The two-player set-up is the member g_game.crashSetup2P (game/raceobj.h); all three are places in g_game.
#define g_crashSetup1P IN_OBJECT(g_game, 0x2d430, CRaceSetup *)  // 0x004D45D0
#define g_onlineSetup IN_OBJECT(g_game, 0x2d7c8, CRaceSetup *)  // 0x004D4968
extern const char *g_gameDataFile;      // 0x003EAF30 "Gamedata.bgd"

CRaceSetup  *SetupTeamCrash(CEventRequest *request);    // 0x5FB20 (request=EAX)
CRaceSetup  *SetupOnlineRace(CEventRequest *request);   // 0x5FD30 (request=EAX)

bool         IsTeamEvent();                             // 0x5EB90
SEventEntry *FindEvent(const SEventKey *key);           // 0x5EBE0 (key=ESI)
CRaceSetup  *SetupTracker(CEventRequest *request);      // 0x5FF80 (request=EDX)

#endif
