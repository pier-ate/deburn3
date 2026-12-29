// The members of the world object (CB3World at 0x0060EA00, which the game calls the entity manager): the race's clock, the roads, the
// traffic, the cars, the event, the loaded track, the race and its racers. The constructor 0x1A9930 (this=ESI) sets up the parts with
// virtual functions, whose tables 0x3B122C, 0x3B11A0, 0x3B1204 and 0x3B11C8 it stores: those must have their real classes here.
//
// app/racetask.h, which very many files include, declares CB3World itself without its members. WorldMembers gives them.
#ifndef WORLD_ENTITYLAYOUT_H
#define WORLD_ENTITYLAYOUT_H

#include <stddef.h>
#include "core/loadsteps.h"

// SEntityLayout::m_loadStep, the steps of PrepareWorld after LOADSTEP_BEGIN. The world is ready after the last one.
enum EWorldLoadStep
{
    WORLDSTEP_2              = 2,       // nothing
    WORLDSTEP_EVENT          = 3,       // the event: grid, markers, traffic, road segments (world/eventdata.cpp)
    WORLDSTEP_SOUNDS         = 4,
    WORLDSTEP_CARS           = 5,       // the racers' cars, one after the other
    WORLDSTEP_RACE_POSITION  = 6,       // without a track (the front end) the loading ends here
    WORLDSTEP_ENVIRONMENT    = 7,       // the track's light and sky ("<track>enviro.dat")
    WORLDSTEP_TRAFFIC_PATHS  = 8,       // the paths of the traffic, still without cars
    WORLDSTEP_STATIC_TRACK   = 9,       // "<track>static.dat"
    WORLDSTEP_A              = 0xA,     // nothing
    WORLDSTEP_B              = 0xB,     // nothing
    WORLDSTEP_CRASH_DIRECTOR = 0xC,
    WORLDSTEP_TRAFFIC_MODELS = 0xD,
    WORLDSTEP_CAMERA_CLIPS   = 0xE,     // the camera's intro and after clips
    WORLDSTEP_OPEN_STREAM    = 0xF,     // the file of the streamed track
    WORLDSTEP_STREAM_1       = 0x10,    // and its first pieces for each local player
    WORLDSTEP_STREAM_2       = 0x11,
    WORLDSTEP_CRASH_PROPS    = 0x12,
    WORLDSTEP_LAST           = 0x13     // nothing is left to load
};

#include "world/entitymgr.h"
#include "world/entitytypes.h"          // SVehicleBankLayout: the cars
#include "cg1/raceclock.h"
#include "ai/airoad.h"                  // CRoadSeg, CRoadTrack
#include "world/trafficlight.h"         // CTrafficPath
#include "world/trafficsystem.h"        // CB3TrafficSystem
#include "world/eventdata.h"            // CB3GameData
#include "world/statictrack.h"
#include "world/worldstream.h"
#include "vehicle/crashdirector.h"      // CB3CrashActionDirector
#include "vehicle/snapshotbuffer.h"
#include "vehicle/raceposition.h"
#include "vehicle/vehiclemodel.h"       // CB3PlayerCar 0x3B11A0, CB3NetworkCar
#include "ai/b3aicar.h"                 // CB3AICar 0x3B1204
#include "fx/breakerstate.h"            // CB3CrashScore
#include "race/flowrecord.h"            // CB3CrashAnalyser

struct CTrackData;                      // camera/trackdata.h

struct CVehicleBankStorage
{
    char data[sizeof(SVehicleBankLayout)];
    CVehicleBankStorage() { EntityMgr_InitBuffers(this); }
    SVehicleBankLayout &Body() { return *(SVehicleBankLayout *)this; }
};

// A car that another console drives.
struct SEntNetworkRacer
{
    CB3NetworkCar racer;
    char          pad[0x1A98 - sizeof(CB3NetworkCar)];
    struct CNetPlayer *m_player;        // +0x1A98 whose car it is (CNetSession::m_players)
    int           m_index;              // +0x1A9C in SEntityLayout::m_networkCars
    char          pad1AA0[0x1AB0 - 0x1AA0];
};

struct SEntityLayout
{
    CRaceClock       m_clock;           // +0x00000
    CRoadSeg         m_roadSegs[64];    // +0x0002C (g_roadSegs)
    CTrafficPath     m_trafficPaths[255];   // +0x0022C (g_trafficPaths), m_numTrafficPaths in use
    CB3TrafficSystem m_traffic;         // +0x04DE0 (g_trafficSystem)
    char             pad3C2E0[8];
    CB3CrashActionDirector m_crashDirector;  // +0x3C2E8 (g_crashActionDirector)
    char             pad3C884[4];
    CSnapshotBuffer  m_snapshot;        // +0x3C888 (g_snapshot)
    CVehicleBankStorage        m_cars;            // +0x3C910 the cars and what has come off them (Cars())
    CB3GameData      m_event;           // +0x1265C0 (g_gameData)
    CB3RacePosition     m_racePosition;         // +0x126B50
    char             pad126B74[0x128C74 - 0x126B74];
    SCrashPropTable  m_crashProps;      // +0x128C74 (g_crashPropTable)
    CB3CrashAnalyser m_crashAnalysers[2];   // +0x128D10 one per local player (g_flowRecords)
    CB3StaticTrack      m_track;           // +0x12ADB0 the track's fixed part; the drawing code sees it as a CMeshRenderer (TrackRenderer())
    CWorldStream     m_streams[2];      // +0x12ADC8 one per view (g_worldStreams)
    CStreamPool      m_streamPool;      // +0x12B160 (g_streamPool)
    CB3CrashScore    m_crashScore;      // +0x12B260 (g_crashScore 0x739C60)
    char             pad12B75C[4];
    int              m_numTrafficPaths; // +0x12B760
    // The tables of the track's data, from here to m_numSplits: g_trackDataTables.
    CTrackData      *m_trackData;       // +0x12B764
    CRoadTrack      *m_roadTracks;      // +0x12B768 m_numRoadTracks of them
    struct SCornerEntry *m_corners; // +0x12B76C (src/ai/aiplanner.cpp)
    void            *m_speedProfiles;   // +0x12B770 the AI's (src/world/eventdata.cpp)
    CVec4           *m_roadPoints;      // +0x12B774
    int              m_numRoadTracks;   // +0x12B778
    int              m_numCorners;    // +0x12B77C
    int              m_numSpeedProfiles;    // +0x12B780
    // The race, from here to the end of m_aiCars: CRaceState (game/racers.h, g_raceState).
    CSplit          *m_splits;          // +0x12B784
    int              m_numSplits;       // +0x12B788
    int              m_numFinished;     // +0x12B78C racers that came to the end of the race
    CgsID            m_trackId;         // +0x12B790 the loaded track, 0 for none
    bool             m_pointToPoint;    // +0x12B798 the track runs from a start to an end, without laps (from the track list, SetWorldTrackID)
    bool             m_trackNameHasM;   // +0x12B799 the fourth letter of the track's name is an M
    bool             m_roadDirection;   // +0x12B79A the way the road is driven
    char             pad12B79B;
    int              m_numRacers;       // +0x12B79C in m_racers
    int              m_numPrepared;     // +0x12B7A0 of them, how many have loaded their car
    int              m_numActiveRacers; // +0x12B7A4 of them, how many are still in the race
    CB3RaceCar      *m_racers[6];       // +0x12B7A8 the racers of this race: some of the cars below
    int              m_numPlayerCars;   // +0x12B7C0 how many of m_playerCars take part,
    int              m_numAICars;       // +0x12B7C4 of m_aiCars
    int              m_numNetworkCars;  // +0x12B7C8 and of m_networkCars
    char             pad12B7CC[4];
    CB3PlayerCar     m_playerCars[2];   // +0x12B7D0 (must stay an array: with two single members the constructor compiles to other code)
    CB3AICar         m_aiCars[5];       // +0x130790
    SEntNetworkRacer m_networkCars[5];  // +0x13BDC0
    bool             m_clockHeld;       // +0x144330 the mode has stopped the race's clock: during the event's info screen, or before the winning replay of an online crash event (g_raceClockHeld)
    bool             m_waitsForTrack;   // +0x144331 the blocks of the track around a player are not loaded yet (g_waitsForTrack)
    bool             m_replayRunning;        // +0x144332 a replay was asked for (StartReplay, src/app/oneplayerstage.cpp; g_replayRunning)
    bool             m_replayPlaying;    // +0x144333 this race is a replay: a copy of m_replayRunning that PrepareWorld takes
    int              m_unread[5];       // +0x144334 -1, and 0 once the world is loaded; nothing reads them
    char             pad144348[8];
    CVec4            m_trackCentre;     // +0x144350 of the road's points,
    CVec4            m_trackMin;        // +0x144360 and the box round them
    CVec4            m_trackMax;        // +0x144370
    bool             m_crashSceneActive;    // +0x144380 the opening flight or the aftermath of a crash event is on: the ear is at the camera and the traffic is heard from farther away
    bool             m_aftermathTint;   // +0x144381 the picture is tinted blue, in the aftermath of a crash event
    char             pad144382[2];
    int              m_loadStep;        // +0x144384 PrepareWorld's: ELoadStep, EWorldLoadStep

    SEntityLayout();                    // 0x1A9930

    CRaceState &Race() { return *(CRaceState *)&m_splits; }
    SVehicleBankLayout &Cars() { return m_cars.Body(); }
    struct CMeshRenderer &TrackRenderer() { return *(struct CMeshRenderer *)&m_track; }
};
#define ENTITYLAYOUT_CHECK(member, offset) typedef char CheckOff_World_##member[offsetof(SEntityLayout, member) == offset ? 1 : -1]
ENTITYLAYOUT_CHECK(m_trafficPaths, 0x22C);
ENTITYLAYOUT_CHECK(m_traffic, 0x4DE0);
ENTITYLAYOUT_CHECK(m_crashDirector, 0x3C2E8);
ENTITYLAYOUT_CHECK(m_snapshot, 0x3C888);
ENTITYLAYOUT_CHECK(m_cars, 0x3C910);
ENTITYLAYOUT_CHECK(m_event, 0x1265C0);
ENTITYLAYOUT_CHECK(m_racePosition, 0x126B50);
ENTITYLAYOUT_CHECK(m_crashProps, 0x128C74);
ENTITYLAYOUT_CHECK(m_crashAnalysers, 0x128D10);
ENTITYLAYOUT_CHECK(m_track, 0x12ADB0);
ENTITYLAYOUT_CHECK(m_streams, 0x12ADC8);
ENTITYLAYOUT_CHECK(m_streamPool, 0x12B160);
ENTITYLAYOUT_CHECK(m_crashScore, 0x12B260);
ENTITYLAYOUT_CHECK(m_numTrafficPaths, 0x12B760);
ENTITYLAYOUT_CHECK(m_splits, 0x12B784);
ENTITYLAYOUT_CHECK(m_trackId, 0x12B790);
ENTITYLAYOUT_CHECK(m_racers, 0x12B7A8);
ENTITYLAYOUT_CHECK(m_playerCars, 0x12B7D0);
ENTITYLAYOUT_CHECK(m_aiCars, 0x130790);
ENTITYLAYOUT_CHECK(m_networkCars, 0x13BDC0);
ENTITYLAYOUT_CHECK(m_clockHeld, 0x144330);
ENTITYLAYOUT_CHECK(m_trackCentre, 0x144350);
ENTITYLAYOUT_CHECK(m_loadStep, 0x144384);
// CB3World is 0x144388 bytes; the vectors round this up to the next multiple of 16.
typedef char CheckSize_SEntityLayout[sizeof(SEntNetworkRacer) == 0x1AB0 && sizeof(SEntityLayout) == 0x144390 ? 1 : -1];

inline SEntityLayout *WorldMembers(CB3World *world) { return (SEntityLayout *)world; }

#endif
