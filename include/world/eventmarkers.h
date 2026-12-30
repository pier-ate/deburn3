// CEventMarkers: g_eventMarkers (0x00734FC0), the loaded data of the event: the start grid, the banners that hang over the road
// at the start line, the finish and the checkpoints, and the pickups and the ramps of a crash event. CB3GameData
// (world/eventdata.h) is the same object with the functions that load it; both names are the original's or tied to a function.
#ifndef WORLD_EVENTMARKERS_H
#define WORLD_EVENTMARKERS_H

#include "core/vec4.h"
#include "score/scoregate.h"

// core/matrix.h must not be included here: 0x5F0A0, 0x5F4A0 and 0x5FD30 (src/game/eventrecords.cpp) would change.
class CGtTexture;                       // track/texdict.h
struct CTrackSplines;                   // camera/trackscene.h
struct CTrackData;                      // camera/trackdata.h
struct CEventIndex;                     // the next two: src/world/eventdata.cpp
struct CEventShared;
class CEventDataReader;                 // world/eventdata.h

#include "core/loadsteps.h"

// CEventMarkers::m_loadStep, the steps of CB3GameData::Prepare between LOADSTEP_BEGIN and LOADSTEP_READY. Each reads one part of
// the file, and most of them first set up the part that the step before has read.
enum EEventStep
{
    EVENTSTEP_OPEN         = 2,
    EVENTSTEP_READ_INDEX   = 3,
    EVENTSTEP_READ_SHARED  = 4,         // the rivals and traffic that the single races of the track share
    EVENTSTEP_FIND_EVENT   = 5,
    EVENTSTEP_READ_HEADER  = 6,
    EVENTSTEP_SEEK_PLACES  = 7,
    EVENTSTEP_READ_PLACES  = 8,         // grid, markers, pickups, ramps
    EVENTSTEP_SEEK_TRAFFIC = 9,
    EVENTSTEP_READ_TRAFFIC = 10,
    EVENTSTEP_SEEK_SPLINES = 11,
    EVENTSTEP_READ_SPLINES = 12,        // the paths of the traffic
    EVENTSTEP_SEEK_ROAD    = 13,
    EVENTSTEP_READ_ROAD    = 14,        // the road segments that the computer drivers and the race positions use
    EVENTSTEP_SET_UP_ROAD  = 15
};

// ---- What the event's file holds ----

// What a pickup gives.
enum EPickupKind
{
    PICKUP_BOOST = 0,
    PICKUP_CASH_1 = 1,                  // three sizes of cash bonus
    PICKUP_CASH_2 = 2,
    PICKUP_CASH_3 = 3,
    PICKUP_HEARTBREAKER = 4,
    PICKUP_MULTIPLIER_1 = 5,
    PICKUP_MULTIPLIER_2 = 6,
    PICKUP_CRASHBREAKER = 7,
    PICKUP_STEAL = 8                    // takes the other player's score
};

// A pickup of the event's file.
struct CB3CrashModePickupStruct         // 0x20 bytes
{
    CVec4         m_pos;                // +0x00
    unsigned char m_kind;               // +0x10 EPickupKind
    unsigned char m_modes;              // +0x11 which sort of round it is for: 1 plain, 2 cooperative, 4 battle
    char          m_pad12[0x20 - 0x12];
};

enum ERampKind                          // CB3CrashModeRampStruct::kind
{
    RAMP_SMALL    = 0,
    RAMP_LARGE    = 1,
    RAMP_TILTED_A = 2,                  // the two that are higher on one side than on the other
    RAMP_TILTED_B = 3
};

// A crash ramp of the event's file.
struct CB3CrashModeRampStruct           // 0x50 bytes
{
    CVec4 row0;                         // +0x00
    CVec4 row1;                         // +0x10
    CVec4 row2;                         // +0x20
    CVec4 pos;                          // +0x30
    int   kind;                         // +0x40 ERampKind
};

// A place on the start grid.
struct CStartPlace                      // 0x50 bytes
{
    CVec4   m_rows[4];                  // +0x00 a CMatrix
    int     m_streamSection;            // +0x40 the track section it lies in
    char    pad44[0x50 - 0x44];
};

// The header of one event.
struct CEventHeader
{
    char  profiles[6 * 0x98];           // +0x000 per AI driver (CAIProfileRec, src/ai/b3aidriver.cpp)
    char  pad390[0x3A0 - 0x390];
    enum { LIMIT_GOLD, LIMIT_SILVER, LIMIT_BRONZE };
    float m_medalLimits[3];             // +0x3A0 by LIMIT_: takedowns, in a crash event money, in a Burning Lap seconds
    int   m_crashBreakerCars;           // +0x3AC cars that have to crash before the player gets the Crash Breaker
    char  pad3B0[0x3B4 - 0x3B0];
    int   numProfiles;                  // +0x3B4
    int   m_numLaps;                    // +0x3B8 (CRaceStage::GetNumLaps)
    int   dataSize, dataOffset;         // +0x3BC, +0x3C0 the CEventPlaces
    int   trafficSize, trafficOffset;   // +0x3C4, +0x3C8 the CTrackScene
    int   splinesSize, splinesOffset;   // +0x3CC, +0x3D0 the CTrackSplines
    int   trackSize, trackOffset;       // +0x3D4, +0x3D8 the CTrackData
    char  pad3DC[0x800 - 0x3DC];
};
typedef char CheckSize_CEventHeader[sizeof(CEventHeader) == 0x800 ? 1 : -1];

// The places of the event.
struct CEventPlaces
{
    CStartPlace  m_grid[6];             // +0x000 the start grid
    CScoreGate   m_checks[2];           // +0x1E0 the start markers
    CScoreGate   m_finishes[2];         // +0x220 the finish markers
    CScoreGate   m_splitMarkers[12];    // +0x260 the checkpoints
    CB3CrashModePickupStruct *m_pickups;    // +0x3E0 (an offset in the file, like the next)
    CB3CrashModeRampStruct   *m_ramps;      // +0x3E4
    int          pad3E8;                // +0x3E8 5 in every event's data, but nothing reads it
    int          m_numChecks;           // +0x3EC
    int          m_numFinishes;         // +0x3F0
    int          m_numSplitMarkers;     // +0x3F4
    int          m_numPickups;          // +0x3F8
    int          m_numRamps;            // +0x3FC
};
typedef char CheckSize_CEventPlaces[sizeof(CEventPlaces) == 0x400 ? 1 : -1];

// ---- What is on the road ----

// A pickup on the road in crash mode: Update tests whether a car drives through it and gives the award.
struct CB3CrashPickup                   // 0x10 bytes
{
    CB3CrashModePickupStruct *m_rec;    // +0x00
    float     m_takenTime;              // +0x04
    char      m_taken;                  // +0x08
    char      m_justTaken;              // +0x09 the effects have still to show it (SFxBurstReq, fx/effectsmanager.h)
    char      m_takenBy;                // +0x0A the racer, -1 = none
    char      m_pad0B;
    CGtTexture *m_texture;                // +0x0C

    void Update(float time);            // 0x0017C170 (this and time on the stack, ret 8; src/fx/crashpickups.cpp)
};
// The same, for the function that draws its picture (src/fx/crashpickups.cpp).
struct CPickupMarker : public CB3CrashPickup
{
    void Draw(int player);            // 0x0017CBB0 (this=EBX, player pushed, ret 4)
};

// The six corner points of a crash ramp, by the kind of the ramp; Update finds the nearest one to each
// racer's car (src/fx/crashramps.cpp).
struct CB3CrashRamp                     // 0x70 bytes
{
    CVec4 m_points[6];
    const CB3CrashModeRampStruct *m_rec;
    char m_pad64[0x0C];

    void Update(float *nearestFirst, float *nearestOthers, int numRacers);    // 0x0017D0F0 (this EAX, ret 0xC)
    bool Setup(const char *rec);                      // 0x0017CE70 (this EAX, rec ECX)
};
// The same, for the function that draws the ramp with a texture (src/fx/crashramps.cpp).
struct CRampMarker : public CB3CrashRamp
{
    void Draw(int texture);           // 0x0017D1F0 (this=EDI, texture pushed, ret 4)
};

// A banner over the road.
struct CMarkerBoard
{
    const CScoreGate *m_place;          // +0x00

    void Draw(int material, const CVec4 *colour);   // 0x0019AAC0 (src/world/markerboard.cpp)
};

// The marker of a start line or finish. Only those of a finish are ever drawn.
struct CLineMarker : public CMarkerBoard    // 0x10 bytes
{
    CGtTexture *m_checkTexture;           // +0x04 "check", for a finish that is not yet the last lap's
    CGtTexture *m_texture;                // +0x08 "finish"; a start marker gets none
    bool      m_isFinish;               // +0x0C

    void Reset()
    {
        m_texture = 0;
        m_isFinish = false;
        m_checkTexture = 0;
        m_place = 0;
    }
};

// The marker of a checkpoint.
struct CSplitMarker : public CMarkerBoard   // 8 bytes
{
    CGtTexture *m_texture;                // +0x04
};

// CEventMarkers::m_rivalSet: which set of AI drivers a single race takes from CEventShared, by the class of the player's car
// (CB3GameData::Configure). The order is not that of EVehicleClass.
enum ERivalSet
{
    RIVALSET_OTHER   = 0,               // for any other class
    RIVALSET_COMPACT = 1,
    RIVALSET_SPORTS  = 2,
    RIVALSET_COUPE   = 3,
    RIVALSET_MUSCLE  = 4,
    RIVALSET_SUPER   = 5,
    RIVALSET_NONE    = 9
};

// What the event's file (Gamedata.bgd) puts on the track: pickups and ramps of a crash event, start places, lines and checkpoints, with
// the file itself in memory. There is one (g_eventMarkers), the base of CB3GameData (world/eventdata.h), which loads it.
struct CEventMarkers
{
    CB3CrashPickup  m_pickups[20];      // +0x000 the first m_numPickups are used
    CB3CrashRamp    m_ramps[5];         // +0x140
    CStartPlace    *m_startPlaces[6];   // +0x370 the places on the start grid, by racer slot or as the mode deals them out
    CLineMarker     m_lineMarkers[4];   // +0x388 0 and 1: start markers, 2 and 3: finish markers
    CSplitMarker    m_splitMarkers[12]; // +0x3C8 the checkpoints
    int             m_nearRampKinds[2]; // +0x428 (g_nearRampKinds)
    CGtTexture       *m_pickupTextures[9];    // +0x430 by EPickupKind
    CGtTexture       *m_rampTexture;      // +0x454
    char            m_filePath[0x100];  // +0x458 "tracks/US/C1_V1/Gamedata.bgd"
    int             m_eventId[2];    // +0x558 the event's CgsID, of any kind of event
    CEventIndex    *m_index;            // +0x560 the memory for all of the file, 0 = none; its index is read to the start
    CEventHeader   *m_header;           // +0x564
    CEventShared   *m_shared;           // +0x568
    CEventPlaces   *m_places;           // +0x56C
    CTrackSplines  *m_splines;          // +0x570
    CTrackData     *m_trackData;        // +0x574
    CEventDataReader *m_file;           // +0x578
    int             m_rivalSet;             // +0x57C ERivalSet
    int             m_trafficSet;            // +0x580 which of the shared sets of traffic, 3 = none (CEventRequest::m_trafficSet; always 0)
    int             m_loadStep;         // +0x584 step of CB3GameData::Prepare: ELoadStep, EEventStep
    bool            m_588;              // +0x588 written, never read
    bool            m_trackSet;         // +0x589
    bool            m_eventSet;         // +0x58A
    bool            m_sharedTraffic;    // +0x58B rivals and traffic come from m_shared (a single race of one or two players)
    unsigned char   m_numPickups;       // +0x58C pickups on the road in this mode

    // The number of checkpoints. Header inline; out-of-line copy at 0x0018C260 (head of vehicle/networkcarsetup; this in ECX).
    int  NumSplitMarkers() const
    {
        int value = 0;
        if (m_index)
            value = m_places->m_numSplitMarkers;
        return value;
    }
    int  NumChecks() const
    {
        int value = 0;
        if (m_index)
            value = m_places->m_numChecks;
        return value;
    }
    int  NumFinishes() const
    {
        int value = 0;
        if (m_index)
            value = m_places->m_numFinishes;
        return value;
    }
    // Draws the markers for one local player. 0x0018BF70 (vehicle/eventmarkers; this=ESI, player on the stack, ret 4).
    void DrawMarkers(int player);
    // The money for the three medals of a crash event.
    void GetMedalLimits(int *bronze, int *silver, int *gold) const;
};
typedef char CheckSize_CEventMarkers[sizeof(CEventMarkers) == 0x590 ? 1 : -1];

#include "core/inobject.h"
#define g_eventMarkers IN_OBJECT(g_world, 0x1265c0, CEventMarkers *)  // 0x00734FC0

#endif
