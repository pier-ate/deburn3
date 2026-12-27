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
#include "world/worldenv.h"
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


static inline void ClearTimer(CEnvTimer *t)
{
    t->m_texture = 0;
    t->m_rec = 0;
    t->m_texture2 = 0;
    t->m_isFinish = false;
}

// ---- 0x0018B250 CB3GameData::Prepare: the load state machine ---------------------------------
// The environment file reader's real slots (CEnvFile in worldenv.h only declares Poll).
class CEnvReader
{
public:
    virtual void V0();
    virtual void Close();                           // slot 1
    virtual void Read(void *dest, int size);        // slot 2
    virtual void V3();
    virtual void Seek(__int64 offset, int whence);  // slot 4
    virtual void V5();
    virtual void V6();
    virtual int  Poll();                            // slot 7
};

// The pad object at g_session+0x1B8 (vtable slots 36, 37, 39, 40).
class CSessionPads
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void V07();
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

// Raw view of the CB3GameData fields Prepare touches (offsets as the original reads them).
struct CEnvRaw
{
    struct Slot { char *rec; char pad4[4]; char taken, m_09; signed char takenBy; char pad0B; CTexture *tex; };
    struct Box  { char *rec; CTexture *tex; CTexture *tex2; char flag; char pad[3]; };
    struct Pair { char *rec; CTexture *tex; };
    Slot    slots[20];                              // +0x000
    char    pad140[0x370 - 0x140];
    char   *ptrs[6];                                // +0x370
    Box     boxes[4];                               // +0x388
    Pair    pairs[12];                              // +0x3C8
    int     f428, f42C;                             // +0x428
    CTexture *names[9];                             // +0x430
    CTexture *rampTexture;                                 // +0x454
    char    path[0x558 - 0x458];                    // +0x458
    int     idLo, idHi;                             // +0x558
    char   *lock;                                   // +0x560 (a CLock in the file buffer, or 0)
    char   *eventHeader;                                 // +0x564
    char   *sharedTable;                                 // +0x568
    char   *data;                                   // +0x56C
    char   *splines;                                // +0x570
    char   *trackData;                              // +0x574
    CEnvReader *file;                               // +0x578
    int     kind, value;                            // +0x57C
    int     mode;                                   // +0x584
    char    b588, b589, b58A, sharedTraffic;
    unsigned char numSlots;                         // +0x58C
};

// 0x003F7344: the texture of each pickup kind.
const char *g_pickupNames[9] = {
    "pickup_boost", "pickup_score01", "pickup_score02", "pickup_score03", "pickup_multiplier_skull",
    "pickup_multiplierx2", "pickup_multiplierx4", "pickup_gamebreaker", "pickup_stealer",
};


extern CB3World g_world;                            // 0x0060EA00
// The parts of the world object the loader fills in. They are fields of g_world, not objects of their own: the
// game re-reads pickupState[1] after every store into roadSegs.
struct SWorldPickupView
{
    char      m_pad00[0x2C];
    CRoadSeg  roadSegs[64];                         // +0x2C (g_roadSegs)
    char      m_pad22C[0x12B760 - 0x22C];
    int       numPaths;                             // +0x12B760 (0x73A160: the number of g_trafficPaths)
    int       pickupState[10];                      // +0x12B764 (g_pickupState)
};
// Must stay an accessor that is called at each use, not a local pointer.
static __forceinline SWorldPickupView *WorldPickups() { return (SWorldPickupView *)&g_world; }

// Takes the next free slot for a pickup record. The three calls below must stay, not one call behind a joined test.
static __forceinline void AddSlot(CEnvRaw *e, char *rec)
{
    CEnvRaw::Slot *s = &e->slots[e->numSlots];
    s->rec = rec;
    s->taken = 0;
    s->m_09 = 0;
    s->takenBy = -1;
    s->tex = e->names[(unsigned char)rec[0x10]];
    e->numSlots++;
}

// FUNCTION: 0x0018b250 ?Prepare@CB3GameData@@
// One step of loading the event's data; true once everything is there (or nothing is to be loaded). The file starts with a table
// of event ids and offsets; the event's own header then gives the size and offset of each part. Each case waits until the read
// before it is done. sharedTraffic selects the traffic by e->kind / e->value from the shared table instead of the event's own.
// The last step hands out the grid, the checkpoint and finish markers, the pickups of this mode and the ramps.
bool CB3GameData::Prepare()
{
    CEnvRaw *e = (CEnvRaw *)this;
    if (!e->b589 || !e->b58A)
        return true;
    switch (e->mode) {
    case 1:
    case 0x18:
        e->b588 = 0;
        e->lock = 0;
        e->lock = (char *)(g_memoryManager.mode == 2 ? g_memoryManager.m_crashPickups.TryAcquire(g_memoryManager.mode)
                                               : g_memoryManager.m_racePickups.TryAcquire(g_memoryManager.mode));
        if (!e->lock)
            return false;
        e->mode = 2;
    case 2:
        e->file = (CEnvReader *)g_fileDevice->OpenFile(e->path, 0x11);
        if (!e->file)
            return false;
        e->mode = 3;
    case 3:
        if (!IsIdle())
            return false;
        e->file->Read(e->lock, 0x800);
        e->mode = 4;
    case 4:
        if (!IsIdle())
            return false;
        e->sharedTable = e->lock + 0x800;
        e->file->Read(e->sharedTable, 0x2800);
        e->mode = 5;
    case 5:
        {
            if (!IsIdle())
                return false;
            int *tab = (int *)e->lock;
            int offset = 0;
            // The count must stay read through e->lock at each pass, and the ids compared as 64-bit numbers.
            for (int i = 0; i < ((int *)e->lock)[0x98]; i++) {
                if (((__int64 *)(tab + 2))[i] == *(__int64 *)&e->idLo) {
                    offset = tab[i + 0x66];
                    break;
                }
            }
            e->eventHeader = e->sharedTable + 0x2800;
            e->file->Seek(offset, 0);
            e->mode = 6;
        }
    case 6:
        if (e->file->Poll() - 1 != 0)
            return false;
        e->file->Read(e->eventHeader, 0x800);
        e->mode = 7;
    case 7:
        if (!IsIdle())
            return false;
        if (e->sharedTraffic) {
            g_pickupState[3] = (int)(e->sharedTable + e->kind * 0x390);
            g_pickupState[7] = *(int *)(e->sharedTable + 0x2010 + e->kind * 4);
        } else {
            g_pickupState[3] = (int)e->eventHeader;
            g_pickupState[7] = *(int *)(e->eventHeader + 0x3B4);
        }
        e->data = e->eventHeader + 0x800;
        {
            int off = *(int *)(e->eventHeader + 0x3C0);
            e->file->Seek(off, 0);
        }
        e->mode = 8;
    case 8:
        if (!IsIdle())
            return false;
        e->file->Read(e->data, *(int *)(e->eventHeader + 0x3BC));
        e->mode = 9;
    case 9:
        if (!IsIdle())
            return false;
        {
            char *d = e->data;
            *(int *)(d + 0x3E0) += (int)d;
            *(int *)(d + 0x3E4) += (int)d;
        }
        *(int *)&g_trafficSystem = *(int *)(e->eventHeader + 0x3BC) + (int)e->data;
        // Here and in case 10 each arm must keep its own whole call.
        if (e->sharedTraffic)
            e->file->Seek(*(int *)(e->sharedTable + 0x2040 + e->value * 4), 0);
        else
            e->file->Seek(*(int *)(e->eventHeader + 0x3C8), 0);
        e->mode = 10;
    case 10:
        if (!IsIdle())
            return false;
        if (e->sharedTraffic)
            e->file->Read((void *)*(int *)&g_trafficSystem, *(int *)(e->sharedTable + 0x2034 + e->value * 4));
        else
            e->file->Read((void *)*(int *)&g_trafficSystem, *(int *)(e->eventHeader + 0x3C4));
        e->mode = 11;
    case 11:
        if (!IsIdle())
            return false;
        ((CTrackScene *)*(int *)&g_trafficSystem)->Relocate(*(int *)&g_trafficSystem);
        {
            char *end = (char *)*(int *)&g_trafficSystem;   // must stay a local, stored once below
            if (e->sharedTraffic)
                end += *(int *)(e->sharedTable + 0x2034 + e->value * 4);
            else
                end += *(int *)(e->eventHeader + 0x3C4);
            e->splines = end;
        }
        {
            int off = *(int *)(e->eventHeader + 0x3D0);
            e->file->Seek(off, 0);
        }
        e->mode = 12;
    case 12:
        if (!IsIdle())
            return false;
        e->file->Read(e->splines, *(int *)(e->eventHeader + 0x3CC));
        e->mode = 13;
    case 13:
        if (!IsIdle())
            return false;
        ((CTrackSplines *)e->splines)->Relocate((int)e->splines);
        for (int i = 0; i < ((CTrackSplines *)e->splines)->numRecs; i++)
            *(char **)&g_trafficPaths[i] = (char *)((CTrackSplines *)e->splines)->recs + i * 0x14;
        WorldPickups()->numPaths = ((CTrackSplines *)e->splines)->numRecs;
        e->trackData = e->splines + *(int *)(e->eventHeader + 0x3CC);
        {
            int off = *(int *)(e->eventHeader + 0x3D8);
            e->file->Seek(off, 0);
        }
        e->mode = 14;
    case 14:
        if (!IsIdle())
            return false;
        e->file->Read(e->trackData, *(int *)(e->eventHeader + 0x3D4));
        e->mode = 15;
    case 15:
        if (!IsIdle())
            return false;
        e->file->Close();
        e->file = 0;
        ((CTrackData *)e->trackData)->Relocate();
        WorldPickups()->pickupState[0] = (int)e->trackData;
        WorldPickups()->pickupState[4] = *(int *)(e->trackData + 0x20);
        WorldPickups()->pickupState[1] = *(int *)(e->trackData + 0x14);
        WorldPickups()->pickupState[2] = *(int *)(e->trackData + 0x1C);
        WorldPickups()->pickupState[8] = *(int *)(e->trackData + 0x18);
        WorldPickups()->pickupState[5] = *(int *)(e->trackData + 4);
        WorldPickups()->pickupState[6] = *(int *)(e->trackData + 0xC);
        WorldPickups()->pickupState[9] = *(int *)(e->trackData + 8);
        for (int i = 0; i < *(int *)(e->trackData + 4); i++)
            WorldPickups()->roadSegs[i].m_track = (CRoadTrack *)(WorldPickups()->pickupState[1] + i * 0x10);
        e->mode = 0x17;
        return false;
    case 0x17:
        for (int k = 0; k < 6; k++)
            e->ptrs[k] = e->data + k * 0x50;
        int i;      // must stay one counter for the three loops
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->lock)
                n = *(int *)(e->data + 0x3EC);
            if (i < n) {
                CEnvRaw::Box *b = &e->boxes[i];
                char *rec = e->data + 0x1E0 + i * 0x20;
                b->flag = 0;
                if (!b->tex)
                    b->tex = g_hudTextures->Find("check");
                b->rec = rec;
            }
        }
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->lock)
                n = *(int *)(e->data + 0x3F0);
            if (i < n) {
                CEnvRaw::Box *b = &e->boxes[2 + i];
                char *rec = e->data + 0x220 + i * 0x20;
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
                n = *(int *)(e->data + 0x3F4);
            if (i < n) {
                char *rec = e->data + 0x260 + i * 0x20;
                if (!e->pairs[i].tex)
                    e->pairs[i].tex = g_hudTextures->Find("check");
                e->pairs[i].rec = rec;
            }
        }
        e->numSlots = 0;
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
            for (int i = 0; i < *(int *)(e->data + 0x3F8); i++) {
                char *rec = *(char **)(e->data + 0x3E0) + i * 0x20;
                if (plain && (rec[0x11] & 1)) {
                    AddSlot(e, rec);
                } else if (flagA && (rec[0x11] & 4)) {
                    AddSlot(e, rec);
                } else if (flagB && (rec[0x11] & 2)) {
                    AddSlot(e, rec);
                }
            }
            e->rampTexture = g_hudTextures->Find("ramp");
            for (int i = 0; i < *(int *)(e->data + 0x3FC); i++)
                ((CEnvChannel *)(e->pad140 + i * 0x70))->Setup(*(char **)(e->data + 0x3E4) + i * 0x50);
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
    float b = g_k3A7950;
    float a = g_k3A7950;
    float time = g_worldTime;
    for (int i = 0; i < m_numSlots; i++)
        m_slots[i].Update(time);
    // Must stay set through a pointer.
    int *counts = &Field428();
    counts[0] = 4;
    counts[1] = 4;
    for (int i = 0; i < Data()->m_numChannels; i++)
        m_channels[i].Update(&b, &a, numRacers);
}

// FUNCTION: 0x0018bd60 ?Shutdown@CB3GameData@@
// Once both halves have finished, clear everything and release the environment's lock.
void CB3GameData::Shutdown()
{
    if (!m_589 || !m_58A)
        return;
    m_lock = 0;
    m_mode = 0x18;
    m_589 = false;
    m_58A = false;
    g_pickupState[0] = 0;
    g_pickupState[4] = 0;
    g_pickupState[1] = 0;
    g_pickupState[2] = 0;
    g_pickupState[8] = 0;
    g_pickupState[3] = 0;
    g_pickupState[5] = 0;
    g_pickupState[6] = 0;
    g_pickupState[9] = 0;
    g_pickupState[7] = 0;
    m_gridRecs[0] = 0;
    m_gridRecs[1] = 0;
    m_gridRecs[2] = 0;
    m_gridRecs[3] = 0;
    m_gridRecs[4] = 0;
    m_gridRecs[5] = 0;
    for (int i = 0; i < 4; i++)
        ClearTimer(&m_timers[i]);
    for (int i = 0; i < 12; i++) {
        m_pairs[i].m_texture = 0;
        m_pairs[i].m_rec = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_slots[i].m_rec = 0;
        m_slots[i].m_taken = 0;
        m_slots[i].m_09 = 0;
        m_slots[i].m_takenBy = -1;
    }
    for (int i = 0; i < 5; i++)
        m_channels[i].m_rec = 0;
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
