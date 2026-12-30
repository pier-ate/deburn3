// The flying sparks (CTrailSparkType, CTrailSparkPool; the PS2 version's B3TrailSystem.cpp and CB3TrailRenderer): six types in
// CB3EffectsManager::sparkTypes; type 0 gets those of SpawnSparkBurst. They are drawn as lines, as seen through the last camera
// positions. render/trails.h explains the older words in some names. The settings of the types are g_trailSparkDefs (trailstyles.cpp).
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
#include <xtl.h>
#include "core/defs.h"
#include "core/random.h"
#include "rw/rwcore.h"
#include <stddef.h>
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
#include "render/trails.h"
#include "core/conv.h"
#include "core/ftoi.h"
#include "core/vec2.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "vehicle/collisionhull.h"     // Vec4Min
#include "core/inobject.h"
#include "game/gameobj.h"
#include "fx/effectsmanager.h"
#include "game/b3game.h"
#include "core/normaliseone.h"
#include "render/trailcamhist.h"        // g_trailCamHist (0x17EE00 uses it too)

// The file's own constants, in the game's order (0x386EF0). The game reads 2/3 from here, in this file's
// functions and in others, and 1/96 (BeginTrailParticles 0x38200); for the rest no reader is known and the names only number them.
const float krTrailFileValue1        = 1.0f;
const float krTwoThirds              = 2.0f / 3.0f;      // 0x00386EF4 (the code reads kTwoThirds of core/pooldata.cpp instead: the compiler must not see its value)
extern const float g_k386EF8         = 1.0f / 96.0f;     // 0x00386EF8 the least time between two entries of the camera history (render/trailcamhist.h)
extern const float k386EFC           = 0.5f;             // 0x00386EFC nothing reads it
const float krTrailFileValue5        = -3.0f;
const float krTrailFileValue6        = 3.0f;
const float krTrailFileValue7        = 64.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants71(float r)
{
    return r * krTrailFileValue1 + r * krTwoThirds + r * krTrailFileValue5 + r * krTrailFileValue6 + r * krTrailFileValue7;
}

// Per view a history of 18 camera matrices (g_graphicsManager.m_viewMatrix) with the time each was taken. BeginTrailParticles shifts it
// every 1/96 s; DrawLightTrails draws each spark as quads between its places at two times of the history, each seen through that time's
// camera, so that it looks like a line drawn by its movement.
const CVec4 g_trailZeroVec;                              // 0x00549280 BeginTrailParticles multiplies the camera's third row with it
STrailCamHist g_trailCamHist[2][18];                     // 0x005492B0

static bool s_trailCrashing;                             // 0x0045D192
void *g_trailBuffer;                                     // 0x0045D194
static int  s_trailView;                                 // 0x0045D198
CRandom g_trailRng;                                      // 0x0045D1A0 (the PS2 version's B3TrailSystem.cpp has it as gRandom)

// The trail memory's bump allocator (16-byte aligned start), inlined four times into CTrailSparkPool::Init.
// It must work on the global itself, not on a local cursor.
static __forceinline CTrailSparkGroup *AllocTrailGroups(int bytes)
{
    g_trailMemoryUsed = (g_trailMemoryUsed + 15) & ~15;
    CTrailSparkGroup *groups = (CTrailSparkGroup *)(g_trailMemory + g_trailMemoryUsed);
    g_trailMemoryUsed += bytes;
    return groups;
}

// FUNCTION: 0x00036250
// Splits the type's budget of sparks over the four rings, in proportion to how long each ring's sparks live (rounded up to
// whole groups), and carves each ring's groups out of the shared trail memory, 16-byte aligned. The four rings must stay written out: a loop is
// not unrolled.
void CTrailSparkPool::Init(bool big, const CTrailSparkDef *def)
{
    float points = big ? (0.6666667f * def->pointsBig) : def->points;
    if (1.0f > points) {
        current = -1;
        memset(ring, 0, sizeof (ring));
        return;
    }
    float total = def->life[3];
    total += def->life[1];
    total += def->life[0];
    total += def->life[2];
    float scale = points / total;
    ring[0].count = ((int)(def->life[0] * scale) + 3) & ~3;
    ring[1].count = ((int)(def->life[1] * scale) + 3) & ~3;
    ring[2].count = ((int)(scale * def->life[2]) + 3) & ~3;
    ring[3].count = ((int)(def->life[3] * scale) + 3) & ~3;
    ring[0].groups = AllocTrailGroups(ring[0].count / 4 * sizeof (CTrailSparkGroup));
    ring[1].groups = AllocTrailGroups(ring[1].count / 4 * sizeof (CTrailSparkGroup));
    ring[2].groups = AllocTrailGroups(ring[2].count / 4 * sizeof (CTrailSparkGroup));
    ring[3].groups = AllocTrailGroups(ring[3].count / 4 * sizeof (CTrailSparkGroup));
    ring[0].life = def->life[0];
    ring[1].life = def->life[1];
    ring[2].life = def->life[2];
    ring[3].life = def->life[3];
}

// FUNCTION: 0x000363c0
// Marks every point unused and rewinds the rings.
void CTrailSparkPool::Clear()
{
    for (int r = 0; r < 4; r++) {
        for (int g = 0; g < ring[r].count / 4; g++) {
            ring[r].groups[g].time[0] = -9999.0f;
            ring[r].groups[g].time[1] = -9999.0f;
            ring[r].groups[g].time[2] = -9999.0f;
            ring[r].groups[g].time[3] = -9999.0f;
        }
        ring[r].next = 0;
    }
    current = 0;
}

static inline CVec4 ToVec4(float x, float y, float z, float w)
{
    CVec4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

// FUNCTION: 0x00036450
// Sets up a type of spark from entry `trailType` of g_trailSparkDefs: its two pools and its colours, scaled from 1 to 128.
void CTrailSparkType::Init(int trailType)
{
    def = &g_trailSparkDefs[trailType];
    pools[0].Init(false, def);
    pools[1].Init(true, def);
    colour[0] = ToVec4(def->colour[0][0], def->colour[0][1], def->colour[0][2], def->colour[0][3]) * k128;
    colour[1] = ToVec4(def->colour[1][0], def->colour[1][1], def->colour[1][2], def->colour[1][3]) * k128;
    colour[2] = ToVec4(def->colour[2][0], def->colour[2][1], def->colour[2][2], def->colour[2][3]) * k128;
    colour[3] = ToVec4(def->colour[3][0], def->colour[3][1], def->colour[3][2], def->colour[3][3]) * k128;
}

static __forceinline void SetPointVec(CVec4 *out, float x, float y, float z, float w)
{
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}

// FUNCTION: 0x000365d0
// Adds one spark to the next ring of the normal or big pool. A spark that would hit the
// ground (`height` above it, falling under the def's gravity) within the ring's lifetime gets its
// bounce worked out now, as a second path that begins together with the first and meets it at the ground: w of the
// position is that path's height at the start and w of the velocity its vertical speed at the start (def->restitution is the share
// of the speed that is left after the bounce). TrailPointAt takes the higher path. Otherwise both w hold the plain y values.
void CTrailSparkType::AddSpark(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big)
{
    // These pins must stay for a caller, FxSpawnImpact 0x182920, not for this function.
    CONV_STACK_THIS();
    CONV_STACK_ASM(pos);
    CONV_STACK_ASM(vel);
    CTrailSparkPool *pool;
    if (big)
        pool = &pools[1];
    else
        pool = &pools[0];
    CTrailSparkRing *ring = &pool->ring[pool->current];
    int index = ring->next;
    CTrailSparkGroup *group = &ring->groups[index / 4];
    int slot = index & 3;
    CTrailSpark *point = &group->points[slot];
    ring->next = ++index;
    if (index == ring->count)
        ring->next = 0;
    // ONLY-MATCHING: four equal arms. The compares give no instructions, but decide which registers pool, pos and slot get.
    if ((int)pool > slot) {
        if ((int)pool > (int)group)
            pool->current = (pool->current + 1) & 3;
        else
            pool->current = (pool->current + 1) & 3;
    } else if (slot > (int)group)
        pool->current = (pool->current + 1) & 3;
    else
        pool->current = (pool->current + 1) & 3;
    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - height * (def->gravity * 2.0f);
    if (!(disc <= 0.0f)) {
        float vEnd = ring->life * def->gravity + vy;
        if (!(disc >= vEnd * vEnd)) {
            float t = (Sqrt(disc) + vy) * (-1.0f / def->gravity);
            float dv = def->gravity * t;
            float bounce = 0.0f - (dv + vy) * def->restitution - dv;
            float pz = pos.z;           // must stand before py, and pos.y must be read again below
            float py = pos.y;
            SetPointVec(&point->pos, pos.x, py, pz, (pos.y - height) - bounce * t - t * (t * (def->gravity * 0.5f)));
            SetPointVec(&point->vel, vel.x, vel.y, vel.z, bounce);
            ring->lastTime = group->time[slot] = time;
            return;
        }
    }
    SetPointVec(&point->pos, pos.x, pos.y, pos.z, pos.y);
    SetPointVec(&point->vel, vel.x, vel.y, vel.z, vel.y);
    ring->lastTime = group->time[slot] = time;
}

#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (world/entitymgr.h)
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0 (g_game+0x2E210)
#define g_pausedBy IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C
#define g_worldRunning IN_OBJECT(g_game, 0x2e21c, char *)  // 0x004D53BC (g_game+0x2E21C)
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 CB3PlayerCameraManager::m_flags of a view, 0xC50 bytes each: bit n = camera state n (ECameraView) is active; [0x26] = m_cutThisFrame

// CVec4 / scalar: divps by a splat (0x36BBD..0x36BD1; core/vec4.h has no operator/).
static __forceinline CVec4 TrailVec4Div(const CVec4 &a, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(a.v, _mm_load1_ps(&t));
    return r;
}

// A trail point at `age`: pos + vel*age + halfGravity*age^2, where w is a second height, that of the spark after its bounce
// (CTrailSparkType::AddSpark works it out in advance): the higher of the two counts.
// Packed SSE in the game (0x36D5B..0x36DB6): halfGravity*age*age first, then pos + vel*age + that; y = MaxF(y, w).
// scratch is the caller's: one for every call in both pools (see DrawLightTrails).
static __forceinline void TrailPointAt(const CTrailSpark &spark, float age, const CVec4 &halfGravity, CVec4 &out, CVec4 &scratch)
{
    scratch = Vec4Add(Vec4Add(spark.pos, spark.vel * age), halfGravity * age * age);
    float y = MaxF(scratch.y, scratch.w);       // the max comes before the x store (0x36DE1..0x36E2F)
    out.x = scratch.x;
    out.y = y;
    out.z = scratch.z;
}

// 1/|n.xyz| * n: the squared length's sqrt goes through a CVec4 local (0x36FFD..0x37013).
static __forceinline CVec4 TrailNormalised(const CVec4 &n)
{
    __m128 sq = _mm_mul_ps(n.v, n.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    CVec4 t;
    t.v = _mm_add_ss(len, zwxy);
    t.v = _mm_sqrt_ss(t.v);
    __m128 inv = _mm_div_ss(NormaliseOne(), t.v);
    CVec4 r;
    r.v = _mm_mul_ps(n.v, _mm_shuffle_ps(inv, inv, 0));
    return r;
}

// One ring's live points for one interval of the camera history (from its newer end to its older one) as quads, in the frame of the
// view: head is the spark at the newer end, tail at the older; the side vector is head x (tail - head), normalised and scaled by the
// def's width.
// The cameras are re-indexed from s_trailView per point (0x36F2B..0x36F3E); the group count is re-read
// per group (0x3756F cdq/sar).
template <bool big>
static __forceinline void DrawTrailRing(const CTrailSparkRing &ring, float life, int interval, float newerTime, float olderTime,
                          const CVec4 &halfGravity, float minAge, const CTrailSparkType *trail, D3DCOLOR col, float newerU, float olderU,
                          CVec4 &colour, CVec4 &head, CVec4 &tail, CVec4 &side, CVec4 &corner0, CVec4 &corner1, CVec4 &corner2,
                          CVec4 &corner3, CVec2 &uv0, CVec2 &uv1, CVec2 &uv2, CVec2 &uv3, CVec4 &scratch,
                          int &groupIndex, int &j, const CTrailSparkGroup *&group)
{
    for (groupIndex = 0; groupIndex < ring.count / 4; groupIndex++) {
        group = &ring.groups[groupIndex];
        for (j = 0; j < 4; j++) {
            float age = newerTime - group->time[j];
            if (age >= life || minAge >= age)
                continue;
            // Each end is seen by the camera of its own time, so that the line also shows the camera's movement.
            TrailPointAt(group->points[j], age, halfGravity, head, scratch);
            TrailPointAt(group->points[j], olderTime - group->time[j], halfGravity, tail, scratch);
            head = TransformPoint((const CMatrix &)g_trailCamHist[s_trailView][interval], head);
            tail = TransformPoint((const CMatrix &)g_trailCamHist[s_trailView][interval + 1], tail);
            // width re-read from the def per point (0x370BB..0x370C1); the vectors must be constructed in place
            side.CVec4::CVec4(TrailNormalised(Vec4Cross(head, Vec4Sub(tail, head))) *
                              trail->def->width);
            corner0.CVec4::CVec4(Vec4Add(head, side));
            corner1.CVec4::CVec4(Vec4Sub(head, side));
            corner2.CVec4::CVec4(Vec4Sub(tail, side));
            corner3.CVec4::CVec4(Vec4Add(tail, side));
            // uvs built through CVec2 temporaries (float store, dword copy: 0x37148..0x371F0)
            uv0 = CVec2(newerU, 1.0f);
            uv1 = CVec2(newerU, 0.0f);
            uv2 = CVec2(olderU, 0.0f);
            uv3 = CVec2(olderU, 1.0f);
            // The game divides the big pool's colour by 128 again for every point (0x37C8D), but never uses the result.
            // `big` must be a template flag, not a parameter.
            if (big)
                colour = TrailVec4Div(colour, 128.0f);
            // The positions go to register 0 (D3DVSDE_POSITION), not to D3DVSDE_VERTEX (0x372B6).
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv0.x, uv0.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner0.x, corner0.y, corner0.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv1.x, uv1.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner1.x, corner1.y, corner1.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv2.x, uv2.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner2.x, corner2.y, corner2.z, 1.0f);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, col);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, uv3.x, uv3.y);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,corner3.x, corner3.y, corner3.z, 1.0f);
        }
    }
}

// ARGB from four FloatToInt conversions (alpha first, 0x36C8D / 0x3771D), each lane masked to a byte.
static __forceinline D3DCOLOR TrailPackColour(float a, const CVec4 &c)
{
    int ia = FloatToInt(a);
    int ir = FloatToInt(c.x);
    int ig = FloatToInt(c.y);
    int ib = FloatToInt(c.z);
    return ((ia & 0xFF) << 24) | ((ir & 0xFF) << 16) | ((ig & 0xFF) << 8) | (ib & 0xFF);
}

// The colour clamp to 255 per lane (0x36C16..0x36C4D). The 255 vector must be a local of this helper, not of DrawLightTrails.
static __forceinline void TrailClamp255(CVec4 &v)
{
    CVec4 k255;
    k255.x = 255.0f;    // stored x first (0x36C16..0x36C31)
    k255.y = 255.0f;
    k255.z = 255.0f;
    k255.w = 255.0f;
    v = Vec4Min(v, k255);
}

// FUNCTION: 0x000367c0 DrawLightTrails
// Draws the sparks of one type in the current view. Normal pool: one quad list over every history interval younger than the
// def's length, only rings that still have live sparks, colour = colour*colour.w/128 (max 255, alpha 255). Big pool
// (only while the view's player is crashing): one quad list per interval, colour bytes as stored, every ring.
void __stdcall DrawLightTrails(CTrailSparkType *trail)
{
    const CTrailSparkDef *def = trail->def;
    CVec4 halfGravity;                  // in w for the height after the bounce
    halfGravity.x = 0.0f;
    halfGravity.y = def->gravity * 0.5f;
    halfGravity.z = 0.0f;
    halfGravity.w = halfGravity.y;
    float now = g_worldTime;
    float minAge = g_frameTime * 2.0f;
    g_rwXbStageTexture[0] = trail->texture;
    RwXbFlushRenderStates();
    // How many intervals to draw: as far back as the def's length, and not into the part of the history that BeginTrailParticles
    // has reset to one time.
    const CTrailSparkDef *sameDef = trail->def;
    int numIntervals = 0;
    while (numIntervals < 17) {
        if (g_trailCamHist[s_trailView][0].time - g_trailCamHist[s_trailView][numIntervals].time >=
                sameDef->length ||
            g_trailCamHist[s_trailView][numIntervals].time == g_trailCamHist[s_trailView][numIntervals + 1].time)
            break;
        numIntervals++;
    }
    float maxAge = sameDef->length;
    float newestTime = g_trailCamHist[s_trailView][0].time;
    float invMax = 1.0f / maxAge;
    // ONLY-MATCHING: all locals of DrawTrailRing and of the two loops below are declared once, here, and shared by both pools:
    // the game keeps both pools' values in the same places on the stack.
    CVec4 head, tail, side, corner0, corner1, corner2, corner3, scratch;    // see DrawTrailRing
    CVec2 uv0, uv1, uv2, uv3;
    CVec4 colour;
    float newerTime, olderTime, newerU, olderU;     // one interval's times and its u range
    int groupIndex, j, interval;        // j: the point in the group
    const CTrailSparkGroup *group;
    float life;
    D3DCOLOR col;
    // The normal pool.
    D3DDevice_Begin(D3DPT_QUADLIST);
    for (interval = 0; interval < numIntervals; interval++) {
        newerTime = g_trailCamHist[s_trailView][interval].time;
        olderTime = g_trailCamHist[s_trailView][interval + 1].time;
        newerU = (newestTime - newerTime) * invMax;
        olderU = (newestTime - olderTime) * invMax;
        for (int ringIndex = 0; ringIndex < 4; ringIndex++) {
            const CTrailSparkRing &ring = trail->pools[0].ring[ringIndex];
            if (now - ring.lastTime >= ring.life)
                continue;
            life = ring.life;           // must be copied before the colour (0x36BAF..0x36BB4)
            // colour / 128 scaled by its own alpha (w * 128 after the divide), clamped to 255 per lane
            // (0x36BD1 divps, 0x36BFB mulps, 0x36C4D minps); alpha 255.
            colour = TrailVec4Div(trail->colour[ringIndex], 128.0f);
            colour = colour * (colour.w * 128.0f);
            TrailClamp255(colour);
            col = TrailPackColour(255.0f, colour);
            DrawTrailRing<false>(ring, life, interval, newerTime, olderTime, halfGravity, minAge, trail, col, newerU, olderU, colour,
                                 head, tail, side, corner0, corner1, corner2, corner3, uv0, uv1, uv2, uv3, scratch, groupIndex, j, group);
        }
    }
    D3DDevice_End();
    // The big pool.
    if (!s_trailCrashing)
        return;
    for (interval = 0; interval < numIntervals; interval++) {
        D3DDevice_Begin(D3DPT_QUADLIST);
        newerTime = g_trailCamHist[s_trailView][interval].time;
        olderTime = g_trailCamHist[s_trailView][interval + 1].time;
        newerU = (newestTime - newerTime) * invMax;
        olderU = (newestTime - olderTime) * invMax;
        const CVec4 *ringColour = trail->colour;    // must be a pointer that steps at the end of the loop's body
        for (int ringIndex = 0; ringIndex < 4; ringIndex++) {
            const CTrailSparkRing &ring = trail->pools[1].ring[ringIndex];
            life = ring.life;
            colour = *ringColour;
            col = TrailPackColour(colour.w, colour);
            DrawTrailRing<true>(ring, life, interval, newerTime, olderTime, halfGravity, minAge, trail, col, newerU, olderU, colour,
                                head, tail, side, corner0, corner1, corner2, corner3, uv0, uv1, uv2, uv3, scratch, groupIndex, j, group);
            ringColour++;
        }
        D3DDevice_End();
    }
}

// A ring's share of a pool's points, rounded up to whole groups of four.
static inline int RingPoints(float life, float scale)
{
    return ((int)(life * scale) + 3) & ~3;
}

// FUNCTION: 0x000380d0
// Allocates 0x6C0 bytes for every spark that the types of g_trailSparkDefs can have (counted as CTrailSparkPool::Init does). What the
// 0x6C0 bytes are for is not known; 0x24 bytes is a quarter of a CTrailSparkGroup.
void AllocTrailMemory()
{
    int totalPoints = 0;
    float bigPoolScale = kTwoThirds;    // 2/3 (0x386EF4). Must stay a named constant, not a literal
    for (int defIndex = 0; defIndex < kNumTrailDefs; defIndex++) {
        const CTrailSparkDef *def = &g_trailSparkDefs[defIndex];
        float invLifeSum = 1.0f / (def->life[3] + def->life[2] + def->life[1] + def->life[0]);
        if (def->points) {
            float pointsPerLife = def->points * invLifeSum;
            totalPoints += RingPoints(def->life[0], pointsPerLife) + RingPoints(def->life[1], pointsPerLife)
                         + RingPoints(def->life[2], pointsPerLife) + RingPoints(def->life[3], pointsPerLife);
        }
        if (def->pointsBig) {
            float pointsPerLife = (def->pointsBig * bigPoolScale) * invLifeSum;
            totalPoints += RingPoints(def->life[0], pointsPerLife) + RingPoints(def->life[1], pointsPerLife)
                         + RingPoints(def->life[2], pointsPerLife) + RingPoints(def->life[3], pointsPerLife);
        }
    }
    g_trailBuffer = g_onlineAlloc(totalPoints * 0x6C0, 0);
}

// FUNCTION: 0x00038200 ?BeginTrailParticles@@
// Brings the view's camera history up to date and sets the states for the sparks: texture * diffuse with alpha kill, clamped uv,
// additive, z test without z write, identity world and view, no pixel shader. A cut of the camera fills the history with the new camera,
// so that no spark is drawn across the cut. In a paused game only the free camera (bit 0) changes it: then all 18 get its matrix, a frame
// apart. While the world stands still, the older times fall back by half a frame each frame.
void BeginTrailParticles(int view, bool crashing)
{
    CONV_STACK(crashing);
    const CVec4 *cam = (const CVec4 *)g_graphicsManager.m_viewMatrix;
    float dt = g_raceFrameTime;
    __m128 camRow2 = cam[2].v;
    float now = g_worldTime;
    __m128 camRow0 = cam[0].v;
    __m128 camRow1 = cam[1].v;
    __m128 camRow3 = cam[3].v;
    char reset = (char)g_flowFlagsC20[view * 0xC50 + 0x26];
    float facing = g_trailZeroVec.Dot(cam[2]);
    (void)facing;
    s_trailCrashing = crashing;
    s_trailView = view;
    if (g_pausedBy != -1) {
        if (*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 1) {
            for (int i = 0; i < 18; i++) {
                CVec4 *row = g_trailCamHist[view][i].row;
                row[0].v = camRow0;
                row[1].v = camRow1;
                row[2].v = camRow2;
                row[3].v = camRow3;
                g_trailCamHist[view][i].time = now;
                now = now - dt;
            }
        }
    } else if (reset) {
        for (int i = 0; i < 18; i++) {
            STrailCamHist *hist = &g_trailCamHist[view][i];
            hist->row[0].v = camRow0;
            hist->row[1].v = camRow1;
            hist->row[2].v = camRow2;
            hist->row[3].v = camRow3;
            hist->time = now;
        }
    } else {
        if (now - g_trailCamHist[view][1].time >= 0.010416667f) {
            for (int i = 17; i > 0; i--) {
                STrailCamHist *older = &g_trailCamHist[view][i];
                const STrailCamHist *newer = &g_trailCamHist[view][i - 1];
                older->row[0].v = newer->row[0].v;
                older->row[1].v = newer->row[1].v;
                older->row[2].v = newer->row[2].v;
                older->row[3].v = newer->row[3].v;
                older->time = newer->time;
            }
        }
        g_trailCamHist[view][0].row[0].v = camRow0;
        g_trailCamHist[view][0].row[1].v = camRow1;
        g_trailCamHist[view][0].row[2].v = camRow2;
        g_trailCamHist[view][0].row[3].v = camRow3;
        g_trailCamHist[view][0].time = now;
        if (!g_worldRunning || !g_gameRunning) {
            float half = dt * 0.5f;
            for (int i = 1; i < 18; i++)
                g_trailCamHist[view][i].time -= half;
        }
    }
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    RwXbSetStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    RwXbSetStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_ENABLE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    D3DMATRIX identity;
    identity.m[0][1] = identity.m[0][2] = identity.m[0][3] =
    identity.m[1][0] = identity.m[1][2] = identity.m[1][3] =
    identity.m[2][0] = identity.m[2][1] = identity.m[2][3] =
    identity.m[3][0] = identity.m[3][1] = identity.m[3][2] = 0.0f;
    identity.m[0][0] = identity.m[1][1] = identity.m[2][2] = identity.m[3][3] = 1.0f;
    D3DDevice_SetTransform(D3DTS_WORLD, &identity);
    D3DDevice_SetTransform(D3DTS_VIEW, &identity);
    D3DDevice_SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    D3DDevice_SetPixelShader(0);
}

// FUNCTION: 0x000389e0
// Puts back the default states after the sparks: 0x38200 sets their states, DrawLightTrails 0x367C0 draws them (all three
// called by CoronaFxDraw, from 0x17F9C9 on):
// stage 0 disabled and wrapping, no alpha kill, normal alpha blending, LESSEQUAL depth test, point
// sprites off, textures on stages 0 and 3 unbound.
void ResetEffectStates()
{
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_POINTSCALEENABLE, FALSE);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[3] = NULL;
}
