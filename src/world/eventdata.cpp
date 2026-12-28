// The data of the event about to be played (CB3GameData): loads the start grid, checkpoints, pickups, ramps, traffic, road splines
// and track data from the track's file, one read per step, and keeps the pickups and checkpoints up to date.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "world/eventdata.h"
#include "core/rdataconst.h"
#include "game/statustable.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_worldTime
#include "track/texdict.h"
#include "hud/hudwidget.h"
#include "ai/airoad.h"
#include "world/trafficnet.h"
#include "world/trafficlight.h"
#include "camera/trackscene.h"
#include "camera/trackdata.h"
#include "game/locks.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "vehicle/netsnapshot.h"
#include "gamemodes/memorytable.h"

// The file's own constants, in the game's order.
const float krPickupFull      = 1.0f;
const float krPickupStep      = 0.12f;
const float krPickupSmallStep = 0.025f;
const float krPickupScale     = 1.0f;
const float krPickupShade     = 0.8f;
const float krPickupHalf      = 0.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants484(float r) { return r * krPickupFull + r * krPickupStep + r * krPickupSmallStep + r * krPickupScale + r * krPickupShade + r * krPickupHalf + r * krTwoPi + r * krHalfFrame; }


static inline void ClearTimer(CLineMarker *t)
{
    t->m_texture = 0;
    t->m_rec = 0;
    t->m_texture2 = 0;
    t->m_isFinish = false;
}

// ---- 0x0018B250 CB3GameData::Prepare: the load state machine ---------------------------------
// The environment file reader's real slots (CEventDataFile in eventdata.h only declares Poll).
class CEventDataReader
{
public:
    virtual void Open();
    virtual void Close();                           // slot 1
    virtual void Read(void *dest, int size);        // slot 2
    virtual void Write();
    virtual void Seek(__int64 offset, int whence);  // slot 4
    virtual void Update();
    virtual void Cancel();
    virtual int  Poll();                            // slot 7
};

// The pad object at g_session+0x1B8 (vtable slots 36, 37, 39, 40).
class CSessionPads
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual int  Kind();                            // slot 36
    virtual int  Mode();                            // slot 37
    virtual void IsTurnBased();
    virtual char FlagB();                           // slot 39
    virtual char FlagA();                           // slot 40
};

struct CSessionView { char pad[0x1B8]; CSessionPads *pads; };

// The start of the track's event file: which events it holds and where.
struct CEventIndex
{
    int     m_00[2];
    __int64 ids[50];                    // +0x008 (CgsID)
    int     offsets[50];                // +0x198 of each event's CEventHeader
    int     count;                      // +0x260
    char    pad264[0x800 - 0x264];
};
typedef char CheckSize_CEventIndex[sizeof(CEventIndex) == 0x800 ? 1 : -1];
// Behind it in the file: the traffic that the crash events of the track share, picked by CB3GameData::m_kind and m_value.
struct CEventShared
{
    char profiles[9][0x390];            // +0x0000 per kind: as CEventHeader::profiles
    int  numProfiles[9];                // +0x2010
    int  trafficSize[3];                // +0x2034 per value
    int  trafficOffset[3];              // +0x2040
    char pad204C[0x2800 - 0x204C];
};
typedef char CheckSize_CEventShared[sizeof(CEventShared) == 0x2800 ? 1 : -1];
// The header of one event.
struct CEventHeader
{
    char profiles[0x3B4];               // +0x000 0x98 bytes per AI driver (CAIProfileRec, src/ai/b3aidriver.cpp)
    int  numProfiles;                   // +0x3B4
    int  m_3B8;
    int  dataSize, dataOffset;          // +0x3BC, +0x3C0 the CEventPlaces
    int  trafficSize, trafficOffset;    // +0x3C4, +0x3C8 the CTrackScene
    int  splinesSize, splinesOffset;    // +0x3CC, +0x3D0 the CTrackSplines
    int  trackSize, trackOffset;        // +0x3D4, +0x3D8 the CTrackData
    char pad3DC[0x800 - 0x3DC];
};
typedef char CheckSize_CEventHeader[sizeof(CEventHeader) == 0x800 ? 1 : -1];

// CB3GameData with the types Prepare needs.
struct CGameDataRaw
{
    struct Slot { CB3CrashModePickupStruct *rec; char pad4[4]; char taken, m_09; signed char takenBy; char pad0B; CTexture *tex; };
    struct Box  { char *rec; CTexture *tex; CTexture *tex2; char flag; char pad[3]; };
    struct Pair { char *rec; CTexture *tex; };
    Slot    pickups[20];                              // +0x000
    CB3CrashRamp ramps[5];                        // +0x140
    char   *ptrs[6];                                // +0x370
    Box     lineMarkers[4];                               // +0x388
    Pair    splitMarkers[12];                              // +0x3C8
    int     f428, f42C;                             // +0x428
    CTexture *names[9];                             // +0x430
    CTexture *rampTexture;                                 // +0x454
    char    path[0x558 - 0x458];                    // +0x458
    int     idLo, idHi;                             // +0x558
    CEventIndex   *lock;                            // +0x560 the memory for all of it, or 0; the file's index is read to its start
    CEventHeader  *eventHeader;                     // +0x564
    CEventShared  *sharedTable;                     // +0x568
    CEventPlaces      *data;                            // +0x56C
    CTrackSplines *splines;                         // +0x570
    CTrackData    *trackData;                       // +0x574
    CEventDataReader *file;                               // +0x578
    int     kind, value;                            // +0x57C
    int     mode;                                   // +0x584
    char    b588, b589, b58A, sharedTraffic;
    unsigned char numPickups;                         // +0x58C
};

// 0x003F7344: the texture of each pickup kind.
const char *g_pickupNames[9] = {
    "pickup_boost", "pickup_score01", "pickup_score02", "pickup_score03", "pickup_multiplier_skull",
    "pickup_multiplierx2", "pickup_multiplierx4", "pickup_gamebreaker", "pickup_stealer",
};


extern CB3World g_world;                            // 0x0060EA00
// The parts of the world object the loader fills in. They are fields of g_world, not objects of their own: the
// game re-reads trackDataTables[1] after every store into roadSegs.
struct SWorldTrackView
{
    char      m_pad00[0x2C];
    CRoadSeg  roadSegs[64];                         // +0x2C (g_roadSegs)
    char      m_pad22C[0x12B760 - 0x22C];
    int       numPaths;                             // +0x12B760 (0x73A160: the number of g_trafficPaths)
    int       trackDataTables[10];                      // +0x12B764 (g_trackDataTables)
};
// Must stay an accessor that is called at each use, not a local pointer.
static __forceinline SWorldTrackView *WorldTrack() { return (SWorldTrackView *)&g_world; }

// Takes the next free slot for a pickup record. The three calls below must stay, not one call behind a joined test.
static __forceinline void AddSlot(CGameDataRaw *e, CB3CrashModePickupStruct *rec)
{
    CGameDataRaw::Slot *s = &e->pickups[e->numPickups];
    s->rec = rec;
    s->taken = 0;
    s->m_09 = 0;
    s->takenBy = -1;
    s->tex = e->names[rec->m_kind];
    e->numPickups++;
}

// FUNCTION: 0x0018b250 ?Prepare@CB3GameData@@
// One step of loading the event's data; true once everything is there (or nothing is to be loaded). The file starts with a table
// of event ids and offsets; the event's own header then gives the size and offset of each part. Each case waits until the read
// before it is done. sharedTraffic selects the traffic by e->kind / e->value from the shared table instead of the event's own.
// The last step hands out the grid, the checkpoint and finish markers, the pickups of this mode and the ramps.
bool CB3GameData::Prepare()
{
    CGameDataRaw *e = (CGameDataRaw *)this;
    if (!e->b589 || !e->b58A)
        return true;
    switch (e->mode) {
    case 1:
    case 0x18:
        e->b588 = 0;
        e->lock = 0;
        e->lock = (CEventIndex *)(g_memoryManager.mode == 2 ? g_memoryManager.m_crashPickups.TryAcquire(g_memoryManager.mode)
                                               : g_memoryManager.m_racePickups.TryAcquire(g_memoryManager.mode));
        if (!e->lock)
            return false;
        e->mode = 2;
    case 2:                             // 2-6: the file's tables, then the event's header
        e->file = (CEventDataReader *)g_fileDevice->OpenFile(e->path, 0x11);
        if (!e->file)
            return false;
        e->mode = 3;
    case 3:
        if (!IsIdle())
            return false;
        e->file->Read(e->lock, sizeof(CEventIndex));
        e->mode = 4;
    case 4:
        if (!IsIdle())
            return false;
        e->sharedTable = (CEventShared *)(e->lock + 1);
        e->file->Read(e->sharedTable, sizeof(CEventShared));
        e->mode = 5;
    case 5:
        {
            if (!IsIdle())
                return false;
            const CEventIndex *tab = e->lock;
            int offset = 0;
            // The count must stay read through e->lock at each pass, and the ids compared as 64-bit numbers.
            for (int i = 0; i < e->lock->count; i++) {
                if (tab->ids[i] == *(__int64 *)&e->idLo) {
                    offset = tab->offsets[i];
                    break;
                }
            }
            e->eventHeader = (CEventHeader *)(e->sharedTable + 1);
            e->file->Seek(offset, 0);
            e->mode = 6;
        }
    case 6:
        if (e->file->Poll() - 1 != 0)
            return false;
        e->file->Read(e->eventHeader, sizeof(CEventHeader));
        e->mode = 7;
    case 7:
        if (!IsIdle())
            return false;
        if (e->sharedTraffic) {
            g_trackDataTables[3] = (int)e->sharedTable->profiles[e->kind];
            g_trackDataTables[7] = e->sharedTable->numProfiles[e->kind];
        } else {
            g_trackDataTables[3] = (int)e->eventHeader;
            g_trackDataTables[7] = e->eventHeader->numProfiles;
        }
        e->data = (CEventPlaces *)(e->eventHeader + 1);
        {
            int off = e->eventHeader->dataOffset;
            e->file->Seek(off, 0);
        }
        e->mode = 8;
    case 8:                             // 8-9: the event's places (grid, markers, pickups, ramps)
        if (!IsIdle())
            return false;
        e->file->Read(e->data, e->eventHeader->dataSize);
        e->mode = 9;
    case 9:
        if (!IsIdle())
            return false;
        {
            CEventPlaces *d = e->data;
            *(int *)&d->m_pickups += (int)d;
            *(int *)&d->m_ramps += (int)d;
        }
        *(int *)&g_trafficSystem = e->eventHeader->dataSize + (int)e->data;
        // Here and in case 10 each arm must keep its own whole call.
        if (e->sharedTraffic)
            e->file->Seek(e->sharedTable->trafficOffset[e->value], 0);
        else
            e->file->Seek(e->eventHeader->trafficOffset, 0);
        e->mode = 10;
    case 10:                            // 10-11: the traffic
        if (!IsIdle())
            return false;
        if (e->sharedTraffic)
            e->file->Read((void *)*(int *)&g_trafficSystem, e->sharedTable->trafficSize[e->value]);
        else
            e->file->Read((void *)*(int *)&g_trafficSystem, e->eventHeader->trafficSize);
        e->mode = 11;
    case 11:
        if (!IsIdle())
            return false;
        ((CTrackScene *)*(int *)&g_trafficSystem)->Relocate(*(int *)&g_trafficSystem);
        {
            char *end = (char *)*(int *)&g_trafficSystem;   // must stay a local, stored once below
            if (e->sharedTraffic)
                end += e->sharedTable->trafficSize[e->value];
            else
                end += e->eventHeader->trafficSize;
            e->splines = (CTrackSplines *)end;
        }
        {
            int off = e->eventHeader->splinesOffset;
            e->file->Seek(off, 0);
        }
        e->mode = 12;
    case 12:                            // 12-13: the splines of the traffic's paths
        if (!IsIdle())
            return false;
        e->file->Read(e->splines, e->eventHeader->splinesSize);
        e->mode = 13;
    case 13:
        if (!IsIdle())
            return false;
        e->splines->Relocate((int)e->splines);
        for (int i = 0; i < e->splines->numRecs; i++)
            *(char **)&g_trafficPaths[i] = (char *)e->splines->recs + i * 0x14;
        WorldTrack()->numPaths = e->splines->numRecs;
        e->trackData = (CTrackData *)((char *)e->splines + e->eventHeader->splinesSize);
        {
            int off = e->eventHeader->trackOffset;
            e->file->Seek(off, 0);
        }
        e->mode = 14;
    case 14:                            // 14-15: the road segments that the computer drivers and the race positions use
        if (!IsIdle())
            return false;
        e->file->Read(e->trackData, e->eventHeader->trackSize);
        e->mode = 15;
    case 15:
        if (!IsIdle())
            return false;
        e->file->Close();
        e->file = 0;
        e->trackData->Relocate();
        WorldTrack()->trackDataTables[0] = (int)e->trackData;
        WorldTrack()->trackDataTables[4] = (int)e->trackData->table20;
        WorldTrack()->trackDataTables[1] = (int)e->trackData->entries;
        WorldTrack()->trackDataTables[2] = (int)e->trackData->table1C;
        WorldTrack()->trackDataTables[8] = (int)e->trackData->table18;
        WorldTrack()->trackDataTables[5] = e->trackData->numEntries;
        WorldTrack()->trackDataTables[6] = e->trackData->numLaneSteps;
        WorldTrack()->trackDataTables[9] = e->trackData->numSplits;
        for (int i = 0; i < e->trackData->numEntries; i++)
            WorldTrack()->roadSegs[i].m_track = (CRoadTrack *)(WorldTrack()->trackDataTables[1] + i * 0x10);
        e->mode = 0x17;
        return false;
    case 0x17:                          // everything is there: hand it out
        for (int k = 0; k < 6; k++)
            e->ptrs[k] = e->data->m_grid[k];
        int i;      // must stay one counter for the three loops
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->lock)
                n = e->data->m_numChecks;
            if (i < n) {
                CGameDataRaw::Box *b = &e->lineMarkers[i];
                char *rec = e->data->m_checks[i];
                b->flag = 0;
                if (!b->tex)
                    b->tex = g_hudTextures->Find("check");
                b->rec = rec;
            }
        }
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->lock)
                n = e->data->m_numFinishes;
            if (i < n) {
                CGameDataRaw::Box *b = &e->lineMarkers[2 + i];
                char *rec = e->data->m_finishes[i];
                b->flag = 1;
                if (!b->tex2)
                    b->tex2 = g_hudTextures->Find("finish");
                if (!b->tex)
                    b->tex = g_hudTextures->Find("check");
                b->rec = rec;
            }
        }
        for (i = 0; i < 12; i++) {
            int n = 0;
            if (e->lock)
                n = e->data->m_numSplitMarkers;
            if (i < n) {
                char *rec = e->data->m_splitMarkers[i];
                if (!e->splitMarkers[i].tex)
                    e->splitMarkers[i].tex = g_hudTextures->Find("check");
                e->splitMarkers[i].rec = rec;
            }
        }
        e->numPickups = 0;
        {
            CSessionView *session = (CSessionView *)g_session;
            if (!session)
                return true;
            CSessionPads *pads = session->pads;
            if (!pads)
                return true;
            if (pads->Kind() != 6 && pads->Mode() != 3 && pads->Mode() != 4 && pads->Mode() != 5)
                return true;
            pads = ((CSessionView *)g_session)->pads;
            char flagA = pads->FlagA();
            char flagB = pads->FlagB();
            bool plain = !flagA && !flagB;
            for (int i = 0; i < 9; i++)
                e->names[i] = g_hudTextures->Find(g_pickupNames[i]);
            for (int i = 0; i < e->data->m_numPickups; i++) {
                CB3CrashModePickupStruct *rec = &e->data->m_pickups[i];
                if (plain && (rec->m_modes & 1)) {
                    AddSlot(e, rec);
                } else if (flagA && (rec->m_modes & 4)) {
                    AddSlot(e, rec);
                } else if (flagB && (rec->m_modes & 2)) {
                    AddSlot(e, rec);
                }
            }
            e->rampTexture = g_hudTextures->Find("ramp");
            for (int i = 0; i < e->data->m_numRamps; i++)
                e->ramps[i].Setup(e->data->m_ramps + i * 0x50);
            e->f428 = 4;
            e->f42C = 4;
        }
        return true;
    default:
        return true;
    }
}

// FUNCTION: 0x0018bc90
// Per-frame update: the slots get the world time, the channels the racer count.
void CB3GameData::Update()
{
    if (!Data())
        return;
    int numRacers = g_raceState.numRacers;
    float b = kTwenty;
    float a = kTwenty;
    float time = g_worldTime;
    for (int i = 0; i < m_numPickups; i++)
        m_pickups[i].Update(time);
    // Must stay set through a pointer.
    int *counts = &NearRampKinds();
    counts[0] = 4;
    counts[1] = 4;
    for (int i = 0; i < Data()->m_numRamps; i++)
        m_ramps[i].Update(&b, &a, numRacers);
}

// FUNCTION: 0x0018bd60 ?Shutdown@CB3GameData@@
// Once both halves have finished, clear everything and release the environment's lock.
void CB3GameData::Shutdown()
{
    if (!m_trackSet || !m_eventSet)
        return;
    m_lock = 0;
    m_mode = 0x18;
    m_trackSet = false;
    m_eventSet = false;
    g_trackDataTables[0] = 0;
    g_trackDataTables[4] = 0;
    g_trackDataTables[1] = 0;
    g_trackDataTables[2] = 0;
    g_trackDataTables[8] = 0;
    g_trackDataTables[3] = 0;
    g_trackDataTables[5] = 0;
    g_trackDataTables[6] = 0;
    g_trackDataTables[9] = 0;
    g_trackDataTables[7] = 0;
    m_gridRecs[0] = 0;
    m_gridRecs[1] = 0;
    m_gridRecs[2] = 0;
    m_gridRecs[3] = 0;
    m_gridRecs[4] = 0;
    m_gridRecs[5] = 0;
    for (int i = 0; i < 4; i++)
        ClearTimer(&m_lineMarkers[i]);
    for (int i = 0; i < 12; i++) {
        m_splitMarkers[i].m_texture = 0;
        m_splitMarkers[i].m_rec = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_pickups[i].m_rec = 0;
        m_pickups[i].m_taken = 0;
        m_pickups[i].m_09 = 0;
        m_pickups[i].m_takenBy = -1;
    }
    for (int i = 0; i < 5; i++)
        m_ramps[i].m_rec = 0;
    if (g_memoryManager.mode == kStatusDone)
        g_memoryManager.m_crashPickups.busy = kStatusDone;
    else
        g_memoryManager.m_racePickups.busy = kStatusDone;
}

// FUNCTION: 0x0018bed0 ?Configure@CB3GameData@@
void CB3GameData::Configure(int kind, int value, bool flag)
{
    m_value = value;
    m_sharedTraffic = flag;
    switch (kind) {
    case 0:
        m_kind = 1;
        return;
    case 1:
        m_kind = 4;
        return;
    case 2:
        m_kind = 3;
        return;
    case 3:
        m_kind = 2;
        return;
    case 4:
        m_kind = 5;
        return;
    default:
        m_kind = 0;
        return;
    }
}

// FUNCTION: 0x0018bf50 ?IsIdle@CB3GameData@@
bool CB3GameData::IsIdle()
{
    switch (m_file->Poll()) {
    case 1:
        return true;
    default:
        return false;
    }
}

// The same two vectors as in physics/corona.cpp, so they probably came from a header. They look like the factors of a pseudo-random
// function (8388608 is 2^23, the first float without a fraction). Nothing reads them.
#include "core/vec4init.h"
CVec4F g_unread416340(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416340
CVec4F g_unread416350(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416350
