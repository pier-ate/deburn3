// The racers: their base class CB3RaceCar and the local player's CB3PlayerCar (0x18C2C0-0x18E820). Loading and drawing the
// car's model, following the car along the road, putting it back there, the end of its race, the gaps between racers.
// "Model" in the names here is the racer (CRacer, game/racers.h) with its car model; the car that moves is CPlayerCar.
// CB3RaceCar and its children have the virtual functions of that one object; RacerOf(this) gives its fields.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/inobject.h"
#include <new>
#include "core/defs.h"
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashprops.h"
#include "vehicle/vtcar.h"
#include "render/water.h"
#include "core/matrix.h"
#include "gamemodes/offlinemodes.h"
#include "game/raceobj.h"
#include "world/eventdata.h"
#include <stddef.h>
#include <string.h>
#include "game/locks.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/memorytable.h"

// Placement new without the null check (the original constructs straight into the caller's result slot).
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}

// 0x1AD4A0 (entitymgr.cpp); vehiclesim.h declares it as returning char.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);

#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
struct CProgressCopy { int d[0x32]; };  // a CB3FinishedScore: the running score at +0x10D0, its copy at +0x16D0

#include "debug/entitymgr.h"

#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "gamemodes/carparts.h"
#include "ai/airoad.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "core/matrix.h"

#include "assets/idlist.h"
#include "world/eventmarkers.h"
#include "game/locks.h"
#include "physics/cardamage.h"          // SCarDefinition, SCarDamage: how the car looks
#include "fx/fxtypes.h"                 // SFxObj: the recorder of a crash
#include "cg1/packedtexture.h"
#include "render/radialblur.h"          // SModelDrawState

extern void ResetCrashCombo(SFxObj *fx);  // 0x17A8B0 (crashrecorder.cpp)

// FUNCTION: 0x0018c470
// A step of loading the player's car, like the AI car's (0x1706A0); the result is true when it is done. Then sets the track
// section to load for the player to that of its place on the grid, and clears the player's own state and crash recorder.
bool CB3PlayerCar::Prepare()
{
    CRacer *r = RacerOf(this);
    r->progress.packedControls[0] = 0;
    r->progress.packedControls[1] = 0;
    r->progress.packedControls[2] &= 0xE0;
    bool ok = ((CB3AICar *)this)->CB3AICar::Prepare();
    if (ok && r->progress.startPlace && *r->progress.startPlace)
        (&g_streamPool.m_section)[r->progress.playerIndex] = (*r->progress.startPlace)->m_streamSection;
    r->progress.stuckTime = -1.0f;
    r->progress.out = false;
    r->progress.watching = false;
    SFxObj *fx = &r->progress.CrashRecorder();
    fx->m_racer = r;
    fx->m_car = 0;
    ResetCrashCombo(fx);
    fx->m_active = 0;
    return ok;
}

// 0x10A960 (src/vehicle/rigidbody.cpp): stops the car where it is.
extern void StopImmediately(CPlayerCar *car);
// hud/racestate.h's CCarMgr (that header cannot be included here: it has a CPlayerCar of its own), with GetPlayerCar
// (0x1A8F0). The two cars are 0x4AD0 apart; the CPlayerCar known here is shorter, so the distance is written out. Both
// definitions of GetPlayerCar must do the same: the linker keeps only one of them.
struct CCarMgr
{
    enum { kPlayerCarStride = 0x4AD0 };
    char        pad00000[0x1CB80];
    char        cars[2 * kPlayerCarStride];     // +0x1CB80: CPlayerCar[2]
    char        pad26120[0xE6C80 - 0x1CB80 - 2 * kPlayerCarStride];
    int         numPlayers;             // +0xE6C80
    __declspec(noinline) CPlayerCar *GetPlayerCar(int player)
    {
        if (player < numPlayers)
            return (CPlayerCar *)&cars[player * kPlayerCarStride];
        return 0;
    }
};
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310
extern void UpdateCrashCombo(char *fx);                          // 0x17AF50 (crashrecorder.cpp)
extern void __stdcall ResetCarInAILanes(CB3PlayerCar *self, bool pointToPoint);   // 0x18C940

// Must be a helper, not written in Update: it would change functions Update calls (0x172BC0, 0x172D20).
static __forceinline void ZeroModelDir(CRacer *r)
{
    r->progress.LastDriveDir() = CVec4(_mm_setzero_ps());
}

// FUNCTION: 0x0018c510
// The per-frame update of a player's racer. While the AI drives the car (+0x27D8) it runs the AI car's update, and a car
// that is stuck (slower than 5 mph for 0.25 s) while the player is being shown a takedown is put back on the road. Otherwise
// it runs the base update, and when the race is over for the player (+0x134C = 3) it hands the car to the AI.
void CB3PlayerCar::Update()
{
    CRacer *r = RacerOf(this);
    SFxObj *fx = &r->progress.CrashRecorder();
    if (fx->m_active) {
        fx->m_hasNewRecord = 0;
        UpdateCrashCombo((char *)fx);
        fx->m_itemsLeft = 0;
    }
    if (r->progress.out) {
        ((CB3AICar *)this)->CB3AICar::Update();
        if (!m_crashing && r->progress.speedSpread < 0.5f
            && 5.0f > r->progress.car->m_speed * 2.2369363f
            && g_session && g_session->mode
            && g_session->mode->IsUsingTakedownCamera(m_playerIndex)) {
            if (r->progress.stuckTime == -1.0f) {
                r->progress.stuckTime = 0.25f;
                return;
            }
            r->progress.stuckTime -= g_frameTime;
            if (r->progress.stuckTime <= 0.0f) {
                r->progress.stuckTime = -1.0f;
                CPlayerCar *car = g_carMgr.GetPlayerCar(m_playerIndex);
                StopImmediately(car);
                // The byte at 0x73A19A is g_raceState.roadDirection, as in StopCrashing; not pointToPoint.
                // ONLY-MATCHING: the choice between two equal values.
                ResetCarInAILanes(this, r ? *((bool *)&g_raceState + 0x16) : *((bool *)&g_raceState + 0x16));
                ((CVehicle *)car)->ResetOnTrack(1, 0);
            }
        } else {
            r->progress.stuckTime = -1.0f;
        }
    } else {
        CB3RaceCar::Update();
        ((CB3AICar *)this)->UpdateAICheckpoint();
        if (r->progress.state == RACESTATE_FINISHED) {
            if (r->progress.out != true) {
                r->progress.out = true;
                ZeroModelDir(r);
                r->progress.Planner().Reset();
            }
            g_hudManager.players[m_playerIndex].SetState(4);
        }
    }
}

// FUNCTION: 0x0018c6c0
void CB3PlayerCar::Release()
{
    m_lastCheckpoint = 0xFF;
    ((CB3AICar *)this)->ReleaseBase();
    m_loadState = 0x18;
    m_watching = false;
}

// FUNCTION: 0x0018c6f0
// Claims a free engine voice for the car (one of the 2 player voices, else one of the 5 AI voices; none in the front
// end) and starts it with the car's id.
bool CB3PlayerCar::PrepareSound()
{
    CRacer *r = RacerOf(this);
    if (r->progress.voice == 0) {
        CVehicleSound *found;
        if (g_session != &g_tracker && g_session != &g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 2; i++) {
                if (!set->m_player[i].m_inUse) {
                    set->m_player[i].m_inUse = true;
                    found = &set->m_player[i];
                    goto have;
                }
            }
            for (unsigned i = 0; i < 5; i++) {
                if (!set->m_ai[i].m_inUse) {
                    set->m_ai[i].m_inUse = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        r->progress.voice = found;
    }
    CVehicleSound *v = r->progress.voice;
    if (v) {
        CgsID id = r->progress.CarId();
        return v->Init(id, r->progress.slot);
    }
    return true;
}

// FUNCTION: 0x0018c7d0
void CB3PlayerCar::StartCrashing(int a)
{
    m_atReplayPlace = false;
    m_rollSin = 0.0f;
    m_rollCos = 1.0f;
    m_pitchSin = 0.0f;
    m_pitchCos = 1.0f;
    m_crashing = true;
    g_hudManager.players[m_playerIndex].SetState(2);
}

#undef P

// FUNCTION: 0x0018c820
// The crash is over: puts the car back on the road (0x18C940), resets the AI driver if it has the car, and tells the
// player's camera and HUD.
void CB3PlayerCar::StopCrashing()
{
    CLocalSlot *MATCH_VOLATILE slot;   // MATCH_VOLATILE: not used afterwards, but must stay
    if (m_playerIndex < g_localCountA)
        slot = &g_localSlotA + m_playerIndex;
    else
        slot = 0;
    // The byte at 0x73A19A is g_raceState.roadDirection, not pointToPoint.
    ResetCarInAILanes(this, *((bool *)&g_raceState + 0x16));
    if (RacerOf(this)->progress.out) {
        CB3AICar *ai = (CB3AICar *)this;
        CB3AICar::PutBackOnRoad(ai, *((bool *)&g_raceState + 0x16));
        m_crashing = false;
        ai->m_stoppedCrashing = true;
        ai->m_driveDir.v = _mm_setzero_ps();
        ai->m_lastDriveDir.v = _mm_setzero_ps();
        ai->m_planner.Reset();
    } else {
        m_crashing = false;
        ((CB3AICar *)this)->m_stoppedCrashing = true;
    }
    CB3PlayerCameraManager *flow = &g_playerFlows[m_playerIndex];
    if (CurrentStateId(&g_playerFlows[m_playerIndex]) != 0xBA38E7C8878337FFui64) {
        if (!g_noFrontEndReturn && RacerOf(this)->progress.finishReason != FINISH_FINISHED && RacerOf(this)->progress.finishReason != FINISH_WON)
            flow->Notify(0x11, 0);
        else
            flow->Notify(0x14, 0);
    }
    g_hudManager.players[m_playerIndex].SetState(1);
}
extern void __stdcall RepositionCarInLane(CB3PlayerCar *self);     // 0x18E3E0
// 0x18C940 must call it through this wrapper, or CB3PlayerCar::Update changes.
static __forceinline void PlaceAtFreeNode(CB3PlayerCar *self) { RepositionCarInLane(self); }

// FUNCTION: 0x0018c940
// Puts the car back on the road after a crash. The road has several lanes side by side, each a segment whose nodes link to
// the next lane on either side: goes over to the last lane on one side, then looks for the first lane back from there where
// a car may stand and no other racer is (FindFreeRoadNode); if there is none, the same one node further on, and so on.
// `pointToPoint` is really g_raceState.roadDirection and picks the side.
// The same code as CB3AICar::PutBackOnRoad (0x1709F0, ai/b3aicar.cpp); keep the two alike.
void __stdcall ResetCarInAILanes(CB3PlayerCar *self, bool pointToPoint)
{
    CRacer *r = RacerOf(self);
    CRoadSeg *seg = r->progress.roadSegment;
    if (!seg)
        return;
    int side = pointToPoint != 0;
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned short *pnode = &r->progress.roadNode;
    int node = *pnode;
    unsigned char next = nodes[node].m_seg[side];
    unsigned short nextNode = nodes[node].m_next[side];
    MATCH_VOLATILE bool found = false;   // MATCH_VOLATILE: always false
    while (next != 0xFF) {
        seg = &g_roadSegs[next];
        node = nextNode;
        nodes = seg->m_track->m_nodes;
        next = nodes[node].m_seg[side];
        nextNode = nodes[node].m_next[side];
    }
    CRoadSeg **pseg = &r->progress.roadSegment;
    bool done = seg->FindFreeRoadNode(node, r, pointToPoint, pseg, pnode) ? true : found;
    int start = node;
    while (!done) {
        CRoadTrack *t = seg->m_track;
        node++;
        if (node >= t->m_count) {
            if (t->m_loops)
                node -= t->m_count;
            else
                node = start;
        }
        if (seg->FindFreeRoadNode(node, r, pointToPoint, pseg, pnode) || node == start)
            break;
    }
    if ((*pseg)->m_track->m_nodes[*pnode].m_flags & 0xC0)
        PlaceAtFreeNode(self);
    else
        PlaceAtFreeNode(self);
}

// FUNCTION: 0x0018ca70
CVec4 CB3PlayerCar::GetPosition()
{
    if (m_watching)
        return *(CVec4 *)((SFlowPose *)g_playerFlows[m_playerIndex].m_context)->m_position;
    return m_pos;
}

// FUNCTION: 0x0018cac0
int CB3PlayerCar::GetSlice()
{
    if (m_watching && !g_crashSceneActive)
        return m_retiredSlice;
    return m_slice;
}

// FUNCTION: 0x0018caf0
// The track section that a local player sees: its car's, or while it watches others (m_watching) the one where its race ended
// or, in a crash scene, where its camera is.
int RacerSection(CRacer *r)
{
    if (r->progress.watching) {
        if (g_crashSceneActive)
            return WorldSectionAt(&g_worldStreams[r->progress.playerIndex], (const CVec4 *)(g_playerFlows[r->progress.playerIndex].m_context + 0x30));
        return r->progress.retiredSection;
    }
    CLocalSlot *slot = (r->progress.playerIndex < g_localCountA) ? &g_localSlotA + r->progress.playerIndex : 0;
    return slot->m_streamSection;
}

// FUNCTION: 0x0018cb60
// Hands a local player's car to the AI, or back to the player.
void SetAIControlled(CB3AICar *self, bool on)
{
    CRacer *r = RacerOf(self);
    if (on == r->progress.out)
        return;
    r->progress.out = on;
    if (on) {
        self->m_lastDriveDir = CVec4(_mm_setzero_ps());
        self->m_planner.Reset();
        return;
    }
    CCarEntity *car = self->m_car;
    car->m_crashResistance = 1.0f;
    car = self->m_car;
    if (car->m_powerslide == 4)
        car->m_powerslide = 0;
}

// ---- the table of the track's props (0x18CBC0) ----
// The game's own copy of the track's props (lamp posts, signs ...), which it changes as they are knocked over: the table
// SCrashPropTable (debug/entitymgr.h), called SStreamCopy here. Its arrays are carved out of one block of memory by the
// allocator SStreamArena, a CFeStreamBuffer.
extern CFeStreamBuffer *g_memHookOwner;    // 0x004A1ED8
struct SStreamArena
{
    char     used;                      // +0x00 set by the first request (CFeStreamBuffer's flag byte)
    char     pad01[3];
    void    *buf;                       // +0x04
    unsigned base;                      // +0x08
    unsigned end;                       // +0x0C
    unsigned cur;                       // +0x10 the cursor moves even when the request fails
    unsigned align;                     // +0x14 alignment of the last request
    unsigned result;                    // +0x18 the last result (0 = no room)

    void Init(unsigned b, unsigned size)
    {
        base = b;
        end = b + size;
        cur = b;
        used = 1;
    }
    void *Alloc(unsigned size, unsigned al)
    {
        align = al;
        unsigned p = (cur + align - 1) & ~(align - 1);     // must use the member, not `al`
        cur = p + size;
        if (cur > end) {
            result = 0;
            return 0;
        }
        result = p;
        return (void *)p;
    }
    // Alloc for byte arrays; the size must be a byte. ONLY-MATCHING: the choice between two equal sums.
    void *AllocBytes(unsigned char size)
    {
        align = 1;
        unsigned n = size;
        unsigned p = (cur + align - 1) & ~(align - 1);
        cur = align ? p + n : p + n;
        if (cur > end) {
            result = 0;
            return 0;
        }
        result = p;
        return (void *)p;
    }
    void Release() { ((CFeStreamBuffer *)this)->Release(); }
    // What an expanded Release() still does once buf is known to be 0: gives the memory hooks back.
    void ReleaseHooks()
    {
        if ((CFeStreamBuffer *)this == g_memHookOwner) {
            *GetOnlineMemHooks() = g_defaultMemHooks;
            g_memHookOwner = 0;
        }
    }
};
struct SStreamRun { unsigned short value; unsigned char index; unsigned char zero; };     // SCrashProp: matrix, type, state
struct SStreamCopy
{
    unsigned     base;                  // +0x00 the locked block's address (TryAcquire's value)
    CMatrix     *matrices;              // +0x04
    unsigned char *bytes;               // +0x08
    int          m_0c;                  // +0x0C
    unsigned short m_numMatrices;                // +0x10
    unsigned char  m_numKinds;                // +0x12
    char         pad13;
    unsigned char **counts;             // +0x14 [section][type] number of props
    SStreamRun ***lists;                // +0x18 [section][type] -> props
    int          m_1c[0x20];            // +0x1C the props that are loose, none yet
};
// The same tables in the track's file.
struct SStreamIndexView
{
    char            pad00[0x36];
    unsigned char   m_numKinds;               // +0x36
    char            pad37[0x40 - 0x37];
    unsigned short  m_numMatrices;               // +0x40
    char            pad42[2];
    unsigned char  *m_bytes;               // +0x44
    CMatrix        *m_matrices;               // +0x48
    unsigned char **m_counts;               // +0x4C
    SStreamRun ***m_lists;               // +0x50
    short           m_numSections;               // +0x54
};
// FUNCTION: 0x0018cbc0
// Fills the table of props from the track's (g_streamIndex), all standing. False only if there is no memory block yet; if
// the block is too small it gives up and still returns true. In the original `a` is a CFeStreamBuffer (app/feloadtask.h)
// whose destructor releases it again; here those second calls are written out by hand.
bool CopyWorldStreamIndex(SStreamCopy *self)
{
    SStreamArena a;
    a.buf = 0;
    a.used = 0;
    a.align = 4;
    if (self->base == 0) {
        unsigned held;
        if (g_memoryManager.mode == 2)
            held = g_memoryManager.m_crashSharedCarData.TryAcquire(g_memoryManager.mode);
        else
            held = g_memoryManager.m_raceSharedCarData.TryAcquire(g_memoryManager.mode);
        self->base = held;
        if (self->base == 0) {
            a.Release();
            return false;
        }
    }
    unsigned lockSize = g_memoryManager.mode == 2 ? g_memoryManager.m_crashSharedCarData.size : g_memoryManager.m_raceSharedCarData.size;
    a.Init(self->base, lockSize);
    SStreamIndexView *idx = (SStreamIndexView *)g_streamIndex;
    unsigned short count = idx->m_numMatrices;
    unsigned char nbytes = idx->m_numKinds;
    self->matrices = (CMatrix *)a.Alloc(count * 0x40, 0x10);
    if (!self->matrices) { a.Release(); a.Release(); return true; }
    for (int i = 0; i < count; i++) {
        const CMatrix *s = &idx->m_matrices[i];
        CMatrix *d = &self->matrices[i];
        d->row[0] = s->row[0];
        d->row[1] = s->row[1];
        d->row[2] = s->row[2];
        d->row[3] = s->row[3];
    }
    self->bytes = (unsigned char *)a.AllocBytes(nbytes);
    if (!self->bytes) { a.Release(); a.Release(); return true; }
    for (int i = 0; i < nbytes; i++)
        self->bytes[i] = idx->m_bytes[i];
    self->counts = (unsigned char **)a.Alloc(idx->m_numSections * 4, 4);
    if (!self->counts) { a.Release(); a.Release(); return true; }
    for (int j = 0; j < idx->m_numSections; j++) {
        self->counts[j] = (unsigned char *)a.AllocBytes(nbytes);
        if (!self->counts[j]) {
            a.ReleaseHooks();
            return true;
        }
    }
    for (int j = 0; j < idx->m_numSections; j++)
        for (int i = 0; i < nbytes; i++)
            self->counts[j][i] = idx->m_counts[j][i];
    self->lists = (SStreamRun ***)a.Alloc(idx->m_numSections * 4, 4);
    if (!self->lists)
        goto out;
    for (int j = 0; j < idx->m_numSections; j++) {
        self->lists[j] = (SStreamRun **)a.Alloc(nbytes * 4, 0x10);
        if (!self->lists[j]) {
            a.ReleaseHooks();
            return true;
        }
        for (int i = 0; i < nbytes; i++) {
            self->lists[j][i] = (SStreamRun *)a.Alloc(self->counts[j][i] * 4, 2);
            if (!self->lists[j][i])
                goto out;
        }
    }
    for (int j = 0; j < idx->m_numSections; j++)
        for (int i = 0; i < nbytes; i++)
            for (int k = 0; k < self->counts[j][i]; k++) {
                self->lists[j][i][k].value = idx->m_lists[j][i][k].value;
                self->lists[j][i][k].index = (unsigned char)i;
                self->lists[j][i][k].zero = 0;
            }
    self->m_numMatrices = count;
    self->m_numKinds = nbytes;
    self->m_0c = 0;
    memset(self->m_1c, 0, sizeof(self->m_1c));
out:
    a.ReleaseHooks();
    return true;
}

// FUNCTION: 0x0018d020
// The racer's state before its first car is loaded: no car, no engine voice, no hits, no gates.
// The loop over the two entries at +0x133C must stay a loop.
void ResetModelState(CB3AICar *self)
{
    CRacer *r = RacerOf(self);
    r->progress.snapA = 0;
    r->progress.snapB = 0;
    r->progress.carCategory = 8;
    r->Definition().model = 0;
    r->Damage().fx.wreckOnWall = 0;
    r->Damage().fx.damage = 0;
    r->Damage().fx.model = 0;
    r->Damage().fx.hits[0].dirTime.w = 0.0f;
    r->Damage().fx.hits[1].dirTime.w = 0.0f;
    r->Damage().fx.hits[2].dirTime.w = 0.0f;
    r->Damage().fx.hits[3].dirTime.w = 0.0f;
    r->Damage().fx.rngStep = 0x02B9D6F8;
    r->Damage().fx.rngSeed = 0xFD462907;
    r->progress.voice = 0;
    r->progress.startGate = 0;
    r->progress.lapGate = 0;
    r->progress.numGates = 0;
    r->progress.gates = 0;
    for (int i = 0; i < 2; i++)
        ((int *)&r->progress.combo.m_racer)[i * 3] = 0;     // combo.m_racer and, 12 bytes on, crashRecorder
    r->progress.loaded = true;
    r->progress.loadId = 0;
    r->progress.gateSet = 0;
    r->progress.m8AC = 0;
    r->progress.loadStep = 1;
}
bool FixupLoadedModel(void *buffer);    // 0x000310F0
// CB3RaceCar::Prepare (0x18D0E0) must make its calls to FixupLoadedModel, Prepare and GetVehiclePath through the
// helpers below, with these parameters: called directly, functions further down change.
static __forceinline void FixupModelData(CRacer *r) { FixupLoadedModel(r->Definition().model); }
// The body is compiled with inline_depth(0), so each statement that uses a helper is wrapped in inline_depth(1).
static __forceinline void PartFxSetup(SCarPartFx *fx, SCarDefinition *def, SCarDamage *damage)
{
    fx->Prepare(def, damage);
}
// Must be a helper, not a dead CVec4 in the body.
static __forceinline void ModelAlign16()
{
    CVec4 frame16_;                     // ONLY-MATCHING: unused, aligns the stack frame to 16
    (void)frame16_;
}
// The file name of a car (0x157210). Must take the id by address and look the index up itself.
static __forceinline void ModelVehiclePath(const CgsID *id, char *path)
{
    g_vehicleList.GetVehiclePath(path, g_vehicleList.ids[g_vehicleList.IndexOf(*id)]);
}
// CRacer::Definition and Damage as macros: Prepare is compiled without inlining.
#define DEFINITION (*(SCarDefinition *)r->matrix)
#define DAMAGE (*(SCarDamage *)r->damage)
#pragma inline_depth(0)                 // the game calls NumSplitMarkers (0x18C260) out of line
// FUNCTION: 0x0018d0e0
// Loads the car's model, one step per call. Returns false until it is done (then PrepareSound's result):
// - 1, 24: finds the racer's place on the grid, its gates and the number of laps;
// - 2: gets the memory and starts loading the .bgv file;
// - 3: waits for it and turns its offsets into pointers;
// - 23: sets the car to undamaged and every field of the racer to its start value, finds its place on the road, and makes
//   the racer's score ready.
// The base class's own slot 0; the overrides 0x18C2C0 and 0x1706A0 call it. The matrix rows are copied one by one
// because CMatrix::operator= would become a call here.
bool CB3RaceCar::Prepare()
{
    CRacer *r = (CRacer *)this;
#pragma inline_depth(1)                 // for this statement only
    ModelAlign16();
#pragma inline_depth(0)
    switch (r->progress.loadStep) {
    case 1:
    case 24: {
        r->progress.m8D9 = false;
        int idx;
        if (g_session && g_session->mode)
            idx = g_session->mode->AssignStartPositionIndex(r->progress.slot);
        else
            idx = r->progress.slot;
        r->progress.startPlace = &g_eventMarkers.m_startPlaces[idx];
        if (g_eventMarkers.m_loaded && g_eventMarkers.m_places->m_numChecks > 0 && r->progress.gateSet >= 0) {
            int off = r->progress.gateSet << 4;
            r->progress.startGate = (const CScoreGateRef *)((char *)&g_eventMarkers.m_checkMarkers + off);
            r->progress.lapGate = (const CScoreGateRef *)((char *)&g_eventMarkers.m_finishMarkers + off);
            r->progress.numGates = g_eventMarkers.NumSplitMarkers();
            r->progress.gates = (const CScoreGateRef *)&g_eventMarkers.m_splitMarkers;
        }
        r->progress.numLaps = g_session->GetNumLaps();
        r->progress.loadStep = 2;
    }
    // fall through
    case 2: {
        int owner = g_memoryManager.mode;
        CLock *lock;
        if (owner == 0)
            lock = &g_memoryManager.m_menuCarModels[r->progress.slot];
        else if (owner == 2)
            lock = &g_memoryManager.m_crashCarModels[r->progress.slot];
        else
            lock = &g_memoryManager.m_raceCarModels[r->progress.slot];
        DEFINITION.model = (SCarPartModel *)lock->TryAcquire(owner);
        if (!DEFINITION.model)
            return false;
        char path[0x28];
#pragma inline_depth(1)                 // for this statement only
        ModelVehiclePath((CgsID *)&r->progress.snapA, path);
#pragma inline_depth(0)
        strcat(path, ".bgv");
        int size;
        if (g_memoryManager.mode == 0)
            size = g_memoryManager.m_menuCarModels[0].size;
        else if (g_memoryManager.mode == 2)
            size = g_memoryManager.m_crashCarModels[0].size;
        else
            size = g_memoryManager.m_raceCarModels[0].size;
        r->progress.loadId = g_loadQueue.Load(path, &r->progress.loaded, DEFINITION.model, size);
        r->progress.loadStep = 3;
    }
    // fall through
    case 3:
        if (!r->progress.loaded)
            return false;
        if (r->progress.loadId)
#pragma inline_depth(1)                 // for this statement only
            FixupModelData(r);
#pragma inline_depth(0)
        r->progress.loadId = 0;
        r->progress.loadStep = 23;
    // fall through
    case 23: {
        DEFINITION.m.row[0].v = g_vecX.v;
        CMatrix *def = &DEFINITION.m;
        def->row[1].v = g_vecY.v;
        def->row[2].v = g_vecZ.v;
        def->row[3].v = g_vecOrigin.v;
        for (int i = 0; i < DEFINITION.model->numWheels; i++) {
            CMatrix *d = &DAMAGE.wheelMatrix[i];
            const CMatrix *s = &DEFINITION.model->wheelRest[i];
            d->row[0].v = s->row[0].v;
            d->row[1].v = s->row[1].v;
            d->row[2].v = s->row[2].v;
            d->row[3].v = s->row[3].v;
        }
        for (int i = 0; i < DEFINITION.model->numParts; i++) {
            CMatrix *d = &DAMAGE.partBase[i];
            const CMatrix *s = &DEFINITION.model->partBase[i];
            d->row[0].v = s->row[0].v;
            d->row[1].v = s->row[1].v;
            d->row[2].v = s->row[2].v;
            d->row[3].v = s->row[3].v;
        }
        float *ff = DAMAGE.hingeAngle;
        for (int i = 0; i < 6; i++)
            ff[i] = 0.0f;
        if (DEFINITION.colour >= (signed char)DEFINITION.model->colourTexture->m_numSurfaces)
            DEFINITION.colour = DEFINITION.colour % (signed char)DEFINITION.model->colourTexture->m_numSurfaces;
        // Sets up the damage solver from the car's definition and damage.
#pragma inline_depth(1)                 // for this statement only
        PartFxSetup(&DAMAGE.fx, (SCarDefinition *)def, &DAMAGE);
#pragma inline_depth(0)
        for (int i = 0; i < DEFINITION.model->numWheels; i++) {
            DAMAGE.wheelRadius[i] = DEFINITION.model->wheelRadius[i] * DEFINITION.model->wheelScale;
            DAMAGE.wheelSpinRate[i] = 0.0f;
        }
        r->progress.crashing = false;
        float *gaps = r->progress.gaps;
        for (int i = 0; i < 6; i++)
            gaps[i] = 0.0f;
        int idLo = r->progress.snapA;
        int idHi = r->progress.snapB;
        DEFINITION.speed = 0.0f;
        DEFINITION.lights = 0;
        DEFINITION.streamSection = -1;
        DEFINITION.visible = 0;
        r->progress.sidedIndicators = false;
        if (idLo == (int)0x81EB4000 && idHi == (int)0x961647D1)
            r->progress.sidedIndicators = true;
        if (idLo == (int)0x82AE9000 && idHi == (int)0x961647D1)
            r->progress.sidedIndicators = true;
        r->progress.strongFlame = false;
        if (idLo == (int)0x95EE2E00 && idHi == 0x5B55839B)
            r->progress.strongFlame = true;
        if (idLo == (int)0x81EE2E00 && idHi == (int)0x961647D1)
            r->progress.strongFlame = true;
        if (idLo == (int)0xE2EE2E00 && idHi == 0x5C3791C1)
            r->progress.strongFlame = true;
        if (idLo == 0x21EE2E00 && idHi == (int)0xB8A15FE9)
            r->progress.strongFlame = true;
        if (idLo == 0x4FEE2E00 && idHi == (int)0xB959BADE)
            r->progress.strongFlame = true;
        r->progress.m7EC = 0.0f;
        r->progress.hornOn = false;
        r->progress.m7F0 = 0.0f;
        r->progress.driveStage = 0;
        r->progress.inOncoming = false;
        r->progress.active = true;
        r->progress.roadSegment = 0;
        r->progress.roadNode = 0xFF;
        r->progress.roadLane = 0xFF;
        r->progress.sliceFrac = 0.0f;
        r->progress.slice = -1;
        r->progress.atReplayPlace = false;
        CVec4 *m = (CVec4 *)r->progress.replayMatrix;
        m[0].v = g_vecX.v;
        m[1].v = g_vecY.v;
        m[2].v = g_vecZ.v;
        m[3].v = g_vecOrigin.v;
        DEFINITION.rollCos = 1.0f;
        DEFINITION.pitchCos = 1.0f;
        float *sc = &DEFINITION.rollSin;
        sc[0] = 0.0f;
        sc[2] = 0.0f;
        float *fx = DAMAGE.groundNormal;
        fx[1] = 1.0f;
        fx[0] = 0.0f;
        fx[2] = 0.0f;
        ((int *)fx)[3] = *(int *)&DEFINITION.model->wheelScale;
        r->progress.m8DC = -1.0f;
        r->progress.m8E4 = 0.0f;
        r->progress.m8E0 = 0.0f;
        r->progress.m829 = true;
        r->progress.visible = true;
        r->progress.m8E8 = 1.2f;
        r->progress.lightFlags = false;
        CStartPlace *start = *r->progress.startPlace;
        if (start && g_trackDataTables[5] > 0) {
            UpdateCurrentAILaneSegment((CRoadSegView **)&r->progress.roadSegment, &r->progress.roadLane, &r->progress.sliceFrac, false, &r->progress.roadNode, (CWorldPos *)&start->m_place.row[3]);
            r->progress.slice = r->progress.roadSegment->m_track->m_nodes[r->progress.roadNode].m_slice;
        }
        r->progress.framesOffRoad = 0;
        r->progress.speedSample = 0;
        r->progress.speedSpread = 0.0f; r->progress.speedSamples[0] = 0.0f; r->progress.speedSamples[1] = 0.0f; r->progress.speedSamples[2] = 0.0f; r->progress.speedSamples[3] = 0.0f;
        if (g_raceState.trackIdHi | g_raceState.trackIdLo) {    // a track is loaded; trackIdHi must stay first
            ((CB3Score *)&r->progress)->Prepare(r->progress.slot);
            if (!g_replayRunning)
                ((CB3FinishedScore *)&r->progress.finalScore)->Prepare((short)(unsigned)r->progress.slot);
        }
        r->progress.stoppedCrashing = true;
        r->progress.keepBlur = false;
        r->progress.controlsOn = true;
        r->progress.m8EE = true;
        r->progress.retiredSlice = -1;
        r->progress.retiredSection = -1;
        break;
    }
    }
    return ((CB3NetworkCar *)this)->PrepareSound();    // virtual
}
#pragma inline_depth()
#undef DEFINITION
#undef DAMAGE

extern void __stdcall UpdateRacerGaps(CRacer *me);          // 0x18E0E0
void UpdateSpeedSpread(CRacer *r);                          // 0x18E710

#pragma inline_depth(0)
static __forceinline void VmNormaliseOutOfLine(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()
// FUNCTION: 0x0018d790
// The per-frame update every racer shares:
// - finds the car's place on the road (segment, node, lane, direction, oncoming lane or not);
// - when there is no road at all, puts the car back, except a network player's, and ends its crash if it had one;
// - in a point-to-point race, takes a racer that has finished out of play at the end of the road;
// - refreshes the gaps to the other racers and the speed spread.
// The base class's own slot 1; the overrides 0x18C3B0, 0x18C510 and 0x170820 call it. It must stay virtual and must always
// be called qualified.
void CB3RaceCar::Update()
{
    CRacer *r = RacerOf(this);
    if (*r->progress.startPlace == 0)
        return;
    if (!r->progress.active) {
        CPlayerCar *car = (CPlayerCar *)g_slotCars[r->progress.slot].car;
        car->m_collisionOff |= 0x18;
        ClearContactState(0, car);
    }
    if (g_trackDataTables[5] > 0) {
        CRoadSegView *key = (CRoadSegView *)r->progress.roadSegment;
        int mode = r->progress.kind;
        unsigned char flag = r->progress.roadLane;
        float out = r->progress.sliceFrac;
        unsigned short idx = r->progress.roadNode;
        // ONLY-MATCHING: the choice between two equal addresses.
        if (!UpdateCurrentAILaneSegment(&key, &flag, &out, mode != 0, &idx, (CWorldPos *)(idx && flag && key ? &r->Position() : &r->Position())))
            r->progress.framesOffRoad++;
        if (key) {
            r->progress.roadSegment = (CRoadSeg *)key;
            r->progress.roadNode = idx;
            r->progress.roadLane = flag;
            r->progress.sliceFrac = out;
            CRoadSeg *seg = (CRoadSeg *)key;
            r->progress.inOncoming = (seg->m_track->m_nodes[idx].m_flags & 7) == 1 || (seg->m_track->m_nodes[idx].m_flags & 7) == 3;
            r->progress.slice = *(const short *)&seg->m_track->m_nodes[idx];
            seg->GetRoadDirection(idx, &r->progress.RoadDirection());
            VmNormaliseOutOfLine(r->progress.RoadDirection());
        } else {
            CPlayerCar *car = (CPlayerCar *)g_slotCars[r->progress.slot].car;
            if (r->progress.kind != 2) {
                if (r->progress.crashing) {
                    StopRaceCarCrashing(car->m_racerIndex, (CCrashRecords *)g_crashActionDirector);
                } else {
                    bool b = true;          // must stay an `if`, not `!= 0`
                    if (!r->progress.controlsOn)
                        b = false;
                    StopCrashing();
                    ((CVehicle *)car)->ResetOnTrack(b, 0);
                }
                CVec4 keep;
                keep.v = r->At().v;
                r->progress.RoadDirection().v = keep.v;
                r->progress.stoppedCrashing = true;
            }
        }
        if (r->progress.finishReason != FINISH_NONE && g_raceState.pointToPoint && r->progress.slice >= g_raceState.numSplits - 16 && r->progress.active) {
            r->progress.active = false;
            OnSetActive(false);
        }
        UpdateRacerGaps(r);
        r->progress.lightFlags = false;
        if (r->progress.crashing && r->progress.kind == 0)
            g_game.input.SetLargeHold((char)r->progress.playerIndex, 0.0f, 0xFFFF);
        if (!r->progress.active)
            r->progress.visible = false;
        UpdateSpeedSpread(r);
        r->progress.stoppedCrashing = false;
        r->progress.atReplayPlace = false;
    } else {
        r->progress.inOncoming = false;
        r->progress.slice = -1;
    }
}

// How long (Dur, seconds), how far (Amp, degrees) and how fast (Spin, degrees a second) UpdateWobble shakes the car: the first
// five after a slam taken, the rest after a shunt given (.data 0x3F7368-0x3F7384). Must not be const.
static float kShakeDur = 1.25f;         // 0x3F7368
static float kShakeAmpA = 7.5f;         // 0x3F736C
static float kShakeAmpB = 15.0f;        // 0x3F7370
static float kShakeAmpC = 7.5f;         // 0x3F7374
static float kShakeSpinA = 720.0f;      // 0x3F7378
static float kShakeDurB = 0.75f;        // 0x3F737C
static float kShakeAmpD = 10.0f;        // 0x3F7380
static float kShakeSpinB = 720.0f;      // 0x3F7384

// CRaceProgress::TimeSinceMarkA (0x198190) and its siblings, written out: true while no more than `margin` seconds have passed
// since `mark` (negative = never). Like those members it must go through the
// `racer` pointer at every use.
static __forceinline bool ShakeMarkWithin(CRaceProgress *q, float CRaceProgress::*mark, float margin)
{
    if (0.0f > q->racer->progress.*mark)
        return false;
    if (q->racer->progress.time > q->racer->progress.*mark + margin)
        return false;
    return true;
}

// Shakes the drawn car after a slam, dying away; the car itself does not move. A car slammed from the side swings about the
// vertical at its front end (replayMatrix, by less for the player's own car) and rolls; one that has shunted another
// nods. For the roll and the nod the angle w, up to 7.5 and 10, goes into Sin and Cos as radians, and DrawModel sets
// both back to none before it draws, so only the swing is seen.
// FUNCTION: 0x0018da00
void UpdateWobble(CRacer *r)
{
    CMatrix rot;
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    CVec4 pivot;
    pivot.x = 0.0f;
    pivot.y = 0.0f;
    pivot.z = 0.0f;
    float t, w;
    if (!r->progress.slamsTaken.flag) {
        if (ShakeMarkWithin(&r->progress, &CRaceProgress::slammedTime, kShakeDur)) {
            pivot.z = r->Definition().model->anchorA.z;
            r->progress.ReplayMatrix().row[0] = r->Matrix().row[0];
            CMatrix *place = &r->progress.ReplayMatrix();
            place->row[1] = r->Matrix().row[1];
            place->row[2] = r->Matrix().row[2];
            place->row[3] = r->Matrix().row[3];
            t = r->progress.time - r->progress.slammedTime;
            float fade = 1.0f - t / kShakeDur;
            if (r->progress.kind == 0)
                rot = CMatrix::Rotation(up, Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpA * fade);
            else
                rot = CMatrix::Rotation(up, Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpB * fade);
            r->progress.ReplayMatrix().row[3] -= pivot;
            const CMatrix &swung = rot * *place;
            *place = swung;
            r->progress.ReplayMatrix().row[3] += pivot;
            w = Sin(kShakeSpinA * t * DEG_TO_RAD) * kShakeAmpC * fade;
            r->Definition().rollSin = Sin(w);
            r->Definition().rollCos = Cos(w);
            r->progress.atReplayPlace = true;
        }
    }
    if (r->progress.slamsTaken.flag != 1)
        return;
    if (!ShakeMarkWithin(&r->progress, &CRaceProgress::slamTime, kShakeDurB))
        return;
    t = r->progress.time - r->progress.slamTime;
    w = (1.0f - t / kShakeDurB) * Sin(kShakeSpinB * t * DEG_TO_RAD) * kShakeAmpD;
    r->Definition().pitchSin = Sin(w);
    r->Definition().pitchCos = Cos(w);
}

// FUNCTION: 0x0018dd20
// Unloads the model: cancels a load that still runs, stops the engine voice, frees the model's memory and resets the
// damage. The base class's own slot 2 (vehicle/modelbase.h).
void CB3RaceCar::Release()
{
    {
        CRacer *r = RacerOf(this);
        if (!r->progress.loaded) {
            g_loadQueue.Cancel(r->progress.loadId);
            r->progress.loadId = 0;
        }
        if (r->progress.voice) {
            r->progress.voice->Stop();
            if (r->progress.voice)
                ((CVehicleAudioAI *)r->progress.voice)->m_inUse = false;
            r->progress.voice = 0;
        }
        {
            int slot = r->progress.slot;
            if (g_memoryManager.mode == 0)
                g_memoryManager.m_menuCarModels[slot].busy = 2;
            else if (g_memoryManager.mode == 2)
                g_memoryManager.m_crashCarModels[slot].busy = 2;
            else
                g_memoryManager.m_raceCarModels[slot].busy = 2;
        }
        if (r->Definition().model) {
            ((CPartEffects *)&r->Damage().fx)->Reset((CCarDef *)r->matrix, (CCarDamage *)r->damage);
            r->Definition().model = 0;
        }
        if (g_raceState.trackIdHi | g_raceState.trackIdLo) {     // a track is loaded; trackIdHi must stay first
            r->progress.startGate = 0;
            r->progress.lapGate = 0;
            {
                CRacer *tmp5 = r;
                CRacer *tmp2 = tmp5;
                tmp2->progress.numGates = 0;
            }
            r->progress.gates = 0;
        }
        r->progress.loadStep = 0x18;
    }
}

extern char g_blurSlotTable[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_blurSlotTable, 0, SModelDrawState *)  // 0x004D6C90
extern CB3EffectsManager g_effectsManager;                          // 0x005A9A00
// 0x303D0 (radialblur.cpp)
void __stdcall DrawModelAtLod(SModelDrawState *state, CMatrix *placement, void *block, int lod);
// DrawModel must call the effects manager through this wrapper, or 0x187C70 further down changes.
static __forceinline void DrawModelCarEffects(CRacer *racer)
{
    g_effectsManager.UpdateRaceCarEffects(racer);
}

// FUNCTION: 0x0018de00
// Draws the model at the level of detail its distance to the view allows (3 = the finest, for the nearest cars), then
// the car's effects.
void DrawModel(CRacer *r)
{
    if (!r->progress.visible)
        return;
    if (!g_graphicsManager.m_carsDrawOn)
        return;
    CViewCamera *view = g_graphicsManager.m_currentView;
    CVec4 d;
    d.v = _mm_sub_ps(r->Matrix().row[3].v, view->m_target->m_placement.pos.v);
    float distSq = LengthSq(d);
    float t0 = g_graphicsManager.m_carLodDistances[2] * ((SRenderView *)view)->lodScale;
    int lod;
    if (distSq > t0 * t0) {
        lod = 0;
    } else {
        float t1 = g_graphicsManager.m_carLodDistances[1] * ((SRenderView *)view)->lodScale;
        if (distSq > t1 * t1) {
            lod = 1;
        } else {
            float t2 = g_graphicsManager.m_carLodDistances[0] * ((SRenderView *)view)->lodScale;
            lod = distSq > t2 * t2 ? 2 : 3;
        }
    }
    r->Definition().pitchSin = 0.0f;
    r->Definition().pitchCos = 1.0f;
    r->Definition().rollSin = 0.0f;
    r->Definition().rollCos = 1.0f;
    CMatrix saved;
    if (r->progress.atReplayPlace) {
        saved = r->Matrix();
        r->Matrix() = r->progress.ReplayMatrix();
    }
    bool prevBlur;
    if (r->progress.keepBlur) {
        prevBlur = g_modelBlurState.m_blur;
        g_modelBlurState.m_blur = true;
    }
    DrawModelAtLod(&g_modelBlurState, &r->Matrix(), r->damage, lod);
    if (r->progress.keepBlur)
        g_modelBlurState.m_blur = prevBlur;
    if (!r->progress.crashing)
        DrawModelCarEffects(r);
    if (r->progress.atReplayPlace)
        r->Matrix() = saved;
}

// FUNCTION: 0x0018dfd0 ?GetPosition@CB3RaceCar@@
// The position (+0x40), returned through the hidden result pointer.
CVec4 CB3RaceCar::GetPosition()
{
    return RacerOf(this)->Position();
}

// FUNCTION: 0x0018e000 ?GetSlice@CB3RaceCar@@
// Returns the int at +0x18D0.
int CB3RaceCar::GetSlice()
{
    return RacerOf(this)->progress.slice;
}

// FUNCTION: 0x0018e010
void CB3RaceCar::StartCrashing(int a)
{
    CRacer *r = RacerOf(this);
    r->progress.atReplayPlace = false;
    r->Definition().rollSin = 0.0f;
    r->Definition().rollCos = 1.0f;
    r->Definition().pitchSin = 0.0f;
    r->Definition().pitchCos = 1.0f;
    r->progress.crashing = true;
}

// FUNCTION: 0x0018e040 ?StopCrashing@CB3NetworkCar@@
void CB3NetworkCar::StopCrashing()
{
    CRacer *r = RacerOf(this);
    r->progress.crashing = false;
    r->progress.stoppedCrashing = true;
}

// FUNCTION: 0x0018e050
// The race is over for this racer, for `reason` (EFinishReason): tells the game mode, remembers where it was on the track, and
// keeps a copy of its score; one that crossed the line gets the next rank.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);     // ONLY-MATCHING: keeps the parameter on the stack
    g_session->mode->OnRaceCarFinished(this, reason);
    progress.retiredSlice = progress.slice;
    progress.retiredSection = ((CCarEntity *)g_slotCars[progress.slot].car)->m_streamSection;
    progress.SetFinished(reason);    // 0x1986A0, score.cpp
    if (!g_snapshotReplaying) {
        *(CProgressCopy *)&progress.finalScore = *(CProgressCopy *)&progress;
        if (reason == 1) {
            int *counter = &g_raceState.numFinished;
            ++*counter;
            progress.finalScore.rank = (short)*counter;
        }
    }
}

// How far the race position of `racer` is along the track: the split position, plus whole laps for a circuit
// (the inlined CRaceProgress::LapDistance, 0x194380).
static __forceinline float RacerDistance(CRacer *racer)
{
    CRaceProgress *p = &racer->progress;
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = sp[p->split - 1].distance;
    float seg = sp[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
}

// FUNCTION: 0x0018e0e0
// Stores how far along the track every other racer is ahead of `me`. A racer that is behind also earns more boost: the bonus
// of its boost bar is 0.005 for each metre behind the leading network player, or behind an AI racer that is itself in last
// place; at most 8.
void __stdcall UpdateRacerGaps(CRacer *me)
{
    float best = 0.0f;
    int last = g_raceState.numRacers - 1;
    for (long i = 0; i < g_raceState.numRacers; i++) {
        if (i == me->progress.slot)
            continue;
        CRacer *other = g_raceState.racers[i];
        // Our own distance must be written out here; it is the same sum as RacerDistance.
        float mine;
        if (g_raceState.numSplits == 0) {
            mine = 0.0f;
        } else {
            CRaceProgress *p = &me->progress;
            CSplit *sp = g_raceState.splits;
            float start = 0.0f;
            if (p->split)
                start = sp[p->split - 1].distance;
            float seg = sp[p->split].distance - start;
            float d;
            if (g_raceState.pointToPoint)
                d = p->splitFrac * seg + start;
            else
                d = RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
            mine = d;
        }
        float gap = RacerDistance(other) - mine;
        me->progress.gaps[i] = gap;
        if (other->progress.kind == 2) {
            if (gap > 0.0f) {
                float v = gap * 0.005f;
                if (v > best)
                    best = v;
            }
        }
        if (other->progress.rank == last) {
            if (other->progress.kind == 1) {
                float v = 0.005f * gap;
                if (v > best)
                    best = v;
            }
        }
    }
    if (best > 8.0f)
        me->progress.boostBar.m_bonus = 8.0f;
    else
        me->progress.boostBar.m_bonus = best;
}

// FUNCTION: 0x0018e2a0
// Whether no other racer is at this place of the road (segment `id`, node `stamp`).
bool __stdcall IsRoadPlaceFree(CRacer *self, int id, short stamp)
{
    bool free = true;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (i == self->progress.slot)
            continue;
        CRacer *r = g_raceState.racers[i];
        if ((int)r->progress.roadSegment == id && (short)r->progress.roadNode == stamp) {
            free = false;
            break;
        }
    }
    return free;
}

// FUNCTION: 0x0018e2f0 ?FindFreeRoadNode@CRoadSeg@@QAE_NHPAUCRacer@@_NPAPAU1@PAG@Z
// Goes from lane to lane across the road, starting beside `node`, to the first where a car may be put back (by the node's
// flags) and no other racer is. False if there is none.
// In the loop every node is read through Node(n); no local for the node array. Must stay `inline`;
// probably it was written in the class in a header.
inline bool CRoadSeg::FindFreeRoadNode(int node, CRacer *self, bool flag, CRoadSeg **outSeg,
                                unsigned short *outNode)
{
    CONV_STACK(flag);
    int dir = !flag;
    CRoadNode *nodes = m_track->m_nodes;
    unsigned char next = nodes[node].m_seg[dir];
    unsigned short nextNode = nodes[node].m_next[dir];
    bool found = false;
    CRoadSeg *s;
    while (next != 0xFF) {
        int k = next;
        s = &g_roadSegs[k];
        unsigned short n = nextNode;
        unsigned char f = s->Node(n)->m_flags;
        int kind = f & 7;
        if (kind != 7 && kind != 5 && (f & 0xC0) && IsRoadPlaceFree(self, (int)s, n)) {
            found = true;
            break;
        }
        next = s->Node(n)->m_seg[dir];
        nextNode = s->Node(n)->m_next[dir];
    }
    if (found) {
        *outSeg = s;
        *outNode = nextNode;
    }
    return found;
}

struct SRoadPtPair2 { unsigned short m_a, m_b; };

// The look-at basis of a direction with the world's up vector. Must be a helper.
static __forceinline CMatrix UprightBasis(const CVec4 &dir)
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    return LookBasis(dir, up);
}

// FUNCTION: 0x0018e3e0
// Puts the car at the racer's place on the road (segment, node, progress), facing along it. The node's flags say where across the
// lane: at a fifth, four fifths or the middle.
void __stdcall RepositionCarInLane(CB3PlayerCar *self)
{
    CRacer *r = RacerOf(self);
    float t;
    switch (r->progress.roadSegment->m_track->m_nodes[r->progress.roadNode].m_flags >> 6) {
    case 1:
        t = 0.2f;
        break;
    case 2:
        t = 0.8f;
        break;
    default:
        t = 0.5f;
        break;
    }
    // The road edge points of the node and the next one. The two tables must be macros, not locals.
#define PAIRS ((const SRoadPtPair2 *)r->progress.roadSegment->m_track->m_points)
#define ROADPT(i) (((const CVec4 *)g_trackDataTables[4])[i])
    unsigned short a0 = PAIRS[r->progress.roadNode].m_a, b0 = PAIRS[r->progress.roadNode].m_b;
    unsigned short a1 = PAIRS[r->progress.roadNode + 1].m_a, b1 = PAIRS[r->progress.roadNode + 1].m_b;
    float progress = r->progress.sliceFrac;
    // Keep these four names: they set the order on the stack.
    CVec4 fromA, fromB, toA, toB;
    fromA.v = ROADPT(a0).v;
    fromB.v = ROADPT(b0).v;
    toA.v = ROADPT(a1).v;
    toB.v = ROADPT(b1).v;
#undef ROADPT
#undef PAIRS
    CVec4 a = Lerp(toA, toB, t);
    CVec4 b = Lerp(fromA, fromB, t);
    // Only the forward row of `road` is used, but it must be a whole CMatrix.
    CMatrix road;
    r->progress.roadSegment->GetRoadDirection(r->progress.roadNode, &road.row[2]);
    road.row[2].Normalise();
    r->progress.RoadDirection() = road.row[2];
    CMatrix mat = UprightBasis(road.row[2]);
    mat.row[3] = Lerp(a, b, progress);
    CB3CollidingBody *car = (CB3CollidingBody *)g_slotCars[r->progress.slot].car;
    *((CPlayerCar *)car)->m_matrix = mat;
    // Must be copied row by row through a pointer, as in CEntityTable::InitRacerSlot.
    CMatrix *look = &car->m_invMatrix;
    look->row[0] = mat.row[0];
    look->row[1] = mat.row[1];
    look->row[2] = mat.row[2];
    look->row[3] = mat.row[3];
    NormaliseLook(look);
}

// FUNCTION: 0x0018e6b0
void CB3NetworkCar::OnSetActive(bool restart)
{
    CPlayerCar *car = (CPlayerCar *)g_slotCars[m_slot].car;
    if (restart) {
        m_driveStage = 1;
        StopImmediately(car);
        return;
    }
    car->m_collisionOff |= 0x18;
    ClearContactState(0, car);
    m_driveStage = 3;
    StopImmediately(car);
}

// FUNCTION: 0x0018e710
// Was meant to keep the last four speeds and the difference between the highest and the lowest. But it takes the length of
// the car's position, not of its velocity, so the spread is only roughly how far the car moved in four frames.
void UpdateSpeedSpread(CRacer *r)
{
    r->progress.speedSamples[r->progress.speedSample] = r->Position().Length();
    r->progress.speedSample = (r->progress.speedSample + 1) % 4;
    float hi = r->progress.speedSamples[0];
    float lo = hi;
    for (int i = 1; i < 4; i++) {
        if (lo > r->progress.speedSamples[i])
            lo = r->progress.speedSamples[i];
        else if (r->progress.speedSamples[i] > hi)
            hi = r->progress.speedSamples[i];
    }
    r->progress.speedSpread = hi - lo;
}
