// CB3World, the object at 0x0060EA00: construction, loading, the race's start and update (0x1A98F0-0x1AB5F0; B3World.cpp on the PS2).
// Drawing it is in entitymgr.cpp.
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

// The file's own constants, in the game's order.
const float krEntityRange       = 20.0f;                                // no reader found
const float krRaceTimeLimit     = 1800.0f;                              // 0x003A5FF0 half an hour
const float krLongRaceTimeLimit = 2400.0f;                              // 0x003A5FF4
inline float UnplacedConstants519(float r) { return r * krEntityRange; }
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"
#include <stddef.h>
#include <xtl.h>
#include "ai/airoad.h"
#include "world/eventdata.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"
#include "world/entitymgr.h"
#include "world/entitytypes.h"
#include "world/entitylayout.h"
#include <new>
#include "app/racetask.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "game/input.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "vehicle/snapshotbuffer.h"
#include "race/flowrecord.h"
#include "world/environment.h"
#include "render/instancedmesh.h"
#include "cg1/intersection.h"
#include "physics/physicsdebug.h"
#include "physics/cardamage.h"          // SCarDefinition, SCarDamage
#include "rw/rwcore.h"
#include "app/feloadtask.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/eventrequest.h"
#include "frontend/feview.h"
#include "net/netsession.h"             // g_netSession
#include "gamemodes/memorymanagerxbox.h"

#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 (g_flowRecords[2])
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#include "render/viewrender.h"
#include "gamemodes/gamemode.h"
#include <math.h>
#include "core/maths.h"
#include <stdlib.h>
#include "race/playerflow.h"
#include "render/carmeshdraw.h"
#include "vehicle/vehiclesim.h"
#include "game/memoryblock.h"
#include "world/trafficsystem.h"
#include "world/eventdata.h"
#include "ai/aiavoidance.h"
#include "vehicle/vehiclemodel.h"
#include "fx/effectsmanager.h"
#include "render/flare.h"
#include "hud/hudwidget.h"
#include <math.h>
#include "audio/audiogame.h"
#include "vehicle/raceposition.h"
#include "world/statictrack.h"
#include "cg1/unicode.h"
#define g_worldAudioMgr IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#include "core/textbank.h"                                      // g_textBank 0x004D532C
#define g_worldCameraManagers IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
#include "vehicle/entitycontacts.h"
#include "camera/cameratuning.h"
#include "world/texanim.h"
#include "fx/effectsmanager.h"
#include "render/viewrender.h"
#include "fx/crashtags.h"
#include "world/eventmarkers.h"
#include "app/appstate.h"
#include "cg1/twod.h"
#include <math.h>
#include "render/carshadow.h"
#include "core/vec2.h"

// FUNCTION: 0x001a98f0
// Copies a wide-character name (15 characters at most, always terminated) into a racer.
void SetRacerName(CRacer *racer, const short *src)
{
    short *dst = (short *)racer->progress.name;
    short *end = dst + 15;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}
// The header's CVehicleBankStorage (opaque bytes) constructs the body in place through this.
inline void EntityMgr_InitBuffers(void *p)
{
    ((SVehicleBankLayout *)p)->SVehicleBankLayout::SVehicleBankLayout();
}

// FUNCTION: 0x001a9930 ??0SEntityLayout@@QAE@XZ
SEntityLayout::SEntityLayout()
{
}

// The cars' virtual functions, written out (vehicle/cartables.h says why). A class table is a selectany object in the file that has the
// constructors, and stands among that file's strings, not among its constants.
CLASS_TABLE const SPropCarTable g_vtPropCar40 = {                                   // 0x003B1108
    CAR_SLOT(CB3CollidingBody::UpdateBodyPart), CAR_SLOT(CB3CollidingBody::FreePart), CAR_SLOT(CB3CollidingBody::Arm), CAR_SLOT(CB3CollidingBody::ResetAndSkipStep),
    CAR_SLOT(CB3CollidingBody::CollideLoosePart), CAR_SLOT(SStreamedBody::IsOutsideStream) };
CLASS_TABLE const SPropCarTable g_vtPropCar20 = {                                   // 0x003B1120
    CAR_SLOT(CVehicle::UpdateProp), CAR_SLOT(CVehicle::FreeProp), CAR_SLOT(CB3CollidingBody::Arm), CAR_SLOT(CB3CollidingBody::Reset),
    CAR_SLOT(CVehicle::CollidePropWithWorld), CAR_SLOT(SStreamedBody::IsOutsideStream) };
// The network car.
CLASS_TABLE const SRaceCarTable g_vtNetworkCar = {                                  // 0x003B1138
    CAR_SLOT(CNetworkCarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashing), CAR_SLOT(CVehicle::StopCrashing),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream), CAR_SLOT(CNetworkCarSlots::SetInput),
    CAR_SLOT(CNetworkCarSlots::SetUpCollisionBools), CAR_SLOT(CCarView::DoCrashBreaker), CAR_SLOT(CNetworkCarSlots::Controls) };
// The local player's car.
CLASS_TABLE const SLocalCarTable g_vtLocalCar = {                                   // 0x003B1160
    CAR_FREE(PlayerCarUpdate), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashingPlayer), CAR_SLOT(CVehicle::StopCrashingPlayer),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream), CAR_SLOT(CVehicle::InitRacerSlot),
    CAR_SLOT(CVehicle::NoHitsWhenRetired), CAR_SLOT(CVehicle::DoCrashBreaker), CAR_SLOT(CVehicle::GetDrivingControls) };
CLASS_TABLE const SCarTable g_vtCarBase = {                                         // 0x003B1188
    CAR_SLOT(CVehicle::CrashStep), CAR_SLOT(SCarNoSlot::None), CAR_SLOT(CB3VehiclePhysics::Arm), CAR_SLOT(CB3VehiclePhysics::Reset),
    CAR_FREE(CarGatherContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream) };
CLASS_TABLE const SPoolCarTable g_vtPoolCar = {                                     // 0x003B11EC
    CAR_FREE(PoolCarUpdate), CAR_SLOT(CB3TrafficPhysics::ReleaseCrashed), CAR_SLOT(CB3VehiclePhysics::Arm), CAR_SLOT(CB3TrafficPhysics::StopCrashing),
    CAR_FREE(CarGatherContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream) };
// The computer's car.
CLASS_TABLE const SRaceCarTable g_vtAICar = {                                       // 0x003B1240
    CAR_SLOT(CAICarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashing), CAR_SLOT(CVehicle::StopCrashing),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream), CAR_SLOT(CVehicle::InitRacerSlotBase),
    CAR_SLOT(SCarNoSlot::None), CAR_SLOT(CCarView::DoCrashBreaker), CAR_SLOT(CAICarSlots::Controls) };

// ---- 0x1A99F0: the constructor of the manager's CVehicleBankStorage block (0xE9CB0 bytes at +0x3C910) ----
// Only the embedded vehicle-record classes are constructed: 2 + 5 + 5 + 0x40 objects of one wheel-bearing
// base class (vtable 0x3B1188 while its arrays are built), then 0x20 + 0x40 plain vtable-only records.
// 0x1A9C40 (return this) is the element constructor handed to the vector constructor iterator.
// FUNCTION: 0x001a99f0 ??0SVehicleBankLayout@@QAE@XZ
// The member arrays are declared in world/entitytypes.h.
SVehicleBankLayout::SVehicleBankLayout()
{
}

// FUNCTION: 0x001a9c40
SEmptyRecord *SEmptyRecord::EmptyConstructor()
{
    return this;
}

extern D3DSurface *g_effectTarget;              // 0x004A1D04 (render/skydome.cpp)

struct CVehicleBank;
void __stdcall ResetVehicleBank(CVehicleBank *bank);         // 0x00110280 (src/vehicle/entitytable.cpp)
void BuildSkyDome(int pass);                         // 0x00032020 (src/render/skydome.cpp)
extern CB3EffectsManager g_effectsManager;                                  // 0x005A9A00
extern D3DVertexBuffer *g_effectVB;                     // 0x004A1CF8
extern int   g_skyDomeUpperIndexData;                           // 0x004A1CFC
extern int   g_skyDomeLowerIndexData;                          // 0x004A1D00
extern char  g_skyDomeUpperIndices[];                                // 0x0045BC18 (placeholder)
extern char  g_skyDomeLowerIndices[];                                // 0x0045C698 (placeholder)
extern int   g_skyDomeIndexCount;                                  // 0x0045D120 (placeholder)
extern int   g_45D124;                                  // 0x0045D124 only cleared, by Construct

// FUNCTION: 0x001a9c50 ?Construct@CB3World@@QAEXXZ
// Puts the world and everything in it into the starting state (once, from CB3Game::Init). The stores through `late`,
// `track` and `snap` must stay so. ResetAIDriver takes the car's index and ignores it.
void CB3World::Construct()
{
    CONV_STACK_THIS();
    SEntityLayout *w = WorldMembers(this);
    CRaceState *track = &w->Race();
    track->trackIdLo = 0;
    track->trackIdHi = 0;
    track->pointToPoint = false;
    track->trackNameHasM = false;
    track->numRacers = 0;
    track->numActiveRacers = 0;
    w->m_track.m_loaded = false;
    w->m_track.m_data = 0;
    w->m_track.m_loadId = 0;
    w->m_track.m_state = LOADSTEP_BEGIN;
    w->m_streams[0].Reset();
    w->m_streams[1].Reset();
    memset(w->m_streamPool.m_blocksA, 0, sizeof(w->m_streamPool.m_blocksA));
    memset(w->m_streamPool.m_blocksB, 0, sizeof(w->m_streamPool.m_blocksB));
    int *late = &w->m_streamPool.m_section;
    w->m_streamPool.m_moved = true;
    w->m_streamPool.m_state = LOADSTEP_BEGIN;
    late[0] = 0;
    late[1] = 0;                            // m_unread
    w->m_traffic.ResetAll();
    w->m_crashDirector.m_ramFrontCorner = 0.25f;
    w->m_crashDirector.m_ramBackCorner = 0.6f;
    w->m_crashDirector.m_ramSide = 0.6f;
    w->m_crashDirector.m_ramFront = 0.6f;
    w->m_crashDirector.m_ramBack = 0.6f;
    w->m_crashDirector.m_ramWorld = 0.0833f;            // .rdata 0x3B17C0
    w->m_crashDirector.m_ramLowSpeed = 1.0f;
    w->m_crashDirector.m_registered = false;
    w->m_crashDirector.m_prepared = 0;
    w->m_crashDirector.m_startValue0C = false;
    w->m_crashDirector.m_debugEffect = DEBUGCRASH_NONE;
    int *snap = &w->m_snapshot.m_error;
    int lock = g_memoryManager.m_snapshotBuffer.TryAcquire(g_memoryManager.mode);
    w->m_snapshot.data = (void *)lock;
    int size = g_memoryManager.m_snapshotBuffer.size;
    w->m_snapshot.base = lock;
    w->m_snapshot.cur = lock;
    w->m_snapshot.highWater = lock;
    snap[0] = 0;
    snap[4] = size;                         // m_size
    snap[5] = 0;                            // m_align
    w->m_snapshot.packetsRead = 0;
    w->m_snapshot.packetsWritten = 0;
    w->m_snapshot.replaying = false;
    ResetVehicleBank((CVehicleBank *)&w->m_cars);
    w->m_event.Reset();
    CB3CrashScore *crashScore = &w->m_crashScore;
    w->m_crashProps.lock = 0;
    w->m_crashProps.mats = 0;
    w->m_crashProps.kinds = 0;
    w->m_crashProps.numMats = 0;
    w->m_crashProps.typeCount = 0;
    w->m_crashProps.looseCount = 0;
    w->m_crashProps.lists = 0;
    w->m_crashProps.counts = 0;
    crashScore->Construct();
    w->m_crashAnalysers[0].Setup();
    w->m_crashAnalysers[1].Setup();
    w->m_racers[0] = 0;
    w->m_racers[1] = 0;
    w->m_racers[2] = 0;
    w->m_racers[3] = 0;
    w->m_racers[4] = 0;
    w->m_racers[5] = 0;
    for (int i = 0; i < 0x40; i++)
        *(int *)&w->m_roadSegs[i] = i;      // m_id and the bytes behind it
    w->m_numPlayerCars = 1;
    w->m_numAICars = 0;
    w->m_numNetworkCars = 0;
    w->m_replayPlaying = false;
    w->m_replayRunning = false;
    w->m_crashSceneActive = false;
    w->m_aftermathTint = false;
    for (int i = 0; i < 2; i++) {
        CB3PlayerCar *car = &w->m_playerCars[i];
        car->m_playerIndex = i;
        ResetAIDriver((CB3AICar *)car, i);
        RacerOf(car)->progress.kind = RACERKIND_PLAYER;
        car->m_watching = false;
        RacerOf(car)->progress.crashRecorder = (SFxObj *)car->m_crashRecorder;
    }
    for (int i = 0; i < 5; i++) {
        CB3AICar *car = &w->m_aiCars[i];
        ResetAIDriver(car, i);
    }
    for (int i = 0; i < 5; i++) {
        SEntNetworkRacer *car = &w->m_networkCars[i];
        ResetModelState((CB3AICar *)car);
        car->m_index = i;
        RacerOf(&car->racer)->progress.kind = RACERKIND_NETWORK;
        car->m_player = 0;
    }
    w->m_unread[0] = -1;
    w->m_unread[1] = -1;
    w->m_unread[2] = -1;
    w->m_unread[3] = -1;
    w->m_unread[4] = -1;
    g_effectsManager.Construct();
    g_skyDomeIndexCount = 0x540;
    g_45D124 = 0;
    g_effectVB = D3DDevice_CreateVertexBuffer2(0x41C0);
    g_skyDomeUpperIndexData = (int)g_skyDomeUpperIndices;
    g_skyDomeLowerIndexData = (int)g_skyDomeLowerIndices;
    BuildSkyDome(1);
    BuildSkyDome(0);
    g_effectTarget = D3DDevice_CreateSurface2(0x40, 0x20, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8);
    InitFlareQuad();
    CVec4 &dir = g_environment.m_sunDir;    // normalised in place
    dir.x = 1.0f;
    dir.y = 1.0f;
    dir.z = 1.0f;
    g_environment.m_entry = -1;
    g_environment.m_loadState = LOADSTEP_BEGIN;
    g_environment.m_loadBuffer = 0;
    dir.Normalise();
    w->m_clock.m_lastFrame = 0;
    w->m_clock.m_lastElapsed = 0;
    w->m_clock.m_stoppedFrames = 0;
    w->m_clock.m_ticks = 0;
    w->m_clock.m_subTicks = 0;
    w->m_clock.m_startFrame = g_frameCount;
    w->m_clock.m_rate = 1;
    w->m_clock.m_newRate = 1;
    w->m_clock.m_running = false;
    w->m_clock.m_tickTime = 0.0f;
    w->m_clock.m_time = 0.0f;
    g_hudManager.Construct();
    w->m_loadStep = LOADSTEP_BEGIN;
}
struct CTrafficWorldView;
bool CopyWorldStreamIndex(SCrashPropTable *self);                           // 0x0018CBC0 (self=EAX)
bool ResetEntityTable(CVehicleBank *bank);                      // 0x00110420 (bank=EBX; returns true)
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int markers, int numMarkers);   // 0x001A28B0
bool __stdcall PrepareEffectsManager(CB3EffectsManager *fx);                     // 0x0017EE00
bool PrepareCameraBuffer();                                  // 0x00167220
bool PreparePlayerCamera(void *flow);                     // 0x001674B0 (flow=ESI; playerflow.cpp; returns true)
void SetUpTrackExtents(CB3World *mgr);                  // 0x001AB1A0
#define g_racerNameTexts IN_OBJECT(g_game, 0x28934, short (*)[])  // 0x004CFAD4 (stride 0x24 bytes)
#define g_localOnlineName IN_OBJECT(g_netSession, 0x9a18, char (*)[])  // 0x0057C398
struct IFlowNotify { virtual void S0(); virtual void S1(); virtual void S2(); virtual void Notify(int a, int b) = 0; };
struct IViewOwner { virtual void S0(); virtual void S1(); virtual const char *Name() = 0; };    // CB3NetworkPlayer (net/networkplayer.h)

static __forceinline void SetViewName(CRacer *racer, const char *utf8)
{
    Utf8ToUnicode(utf8, (UTF16 *)racer->progress.name, 0x10);
}

// FUNCTION: 0x001aa100 ?PrepareWorld@@YG_NPAVCB3World@@@Z
// One step of loading a race's world; true when everything is loaded. CB3Game::Update calls it every frame (m_loadStep
// starts at 1) and runs the front end while it returns false. Without a track step 6 goes
// straight to the end: that is how the front end uses it. The player count and table must be read as g_netSession's
// members, and the track id must be tested at each use.
bool __stdcall PrepareWorld(CB3World *mgr)
{
    CONV_ALIGN_NEED();
    SEntityLayout *w = WorldMembers(mgr);
    if (g_frontEndShared.m_loadPictureWait)
        return false;
    int &state = w->m_loadStep;
    switch (state) {
    case LOADSTEP_BEGIN: case LOADSTEP_READY: case LOADSTEP_RELEASED:
        ((IFlowNotify *)g_worldCameraManagers)->Notify(CAMEVENT_INACTIVE, 0);
        ((IFlowNotify *)(g_worldCameraManagers + 0xC50))->Notify(CAMEVENT_INACTIVE, 0);
        w->m_clock.Init();
        w->m_numPrepared = 0;
        state = WORLDSTEP_2;
    case WORLDSTEP_2:
        state = WORLDSTEP_EVENT;
    case WORLDSTEP_EVENT:
        if (!w->m_event.Prepare())
            return false;
        state = WORLDSTEP_SOUNDS;
    case WORLDSTEP_SOUNDS:
        if (!g_worldAudioMgr.PrepareStep())
            return false;
        state = WORLDSTEP_CARS;
    case WORLDSTEP_CARS:                // the racers' cars, one after the other
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (g_netSession.m_players[i])
                g_netSession.m_players[i]->m_loading = 1;
        for (int i = w->m_numPrepared; i < w->m_numRacers; i++) {
            CB3RaceCar *car = w->m_racers[w->m_numPrepared];
            if (!car->Prepare())
                return false;
            w->m_numPrepared++;
        }
        state = WORLDSTEP_RACE_POSITION;
    case WORLDSTEP_RACE_POSITION:
        // The front end has no track: it shows two cars and needs nothing else.
        if (w->m_trackId == 0) {
            if (g_session != &g_carViewer) {
                CB3AICar *a = &w->m_aiCars[0], *b = &w->m_aiCars[1];
                w->m_racers[1] = b;
                w->m_racers[0] = a;
                RacerOf(a)->progress.slot = 0;
                RacerOf(w->m_racers[1])->progress.slot = 1;
            }
            goto finish;
        }
        w->m_racePosition.Prepare();
        if (w->m_crashSceneActive) {
            w->m_playerCars[0].m_watching = true;
            w->m_playerCars[1].m_watching = true;
        }
        state = WORLDSTEP_ENVIRONMENT;
    case WORLDSTEP_ENVIRONMENT:         // the track's light and sky ("<track>enviro.dat")
        if (!g_environment.LoadStep())
            return false;
        state = WORLDSTEP_TRAFFIC_PATHS;
    case WORLDSTEP_TRAFFIC_PATHS: {     // still without cars
        int laneBase = 0;
        for (int i = 0; i < w->m_numTrafficPaths; i++) {
            CTrafficPath *path = &w->m_trafficPaths[i];
            CDistanceTable *table = path->curve.m_table;
            path->laneBase = (short)laneBase;
            path->numNodes = 0;
            path->numLanes = 0;
            path->firstCar = 0xFF;
            path->ownIndex = (unsigned char)i;
            laneBase += table->count;
        }
        state = WORLDSTEP_STATIC_TRACK;
    }
    case WORLDSTEP_STATIC_TRACK:        // "<track>static.dat"
        if (!PrepareStaticTrack(&w->m_track))
            return false;
        state = WORLDSTEP_A;
    case WORLDSTEP_A:
        state = WORLDSTEP_B;
    case WORLDSTEP_B:
        state = WORLDSTEP_CRASH_DIRECTOR;
    case WORLDSTEP_CRASH_DIRECTOR:
        if (!PrepareCrashDirector(&w->m_crashDirector))
            return false;
        state = WORLDSTEP_TRAFFIC_MODELS;
    case WORLDSTEP_TRAFFIC_MODELS:
        if (!w->m_traffic.UpdateLoad())
            return false;
        state = WORLDSTEP_CAMERA_CLIPS;
    case WORLDSTEP_CAMERA_CLIPS:        // the camera's intro and after clips
        if (!PrepareCameraBuffer())
            return false;
        state = WORLDSTEP_OPEN_STREAM;
    case WORLDSTEP_OPEN_STREAM:         // then the first pieces of the streamed track, for each local player
        if (!w->m_streamPool.Open(w->m_trackId))
            return false;
        state = WORLDSTEP_STREAM_1;
    case WORLDSTEP_STREAM_1:
        if (g_numLocalRacers == 2) {
            if (!w->m_streams[0].Start(true, 0))
                return false;
        } else {
            if (!w->m_streams[0].Start(false, 0))
                return false;
        }
        state = WORLDSTEP_STREAM_2;
    case WORLDSTEP_STREAM_2:
        if (g_numLocalRacers == 2 && !w->m_streams[1].Start(true, 1))
            return false;
        w->m_streamPool.m_moved = false;         // from here on it tells whether a stream has moved on
        state = WORLDSTEP_CRASH_PROPS;
    case WORLDSTEP_CRASH_PROPS:
        if (!CopyWorldStreamIndex(&w->m_crashProps))
            return false;
        state = WORLDSTEP_LAST;
    default:
        break;
    }
finish:
    {
        // Back to the start of the snapshots; a replay (the race is over) keeps their end.
        CSnapshotBuffer *snap = &w->m_snapshot;
        unsigned *highWater = &snap->highWater;
        char replaying = w->m_replayRunning;
        int *packetsRead = &snap->packetsRead;
        *packetsRead = 0;
        // ONLY-MATCHING: the last value is stored in each arm
        if (snap->base > *highWater) {
            snap->cur = snap->base;
            *highWater = snap->base;
        } else
            snap->cur = snap->base;
        if (!replaying) {
            *highWater = snap->base;
            snap->packetsWritten = 0;
        }
        *(char *)&snap->replaying = replaying;
    }
    CB3CrashScore *crashScore = &w->m_crashScore;
    crashScore->Prepare();
    w->m_replayPlaying = w->m_replayRunning;
    w->m_numFinished = 0;
    for (int i = 0; i < w->m_numRacers; i++) {
        CRacer *racer = RacerOf(w->m_racers[i]);
        switch (racer->progress.kind) {
        case RACERKIND_PLAYER:
            if (g_onlineStage)
                SetViewName(racer, g_localOnlineName);
            else
                SetRacerName(racer, g_racerNameTexts + racer->progress.playerIndex * 0x12);
            break;
        case RACERKIND_AI: {
            SetRacerName(racer,
                              (const short *)g_textBank->strings[i - w->m_numPlayerCars + TEXT_DRIVER1]);
            break;
        }
        case RACERKIND_NETWORK:
            SetViewName(racer, ((IViewOwner *)((SEntNetworkRacer *)racer)->m_player)->Name());
            break;
        case RACERKIND_GHOST:                       // a kind of racer that no car has
            SetViewName(racer, "Ghost car");            // 0x003B1268
            break;
        }
    }
    if (w->m_trackId != 0) {                        // a track is loaded
        ResetEntityTable((CVehicleBank *)&w->m_cars);
        g_hudManager.Setup();
    }
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->m_loading = 0;
    if (w->m_trackId != 0) {
        int numChecks = 0;
        if (w->m_event.m_index)
            numChecks = w->m_event.m_places->m_numChecks;
        UpdateTrafficSections((CTrafficWorldView *)&w->m_traffic, (int)w->m_event.m_lineMarkers, numChecks);
    }
    PrepareEffectsManager(&g_effectsManager);
    if (w->m_unread[0] == -1)
        w->m_unread[0] = 0;
    if (w->m_unread[1] == -1)
        w->m_unread[1] = 0;
    if (w->m_unread[2] == -1)
        w->m_unread[2] = 0;
    if (w->m_unread[3] == -1)
        w->m_unread[3] = 0;
    if (w->m_unread[4] == -1)
        w->m_unread[4] = 0;
    if (w->m_trackId != 0)
        for (int i = 0; i < w->m_numPlayerCars; i++)
            PreparePlayerCamera(g_worldCameraManagers + i * 0xC50);
    w->m_numActiveRacers = 0;
    for (int i = 0; i < w->m_numRacers; i++)
        if (RacerOf(w->m_racers[i])->progress.livesLeft)
            w->m_numActiveRacers++;
    SetUpTrackExtents(mgr);
    state = LOADSTEP_READY;
    return true;
}
void UpdateTrafficSystem(void *traffic);                       // 0x001A20F0
void __stdcall UpdateEntityPhysics(void *bank, float dt);   // 0x00110AF0
void __stdcall FxUpdateContacts(CB3EffectsManager *fx);                  // 0x001839E0
void FxContactsAddAll();                                        // 0x0017AAC0 (src/fx/crashrecorder.cpp)
void RetireFinishedSlots(CVehicleBank *bank);                   // 0x00111850 (bank=ESI; vehicle/entitytable.cpp)

// Paused: keeps one player's pads' timestamps current.
static __forceinline void EntityMgr_TouchPads(char player)
{
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, player);
    CPad **p = pads;
    for (int i = 0; i < kNumPads; i++, p++)
        if (*p)
            (*p)->lastActive = g_timeNow;
}
void UpdateWorldTrack(CB3World *mgr);
void RetireLateRacers(CB3World *mgr);

// FUNCTION: 0x001aa720 ?Update@CB3World@@
// The world's work for one frame: the clock, cars, traffic, effects and environment. While the world stands still (it waits for
// the track, or its clock is held) only the pads' timestamps are kept and, unless a player has paused the game, the track goes on
// loading. `paused` must be a named bool, and TouchPads is called once per player, not in a loop.
void CB3World::Update()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();
    SEntityLayout *w = WorldMembers(this);
    bool paused = w->m_waitsForTrack || w->m_clockHeld;
    if (paused) {
        // Keep the pads' timestamps.
        EntityMgr_TouchPads(0);
        EntityMgr_TouchPads(1);
    } else {
        g_environment.Update(w->m_clock.m_tickTime);
        ((CTexAnimator *)0)->Update((CTexAnimOwner *)&w->m_track);
    }
    if (!w->m_trackId)
        return;
    if (g_game.pausedBy == -1)
        UpdateWorldTrack(this);
    if (w->m_waitsForTrack || w->m_clockHeld)
        return;
    for (int i = 0; i < w->m_numRacers; i++)
        w->m_racers[i]->Update();
    UpdateRacePosition(&w->m_racePosition);
    UpdateTrafficSystem(&w->m_traffic);
    w->m_event.Update();
    UpdateEntityPhysics(&w->m_cars, w->m_clock.m_tickTime);
    g_effectsManager.EndUpdate();
    for (int i = 0; i < w->m_numRacers; i++)
        ((CVehicle *)w->Cars().m_slots[i].obj)->UpdateEffects(&g_effectsManager);
    for (int i = 0; i < w->Cars().m_numCrashedCars; i++)
        FxCrashUpdate(&g_effectsManager, (CVehicle *)w->Cars().m_crashedCars[i]);
    FxUpdateContacts(&g_effectsManager);
    g_effectsManager.Update();
    w->m_crashAnalysers[0].UpdateAnalysis(w->m_clock.m_tickTime);
    w->m_crashAnalysers[1].UpdateAnalysis(w->m_clock.m_tickTime);
    FxContactsAddAll();
    RetireFinishedSlots((CVehicleBank *)&w->m_cars);
    RetireLateRacers(this);
}

// Moves the streamed track along with the players. While a piece they need is not loaded yet the race's clock stands still
// (m_waitsForTrack).
// FUNCTION: 0x001aa920
void UpdateWorldTrack(CB3World *mgr)
{
    SEntityLayout *w = WorldMembers(mgr);
    bool ready = w->m_streams[0].Follow();
    if (g_numLocalRacers == 2) {
        if (!w->m_streams[1].Follow())
            ready = false;
    }
    bool waiting = !ready;
    w->m_waitsForTrack = waiting;
    CRaceClock *clock = &w->m_clock;
    if (waiting) {
        if (clock->m_running) {
            clock->Update();
            clock->m_running = false;
        }
    } else if (!w->m_clockHeld && !clock->m_running) {
        clock->Update();
        clock->m_running = true;
    }
}
struct CB3PlayerCameraManager;
void CPlayerFlow_Stop(CB3PlayerCameraManager *f);                          // 0x00167AA0 (f=ESI; src/race/playerflow.cpp)
void __stdcall ReleaseTrafficSystem(void *traffic);              // 0x001A1E10
extern int g_cameraBuffer;  // 0x0047A134
#define g_cameraBufferPtr IN_OBJECT(g_cameraBuffer, 0, char **)  // 0x0047A134 (src/race/playerflow.cpp)
extern int   g_cameraLoadStep;                                     // 0x0047A12C

// FUNCTION: 0x001aa990 ReleaseWorld (CB3World::Release; mgr=EAX)
// Releases the world: stops the clock, releases the live entities and the environment; with a track loaded
// also the player flows, the race camera data, the track's fixed part, the streams, the entity pools and traffic,
// the lighting, the HUD and the game audio.
void ReleaseWorld(CB3World *mgr)
{
    SEntityLayout *w = WorldMembers(mgr);
    w->m_loadStep = LOADSTEP_RELEASED;
    CRaceClock *clock = &w->m_clock;
    if (clock->m_running) {
        clock->Update();
        clock->m_running = false;
    }
    for (int i = 0; i < w->m_numRacers; i++)
        w->m_racers[i]->Release();
    for (int i = 0; i < 6; i++)
        w->m_racers[i] = 0;
    w->m_numRacers = 0;
    w->m_numActiveRacers = 0;
    w->m_event.Shutdown();
    if (w->m_trackId == 0)
        return;
    for (int i = 0; i < w->m_numPlayerCars; i++)
        CPlayerFlow_Stop((CB3PlayerCameraManager *)(g_worldCameraManagers + i * 0xC50));
    if (g_cameraBufferPtr) {
        UnregisterCamTuning(g_cameraBufferPtr + 0x2C30);
        g_memoryManager.m_raceCameraData.busy = kBlockGivenBack;
        g_cameraLoadStep = 0;
        g_cameraBufferPtr = 0;
    }
    if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
        g_memoryManager.m_splitPropTable.busy = kBlockGivenBack;
    else
        g_memoryManager.m_racePropTable.busy = kBlockGivenBack;
    w->m_crashProps.lock = 0;
    w->m_crashProps.mats = 0;
    w->m_crashProps.kinds = 0;
    w->m_crashProps.numMats = 0;
    w->m_crashProps.typeCount = 0;
    w->m_crashProps.looseCount = 0;
    w->m_crashProps.lists = 0;
    w->m_crashProps.counts = 0;
    ReleaseStaticTrack(&w->m_track);
    w->m_streams[0].Stop();
    w->m_streams[1].Stop();
    w->m_streamPool.Close();
    w->m_streamPool.m_section = 0;
    w->m_streamPool.m_unread = 0;
    w->m_trackId = 0;
    w->m_pointToPoint = false;
    w->m_trackNameHasM = false;
    ReleasePools((CVehicleBank *)&w->m_cars);
    ReleaseTrafficSystem(&w->m_traffic);
    for (int i = 0; i < w->m_numTrafficPaths; i++) {
        w->m_trafficPaths[i].numNodes = 0;
        w->m_trafficPaths[i].numLanes = 0;
        w->m_trafficPaths[i].firstCar = 0xFF;
        w->m_trafficPaths[i].ownIndex = 0xFF;
        w->m_trafficPaths[i].laneBase = 0;
    }
    g_environment.ResetLighting();
    // The effects let go of the track's textures (0x5B93A4 on).
    for (int i = 0; i < 4; i++)
        g_effectsManager.sparks[i].texture = 0;
    for (int i = 0; i < 6; i++)
        g_effectsManager.sparkTypes[i].texture = 0;
    g_hudManager.Shutdown();
    g_worldAudioMgr.Release();
}
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08

// FUNCTION: 0x001aabd0
// Closes the world for good: empties the tuning slots, forgets the event and releases the sky's render targets (this=ESI).
void DestructWorld(CB3World *mgr)
{
    for (int i = 0; i < 6; i++) {
        g_tuningBank.m_slots[i] = 0;
        g_tuningBank.m_unusedSlots[i] = 0;
    }
    SEntityLayout *w = WorldMembers(mgr);
    w->m_event.m_trackSet = false;
    w->m_event.m_eventSet = false;
    w->m_event.m_rivalSet = RIVALSET_NONE;
    w->m_event.m_trafficSet = 3;                 // none
    w->m_event.m_sharedTraffic = false;
    g_memoryManager.m_snapshotBuffer.busy = kBlockGivenBack;
    g_environment.m_loadState = LOADSTEP_DESTROYED;
#pragma inline_depth(0)     // must stay: the library's function is called here, not expanded
    if (g_effectTarget)
        D3DResource_Release((D3DResource *)g_effectTarget);
    if (g_effectSavedTarget)
        D3DResource_Release((D3DResource *)g_effectSavedTarget);
#pragma inline_depth()
    w->m_crashAnalysers[0].m_active = false;
    w->m_crashAnalysers[1].m_active = false;
    w->m_track.m_state = LOADSTEP_DESTROYED;
    if (w->m_trackId != 0) {
        w->m_streams[0].m_state = LOADSTEP_DESTROYED;
        w->m_streams[1].m_state = LOADSTEP_DESTROYED;
        w->m_streamPool.m_state = LOADSTEP_DESTROYED;
    }
}

// ---- 0x1AACB0: the race's entity list ----
#define g_racerNameEntries IN_OBJECT(g_game, 0x28930, char (*)[])  // 0x004CFAD0 (stride 0x24; the racer names are at +4)

// FUNCTION: 0x001aacb0
// Fills the list of racers: numPlayers player cars, then numAI cars of the AI; in a network race one entry per session player
// (the local car or a network car).
void __stdcall SetWorldCarNumbers(CB3World *mgr, int numAI, int numOpponents, int numPlayers)
{
    SEntityLayout *w = WorldMembers(mgr);
    w->m_numPlayerCars = 0;
    w->m_numAICars = 0;
    w->m_numNetworkCars = 0;
    w->m_numRacers = 0;
    w->m_numActiveRacers = 0;
    if (numOpponents > 0) {
        w->m_numRacers = g_netSession.m_numPlayers;
        for (int i = 0; i < w->m_numRacers; i++) {
            if (g_netSession.m_players[i]) {
                w->m_racers[i] = &w->m_networkCars[w->m_numNetworkCars].racer;
                w->m_numNetworkCars++;
            } else {
                CB3PlayerCar *local = &w->m_playerCars[0];
                w->m_racers[i] = local;
                local->m_pads = (CPad **)g_racerNameEntries;
            }
            RacerOf(w->m_racers[i])->progress.slot = (char)i;
        }
        w->m_numPlayerCars = numPlayers;
    } else {
        while (w->m_numRacers < numAI + numPlayers) {
            if (w->m_numPlayerCars < numPlayers) {
                w->m_racers[w->m_numRacers] = &w->m_playerCars[w->m_numPlayerCars];
                ((CB3PlayerCar *)w->m_racers[w->m_numRacers])->m_pads = (CPad **)(g_racerNameEntries + w->m_numPlayerCars * 0x24);
                w->m_numPlayerCars++;
            } else if (w->m_numAICars < numAI) {
                w->m_racers[w->m_numRacers] = &w->m_aiCars[w->m_numAICars];
                w->m_numAICars++;
            }
            int slot = w->m_numRacers;
            RacerOf(w->m_racers[slot])->progress.slot = (char)slot;
            w->m_numRacers++;
        }
    }
    for (int i = w->m_numRacers; i < 6; i++)
        w->m_racers[i] = 0;
}

// Chooses the track (0 = none) and what the track list knows about it: whether it runs from one point to another instead of round,
// and m_roadDirection: whether the cars drive on the right (the USA and Europe) or on the left (Asia).
// FUNCTION: 0x001aae30
void __stdcall SetWorldTrackID(CB3World *mgr, CgsID track)
{
    SEntityLayout *w = WorldMembers(mgr);
    w->m_trackId = track;
    if (track != 0) {
        char name[16];
        CgsIDToString(track, name);
        w->m_trackNameHasM = name[3] == 'M';
        w->m_pointToPoint = g_game.trackList.IsFlagged(track);
        bool roadDirection;
        if (g_game.trackList.Find(track) < 0)
            roadDirection = true;
        else
            roadDirection = g_game.trackList.flags2[g_game.trackList.Find(track)] != 0;
        w->m_roadDirection = roadDirection;
    }
}

// FUNCTION: 0x001aaee0
// Sort callback: descending by the float at +4.
int __cdecl VehicleDistanceQSortCallback(const void *a, const void *b)
{
    if (((const float *)a)[1] > ((const float *)b)[1])
        return -1;
    return 1;
}
extern char g_modelDrawState[];                                      // 0x004D6C90
struct CRacer;
void DrawModel(CRacer *m);                                  // 0x18DE00 (vehiclemodel.cpp; m=ESI)
struct SCarDrawSort { CRacer *car; float dist; };
// What the drawing code needs of a racer's car (+0x10 of the racer).
static __forceinline SCarDefinition &DrawnCar(CRacer *racer) { return *(SCarDefinition *)racer->matrix; }
struct SVec4Raw { int x, y, z, w; };   // dword-wise copy of the camera position (no SSE load)
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);

// FUNCTION: 0x001aaf00 ?RenderWorldRaceCars@@YGXPAVCB3World@@HH@Z
// Draws the race cars for one view: picks the visible cars (the player's own car only while the camera
// is not in it), drops the ones in hidden world sections or not in view, sorts them by distance to the camera, farthest first,
// samples their section lighting and draws them between BeginVehicleRendering and EndVehicleRendering (the states for cars). `n = count` in the second loop's
// increment must stay.
void __stdcall RenderWorldRaceCars(CB3World *mgr, int player, int view)
{
    SEntityLayout *w = WorldMembers(mgr);
    SCarDrawSort list[6];
    int n = w->m_numRacers;
    for (int i = 0; i < n; i++) {
        CRacer *car = RacerOf(w->m_racers[i]);
        if (car->progress.kind != RACERKIND_PLAYER)
            list[i].car = car;
        else if (car->progress.playerIndex != player)
            list[i].car = car;
        else
            list[i].car = g_playerFlows[player].IsPlayerVisible() ? car : 0;
    }
    for (int i = 0; i < n; n = w->m_numRacers, i++) {
        CRacer *car = list[i].car;
        if (!car)
            continue;
        CWorldStream *stream = &w->m_streams[view];
        DrawnCar(car).streamSection = (signed char)WorldSectionAt(stream, &DrawnCar(car).m.row[3]);
        int section = DrawnCar(list[i].car).streamSection;
        if (!stream->m_ringsLoaded)
            continue;
        if (section == -1) {
            list[i].car = 0;
            continue;
        }
        for (int j = 0; j < kStreamLinks; j++) {
            if (stream->m_near[1][j] == stream->m_blocksB[section]) {
                if ((*(unsigned char *)&stream->m_visible[j] & 3) == 0)
                    list[i].car = 0;
                break;
            }
        }
    }
    for (int i = 0; i < w->m_numRacers; i++) {
        CRacer *car = list[i].car;
        if (!car)
            continue;
        PrepareTrafficView(&car->Definition(), &car->Damage());
        car = list[i].car;
        if (!DrawnCar(car).visible && !car->Damage().somethingGone)
            list[i].car = 0;
    }
    __declspec(align(16)) SVec4Raw camRaw = *(SVec4Raw *)&g_graphicsManager.m_currentView->m_target->m_placement.pos;
    const CVec4 &camPos = *(const CVec4 *)&camRaw;
    n = w->m_numRacers;
    for (int i = 0; i < n; i++) {
        CRacer *car = list[i].car;
        if (car)
            list[i].dist = LengthSq(Vec4Sub(DrawnCar(car).m.row[3], camPos));
        else
            list[i].dist = 0.0f;
    }
    qsort(list, n, 8, VehicleDistanceQSortCallback);
    for (int i = 0; i < w->m_numRacers; i++) {
        CRacer *car = list[i].car;
        if (!car)
            continue;
        CWorldStream *stream = &w->m_streams[view];
        if (stream->m_ringsLoaded && DrawnCar(car).streamSection >= 0) {
            CWorldStream *ls = &g_worldStreams[stream->m_owner];
            ls->SampleLight(DrawnCar(car).streamSection, &DrawnCar(car).m.row[3], (SLight *)DrawnCar(car).light, 20.0f);
        }
    }
    BeginVehicleRendering((SModelDrawState *)g_modelDrawState);
    // ONLY-MATCHING: the draw loop counts in `view`, which is no longer needed
    for (view = 0; view < w->m_numRacers; view++)
        if (list[view].car)
            DrawModel((CRacer *)list[view].car);
    EndVehicleRendering();
}

// FUNCTION: 0x001ab1a0
// The box round the road's points (m_trackMin, m_trackMax) and its middle. The points in use are those up to the highest
// number that a road track names; a track names two per node, the edges of the road.
void SetUpTrackExtents(CB3World *mgr)
{
    CONV_ALIGN16_OBJ();
    SEntityLayout *w = WorldMembers(mgr);
    if (w->m_numRoadTracks > 0) {
        int top = 0;
        for (int k = 0; k < w->m_numRoadTracks; k++) {
            CRoadTrack *track = &w->m_roadTracks[k];
            for (int n = 0; n < track->m_count + 1; n++) {
                top = ((unsigned short *)track->m_points)[n * 2] > top ? ((unsigned short *)track->m_points)[n * 2] : top;
                top = ((unsigned short *)track->m_points)[n * 2 + 1] > top ? ((unsigned short *)track->m_points)[n * 2 + 1] : top;
            }
        }
        const CVec4 &first = w->m_roadPoints[0];
        CVec4 *lo = &w->m_trackMin;
        CVec4 *hi = &w->m_trackMax;
        lo->v = first.v;
        hi->v = first.v;
        for (int i = 1; i <= top; i++) {            // the compiler unrolls this by four
            const CVec4 *p = &w->m_roadPoints[i];
            if (p->x > w->m_trackMax.x)
                w->m_trackMax.x = p->x;
            if (p->y > w->m_trackMax.y)
                w->m_trackMax.y = p->y;
            if (p->z > w->m_trackMax.z)
                w->m_trackMax.z = p->z;
            if (p->x < w->m_trackMin.x)
                w->m_trackMin.x = p->x;
            if (p->y < w->m_trackMin.y)
                w->m_trackMin.y = p->y;
            if (p->z < w->m_trackMin.z)
                w->m_trackMin.z = p->z;
        }
    }
    float two = 2.0f;
    __m128 div = _mm_load_ps1(&two);
    w->m_trackCentre.v = _mm_div_ps(_mm_add_ps(w->m_trackMin.v, w->m_trackMax.v), div);
}

// FUNCTION: 0x001ab560
// Late in a race (past 1800 s, online 2400 s) retires every player of this console who hasn't finished. Not in a replay.
void RetireLateRacers(CB3World *mgr)
{
    float limit = krRaceTimeLimit;
    if (g_onlineStage)
        limit = krLongRaceTimeLimit;
    SEntityLayout *w = WorldMembers(mgr);
    if (!w->m_replayPlaying && w->m_clock.m_time > limit) {
        for (int i = 0; i < w->m_numPlayerCars; i++) {
            CRacer *racer = RacerOf(&w->m_playerCars[i]);
            if (racer->progress.finishReason == FINISH_NONE) {
                racer->progress.rank = 6 - (short)racer->progress.playerIndex;
                racer->Retire(FINISH_OUT);
                racer->progress.finalScore.time = w->m_clock.m_time;
            }
        }
    }
}

CB3World g_world;                                        // 0x0060EA00
#ifdef B3_MVP
// Only for the older playable build (B3_MVP). The start-up code at 0x2CB2E0 runs the constructor 0x1A9930 on g_world; it
// and 0x1A99F0 (element constructor 0x1A9C40) only store the vtables below, which are the original's here.
typedef const void *const VtblArray[];
extern "C" VtblArray vtbl_3B1108, vtbl_3B1120, vtbl_3B1138, vtbl_3B1160, vtbl_3B11A0, vtbl_3B11C8, vtbl_3B11EC, vtbl_3B1204, vtbl_3B122C, vtbl_3B1240;
static void SetVtables(char *base, int count, int stride, const void *const *vt)
{
    for (int i = 0; i < count; i++)
        *(const void *const **)(base + i * stride) = vt;
}
static struct SEntityMgrInit
{
    SEntityMgrInit()
    {
        char *m = (char *)&g_world;
        char *e = m + 0x3C910;
        SetVtables(e + 0x1CB80, 2, 0x4AD0, vtbl_3B1160);
        SetVtables(e + 0x26120, 5, 0x1580, vtbl_3B1240);
        SetVtables(e + 0x2CCA0, 5, 0x1560, vtbl_3B1138);
        SetVtables(e + 0x33780, 0x40, 0x2430, vtbl_3B11EC);
        SetVtables(e + 0xC4380, 0x20, 0x780, vtbl_3B1120);
        SetVtables(e + 0xD3380, 0x40, 0x4E0, vtbl_3B1108);
        SetVtables(m + 0x12B260, 1, 0, vtbl_3B122C);
        SetVtables(m + 0x12B7D0, 2, 0x27E0, vtbl_3B11A0);
        SetVtables(m + 0x130790, 5, 0x2470, vtbl_3B1204);
        SetVtables(m + 0x13BDC0, 5, 0x1AB0, vtbl_3B11C8);
    }
} s_entityMgrInit;
#elif defined(_M_IX86) && _MSC_VER < 1400
// The file's start-up code (0x2CB2E0) runs the constructor 0x1A9930 on g_world. g_world's class has no constructor here,
// so it is run in place. (The PC port runs it in port/platform/xcu.cpp.)
static struct SEntityMgrInit
{
    SEntityMgrInit() { new (&g_world) SEntityLayout; }
} s_entityMgrInit;
#endif  // B3_MVP
