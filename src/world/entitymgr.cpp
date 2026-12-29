// CB3World, the object at 0x0060EA00, second part (b3world.cpp has the first): drawing one view of the world (the track,
// its scenery, the crash props, the water, the cars) and the wall across the road behind a local player, which keeps the player
// from driving back. The object's members are in world/entitylayout.h, reached through WorldMembers().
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
#include "rw/rwcore.h"
#include "app/feloadtask.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/eventrequest.h"
#include "frontend/feview.h"
#include "net/netsession.h"             // g_netSession
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krWrongWayWallRaise   = 20.0f;
const float krWrongWayWallLow     = -5.0f;
const float krWrongWayWallHeight  = 2020.0f;
const float krWrongWayWallValue30 = -30.0f;
const float krWrongWayWallValue20 = 20.0f;
const float krWrongWayWallLongest = 15.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants520(float r) { return r * krWrongWayWallLow + r * krWrongWayWallValue30 + r * krWrongWayWallValue20; }

// Called from the functions below.
void __stdcall RenderWorldView(CB3World *mgr, int flag);   // 0x1AE340 (mgr on the stack, ret 4, flag=EBX)
void Render_Begin();                                            // 0x38D10
void ResetTrackPassStates();                                     // 0x39140 (src/render/trackmesh.cpp; tail-called)
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 the static track (CB3StaticTrack)

#include "render/viewrender.h"
#include "gamemodes/gamemode.h"
#include <math.h>

#include "core/maths.h"

#include <stdlib.h>
#include "race/playerflow.h"
#include "render/carmeshdraw.h"
#include "physics/cardamage.h"          // SCarDefinition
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

// ---- the scenery's instanced meshes (CInstancedMesh) and the wall behind the player (names are ours) ----
extern D3DSurface *g_effectTarget;              // 0x004A1D04 (render/skydome.cpp)

extern CB3EffectsManager g_effectsManager;                                  // 0x005A9A00
extern D3DVertexBuffer *g_effectVB;                     // 0x004A1CF8
extern int   g_skyDomeUpperIndexData;                           // 0x004A1CFC
extern int   g_skyDomeLowerIndexData;                          // 0x004A1D00
extern char  g_skyDomeUpperIndices[];                                // 0x0045BC18, used by render/skydome.cpp like the next two
extern char  g_skyDomeLowerIndices[];                                // 0x0045C698
extern int   g_skyDomeIndexCount;                                  // 0x0045D120
extern int   g_45D124;                                  // 0x0045D124 only cleared, by CB3World::Construct
extern D3DSurface *g_effectSavedTarget;                             // 0x004A1D08
extern char g_modelDrawState[];                                      // 0x004D6C90
struct CRacer;
void DrawModel(CRacer *m);                                  // 0x18DE00 (vehiclemodel.cpp; m=ESI)
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);
void __stdcall RenderWorldRaceCars(CB3World *mgr, int player, int view);

// The wall across the road that keeps a local player from driving back (in the player's car at +0x1590). It is part of the game,
// not a debug drawing. Two tables of 42 triangles that the car can hit (three corners and the normal,
// 64 bytes each): the wall behind the player (GatherWalls) and the track's fixed one (BuildWalls); the vertices that are
// drawn; and the anchor, the place on the road (segment, node) that the wall follows.
struct SWallTri
{
    CVec4 p0, p1, p2, n;
};
struct CB3WrongWayWall
{
    SWallTri       quad[42];            // +0x000 the wall behind the player (GatherWalls, two triangles each)
    SWallTri       tri[42];             // +0xA80 the fixed wall (BuildWalls)
    char           vertices[0x24C0 - 0x1500];   // +0x1500 what is drawn (SWrongWayWallMesh::v)
    int            quadCount;           // +0x24C0 entries used in quad[]
    int            vertCount;           // +0x24C4 (SWrongWayWallMesh::count)
    int            count;               // +0x24C8 entries used in tri[]
    CRoadSeg      *seg;                 // +0x24CC the anchor
    unsigned short node;                // +0x24D0
    int            lastSplit;           // +0x24D4 the track slice of the anchor
    bool           visible;              // +0x24D8 the wall is drawn
    bool           nearPlayer;          // +0x24D9 the player is within 6 slices: the wall can be hit

    void GatherWalls(int player);       // 0x1AB820 (this=ECX, ret 4)
    void BuildWalls(int player);        // 0x1AC430 (this=ESI, ret 4)
};

// FUNCTION: 0x001ab5f0
// Clears the two tables and the counters.
bool PrepareWrongWayWall(void *buf)
{
    CB3WrongWayWall *b = (CB3WrongWayWall *)buf;
    b->quadCount = 0;
    b->vertCount = 0;
    b->count = 0;
    b->nearPlayer = false;
    b->visible = false;
    b->lastSplit = -1;
    memset(b->quad, 0, sizeof(b->quad));
    memset(b->tri, 0, sizeof(b->tri));
    b->seg = 0;
    b->node = 0;
    return true;
}

// The same object (0x24DC bytes) as what is drawn sees it: 126 vertices
// of 32 bytes from +0x1500 (position, colour at +0x18), the vertex count at +0x24C4.
struct SWallVertex
{
    float x, y, z;
    char  pad0C[0x18 - 0x0C];
    CRGBA colour;
    char  pad1C[4];
};
struct SWrongWayWallMesh
{
    char         pad0000[0x1500];
    SWallVertex v[126];
    int          quadCount;
    int          count;                 // +0x24C4
};

// Spelled as a macro: the helper would stay out of line under inline_depth(0) below.
#define AddDebugVertex(buf, p, packed)                  \
    do {                                                \
        SWallVertex *v = &(buf)->v[(buf)->count];      \
        v->x = (p)->x;                                  \
        v->y = (p)->y;                                  \
        v->z = (p)->z;                                  \
        (buf)->v[(buf)->count].colour = (packed);       \
        (buf)->count++;                                 \
    } while (0)

#pragma inline_depth(0)             // the game calls CRGBA::Set (0x11F10) out of line here
// FUNCTION: 0x001ab650
// Adds one coloured quad (two triangles p1 p2 p3 / p3 p2 p4) to what is drawn of the wall (this=EDI, first
// colour in ECX) if six vertices still fit.
void __stdcall AddWallTristrip(SWrongWayWallMesh *buf, const CVec4 *colour0, const CVec4 *p1, const CVec4 *p2,
                                      const CVec4 *p3, const CVec4 *p4, const CVec4 *colour1,
                                      const CVec4 *colour2, const CVec4 *colour3)
{
    CRGBA rgba0, rgba1, rgba2, rgba3;
    rgba0.Set(*colour0);
    rgba1.Set(*colour1);
    rgba2.Set(*colour2);
    rgba3.Set(*colour3);
    if (buf->count + 6 > 126)
        return;
    AddDebugVertex(buf, p1, rgba0);
    AddDebugVertex(buf, p2, rgba1);
    AddDebugVertex(buf, p3, rgba2);
    AddDebugVertex(buf, p3, rgba2);
    AddDebugVertex(buf, p2, rgba1);
    AddDebugVertex(buf, p4, rgba3);
}
#pragma inline_depth()

typedef char CheckOff_WallCount[offsetof(CB3WrongWayWall, count) == 0x24C8 ? 1 : -1];
typedef char CheckOff_WallTri[offsetof(CB3WrongWayWall, tri) == 0xA80 ? 1 : -1];
typedef char CheckOff_WallQuadCount[offsetof(CB3WrongWayWall, quadCount) == 0x24C0 ? 1 : -1];
typedef char CheckOff_WallLast[offsetof(CB3WrongWayWall, lastSplit) == 0x24D4 && offsetof(CB3WrongWayWall, nearPlayer) == 0x24D9 ? 1 : -1];

// A CVec4 built from four stores (the wall colours are set up by the function, not by data).
struct SWallColour : CVec4
{
    __forceinline SWallColour(float a, float b, float c, float d) { x = a; y = b; z = c; w = d; }
};

// The fixed walls of two tracks, by track id (0x3F7660): while the player is in the track sections between lo and hi (without these
// two), a wall stands across the road at slice a; b says which way it faces.
struct SWallSection
{
    CgsID key;                          // +0x00 compared with the id at g_raceState.trackIdLo / Hi
    int lo1, hi1, a1, b1;               // +0x08 section range, slice of the wall, flip flag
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

// The two triangles of one wall quad (lower0, lower1 the lower corners, upper0, upper1 above them), wound the other way when `flip`
// is set. Every statement goes through tri[count] again; the first corner and the last count++ stand in both arms.
template <class N>
static __forceinline void AddWallQuad(N, CB3WrongWayWall *w, const CVec4 &lower0, const CVec4 &lower1, const CVec4 &upper0,
                                      const CVec4 &upper1, int flip)
{
    if (flip == 0) {
        w->tri[w->count].p0.v = lower0.v;
        w->tri[w->count].p1.v = lower1.v;
        w->tri[w->count].p2.v = upper0.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(upper0, lower0), Vec4Sub(lower1, lower0));
        N::Do(w->tri[w->count].n);
        w->count++;
        w->tri[w->count].p0.v = upper0.v;
        w->tri[w->count].p1.v = lower1.v;
        w->tri[w->count].p2.v = upper1.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(upper1, upper0), Vec4Sub(lower1, upper0));
        N::Do(w->tri[w->count].n);
        w->count++;
    } else {
        w->tri[w->count].p0.v = lower0.v;
        w->tri[w->count].p1.v = upper0.v;
        w->tri[w->count].p2.v = lower1.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(lower1, lower0), Vec4Sub(upper0, lower0));
        N::Do(w->tri[w->count].n);
        w->count++;
        w->tri[w->count].p0.v = lower1.v;
        w->tri[w->count].p1.v = upper0.v;
        w->tri[w->count].p2.v = upper1.v;
        CVec4 toLower1 = Vec4Sub(lower1, upper0), toUpper1 = Vec4Sub(upper1, upper0);
        w->tri[w->count].n = Vec4Cross(toLower1, toUpper1);
        N::Do(w->tri[w->count].n);
        w->count++;
    }
}

// The wall quad over road node `nd` of segment `rs`: its two road points dropped 30, and the same two raised 2020.
template <class N>
static __forceinline void AddWallAt(N how, CB3WrongWayWall *w, const CRoadSeg *rs, unsigned short nd, int flip,
                                    CVec4 &q0, CVec4 &q1, CVec4 &q2, CVec4 &q3)
{
    const unsigned short *pr = (const unsigned short *)rs->m_track->m_points + nd * 2;
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    q0.v = pts[pr[0]].v;
    q1.v = pts[pr[1]].v;
    q2.v = q0.v;
    q3.v = q1.v;
    WallDrop(q0, 30.0f);
    WallDrop(q1, 30.0f);
    WallRaise(q2, krWrongWayWallHeight);
    WallRaise(q3, krWrongWayWallHeight);
    AddWallQuad(how, w, q0, q1, q2, q3, flip);
}

// The track section of the loaded instances in stream lane `lane`, or -1.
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
static __forceinline void AddNearTri(C, CB3WrongWayWall *w, const CVec4 &a, const CVec4 &b, const CVec4 &c, CVec4 &da)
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

// One lane's part of the wall behind the player (node `nodeIndex` of `roadSeg`): the node's two road points dropped 5 and
// raised 20; if the player is near, two triangles to collide with; then what is drawn. On a lane that can be driven that is one red
// quad across it; on a blocked lane (where the road ends) one from each neighbour lane, at most 15 long, fading out away from
// it, or a whole one if there is a lane on both sides and less than 30 between them. leftPoint, rightPoint: the node's two road points
// (the caller has tested that they differ); across (the direction from the neighbour lane), lowEnd, highEnd (where that quad ends):
// the caller's work vectors (one set for both quads).
// The node index must be an int.
template <class C>
static __forceinline void GatherQuad(C how, CB3WrongWayWall *w, const CRoadSeg *roadSeg, int nodeIndex, unsigned short leftPoint,
                                     unsigned short rightPoint, const CVec4 &wall, const CVec4 &fade, CVec4 &lowLeft, CVec4 &lowRight,
                                     CVec4 &highLeft, CVec4 &highRight, CVec4 &across, CVec4 &lowEnd, CVec4 &highEnd)
{
    lowLeft.v = ((const CVec4 *)g_trackDataTables[4])[leftPoint].v;
    lowRight.v = ((const CVec4 *)g_trackDataTables[4])[rightPoint].v;
    highLeft.v = lowLeft.v;
    highRight.v = lowRight.v;
    lowLeft.y -= 5.0f;
    lowRight.y -= 5.0f;
    highLeft.y += krWrongWayWallRaise;
    highRight.y += krWrongWayWallRaise;
    if (w->nearPlayer) {
        AddNearTri(how, w, lowLeft, lowRight, highLeft, across);
        AddNearTri(how, w, highLeft, lowRight, highRight, across);
    }
    if ((roadSeg->m_track->m_nodes[nodeIndex].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {  // must stay in front of `laneNode`
        const CRoadNode *laneNode = &roadSeg->m_track->m_nodes[nodeIndex];
        bool laneOnLeft = false, laneOnRight = false;
        if (laneNode->m_seg[0] != 0xFF)
            laneOnLeft = true;
        if (laneNode->m_seg[1] != 0xFF)
            laneOnRight = true;
        if (laneOnLeft) {
            if (laneOnRight) {
                across.v = _mm_sub_ps(lowRight.v, lowLeft.v);
                across.y = 0.0f;
                if (30.0f > across.NormaliseLength()) {
                    AddWallTristrip((SWrongWayWallMesh *)w, &wall, &lowLeft, &lowRight, &highLeft, &highRight, &wall, &wall, &wall);
                    return;
                }
            }
            across.v = _mm_sub_ps(lowRight.v, lowLeft.v);
            across.y = 0.0f;
            float len = across.NormaliseLength();
            len = len > krWrongWayWallLongest ? 15.0f : len;
            lowEnd = Vec4Add(lowLeft, across * len);
            highEnd = Vec4Add(highLeft, across * len);
            AddWallTristrip((SWrongWayWallMesh *)w, &wall, &lowLeft, &lowEnd, &highLeft, &highEnd, &fade, &wall, &fade);
        }
        if (laneOnRight) {
            across.v = _mm_sub_ps(lowLeft.v, lowRight.v);
            across.y = 0.0f;
            float len = across.NormaliseLength();
            len = len > krWrongWayWallLongest ? 15.0f : len;
            lowEnd = Vec4Add(lowRight, across * len);
            highEnd = Vec4Add(highRight, across * len);
            AddWallTristrip((SWrongWayWallMesh *)w, &fade, &lowEnd, &lowRight, &highEnd, &highRight, &wall, &fade, &wall);
        }
    } else {
        AddWallTristrip((SWrongWayWallMesh *)w, &wall, &lowLeft, &lowRight, &highLeft, &highRight, &wall, &wall, &wall);
    }
}

// The node beside node `nd` of segment `rs`, in the next lane on side 1: its segment (0xFF: none) and index.
static __forceinline void NextWallNode(const CRoadSeg *rs, int nd, unsigned short &seg, unsigned short &next)
{
    seg = rs->m_track->m_nodes[nd].m_seg[1];
    next = rs->m_track->m_nodes[nd].m_next[1];
}

// The number of track slices from `idx` to `c`, the shorter way round the circuit. The differences must stay written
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

// FUNCTION: 0x001ab820 ?GatherWalls@CB3WrongWayWall@@QAEXH@Z
// The wall that keeps local player `player` from driving back, each frame (car+0x1590, from PlayerCar update 0x117870). Its anchor
// goes forward with the player's place on the road and never back; the wall stands across the whole road some way behind it.
// Within 6 slices of it the car can hit it (quad[], read by vehicle/playercarphysics.cpp); within 20 m, and not while crashing,
// it is drawn, clearer the nearer the player is. To build it: from the anchor to the outermost lane, 15 nodes back, then
// lane by lane across the road. BuildWalls adds the track's fixed wall.
void CB3WrongWayWall::GatherWalls(int player)
{
    CONV_STACK(player);
    CONV_DECLARED(CB3WrongWayWall::GatherWalls);   // must stay: its caller 0x117870 depends on it
    SWallColour fade(krHalfFrame, 0.0f, 0.0f, 0.0f);
    static SWallColour wallColour(0.5f, 0.0f, 0.0f, 1.0f);    // 0x754B30 (guard 0x754B40)
    struct { CVec4 lowLeft, lowRight, highLeft, highRight; } corners;
    CVec4 across, lowEnd, highEnd;
    quadCount = 0;
    vertCount = 0;
    CRacer *racer = &g_raceState.racerPool[player];
    CRoadSeg *rseg = racer->progress.roadSegment;
    if (rseg == 0)
        return;
    if (g_raceState.numSplits <= 0)
        return;
    // The anchor follows the player as long as he goes forward.
    int cur = racer->progress.slice;
    int prev = lastSplit;
#define WALL_ANCHOR() do { seg = rseg; node = racer->progress.roadNode; lastSplit = racer->progress.slice; } while (0)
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
    // For the distances the wall counts as standing 10 slices before the anchor.
    int wallSlice = (lastSplit + g_raceState.numSplits - 10) % g_raceState.numSplits;
    float wallDist = wallSlice == 0 ? 0.0f : g_raceState.splits[wallSlice - 1].distance;
    int slicesAway;
    if (g_raceState.pointToPoint) {
        slicesAway = racer->progress.slice - wallSlice;
    } else {
        slicesAway = SplitsAhead(racer->progress.slice, wallSlice);
    }
    if (slicesAway < 6)
        nearPlayer = true;
    else
        nearPlayer = false;
    // How far the player is from it along the track, and with that how red the wall is.
    int slice = racer->progress.slice;
    float sliceStart = slice == 0 ? 0.0f : g_raceState.splits[slice - 1].distance;
    float sliceEnd = g_raceState.splits[slice].distance;
    float trackLength = g_raceState.splits[g_raceState.numSplits - 1].distance;
    float playerDist = (sliceEnd - sliceStart) * racer->progress.sliceFrac + sliceStart;
    float dist;
    if (g_raceState.pointToPoint) {
        if (slice >= wallSlice)
            goto behind;
    } else {
        int half = g_raceState.numSplits / 2;
        if (slice >= wallSlice) {
            if (slice - wallSlice >= half)
                goto ahead;
            goto behind;
        } else if (wallSlice - slice > half) {
            goto behind;
        }
    }
ahead:                              // the wall lies ahead of the player
    if (wallDist >= playerDist)
        dist = wallDist - playerDist;
    else
        dist = trackLength + wallDist - playerDist;
    goto measured;
behind:
    if (playerDist >= wallDist)
        dist = playerDist - wallDist;
    else
        dist = playerDist + trackLength - wallDist;
measured:
    if (dist > 20.0f) {
        wallColour.w = 0.0f;
        visible = false;
    } else {
        wallColour.w = ClampFi((20.0f - dist) * 0.05f, 0.0f, 0.2f);
        visible = racer->progress.crashing == 0;
    }
    // Walk to the outermost lane on side 0 (left), then back 15 nodes.
    CRoadSeg *roadSeg = seg;
    unsigned short nodeIndex = node;
    CRoadNode *laneNode = &roadSeg->m_track->m_nodes[nodeIndex];
    unsigned short nextSeg = laneNode->m_seg[0];
    unsigned short nextNode = laneNode->m_next[0];
    while (nextSeg != 0xFF) {
        roadSeg = &g_roadSegs[nextSeg];
        nodeIndex = nextNode;
        laneNode = &roadSeg->m_track->m_nodes[nodeIndex];
        nextSeg = laneNode->m_seg[0];
        nextNode = laneNode->m_next[0];
    }
    int wallNode = nodeIndex - 15;
    if (roadSeg->m_track->m_loops) {
        wallNode += roadSeg->m_track->m_count;
        wallNode %= roadSeg->m_track->m_count;
    } else {
        unsigned short count = roadSeg->m_track->m_count;    // 16 bits: the game takes a fresh register for it (0x1ABB9B)
        wallNode = WallClampCall(wallNode, 0, count - 1);
    }
    // From there lane by lane to the right across the whole road.
    // The second walk must have an int index of its own, and the test for a node without width must be written out here
    // and again in the loop, both of whose arms look the next node up (0x1AC006, 0x1AC3F7).
    int at = (unsigned short)wallNode;
    const unsigned short *pointPair = &((const unsigned short *)roadSeg->m_track->m_points)[at * 2];
    unsigned short leftPoint = pointPair[0], rightPoint = pointPair[1];
    if (rightPoint != leftPoint)
        GatherQuad(SCrossCall(), this, roadSeg, at, leftPoint, rightPoint, wallColour, fade, corners.lowLeft, corners.lowRight,
                   corners.highLeft, corners.highRight, across, lowEnd, highEnd);
    NextWallNode(roadSeg, at, nextSeg, nextNode);
    while (nextSeg != 0xFF) {
        roadSeg = &g_roadSegs[nextSeg];
        at = nextNode;
        pointPair = &((const unsigned short *)roadSeg->m_track->m_points)[at * 2];
        leftPoint = pointPair[0], rightPoint = pointPair[1];
        if (leftPoint == rightPoint) {
            NextWallNode(roadSeg, at, nextSeg, nextNode);
        } else {
            GatherQuad(SCrossInline(), this, roadSeg, at, leftPoint, rightPoint, wallColour, fade, corners.lowLeft, corners.lowRight,
                       corners.highLeft, corners.highRight, across, lowEnd, highEnd);
            NextWallNode(roadSeg, at, nextSeg, nextNode);
        }
    }
    BuildWalls(player);
}

// FUNCTION: 0x001ac430 ?BuildWalls@CB3WrongWayWall@@QAEXH@Z
// The fixed wall across the road that two tracks have, for local player `player`: if the track section the player's
// stream is in lies in a range of g_wallSections, goes to the outermost lane at the wall's slice and
// adds two triangles for each lane from there, 30 below the road to 2020 above it. Nothing is drawn. The repeated
// code in the two arms must stay, and m_track must be read at each use.
void CB3WrongWayWall::BuildWalls(int player)
{
    CONV_STACK(player);
    struct { CVec4 p0, p1, p2, p3; } q;     // one block: the four points sit in ascending slots
    count = 0;
    CPlayerCarView *slot = player < g_numPlayers ? &g_firstPlayerCar + player : 0;
    int stream = *((signed char *)slot + 0x217);
    int lane = *((signed char *)slot + 0x216);
    int section = ReadySection(&g_worldStreams[stream], lane);
    int i;
    int want, flip;
    for (i = 0; i < 2; i++) {
        if (g_wallSections[i].key == *(const CgsID *)&g_raceState.trackIdLo) {    // one 64-bit id over two members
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
    int off = want - *(short *)rn;          // slices from the anchor to the wall; a node counts as one slice below
    unsigned char nextSeg = rn->m_seg[0];
    unsigned short nextNode = rn->m_next[0];
    while (nextSeg != 0xFF) {
        rs = &g_roadSegs[nextSeg];
        nd = nextNode;
        rn = &rs->m_track->m_nodes[nd];
        nextSeg = rn->m_seg[0];
        nextNode = rn->m_next[0];
    }
    if ((short)off) {
        int wallNode = (short)off + nd;
        if (rs->m_track->m_loops)
            wallNode = (wallNode + rs->m_track->m_count) % rs->m_track->m_count;
        else
            wallNode = WallClamp(wallNode, 0, rs->m_track->m_count - 1);
        nd = (unsigned short)wallNode;
    }
    AddWallAt(SNormaliseCall(), this, rs, nd, flip, q.p0, q.p1, q.p2, q.p3);
    rn = &rs->m_track->m_nodes[nd];
    nextSeg = rn->m_seg[1];
    nextNode = rn->m_next[1];
    while (nextSeg != 0xFF) {
        rs = &g_roadSegs[nextSeg];
        nd = nextNode;
        AddWallAt(SNormaliseInline(), this, rs, nd, flip, q.p0, q.p1, q.p2, q.p3);
        rn = &rs->m_track->m_nodes[nd];
        nextSeg = rn->m_seg[1];
        nextNode = rn->m_next[1];
    }
}
extern unsigned char g_globeTexturedPass;              // 0x004A1D2B
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x1D7D50
void SetBlendMode(int mode);                                // 0x43D40 (mode=EAX), render/shadow.cpp

// FUNCTION: 0x001acd20
// Draws the red, half transparent wall behind the player while the player is near it (GatherWalls).
void RenderWrongWayWall(CB3WrongWayWall *walls)
{
    CB3WrongWayWall *buffer = walls;
    if (buffer->visible && buffer->vertCount > 0) {
        BeginSimpleDraw();
        BindDrawTexture(0);
        SetBlendMode(0);
        g_globeTexturedPass = 0;
        RwXbSetRenderState(0x93, 0);        // D3DRS_CULLMODE: both sides are drawn
        RwXbSetRenderState(0x40, 0);        // D3DRS_ZWRITEENABLE
        int vertexCount = buffer->vertCount;
        D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);   // 0x34F8F0 (reg=ECX, data=EDX)
        RwXbDrawWithState(5, vertexCount, (int)buffer->vertices, 0x20);     // D3DPT_TRIANGLELIST
        ResetAlphaBlend();
    }
}

extern CInstancedMesh g_instancedMesh;              // 0x00549E50

// The draws of instanced meshes (render/meshinstances): 0x3A840 for plain meshes, 0x3AAD0 for spinning ones and type 9.
void __stdcall DrawMeshInstances(CInstancedMesh *lv, char count, const float *m, char all);   // 0x3A840
void __stdcall DrawMeshInstancesLit(char count, const float *m, CInstancedMesh *lv, char all); // 0x3AAD0 (count=AL, m=ECX, lv/all on the stack, ret 8)

static __forceinline void DrawCrashProp(const CMatrix *mat)
{
    if (!g_instancedMesh.hasMatrix && *g_instancedMesh.type != 9)
        DrawMeshInstances(&g_instancedMesh, 1, (const float *)mat, 0);
    else
        DrawMeshInstancesLit(1, (const float *)mat, &g_instancedMesh, 0);
}

// CInstancedMesh::Setup (0x3A740) without the spin, as the game expands it here.
static __forceinline void SetupVolume(CInstancedMesh &lv, void *vb, int mode, float nearSq, float farSq, bool rotate,
                                      const SMeshBox &box, int *type)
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
// Called per cube face by 0x3FA20 (render/viewrender.cpp). Culls the blocks against the face frustum, leaves
// alpha out of the colour writes (state 0x43 = 0x10101) and sets stage 0 to linear filters (3/4 = 2) and the nearest mipmap (5 = 1),
// then draws the coarser meshes of the track (the second block row, DrawMeshPartsB) if m_cubeTrackMeshesOn, and the scenery that is
// drawn many times if m_meshInstancesOn: for each kind with MATERIAL_SLOT2 its mesh, up to half its far distance, at all places in
// the visible sections at most 2 away. See RenderStreamCube below.

// FUNCTION: 0x001ace00
// The crash props: per type of instanced mesh of the stream, the props still standing in the 17 linked
// sections (state 2 = knocked loose, drawn as an object) and the loose ones. None are drawn in
// Road Rage. numLinks, base, offs: the number of linked sections, the first one, the others from it.
void SCrashPropTable::Draw(char numLinks, short base, const signed char *offs)
{
    CONV_ALIGN16_OBJ();
    CB3StageLogic *mode = g_session->mode;
    SStreamIndex *index = g_streamIndex;
    bool skip = mode && mode->IsRoadRage();     // must be a named bool
    if (skip)
        return;
    for (int t = 0; t < typeCount; t++) {
#define PROP_REC (&((CStaticWorld *)index)->propKinds[t])    // written out at each use
        SetupVolume(g_instancedMesh, &PROP_REC->meshes[0], 0, PROP_REC->nearDistance * PROP_REC->nearDistance,
                    PROP_REC->farDistance * PROP_REC->farDistance, false, *(const SMeshBox *)PROP_REC->box,
                    &((CStaticWorld *)index)->instances[PROP_REC->meshMaterial[0]].type);
#undef PROP_REC
        if (*g_instancedMesh.type == 9)
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)g_instancedMesh.vertexBuffer, 0x18);
        else
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)g_instancedMesh.vertexBuffer, 0x14);
        for (int k = 0; k < numLinks; k++) {
            short sec = (short)(offs[k] + base);
            if (sec < 0)
                sec += index->m_numSections;
            sec %= index->m_numSections;
            for (short e = 0; e < counts[sec][t]; e++) {
                if (lists[sec][t][e].state != PROPSTATE_GONE)
                    DrawCrashProp(&mats[lists[sec][t][e].matrix]);
            }
        }
        for (short e = 0; e < looseCount; e++) {
            if (loose[e].type != t || loose[e].state == PROPSTATE_GONE)
                continue;
            DrawCrashProp(&mats[loose[e].matrix]);
        }
    }
}

// Only for the linker, which drops the array: the compiler must see that the address of g_effectTarget is taken.
__declspec(selectany) void *volatile g_linkEscapeEntityMgr[] = { &g_effectTarget };

// RenderWare/XDK helpers outside LTCG (cdecl).
int  FrustumTest(void *frustum, const void *corners);       // 0x1B23F0 the frustum at g_graphicsManager+0x680 vs 8 corners
extern "C" void LightDraw(int a, int b, int c);             // 0x1D7D10 draws: the kind of primitive, how many vertices, the indices

// The geometry block in the middle of the ring, and the one of the section the racer is in (CWorldStream::Link).
#define CurGeometry(stream)   ((SStreamGeometry *)(stream)->m_curGeometry)
#define AheadGeometry(stream) ((SStreamGeometry *)(stream)->m_wantedGeometry)

static __forceinline void *Frustum()
{
    return g_graphicsManager.m_viewFrustum;
}

// FUNCTION: 0x001ad050
// Draws all parts of a mesh group if the frustum sees its box.
void CMeshRenderer::RenderGroup(CMeshGroup *group)
{
    CBoxCorners box;
    box.Build((const CBoxBasis *)group);
    if (FrustumTest(Frustum(), &box)) {
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&group->batch, 0x1C);
        for (int i = 0; i < group->batch.numParts; i++) {
            CMeshPart *part = &group->batch.parts[i];
            short idx = ((short *)group->data)[i];
            g_instancedMesh.SetType(&world->instances[idx].type);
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
// The stream's water; `height` is that of its surface. Frustum-tests the water groups (one bit each), draws the visible
// ones with the mirrored sky (SetMirroredSkyPassStates), then the reflected groups upside down (ReflectView at that height), then the
// visible water again with its waves (SetWaterPassStates) and the type's UV scroll in VS constant 0x63. The type's flags at +0x24 are a
// 16-bit word.
void CMeshRenderer::RenderWater(float height, CMeshGroupList *list, CMeshGroupList *refl)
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
    SetMirroredSkyPassStates();
    for (i = 0; i < list->count; i++) {
        if (mask & (1u << i)) {
            CMeshGroup *g = &list->groups[i];
            CMeshPart *part = g->batch.parts;
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&g->batch, 0x1C);
            LightDraw(part->primitive, part->count, (int)part->data);
        }
    }
    if (refl) {
        g_graphicsManager.ReflectView(height);
        for (i = 0; i < refl->count; i++)
            RenderReflGroup(&g_meshRenderer, &refl->groups[i]);
        EndReflectView(&g_graphicsManager);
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
// Draws the garage's mesh groups of the lists that belong to `mode` (EGarageLists), except those with shader type 2.
void __stdcall DrawTrackMeshLists(CMeshRenderer *renderer, int mode)
{
    Render_Begin();
    int first, last;
    switch (mode) {
    case GARAGELISTS_BEFORE_CAR:
        first = 0;
        last = renderer->world->firstListMode1;
        break;
    case GARAGELISTS_AFTER_CAR:
        first = renderer->world->firstListMode1;
        last = renderer->world->firstListMode2;
        break;
    default:
        first = renderer->world->firstListMode2;
        last = renderer->world->numGroupLists;
        break;
    }
    for (int i = first; i < last; i++) {
        CMeshGroupList *list = &renderer->world->groupLists[i];
        for (int g = 0; g < list->count; g++) {
            CMeshGroup *group = &list->groups[g];
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&group->batch, 0x1C);
            for (int k = 0; k < group->batch.numParts; k++) {
                CMeshPart *part = &group->batch.parts[k];
                short idx = ((short *)group->data)[k];
                int *type = &renderer->world->instances[idx].type;
                if (*type != 2) {
                    g_instancedMesh.SetTypeB(type);
                    LightDraw(part->primitive, part->count, (int)part->data);
                }
            }
        }
    }
    ResetTrackPassStates();
}

// FUNCTION: 0x001ad4a0
// The ring slot (0..m_numB-1) of the lighting block containing pos, searched over the nine slots
// around that of the stream's racer (m_lightSlot), or -1.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    if (!stream->m_ringsLoaded)               // set while both rings are loaded
        return -1;
    int first = stream->m_lightSlot - 4;
    if (first < 0)
        first += stream->m_numB;
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = stream->m_numB;
        int i = first;
        do {
            slot = i % n;
            if (BlockContains((const SBlockBounds *)stream->m_blocksB[slot]->bounds, pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}

// FUNCTION: 0x001ad510
// Draws the mesh parts of near block `link` (first row) that have material `material` of the current geometry block and that
// the frustum sees; `all`: without the test. The parts of one material are chained.
void __stdcall DrawMeshPartsA(CWorldStream *ws, int link, int material, bool all)
{
    bool started = false;
    signed char partIndex = CurGeometry(ws)->links[link].firstRowParts[material];
    while (partIndex >= 0) {
        CMeshPart *part = &((CMeshBatch *)ws->m_near[0][link]->geometry)->parts[partIndex];
        if (all || FrustumTest(Frustum(), part)) {
            if (!started) {
                short idx = CurGeometry(ws)->materials[material];
                g_instancedMesh.SetType(&((CStaticWorld *)g_streamIndex)->instances[idx].type);
                started = true;
            }
            LightDraw(part->primitive, part->count, (int)part->data);
        }
        partIndex = part->next;
    }
}

// FUNCTION: 0x001ad5e0
// The same for the near blocks of the second row, with SetTypeB.
void __stdcall DrawMeshPartsB(CWorldStream *ws, int link, int material, bool all)
{
    bool started = false;
    signed char partIndex = CurGeometry(ws)->links[link].secondRowParts[material];
    while (partIndex >= 0) {
        CMeshPart *part = &((CMeshBatch *)ws->m_near[1][link]->geometry)->parts[partIndex];
        if (all || FrustumTest(Frustum(), part)) {
            if (!started) {
                short idx = CurGeometry(ws)->materials[material];
                g_instancedMesh.SetTypeB(&((CStaticWorld *)g_streamIndex)->instances[idx].type);
                started = true;
            }
            LightDraw(part->primitive, part->count, (int)part->data);
        }
        partIndex = part->next;
    }
}

// FUNCTION: 0x001ad6b0
// Clears the 17 visibility flags (m_visible) and sets bits 0-1 of each from the frustum test of the bounding box of its block in the
// first row (m_near[0]); this=EAX.
void WorldStream_CullBlocks(void *self)
{
    unsigned short *flags = ((CWorldStream *)self)->m_visible;
    memset(flags, 0, 17 * sizeof(unsigned short));
    SStreamBlock **blocks = ((CWorldStream *)self)->m_near[0];
    for (int n = 17; n != 0; n--, blocks++, flags++) {
        SStreamBlock *block = *blocks;
        if (block) {
            const CVec4 *corners = (const CVec4 *)block->corners;
            CVec4 off;                      // up from the lower corners to the upper ones
            off.v = _mm_setzero_ps();
            off.y = block->corners[0][3];
            CVec4 boxCorners[8];
            CVec4 low0, low1, low2, low3;
            low0 = corners[0];
            low1 = corners[1];
            low2 = corners[2];
            low3 = corners[3];
            boxCorners[0] = low0;
            boxCorners[1] = low1;
            boxCorners[2] = low2;
            boxCorners[3] = low3;
            boxCorners[4] = Vec4Add(low0, off);
            boxCorners[5] = Vec4Add(low1, off);
            boxCorners[6] = Vec4Add(low2, off);
            boxCorners[7] = Vec4Add(low3, off);
            int vis = FrustumTest(Frustum(), boxCorners);
            *flags = (*flags & 0xFFFC) | vis;
        } else {
            *(unsigned char *)flags &= 0xFC;
        }
    }
}

// ---- 0x1AD7A0: the track's lit stream ----
// Culls the 17 stream blocks (WorldStream_CullBlocks), then for every visible block binds its vertex buffer and draws its opaque
// mesh parts, chained by material (DrawMeshPartsA), with anisotropic filtering; then the 8 near mesh-group lists (RenderGroup) and
// the water (RenderWater).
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
    if (!stream->m_ringsLoaded)
        return;
    WorldStream_CullBlocks(stream);
    Render_Begin();
    RwXbSetStageState(0, 3, 3);
    RwXbSetStageState(0, 4, 3);
    RwXbSetStageState(0, 8, 4);
    for (int j = 0; j < 17; j++) {
        int vis = (unsigned char)stream->m_visible[j] & 3;
        if (vis && g_graphicsManager.m_trackMeshesOn) {
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)stream->m_near[0][j]->geometry, 0x1C);
            for (int i = 0; i < CurGeometry(stream)->numOpaque; i++)
                DrawMeshPartsA(stream, j, i, vis == 2);
        }
    }
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    for (int k = 0; k < 8; k++) {
        signed char c = AheadGeometry(stream)->meshLists[k];
        if (c >= 0 && g_graphicsManager.m_drawWorld) {
            CMeshGroupList *list = &index->groupLists[c];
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
                reflected = &index->reflectedLists[block->reflectedList];
            float height = StreamWaterHeight(CurGeometry(stream));
            g_meshRenderer.RenderWater(height, &index->waterLists[water], reflected);
        }
    }
    ResetTrackPassStates();
}

static __forceinline void DrawInstanceBlock(char count, const float *m, bool all)
{
    if (!g_instancedMesh.hasMatrix && *g_instancedMesh.type != 9)
        DrawMeshInstances(&g_instancedMesh, count, m, all);
    else
        DrawMeshInstancesLit(count, m, &g_instancedMesh, all);
}

// A row-2 block of the stream (m_near[2], which is SStreamBlock::m_table): the instance count and the matrices of each type of
// instanced mesh. Always read through the full expression: the game loads the block pointer and the count again for the call's arguments.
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
    if (!stream->m_ringsLoaded)
        return;
    WorldStream_CullBlocks(stream);
    Render_Begin();
    RwXbSetRenderState(0x43, 0x10101);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    RwXbSetStageState(0, 5, 1);
    if (g_graphicsManager.m_cubeTrackMeshesOn) {
        for (int j = 0; j < 17; j++) {
            int vis = (unsigned char)stream->m_visible[j] & 3;
            if (!vis)
                continue;
            SStreamBlock *block = stream->m_near[1][j];
            if (!block)
                continue;
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)block->geometry, 0x1C);
            for (int i = 0; i < CurGeometry(stream)->numMaterials; i++)
                DrawMeshPartsB(stream, j, i, vis == 2);
        }
    }
    if (g_graphicsManager.m_meshInstancesOn) {
        for (int i = 0; i < index->numSceneryKinds; i++) {
#define CUBE_REC (&index->sceneryKinds[i])   // re-read: the game reloads the table pointer each use
            bool rotate = false;
            float spin = 0.0f;
            if (CUBE_REC->flagsWord & MATERIAL_SPINS) {
                rotate = true;
                spin = CUBE_REC->spin;
            }
            if (CUBE_REC->flagsWord & MATERIAL_SLOT2) {
                g_instancedMesh.Setup(&CUBE_REC->meshes[2], 0, *(const SMeshBox *)CUBE_REC->box,
                                    &index->instances[CUBE_REC->meshMaterial[2]].type,
                                    CUBE_REC->nearDistance * CUBE_REC->nearDistance,
                                    CUBE_REC->farDistance * CUBE_REC->farDistance * 0.25f, spin, rotate);
                DrawCubeBlocks(stream, i);
            }
#undef CUBE_REC
        }
    }
    ResetTrackPassStates();
}

// ---- 0x1ADD60: the stream's second pass (blended materials and scenery) ----
// The mesh parts with blended materials (from numOpaque to numMaterials) of every visible block, from block 16 down to 0; then the
// instanced scenery: per type (sceneryKinds) set up its near mesh (and its far one with MATERIAL_SLOT1) and draw the instances of every
// visible row-2 block: forward when the material has STATIC_MATERIAL_ASCENDING, else from block 16 down; then the crash props. Each
// of the three has its switch in g_graphicsManager.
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
// The blended mesh parts, the instanced scenery and the crash props of the stream's second pass; see above.
// ONLY-MATCHING: the two equal arms on `index`, and only the first record address in a local (`rec`).
void __stdcall RenderStreamDecals(CWorldStream *stream)
{
    CStaticWorld *index = (CStaticWorld *)g_streamIndex;
    if (!stream->m_ringsLoaded)
        return;
    Render_Begin();
    for (int j = 16; j >= 0; j--) {
        int vis = (unsigned char)stream->m_visible[j] & 3;
        if (vis && g_graphicsManager.m_trackMeshesOn) {
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)stream->m_near[0][j]->geometry, 0x1C);
            for (int i = CurGeometry(stream)->numOpaque;
                 i < CurGeometry(stream)->numMaterials; i++)
                DrawMeshPartsA(stream, j, i, vis == 2);
        }
    }
    if (g_graphicsManager.m_sceneryOn) {
        for (int i = 0; i < index->numSceneryKinds; i++) {
#define DECAL_REC (&index->sceneryKinds[i])   // re-read: the game reloads the table pointer each use
            CSceneryKind *rec = DECAL_REC;
            short material = rec->meshMaterial[0];
            bool rotate = false;
            float spin = 0.0f;
            if (DECAL_REC->flags & MATERIAL_SPINS) {
                rotate = true;
                spin = DECAL_REC->spin;
            }
            // matching: equal arms, see the note above
            g_instancedMesh.Setup(&DECAL_REC->meshes[0], (index ? (int)DECAL_REC->flagsSigned
                                                             : (int)DECAL_REC->flagsSigned) & MATERIAL_SLOT1,
                                *(const SMeshBox *)DECAL_REC->box, &index->instances[material].type,
                                DECAL_REC->nearDistance * DECAL_REC->nearDistance,
                                DECAL_REC->farDistance * DECAL_REC->farDistance, spin, rotate);
            DrawTypeBlocks(stream, i, index, material);
            if (DECAL_REC->flags & MATERIAL_SLOT1) {
                material = DECAL_REC->meshMaterial[1];
                g_instancedMesh.Setup(&DECAL_REC->meshes[1], 2, *(const SMeshBox *)DECAL_REC->box,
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
    ResetTrackPassStates();
}

// Draws a list of meshes of the current section after everything else of the track: not while the view's player crashes, in a
// replay or during the intro of a crash mode.
// FUNCTION: 0x001ae200 ?RenderBlurredSection@@YAXPAX@Z
void RenderBlurredSection(void *task)
{
    CWorldStream *stream = (CWorldStream *)task;
    if (!stream->m_ringsLoaded)
        return;
    CStaticWorld *index = (CStaticWorld *)g_streamIndex;
    if (AheadGeometry(stream)->blurredList < 0)
        return;
    if (g_graphicsManager.m_drawBlurredWorld
        && !g_raceState.racerPool[stream->m_owner].progress.crashing
        && !g_replayPlaying
        && (!g_game.IsCrashMode()
            || !g_session->mode->IsCrashIntroPlaying())) {
        Render_Begin();
        CMeshGroupList *list = &index->blurredLists[AheadGeometry(stream)->blurredList];
        g_meshRenderer.RenderList(list);
        ResetTrackPassStates();
    }
}

// FUNCTION: 0x001ae2a0 ?RenderOneView@CB3World@@QAEXXZ
// Draws the frame of a game with one view: of player 0, or of player 1 when that one has the whole screen (m_splitMode, SetView).
// Marks all racers visible for the next frame.
void CB3World::RenderOneView()
{
    if (!g_graphicsManager.m_splitMode)
        RenderWorldView(this, 0);
    else
        RenderWorldView(this, 1);
    SEntityLayout *w = WorldMembers(this);
    for (int i = 0; i < w->m_numRacers; i++)
        RacerOf(w->m_racers[i])->progress.visible = true;
}

// Draws both halves of a split screen (caller: app/splitscreenstage.cpp) and marks all racers visible for the next frame.
// FUNCTION: 0x001ae2f0 ?RenderTwoPlayer@CB3World@@QAEXXZ
void CB3World::RenderTwoPlayer()
{
    RenderWorldView(this, false);
    RenderWorldView(this, true);
    SEntityLayout *w = WorldMembers(this);
    for (int i = 0; i < w->m_numRacers; i++)
        RacerOf(w->m_racers[i])->progress.visible = true;
}
#define g_carShadowView IN_OBJECT(g_environment, 0x640, CCarShadowView *)    // 0x0060E680
bool BlurSetup(int player, SBlurParams *p);                         // 0x459C0 (blursetup.cpp)
void DrawSunFlare();                                                  // 0x33740 (lensflare.cpp)
void __stdcall DrawTrafficValues(void *arg);                           // 0x18EE10 (cartags.cpp)
void PushEffectTarget();                                           // 0x00032810 (skydome.cpp)
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (environment.cpp)
extern int g_skyBackdropTex;                                               // 0x0045BC10 (texture pointer)
extern D3DSurface *g_effectSavedDepth;                              // 0x004A1D0C
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view);               // 0x0017F7E0 (render/lensflare.cpp)
void __stdcall DrawRacePositions(CB3RacePosition *results, int view);     // 0x0018EA50 (view=EAX; cartags.cpp)
extern "C" void *g_rwXbStageTexture[4];                            // 0x0075DB70

static inline void Mvp_ViewComposite(const float *view) { g_graphicsManager.CompositeView(view); }
void DrawScreenBlur(const SBlurParams *blur);                       // 0x000461C0 (blur=EAX; zoomblur.cpp)
void DrawScreenBlur2(const SBlurParams *blur);                      // 0x000474D0 (blur=EDI; zoomblur.cpp)

// ONLY-MATCHING: this call and the next must stand in functions of their own.
static __forceinline void PrepareDrawStreamLit(CWorldStream *stream)
{
    RenderTrackStream(stream);
}

// The sky, drawn after the scene (DrawSkyDome 0x32580).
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

static __forceinline bool IsCrashSetup2P(CStageBase *session)
{
    return session && session == &g_splitScreenStage;
}

// FUNCTION: 0x001ae340 RenderWorldView
// Draws the whole 3D picture of view `flag`: the environment cube of its car, water and reflections, the track, the cars,
// traffic, effects, sun flare and glow, then the blur of the finished picture. No object aligned to 16 bytes may be a
// local here.
void __stdcall RenderWorldView(CB3World *mgr, int flag)
{
    SEntityLayout *w = WorldMembers(mgr);
    // ONLY-MATCHING: the world moved on by `flag` cars, so that its m_playerCars[0] is the car of this view; a pointer to the
    // car itself adds the table's offset too early.
    SEntityLayout *ownWorld = (SEntityLayout *)((char *)w + flag * (int)sizeof(CB3PlayerCar));
    CWorldStream *stream = &w->m_streams[flag];

    stream->Link();
    g_environment.m_entry = flag;
    g_environment.RenderBackdropTexture();
    // 0x3FA20 renders the six faces of the environment cube map from the player's car when a track is
    // loaded, and always ends by restoring the back buffer.
    RenderEnvCube(&g_graphicsManager, &RacerOf(&w->m_playerCars[flag])->Position(), flag);
    // The mirrored sky for the water, into a texture.
    g_graphicsManager.StartView(flag + 1);
    g_graphicsManager.PushRenderTarget(1);
    PrepareReflect(stream);
    g_environment.DrawEffectsAndFlare();
    EndReflectView(&g_graphicsManager);
    D3DDevice_SetRenderTarget(g_graphicsManager.m_savedRenderTarget, g_graphicsManager.m_savedDepthStencil);
    D3DDevice_SetViewport((D3DVIEWPORT8 *)g_graphicsManager.m_viewport);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedRenderTarget);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedDepthStencil);
    g_graphicsManager.m_savedRenderTarget = 0;
    g_graphicsManager.m_savedDepthStencil = 0;
    // Clear depth and stencil, once also the colours, then the scene.
    DWORD clearFlags = 3;
    if (g_graphicsManager.m_feClearedFlag) {
        clearFlags = 0xF3;
        g_graphicsManager.m_feClearedFlag = false;
    }
    D3DDevice_Clear(0, 0, clearFlags, 0, 1.0f, 0);
    PrepareDrawStreamLit(stream);
    EnvDrawEffect();
    g_effectsManager.ResetAnchor();
    if (w->m_streams[flag].m_ringsLoaded)
        RenderTraffic(&w->m_traffic, flag);
    RenderWorldRaceCars(mgr, flag, flag);
    g_effectsManager.ClearLists();
    RenderStreamDecals((CWorldStream *)stream);
    DrawBlobShadows(&g_carShadowView, flag);
    CB3EffectsManager *fx = &g_effectsManager;
    fx->Render(flag);
    CoronaFxDraw(fx, flag);
    w->m_event.DrawMarkers(flag);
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
    // Signs over the cars, the wall behind the player.
    if (!w->m_replayPlaying && g_graphicsManager.m_viewHasWorld) {
        if (g_game.IsCrashMode())
            w->m_crashScore.Render();
        else
            DrawRacePositions(&w->m_racePosition, flag);
    }
    CB3StageLogic *mode = g_session->mode;
    if (mode && mode->DisplayDollarValuesAboveTraffic())
        DrawTrafficValues(&w->m_racePosition);
    if (flag < g_numPlayers) {
        CPlayerCarView *slot = &g_firstPlayerCar + flag;
        if (slot)
            RenderWrongWayWall((CB3WrongWayWall *)((CVehicle *)slot)->m_wallQuads);
    }
    // The sun flare, the glow and the blur.
    g_environment.SpawnSunFlare();
    g_app.DrawDebug();
    if (g_game.pausedBy == -1)
        RenderBloom(&g_graphicsManager, ((SBlurView *)g_graphicsManager.m_currentBlurView)->bloom,
                    *(unsigned char *)&g_playerFlows[flag].m_cutThisFrame);
    g_environment.TestSunForView();
    // DrawSunFlare (0x33740): the sun-flare quads.
    if (g_environment.m_loaded && g_environment.m_hasFlare)
        DrawSunFlare();
    g_environment.m_entry = -1;
    g_graphicsManager.CompositeView(((SBlurView *)g_graphicsManager.m_currentBlurView)->bloom);
    if (BlurSetup(flag, &((SBlurView *)g_graphicsManager.m_currentBlurView)->blur)) {
        // 0x1AE629-0x1AE698: leaves the blur out in a crash mode of two players after its intro, but only when the session is
        // also g_carViewer, which it then cannot be: the test never has an effect.
        if (!(IsCrashSetup2P(g_session) && g_game.IsCrashMode() && !g_session->mode->IsCrashIntroPlaying() &&
              g_session == &g_carViewer)) {
            const SBlurParams *blur = &((SBlurView *)g_graphicsManager.m_currentBlurView)->blur;
            if (g_graphicsManager.m_screenBlurOn && g_session != &g_splitScreenStage) {
                DrawScreenBlur(blur);
                DrawScreenBlur2(blur);
            }
        }
    } else if (!RacerOf(&ownWorld->m_playerCars[0])->progress.crashing && g_session != &g_carViewer) {
        DrawSpeedBlur((SBlurView *)g_graphicsManager.m_currentBlurView);
    }
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
    RestoreBackBuffer(&g_graphicsManager);
}

// ---- 0x1AE6F0: the 3D picture of the car-select screens ----
// Called every frame by CB3FrontEnd::Render (0x14D20) while a screen that shows a car is up (g_screenMgr.m_carSelect,
// m_myBurnoutRewardsCar, m_carAward, or m_awardPresentation if flagged). It is RenderWorldView for view 0 with no world
// stream: the environment cube map from the lobby car (0x3FEE0), the garage scene (g_meshRenderer's mesh lists,
// 0x1AD350 modes 0/1/2), and the selected car (entity `cursor`, -1 for none) drawn twice: first mirrored in y with
// the reflection light set (the reflective floor), then upright with the main set, around BeginVehicleRendering. Ends
// with the same bloom and composite steps as RenderWorldView. The light constants are the original's floats at 0x3B1900.
static __forceinline void SetLobbyLight(CRacer *car, bool mirror)
{
    float *l = ((SCarDefinition *)car->matrix)->light;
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

// CGraphicsManager::StartView(1) 0x3D9E0 and its BeginView(1) 0x2F330, which the game expands in 0x1AE6F0 (0x1AE73C-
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
    g_graphicsManager.m_currentBlurView = gm->m_blurViews[0];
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
// Turns the car upside down in place: its height and the y of its up axis.
static __forceinline void FlipLobbyCar(CRacer *car)
{
    // ONLY-MATCHING: through the plain floats, or the store of `visible` before the call moves.
    car->matrix[13] = 0.0f - car->matrix[13];
    car->matrix[5] = 0.0f - car->matrix[5];
}
extern SReflectionConsts g_reflectionTune;                                        // 0x004D6FE0 (render/viewsetup.cpp)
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
    SEntityLayout *w = WorldMembers(mgr);

    g_environment.m_entry = 0;
    g_environment.RenderBackdropTexture();
    if (cursor >= 0)
        RenderLobbyCube(&g_graphicsManager, &((SCarDefinition *)RacerOf(w->m_racers[cursor])->matrix)->m.row[3]);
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
    EndReflectView(view);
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
    DrawTrackMeshLists(&w->TrackRenderer(), GARAGELISTS_BEFORE_CAR);
    EnvDrawEffect();
    g_effectsManager.ResetAnchor();
    BeginVehicleRendering((SModelDrawState *)g_modelDrawState);
    if (cursor >= 0) {
        CRacer *car = RacerOf(w->m_racers[cursor]);
        SetLobbyLight(car, true);
        ((SCarDefinition *)car->matrix)->visible = SPHERETEST_CROSSING;
        FlipLobbyCar(car);
        g_reflectionTune.cullCCW = 1;         // the mirrored car's faces turn the other way
        DrawModel((CRacer *)car);
        // ONLY-MATCHING: a store to the plain member moves down between the light's stores.
        ((unsigned char *)&g_reflectionTune)[offsetof(SReflectionConsts, cullCCW)] = 0;
        SetLobbyLight(car, false);
        FlipLobbyCar(car);
        DrawModel((CRacer *)car);
    }
    EndVehicleRendering();
    g_effectsManager.ClearLists();
    DrawTrackMeshLists(&w->TrackRenderer(), GARAGELISTS_AFTER_CAR);
    DrawTrackMeshLists(&w->TrackRenderer(), GARAGELISTS_LAST);
    if (cursor >= 0)
        DrawCarShadow(&g_carShadowView, cursor);
    g_environment.SpawnSunFlare();
    if (g_game.pausedBy == -1)
        LobbyBloom(&g_graphicsManager, ((SBlurView *)g_graphicsManager.m_currentBlurView)->bloom,
                   *(unsigned char *)&g_playerFlows[0].m_cutThisFrame);
    g_environment.TestSunForView();
    if (g_environment.m_loaded && g_environment.m_hasFlare)
        DrawSunFlare();
    g_environment.m_entry = -1;
    Mvp_ViewComposite(((SBlurView *)g_graphicsManager.m_currentBlurView)->bloom);
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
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
char g_skyDomeUpperIndices[2688];                                     // 0x0045BC18
char g_skyDomeLowerIndices[2688];                                     // 0x0045C698
int g_skyDomeIndexCount;                                            // 0x0045D120
int g_45D124;                                            // 0x0045D124
extern CB3World g_world;                                 // 0x0060EA00 (b3world.cpp)
#define g_netWorldMin IN_OBJECT(g_world, 0x144360, CVec4 *)  // 0x00752D60
#define g_netWorldMax IN_OBJECT(g_world, 0x144370, CVec4 *)  // 0x00752D70
#define g_aftermathTint IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81
// ==== end of data ====
