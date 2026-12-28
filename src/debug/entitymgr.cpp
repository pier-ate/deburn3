// CB3World, the object at 0x0060EA00, second part (b3world.cpp has the first): drawing one view of the world (the track,
// its scenery, the crash props, the water, the cars) and the coloured walls beside the road. Most of the object's layout
// is not known yet; members are reached through Field<T>(this, offset).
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <string.h>
#include <stddef.h>
#include <xtl.h>
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"
#include "debug/entitymgr.h"
#include "debug/entitymgr_types.h"
#include <new>
#include "app/racetask.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "vehicle/netsnapshot.h"
#include "race/flowrecord.h"
#include "world/environment.h"
#include "render/lightvolume.h"
#include "cg1/intersection.h"
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "app/feloadtask.h"
#include "gamemodes/modec.h"
#include "game/eventrequest.h"
#include "frontend/feview.h"
#include "net/netsession_min.h"         // g_netSession
#include "gamemodes/memorytable.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krDebugWallRaise   = 20.0f;
const float krDebugWallLow     = -5.0f;
const float krDebugWallHeight  = 2020.0f;
const float krDebugWallValue30 = -30.0f;
const float krDebugWallValue20 = 20.0f;
const float krDebugWallLongest = 15.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants520(float r) { return r * krDebugWallLow + r * krDebugWallValue30 + r * krDebugWallValue20; }

template <class T>
static __forceinline T &Field(void *base, int offset)
{
    return *(T *)((char *)base + offset);
}

// Offsets inside the entity manager (0x60EA00).
enum
{
    kMgrName        = 0x1984,       // wchar_t[16]
    kMgrNumRacers   = 0x12B7C0,
    kMgrRacers      = 0x12B7D0,     // CRacer[], stride 0x27E0
    kMgrNumViews    = 0x12B79C,
    kMgrViews       = 0x12B7A8,     // pointers to per-view records (+0x18F8 = begin-frame flag)
};

// Called from the functions below.
void __stdcall RenderWorldView(CB3World *mgr, int flag);   // 0x1AE340 (mgr on the stack, ret 4, flag=EBX)
void Render_Begin();                                            // 0x38D10
void ResetBlurPassStates();                                     // 0x39140 (src/render/trackmesh.cpp; tail-called)
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 (g_flowRecords[2])
// The object at g_session+0x1B8 (an interface; only slot 41 is used).
struct ISessionObj
{
    virtual void S00();
    virtual void S01();
    virtual void S02();
    virtual void S03();
    virtual void S04();
    virtual void S05();
    virtual void S06();
    virtual void S07();
    virtual void S08();
    virtual void S09();
    virtual void S10();
    virtual void S11();
    virtual void S12();
    virtual void S13();
    virtual void S14();
    virtual void S15();
    virtual void S16();
    virtual void S17();
    virtual void S18();
    virtual void S19();
    virtual void S20();
    virtual void S21();
    virtual void S22();
    virtual void S23();
    virtual void S24();
    virtual void S25();
    virtual void S26();
    virtual void S27();
    virtual void S28();
    virtual void S29();
    virtual void S30();
    virtual void S31();
    virtual void S32();
    virtual void S33();
    virtual void S34();
    virtual void S35();
    virtual void S36();
    virtual void S37();
    virtual void S38();
    virtual void S39();
    virtual void S40();
    virtual char IsCrashIntroPlaying();
};

#include "render/water.h"
#include "gamemodes/gamemode.h"
#include <math.h>

#include "core/maths.h"

#include <stdlib.h>
#include "race/playerflow.h"
#include "render/radialblur.h"
#include "physics/cardamage.h"          // SCarDefinition
#include "vehicle/vehiclesim.h"

#include "game/locks.h"
#include "world/trafficnet.h"
#include "world/worldenv.h"
#include "ai/aiavoidance.h"
#include "vehicle/vehiclemodel.h"
#include "physics/corona.h"
#include "render/flare.h"
#include "hud/hudwidget.h"
#include <math.h>
#include "audio/audiogame.h"
#include "vehicle/raceresults.h"
#include "world/trackbloom.h"
#include "cg1/unicode.h"
#define g_worldAudioMgr IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#include "core/textbank.h"                                      // g_textBank 0x004D532C

#include "world/worldenv.h"
#include "hud/hudwidget.h"
#include "audio/audiogame.h"
#include "world/trackbloom.h"
#define g_worldAudioMgr IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#define g_worldCameraManagers IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
#include "vehicle/surfaces.h"
#include "camera/cameratuning.h"

#include "world/texanim.h"
#include "physics/corona.h"

#include "render/water.h"
#include "fx/racertags.h"
#include "vehicle/vehiclemodelset.h"
#include "app/appstate.h"
#include "cg1/twod.h"
#include <math.h>
#include "render/water.h"                                                           // RenderEnvCube 0x0003FA20, RenderLobbyCube 0x0003FEE0
#include "world/trafficnet.h"                                      // RenderTraffic 0x001A4710 (src/world/trafficmodels.cpp)

#include "score/scoreshadow.h"
#include "core/vec2.h"

// The embedded objects the constructor 0x1A9930 sets up (placeholders: only their vtables are known;
// the classes are CB3CrashScore, CB3PlayerCar, CB3AICar and CB3NetworkCar).

// ---- the scenery's box models (light volumes) and the debug triangles (names are ours) ----
extern D3DSurface *g_effectTarget;              // 0x004A1D04 (render/skydome.cpp)

extern CB3EffectsManager g_effectsManager;                                  // 0x005A9A00
extern D3DVertexBuffer *g_effectVB;                     // 0x004A1CF8
extern int   g_skyDomeUpperIndexData;                           // 0x004A1CFC
extern int   g_skyDomeLowerIndexData;                          // 0x004A1D00
extern char  g_45BC18[];                                // 0x0045BC18 (placeholder)
extern char  g_45C698[];                                // 0x0045C698 (placeholder)
extern int   g_45D120;                                  // 0x0045D120 (placeholder)
extern int   g_45D124;                                  // 0x0045D124 (placeholder)
#define g_worldCameraManagers IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
extern D3DSurface *g_effectSavedTarget;                             // 0x004A1D08
extern char g_blurSlotTable[];                                      // 0x004D6C90
struct CModelDrawView;
void DrawModel(CModelDrawView *m);                                  // 0x18DE00 (vehiclemodel.cpp; m=ESI)
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);
void __stdcall RenderWorldRaceCars(CB3World *mgr, int player, int view);

// The coloured triangles of the debug drawing (in a car at +0x1590).
// Its wall table: 42 triangles (three corners and the normal, 64 bytes each) from +0xA80, their
// count and the road position (segment, node) the walls start from. Filled by
// BuildWalls for one local player's section of the track.
struct SWallTri
{
    CVec4 p0, p1, p2, n;
};
struct SDebugWallBuffer
{
    SWallTri       quad[42];            // +0x000 the near-player quads (GatherWalls, two triangles each)
    SWallTri       tri[42];             // +0xA80
    char           vertices[0x24C0 - 0x1500];   // +0x1500 the debug vertex buffer (SDebugTriBuffer::v)
    int            quadCount;           // +0x24C0 entries used in quad[]
    int            vertCount;           // +0x24C4 (SDebugTriBuffer::count)
    int            count;               // +0x24C8
    CRoadSeg      *seg;                 // +0x24CC
    unsigned short node;                // +0x24D0
    int            lastSplit;           // +0x24D4 the split the walls were last anchored at
    bool           fadeIn;              // +0x24D8 (the walls are drawn only while it is set)
    bool           nearPlayer;          // +0x24D9 the player is within 6 splits of the anchor

    void GatherWalls(int player);       // 0x1AB820 (this=ECX, ret 4)
    void BuildWalls(int player);        // 0x1AC430 (this=ESI, ret 4)
};

// FUNCTION: 0x001ab5f0
// Clears the two tables and the counters.
bool ClearDebugTriBuffer(void *buf)
{
    SDebugWallBuffer *b = (SDebugWallBuffer *)buf;
    b->quadCount = 0;
    b->vertCount = 0;
    b->count = 0;
    b->nearPlayer = false;
    b->fadeIn = false;
    b->lastSplit = -1;
    memset(b->quad, 0, sizeof(b->quad));
    memset(b->tri, 0, sizeof(b->tri));
    b->seg = 0;
    b->node = 0;
    return true;
}

// The debug triangle buffer (the 0x24DC-byte block cleared by ClearDebugTriBuffer): 126 vertices
// of 32 bytes from +0x1500 (position, colour at +0x18), the vertex count at +0x24C4.
struct SDebugVertex
{
    float x, y, z;
    char  pad0C[0x18 - 0x0C];
    CRGBA colour;
    char  pad1C[4];
};
struct SDebugTriBuffer
{
    char         pad0000[0x1500];
    SDebugVertex v[126];
    int          quadCount;
    int          count;                 // +0x24C4
};

// Spelled as a macro: the helper would stay out of line under inline_depth(0) below.
#define AddDebugVertex(buf, p, packed)                  \
    do {                                                \
        SDebugVertex *v = &(buf)->v[(buf)->count];      \
        v->x = (p)->x;                                  \
        v->y = (p)->y;                                  \
        v->z = (p)->z;                                  \
        (buf)->v[(buf)->count].colour = (packed);       \
        (buf)->count++;                                 \
    } while (0)

#pragma inline_depth(0)             // the game calls CRGBA::Set (0x11F10) out of line here
// FUNCTION: 0x001ab650
// Adds one coloured quad (two triangles p1 p2 p3 / p3 p2 p4) to the debug triangle buffer (this=EDI, first
// colour in ECX) if six vertices still fit.
void __stdcall AddDebugQuad(SDebugTriBuffer *buf, const CVec4 *colour0, const CVec4 *p1, const CVec4 *p2,
                                      const CVec4 *p3, const CVec4 *p4, const CVec4 *colour1,
                                      const CVec4 *colour2, const CVec4 *colour3)
{
    CRGBA c0, c1, c2, c3;
    c0.Set(*colour0);
    c1.Set(*colour1);
    c2.Set(*colour2);
    c3.Set(*colour3);
    if (buf->count + 6 > 126)
        return;
    AddDebugVertex(buf, p1, c0);
    AddDebugVertex(buf, p2, c1);
    AddDebugVertex(buf, p3, c2);
    AddDebugVertex(buf, p3, c2);
    AddDebugVertex(buf, p2, c1);
    AddDebugVertex(buf, p4, c3);
}
#pragma inline_depth()

typedef char CheckOff_WallCount[offsetof(SDebugWallBuffer, count) == 0x24C8 ? 1 : -1];
typedef char CheckOff_WallTri[offsetof(SDebugWallBuffer, tri) == 0xA80 ? 1 : -1];
typedef char CheckOff_WallQuadCount[offsetof(SDebugWallBuffer, quadCount) == 0x24C0 ? 1 : -1];
typedef char CheckOff_WallLast[offsetof(SDebugWallBuffer, lastSplit) == 0x24D4 && offsetof(SDebugWallBuffer, nearPlayer) == 0x24D9 ? 1 : -1];

// The racer record fields GatherWalls reads: the road position (segment, node, fraction) and the split.
struct SRacerRoadView
{
    char           pad0000[0x18C4];
    CRoadSeg      *seg;                 // +0x18C4
    unsigned short node;                // +0x18C8
    float          frac;                // +0x18CC fraction from the previous split to the next
    int            split;               // +0x18D0
    char           pad18D4[0x18FA - 0x18D4];
    bool           m_crashing;
};
typedef char CheckOff_RacerRoad[offsetof(SRacerRoadView, m_crashing) == 0x18FA ? 1 : -1];

// A CVec4 built from four stores (the wall colours are set up by the function, not by data).
struct SWallColour : CVec4
{
    __forceinline SWallColour(float a, float b, float c, float d) { x = a; y = b; z = c; w = d; }
};

// Section ranges that switch the walls on, keyed by the race's two header words (0x3F7660, two entries).
struct SWallSection
{
    CgsID key;                          // +0x00 compared with the id at g_raceState.f0c / f10
    int lo1, hi1, a1, b1;               // +0x08 section range, node offset, flip flag
    int lo2, hi2, a2, b2;               // +0x18
};
SWallSection g_wallSections[2] = {      // 0x003F7660
    { 0x50534190691D4000ui64, 0x1C, 0x27, 0x4B0, 0, 0x50, 0x5C, 0x2BB, 1 },
    { 0x5053419069445000ui64, 0x48, 0x55, 0x46A, 1, 0x7D, 0x88, 0x274, 0 },
};
// 18 functions that nothing calls: 16 empty ones and two that return 0. The linker folded each kind into one function (0x20CD0, 0x24B90), so
// neither their names nor their parameters are known. BuildWalls names 0x3F76B8 only as the end of its loop.
typedef void (*DebugHook)();
extern void NullFunction();
int HookReturnsZero() { return 0; }     // not static: the linker's /ORDER can name only public functions, and this copy can be the one it keeps
#define HOOK_ZERO ((DebugHook)HookReturnsZero)
DebugHook g_debugHooks[18] = {          // 0x003F76B0
    NullFunction, NullFunction, NullFunction, NullFunction, NullFunction, NullFunction, NullFunction, NullFunction, NullFunction,
    NullFunction, NullFunction, NullFunction, NullFunction, NullFunction, NullFunction, HOOK_ZERO, NullFunction, HOOK_ZERO,
};
#undef HOOK_ZERO
const char *g_nameCharacters = " -/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ01234567890_"; // 0x003F76F8 nothing reads it

// The game calls these small helpers out of line at some sites of the wall code and expands them at others.
#pragma inline_depth(0)
static __forceinline void WallRaise(CVec4 &p, float dy) { p.SetY(p.GetY() + dy); }
static __forceinline void WallDrop(CVec4 &p, float dy) { p.SetY(p.GetY() - dy); }
static __forceinline int WallClampCall(int x, int lo, int hi) { return Clamp(x, lo, hi); }
struct SNormaliseCall { static __forceinline void Do(CVec4 &v) { v.Normalise(); } };
struct SCrossCall { static __forceinline void Do(CVec4 &n, const CVec4 &a, const CVec4 &b) { n.v = Vec4Cross(a, b).v; } };
#pragma inline_depth()
static __forceinline int WallClamp(int x, int lo, int hi) { return Min(Max(x, lo), hi); }
struct SNormaliseInline { static __forceinline void Do(CVec4 &v) { v.Normalise(); } };
struct SCrossInline { static __forceinline void Do(CVec4 &n, const CVec4 &a, const CVec4 &b) { n.v = Vec4Cross(a, b).v; } };

// The two triangles of one wall quad (q0, q1 the lower corners, q2, q3 above them), wound the other way when `flip`
// is set. Every statement goes through tri[count] again; the first corner and the last count++ stand in both arms.
template <class N>
static __forceinline void AddWallQuad(N, SDebugWallBuffer *w, const CVec4 &q0, const CVec4 &q1, const CVec4 &q2,
                                      const CVec4 &q3, int flip)
{
    if (flip == 0) {
        w->tri[w->count].p0.v = q0.v;
        w->tri[w->count].p1.v = q1.v;
        w->tri[w->count].p2.v = q2.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(q2, q0), Vec4Sub(q1, q0));
        N::Do(w->tri[w->count].n);
        w->count++;
        w->tri[w->count].p0.v = q2.v;
        w->tri[w->count].p1.v = q1.v;
        w->tri[w->count].p2.v = q3.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(q3, q2), Vec4Sub(q1, q2));
        N::Do(w->tri[w->count].n);
        w->count++;
    } else {
        w->tri[w->count].p0.v = q0.v;
        w->tri[w->count].p1.v = q2.v;
        w->tri[w->count].p2.v = q1.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(q1, q0), Vec4Sub(q2, q0));
        N::Do(w->tri[w->count].n);
        w->count++;
        w->tri[w->count].p0.v = q1.v;
        w->tri[w->count].p1.v = q2.v;
        w->tri[w->count].p2.v = q3.v;
        CVec4 a = Vec4Sub(q1, q2), b = Vec4Sub(q3, q2);
        w->tri[w->count].n = Vec4Cross(a, b);
        N::Do(w->tri[w->count].n);
        w->count++;
    }
}

// The wall quad over road node `nd` of segment `rs`: its two road points dropped 30, and the same two raised 2020.
template <class N>
static __forceinline void AddWallAt(N how, SDebugWallBuffer *w, const CRoadSeg *rs, unsigned short nd, int flip,
                                    CVec4 &q0, CVec4 &q1, CVec4 &q2, CVec4 &q3)
{
    const unsigned short *pr = (const unsigned short *)rs->m_track->m_points + nd * 2;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    q0.v = pts[pr[0]].v;
    q1.v = pts[pr[1]].v;
    q2.v = q0.v;
    q3.v = q1.v;
    WallDrop(q0, 30.0f);
    WallDrop(q1, 30.0f);
    WallRaise(q2, krDebugWallHeight);
    WallRaise(q3, krDebugWallHeight);
    AddWallQuad(how, w, q0, q1, q2, q3, flip);
}

// The section of the ready B block in `lane`, or -1.
static __forceinline int ReadySection(CWorldStream *ws, int lane)
{
    if (lane >= 0) {
        SStreamBlock *blk = ws->ReadyB(lane);
        if (blk)
            return blk->section;
    }
    return -1;
}

static __forceinline float ClampFi(float x, float lo, float hi) { return ClampF(x, lo, hi); }   // inlined by the game

// One near-wall triangle: a, b, c, then the normal (c - a) x (b - a). The first quad calls Vec4Cross, the loop's
// expand it (C).
template <class C>
static __forceinline void AddNearTri(C, SDebugWallBuffer *w, const CVec4 &a, const CVec4 &b, const CVec4 &c, CVec4 &da)
{   // da: the caller's work vector (one stack slot with the ribbon direction, as in the game)
    w->quad[w->quadCount].p0.v = a.v;
    w->quad[w->quadCount].p1.v = b.v;
    w->quad[w->quadCount].p2.v = c.v;
    da = Vec4Sub(b, a);
    CVec4 db = Vec4Sub(c, a);
    C::Do(w->quad[w->quadCount].n, db, da);
    SNormaliseCall::Do(w->quad[w->quadCount].n);
    w->quadCount++;
}

// One quad of the walls ahead of the player (node `nd` of segment `rs`): the node's two road points dropped 5 and
// raised 20; if the player is near, two wall triangles; then one coloured debug quad, faded outwards (along the
// edge, at most 15 long) on whichever sides continue the road. a, b: the node's two road points (the caller has
// tested that they differ); d, e1, e2: the caller's work vectors (one set for both quads).
// The node index must be an int.
template <class C>
static __forceinline void GatherQuad(C how, SDebugWallBuffer *w, const CRoadSeg *rs, int nd, unsigned short a, unsigned short b, const CVec4 &wall,
                                     const CVec4 &fade, CVec4 &q0, CVec4 &q1, CVec4 &q2, CVec4 &q3, CVec4 &d, CVec4 &e1, CVec4 &e2)
{
    q0.v = ((const CVec4 *)g_pickupState[4])[a].v;
    q1.v = ((const CVec4 *)g_pickupState[4])[b].v;
    q2.v = q0.v;
    q3.v = q1.v;
    q0.y -= 5.0f;
    q1.y -= 5.0f;
    q2.y += krDebugWallRaise;
    q3.y += krDebugWallRaise;
    if (w->nearPlayer) {
        AddNearTri(how, w, q0, q1, q2, d);
        AddNearTri(how, w, q2, q1, q3, d);
    }
    if ((rs->m_track->m_nodes[nd].m_flags & 7) == 5) {  // must stay in front of `gn`
        const CRoadNode *gn = &rs->m_track->m_nodes[nd];
        bool hasA = false, hasB = false;
        if (gn->m_seg[0] != 0xFF)
            hasA = true;
        if (gn->m_seg[1] != 0xFF)
            hasB = true;
        if (hasA) {
            if (hasB) {
                d.v = _mm_sub_ps(q1.v, q0.v);
                d.y = 0.0f;
                if (30.0f > d.NormaliseLength()) {
                    AddDebugQuad((SDebugTriBuffer *)w, &wall, &q0, &q1, &q2, &q3, &wall, &wall, &wall);
                    return;
                }
            }
            d.v = _mm_sub_ps(q1.v, q0.v);
            d.y = 0.0f;
            float len = d.NormaliseLength();
            len = len > krDebugWallLongest ? 15.0f : len;
            e1 = Vec4Add(q0, d * len);
            e2 = Vec4Add(q2, d * len);
            AddDebugQuad((SDebugTriBuffer *)w, &wall, &q0, &e1, &q2, &e2, &fade, &wall, &fade);
        }
        if (hasB) {
            d.v = _mm_sub_ps(q0.v, q1.v);
            d.y = 0.0f;
            float len = d.NormaliseLength();
            len = len > krDebugWallLongest ? 15.0f : len;
            e1 = Vec4Add(q1, d * len);
            e2 = Vec4Add(q3, d * len);
            AddDebugQuad((SDebugTriBuffer *)w, &fade, &e1, &q1, &e2, &q3, &wall, &fade, &wall);
        }
    } else {
        AddDebugQuad((SDebugTriBuffer *)w, &wall, &q0, &q1, &q2, &q3, &wall, &wall, &wall);
    }
}

// The node after node `nd` of segment `rs` along the second link chain: its segment (0xFF: none) and index.
static __forceinline void NextWallNode(const CRoadSeg *rs, int nd, unsigned short &seg, unsigned short &next)
{
    seg = rs->m_track->m_nodes[nd].m_seg[1];
    next = rs->m_track->m_nodes[nd].m_next[1];
}

// Splits from `idx` to `c`, the shorter way round the circuit. The differences must stay written
// out at the returns, not in a local.
static __forceinline int SplitsAhead(int c, int idx)
{
    if (c >= idx) {
        if (c - idx < g_raceState.numSplits / 2)
            return c - idx;
        return g_raceState.numSplits - c + idx;
    }
    if (idx - c > g_raceState.numSplits / 2)
        return c - idx + g_raceState.numSplits;
    return idx - c;
}

// FUNCTION: 0x001ab820 ?GatherWalls@SDebugWallBuffer@@QAEXH@Z
// Per frame for local player `player` (car+0x1590, from PlayerCar update 0x117870): anchors the wall window at
// the player's road position (re-anchoring when the split changed by a sensible step), sets the fade of the
// wall colour from the distance (in track length) to the anchor, then walks the road graph from 15 nodes before
// the end of the first link chain and emits the near wall triangles and the debug quads along the second link
// chain, and finally builds the wall triangles (BuildWalls).
void SDebugWallBuffer::GatherWalls(int player)
{
    CONV_STACK(player);
    CONV_DECLARED(SDebugWallBuffer::GatherWalls);   // must stay: its caller 0x117870 depends on it
    SWallColour fade(krHalfFrame, 0.0f, 0.0f, 0.0f);
    static SWallColour wallColour(0.5f, 0.0f, 0.0f, 1.0f);    // 0x754B30 (guard 0x754B40)
    struct { CVec4 p0, p1, p2, p3; } q;
    CVec4 d, e1, e2;
    quadCount = 0;
    vertCount = 0;
    SRacerRoadView *rec = (SRacerRoadView *)((char *)&g_raceState.racerPool[0] + player * 0x27E0);
    CRoadSeg *rseg = rec->seg;
    if (rseg == 0)
        return;
    if (g_raceState.numSplits <= 0)
        return;
    int cur = rec->split;
    int prev = lastSplit;
#define WALL_ANCHOR() do { seg = rseg; node = rec->node; lastSplit = rec->split; } while (0)
    if (cur != prev) {
        if (prev < 0) {
            WALL_ANCHOR();
        } else if (g_raceState.pointToPoint) {
            if (cur > prev)
                WALL_ANCHOR();
        } else if (cur > prev) {
            if (cur - prev < g_raceState.numSplits / 2)
                WALL_ANCHOR();
        } else {
            if (prev - cur > g_raceState.numSplits / 2)
                WALL_ANCHOR();
        }
    }
#undef WALL_ANCHOR
    int idx = (lastSplit + g_raceState.numSplits - 10) % g_raceState.numSplits;
    float anchor = idx == 0 ? 0.0f : g_raceState.splits[idx - 1].distance;
    int sp;
    if (g_raceState.pointToPoint) {
        sp = rec->split - idx;
    } else {
        sp = SplitsAhead(rec->split, idx);
    }
    if (sp < 6)
        nearPlayer = true;
    else
        nearPlayer = false;
    int s2 = rec->split;
    float lo = s2 == 0 ? 0.0f : g_raceState.splits[s2 - 1].distance;
    float hi = g_raceState.splits[s2].distance;
    float total = g_raceState.splits[g_raceState.numSplits - 1].distance;
    float pos = (hi - lo) * rec->frac + lo;
    float dist;
    if (g_raceState.pointToPoint) {
        if (s2 >= idx)
            goto behind;
    } else {
        int half = g_raceState.numSplits / 2;
        if (s2 >= idx) {
            if (s2 - idx >= half)
                goto ahead;
            goto behind;
        } else if (idx - s2 > half) {
            goto behind;
        }
    }
ahead:
    if (anchor >= pos)              // the anchor lies ahead of the player
        dist = anchor - pos;
    else
        dist = total + anchor - pos;
    goto measured;
behind:
    if (pos >= anchor)
        dist = pos - anchor;
    else
        dist = pos + total - anchor;
measured:
    if (dist > 20.0f) {
        wallColour.w = 0.0f;
        fadeIn = false;
    } else {
        wallColour.w = ClampFi((20.0f - dist) * 0.05f, 0.0f, 0.2f);
        fadeIn = rec->m_crashing == 0;
    }
    // Walk to the end of the first link chain, then back 15 nodes.
    CRoadSeg *rs = seg;
    unsigned short nd = node;
    CRoadNode *rn = &rs->m_track->m_nodes[nd];
    unsigned short s = rn->m_seg[0];
    unsigned short n = rn->m_next[0];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        rn = &rs->m_track->m_nodes[nd];
        s = rn->m_seg[0];
        n = rn->m_next[0];
    }
    int x = nd - 15;
    if (rs->m_track->m_loops) {
        x += rs->m_track->m_count;
        x %= rs->m_track->m_count;
    } else {
        unsigned short count = rs->m_track->m_count;    // 16 bits: the game takes a fresh register for it (0x1ABB9B)
        x = WallClampCall(x, 0, count - 1);
    }
    // The second walk must have an int index of its own, and the test for a node without width must be written out here
    // and again in the loop, both of whose arms look the next node up (0x1AC006, 0x1AC3F7).
    int at = (unsigned short)x;
    const unsigned short *pr = &((const unsigned short *)rs->m_track->m_points)[at * 2];
    unsigned short a = pr[0], b = pr[1];
    if (b != a)
        GatherQuad(SCrossCall(), this, rs, at, a, b, wallColour, fade, q.p0, q.p1, q.p2, q.p3, d, e1, e2);
    NextWallNode(rs, at, s, n);
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        at = n;
        pr = &((const unsigned short *)rs->m_track->m_points)[at * 2];
        a = pr[0], b = pr[1];
        if (a == b) {
            NextWallNode(rs, at, s, n);
        } else {
            GatherQuad(SCrossInline(), this, rs, at, a, b, wallColour, fade, q.p0, q.p1, q.p2, q.p3, d, e1, e2);
            NextWallNode(rs, at, s, n);
        }
    }
    BuildWalls(player);
}

// FUNCTION: 0x001ac430 ?BuildWalls@SDebugWallBuffer@@QAEXH@Z
// Builds the wall triangles beside the road for local player `player`: finds the track section the player's
// stream is in, looks it up in g_wallSections, walks the road graph to the end of its first link chain and
// emits one quad per node along the second link chain from there (shifted by the section's node offset). The repeated
// code in the two arms must stay, and m_track must be read at each use.
void SDebugWallBuffer::BuildWalls(int player)
{
    CONV_STACK(player);
    struct { CVec4 p0, p1, p2, p3; } q;     // one block: the four points sit in ascending slots
    count = 0;
    CLocalSlot *slot = player < g_localCountA ? &g_localSlotA + player : 0;
    int stream = *((signed char *)slot + 0x217);
    int lane = *((signed char *)slot + 0x216);
    int section = ReadySection(&g_worldStreams[stream], lane);
    int i;
    int want, flip;
    for (i = 0; i < 2; i++) {
        if (g_wallSections[i].key == *(const CgsID *)&g_raceState.f0c) {    // one 64-bit id over two members
            if (section > g_wallSections[i].lo1 && section < g_wallSections[i].hi1) {
                want = g_wallSections[i].a1;
                flip = g_wallSections[i].b1;
                goto found;
            }
            if (section > g_wallSections[i].lo2 && section < g_wallSections[i].hi2) {
                want = g_wallSections[i].a2;
                flip = g_wallSections[i].b2;
                goto found;
            }
        }
    }
    return;
found:
    CRoadSeg *rs = seg;
    unsigned short nd = node;
    CRoadNode *rn = &rs->m_track->m_nodes[nd];
    int off = want - *(short *)rn;
    unsigned char s = rn->m_seg[0];
    unsigned short n = rn->m_next[0];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        rn = &rs->m_track->m_nodes[nd];
        s = rn->m_seg[0];
        n = rn->m_next[0];
    }
    if ((short)off) {
        int x = (short)off + nd;
        if (rs->m_track->m_loops)
            x = (x + rs->m_track->m_count) % rs->m_track->m_count;
        else
            x = WallClamp(x, 0, rs->m_track->m_count - 1);
        nd = (unsigned short)x;
    }
    AddWallAt(SNormaliseCall(), this, rs, nd, flip, q.p0, q.p1, q.p2, q.p3);
    rn = &rs->m_track->m_nodes[nd];
    s = rn->m_seg[1];
    n = rn->m_next[1];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        AddWallAt(SNormaliseInline(), this, rs, nd, flip, q.p0, q.p1, q.p2, q.p3);
        rn = &rs->m_track->m_nodes[nd];
        s = rn->m_seg[1];
        n = rn->m_next[1];
    }
}
extern unsigned char g_globeTexturedPass;              // 0x004A1D2B
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x1D7D50
void SetBlendMode(int mode);                                // 0x43D40 (mode=EAX), render/shadow.cpp

// FUNCTION: 0x001acd20
// Draws the buffered debug triangles when enabled. The parameter's type is wrong: it is the buffer.
void DrawDebugTriBuffer(CB3World *mgr)
{
    SDebugWallBuffer *buffer = (SDebugWallBuffer *)mgr;
    if (buffer->fadeIn && buffer->vertCount > 0) {
        BeginDebugDraw();
        BindDrawTexture(0);
        SetBlendMode(0);
        g_globeTexturedPass = 0;
        RwXbSetRenderState(0x93, 0);
        RwXbSetRenderState(0x40, 0);
        int n = buffer->vertCount;
        D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);   // 0x34F8F0 (reg=ECX, data=EDX)
        RwXbDrawWithState(5, n, (int)buffer->vertices, 0x20);
        ResetAlphaBlend();
    }
}

extern CLightVolume g_lightVolume;              // 0x00549E50
extern CLightVolume g_lightVolume;              // 0x00549E50

// Instanced light-volume draws (render/meshinstances): 0x3A840 for plain volumes, 0x3AAD0 for spinning ones and type 9.
void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all);   // 0x3A840
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all); // 0x3AAD0 (count=AL, m=ECX, lv/all on the stack, ret 8)

static __forceinline void DrawCrashProp(const CMatrix *mat)
{
    if (!g_lightVolume.hasMatrix && *g_lightVolume.type != 9)
        LightVolumeDrawInstances(&g_lightVolume, 1, (const float *)mat, 0);
    else
        LightVolumeDrawInstancesLit(1, (const float *)mat, &g_lightVolume, 0);
}

// CLightVolume::Setup (0x3A740) without the spin, as the game expands it here.
static __forceinline void SetupVolume(CLightVolume &lv, void *vb, int mode, float nearSq, float farSq, bool rotate,
                                      const CLightBox &box, int *type)
{
    lv.vertexBuffer = vb;
    lv.rangeMode = mode;
    lv.nearSq = nearSq;
    lv.farSq = farSq;
    lv.hasMatrix = rotate;
    lv.SetBox(box);
    lv.SetType(type);
}

// ---- 0x1ADA40: the stream's environment-cube pass ----
// Called per cube face by 0x3FA20 (render/water.cpp). Culls the blocks against the face frustum, sets
// RS 0x43 (wrap) = 0x10101 and stage-0 address states 3/4 = 2, 5 = 1, then draws the second block row's
// light chains (0x1AD5E0, block at stream+0xC4) [0, +0x71) when gm+0x58, and the light-volume instances
// (gm+0x5A): per record of g_streamIndex (+0x38, 0x70 bytes) with flag 2, set up its volume and draw the
// instances of every visible row-2 block whose link offset is within 2 (CLightVolume::Setup 0x3A740,
// 0x3A840 / 0x3AAD0). See RenderStreamCube below.
extern CLightVolume g_lightVolume;              // 0x00549E50
void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all);   // 0x3A840
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all); // 0x3AAD0 (count=AL, m=ECX, lv/all on the stack, ret 8)

// FUNCTION: 0x001ace00
// The crash props (gm+0x5B): per light-volume type of the stream, the props still standing in the 17 linked
// sections (state 2 = knocked loose, drawn as an object) and the loose ones. Skipped while the session's
// mode object (slot 44) says so. numLinks, base, offs: the number of linked sections, the first one, the others from it.
void SCrashPropTable::Draw(char numLinks, short base, const signed char *offs)
{
    CONV_ALIGN16_OBJ();
    CB3StageLogic *obj = Field<CB3StageLogic *>(g_session, 0x1B8);
    SStreamIndex *index = g_streamIndex;
    bool skip = obj && obj->IsRoadRage();       // must be a named bool
    if (skip)
        return;
    for (int t = 0; t < typeCount; t++) {
#define PROP_REC (&((CStaticWorld *)index)->materialsB[t])    // written out at each use
        SetupVolume(g_lightVolume, &PROP_REC->slots[0], 0, PROP_REC->nearDistance * PROP_REC->nearDistance,
                    PROP_REC->farDistance * PROP_REC->farDistance, false, *(const CLightBox *)PROP_REC->box,
                    &((CStaticWorld *)index)->instances[PROP_REC->meshMaterial[0]].type);
#undef PROP_REC
        if (*g_lightVolume.type == 9)
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)g_lightVolume.vertexBuffer, 0x18);
        else
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)g_lightVolume.vertexBuffer, 0x14);
        for (int k = 0; k < numLinks; k++) {
            short sec = (short)(offs[k] + base);
            if (sec < 0)
                sec += index->m_numSections;
            sec %= index->m_numSections;
            for (short e = 0; e < counts[sec][t]; e++) {
                if (lists[sec][t][e].state != 2)
                    DrawCrashProp(&mats[lists[sec][t][e].matrix]);
            }
        }
        for (short e = 0; e < looseCount; e++) {
            if (loose[e].type != t || loose[e].state == 2)
                continue;
            DrawCrashProp(&mats[loose[e].matrix]);
        }
    }
}
extern "C" void LightDraw(int a, int b, int c); // 0x1D7D10

// Only for the linker, which drops the array: the compiler must see that the address of g_effectTarget is taken.
__declspec(selectany) void *volatile g_linkEscapeEntityMgr[] = { &g_effectTarget };

// RenderWare/XDK helpers outside LTCG (cdecl).
int  FrustumTest(void *frustum, const void *corners);       // 0x1B23F0 the frustum at g_graphicsManager+0x680 vs 8 corners
extern "C" void LightDraw(int a, int b, int c);             // 0x1D7D10

// The geometry block the camera is in, and the one of the section ahead (CWorldStream::Link).
#define CurGeometry(stream)   ((SStreamGeometry *)(stream)->m_curGeometry)
#define AheadGeometry(stream) ((SStreamGeometry *)(stream)->m_wantedGeometry)

static __forceinline void *Frustum()
{
    return g_graphicsManager.m_viewFrustum;
}

// FUNCTION: 0x001ad050
// Draws the lit parts of a mesh group that the frustum sees.
void CMeshRenderer::RenderGroup(CMeshGroup *group)
{
    CBoxCorners box;
    box.Build((const CBoxBasis *)group);
    if (FrustumTest(Frustum(), &box)) {
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&group->batch, 0x1C);
        for (int i = 0; i < group->batch.numParts; i++) {
            CMeshPart *part = &group->batch.parts[i];
            short idx = ((short *)group->data)[i];
            g_lightVolume.SetType(&world->instances[idx].type);
            LightDraw(part->primitive, part->count, (int)part->data);
        }
    }
}

// ONLY-MATCHING: the call to RenderGroup must stand in a function of its own.
static __forceinline void RenderReflGroup(CMeshRenderer *r, CMeshGroup *g)
{
    r->RenderGroup(g);
}

// FUNCTION: 0x001ad120
// The stream's water: frustum-tests the water groups (one bit each), draws the visible ones with the
// blur-pass states, the reflected groups through ReflectView(fov)/SetViewTransforms, then the visible
// water again with the trail-pass states and the type's UV scroll in VS constant 0x63. The type's flags at +0x24 are a
// 16-bit word.
void CMeshRenderer::RenderWater(float fov, CMeshGroupList *list, CMeshGroupList *refl)
{
    unsigned mask = 0;
    int i;
    for (i = 0; i < list->count; i++) {
        CBoxCorners box;
        box.Build((const CBoxBasis *)&list->groups[i]);
        if (FrustumTest(Frustum(), &box))
            mask |= 1u << i;
    }
    if (!mask)
        return;
    SetBlurPassStates();
    for (i = 0; i < list->count; i++) {
        if (mask & (1u << i)) {
            CMeshGroup *g = &list->groups[i];
            CMeshPart *part = g->batch.parts;
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&g->batch, 0x1C);
            LightDraw(part->primitive, part->count, (int)part->data);
        }
    }
    if (refl) {
        g_graphicsManager.ReflectView(fov);
        for (i = 0; i < refl->count; i++)
            RenderReflGroup(&g_meshRenderer, &refl->groups[i]);
        SetViewTransforms((SWaterView *)&g_graphicsManager);
    }
    SetWaterPassStates();
    for (i = 0; i < list->count; i++) {
        if (mask & (1u << i)) {
            CMeshGroup *g = &list->groups[i];
            int idx = *(short *)g->data;
            CMeshPart *part = g->batch.parts;
            CStaticInstance *material = &world->instances[idx];
            if (material->flags & STATIC_MATERIAL_SCROLLS) {
                CVec4 scroll;
                scroll.x = 1.0f - (material->scroll - (float)floor(material->scroll));
                scroll.y = 0.0f;
                scroll.z = 0.0f;
                D3DDevice_SetVertexShaderConstant1(0x63, &scroll);
            } else {
                CVec4 still;
                still.x = 0.0f;
                still.y = 0.0f;
                still.z = 0.0f;
                D3DDevice_SetVertexShaderConstant1(0x63, &still);
            }
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&g->batch, 0x1C);
            LightDraw(part->primitive, part->count, (int)part->data);
        }
    }
}

// FUNCTION: 0x001ad350
// Draws every mesh group of the lists [first, last) selected by mode (0, 1, else) whose light-volume type isn't 2.
void __stdcall DrawTrackMeshLists(CMeshRenderer *renderer, int mode)
{
    Render_Begin();
    int first, last;
    switch (mode) {
    case 0:
        first = 0;
        last = renderer->world->firstListMode1;
        break;
    case 1:
        first = renderer->world->firstListMode1;
        last = renderer->world->firstListMode2;
        break;
    default:
        first = renderer->world->firstListMode2;
        last = renderer->world->numListsA;
        break;
    }
    for (int i = first; i < last; i++) {
        CMeshGroupList *list = &renderer->world->listsA[i];
        for (int g = 0; g < list->count; g++) {
            CMeshGroup *group = &list->groups[g];
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&group->batch, 0x1C);
            for (int k = 0; k < group->batch.numParts; k++) {
                CMeshPart *part = &group->batch.parts[k];
                short idx = ((short *)group->data)[k];
                int *type = &renderer->world->instances[idx].type;
                if (*type != 2) {
                    g_lightVolume.SetTypeB(type);
                    LightDraw(part->primitive, part->count, (int)part->data);
                }
            }
        }
    }
    ResetBlurPassStates();
}

// FUNCTION: 0x001ad4a0
// The ring slot (0..m_numB-1) of the lighting block containing pos, searched over the nine slots
// around the camera's, or -1.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    if (!stream->m_flush)               // set while both rings are loaded
        return -1;
    int first = stream->m_lightSection - 4;
    if (first < 0)
        first += stream->m_numB;
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = stream->m_numB;
        int i = first;
        do {
            slot = i % n;
            if (BlockContains((const SBlockBounds *)((char *)stream->m_blocksB[slot] + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}

// FUNCTION: 0x001ad510
// Draws the mesh parts of near block `a` (first row) that have material `b` of the current geometry block and that
// the frustum sees; `all`: without the test. The parts of one material are chained.
void __stdcall DrawLightChainA(CWorldStream *ws, int a, int b, bool all)
{
    bool started = false;
    signed char c = CurGeometry(ws)->links[a].farParts[b];
    while (c >= 0) {
        CMeshPart *part = &((CMeshBatch *)ws->m_near[0][a]->geometry)->parts[c];
        if (all || FrustumTest(Frustum(), part)) {
            if (!started) {
                short idx = CurGeometry(ws)->materials[b];
                g_lightVolume.SetType(&((CStaticWorld *)g_streamIndex)->instances[idx].type);
                started = true;
            }
            LightDraw(part->primitive, part->count, (int)part->data);
        }
        c = part->next;
    }
}

// FUNCTION: 0x001ad5e0
// The same for the near blocks of the second row, with SetTypeB.
void __stdcall DrawLightChainB(CWorldStream *ws, int a, int b, bool all)
{
    bool started = false;
    signed char c = CurGeometry(ws)->links[a].nearParts[b];
    while (c >= 0) {
        CMeshPart *part = &((CMeshBatch *)ws->m_near[1][a]->geometry)->parts[c];
        if (all || FrustumTest(Frustum(), part)) {
            if (!started) {
                short idx = CurGeometry(ws)->materials[b];
                g_lightVolume.SetTypeB(&((CStaticWorld *)g_streamIndex)->instances[idx].type);
                started = true;
            }
            LightDraw(part->primitive, part->count, (int)part->data);
        }
        c = part->next;
    }
}

// FUNCTION: 0x001ad6b0
// Clears the 17 visibility flags (+0x58) and sets bits 0-1 of each from the frustum test of its
// block's bounding box (the block pointers at +0x7C); this=EAX.
void WorldStream_CullBlocks(void *self)
{
    unsigned short *flags = ((CWorldStream *)self)->m_visible;
    memset(flags, 0, 17 * sizeof(unsigned short));
    SStreamBlock **blocks = ((CWorldStream *)self)->m_near[0];
    for (int n = 17; n != 0; n--, blocks++, flags++) {
        char *b = (char *)*blocks;
        if (b) {
            CVec4 off;
            off.v = _mm_setzero_ps();
            off.y = Field<float>(b, 0x1C);
            CVec4 c[8];
            CVec4 c0, c1, c2, c3;
            c0 = Field<CVec4>(b, 0x10);
            c1 = Field<CVec4>(b, 0x20);
            c2 = Field<CVec4>(b, 0x30);
            c3 = Field<CVec4>(b, 0x40);
            c[0] = c0;
            c[1] = c1;
            c[2] = c2;
            c[3] = c3;
            c[4] = Vec4Add(c0, off);
            c[5] = Vec4Add(c1, off);
            c[6] = Vec4Add(c2, off);
            c[7] = Vec4Add(c3, off);
            int vis = FrustumTest(Frustum(), c);
            *flags = (*flags & 0xFFFC) | vis;
        } else {
            *(unsigned char *)flags &= 0xFC;
        }
    }
}

// ---- 0x1AD7A0: the track's lit stream ----
// Culls the 17 stream blocks (0x1AD6B0), then for every visible block binds its vertex buffer and
// draws its light chains (0x1AD510) with stage 0 address mode 3; then the 8 near mesh-group lists
// (RenderGroup 0x1AD050) and the sky/backdrop group (0x1AD120) between Render_Begin/Render_End.
static __forceinline float StreamWaterHeight(const SStreamGeometry *block)
{
    if (!block)
        return 0.0f;
    return block->waterHeight;
}

// FUNCTION: 0x001ad7a0
// Draws the track; see above.
void __stdcall RenderTrackStream(CWorldStream *stream)
{
    CStaticWorld *index = (CStaticWorld *)g_streamIndex;
    if (!stream->m_flush)
        return;
    WorldStream_CullBlocks(stream);
    Render_Begin();
    RwXbSetStageState(0, 3, 3);
    RwXbSetStageState(0, 4, 3);
    RwXbSetStageState(0, 8, 4);
    for (int j = 0; j < 17; j++) {
        int vis = (unsigned char)stream->m_visible[j] & 3;
        if (vis && g_graphicsManager.m_farLightChainsOn) {
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)stream->m_near[0][j]->geometry, 0x1C);
            for (int i = 0; i < CurGeometry(stream)->numOpaque; i++)
                DrawLightChainA(stream, j, i, vis == 2);
        }
    }
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    for (int k = 0; k < 8; k++) {
        signed char c = AheadGeometry(stream)->meshLists[k];
        if (c >= 0 && g_graphicsManager.m_drawWorld) {
            CMeshGroupList *list = &index->listsA[c];
            for (int g = 0; g < list->count; g++)
                g_meshRenderer.RenderGroup(&list->groups[g]);
        }
    }
    if (g_graphicsManager.m_drawWorld) {
        SStreamGeometry *block = CurGeometry(stream);
        signed char water = block->waterList;
        if (water >= 0) {
            CMeshGroupList *reflected = 0;
            if (block->reflectedList >= 0)
                reflected = &index->listsC[block->reflectedList];
            float height = StreamWaterHeight(CurGeometry(stream));
            g_meshRenderer.RenderWater(height, &index->listsB[water], reflected);
        }
    }
    ResetBlurPassStates();
}

static __forceinline void DrawInstanceBlock(char count, const float *m, bool all)
{
    if (!g_lightVolume.hasMatrix && *g_lightVolume.type != 9)
        LightVolumeDrawInstances(&g_lightVolume, count, m, all);
    else
        LightVolumeDrawInstancesLit(count, m, &g_lightVolume, all);
}

// A row-2 block of the stream (+0x10C): the instance count and the matrices of each light-volume type. Always read
// through the full expression: the game loads the block pointer and the count again for the call's arguments.
struct SInstanceBlock { char *counts; float **mats; };
#define INST_BLOCK(k) ((SInstanceBlock *)stream->m_near[2][k])

// The instances of type `type` in the visible row-2 blocks within two sections of the current one, block 16 down to 0.
static __forceinline void DrawCubeBlocks(CWorldStream *stream, int type)
{
    for (int k = 16; k >= 0; k--) {
        int link = CurGeometry(stream)->links[k].offset;
        int vis = (unsigned char)stream->m_visible[k] & 3;
        if (link >= -2 && link <= 2 && vis && INST_BLOCK(k)->counts[type] != 0)
            DrawInstanceBlock(INST_BLOCK(k)->counts[type], INST_BLOCK(k)->mats[type], vis == 2);
    }
}

// FUNCTION: 0x001ada40 ?RenderStreamCube@@YGXPAVCWorldStream@@@Z
// Draws the track's scenery into one face of the environment cube; see above. INST_BLOCK must be written out at each use.
void __stdcall RenderStreamCube(CWorldStream *stream)
{
    CStaticWorld *index = (CStaticWorld *)g_streamIndex;
    if (!stream->m_flush)
        return;
    WorldStream_CullBlocks(stream);
    Render_Begin();
    RwXbSetRenderState(0x43, 0x10101);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    RwXbSetStageState(0, 5, 1);
    if (g_graphicsManager.m_nearLightChainsOn) {
        for (int j = 0; j < 17; j++) {
            int vis = (unsigned char)stream->m_visible[j] & 3;
            if (!vis)
                continue;
            SStreamBlock *block = stream->m_near[1][j];
            if (!block)
                continue;
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)block->geometry, 0x1C);
            for (int i = 0; i < CurGeometry(stream)->numMaterials; i++)
                DrawLightChainB(stream, j, i, vis == 2);
        }
    }
    if (g_graphicsManager.m_meshInstancesOn) {
        for (int i = 0; i < index->numMaterialsA; i++) {
#define CUBE_REC (&index->materialsA[i])   // re-read: the game reloads the table pointer each use
            bool rotate = false;
            float spin = 0.0f;
            if (CUBE_REC->flagsWord & MATERIAL_SPINS) {
                rotate = true;
                spin = CUBE_REC->spin;
            }
            if (CUBE_REC->flagsWord & MATERIAL_SLOT2) {
                g_lightVolume.Setup(&CUBE_REC->slots[2], 0, *(const CLightBox *)CUBE_REC->box,
                                    &index->instances[CUBE_REC->meshMaterial[2]].type,
                                    CUBE_REC->nearDistance * CUBE_REC->nearDistance,
                                    CUBE_REC->farDistance * CUBE_REC->farDistance * 0.25f, spin, rotate);
                DrawCubeBlocks(stream, i);
            }
#undef CUBE_REC
        }
    }
    ResetBlurPassStates();
}

// ---- 0x1ADD60: the stream's second pass (decals) ----
// Light chains [t+0x73, t+0x71) of every visible block, walked from block 16 down to 0 (gm+0x57); then
// the instanced scenery (gm+0x59): per type of g_streamIndex (+0x38 records) set up its near mesh (and its far
// LOD when flags & 1) and draw the instances of every visible row-2 block (stream+0x10C): forward when the
// material has flag 0x10, else from block 16 down; then the crash props (gm+0x5B).
#define g_crashPropTable IN_OBJECT(g_world, 0x128c74, SCrashPropTable *)  // 0x00737674

// All instances of one type. Must take the material's number, not its byte offset.
static __forceinline void DrawTypeBlocks(CWorldStream *stream, int type, CStaticWorld *index, short material)
{
    if ((unsigned char)index->instances[material].flags & STATIC_MATERIAL_ASCENDING) {
        for (int k = 0; k < 17; k++) {
            int vis = (unsigned char)stream->m_visible[k] & 3;
            if (vis && INST_BLOCK(k)->counts[type] != 0)
                DrawInstanceBlock(INST_BLOCK(k)->counts[type], INST_BLOCK(k)->mats[type], vis == 2);
        }
    } else {
        for (int k = 16; k >= 0; k--) {
            int vis = (unsigned char)stream->m_visible[k] & 3;
            if (vis && INST_BLOCK(k)->counts[type] != 0)
                DrawInstanceBlock(INST_BLOCK(k)->counts[type], INST_BLOCK(k)->mats[type], vis == 2);
        }
    }
}

// FUNCTION: 0x001add60 ?RenderStreamDecals@@YGXPAVCWorldStream@@@Z
// Light chains, instanced scenery and crash props of the stream's second pass; see above.
// ONLY-MATCHING: the two equal arms on `index`, and only the first record address in a local (`rec`).
void __stdcall RenderStreamDecals(CWorldStream *stream)
{
    CStaticWorld *index = (CStaticWorld *)g_streamIndex;
    if (!stream->m_flush)
        return;
    Render_Begin();
    for (int j = 16; j >= 0; j--) {
        int vis = (unsigned char)stream->m_visible[j] & 3;
        if (vis && g_graphicsManager.m_farLightChainsOn) {
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)stream->m_near[0][j]->geometry, 0x1C);
            for (int i = CurGeometry(stream)->numOpaque;
                 i < CurGeometry(stream)->numMaterials; i++)
                DrawLightChainA(stream, j, i, vis == 2);
        }
    }
    if (g_graphicsManager.m_sceneryOn) {
        for (int i = 0; i < index->numMaterialsA; i++) {
#define DECAL_REC (&index->materialsA[i])   // re-read: the game reloads the table pointer each use
            CMaterial *rec = DECAL_REC;
            short material = rec->meshMaterial[0];
            bool rotate = false;
            float spin = 0.0f;
            if (DECAL_REC->flags & MATERIAL_SPINS) {
                rotate = true;
                spin = DECAL_REC->spin;
            }
            // matching: equal arms, see the note above
            g_lightVolume.Setup(&DECAL_REC->slots[0], (index ? (int)DECAL_REC->flagsSigned
                                                             : (int)DECAL_REC->flagsSigned) & MATERIAL_SLOT1,
                                *(const CLightBox *)DECAL_REC->box, &index->instances[material].type,
                                DECAL_REC->nearDistance * DECAL_REC->nearDistance,
                                DECAL_REC->farDistance * DECAL_REC->farDistance, spin, rotate);
            DrawTypeBlocks(stream, i, index, material);
            if (DECAL_REC->flags & MATERIAL_SLOT1) {
                material = DECAL_REC->meshMaterial[1];
                g_lightVolume.Setup(&DECAL_REC->slots[1], 2, *(const CLightBox *)DECAL_REC->box,
                                    &index->instances[material].type,
                                    DECAL_REC->nearDistance * DECAL_REC->nearDistance,
                                    DECAL_REC->farDistance * DECAL_REC->farDistance, spin, rotate);
                DrawTypeBlocks(stream, i, index, material);
            }
#undef DECAL_REC
        }
    }
    if (g_graphicsManager.m_crashPropsOn) {
        SStreamGeometry *block = AheadGeometry(stream);
        signed char offs[17];
        for (int k = 0; k < 17; k++)
            offs[k] = block->links[k].offset;
        g_crashPropTable.Draw(17, (short)block->section, offs);
    }
    ResetBlurPassStates();
}

// FUNCTION: 0x001ae200 ?RenderBlurredSection@@YAXPAX@Z
void RenderBlurredSection(void *task)
{
    CWorldStream *stream = (CWorldStream *)task;
    if (!stream->m_flush)
        return;
    CStaticWorld *index = (CStaticWorld *)g_streamIndex;
    if (AheadGeometry(stream)->blurredList < 0)
        return;
    if (g_graphicsManager.m_drawBlurredWorld
        && !(&g_hudHidden)[stream->m_owner * 0x27E0]
        && !g_noFrontEndReturn
        && (!g_game.IsCrashMode()
            || !Field<ISessionObj *>(g_session, 0x1B8)->IsCrashIntroPlaying())) {
        Render_Begin();
        CMeshGroupList *list = &index->listsD[AheadGeometry(stream)->blurredList];
        g_meshRenderer.RenderList(list);
        ResetBlurPassStates();
    }
}

// FUNCTION: 0x001ae2a0 ?BeginFrame@CB3World@@QAEXXZ
// (formerly not matching:  M39: two Prepare calls in an if/else (`if (!g) Prepare(0) else Prepare(1)`) now give the branch/xor-mov ebx and the imm-1 store; left: the guard exit of the loop pops EBX before the jle (the game jumps to one shared pop/ret) and lacks the loop-top pad; tried (M39): while loop, guard+do-while, trailing return, flag local; earlier: bool/int/uchar flag, ternary, bool local, !=0)
void CB3World::BeginFrame()
{
    if (!g_graphicsManager.m_splitMode)
        RenderWorldView(this, 0);
    else
        RenderWorldView(this, 1);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}

// FUNCTION: 0x001ae2f0 ?BeginReplayFrame@CB3World@@QAEXXZ
void CB3World::BeginReplayFrame()
{
    RenderWorldView(this, false);
    RenderWorldView(this, true);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}
struct SBlurParams;
bool BlurSetup(int player, SBlurParams *p);                         // 0x459C0 (blursetup.cpp)
void FlushFlareC();                                                  // 0x33740 (lensflare.cpp)
void __stdcall DrawHudCarTags(void *arg);                           // 0x18EE10 (cartags.cpp)
void PushEffectTarget();                                           // 0x00032810 (skydome.cpp)
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (environment.cpp)
extern int g_sunTexA;                                               // 0x0045BC10 (texture pointer)
extern D3DSurface *g_effectSavedDepth;                              // 0x004A1D0C
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view);               // 0x0017F7E0 (render/lensflare.cpp)
void __stdcall DrawResultTags(CRaceResults *results, int view);     // 0x0018EA50 (view=EAX; cartags.cpp)
extern "C" void *g_rwXbStageTexture[4];                            // 0x0075DB70

static inline void Mvp_ViewComposite(char *view) { g_graphicsManager.CompositeView((const float *)view); }
void DrawScreenBlur(const float *p);                                // 0x000461C0 (params=EAX; zoomblur.cpp, real source)
void DrawScreenBlur2(const float *p);                               // 0x000474D0 (params=EDI; zoomblur.cpp, real source)

// ONLY-MATCHING: this call and the next must stand in functions of their own.
static __forceinline void PrepareDrawStreamLit(CWorldStream *stream)
{
    RenderTrackStream(stream);
}

// The environment strips drawn after the scene (DrawSkyDome 0x32580).
static __forceinline void EnvDrawEffect()
{
    g_environment.DrawEffect();
}

static __forceinline float GroundReflectionHeight(CWorldStream *stream)
{
    SStreamGeometry *block = CurGeometry(stream);
    if (!block)
        return 0.0f;
    return block->waterHeight;
}

static __forceinline void PrepareReflect(CWorldStream *stream)
{
    g_graphicsManager.ReflectView(GroundReflectionHeight(stream));
}

static __forceinline bool IsCrashSetup2P(CSnapSession *session)
{
    return session && (void *)session == (void *)&g_game.crashSetup2P;
}

// The world's per-view records as RenderWorldView indexes them.
struct SPrepareView  { char pad00[0x44]; bool drawTraffic; char pad45[0x1CC - 0x45]; };
struct SPrepareRacer { CVec4 pos; char pad10[0x27E0 - 0x10]; };
struct SPrepareWorld
{
    char          pad000000[0x12ADC8];
    SPrepareView  views[2];             // +0x12ADC8 (a CWorldStream each)
    char          pad12B160[0x12B810 - 0x12ADC8 - 2 * 0x1CC];
    SPrepareRacer racers[2];            // +0x12B810
};
typedef char CheckSize_SPrepareView[sizeof(SPrepareView) == 0x1CC ? 1 : -1];
typedef char CheckSize_SPrepareRacer[sizeof(SPrepareRacer) == 0x27E0 ? 1 : -1];

// FUNCTION: 0x001ae340 RenderWorldView
// Draws the whole 3D picture of view `flag`: the environment cube of its car, water and reflections, the track, the cars,
// traffic, effects, sun flare and glow, then the blur of the finished picture. No object aligned to 16 bytes may be a
// local here.
void __stdcall RenderWorldView(CB3World *mgr, int flag)
{
    char *base = (char *)mgr;
    SPrepareWorld *world = (SPrepareWorld *)mgr;
    char *racer = (char *)world + flag * 0x27E0;
    CWorldStream *stream = (CWorldStream *)&world->views[flag];

    stream->Link();
    g_environment.m_entry = flag;
    g_environment.RenderBackdropTexture();
    // 0x3FA20 renders the six faces of the environment cube map from racer+0x12B810 when 0x73A190/94
    // are set, and always ends by restoring the back buffer.
    RenderEnvCube(&g_graphicsManager, &world->racers[flag].pos, flag);
    g_graphicsManager.RenderWater(flag + 1);
    g_graphicsManager.PushRenderTarget(1);
    PrepareReflect(stream);
    g_environment.DrawEffectsAndFlare();
    SetViewTransforms((SWaterView *)&g_graphicsManager);
    D3DDevice_SetRenderTarget(g_graphicsManager.m_savedRenderTarget, g_graphicsManager.m_savedDepthStencil);
    D3DDevice_SetViewport((D3DVIEWPORT8 *)g_graphicsManager.m_viewport);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedRenderTarget);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedDepthStencil);
    g_graphicsManager.m_savedRenderTarget = 0;
    g_graphicsManager.m_savedDepthStencil = 0;
    DWORD clearFlags = 3;
    if (g_graphicsManager.m_feClearedFlag) {
        clearFlags = 0xF3;
        g_graphicsManager.m_feClearedFlag = false;
    }
    D3DDevice_Clear(0, 0, clearFlags, 0, 1.0f, 0);
    PrepareDrawStreamLit(stream);
    EnvDrawEffect();
    g_effectsManager.ResetAnchor();
    if (world->views[flag].drawTraffic)
        RenderTraffic((CB3TrafficSystem *)(base + 0x4DE0), flag);
    RenderWorldRaceCars(mgr, flag, flag);
    g_effectsManager.ClearLists();
    RenderStreamDecals((CWorldStream *)stream);
    DrawBlobShadows((CScoreShadowView *)((char *)&g_environment + 0x640), flag);
    CB3EffectsManager *fx = &g_effectsManager;
    fx->Render(flag);
    CoronaFxDraw(fx, flag);
    ((CVehicleModelSet *)(base + 0x1265C0))->UpdateLights(flag);
    RenderBlurredSection(stream);
    if (g_onlineStage) {
        // 0x1AE4E5: walks g_netSession's player slots up to the first empty one; nothing reads the result (the original keeps the loop)
        int n = g_netSession.m_numPlayers;
        int i = 0;
        if (n > 0) {
            do {
                if (!g_netSession.m_players[i])
                    break;
                i++;
            } while (i < n);
        }
    }
    if (!Field<bool>(base, 0x144333) && g_graphicsManager.m_viewHasWorld) {
        if (g_game.IsCrashMode())
            ((CRacerTags *)(base + 0x12B260))->Render();
        else
            DrawResultTags((CRaceResults *)(base + 0x126B50), flag);
    }
    CB3StageLogic *mode = Field<CB3StageLogic *>(g_session, 0x1B8);
    if (mode && mode->DisplayDollarValuesAboveTraffic())
        DrawHudCarTags(base + 0x126B50);
    if (flag < g_localCountA) {
        CLocalSlot *slot = &g_localSlotA + flag;
        if (slot)
            DrawDebugTriBuffer((CB3World *)((char *)slot + 0x1590));
    }
    g_environment.SpawnSunFlare();
    g_app.DrawDebug();
    if (g_game.pausedBy == -1)
        RenderBloom(&g_graphicsManager, (const float *)((char *)g_graphicsManager.m_currentView2 + 0x50),
                    *(unsigned char *)&g_playerFlows[flag].m_cutThisFrame);
    g_environment.SpawnFlareA();
    // FlushFlareC (0x33740): the sun-flare quads.
    if (g_environment.m_loaded && g_environment.m_hasFlare)
        FlushFlareC();
    g_environment.m_entry = -1;
    g_graphicsManager.CompositeView((const float *)((char *)g_graphicsManager.m_currentView2 + 0x50));
    if (BlurSetup(flag, (SBlurParams *)((char *)g_graphicsManager.m_currentView2 + 0x60))) {
        // 0x1AE629-0x1AE698: while a 2P crash setup is current and a replay is showing with session slot 41
        // false, the original can skip the blur passes (its g_tracker compare there is a compiler artifact).
        if (!(IsCrashSetup2P(g_session) && g_game.IsCrashMode() && !Field<CB3StageLogic *>(g_session, 0x1B8)->IsCrashIntroPlaying() &&
              (void *)g_session == (void *)&g_tracker)) {
            const float *blur = (const float *)((char *)g_graphicsManager.m_currentView2 + 0x60);
            if (g_graphicsManager.m_feViewPasses && (void *)g_session != (void *)&g_game.crashSetup2P) {
                DrawScreenBlur(blur);
                DrawScreenBlur2(blur);
            }
        }
    } else if (!Field<bool>(racer, 0x12D0CA) && (void *)g_session != (void *)&g_tracker) {
        FeViewDrawPasses((CFeViewRecord *)g_graphicsManager.m_currentView2);
    }
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
    RestoreBackBuffer(&g_graphicsManager);
}

// ---- 0x1AE6F0: the 3D picture of the car-select screens ----
// Called every frame by FeLoaderSlot3 (0x14D20) while the car-pick screens are up (g_feFade.m_screen is
// g_screenMgr.m_s02B8 / m_s1078 / m_s37D0 / a flagged m_s0D88). It is RenderWorldView for view 0 with no world
// stream: the environment cube map from the lobby car (0x3FEE0), the garage scene (g_meshRenderer's mesh lists,
// 0x1AD350 modes 0/1/2), and the selected car (entity `cursor`, -1 for none) drawn twice: first mirrored in y with
// the reflection light set (the reflective floor), then upright with the main set, around SetupModelBlur. Ends
// with the same glow and composite steps as Prepare. The light constants are the original's floats at 0x3B1900.
static __forceinline void SetLobbyLight(char *car, bool mirror)
{
    float *l = ((SCarDefinition *)(car + 0x10))->light;
    if (mirror) {
        l[0] = 0.3125f;       l[1] = -0.247825757f; l[2] = -0.0931382477f;
        l[3] = 0.150000006f;  l[4] = 0.146874994f;  l[5] = 0.0851906464f;
        l[6] = -0.0785328001f; l[7] = 0.118749999f; l[8] = 0.065624997f;
    } else {
        l[0] = 0.3125f;       l[1] = 0.247825757f;  l[2] = -0.0931382477f;
        l[3] = 0.150000006f;  l[4] = 0.146874994f;  l[5] = -0.0851906464f;
        l[6] = -0.0785328001f; l[7] = -0.118749999f; l[8] = 0.065624997f;
    }
}

// CGraphicsManager::RenderWater(1) 0x3D9E0 and its BeginView(1) 0x2F330, which the game expands in 0x1AE6F0 (0x1AE73C-
// 0x1AE7B0): the first view's camera pair, the render target's size, a zero origin, then the view block.
static __forceinline void RefreshLobbyViewBlock(CGraphicsManager *gm, const SRenderView *target)
{
    gm->m_viewWidth = target->width;
    gm->m_viewHeight = target->height;
    UpdateViewBlock(gm, gm->m_viewMatrix);
}
static __forceinline void BeginLobbyView(CGraphicsManager *gm)
{
    g_graphicsManager.m_currentView = (CViewCamera *)&gm->m_halfViews[0];
    g_graphicsManager.m_currentView2 = gm->m_blurViews[0];
    RwCameraBeginUpdate(gm->m_halfViews[0].camera);
    const SRenderView *target = (const SRenderView *)g_graphicsManager.m_currentView;
    float w = target->camera->viewWindowX;
    gm->m_viewWindowX = w;
    float h = target->camera->viewWindowY;
    gm->m_viewWindowY = h;
    gm->m_viewX = 0;
    gm->m_viewY = 0;
    RefreshLobbyViewBlock(gm, target);
}
// Turns the car upside down in place: its height and the y of its up axis (car + 0x10 is its SCarDefinition).
static __forceinline void FlipLobbyCar(char *car)
{
    // ONLY-MATCHING: through offsets, or the store of `visible` before the call moves.
    Field<float>(car, 0x44) = 0.0f - Field<float>(car, 0x44);
    Field<float>(car, 0x24) = 0.0f - Field<float>(car, 0x24);
}
struct SBlurTune;
extern SBlurTune g_blurTune;                                        // 0x004D6FE0 (+0x25 a flag; render/radialblur.cpp)
// ONLY-MATCHING: the call to RenderBloom (0x3E520) must stand in a function of its own; 0x34CEF0 depends on it.
static __forceinline void LobbyBloom(CGraphicsManager *gm, const float *view, unsigned char noTrail)
{
    RenderBloom(gm, view, noTrail);
}

// FUNCTION: 0x001ae6f0
// Draws the garage with car `cursor` (-1: no car); see above.
void __stdcall RenderFrontEndWorld(CB3World *mgr, int cursor)
{
    CONV_STACK_ASM(mgr);    // keeps mgr on the stack, as in the game
    char *base = (char *)mgr;

    g_environment.m_entry = 0;
    g_environment.RenderBackdropTexture();
    if (cursor >= 0)
        RenderLobbyCube(&g_graphicsManager, &((SCarDefinition *)(Field<char *>(base, 0x12B7A8 + cursor * 4) + 0x10))->m.row[3]);
    else {
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        RenderLobbyCube(&g_graphicsManager, &zero);
    }
    BeginLobbyView(&g_graphicsManager);
    CGraphicsManager *view = &g_graphicsManager;
    view->PushRenderTarget(1);
    view->ReflectView(0.0f);
    g_environment.DrawEffectsAndFlare();
    SetViewTransforms((SWaterView *)view);
    D3DDevice_SetRenderTarget(g_graphicsManager.m_savedRenderTarget, g_graphicsManager.m_savedDepthStencil);
    D3DDevice_SetViewport((D3DVIEWPORT8 *)g_graphicsManager.m_viewport);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedRenderTarget);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedDepthStencil);
    g_graphicsManager.m_savedRenderTarget = 0;
    g_graphicsManager.m_savedDepthStencil = 0;
    DWORD clearFlags = 3;
    if (g_graphicsManager.m_feClearedFlag) {
        clearFlags = 0xF3;
        g_graphicsManager.m_feClearedFlag = false;
    }
    D3DDevice_Clear(0, 0, clearFlags, 0, 1.0f, 0);
    // the world's own mesh renderer (+0x12ADB0), i.e. g_meshRenderer 0x7397B0
    DrawTrackMeshLists((CMeshRenderer *)(base + 0x12ADB0), 0);
    EnvDrawEffect();
    g_effectsManager.ResetAnchor();
    SetupModelBlur((SModelBlurLights *)g_blurSlotTable);
    if (cursor >= 0) {
        char *car = Field<char *>(base, 0x12B7A8 + cursor * 4);
        SetLobbyLight(car, true);
        ((SCarDefinition *)(car + 0x10))->visible = 1;
        FlipLobbyCar(car);
        *((unsigned char *)&g_blurTune + 0x25) = 1;
        DrawModel((CModelDrawView *)car);
        *((unsigned char *)&g_blurTune + 0x25) = 0;
        SetLobbyLight(car, false);
        FlipLobbyCar(car);
        DrawModel((CModelDrawView *)car);
    }
    ResetBlurDeviceState();
    g_effectsManager.ClearLists();
    DrawTrackMeshLists((CMeshRenderer *)(base + 0x12ADB0), 1);
    DrawTrackMeshLists((CMeshRenderer *)(base + 0x12ADB0), 2);
    if (cursor >= 0)
        SetupScoreShadow((CScoreShadowView *)((char *)&g_environment + 0x640), cursor);
    g_environment.SpawnSunFlare();
    if (g_game.pausedBy == -1)
        LobbyBloom(&g_graphicsManager, (const float *)((char *)g_graphicsManager.m_currentView2 + 0x50),
                   *(unsigned char *)&g_playerFlows[0].m_cutThisFrame);
    g_environment.SpawnFlareA();
    if (g_environment.m_loaded && g_environment.m_hasFlare)
        FlushFlareC();
    g_environment.m_entry = -1;
    Mvp_ViewComposite((char *)g_graphicsManager.m_currentView2 + 0x50);
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
    RestoreBackBuffer(&g_graphicsManager);
}

#ifdef B3_WHOLE_PROGRAM
#include "audio/musicstream.h"

// Not in the game, and the linker drops it. It stands for a function of the original that nothing called and that we
// cannot recover. CMusicStream::Stop (0x155C00) and Update (0x155900) call each other; the compiler treats the one it
// reaches first differently, and in the game that was Update. So this function must stand in a file that is linked behind
// the one with CB3World::Release (0x1AA990, b3world.cpp).
void LinkOnly_MusicStreamUpdate(CMusicStream *stream)
{
    stream->Update();
}
#endif
char g_45BC18[2688];                                     // 0x0045BC18
char g_45C698[2688];                                     // 0x0045C698
int g_45D120;                                            // 0x0045D120
int g_45D124;                                            // 0x0045D124
extern CB3World g_world;                                 // 0x0060EA00 (b3world.cpp)
#define g_netWorldMin IN_OBJECT(g_world, 0x144360, CVec4 *)  // 0x00752D60
#define g_netWorldMax IN_OBJECT(g_world, 0x144370, CVec4 *)  // 0x00752D70
#define g_aftermathTint IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81
// ==== end of data ====
