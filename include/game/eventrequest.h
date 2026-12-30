// The event request (0x00463AF0): what the front end asks the game to start (mode, event, cars),
// and the race set-ups built from it (src/game/eventrecords.cpp).
#ifndef GAME_EVENTREQUEST_H
#define GAME_EVENTREQUEST_H

#include "core/inobject.h"
#include "core/defs.h"
#include "app/stagebase.h"              // CStageBase, whose `setup` is filled here
#include "game/gamemodes.h"             // GAMEMODE_, SINGLE_, MULTI_, EVENTSTATE_
#include "game/racesetup.h"             // SCarId

enum { kMaxEventCars = 8 };

// What the player chose in the menus. One object of 0x178 bytes; Reset 0x5E6C0 clears it. The front end's names for its parts
// (g_gameMode, g_gameSubMode, g_tourSetup, g_tourTrack, g_tourEvent, g_tourPairs, g_onlineCarId, g_flowFilm, ..) are IN_OBJECT
// macros in the headers of their users: never define them as globals of their own.
class CEventRequest
{
public:
    void Start();                       // 0x5E8C0 (this=EAX)
    bool Reset();                       // 0x5E6C0 (returns true; the one caller ignores it) (this=ECX; clears the request to its defaults)
    // 0x5FFD0 (this=ESI, ret 4; frontend/eventcars.cpp): the opponents' cars, slots m_slot to m_slot + m_numOpponents - 1, at
    // random from the class `cls`, with a colour each so that no two are the same car in the same colour.
    void PickRandomCars(int cls);
    // 0x60120 (this and cls on the stack, ret 8): one car of the class, used at most three times; one that is unlocked if
    // there is any.
    CgsID PickCar(int cls);

    int   m_state;                      // +0x00 EVENTSTATE_ (flow.h's g_eventState)
    int   m_mode;                       // +0x04 GAMEMODE_ (snapshotbuffer.h's g_gameMode 0x463AF4)
    // +0x08 the kind of event: [0] a single event's, SINGLE_; [1] with several players at this console and [2] online, MULTI_
    int   m_rules[3];
    int   m_used;                       // +0x14 how many of m_cars are the local players' (the Setup.. functions); the computer's follow
    int   m_numOpponents;               // +0x18 cars of the computer
    int   m_numPlayers;                 // +0x1C (online)
    int   m_pad20;                         // +0x20
    int   m_numCars;                    // +0x24
    int   m_numEvents;                  // +0x28 (Crash Party)
    int   m_pad2C;                         // +0x2C
    int   m_slot;                       // +0x30 the car slot being picked (0x463B20)
    int   m_pad34;                         // +0x34
    int   m_startDamage;                // +0x38 the damage in percent a player's car starts with (g_startDamagePercent)
    int   m_carClasses[kMaxEventCars];  // +0x3C the class each slot's car is picked from
    int   m_pad5C[8];                      // +0x5C
    char  pad7C[0x80 - 0x7C];
    SCarId m_cars[kMaxEventCars];       // +0x80
    int   m_colours[kMaxEventCars];     // +0xC0
    int   m_region;                     // +0xE0 the region shown on the World Tour map
    int   m_padE4;                         // +0xE4
    CgsID m_track;                      // +0xE8 track of the first event
    CgsID m_events[5];                  // +0xF0 the crash events in order (m_numEvents)
    struct CChallengeInfo *m_series;       // +0x118 the event picked on the map (series.h's g_seriesInfo)
    int   m_pad11C[4];                     // +0x11C
    struct CChallengeStage *m_stages[5];   // +0x12C its stages (series.h's g_seriesTable)
    CgsID m_firstEvent;                 // +0x140 (g_tourEvent)
    int   m_pad148;                        // +0x148
    int   m_trafficSet;                   // +0x14C which of the shared sets of traffic a single race takes (CB3GameData::Configure); the menus always choose 0
    char  pad150[0x164 - 0x150];        // +0x158 flow.h's g_flowFilm
    float m_unread[3];                  // +0x164 set to 1 by Reset, no reader found
    unsigned char m_takedownTarget;     // +0x170 10 by default (g_takedownTarget)
    bool  m_trafficOn;                        // +0x171
    bool  m_pad172;                        // +0x172
    bool  m_sameCar;                    // +0x173 Crash Party: the car picked first is used in all rounds
    bool  m_twoPlayers;                 // +0x174 a second local player
    bool  m_redTeamInfiniteBoost;       // +0x175
    bool  m_languagePicked;                        // +0x176 set when a language is picked (0x463C66)
    bool  m_leaveLobby;                        // +0x177 online, the game starts from the lobby: SetupOnlineRace calls
                                        // the mode's LeaveLobby once

    int  &NumPlayers() { return m_numPlayers; }
    int  &NumEvents() { return m_numEvents; }
    int  &NumOpponents() { return m_numOpponents; }
    int  &TrafficSet() { return m_trafficSet; }
    // A car's id as one number.
    __forceinline CgsID &CarId(int i) { return *(CgsID *)&m_cars[i]; }
};
typedef char CheckSize_CEventRequest[sizeof(CEventRequest) == 0x178 ? 1 : -1];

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
    // m_loadStep, between LOADSTEP_BEGIN and LOADSTEP_READY (core/loadsteps.h).
    enum { LOAD_OPEN_FILE = 2, LOAD_READ_DIRECTORY = 3, LOAD_TAKE_DIRECTORY = 4, LOAD_TAKE_BUFFERS = 5 };
    // m_pictureStep.
    enum { PICTURE_OPEN_FILE = 0, PICTURE_SEEK = 1, PICTURE_READ = 2, PICTURE_FINISH = 3 };

    SLoadScrnEntry m_directory[0x40];                   // +0x000 m_numEntries entries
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
    bool LoadDirectory();                                   // 0x62BD0 (this=EDI; frontend/carslots.cpp)
    bool UpdateLoadPicture();                                   // 0x62EE0 (this=EDI; frontend/carslots.cpp)
};
typedef char CheckOffset_CCarSlots_m_tex[(unsigned)&((CCarSlots *)0)->m_tex == 0x6BC ? 1 : -1];

// Data/stagehed.bin (g_eventList 0x4D41D4 points at it): every event on every track, with the cars that take part.
// The order is the track, then the event, as in CChallengeStage.
struct SEventEntry                      // 0x3E0 bytes
{
    char  pad000[0x390];                // six cars, SCarPick in eventrecords.cpp
    CgsID m_track;                      // +0x390
    CgsID m_event;                      // +0x398
    char  pad3A0[0x3E0 - 0x3A0];
};
// The list itself: the number of events and the events.
struct SEventList
{
    char        pad000[0x260];
    int         m_count;                // +0x260
    char        pad264[0x278 - 0x264];
    SEventEntry m_entries[1];           // +0x278
};

// The key FindEvent searches for: the start of a CChallengeStage.
struct SEventKey
{
    CgsID m_track;                      // +0x00
    CgsID m_event;                      // +0x08
};

extern CEventRequest g_eventRequest;    // 0x00463AF0
extern CCarSlots     g_carSlots;        // 0x00464018
#define g_eventList IN_OBJECT(g_game, 0x2d034, SEventList **)  // 0x004D41D4

// The stages that the Setup.. functions prepare, places in g_game (game/b3game.h; the classes are in app/racetask.h):
#define g_carViewer IN_OBJECT(g_game, 0x2d0f0, CStageBase *)  // 0x004D4290 the car viewer (CCarViewer, app/carviewer.h)
#define g_onePlayerStage IN_OBJECT(g_game, 0x2d430, CStageBase *)  // 0x004D45D0 any race of one player
#define g_splitScreenStage IN_OBJECT(g_game, 0x2d5f8, CStageBase *)  // 0x004D4798 split screen: any race of two players
#define g_onlineSetup IN_OBJECT(g_game, 0x2d7c8, CStageBase *)  // 0x004D4968 online
extern const char *g_gameDataFile;      // 0x003EAF30 "Gamedata.bgd"

CStageBase  *SetupCrashParty(CEventRequest *request);    // 0x5FB20 (request=EAX)
CStageBase  *SetupOnlineRace(CEventRequest *request);   // 0x5FD30 (request=EAX)

bool         IsCrashEventRequested();                             // 0x5EB90
SEventEntry *FindEvent(const SEventKey *key);           // 0x5EBE0 (key=ESI)
CStageBase  *SetupCarViewer(CEventRequest *request);      // 0x5FF80 (request=EDX)

#endif
