// The event request (0x00463AF0): what the front end asks the game to start (mode, event, cars),
// and the race set-ups built from it (eventrecords.cpp, tu 114). Placeholder names.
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

// o4x: ONE object of 0x178 bytes in the game (Reset 0x5E6C0 clears it to the end through one pointer). The front end's names for its
// parts (g_gameMode, g_gameSubMode, g_tourSetup, g_tourTrack, g_tourEvent, g_tourPairs, g_fe_463B70, g_flowMessage, ..) are IN_OBJECT macros
// in the headers of their users: never define them as globals of their own, SetupOnlineRace 0x5FD30 reads here what the flow states wrote there.
class CEventRequest
{
public:
    void Start();                       // 0x5E8C0 (this=EAX)
    bool Reset();                       // 0x5E6C0 (returns true; the one caller ignores it) (this=ECX; clears the request to its defaults)

    int   m_state;                      // +0x00 (2 = started; flow.h's g_fe_463AF0)
    int   m_mode;                       // +0x04 0..4 (netsnapshot.h's g_gameMode 0x463AF4)
    int   m_rules[3];                   // +0x08 per-mode rule (the team modes test 2, 3 and 4)
    int   m_used;                       // +0x14
    char  pad18[0x24 - 0x18];
    int   m_numCars;                    // +0x24
    char  pad28[0x30 - 0x28];
    int   m_30;                         // +0x30 the player slot (0/1) being shown (0x463B20: 0x71AF0's header; m18w)
    char  pad34[0x80 - 0x34];
    SCarId m_cars[kMaxEventCars];       // +0x80
    int   m_colours[kMaxEventCars];     // +0xC0
    // Added for the team-crash and online set-ups (0x5FB20, 0x5FD30). TODO(header): +0x1C and
    // +0x28 are counts inside the pads above.
    char  padE0[0xE8 - 0xE0];
    CgsID m_track;                      // +0xE8 track of the first event
    CgsID m_events[5];                  // +0xF0 the crash events in order (count at +0x28)
    void *m_lobbySlot;                  // +0x118 (o4x: Reset clears five ids, this and nine ints; flowscreens.h's g_fe_463C08, series.h's g_seriesInfo)
    int   m_11C[4];                     // +0x11C
    int   m_seriesTable[5];             // +0x12C (series.h's g_seriesTable)
    CgsID m_firstEvent;                 // +0x140 (g_tourEvent)
    char  pad148[0x171 - 0x148];        // +0x14C WorldEnvValue(), +0x158 flow.h's g_flowMessage, +0x170 the lap count (g_463C60, 10 by default)
    bool  m_171;                        // +0x171
    char  pad172[0x174 - 0x172];
    bool  m_twoPlayers;                 // +0x174 a second local player
    char  pad175[0x176 - 0x175];
    bool  m_176;                        // +0x176 set when a language is picked (0x463C66: headdu.cpp; m18w)
    bool  m_177;                        // +0x177 (online: the mode's slot 51 is called once)

    int  &NumPlayers() { return *(int *)(pad18 + (0x1C - 0x18)); }   // +0x1C (online)
    int  &NumEvents() { return *(int *)pad28; }                       // +0x28 (team crash)
    int  &NumOpponents() { return *(int *)pad18; }                    // +0x18 (race modes: second-team cars)
    int  &WorldEnvValue() { return *(int *)(pad148 + 4); }            // +0x14C (CB3GameData::Configure's value)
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
    int   m_08;                         // +0x08
    int   m_0C;                         // +0x0C
    SCarId m_cars[12];                  // +0x10 team A from [0], team B from [2] (12 as SRaceSetupData: 0x17450 reads [7 + i])
    int   m_70;                         // +0x70
    int   m_74;                         // +0x74
    int   m_colours[12];                // +0x78
    int   m_numA;                       // +0xA8
    int   m_numB;                       // +0xAC
    char  padB0[0x1B8 - 0xB0];
    // Added for 0x5FB20/0x5FD30 (the set-ups are CLink-like tasks: game/raceobj.h).
    class CB3GameMode *m_mode;            // +0x1B8 the mode's rules object
    void       *m_owner;                // +0x1BC the owning task
    // TODO(header): m_08..padB0 are SRaceSetupData.
    SRaceSetupData *Data() { return (SRaceSetupData *)&m_08; }
};

// The car slots of the race being set up (0x00464018).
class CCarSlots
{
public:
    char pad000[0x6BC];
    struct CPackedTexture *m_tex[8];                     // +0x6BC packed copy of each slot's car texture (p177_fe)
    int   m_colour[8];                                   // +0x6DC colour index, wrapped to the texture's surface count
    struct CPackedTable *m_table;                        // +0x6FC the loaded LoadScrn.bin image (p213_fe)
    void *m_image;                                       // +0x700 its first texture
    class IFile *m_file;                                 // +0x704 the open file while a load runs
    signed char m_numEntries;                            // +0x708
    signed char m_cur;                                   // +0x709 the entry being loaded (-1 none)
    bool Set(int index, SCarId car, int colour);         // 0x62DE0 (all on the stack, ret 0x14)
    bool Func_62BD0();                                   // 0x62BD0 (this=EDI; p235_fe, placeholder name; loadscreen.cpp)
    bool Func_62EE0();                                   // 0x62EE0 (this=EDI; p19_fe, placeholder name; loadscreen.cpp)
};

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
// The two-player set-up is the member g_game.crashSetup2P (game/raceobj.h, esc131); all three are places in g_game (n16x).
#define g_crashSetup1P IN_OBJECT(g_game, 0x2d430, CRaceSetup *)  // 0x004D45D0
#define g_onlineSetup IN_OBJECT(g_game, 0x2d7c8, CRaceSetup *)  // 0x004D4968
extern const char *g_gameDataFile;      // 0x003EAF30 "Gamedata.bgd"

CRaceSetup  *SetupTeamCrash(CEventRequest *request);    // 0x5FB20 (request=EAX)
CRaceSetup  *SetupOnlineRace(CEventRequest *request);   // 0x5FD30 (request=EAX)

bool         IsTeamEvent();                             // 0x5EB90
SEventEntry *FindEvent(const SEventKey *key);           // 0x5EBE0 (key=ESI)
CRaceSetup  *SetupTracker(CEventRequest *request);      // 0x5FF80 (request=EDX)

#endif
