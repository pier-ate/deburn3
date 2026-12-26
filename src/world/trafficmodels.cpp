// Traffic manager (config/tu_split.csv tu 513, 0x19EBA0-0x1A6B40): lane records (CTrafficCar),
// the CB3TrafficSystem queues and bitmaps, and the spawn/route logic. Headers H1-H5 as world_013.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"


// ---------------------------------------------------------------------------------------------
// Route frame spline (0x19EBA0 / 0x19FFA0)

// 0x00417390: the two 4x4 coefficient tables of the cubic spline used by GetFrame (rows: t^3, t^2, t, 1 weights
// for position; then the same for the derivative). Row r, column c weights point c. 16-aligned like the original:
// esc62: NOT the same object as include/ai/aispline.h's g_splineBasis (0x00415BA0, read by AISplineEval 0x1792F0):
// the game has two identical copies, and SplineBasis reads this one (it was named g_splineBasis here, so the
// harness, which masks addresses, matched while all 32 operands addressed 0x415BA0's name).
__declspec(align(16)) float g_splineBasisFrame[8][4] = {
    { -1.0f / 6.0f, 0.5f, -0.5f, 1.0f / 6.0f },
    { 0.5f, -1.0f, 0.5f, 0.0f },
    { -0.5f, 0.0f, 0.5f, 0.0f },
    { 1.0f / 6.0f, 2.0f / 3.0f, 1.0f / 6.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { -0.5f, 1.5f, -1.5f, 0.5f },
    { 1.0f, -2.0f, 1.0f, 0.0f },
    { -0.5f, 0.0f, 0.5f, 0.0f },
};

// FUNCTION: 0x0019eba0
// Blends four control points with the spline basis table: position matrix = rows 0-3, tangent matrix = rows 4-7 of g_splineBasisFrame.
void SplineBasis(const CVec4 *ctrl0, const CVec4 *ctrl1, const CVec4 *ctrl2, const CVec4 *ctrl3, CMatrix *posOut, CMatrix *tangentOut)
{
    CONV_STACK(ctrl3);
    CONV_STACK(posOut);
#define SPLINE_ROW(dst, r) {     CVec4 w3 = *ctrl3 * g_splineBasisFrame[r][3];     CVec4 w2 = *ctrl2 * g_splineBasisFrame[r][2];     CVec4 w1 = *ctrl1 * g_splineBasisFrame[r][1];     CVec4 w0 = *ctrl0 * g_splineBasisFrame[r][0];    (dst).v = _mm_add_ps(_mm_add_ps(_mm_add_ps(w0.v, w1.v), w2.v), w3.v); }
    SPLINE_ROW(posOut->row[0], 0);
    SPLINE_ROW(posOut->row[1], 1);
    SPLINE_ROW(posOut->row[2], 2);
    SPLINE_ROW(posOut->row[3], 3);
    SPLINE_ROW(tangentOut->row[0], 4);
    SPLINE_ROW(tangentOut->row[1], 5);
    SPLINE_ROW(tangentOut->row[2], 6);
    SPLINE_ROW(tangentOut->row[3], 7);
#undef SPLINE_ROW
}

// ---------------------------------------------------------------------------------------------
// CTrafficCar (lane record)

#pragma inline_depth(0)             // UpdateFrame: GetFrame stays out of line (esc550: GetFrame itself is outside the region)
// FUNCTION: 0x0019ff80
void CTrafficCar::UpdateFrame()
{
    GetFrame(pathParam, &g_trafficFrames[m_49]);
}

void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref);

// R11/esc44: GetFrame's CVec4 locals would limit BuildRouteFrame to two scratch register params; the
// game's call comes through a helper with no aligned object (w=EAX, b=ECX, a=EDX, out=ESI, ref pushed).
static __forceinline void BuildRouteFrameAt(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out,
                                            const CVec4 *ref)
{
    BuildRouteFrame(w, a, b, out, ref);
}

// esc550: GetFrame out of the depth-0 region; the game calls only GetX/GetZ (0x11540/0x116D0), SplineBasis and
// BuildRouteFrame out of line, through these wrappers.
static __forceinline float TmGetX(const CVec4 &v) { return v.GetX(); }
static __forceinline float TmGetZ(const CVec4 &v) { return v.GetZ(); }
static __forceinline void TmSplineBasis(const CVec4 *a, const CVec4 *b, const CVec4 *c, const CVec4 *d, CMatrix *p,
                                        CMatrix *q)
{
    SplineBasis(a, b, c, d, p, q);
}
#pragma inline_depth()

// h3d (3 holds, 8 forms): the square / cube stepped through a `float &` 3 or 17.
// FUNCTION: 0x0019ffa0
// (k2v 3 -> MATCH: t squared and cubed through tv's by-value accessors. Earlier notes: h19c: 3 after 90 more forms of that set-up, small arrays included. h10c: 3 after 41 forms of the square / the whole {t^3, t^2, t} set-up as inlines; h2d 239 -> 3: the four blended points are one array in an inner block (slots), `idx = i + k - 1; idx = Clamp(idx, ..)` on one variable (the game's dead store of idx, i spilled), `count - 1` written at each use instead of a `last` local, maths.h Clamp / vec4.h Lerp instead of the TU-local copies, t squared in place. Left, 3 rows: ours squares the copy (y in XMM1, stored after z), the game squares t itself (y in XMM0, stored before z). Tried about 150 orders of the {t^3, t^2, t} block: storing z after the product gives t in XMM1 and the lat.x store below its load (14-17))
// Frame of the route at parameter t, shifted sideways by m_34: samples the lane-edge vertices of the four
// path points around t, blends them across the lane, fits the cubic spline and builds the frame from it.
__declspec(noinline) void CTrafficCar::GetFrame(float t, CTrafficFrame *out)
{
    CONV_STACK(t);
    CONV_STACK(out);
    CTrafficPath *p = (path == 0xFF) ? 0 : &g_trafficPaths[path];
    CDistanceTable *tab = p->curve.m_table;
    CVec4 lat;
    lat.x = m_34;
    int count = tab->count;
    int i = (int)t;
    if (i >= count - 1) {
        i = count - 2;
        t = (float)(count - 1);
    }
    const CVec4 *points = tab->points;
    const CPathEdge *edges = tab->edges;
    CVec4 tv;                           // {t^3, t^2, t, 1}
    tv.w = 1.0f;
    t -= (float)i;
    // k2v: each power is read back through the by-value accessors (3 -> 0).
    tv.z = t;
    tv.y = tv.GetZ() * tv.GetZ();
    tv.x = tv.GetY() * tv.GetZ();

    CVec4 ed[8];                       // left and right edge of the four points
    for (int k = 0; k < 4; k++) {
        int idx = i + k - 1;
        idx = Clamp(idx, 0, count - 1);
        ed[2 * k] = points[edges[idx].left];
        ed[2 * k + 1] = points[edges[idx].right];
    }

    CVec4 ahead = Lerp(ed[2], ed[4], TmGetZ(tv));
    CVec4 behind = Lerp(ed[3], ed[5], TmGetZ(tv));
    {
        CVec4 pt[4];
        pt[0] = Lerp(ed[0], ed[1], TmGetX(lat));
        pt[1] = Lerp(ed[2], ed[3], TmGetX(lat));
        pt[2] = Lerp(ed[4], ed[5], TmGetX(lat));
        pt[3] = Lerp(ed[6], ed[7], TmGetX(lat));

        CVec4 dir = Vec4Sub(ahead, behind);
        dir.Normalise();

        CMatrix posM, tanM;
        TmSplineBasis(&pt[0], &pt[1], &pt[2], &pt[3], &posM, &tanM);
        BuildRouteFrameAt(&tv, &posM, &tanM, &out->m, &dir);
    }
}

// The body of CTrafficCar::Reset, also expanded inline by CB3TrafficSystem::ResetAll (0x1A10E0).
static __forceinline void ResetCarFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->m_38 = 0;
    c->m_47 = 0xFF;
    c->path = 0xFF;
    c->behind = 0xFF;
    c->ahead = 0xFF;
    c->m_2C = 0.0f;
    c->m_00 = 0.0f;
    c->m_04 = 0.0f;
    c->pathParam = 0.0f;
    c->m_34 = 0.0f;
    c->m_20 = 0.0f;
    c->m_1C = 0.0f;
    c->m_08 = 5.0f;
    c->m_0C = -5.0f;
    c->m_flags = flags;
    c->m_4A = 0xFF;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->m_14 = 5.0f;
    c->m_4D = 0;
    c->m_18 = 0.0f;
    c->m_owner = 0xFF;
    c->m_24 = 0.0f;
    c->m_4C = 0;
    c->m_48 = 0;
    c->m_42 = 0xFF;
    c->m_43 = 0xFF;
    c->m_3C = 0xFFFF;
    c->m_3E = 0xFFFF;
}

// FUNCTION: 0x001a0940
void CTrafficCar::Reset()
{
    ResetCarFields(this);
}

// FUNCTION: 0x001a0600 (matched: lane slots indexed directly as laneCars[path->laneBase + i], no slot pointer locals; pointer locals rotated this to ECX)
// Removes the car from its lane: the neighbours' links, the path's nearest-car slot and every
// g_laneCars entry it occupies.
bool CTrafficRoute::Clear()
{
    CTrafficCar *self = (CTrafficCar *)this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = GetTrafficPath(m_path);
    if (self->ahead != 0xFF)
        GetTrafficCar(self->ahead)->behind = self->behind;
    if (self->behind != 0xFF)
        GetTrafficCar(self->behind)->ahead = self->ahead;
    else
        path->firstCar = self->ahead;
    int count = path->curve.m_table->count;
    int start = (int)m_30;
    if (start >= count)
        start = count - 1;
    for (int i = start; i >= 0; i--) {
        if (laneCars[path->laneBase + i] != self->m_49)
            break;
        if (self->behind != 0xFF)
            laneCars[path->laneBase + i] = self->behind;
        else
            laneCars[path->laneBase + i] = 0xFF;
    }
    int j = path->curve.m_table->count - 1;
    if (laneCars[path->laneBase + j] == self->m_49)
        laneCars[path->laneBase + j] = 0xFF;
    for (j--; j >= 0; j--) {
        if (laneCars[path->laneBase + j] == self->m_49)
            laneCars[path->laneBase + j] = laneCars[path->laneBase + j + 1];
    }
    self->behind = 0xFF;
    self->ahead = 0xFF;
    self->m_1C = 0.0f;
    return true;
}

// FUNCTION: 0x001a06f0
void CTrafficCar::Unlink()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficSystem.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficSystem.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == m_49) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CB3TrafficSystem

// FUNCTION: 0x001a3ea0
// Resets the traffic system: reseeds its random generator, links the 254 driver and car pool entries into free lists, and clears the per-racer tables, removed ring, lane mask and edge bits.
// Codegen notes: the seeds go through their own pointer (as an inline Seed would write them), stored before the zero register is set up; the removed ring is cleared one byte at a time (the compiler widens it to dword stores of a fresh EDX zero).
void CB3TrafficSystem::Init()
{
    {
        int *seedState = &m_seedA;               // {a, b}
        seedState[1] = 0x02B9D6F8;
        seedState[0] = (int)0xFD462907;
    }
    m_363A0 = 0.0f;
    m_363A4 = 0;
    m_363A6 = 0;
    for (int i = 0; i < 2; i++) {
        m_363A9[i] = 0;
        m_363A7[i] = 0;
    }
    m_pendingHead = (CB3TrafficVehicle *)m_drivers[0];
    m_363AB = 0;
    m_numPending = 0;
    m_numNodes = 0;
    m_363AE = 0;
    m_numLights = 0;
    m_363B0 = 0;
    m_363B1 = 0;
    m_363BC = 1;
    for (int driverIdx = 0; driverIdx < 254; driverIdx++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)m_drivers[driverIdx];
        if (driverIdx < 253) {
            driver->m_108 = (int)(driver + 1);
        } else {
            driver->m_108 = 0;
            m_pendingTail = driver;
        }
    }
    m_removedHead = 0;
    m_removedTail = 0;
    for (int ringIdx = 0; ringIdx < 0x20; ringIdx++)
        m_removedRing[ringIdx] = 0;
    m_routeCursor = (CTrafficCar *)m_cars[0];
    m_pad36398 = 0;
    m_removedRingPos = 0;
    for (int carIdx = 0; carIdx < 254; carIdx++) {
        if (carIdx < 253)
            ((CTrafficCar *)m_cars[carIdx])->behind = (unsigned char)(carIdx + 1);
    }
    for (int i = 0; i < 8; i++)
        m_freeDrivers[i] = 0;
    for (int i = 0; i < 8; i++)
        m_freeRoutes[i] = 0;
    for (int i = 0; i < 8; i++)
        m_36320[i] = 0;
    for (int racer = 0; racer < 6; racer++) {
        m_36350[racer] = 0;
        m_36356[racer] = 0;
        m_3635C[racer] = 0;
        for (int carIdx = 0; carIdx < 254; carIdx++) {
            m_racerDist[racer][carIdx] = 0.0f;
            m_racerFlag[racer][carIdx] = 0;
        }
        memset(m_36218[racer], 0, sizeof(m_36218[racer]));
        memset(m_362AE[racer], 0, sizeof(m_362AE[racer]));
    }
    m_laneMask = g_trafficLaneMask;
    m_36340 = 0;
    for (int remaining = 0x3E80, byteIdx = 0; remaining; remaining--, byteIdx++)
        m_laneMask[byteIdx] = 0xFF;
    memset(g_edgeBits, 0, 4000);
}

// FUNCTION: 0x001a30b0
unsigned char CB3TrafficSystem::RandomLane()
{
    m_seedA = (m_seedA << 16) + (m_seedA >> 16);
    m_seedA += m_seedB;
    m_seedB += m_seedA;
    unsigned char r = (unsigned)m_seedA % 3;
    switch (r) {
    case 0:
        return m_laneChoice[0];
    case 1:
        return m_laneChoice[1];
    }
    return m_laneChoice[2];
}

// FUNCTION: 0x001a38f0
// esc82: `if (!d) return 0;` puts the null exit's `ret` before the pushes (game: test/jne/ret); a
// wrapping `if (d) {..} return d;` jumps to the shared epilogue.
CB3TrafficVehicle *CB3TrafficSystem::PopPending()
{
    CB3TrafficVehicle *d = m_pendingHead;
    if (!d)
        return 0;
    m_pendingHead = (CB3TrafficVehicle *)d->m_108;
    d->m_108 = 0;
    SetSlotBit(m_freeDrivers, d->m_index);
    m_numPending++;
    d->m_174 |= 1;
    if (m_pendingHead == 0)
        m_pendingTail = 0;
    return d;
}

// FUNCTION: 0x001a3a10
CTrafficCar *CB3TrafficSystem::AdvanceRouteCursor()
{
    CTrafficCar *c = m_routeCursor;
    if (!c)
        return 0;
    m_routeCursor = GetTrafficCar(c->behind);
    c->Reset();
    SetSlotBit(m_freeRoutes, c->m_49);
    c->m_flags |= CARFLAG_FREE;
    return c;
}

// FUNCTION: 0x001a4150 ?TestEdgeBit@CB3TrafficSystem@@QAE_NHG@Z
// f38m 19 -> MATCH: the side bit is a byte variable set by an if/else (`sete dl` right after the byte load, before
// the `% 4`), and the shift is a byte variable built in two statements (`shl cl,1; add cl,dl`). A `side == 0`
// expression (bool local, ternary, inside the sum: 30) is scheduled after the modulo; an int sum gives dword ops
// (19). With the if/else the plain byte read is loaded first (f10a's one-member struct copy is not needed) and
// both parameters stay on the stack without CONV_STACK. The result must stay if/return true/return false (`!= 0`: 18).
// k3x: the inline copy (`extern inline`, as CRandom::Float): RunLink 0x1A6070 reaches it through CanUse, and only a callee that LTCG does not
// see through makes its two latch reloads come in the game's order (whole-program link 2 -> 0, also with 5, 20, 41 symbols in front).
extern inline __declspec(noinline) bool CB3TrafficSystem::TestEdgeBit(int side, unsigned short index)
{
    if (m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    if (bits & mask)
        return true;
    return false;
}

// FUNCTION: 0x001a3970
void CB3TrafficSystem::ReleaseCar(CB3TrafficVehicle *car, bool restart)
{
    if (g_trafficFrozen2)
        QueueRemoved(car);
    else
        QueuePending(car);
    if ((!(car->m_174 & 4) || car->m_type == 8) && !(car->m_174 & 2) && restart)
        RestartDriver(&g_driverMgr, car);
    car->m_10c = 0;
    car->m_trailer = 0;
    ClearSlotBit(m_freeDrivers, car->m_index);
    car->m_174 &= ~1;
}

// FUNCTION: 0x001a3a80
// (esc217: the 2026-10-04 drift note is stale; the harness scores it MATCH again.)
void CB3TrafficSystem::FreeRoute(CTrafficCar *route)
{
    route->Reset();
    route->behind = m_routeCursor->m_49;
    m_routeCursor = route;
    ClearSlotBit(m_freeRoutes, route->m_49);
    route->m_flags &= ~CARFLAG_FREE;
}

// ---------------------------------------------------------------------------------------------
// Staged loading of one road section (p246_world; 0x1A3AE0). The state machine runs one stage per call.

// One 6-byte lane point of a section's list (read by 0x1A3470).
struct CLaneSpan
{
    short a, b;                         // +0x00, +0x02
    unsigned char path;                 // +0x04
    unsigned char kind;                 // +0x05
};
// One 0x58-byte record of the level's section table (CTrafficDataEx +0x4C/+0x50): per stage, the arrays it hangs
// onto the world's nodes, lights and lane table.
struct CLoadSection
{
    CLaneSpan     *spans;               // +0x00 stage 1: lane spans stepped one per call
    float         *nodeValues;          // +0x04 stage 2: 4 bytes each
    unsigned char *valueNode;           // +0x08 stage 2
    unsigned char *valueLink;           // +0x0C stage 2
    char          *times;               // +0x10 stage 3: 0x1C bytes each
    unsigned char *timesNode;           // +0x14
    unsigned char *timesGroup;          // +0x18
    CDistanceTable *tables;             // +0x1C stage 4
    unsigned char *tableNode;           // +0x20
    unsigned char *tableGroup;          // +0x24
    char          *laneInfos;           // +0x28 stage 5: 0x48 bytes each
    unsigned char *laneIndex;           // +0x2C
    CLightTiming  *lightTimings;        // +0x30 stage 0: 0x10 bytes each
    unsigned char *lightIndex;          // +0x34
    char          *events;              // +0x38 stage 6: 0xC bytes each (+0xA node, +0xB link)
    int            numEvents;           // +0x3C
    int            numValues;           // +0x40
    int            numTimes;            // +0x44
    int            numTables;           // +0x48
    float          carTime;             // +0x4C
    unsigned short m_50;                // +0x50
    unsigned char  m_52;                // +0x52
    unsigned char  numSpans;            // +0x53
    unsigned char  numLaneInfos;        // +0x54
    unsigned char  numLights;           // +0x55
    char           m_pad56[2];
};
struct CLoadSectionTable
{
    char          m_pad00[0x4C];
    CLoadSection *sections;             // +0x4C
    int           numSections;          // +0x50
};
// The world as the section loader reads it.
struct CLoadWorld
{
    CLoadSectionTable *m_data;          // +0x000000
    CRoadNode          m_nodes[1];      // +0x000004 (0x118 each)
    char               m_pad11C[0x117CC - 0x11C];
    CTrafficLight      m_lights[1];     // +0x0117CC
    char               m_pad117E4[0x123CC - 0x117E4];
    CLaneEntry         m_laneEntries[1];// +0x0123CC
    char               m_pad123D4[0x363A0 - 0x123D4];
    float              m_363A0;
    unsigned short     m_363A4;         // +0x363A4
    unsigned char      m_363A6;         // +0x363A6
    char               m_pad363A7[0x363B1 - 0x363A7];
    unsigned char      m_section;       // +0x363B1 section being loaded
    unsigned char      m_stage;         // +0x363B2
    unsigned char      m_sub;           // +0x363B3
    char               m_pad363B4[3];
    unsigned char      m_363B7;         // +0x363B7
    unsigned char      m_363B8;         // +0x363B8
    unsigned char      m_hasEdgeBits;   // +0x363B9
    char               m_pad363BA[3];
    unsigned char      m_363BD;         // +0x363BD
};
struct CTrafficWorldView;
void __stdcall StepLaneSpan(CTrafficWorldView *world, const CLaneSpan *span, int a, int b, int racer);
#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

// FUNCTION: 0x001a3ae0
// The two things that fixed the registers (l1w, 44 -> 0): case 1 steps the stage in both arms of its section test (the
// compiler joins the two stores but counts their uses first, which decides section DL / stage CL), and cases 4 and 5
// share one `i` (the base / index order of case 5's table read; one `i` for all cases scores 2).
void __stdcall StepSectionLoad(CLoadWorld *world, float t)
{
    int i;
    CLoadSection *rec = &world->m_data->sections[world->m_section];
    unsigned char stage = world->m_stage;
    switch (stage) {
    case 0 :
        if (world->m_section != 0) {
            if (world->m_hasEdgeBits) {
                world->m_stage = 2;
                return;
            }
        }
        for (int i = 0; i < rec->numLights; i++) {
            CTrafficLight *light;
            light = &world->m_lights[rec->lightIndex[i]];
            light->m_timing = &rec->lightTimings[i];
            light->m_phaseLength = *(float *) light->m_timing;
            light->m_phaseStart = t;
            light->m_phase = 2;
        }
        world->m_stage = (world->m_hasEdgeBits != 0) + 1;
        return;
    case 1 :
        if (world->m_section != 0) {
            if (world->m_sub < rec->numSpans) {
                StepLaneSpan((CTrafficWorldView *) world, &rec->spans[world->m_sub], 0, 0, 0);
                world->m_sub++;
                return;
            }
            world->m_sub = 0;
            world->m_stage = stage + 1;
        } else {
            world->m_stage = stage + 1;
        }
    case 2 :
        for (int i = 0; i < rec->numValues; i++) {
            world->m_nodes[rec->valueNode[i]].m_00[rec->valueLink[i]] = (int) & rec->nodeValues[i];
        }
        ++world->m_stage;
        return;
    case 3 :
        for (int i = 0; i < rec->numTimes; i++) {
            CRoadNode *node = &world->m_nodes[rec->timesNode[i]];
            node->m_times[rec->timesGroup[i]] = (float *)(rec->times + i * 0x1C);
            if (world->m_section) {
                node->RefreshTimes(t, false);
            }
        }
        world->m_stage++;
        return;
    case 4 :
        for (i = 0; i < rec->numTables; i++) {
            CRoadNode *node = &world->m_nodes[rec->tableNode[i]];
            node->m_tables[rec->tableGroup[i]] = &rec->tables[i];
            if (world->m_section) {
                node->AssignLinkCars(rec->tableGroup[i]);
            }
        }
        world->m_stage++;
        return;
    case 5 :
        for (i = 0; i < rec->numLaneInfos; i++) {
            world->m_laneEntries[rec->laneIndex[i]].m_00 = (int)(rec->laneInfos + i * 0x48);
        }
        world->m_stage++;
        return;
    case 6 :
        if (world->m_363B8) {
            for (int i = 0; i < rec->numEvents; i++) {
                char *ev = rec->events + i * 12;
                CRoadNode *node = &world->m_nodes[(unsigned char) ev[0xA]];
                node->m_30[(unsigned char) ev[0xB]] = (int) ev;
                if (world->m_section > 0) {
                    node->FlushLink((unsigned char) ev[0xB]);
                }
            }
        }
        world->m_stage++;
        return;
    case 7 :
        world->m_section++;
        if (!world->m_363B7 && !world->m_363B8) {
            if ((int) world->m_section < world->m_data->numSections) {
                world->m_363A4 = world->m_data->sections[world->m_section].m_50;
                world->m_363A6 = world->m_data->sections[world->m_section].m_52;
            } else {
                world->m_363A6 = world->m_363A4 = 0;
            }
        } else {
            if ((int) world->m_section < world->m_data->numSections) {
                if (world->m_363B8 && g_752D80) {
                    world->m_363A0 = 0.1f;
                } else {
                    *(int *) & world->m_363A0 = *(int *) & world->m_data->sections[world->m_section].carTime;
                }
            } else {
                world->m_363A0 = -1.0f;
            }
        }
        world->m_stage = world->m_363BD = 0;
        return;
    }
}

// FUNCTION: 0x001a41a0
void CB3TrafficSystem::QueuePending(CB3TrafficVehicle *d)
{
    if (m_pendingHead == 0) {
        m_pendingHead = d;
        m_pendingTail = d;
        d->m_108 = 0;
    } else {
        m_pendingTail->m_108 = (int)d;
        d->m_108 = 0;
        m_pendingTail = d;
    }
    m_numPending--;
}

// FUNCTION: 0x001a41f0
void CB3TrafficSystem::QueueRemoved(CB3TrafficVehicle *d)
{
    if (m_removedHead == 0) {
        m_removedHead = d;
        m_removedTail = d;
        d->m_108 = 0;
    } else {
        m_removedTail->m_108 = (int)d;
        d->m_108 = 0;
        m_removedTail = d;
    }
    m_removedRing[m_removedRingPos] = 0x78;
    if (++m_removedRingPos >= 0x20)
        m_removedRingPos = 0;
}
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
extern const float kTrafficFixedStep;        // 0x003B1770
#define g_laneKeys IN_OBJECT(g_game, 0x2b268, int (*)[128][2])  // 0x004D2408
#define g_laneValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08
struct SLaneKey { int lo, hi; };             // fx/fxtypes.h

// FUNCTION: 0x001a2860
void CB3TrafficSystem::SetLaneByKey(SLaneKey key, int slot)
{
    CONV_STACK_THIS();
    CONV_STACK(slot);
    for (int i = 0; i < 128; i++) {
        if (key.lo == g_laneKeys[i][0] && key.hi == g_laneKeys[i][1]) {
            ((int *)this)[0x34420 / 4 + slot] = g_laneValues[i];
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// p293_world: SpawnOnLink (0x1A2B20)
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"

#if 1   // p569: harness-visible. (old note) p293_worl NONMATCHING attempt: enabling it regresses ReleaseCar 0x1A3970 and AdvanceLink 0x1A5C70 (p557: re-measured 31/66 -> 29/66, the second caller of ReleaseCar re-homes its this/car; the three callee stand-ins it needs, Setup 0x1A7210 / CRandomGen::Next / AddCrashedCar, are saved in build/agent_p557_trafficmodels.spawn.cpp.txt); on in the MVP link (mvp_loop25: traffic spawning)
// p569 (esc58 group 2): ReleaseCar 0x1A3970 is a register-param callee (this=ESI, car=EBX); the draft's calls go through a
// no-aligned-object wrapper so the callee keeps its convention.
static __forceinline void SpawnRelease(CB3TrafficSystem *w, CB3TrafficVehicle *car, bool restart) { w->ReleaseCar(car, restart); }
#pragma inline_depth(1)
// h16c (29, 25 forms): the model searches as an inline helper 73 (second) / 339 (first), nine orders of the m_0C sum 29-67.
// FUNCTION: 0x001a2b20
// (history: m7s 6 -> MATCH: the first AddCrashedCar is one call behind `||`, and the m_route store in two equal arms gives the vehicle its
// second-most uses instead; a condition on type / mask / a0 in its place leaves a load or a compare (4 / 12). l1w 27 -> 6: both model
// searches written alike, and the first AddCrashedCar call once per arm. Older notes: j1v 29 -> 27:the trailer's m_0C sum with m_138 as the outer term; only the first model
// search is left. h13c 29 holds, 44 forms. The first search's shape is the second one's: with its count
// read through g_trafficSystem instead of `this` everything but that address and the last m_0C sum is equal (4; not kept,
// the game reads [esi+0x34450]). So only the number of `this` uses is wrong: read through `this`, ESI goes to another value
// (297; 145 with the Setup / Place failure tails shared by a goto). h12c 355 -> 29: early returns instead of nested blocks and the whole-matrix copy of the
// second vehicle give the game's shared failure tails, D and ROUTE registers. Left: the first model search (the game walks
// `add ecx,8` and reloads the count, as the second search does; written like the second one: 296, `this` leaves ESI) and the
// two addends of the last m_0C sum (a second climb and 19 hand forms from here: 29). h11c 375 -> 355:the random byte as `Next() & 0xFF`, the lift vector named. Its three failure
// exits share one tail in the game (`push flag; jmp`), ours keeps copies. h9c 454 -> 375: the model table through one pointer local (fewer `this` uses: `this` is
// ESI as in the game, 422) and the side offset in a named float before the m_00 store (375). Left: d EBX / route EDI are
// swapped in ours, and the game does the side offset on the x87 with float constants. Older notes: w59c 454, unchanged: the game's `this` is ESI (ReleaseCar's this, no copy at its 7 sites) and route EDI (Place's this needs `mov esi,edi`, then `this` is reloaded from [ebp+8] after the call), push edi shrink-wrapped after the entry checks; ours the swap; tried: SpawnRelease as a macro (`w->ReleaseCar` direct: 545, this still EDI), d declared before route (454, same); w22a 516 -> 454: `a2` is passed to Setup as the game does, a raw dword push, which VC emits only when the callee's parameter is also unsigned char (probe build/agent_w22a/t1.cpp: `g(int, unsigned char)` pushes the dword, `g(int, int)` movzx's), so Setup 0x1A7210 is now `Setup(int type, unsigned char flags)` (include/traffic/trafficcar.h, traffic_003.cpp, still MATCH; decorated name ...QAE_NHE@Z); w22a leads: the game re-reads the key-loop bound `movsx edx,[esi+0x34450]` at the loop bottom (ours keeps it in a register; a volatile read gives 445 but is not plausible), `this` in ESI (ReleaseCar's this=ESI) and route in EDI where ours has them swapped (a `CTrafficRoute *placed` alias for Place folded: same 454); the game's three failure tails (`Release(d, flag); FreeRoute(route); return 0`) are tail-merged only where the registers agree, which follows from the this/route swap; older: structure/branches/callee order identical but `this` is homed in EDI and route in ESI (game: this reloaded from [ebp+8], route EDI, cur/t ESI), which also makes ReleaseCar 0x1A3970 take this=EDI/car=ESI instead of this=ESI/car=EAX and regresses it; kept under #if 0 so ReleaseCar keeps matching, the harness uses a stand-in; tried: BindLaneBody forceinline helper (not inlined under inline_depth(0)), open-coded loops, operand order of the pending checks, CONV_STACK_THIS/CONV_STACK pins (no change), this copy local (folded), volatile seed pointer (worse))
CB3TrafficVehicle *CB3TrafficSystem::SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, CTrafficPath *path, float pathParam,
                                           float nodeValue, float timeValue, unsigned char a0, unsigned char a1, unsigned char a2)
{
    CTrafficCar *route;
    CB3TrafficVehicle *d;
    if (((unsigned char *)this)[0x363BE] != 0 || type == 0 || m_pendingHead == 0 || m_pendingHead->m_108 == 0)
        return 0;
    if (type == 7) {
        if (m_numPending + 3 > m_363AB)
            return 0;
    } else if (m_numPending + 2 > m_363AB) {
        return 0;
    }
    d = PopPending();
    route = AdvanceRouteCursor();
    if (route == 0) {
        if (d != 0) {
            SpawnRelease(this, d, false);
            return 0;
        }
        return 0;
    }
    if (d == 0) {
        FreeRoute(route);
        return 0;
    }
    // The model table: keys at +0x34390, bodies at +0x343F0, count at +0x34450.
    for (int i = 0; i < *((signed char *)this + 0x34450); i++) {
        const int *keys = (const int *)((char *)this + 0x34390) + i * 2;
        if (key0 == keys[0] && key1 == keys[1]) {
            d->m_body = *(CTrafficBody **)((char *)this + 0x343F0 + i * 4);
            d->m_176 = (unsigned char)i;
            break;
        }
    }
    if (!d->Setup(type, a2)) {
        SpawnRelease(this, d, false);
        FreeRoute(route);
        return 0;
    }
    unsigned r = ((CRandomGen *)&m_seedA)->Next();
    float side = (int)(r % 1000 - 500) * 0.0001f + 0.5f;
    route->m_00 = nodeValue;
    if (!((CTrafficRoute *)route)->Place(path, pathParam, side, 1)) {
        SpawnRelease(this, d, false);
        FreeRoute(route);
        return 0;
    }
    // matching: the equal arms emit no instruction (the compare of two registers is dropped) but count one more use of `d`,
    // which decides who gets EBX (m7s). The two objects are never the same.
    if ((void *)route == (void *)d)
        d->m_route = (CTrafficRoute *)route;
    else
        d->m_route = (CTrafficRoute *)route;
    d->m_speed = route->m_2C;
    route->m_4A = d->m_index;
    route->m_4D = (unsigned char)type;
    route->m_24 = timeValue;
    if (d->m_body != 0) {
        route->m_08 = d->m_body->boxMin.z;
        route->m_0C = d->m_body->boxMax.z;
    }
    d->m_128 = (float)(((CRandomGen *)&m_seedA)->Next() & 0xFF);     // the game's `and eax,0xff`, no movzx
    d->m_17a |= 1;
    ((CTrafficCar *)d->m_route)->UpdateFrame();
    d->m_matrix = ((CTrafficFrame *)((char *)this + 0x2F430))[((CTrafficCar *)d->m_route)->m_49].m;
    d->m_matrix.row[3] += d->m_matrix.row[1] * d->m_120;
    if (!(d->m_174 & 4) || type == 8)
        ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)d);
    d->m_171 = 0;
    d->m_c9 = a0;
    if (type == 7 || type == 8 || type == 9) {
        int n = (type == 7) + 1;
        CB3TrafficVehicle *cur = d;
        for (int k = 0; k < n; k++) {
            CB3TrafficVehicle *t = PopPending();
            if (t == 0) {
                SpawnRelease(this, d, false);
                FreeRoute(route);
                return 0;
            }
            t->m_body = cur->m_body;
            t->m_176 = cur->m_176;
            if (!t->Setup(type, a2)) {
                SpawnRelease(this, d, false);
                SpawnRelease(this, t, false);
                FreeRoute(route);
                return 0;
            }
            cur->m_trailer = t;
            t->m_10c = (int)cur;
            t->m_speed = cur->m_speed;
            t->m_c9 = a0;
            if (t->m_body != 0)
                route->m_0C = t->m_138 + (t->m_body->boxMax.z + cur->m_134);
            t->m_128 = (float)(((CRandomGen *)&m_seedA)->Next() & 0xFF);
            t->m_17a |= 1;
            t->m_matrix = cur->m_matrix;
            if (type == 8 || type == 9)
                t->m_138 = t->m_134;
            if (type == 8)
                ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
            cur = t;
        }
    }
    if (mask == 0)
        return d;
    CB3TrafficVehicle *t = PopPending();
    if (t == 0) {
        SpawnRelease(this, d, true);
        FreeRoute(route);
        return 0;
    }
    for (int j = 0; j < *((signed char *)this + 0x34450); j++) {
        const int *keys = (const int *)((char *)this + 0x34390) + j * 2;
        if (e2 == keys[0] && e3 == keys[1]) {
            t->m_body = *(CTrafficBody **)((char *)this + 0x343F0 + j * 4);
            t->m_176 = (unsigned char)j;
            break;
        }
    }
    if (!t->Setup(mask, a2)) {
        SpawnRelease(this, t, false);
        SpawnRelease(this, d, true);
        FreeRoute(route);
        return 0;
    }
    d->m_trailer = t;
    t->m_10c = (int)d;
    t->m_speed = d->m_speed;
    if (t->m_body != 0)
        route->m_0C = t->m_body->boxMax.z + t->m_138 + d->m_134;
    CRandom *rng = (CRandom *)&m_seedA;
    rng->a = (rng->a << 16) + (rng->a >> 16);
    rng->a += rng->b;
    rng->b += rng->a;
    t->m_128 = (float)(rng->a & 0xFF);
    t->m_17a |= 1;
    t->m_matrix = d->m_matrix;
    ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
    t->m_171 = RandomLane();
    t->m_c9 = a1;
    return d;
}
#pragma inline_depth()
#endif

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

// FUNCTION: 0x001a0b00
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car)
{
    if (car->m_flags & CARFLAG_PENDING_LINK)
        return;
    for (int i = 0; i < path->numLanes; i++) {
        const CLaneEntry *entry = &g_laneEntries[path->lane[i]];
        if (entry->info->key == (int)car->pathParam + 4 + offset) {
            if (CarCheckLane(car, car->m_4D, &car->m_4C, &car->m_48, entry))
                car->m_flags |= CARFLAG_PENDING_LINK;
            else
                car->m_flags &= ~CARFLAG_PENDING_LINK;
            return;
        }
    }
}

// esc553: TestEdgeBit 0x1A4150's body as StepLink expands it (the game materialises the bool: setne; test al,al).
static inline bool EdgeBitSet(int side, unsigned short index)
{
    if (g_trafficSystem.m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];        // f38m: TestEdgeBit's matching body (StepLink 124 -> 106)
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    return (bits & mask) != 0;
}

// ---------------------------------------------------------------------------------------------
// p84_world

#include "physics/corona.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

extern SFxGlowOwner g_fxGlowOwner;                      // 0x005A9A00 (the corona effects object)

// f38m, Streak 0x1A55D0 (25 holds): CONV_STACK on origin / vel / racer in all 7 combinations, each with both add
// orders: 25-35 (only vel alone keeps 25). The origin load is hoisted in front of the t store with or without the
// pin. FxGlowStreak's parameter order (include/physics/corona.h) is the untested lead for the call set-up, after
// the StepLaneSpan / NextTable result (docs/research/batches/f38m.md).
// f38o: that lead is closed. The call set-up already has the game's instruction order (size, vel, &pos, owner
// pushed, then b in ECX and a in EAX = the declaration right to left); only the scratch registers differ (game vel
// ECX / size EAX / &pos EDX), which follows from the first half: the game loads `racer` into EDX before the multiply
// while pt is still live in EAX. Also 25-55: pos-first add 29, origin / racer->pos pointer locals 29, the vector
// locals declared first 29, the size expression in the argument list 32, pos computed before up 55.
extern struct CB3EffectsManager g_effectsManager;  // 0x005A9A00

// The per-lane tables a car's m_38 points to (p246_world): limits indexed by the car's m_47.
struct CLaneLimits
{
    float *limit;                       // +0x00 gap limit
    float *behind;                      // +0x04 limit toward the car behind
    float *ahead;                       // +0x08 limit toward the car ahead
    float  tolerance;                   // +0x0C
};

static __forceinline float UnitSignOf(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}

// h3d 0x1A0B70, 23 -> MATCH: `gap -= m2` through a `float &` local. VC then treats the difference as a register
// variable (loads it early, multiplies without destroying it), which no by-value local or helper gave. Merged-arm
// forms (each m2 arm with its own result) 157-207.
// FUNCTION: 0x001a0b70 (history: 23; f29a (23 holds, 29 more forms, specs build/agent_f29a/tm1.py..tm4.py, docs/research/batches/f29a.md; the w41 whole-program link also scores 23): reading of the rows: VC hoists the load of the Abs result as early as its register is free; the game's sits in XMM2 right after the fstp because d2 is still live in XMM0, ours waits for XMM0 (after the sign's first store), and the game then loads the sign into XMM0 and multiplies sign * difference without destroying XMM2, as VC does for a register VARIABLE (block 1's `over`) but never for an expression temporary. Same code (23): the difference kept in `result`, `lim2`, `param` or a function-wide `over` shared with block 1 (one statement or `= Abs(d2); -= m2`), `(a2 -= m2)` inside the product, `(Abs(d2) - m2) * UnitSignOf(d2) * 0.15f`, `0.15f * (..)`, a by-value `SignedF(sign, v)` helper, a `LaneSteer(d, m)` helper with an `over` local, the same helper with a constant dead-zone flag shared by both blocks, a pointer-cast sign that writes its parameter in one statement. Other: `(Abs(d2) - m2) * (UnitSignOf(d2) * 0.15f)` 20 but the wrong product (the constant times the sign first: not kept), `result = (..) * 0.15f; result *= sign` 31, `d2 = sign * (..)` 40, a pointer-cast sign with a `u` local 52-56, a named sign local 52, an inline-asm sign helper (mov eax / and / or) 195-220 (EAX is saved around it; the game's sign is plain C). f18b (23 holds, 16 more forms of the last product, specs build/agent_f18b/tm1.py / tm2.py): VC always computes `Abs(d2) - m2` into a fresh register and multiplies by the sign from memory (`subss xmm0,xmm1; mulss xmm0,[sign]`); the game has the difference in a register VARIABLE (XMM2, loaded while d2 is still in XMM0), loads the sign into XMM0 and multiplies sign * difference, exactly the shape of the first block, where `over` is a two-use variable. Same code (23): `a2 -= m2` as its own statement, `0.15f * (sign * a2)`, a `const float &` sign helper, a `SignedOver(d, over)` helper, `m2 = Abs(d2) - m2`. Worse: `ad` + named sign local 52 (the sign gets a second slot, frame +4), sign helpers that write through `*(unsigned *)&x` 52, `sign * 0.15f * (Abs(d2) - m2)` or a helper taking (d, m) 40 (sign body before the fabs), `d2 = UnitSignOf(d2)` 52, an in-place `ToUnitSign(d2)` by reference 38 (d2 homed in memory), `result = sign; result *= a2; result *= 0.15f` 79. What keeps a single-use difference a variable in the game is open. f16b 29 -> 23:the neighbour loop reads `((CLaneLimits *) car->m_38)->behind[car->m_47]` / `->ahead[..]` in each arm with no `t` / `idx` locals: VC hoists the two common loads itself, m_38 into ECX and m_47 into EAX as the game ((1) below is done; a `t` local alone or an `idx` local alone: 29). Left: only (2), the last product. f16b tried for it without change (same code): `float ad = Abs(d2); result = UnitSignOf(d2) * (ad - m2) * 0.15f`, `(ad - m2) * UnitSignOf(d2) * 0.15f`, the product then `result *= 0.15f` as two statements, `ad -= m2`, function-scope `over` and `m` shared with the first block; a named `sign` local 52-58. The first block's product matches because `over` is already in XMM2 for its compare. Older notes: near-miss, structure/branches/callees/x87 helpers right:orig keeps the 0.0f constant in XMM6 (hoisted) and spills result at S+8 with the Abs temp at S+4, ours result at S+4/Abs temp S+8 and zero reloaded from XMM0/memory; tried: own = *limit local, count/result declaration order, result=0 in both else arms; esc310: datacheck says the game reads 0.44704/0.12/0.15 from const objects outside the float pool (0x3A5958, 0x3A5A44, 0x384A80), but opaque nogl externs score 55-64 against the literals' 29, so keep the literals; f5b (29, no change): what is left today is (1) the neighbour loop's hoisted loads, game t = m_38 in ECX then idx = m_47 in EAX, ours EAX / ECX (`idx` declared before `t` gives the registers but loads idx first: 48 together with (2)'s one-expression form), (2) the last product: the game loads Abs(d2) into XMM2 right after the fstp, builds the sign, then `subss xmm2,m2; mulss sign,xmm2`; ours loads it after the sign's first store and multiplies by the sign from memory. `UnitSignOf(d2) * a2 * 0.15f` = same code (29), `UnitSignOf(d2) * (Abs(d2) - m2) * 0.15f` evaluates the sign first (48), an `ad` local 29, a named `sign` local 58)
// Steering offset toward the closest slower car on this car's lane (and, unless one was found on the lane itself,
// on its two neighbouring lanes), averaged over the cars found and clamped to +-12% of the car's m_00.
float TrafficCarLaneOffset(CTrafficCar *car)
{
    CTrafficPath *path = GetTrafficPath(car->path);
    CLaneLimits *lim = (CLaneLimits *) car->m_38;
    float *limit = &lim->limit[car->m_47];
    if (0.0f > *limit) {
        return 0.0f;
    }
    int count = 0;
    float result = 0.0f;
    unsigned char done = false;
    CTraffic traffic;
    CTrafficCar *n = traffic.NearestNeighbour(path, car);
    if (n) {
        float dist = path->curve.DistanceBetween(n->pathParam, car->pathParam);
        float own = *limit;
        if (own > Abs(dist)) {
            float va = Abs(car->m_2C - car->m_00 * 0.447039992f);
            if (va > Abs(n->m_2C - n->m_00 * 0.447039992f)) {
                count = 1;
                float m;
                CLaneLimits *nl = (CLaneLimits *) n->m_38;
                if (!nl || (0xFF == n->m_47)) {
                    m = own;
                } else {
                    m = (nl->limit[n->m_47] + own) * 0.5f;
                }
                float over = Abs(dist) - m;
                if (Abs(over) > m * 0.119999997f) {
                    result = UnitSignOf(dist) * over * 0.150000006f;
                    done = true;
                } else {
                    result = 0.0f;
                }
            } else {
                result = 0.0f;
            }
        }
    }
    if (car->m_flags & 1) {
        int i = (int) car->pathParam;
        const char *row = (const char *) path->curve.m_table->m_08 + i * 18;
        car->m_42 = row[0xE];
        car->m_43 = row[0xF];
        car->m_3C = *(const unsigned short *)(row + 4);
        car->m_3E = *(const unsigned short *)(row + 6);
    }
    if (!done) {
        {
            int k = 0;
            while (k < 2) {
                float lim2;
                int other;
                unsigned char lane;
                if (k == 0) {
                    lim2 = ((CLaneLimits *) car->m_38)->behind[car->m_47];
                    other = car->m_3C;
                    lane = car->m_42;
                } else {
                    lim2 = ((CLaneLimits *) car->m_38)->ahead[car->m_47];
                    other = car->m_3E;
                    lane = car->m_43;
                }
                CTrafficPath *p2 = GetTrafficPath(lane);
                if (lim2 >= 0.0f) {
                    if (p2) {
                        if (other != 0xFFFF) {
                            float param = car->pathParam - Floor(car->pathParam) + other;
                            CTrafficCar *n2 = p2->CarNear(param);
                            if (n2) {
                                float d2 = path->curve.DistanceBetween(n2->pathParam, param);
                                if (((CLaneLimits *) car->m_38)->tolerance > Abs(d2)) {
                                    count++;
                                    float m2;
                                    CLaneLimits *nl = (CLaneLimits *) n2->m_38;
                                    if (nl && (0xFF != n2->m_47)) {
                                        if (!k) {
                                            m2 = ((nl->ahead)[n2->m_47] + lim2) * 0.5f;
                                        } else {
                                            m2 = ((nl->behind)[n2->m_47] + lim2) * 0.5f;
                                        }
                                    } else {
                                        m2 = lim2;
                                    }
                                    float gap = Abs(d2);
                                    float &over = gap;      // stepped through a reference: stays in its own register
                                    over -= m2;
                                    result = UnitSignOf(d2) * over * 0.150000006f;
                                }
                            }
                        }
                    }
                }
                k++;
            }
        }
    }
    if (count == 0) {
        return 0.0f;
    }
    float hi = car->m_00 * 0.119999997f;
    float lo = 0.0f - hi;
    return ClampF(result / count, lo, hi);
}

// FUNCTION: 0x001a0f50
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other)
{
    CVec4 d;
    d.v = _mm_sub_ps(g_trafficFrames[self->m_49].m.row[3].v, g_trafficFrames[other->m_49].m.row[3].v);
    float gap = self->m_0C - other->m_08 + d.Length();
    if (gap < 0.0f)
        gap = 0.0f;
    unsigned char type = self->m_4D;
    if (type == 3 || type == 5)
        gap -= 1.5f;
    else if (type == 4)
        gap -= 3.5f;
    return gap;
}

// FUNCTION: 0x001a33b0
bool CB3TrafficSystem::StepLaneChoice(int value, int idx)
{
    struct SSeg { int m_00, lo, hi, m_0C, m_10, m_14; };
    struct SSegData { char m_pad[0xA4]; SSeg *segs; int numSegs; };
    unsigned char &cur = ((unsigned char *)this)[0x363A7 + idx];
    SSegData *d = (SSegData *)m_data;
    unsigned char b = cur;
    SSeg *s = &d->segs[b];
    if (b == d->numSegs - 1 && value == 0) {
        cur = 0;
        return true;
    }
    if (b == 0 && value == d->segs[d->numSegs - 1].hi) {
        cur = (unsigned char)(d->numSegs - 1);
        return true;
    }
    if (value > s->hi) {
        cur = b + 1;
        return true;
    }
    if (value < s->lo) {
        cur = b - 1;
        return true;
    }
    return false;
}

// FUNCTION: 0x0019f3b0 ?SettleOnLane@CTrafficCar@@QAE_NXZ
// f39b 34 -> MATCH: Place 0x1A03F0 takes `mode` as its LAST parameter (path, param, offset, mode) and the mode
// byte is passed directly at both sites: evaluated first (right to left), it holds EAX while m_34 / pathParam load
// into ECX / EDX before the pushes, and at the occ site its load stays below the path select. History:
// (NONMATCHING near-miss, best 34: esc332 wrote the found loop's test `lane[..] != occ->m_49` (the game's cmp cl,dl has the lane byte as the left operand and loads lane from its stack copy first: 43 -> 34); left: the occ->Place set-up hoists the mode load above the path select (game loads it right before the pushes; mode passed directly in the call, a route pointer local, a path local: 55; the else-site form makes no difference) and the else-site Place pushes m_34/pathParam from eax/ecx instead of ecx/edx; esc258 declared i before lane (48 -> 43, now g_laneCars ESI / i EDI as the game); left: the occ->Place set-up loads mode before the path select (game after; passing occ->mode directly or a path local first: 48) and the last loop folds [esp+0x14]; older note: CTrafficRoute::Clear (0x1A0600) is this=EAX in the game but ECX in our build, so both Clear sites differ; the regalloc diff is in the lane loops (game: g_laneCars in ESI, i in EDI; ours swapped); g_laneCars index order (lane+laneBase)[i] kept; tried: lane local vs global, i declared first vs lane first (both 64), dec-before-store, do-while ancestor walk, row local, (laneBase+lane)[i], lane[i+laneBase] (all 64: the add order is canonicalised), CTrafficRoute local for Clear/Place (no change); suspect: the callee Clear's convention (fix 0x1A0600 first); best score 64)
// f9a (34 holds): the game loads m_34, pathParam and mode into registers before the first push at both Place sites
// (ECX/EDX/EAX at the else site), ours interleaves loads and pushes. Tried: a __forceinline PlaceCar(car, path,
// param, m34) helper that reads car->mode itself at both sites 55 (else site only: 34, same code), one taking only
// the path 55, float locals for m_34/pathParam at the else site in either order 34 (same code), at the occ site 55,
// mode passed directly 55.
bool CTrafficCar::SettleOnLane()
{
    int i = pathParam;
    unsigned char *lane = g_laneCars;
    CTrafficPath *p = GetTrafficPath(path);
    int count = p->curve.m_table->count;
    if (i >= count) {
        i = count - 1;
    }
    unsigned char c = lane[i + p->laneBase];
    if (c == m_49) {
        return true;
    }
    if (TRAFFICCAR_NONE == c) {
        for (; i >= 0; i--) {
            if (lane[i + p->laneBase] != TRAFFICCAR_NONE) {
                break;
            }
            lane[i + p->laneBase] = m_49;
        }
        return true;
    }
    CTrafficCar *occ = &g_trafficCars[c];
    bool found = false;
    unsigned char k = m_49;
    if (k != TRAFFICCAR_NONE) {
        do {
            CTrafficCar *x = &g_trafficCars[k];
            if (k == c) {
                found = true;
            }
            k = x->behind;
        } while (TRAFFICCAR_NONE != k);
    }
    if (found) {
        if (pathParam > occ->pathParam) {
            float speed = occ->m_2C;
            ((CTrafficRoute *) occ)->Clear();
            SettleOnLane();
            ((CTrafficRoute *) occ)->Place(GetTrafficPath(occ->path), occ->pathParam, occ->m_34, occ->mode);
            occ->m_2C = speed;
            return true;
        }
        for (; i >= 0; --i) {
            if (lane[i + p->laneBase] != occ->m_49) {
                break;
            }
            lane[i + p->laneBase] = m_49;
        }
    } else if (pathParam < occ->pathParam) {
        float speed = m_2C;
        ((CTrafficRoute *) this)->Clear();
        ((CTrafficRoute *) this)->Place(p, pathParam, m_34, mode);
        m_2C = speed;
    }
    return true;
}

// ---- p305_worl: per-car speed controller (0x19F560) ----
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
CSlotCar *__stdcall Func_111750(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero);   // 0x111750 (gamemodes/modes007.h)

namespace {
struct SCarBodyView { char m_pad0[0xE88]; float halfLength; };                              // body +0xE88
struct SFlowCarView { char m_pad0[0x1390]; CVec4 pos; SCarBodyView *body; };                    // racer +0x1390 / +0x13A0
struct SRacerView   { char m_pad0[0x40]; CVec4 pos; SCarBodyView *body; char m_pad54[0x18FA - 0x54]; unsigned char active; };
}

// The game calls Length / Dot out of line at some of UpdateSpeed's sites and expands them at the others.
#pragma inline_depth(0)
static __forceinline float LengthCall(const CVec4 &v) { return v.Length(); }
static __forceinline float DotCall(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// Has the car manager brake for a racer in front of this driver's car.
static __forceinline void BrakeForRacer(CRacer *racer, CB3TrafficVehicle *by) { Func_111750(&g_carMgr, (CRacer *)by, racer, 1); }

// i9v 357 -> 320: `fr` is computed after the early return as in the game (0x19F5F0), which only pays (alone: 419) with the second
// half reading its own copies of the frame and driver pointers (the game loads the frame into ESI there: 0x19FA1D, 0x19FB63) and a
// counter per loop.
// m7s: one driver variable for the whole function and numFlow reused for the racer count.
// m11s 320 -> 249: TrafficCarGap is a plain function again (as an inline copy it clobbers every XMM register, so no zero could live in
// XMM3 across its calls), and the driver escapes g_trafficFrozen (the game reads it after the m_18 store, 0x19FDEB).
// m12s / m13s 249 -> 0: equal arms on c around the m_1C store and on drv around `mode = 4` and `lat`. The weight for drv must not sit on
// a vector value: around the d.v statement it exchanges XMM0 and XMM1 (26-100).
// FUNCTION: 0x0019f560 (MATCH m13s. History: m11s 249; i9v 320; h17c 379 -> 357 (link 462 -> 448): h16c's climbed body with both Func_111750 calls in
// BrakeForRacer, now that the parameters are (mgr, other, racer, zero) as at 0x19F824 / 0x19F9EB; frame and homes of drv and c
// as the game's. Left: the game keeps fr ([esp+0x14]) and both loop counters ([esp+0x24], [esp+0x1c]) in memory only; a
// counter per loop 368, fr after the early return 419, references / struct members for them fold. In the link `this` is
// EAX (game EDI). h13c 371 holds: the BrakeForRacer wrapper on this form 472, with the racer loop's length
// called out of line as in the game 414 (the call alone 400), 396 after a climb of about 100 builds; c still takes EBX there,
// the game keeps drv in EBX and c in ESI. h12c 505 -> 371: one `d` for the function, the racer count kept in numFlow, the lateral
// Dot calls out of line, and the car behind read as g_trafficFrames[behind] (0x19FA31: the frame of that index, not of its
// m_49). Three climbs ended at 371. w49y: wrapping BOTH Func_111750 calls in `static __forceinline void BrakeForRacer(CRacer *, CB3TrafficVehicle *)` (esc568) gives the stand-in the game's convention (racer=EBX, mgr=ESI, ret 8; one wrapped site alone changes nothing), but the score goes 505 -> 599: c then coalesces with the precoloured EBX (game: c in ESI + `mov ebx,esi`, drv kept in EBX through the loop, i and fr in stack slots, frame 0x58 vs 0x48). `inline __declspec(noinline) float LengthOf(const CVec4 &)` on the racer loop's d.Length() (the game calls 0x13C10 out of line there, expands it in the flow loop) takes the wrapped form 599 -> 531 (557 insns, game 531) but is still 26 worse than this 505 (LengthOf alone on the direct calls: 518); tsweep -inlT 40..64: only T40 moves it (521) and loses 3 MATCHes. Reverted to the direct calls; variants in build/agent_w49y/tm_wrap_lenof.cpp. esc435: 0.153846160f (2/13, pool 0x3B1E38; was the rounded 0.153846f) and `mps = m_00 * 0.44704f` named before the * 0.55 / * 1.45 (ours folded the two constants into one): 524 -> 510; instruction stream, branches and constants follow the original, but registers differ: game keeps this=EDI, driver=EBX, loop car=ESI and the frame pointer in a stack slot reloaded at each use (mine this=EBX, frame=ESI, driver spilled), has a 0x58 frame (two CVec4 temporaries) vs mine 0x48, and inlines CVec4::Length only in the flow-car loop and the behind-car block (out of line 0x13C10 in the racer loop and the owner block) while inlining Dot(forward) in both loops; tried: plain, volatile frame pointer (stack layout closer, registers still differ), fixed racer view offset)
void CTrafficCar::UpdateSpeed(int numFlow, bool skipA, bool skipB)
{
    if (mode == 0)
        return;
    CB3TrafficVehicle *drv = &g_trafficDrivers[m_4A];
    if ((drv->m_174 & 4) && drv->m_type != 8) {
        m_18 = m_00 * 0.44704f - m_2C;
        m_2C = m_18 + m_2C;
        m_2C = MaxF(m_2C, 0.0f);
        return;
    }
    CTrafficFrame *fr = &g_trafficFrames[m_49];
    if (mode != 2 && mode != 6 && mode != 7) {
        mode = 1;
        stopDistance = -1.0f;
    }
    float reach, latLimit, dist, along;
    CVec4 d;
    if (g_trafficNoBlink) {
        reach = 30.0f;
        latLimit = 4.0f;
    } else {
        reach = 35.0f;
        latLimit = 10.0f;
    }
    if (!(drv->m_174 & 6)) {
        for (int i = 0; i < numFlow; i++) {
            SFlowCarView *c = (SFlowCarView *)g_flowCars[i];
            d.v = _mm_sub_ps(c->pos.v, fr->m.row[3].v);
            dist = d.Length();
            along = d.Dot(fr->m.row[2]);
            if (dist < reach && along > 0.0f) {
                float gap = dist - (c->body->halfLength + m_08 + 2.0f);
                gap = MaxF(gap, 0.0f);
                if (m_2C > gap * 0.5f && (mode == 1 || stopDistance < 0.5f)) {
                    if (!(skipA || skipB)) {
                        // Equal arms, here and at `lat`: no instruction and no effect, but each compare counts as one more use of
                        // drv (EBX) or c (ESI), which gives them the game's registers (m13s).
                        if ((int)drv > 0)
                            mode = 4;
                        else
                            mode = 4;
                        if ((int)c > 0)
                            m_1C = TrafficCarJitter(this);
                        else
                            m_1C = TrafficCarJitter(this);
                    }
                    float lat;
                    if ((int)drv > 0)
                        lat = DotCall(d, fr->m.row[0]);
                    else
                        lat = DotCall(d, fr->m.row[0]);
                    if (lat > -latLimit && lat < latLimit && Abs(d.y) < 2.0f && m_2C > 10.0f) {
                        BrakeForRacer((CRacer *)c, drv);
                        break;
                    }
                }
            }
        }
        if (!(drv->m_174 & 2)) {
            numFlow = g_raceState.numRacers;    // the parameter again, as in the game
            for (int i = 0; i < numFlow; i++) {
                SRacerView *r = (SRacerView *)g_raceState.racers[i];
                if (r && r->active) {
                    d.v = _mm_sub_ps(r->pos.v, fr->m.row[3].v);
                    dist = LengthCall(d);
                    along = d.Dot(fr->m.row[2]);
                    if (dist < reach && along > 0.0f) {
                        float gap = dist - (r->body->halfLength + m_08 + 2.0f);
                        gap = MaxF(gap, 0.0f);
                        if (m_2C > gap * 0.5f && (mode == 1 || stopDistance < 0.5f)) {
                            if (!(skipA || skipB)) {
                                mode = 4;
                                m_1C = TrafficCarJitter(this);
                            }
                            float lat = DotCall(d, fr->m.row[0]);
                            if (lat > -latLimit && lat < latLimit && Abs(d.y) < 2.0f && m_2C > 10.0f) {
                                BrakeForRacer((CRacer *)g_slotCars[i].car, drv);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    CTrafficFrame *frame = fr;              // i9v: the second half's own copy of the frame pointer
    CB3TrafficVehicle *&lead = drv;         // one driver variable for the whole function (m7s); from here on the car ahead
    if (behind != TRAFFICCAR_NONE && !(lead->m_174 & 4)) {
        CTrafficCar *k = &g_trafficCars[behind];
        d.v = _mm_sub_ps(g_trafficFrames[behind].m.row[3].v, frame->m.row[3].v);
        float gap = k->m_0C - m_08 + d.Length() - 2.5f;
        m_04 = gap;                         // both stores are in the game
        m_04 = MaxF(gap, 0.0f);
        gap = m_04;
        if (gap < m_14) {
            float want = gap / m_14;
            want *= k->m_2C;
            want = MaxF(MaxF(want, gap * 0.8f), 0.0f);
            if (m_2C > want && (stopDistance < 0.0f || m_04 < stopDistance)) {
                stopDistance = m_04;
                mode = 3;
                m_18 = (want - m_2C) * 0.153846160f;
            }
        }
    }
    if (m_owner != TRAFFICCAR_NONE && !(lead->m_174 & 4)) {
        lead = &g_trafficDrivers[m_owner];
        if (g_trafficFrozen) {
            if (!lead->m_route || TrafficCarGap((const CTrafficCar *)lead->m_route, this) > 15.0f)
                m_owner = TRAFFICCAR_NONE;
        } else {
            if (((unsigned char *)lead)[0x5E] != path) {
                d.v = _mm_sub_ps(((CVec4 *)((char *)lead + 0x30))->v, frame->m.row[3].v);
                float lat = DotCall(d, frame->m.row[0]);
                if (lat < -3.5f || lat > 3.5f)
                    m_owner = TRAFFICCAR_NONE;
            }
            if (lead->m_17a & 1)
                m_owner = 0;
        }
    }
    if (m_owner != TRAFFICCAR_NONE && !(lead->m_174 & 4)) {
        float gap;
        if (g_trafficFrozen) {
            gap = TrafficCarGap((const CTrafficCar *)lead->m_route, this);
        } else {
            d.v = _mm_sub_ps(((CVec4 *)((char *)lead + 0x30))->v, frame->m.row[3].v);
            gap = LengthCall(d) - 2.5f;
        }
        gap = MaxF(gap, 0.0f);
        if (gap < m_14) {
            float share = gap / m_14;
            float want = MaxF(MaxF(share * lead->m_speed, gap * 0.8f), 0.0f);
            if (m_2C > want && (stopDistance < 0.0f || stopDistance > gap)) {
                stopDistance = gap;
                mode = 5;
                m_18 = (want - m_2C) * 0.153846160f;
            }
        }
    }
    switch (mode) {
    case 2:
        m_18 = stopDistance * 0.8f - m_2C;
        m_18 = MinF(m_18, 0.0f);
        break;
    case 3:
    case 5:
        break;
    case 4:
        m_18 = m_1C;
        break;
    case 6: {
        float mps = m_00 * 0.44704f;
        m_18 = (mps * 0.55f - m_2C) * 0.153846160f;
        break;
    }
    case 7: {
        float mps = m_00 * 0.44704f;
        float f = mps * 1.45f - m_2C;
        if (!(m_flags & CARFLAG_PENDING_LINK))
            m_18 = f * 0.153846160f;
        else
            m_18 = f * 0.285714298f;   // 2/7: game 0x3B1E30 (esc308)
        break;
    }
    default:
        m_18 = m_00 * 0.44704f - m_2C;
        if (!g_trafficFrozen && m_47 != 0xFF && m_38 != 0)
            m_18 = TrafficCarLaneOffset(this) + m_18;
        m_18 = ClampF(m_18, -0.1f, 0.08f);
        break;
    }
    m_2C = m_18 + m_2C;
    m_2C = MaxF(m_2C, 0.0f);
}

// FUNCTION: 0x0019fec0
float TrafficCarJitter(const CTrafficCar *car)
{
    if (car->m_1C < -0.1f || car->m_1C > g_k3A69C4)
        return car->m_1C;
    unsigned u = g_trafficRandom.Int();
    float r = (float)u * g_breakerRandScale * 5.0f - 2.0f;
    return ClampF(r, -0.15f, 0.12f);
}

// FUNCTION: 0x001a1000 ?CarCheckLane@@YG_NPAUCTrafficCar@@HPAE1PBUCLaneEntry@@@Z
// f39c 28 -> MATCH, three parts: (1) one `p` reused for the three percentages (XMM0) and a running `sum` that
// starts at 0.0f and takes the first with `sum += p` (the game's `movaps xmm2,xmm0` before the branch; a plain
// copy `sum = p` gives 12: the copy gets XMM1 ahead of the 0.01 constant and the second sum destroys it);
// (2) the speed written through a pointer local declared AFTER the first percentage, as `*speed = *speed * p` in
// the first two arms (a register load of m_24 times p; `car->m_24 = car->m_24 * p` folds the load: 29, and the
// pointer declared before p: 28); (3) the last arm as `p * *speed` (the folded `mulss xmm0,[ecx+0x24]`).
// Older forms (28-33): three p0/p1/p2 variables, `*=`, a speed local, CSE'd expressions without variables (33),
// a `float pct` local, helpers, a loop over the columns (133).
// The caller 0x1A0B00 passes p4c = &car->m_4c and p48 = &car->m_48 (EBX/EDI, car in ECX).
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry)
{
    float r = (float)g_trafficRandom.Int() * g_breakerRandScale;
    const int *tbl = *(const int **)entry;
    float sum = 0.0f;
    float p = (float)tbl[v - 1] * 0.01f;
    sum += p;
    float *speed = &car->m_24;
    if (r < sum) {
        *speed = *speed * p;
        *p48 = 0;
        return false;
    }
    p = (float)tbl[v + 5] * 0.01f;
    if (r < p + sum) {
        *speed = *speed * p;
        *p48 = 1;
        *p4c = 1;
        return true;
    }
    p = (float)tbl[v + 11] * 0.01f;
    *speed = p * *speed;
    *p48 = 1;
    *p4c = 0;
    return true;
}

// Points a link ring at its 2-byte buffer (ResetAll expands it for the four rings of every node).
static __forceinline void InitLinkRing(CLinkRing *r, unsigned char *buf)
{
    r->data = buf;
    r->capacity = 2;
}

// FUNCTION: 0x001a10e0 (matched: a 255-node memset, the rings set through InitLinkRing in a k loop (the game's
// node+0x60 base and data/data/cap/cap order), and the tail scalars stored through the weights pointer)
// Clears the traffic world (called once from CB3World::Construct, 0x1A9CF9): drivers, lane records, road nodes with
// their four 2-byte slot rings, the lane key tables and the lane-choice weights.
// Clears the whole traffic system: drivers, cars, road nodes (with their link rings), the 12
// key/value slots and the lane weight tables, back to their start-of-level state.
void CB3TrafficSystem::ResetAll()
{
    memset(m_drivers, 0, sizeof(m_drivers));
    for (int driver = 0; 254 > driver; driver += 1) {
        ((CB3TrafficVehicle *) m_drivers[driver])->Reset();
    }
    memset(m_cars, 0, sizeof(m_cars));
    for (int car = 0; car < 254; ++car) {
        ResetCarFields((CTrafficCar *) m_cars[car]);
    }
    memset((char *) this + 4, 0, 255 * sizeof(CRoadNode));
    for (int nodeIndex = 0; nodeIndex < 255; nodeIndex++) {
        CRoadNode *node = &((CRoadNode *)((char *) this + 4))[nodeIndex];
        memset(node->m_pad94, 0, 8);
        for (int link = 0; link < 4; link++)
            InitLinkRing(&node->m_ring[link], &node->m_pad94[link * 2]);
    }
    int *values = (int *)((char *) this + 0x343F0);
    int *keys = (int *)((char *) this + 0x34390);
    for (int slot = 0; 12 > slot; slot++) {
        keys[0] = 0;
        keys[1] = 0;
        *values = 0;
        keys += 2;
        values++;
    }
    ((unsigned char *) this)[0x34450] = 0;
    *(int *)((char *) this + 0x374F8) = 1;
    *(int *)((char *) this + 0x374FC) = 1;
    float *weights = (float *)((char *) this + 0x37408);
    weights[24] = 0.225f;
    weights[25] = 0.925f;
    ((int *) weights)[-2] = 0;
    ((int *) weights)[-1] = 0;
    for (int lane = 0; lane < 8; lane++) {
        weights[lane] = 0.1f;
        weights[8 + lane] = 0.35f;
        weights[16 + lane] = 0.7f;
    }
}

// FUNCTION: 0x001a2770
// esc90: an `entries` local per iteration drops the dead `add eax,ebx`; `numFixed > 0` gives the game's `jbe`.
// esc185: SetLaneByKey takes the key BY VALUE (SLaneKey {lo,hi}, g_laneKeys' real type): the by-value copy gives the
// game's SIB order [entries+offset] (int pair arguments gave [offset+entries] in every form tried, best score 2).
void CB3TrafficSystem::SetLanesFromData()
{
#define DATA ((CTrafficDataEx *)m_data)
    int slot = 0;
    for (; slot < ((signed char *)this)[0x34450] - DATA->numFixed; slot++) {
        CSpawnEntry *e = DATA->tables[0].entries;
        SetLaneByKey(*(SLaneKey *)&e[slot].keyA, slot);
    }
    if (DATA->numFixed > 0) {
        if (DATA->fixedMask & 1) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[0], slot);
            slot++;
        }
        if (DATA->fixedMask & 2) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[1], slot);
            slot++;
        }
        if (DATA->fixedMask & 4) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[2], slot);
            slot++;
        }
        if (DATA->fixedMask & 8) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[3], slot);
            slot++;
        }
        if (DATA->fixedMask & 0x10)
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[4], slot);
    }
#undef DATA
}

// One point of a traffic path's lane table (0x12 bytes, CDistanceTable::m_08): per side (0..3) the
// offset into the next path and which path it leads to.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};
typedef char CheckSize_CLanePoint[sizeof(CLanePoint) == 0x12 ? 1 : -1];

// h1d 93 -> 83: `l` is read inside each arm and the point table is read as table->m_08 at each use: the loop body matches.
// Left: the game copies cur EAX -> EBP and loads keep into AL after _ftol2, ours loads keep into BL before the call, so
// count / table sit in EBP / EBX+spill instead of EBX / EBP; `mov cx,bx; dec cx` vs `lea`. Tried, about 160 forms: cur as
// ushort / int / through __int64 (115, 246), end as if/else (84-102), `table->count - 1` re-read (the game's dec, 105+),
// guarded do-while (83), CONV_EXPOSE(cur), side as nested ?:, min as ?: (all 83).
// FUNCTION: 0x001a0750
// h3d 83 -> MATCH: (1) the clamp re-reads the member and steps the 16-bit local (`last = (unsigned short)table->count;
// last--;`, not `count - 1`): the `dec cx` and every register home follow (83 -> 18); (2) the distance clamp as if / else
// with a store per arm, not `?:` (18 -> 0). History: f13a 230 -> 93: `w` is read in each arm after its own 0xFF test (the game has two `mov si,[esi+edi*2]`), the isLast arm comes first with `w > back`, and p is `&points[i]` inside the loop (VC's own strength reduction gives the `sub esi,0x12` walk and frees a register: frame is now the game's `push ecx`). Left: the game moves cur EAX -> EBP after _ftol2 and loads keep into AL after the call; ours keeps cur in EAX and loads keep into BL before the call (so count EBP / points EBX+spill instead of EBX / EBP), and `mov cx,bx; dec cx` is still `lea`. Tried f13a: `unsigned short last = keep ? ..` without `end` (keep in AL, count/points right, but cur coalesces with last in ECX: `inc ecx`, frame 8: 109), `int cur` (cvttss2si, 243), table->m_08 read inside the loop (149), `last = count; last--` (same lea). Older note, esc427 230: the game clamps `last` with a 16-bit `mov cx,bx; dec cx` where ours has `lea ecx,[edi-1]`; `last = (unsigned short)count; last--;` folds to the same lea (no change, reverted); instruction stream equivalent, same shape (walking pointer p, separate points[idx] check), but register homes/spills differ: orig count=EBX, points=EBP, p=ESI, side=EDI, isLast kept in AL, frame is push ecx; mine spills count/isLast/cur (sub esp,8) and keeps side in EBP; tried: ptr-walk vs indexed, HasLaneLink helper (setne materialised), inline check, cur as ushort)
// Finds the first point (searching down from the car's position) of the lane table where this lane joins
// another path; *link receives that path, *dist and *pos the offset into it and the point's position.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CTrafficPath *path = GetTrafficPath(m_path);
    unsigned cur = (unsigned) m_30;
    unsigned end = keep ? cur + 1 : (m_48 > 1 ? cur + 1 : cur + 3);
    CDistanceTable *table = path->curve.m_table;
    int count = table->count;
    unsigned short last = (unsigned short) end;
    if (last >= table->count) {
        last = (unsigned short) table->count;
        last--;
    }
    int side;
    if (lane) {
        side = keep ? 0 : 2;
    } else {
        side = keep ? 1 : 3;
    }
    for (int i = last; i >= (unsigned short) cur; i--) {
        CLanePoint *p = &((CLanePoint *) table->m_08)[i];
        bool isLast = i >= count - 1;
        int idx = (unsigned short) i;
        if (idx >= count) {
            continue;
        } else if (idx < 0 || 0xFF == ((CLanePoint *) table->m_08)[idx].link[side]) {
            continue;
        }
        if (keep) {
            unsigned char l = p->link[side];
            if (l == 0xFF) {
                continue;
            }
            unsigned short w = p->offset[side];
            *link = &g_trafficPaths[l];
            if (w == 0) {
                *dist = 0.0f;
                *pos = (float) i + 1.0f;
            } else {
                *dist = (float) w - 1.0f;
                *pos = (float) i;
            }
            return true;
        }
        unsigned char l = p->link[side];
        if (l == 0xFF) {
            continue;
        }
        unsigned short w = p->offset[side];
        *link = &g_trafficPaths[l];
        if (isLast) {
            unsigned short back = (i - cur - 1);
            if (back > 4) {
                back = 4;
            }
            *pos = (i - back);
            if (w > back)
                *dist = (float)(w - back);
            else
                *dist = 0.0f;
            return true;
        }
        *pos = (float) i;
        *dist = (float) w;
        return true;
    }
    return false;
}

// FUNCTION: 0x001a03f0 ?Place@CTrafficRoute@@QAE_NPAUCTrafficPath@@MMH@Z
// f39b/f39c: `mode` is the LAST parameter (SettleOnLane 0x19F3B0 34 -> MATCH; this body stays MATCH).
// esc395 123 -> MATCH: each neighbour link store goes through trafficlight.h's GetTrafficCar after the
// explicit 0xFF test (its redundant null check keeps the `add reg,0x63DCB0` pointer unfolded; in the
// second/third arms the pointer is taken before the self->ahead store), the distance pair through an
// element pointer (the game's dead `lea`), `j` declared before the firstCar test, and the last loop indexed.
// Puts the car on the lane of `path` at path parameter `param` (lateral offset `offset`) and links it into
// the lane's car list, ordered by path parameter.
bool CTrafficRoute::Place(CTrafficPath *path, float param, float offset, int mode)
{
    CONV_STACK(path);
    unsigned char *laneCars = g_laneCars;
    CTrafficCar *self = (CTrafficCar *)this;
    int idx = (int)param;
    self->mode = (unsigned char)Min(mode, 2);
    self->pathParam = param;
    self->m_34 = ClampF(offset, 0.2f, 0.8f);
    self->path = path->m_47;
    self->m_flags |= 0x10;
    if (idx > 0) {
        CDistanceEntry *e = &path->curve.m_table->entries[idx];
        self->m_20 = e->distance - e[-1].distance;
    } else {
        self->m_20 = path->curve.m_table->entries[idx].distance;
    }
    self->m_2C = self->m_00 * 0.44704f;
    unsigned char c = laneCars[path->laneBase + idx];
    if (c != 0xFF) {
        CTrafficCar *other = &g_trafficCars[c];
        if (other->pathParam >= self->pathParam) {
            unsigned char next = other->ahead;
            self->ahead = next;
            if (next != 0xFF)
                GetTrafficCar(next)->behind = self->m_49;
            self->behind = other->m_49;
            other->ahead = self->m_49;
            for (int j = idx; j >= 0; j--) {
                unsigned char *slot = &laneCars[path->laneBase + j];
                if (*slot != other->m_49)
                    break;
                *slot = self->m_49;
            }
            return true;
        }
        while (self->pathParam > other->pathParam) {
            if (other->behind == 0xFF)
                goto noCar;
            other = &g_trafficCars[other->behind];
        }
        unsigned char next = other->ahead;
        if (next != 0xFF) {
            CTrafficCar *n = GetTrafficCar(next);
            self->ahead = next;
            n->behind = self->m_49;
        } else {
            self->ahead = 0xFF;
        }
        self->behind = other->m_49;
        other->ahead = self->m_49;
        return true;
    }
noCar:
    unsigned char first = path->firstCar;
    int j = idx;
    if (first != 0xFF) {
        CTrafficCar *f = GetTrafficCar(first);
        self->ahead = first;
        f->behind = self->m_49;
    }
    path->firstCar = self->m_49;
    for (; j >= 0; j--) {
        if (laneCars[path->laneBase + j] != 0xFF)
            break;
        laneCars[path->laneBase + j] = self->m_49;
    }
    return true;
}


// ---------------------------------------------------------------------------------------------
// Per-frame update of the traffic world's road sections (called from CB3World::Prepare, 0x1AA5C1).

// What the world's m_data (+0x00) points to for the section table (the level's traffic description).
struct CTrafficSection                  // 0x18 bytes
{
    int            m_00;
    int            lo;                  // +0x04 first value (a racer's section key) in the section
    int            hi;                  // +0x08 last value in the section
    char           m_pad0C[4];
    unsigned char *nodes;               // +0x10 indices into the world's nodes
    unsigned char  numLinks;            // +0x14
    unsigned char  numNodes;            // +0x15
    char           m_pad16[2];
};
struct CTrafficSections
{
    char              m_pad00[0xA4];
    CTrafficSection  *sections;         // +0xA4
    int               numSections;      // +0xA8 (read as a dword by the loop, as a byte by the neighbours)
};

// The world as 0x1A28B0 reads it: the node array at +0x04 (0x118 bytes each) and the per-racer section state.
struct CTrafficWorldView
{
    CTrafficSections *m_data;           // +0x00
    CRoadNode         m_nodes[1];       // +0x04
    char              m_pad11C[0x363A7 - 0x11C];
    unsigned char     m_section[2];     // +0x363A7 per local racer: the section it is in
    unsigned char     m_spansLeft[2];   // +0x363A9 per local racer: spans still to step
    char              m_pad363AB[2];
    unsigned char     m_numNodes;       // +0x363AD
    char              m_pad363AE[0x363B7 - 0x363AE];
    unsigned char     m_stepMode;       // +0x363B7
    unsigned char     m_flushMode;      // +0x363B8
    char              m_pad363B9[0x363BB - 0x363B9];
    unsigned char     m_active;         // +0x363BB
};

// 0x1A3470: span in EAX, four stack arguments (ret 0x10). f38m: `span` is declared after `world`: every call site
// finishes the span address (`lea eax,..`) before it pushes `world`, which is right-to-left evaluation of
// (world, span, a, b, racer); with span declared first `push world` came one row early at all three sites.
void __stdcall StepLaneSpan(CTrafficWorldView *world, const CLaneSpan *span, int a, int b, int racer);

// A local racer's object: slot 6 gives the key matched against the sections' [lo, hi].
struct CRacerSlot6
{
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual int GetSectionKey();
};
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_racers IN_OBJECT(g_world, 0x12b7d0, char (*)[])  // 0x0073A1D0 (0x27E0 bytes each)

// h1d 113 -> MATCH: a plain indexed racer loop (VC makes the pointer walks); m_section[r] re-read in every arm of the
// neighbour choice (a `cur` local lets `cur - 1` fold to 0 in the == 1 arm); j exposed (its own slot in the game); and a
// copy of r inside the span loop, which keeps m_spansLeft[racerIndex] as [r + world + 0x363A9] with r in EDI. f13a: the
// section search stores list[0] inside the loop and the three sections are walked by index.
// FUNCTION: 0x001a28b0
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b)
{
    if (world->m_active) {
        if (world->m_flushMode) {
            for (int i = 0; i < world->m_numNodes; i++) {
                CRoadNode *node = &world->m_nodes[i];
                {
                    int link = 0;
                    while (link < node->m_links->numLinks) {
                        node->FlushLink(link);
                        link++;
                    }
                }
            }
            return;
        }
        if (world->m_stepMode) {
            for (int i = 0; i < world->m_numNodes; i++) {
                world->m_nodes[i].StepLinks(a, b);
            }
            return;
        }
        for (int r = 0; r < g_numLocalRacers; r++) {
            char *racer = g_racers + r * 0x27E0;
            int key = ((CRacerSlot6 *) racer)->GetSectionKey();
            CTrafficSection *list[3];
            int count = world->m_data->numSections;
            for (int k = 0; k < count; k++) {
                list[0] = &world->m_data->sections[k];
                if (key > list[0]->hi) {
                    continue;
                } else if (key < list[0]->lo) {
                    continue;
                }
                world->m_section[r] = k;
                break;
            }
            CTrafficSection *sec = list[0];
            for (unsigned char n = 0; n < sec->numNodes; n++) {
                world->m_nodes[sec->nodes[n]].RefreshTimes(0.0f, false);
            }
            unsigned char prev, prev2;
            if (world->m_section[r] == 0) {
                prev = world->m_data->numSections - 1;
                prev2 = world->m_data->numSections - 2;
            } else if (world->m_section[r] == 1) {
                prev = world->m_section[r] - 1;
                prev2 = world->m_data->numSections - 1;
            } else {
                prev = world->m_section[r] - 1;
                prev2 = world->m_section[r] - 2;
            }
            list[1] = &world->m_data->sections[prev];
            list[2] = &world->m_data->sections[prev2];
            for (int j = 0; j < 3; j++) {
                CONV_EXPOSE(j);         // the game keeps j in [esp+0x10] (stored and reloaded every pass)
                CTrafficSection *s = list[j];
                world->m_spansLeft[r] = s->numLinks;
                while (world->m_spansLeft[r] > 0) {
                    int racerIndex = r;
                    StepLaneSpan(world, &((CLaneSpan *) s->m_00)[world->m_spansLeft[racerIndex] - 1], a, b, racerIndex);
                    world->m_spansLeft[r]--;
                }
            }
        }
    }
}

// The inlined copy of TestEdgeBit (0x1A4150) in UpdateRacerSection.
static __forceinline bool EdgeBitSet(const CB3TrafficSystem *tw, int side, unsigned short index)
{
    if (tw->m_hasEdgeBits == 0)
        return false;
    // f38m: TestEdgeBit's matching statements (36 -> 6); the result as one expression here (if/return: 22).
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    return (bits & mask) != 0;
}

// CB3TrafficVehicle::Remove (0x1A75A0) with ReleaseRoute (0x1A8C30), CB3TrafficSystem::FreeRoute (0x1A3A80) and
// CTrafficCar::Reset (0x1A0940) inside it, as LTCG expands them into StepLaneSpan.
static __forceinline void FreeRouteInline(CB3TrafficSystem *sys, CTrafficCar *route)
{
    ResetCarFields(route);
    route->behind = sys->m_routeCursor->m_49;
    sys->m_routeCursor = route;
    ClearSlotBit(sys->m_freeRoutes, route->m_49);
    route->m_flags &= ~CARFLAG_FREE;
}

static __forceinline void ReleaseRouteInline(CB3TrafficVehicle *d)
{
    if (d->m_route) {
        ((CTrafficCar *)d->m_route)->Unlink();
        d->m_route->Clear();
        FreeRouteInline(&g_trafficSystem, (CTrafficCar *)d->m_route);
        d->m_route = 0;
    }
    if (d->m_link) {
        d->m_link = 0;
        d->m_linkDist = -1.0f;
    }
}

static __forceinline void RemoveInline(CB3TrafficVehicle *d)
{
    d->m_17a |= 1;
    ReleaseRouteInline(d);
    if (g_trafficFrozen) {
        if (d->m_trailer)
            d->m_trailer->Remove();
    } else if (d->m_trailer && !(d->m_174 & 2)) {
        d->m_trailer->Remove();
    }
    g_trafficSystem.ReleaseCar(d, true);
    d->m_174 = 0;
}

// FUNCTION: 0x001a3470 (MATCH; m63x 52 -> 0, plain C++, the four CONV_STACK pins and CONV_EXPOSE(path) gone. Two causes: RunLink is a member of the
// node (its `this` is set up last: `point` then leaves EBX to the point index, node gets EDI), and `end = hi` stands in the else arm.
// h1d: `start` is its own variable, assigned before the next FindLinkAfter; the two finds write two position locals.)
// Steps one lane span [a, b] of a path (CLaneSpan: lane-edge positions, path, kind). Depending on the kind and the world's
// mode flag it either marks the span's edge-bit pairs and runs the junction links inside it (RunLink), or clears the pairs
// and releases the traffic cars standing in it. `racer` selects the bit of each pair; `a`/`b` pass through to RunLink.
void __stdcall StepLaneSpan(CTrafficWorldView *view, const CLaneSpan *span, int a, int b, int racer)
{
    CB3TrafficSystem *world = (CB3TrafficSystem *)view;
    CTrafficPath *path = &g_trafficPaths[span->path];
    int lo, hi;
    if (span->a <= span->b) {
        lo = span->a;
        hi = span->b;
    } else {
        lo = span->b;
        hi = span->a;
    }
    unsigned short first = (unsigned short)(path->laneBase + lo);
    unsigned short last = (unsigned short)(path->laneBase + hi);
    if ((span->kind == 0 && world->m_363BC != 0) || ((span->kind == 1 || span->kind == 2) && world->m_363BC == 0)) {
        for (unsigned short k = first; k <= last; k++) {
            unsigned short idx = k >> 2;
            unsigned char bit = (unsigned char)((k % 4) * 2) + (unsigned char)racer;
            g_edgeBits[idx] |= (unsigned char)(1 << bit);
        }
        CRoadNetwork *net = 0;
        int point, nextPoint, pos, nextPos;
        CRoadNode *node = net->FindLinkAtOrBefore((const CJunction *)path, lo, &point, &pos);
        CRoadNode *next = net->FindLinkAfter((const CJunction *)path, lo, &nextPoint, &nextPos);
        int start = lo;
        while (node->m_links->point[point] <= hi) {
            int end;                        // m63x: set in each arm, so hi is read three times and stays in ESI over the loop's head
            if (next) {
                int stop = next->m_links->point[nextPoint];
                end = (stop <= hi) ? stop : hi;
            } else {
                end = hi;
            }
            node->RunLink(point, start, end, racer, a, b, 1);
            if (end >= hi)
                return;
            start = end;
            point = nextPoint;
            node = next;
            next = net->FindLinkAfter((const CJunction *)path, node->m_links->point[point], &nextPoint, &nextPos);
        }
        return;
    }

    for (unsigned short k = first; k <= last; k++) {
        unsigned short idx = k >> 2;
        unsigned char bit = (unsigned char)((k % 4) * 2) + (unsigned char)racer;
        g_edgeBits[idx] &= ~(unsigned char)(1 << bit);
    }
    while (lo <= hi) {
        unsigned char id = world->m_laneMask[path->laneBase + lo];
        if (id == 0xFF)
            return;
        CTrafficCar *car = (CTrafficCar *)&world->m_cars[id];
        if (car->pathParam > (float)hi)
            return;
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)&world->m_drivers[car->m_4A];
        lo = (int)car->pathParam;
        if ((driver->m_174 & 4) && driver->m_type != 8)
            return;
        if (driver->m_10c != 0)
            return;
        if (!EdgeBitSet(world, racer, (unsigned short)(path->laneBase + lo)))
            RemoveInline(driver);
        else
            lo++;
    }
}

// FUNCTION: 0x001a3110 ?UpdateRacerSection@@YGXHPAUCTrafficWorldView@@MH@Z
// 0x1A1... caller: CB3TrafficSystem::Update (0x1A26EC), per local racer idx: key = the racer's section key (ECX), t on the stack.
// Steps the racer's section when StepLaneChoice says it moved, otherwise works through the current section's lane spans.
// History of the match: UpdateLinks's / StepLink's key is an `unsigned short` (esc537), the span's path is a
// `const CTrafficPath *` local before the kind test (f10a), the inlined edge test uses TestEdgeBit's statements
// (f38m, 36 -> 6) and StepLaneSpan declares `span` after `world` (f38m, 6 -> 0: the game finishes `lea eax,span`
// before `push world`).
void __stdcall UpdateRacerSection(int key, CTrafficWorldView *world, float t, int idx)
{
    CONV_STACK(world);
    CB3TrafficSystem *tw = (CB3TrafficSystem *)world;
    unsigned char prev = world->m_section[idx];
    CTrafficSection *sec;
    if (tw->StepLaneChoice(key, idx)) {
        CTrafficSections *data = world->m_data;
        if (prev != data->numSections - 1 && prev != 0)
            tw->m_363BC = prev < world->m_section[idx];
        else if (world->m_section[idx] == 0 || world->m_section[idx] == 1)
            tw->m_363BC = 1;
        else
            tw->m_363BC = 0;
        sec = &data->sections[world->m_section[idx]];
        world->m_spansLeft[idx] = sec->numLinks;
        for (unsigned char n = 0; n < sec->numNodes; n++) {
            CRoadNode *node = &world->m_nodes[sec->nodes[n]];
            if (!(node->m_links->m_pad0C & 2))
                node->RefreshTimes(t, true);
        }
        return;
    }
    sec = &world->m_data->sections[world->m_section[idx]];
    if (world->m_spansLeft[idx] > 0) {
        StepLaneSpan(world, &((const CLaneSpan *)sec->m_00)[world->m_spansLeft[idx] - 1], 0, 0, idx);
        world->m_spansLeft[idx]--;
        return;
    }
    // The world's mode bytes are passed straight through as the bool arguments (no != 0 test in the game).
    for (unsigned char n = 0; n < sec->numNodes; n++) {
        CRoadNode *node = &world->m_nodes[sec->nodes[n]];
        node->UpdateLinks(*(bool *)&world->m_flushMode, idx, (*(unsigned short **)sec->m_pad0C)[n], t, *(bool *)&world->m_stepMode);
    }
    // Traffic cars that would be left ahead of the racer's span: remove them (unless scripted).
    for (int i = 0; i < sec->numLinks; i++) {
        const CLaneSpan *span = &((const CLaneSpan *)sec->m_00)[i];
        if (span->b < span->a)
            continue;
        const CTrafficPath *path = &g_trafficPaths[span->path];
        int p;
        if (!span->kind)
            p = span->b;
        else
            p = span->a;
        unsigned short laneBase = path->laneBase;
        unsigned char slot = tw->m_laneMask[laneBase + p];
        if (slot == 0xFF)
            continue;
        CTrafficCar *car = (CTrafficCar *)tw->m_cars[slot];
        if (EdgeBitSet(tw, idx, (unsigned short)((unsigned)car->pathParam + laneBase)))
            continue;
        if ((int)car->pathParam >= p + 4)
            continue;
        CB3TrafficVehicle *drv = (CB3TrafficVehicle *)tw->m_drivers[car->m_4A];
        if (!(drv->m_174 & 4))
            drv->Remove();
    }
}


// The lane record as 0x1A09F0 reads it (CTrafficRoute's declared view stops at +0x4C).
struct CRouteView
{
    float           m_00;               // +0x00
    char            m_pad04[0x24 - 4];
    float           m_24;               // +0x24
    char            m_pad28[0x30 - 0x28];
    float           m_30;               // +0x30 path parameter
    char            m_pad34[4];
    CDistanceTable *m_38;               // +0x38
    char            m_pad3C[0x47 - 0x3C];
    unsigned char   m_47;               // +0x47
    unsigned char   m_48;               // +0x48
    char            m_pad49[2];
    unsigned char   m_flags;            // +0x4B
    bool            m_4c;               // +0x4C direction (read as a byte, passed on as a bool)
    unsigned char   m_4d;               // +0x4D
};

// f38m/f38o: the last three rows (19) were NextTable's parameter order: declared `NextTable(bool minus, int base,
// unsigned char offset, unsigned char *outCursor)` the call is evaluated right to left as offset (ECX), base (path
// reload into EAX), minus last (EDX, pushed after the link is ready). Other orders: mcbo 0, cmbo 6, bocm 19
// (docs/research/batches/f38m.md, f38o.md). Earlier levers kept: minus/pt/off locals for the k select (esc332).
// `path` is really the junction the route attaches to (its links list nodes and the points along them).
// FUNCTION: 0x001a09f0
void CTrafficRoute::Attach(CTrafficPath *path, bool scripted, bool flags)
{
    CONV_STACK(path);
    const CJunction *junction = (const CJunction *) path;
    CRouteView *r;
    r = (CRouteView *) this;
    if (r->m_flags & ROUTEFLAG_PENDING) {
        return;
    }
    for (int i = 0; i < junction->numLinks; ++i) {
        CRoadNode *node = &g_roadNodes[junction->links[LINK_NODE][i]];
        if (node->m_links->point[junction->links[LINK_POINT][i]] != (int) r->m_30) {
            continue;
        }
        if (!scripted && !flags) {
            int offset = node->PickOffset((unsigned char *) & r->m_4c, r->m_4d, junction->links[LINK_POINT][i], &r->m_24);
            r->m_48 = offset;
            r->m_38 = node->NextTable(r->m_4c, junction->links[LINK_POINT][i], offset, &r->m_47);
        }
        bool minus = r->m_4c != 0;
        int pt = junction->links[LINK_POINT][i];
        int off = r->m_48;
        const int k = minus ? pt - off : pt + off;
        r->m_00 = *(float *) node->m_00[k];
        CDistanceTable *table = r->m_38;
        if (0 == table && !g_trafficFrozen) {
            if (!g_trafficNoBlink) {
                const float j = g_trafficRandom.Float() - 0.5f;
                float scaled = (j + j) * r->m_00;
                r->m_00 += scaled * 0.15f;
            }
        }
        return;
    }
}

#include "core/matrix.h"
#include "core/maths.h"

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x0019f030
// Builds a route frame: the position row is the weighted sum of `a`'s rows, the forward row the weighted sum
// of `b`'s rows (normalised); then up = forward x ref and right = up x forward, each normalised.
// esc392: the header inlines (operator*(float), Vec4Add, Vec4Cross) expand at inline_depth() while each
// CVec4::Normalise call sits at inline_depth(0): the pragma switches per statement inside the body, so the
// game's out-of-line 0x11640 calls and its inlined vector maths come from one function. The convention
// (w=EAX, b=ECX, a=EDX, out=ESI, ref pushed) needs GetFrame's call to go through BuildRouteFrameAt (R11).
void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref)
{
#pragma inline_depth()
    out->row[3] = Vec4Add(Vec4Add(Vec4Add(a->row[0] * w->x, a->row[1] * w->y), a->row[2] * w->z), a->row[3] * w->w);
    out->row[2] = Vec4Add(Vec4Add(Vec4Add(b->row[0] * w->x, b->row[1] * w->y), b->row[2] * w->z), b->row[3] * w->w);
#pragma inline_depth(0)
    out->row[2].Normalise();
    CVec4 *up = &out->row[1];       // the game takes the row address before the cross product
#pragma inline_depth()
    *up = Vec4Cross(out->row[2], *ref);
#pragma inline_depth(0)
    up->Normalise();
#pragma inline_depth()
    out->row[0] = Vec4Cross(out->row[1], out->row[2]);
#pragma inline_depth(0)
    out->row[0].Normalise();
}
#pragma inline_depth()

// ---------------------------------------------------------------------------------------------
// p185_world: traffic model loading

#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"

extern int g_btvLoadMark;               // 0x003F7644 (-1 until the first load step)
bool FixupLoadedModel(void *buffer);    // 0x000310F0 (buffer=ESI)

// The load state kept in the tail of g_trafficSystem (the world object is 0x37xxx bytes).
struct CTrafficLoadView
{
    char          m_pad0000[0x34390];
    CgsID         vehicleIds[12];       // +0x34390 vehicles whose .btv model is loaded, one after the other
    void         *buffers[24];          // +0x343F0 destination per vehicle
    signed char   count;                // +0x34450
    char          m_pad34451[0x374F0 - 0x34451];
    bool          done;                 // +0x374F0 set by the load queue when the file is in
    signed char   cur;                  // +0x374F1 vehicle being loaded
    char          m_pad374F2[2];
    int           handle;               // +0x374F4 queue handle of the pending load
    int           m_374F8;
    int           state;                // +0x374FC 1/0x18 = restart, 2 = start next, 3 = wait, 0x17 = finished
};

// FUNCTION: 0x001a4260
// Steps the state machine that streams each traffic vehicle's .btv model through the load queue; returns true once idle/finished.
bool CB3TrafficSystem::UpdateModelLoad()
{
    CONV_STACK_THIS();
    CTrafficLoadView *load = (CTrafficLoadView *)this;
    if (g_btvLoadMark == -1)
        g_btvLoadMark = 0;
    switch (load->state) {
    case 1:
    case 0x18:
        load->cur = 0;
        load->done = false;
        load->handle = 0;
        load->state = 2;
    case 2:
        if (load->cur >= load->count) {
            load->state = 0x17;
            return true;
        } else {
            int laneIndex = g_vehicleList.IndexOf(load->vehicleIds[load->cur]);
            char path[0x28];
            g_vehicleList.GetVehiclePath(path, *(CgsID *)g_laneKeys[laneIndex]);
            strcat(path, ".btv");
            load->done = false;
            int bufferSize = (g_statusTable.mode == 2) ? g_statusTable.m_rec824[0].size : g_statusTable.m_rec364[0].size;
            load->handle = g_loadQueue.Load(path, &load->done, load->buffers[load->cur], bufferSize);
            load->state = 3;
            return false;
        }
    case 3:
        if (load->done) {
            if (load->handle)
                FixupLoadedModel(load->buffers[load->cur]);
            load->handle = 0;
            load->cur++;
            if (load->cur == load->count) {
                load->state = 0x17;
                return true;
            }
            load->state = 2;
        }
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// 0x1A13F0: the traffic load step (a CB3World::Prepare step; traffic=EAX, returns al), written from the
// disassembly (0x1A13F0-0x1A1DE2). States (+0x374F8; ResetAll sets 1): 1/0x18 take the
// twelve model locks, 2 collects the vehicle ids of the level's spawn tables, 3 loads the traffic models
// (UpdateModelLoad) and registers their physics stats, 4 (re-run on every call, returns true) resets the
// drivers, lane records, nodes, junctions, lane entries and lights from the level's traffic data.
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

#define g_trackTable73A164 IN_OBJECT(g_world, 0x12b764, int **)  // 0x0073A164 (track data table; [2] = its point count)
extern const unsigned char g_trackVariantLanes[][3];    // 0x0039EE90 (per g_trackVariants entry)
void __stdcall StepSectionLoad(CLoadWorld *world, float t);

#define TW_AT(T, off) (*(T *)((char *)tw + (off)))

static __forceinline void TrafficLoad_AddId(CB3TrafficSystem *tw, CgsID id)
{
    TW_AT(CgsID, 0x34390 + TW_AT(signed char, 0x34450) * 8) = id;
    TW_AT(signed char, 0x34450)++;
}

// An axle back off the lane; ClearAxle below with m_points stored earlier (the game's schedule here).
static __forceinline void TrafficLoad_ClearAxle(CTrafficAxle *a)
{
    a->m_path = 0xFF;
    a->m_point = -1;
    a->m_driver = 0xFF;
    a->m_points = 0;
    a->m_quad.v[0] = 0xFFFF;
    a->m_quad.v[1] = 0xFFFF;
    a->m_quad.v[2] = 0xFFFF;
    a->m_quad.v[3] = 0xFFFF;
    a->m_pos.x = 0.0f;
    a->m_pos.y = 0.0f;
    a->m_pos.z = 0.0f;
    a->m_pos.w = 0.0f;
    a->m_dir.x = 0.0f;
    a->m_dir.y = 1.0f;
    a->m_dir.z = 0.0f;
}

// One of the six (id, ..) lists of the traffic data (pointer at +off, count at +off+4, 0x18-byte entries).
static __forceinline void TrafficLoad_AddList(CB3TrafficSystem *tw, int off)
{
    for (int i = 0; i < *(int *)((char *)tw->m_data + off + 4); i++) {
        // written whole in the loop: through TrafficLoad_AddId the game's low-store-before-high-load order goes away
        TW_AT(CgsID, 0x34390 + TW_AT(signed char, 0x34450) * 8) = *(CgsID *)(*(char **)((char *)tw->m_data + off) + i * 0x18);
        TW_AT(signed char, 0x34450)++;
    }
}

// An optional single id (mask bit at +0xB5, id at data+k*8).
static __forceinline void TrafficLoad_AddMasked(CB3TrafficSystem *tw, int bit, int off)
{
    if (*((unsigned char *)tw->m_data + 0xB5) & bit) {
        CgsID id = *(CgsID *)((char *)tw->m_data + off);
        if (id > 0)
            TrafficLoad_AddId(tw, id);
    }
}

// The body keeps aligned locals (and esp), which would re-home the register parameters of the same-TU callees
// ReleaseCar/StepLinks...; the callees are therefore called through wrappers that hold no aligned object (esc43).
static __forceinline bool TrafficLoad_ModelLoad(CB3TrafficSystem *tw) { return tw->UpdateModelLoad(); }
static __forceinline void TrafficLoad_Init(CB3TrafficSystem *tw) { tw->Init(); }
static __forceinline void TrafficLoad_SetLanes(CB3TrafficSystem *tw) { tw->SetLanesFromData(); }
static __forceinline void TrafficLoad_Section(CB3TrafficSystem *tw) { StepSectionLoad((CLoadWorld *)tw, 0.0f); }
static __forceinline bool TrafficLoad_NodeInit(CRoadNode *node, const CNodeLinks *links) { return node->Init(links); }
// esc65: the same for CVehicleStats::Register 0x134AC0: called directly from this aligned body it took EBX away
// from CValueRegistry::Register 0x1AEDB0 (two levels down) and EDX from RegisterFloat 0x1AEE20 in the final link.
static __forceinline void TrafficLoad_RegisterStats(CVehicleStats *s, CgsID id) { s->Register(id); }

#define tw this
// m8s (9 forms of the node clear loop, 5 holds): walked node, block borders, counted down, do-while 5; the +0x110 array through a pointer 34-71.
// FUNCTION: 0x001a13f0 (matched, m9s 5 -> 0, 61 builds: the springs stored length, force, damping, height with a literal 5000.0f (5 -> 1; any
// read of g_k3A3408, also a dead one or in one half only, 6), and the node clear walks a pointer over m_110 with m_30 reached from it
// (1 -> 0). The literal no longer moves AwardTotal 0x17DBE0: relink m9s_a, that function 0 rows, 0 lost, 0x1A13F0 and 0x1A6A30 gained.
// Older: h16c: 5 after 55 forms; the m_110 clear as a pointer, a do loop or an inline 5-34.
// h12c: 5 holds over a climb of SetDefaults' store orders and the callers' forms; h11c 716 -> 5: ids as whole CgsIDs, m_data read at every use, ClearAxle / ResetCarFields
// / TrackIndexOf inlined, the unsigned 0xFF bytes of the junctions (one EBX constant), memset for the light queue, the lock
// taken in both arms. Left: the spring block's base register is the length field in the game (edi-0x98), the damping
// field here: with the length first and a literal 5000.0f instead of g_k3A3408 it is 1 row, but that literal
// breaks CBreakerState::AwardTotal 0x17DBE0 in the link (f39d); and `[eax+edx]` / `[edx+eax]` in the m_110 clear.)
// esc45: the same-TU callees go through forceinline wrappers, which keeps ReleaseCar 0x1A3970 and StepLinks 0x1A5FE0.
// esc468: the frame's fifth row is one zero-vector store; with four float stores the car loop is unrolled by 2.
bool CB3TrafficSystem::UpdateLoad()
{
    switch (TW_AT(int, 0x374F8)) {
    case 1:
    case 0x18: {
        CLock *lk = g_statusTable.m_rec364;
        int *held = &TW_AT(int, 0x343F0);
        for (; (int)lk < (int)(g_statusTable.m_rec364 + 12); lk++) {
            if (*held == 0) {
                int got;
                if (g_statusTable.mode == 2)
                    got = lk[0x4C].TryAcquire(g_statusTable.mode);
                else
                    got = lk->TryAcquire(g_statusTable.mode);
                *held = got;
                if (!got)
                    return false;
            }
            held++;
        }
        TW_AT(int, 0x374F8) = 2;
    }
    // fall through
    case 2:
        if (tw->m_data) {
            TrafficLoad_AddList(tw, 0x54);
            TrafficLoad_AddList(tw, 0x60);
            TrafficLoad_AddList(tw, 0x6C);
            TrafficLoad_AddList(tw, 0x78);
            TrafficLoad_AddList(tw, 0x84);
            TrafficLoad_AddList(tw, 0x90);
            TrafficLoad_AddMasked(tw, 1, 0);
            TrafficLoad_AddMasked(tw, 2, 8);
            TrafficLoad_AddMasked(tw, 4, 0x10);
            TrafficLoad_AddMasked(tw, 8, 0x18);
            TrafficLoad_AddMasked(tw, 0x10, 0x20);
        }
        TW_AT(int, 0x374F8) = 3;
        // fall through
    case 3: {
        if (!TrafficLoad_ModelLoad(tw))
            return false;
        for (int i = 0; i < TW_AT(signed char, 0x34450); i++) {
            CVehicleStats *s = &g_vehicleStats[i];
            s->m_cfg[0] = 0;
            // CVehicleSprings::SetDefaults in another order
            s->m_springs.mass = 1000.0f;
            s->m_springs.frontSpringLength = 0.2f;
            s->m_springs.frontSpringForce = 60000.0f;
            s->m_springs.frontSpringDamping = 5000.0f;      // m9s: the literal, not g_k3A3408 (6 rows with the object)
            s->m_springs.frontAttachHeight = 0.1f;
            s->m_springs.rearSpringLength = 0.2f;
            s->m_springs.rearSpringForce = 60000.0f;
            s->m_springs.rearSpringDamping = 5000.0f;
            s->m_springs.rearAttachHeight = 0.1f;
            TrafficLoad_RegisterStats(s, TW_AT(CgsID, 0x34390 + i * 8));
        }
        TW_AT(int, 0x374F8) = 4;
    }
        // fall through
    case 4: {
        for (int i = 0; i < 254; i++) {
            char *d = (char *)tw->m_drivers[i];
            ((CB3TrafficVehicle *)d)->Reset();
            TrafficLoad_ClearAxle(&((CTrafficAxle *)d)[0]);
            TrafficLoad_ClearAxle(&((CTrafficAxle *)d)[1]);
            ((CB3TrafficVehicle *)d)->m_index = (unsigned char)i;
        }
        for (int i = 0; i < 254; i++) {
            CVec4 *frame = &TW_AT(CVec4, 0x2F430 + i * 0x50);
            frame[0] = g_vecX;
            frame[1] = g_vecY;
            frame[2] = g_vecZ;
            frame[3] = g_vecOrigin;
            frame[4].v = _mm_setzero_ps();
            CTrafficCar *c = (CTrafficCar *)tw->m_cars[i];
            ResetCarFields(c);
            c->m_49 = 0xFF;                         // the game stores both
            tw->m_cars[i][0x49] = (char)i;
        }
        TrafficLoad_Init(tw);
        tw->m_36340 = g_trackTable73A164[2] / 2;
        tw->m_363AB = 0xFE;
        if (tw->m_data) {
            if (*(unsigned char *)((char *)tw->m_data + 0xB4) & 1) {
                CLink *cur = g_game.current;
                if (cur) {
                    CB3GameMode *mode = cur->mode;
                    if (mode && mode->V36() != 6 && mode->V37() != 3 && mode->V37() != 4)
                        mode->V37();
                }
                TW_AT(unsigned char, 0x363B7) = 1;
            } else {
                TW_AT(unsigned char, 0x363B7) = 0;
            }
            TW_AT(unsigned char, 0x363BA) = (*(unsigned char *)((char *)tw->m_data + 0xB4) >> 1) & 1;
            if (*(unsigned char *)((char *)tw->m_data + 0xB4) & 4) {
                TW_AT(unsigned char, 0x363B8) = 1;
                // m9s: the walk goes over m_110 itself, m_30 behind it by 0xE0 (a CRoadNode pointer gives [edx+eax] or 67 rows)
                unsigned char *flags = ((CRoadNode *)((char *)tw + 4))->m_110;
                for (int n = 0; n < 255; n++, flags += 0x118) {
                    for (int k = 0; k < 4; k++) {
                        flags[k] = 0;
                        ((int *)(flags - 0xE0))[k] = 0;     // node->m_30[k]
                    }
                }
            } else {
                TW_AT(unsigned char, 0x363B8) = 0;
            }
            tw->m_hasEdgeBits = ((void *)g_game.current == (void *)&g_game.crashSetup2P);
            TW_AT(unsigned char, 0x363BE) = 0;
            TrafficLoad_SetLanes(tw);
            TW_AT(unsigned char, 0x363BD) = 1;
            TW_AT(unsigned char, 0x363B2) = 0;
            TW_AT(unsigned char, 0x363B3) = 0;
            do
                TrafficLoad_Section(tw);
            while (TW_AT(unsigned char, 0x363BD));

            // junctions (+0x116EC, 0x20 each) from the 0x58-byte records at data+0x2C
            tw->m_363B0 = *(unsigned char *)((char *)tw->m_data + 0x30);
            for (int i = 0; i < tw->m_363B0; i++) {
                char *rec = *(char **)((char *)tw->m_data + 0x2C) + i * 0x58;
                unsigned char *j = (unsigned char *)tw + 0x116EC + i * 0x20;
                *(char **)j = rec;
                j[0x14] = 0;
                *(int *)(j + 0x10) = -1;
                j[0x15] = 0xFF;
                j[0x16] = 0xFF;
                j[0x17] = 0xFF;
                j[0x18] = 0xFF;
                *(float *)(j + 4) = 0.0f;
                *(float *)(j + 8) = 0.0f;
                *(float *)(j + 0xC) = 0.0f;
                j[0x19] = 0;
                j[0x1A] = 0;
                j[0x1B] = 0;
                *(bool *)(j + 0x1C) = *(int *)(rec + 0x50) == 4;
            }
            // road nodes from the 0x10-byte link lists at data+0x3C
            tw->m_numNodes = *(unsigned char *)((char *)tw->m_data + 0x40);
            for (int i = 0; i < tw->m_numNodes; i++) {
                CRoadNode *node = (CRoadNode *)((char *)tw + 4 + i * 0x118);
                const CNodeLinks *links = (const CNodeLinks *)(*(char **)((char *)tw->m_data + 0x3C) + i * 0x10);
                if (!TrafficLoad_NodeInit(node, links))
                    return false;
                for (int k = 0; k < ((CRoadNode *)((char *)tw + 4 + i * 0x118))->m_links->numLinks; k++) {
                    unsigned char *p = (unsigned char *)&g_trafficPaths[node->m_links->path[k]];
                    p[6 + p[0x48]] = (unsigned char)i;
                    p[0x1E + p[0x48]] = (unsigned char)k;
                    p[0x48]++;
                }
            }
            // lane entries (+0x123CC) from the 8-byte records at data+0x44
            tw->m_363AE = *(unsigned char *)((char *)tw->m_data + 0x48);
            for (int i = 0; i < tw->m_363AE; i++) {
                int *info = (int *)(*(char **)((char *)tw->m_data + 0x44) + i * 8);
                TW_AT(int *, 0x123D0 + i * 8) = info;
                unsigned char *p = (unsigned char *)&g_trafficPaths[info[0]];
                p[0x36 + p[0x49]] = (unsigned char)i;
                p[0x49]++;
            }
            // lights from the 0x18-byte lane sets at data+0x34
            tw->m_numLights = *(unsigned char *)((char *)tw->m_data + 0x38);
            for (int i = 0; i < tw->m_numLights; i++) {
                CTrafficLight *l = &tw->m_lights[i];
                CLightLanes *lanes = (CLightLanes *)(*(char **)((char *)tw->m_data + 0x34) + i * 0x18);
                l->m_phase = 2;
                l->m_phaseStart = 0.0f;
                memset(l->m_queued, 0xFF, sizeof(l->m_queued));
                l->m_lanes = lanes;
                l->m_phaseLength = *(float *)l->m_timing;
            }
            for (int i = 0; i < tw->m_numLights; i++) {
                for (int k = 0; k < ((const unsigned char *)tw->m_lights[i].m_lanes)[0x14]; k++) {
                    int bit = ((const unsigned char *)tw->m_lights[i].m_lanes)[0x10 + k];
                    tw->m_36320[bit / 32] |= 1 << (bit % 32);
                }
            }
        } else {
            tw->m_363B0 = 0;
            tw->m_numNodes = 0;
            tw->m_363AE = 0;
            tw->m_numLights = 0;
        }
        int v = TrackIndexOf(*(const CgsID *)&g_raceState.f0c);
        tw->m_laneChoice[0] = g_trackVariantLanes[v][0];
        tw->m_laneChoice[1] = g_trackVariantLanes[v][1];
        tw->m_laneChoice[2] = g_trackVariantLanes[v][2];
        break;
    }
    }
    return true;
}
#undef tw
#undef TW_AT

#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#define TW_AT(T, off) (*(T *)((char *)tw + (off)))

// An axle back off the lane (TrafficReset_1A1E10 expands it for both axles of every driver).
static __forceinline void ClearAxle(CTrafficAxle *a)
{
    a->m_path = 0xFF;
    a->m_point = -1;
    a->m_driver = 0xFF;
    a->m_quad.v[0] = 0xFFFF;
    a->m_quad.v[1] = 0xFFFF;
    a->m_quad.v[2] = 0xFFFF;
    a->m_quad.v[3] = 0xFFFF;
    a->m_pos.x = 0.0f;
    a->m_pos.y = 0.0f;
    a->m_pos.z = 0.0f;
    a->m_pos.w = 0.0f;
    a->m_dir.x = 0.0f;
    a->m_dir.y = 1.0f;
    a->m_dir.z = 0.0f;
    a->m_points = 0;
}

// FUNCTION: 0x001a1e10 (matched: the axle stores only schedule like the game's as two inlined ClearAxle calls;
// The traffic release (CB3World::Release; traffic on the stack, ret 4). Clears the road nodes, resets the
// drivers and lane records, unregisters the vehicle stats, frees the twelve model locks and parks the load
// state at 0x18. The lock loop compares the pointers as ints, as in UpdateModelLoad, for the game's signed jl.
void __stdcall TrafficReset_1A1E10(void *traffic)
{
    CONV_ALIGN16_OBJ();
    CB3TrafficSystem *tw = (CB3TrafficSystem *)traffic;
    for (int node = 0; node < tw->m_numNodes; node++)
        ((CRoadNode *)((char *)tw + 4))[node].Clear();
    for (int i = 0; i < 254; i++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)tw->m_drivers[i];
        driver->Reset();
        CTrafficAxle *axle = (CTrafficAxle *)driver;
        ClearAxle(&axle[0]);
        ClearAxle(&axle[1]);
    }
    for (int i = 0; i < 254; i++)
        ResetCarFields((CTrafficCar *)tw->m_cars[i]);
    for (int i = 0; i < TW_AT(signed char, 0x34450); i++)
        g_vehicleStats[i].Unregister();
    CLock *lock = g_statusTable.m_rec364;
    int *modelValues = &TW_AT(int, 0x343F0);
    int *modelKeys = &TW_AT(int, 0x34390);
    for (; (int)lock < (int)(g_statusTable.m_rec364 + 12); lock++) {
        if (g_statusTable.mode == 2)
            lock[0x4C].busy = 2;
        else
            lock->busy = 2;
        modelKeys[0] = 0;
        modelKeys[1] = 0;
        *modelValues = 0;
        modelKeys += 2;
        modelValues++;
    }
    tw->m_data = 0;
    TW_AT(signed char, 0x34450) = 0;
    TW_AT(int, 0x374F8) = 0x18;
    TW_AT(int, 0x374FC) = 0x18;
}
#undef TW_AT

// ---------------------------------------------------------------------------------------------
// mvp_loop87: 0x1A4710 CB3TrafficSystem::Render (stdcall(traffic, view), ret 8), written from the disassembly.
// Draws the traffic of one view: (1) the stream-block visibility of the view's batch, (2) the racer's near
// list of traffic drivers (distance gate unless VIP bit 4 of +0x174, LOD, block visibility, frustum, "camera
// inside the car" flag +0x17A bit 1), (3) the FLOW cars (g_flowCars: cars with a physics body, which is what a
// traffic car turns into once it has been hit: they leave the near list), (4) sort / clamp (8 VIPs, 32 cars,
// 32 flow cars), light sampling, (5) the wheel matrices per car (spin about X, front wheels steered about Y)
// and DrawModelAtLod per car, then the flow cars from their own draw view (car+0x1360 / +0x13E0), (6) the
// car lights (0x187C70), (7) the traffic-light glows (0x1A5336-0x1A55C4, CGlowModelRef::Streak 0x1A55D0).
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include "render/water.h"
#include <stdlib.h>
class CViewCamera;
extern float g_trafficDrawDist2;                         // 0x0060E944
#include "core/vec4init.h"
extern SVec4Init g_axisXData;  // 0x004175F0 (1, 0, 0, 0)
extern SVec4Init g_axisYData;  // 0x00417600 (0, 1, 0, 0)
extern CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
extern SVec4Init g_glowVecsData[];  // 0x00417620 (glow colours red / amber / green, then origin offsets (0,0.5,0) (0,-0.5,0))
#define TF(T, p, off) (*(T *)((char *)(p) + (off)))
// esc452: each draw list keeps its count right after its array (game frame: list +0x180 / count +0x480, VIPs
// +0x484 / +0x544, flow +0x548 / +0x948), so the count is re-read after every store through the array.
template <class T, int N> struct SDrawList
{
    T              e[N];
    int            n;
};
#undef TF


// esc60: Advance holds an aligned frame (the CVec4 lane offset), so a direct call from its body re-homes the
// register parameters of the callee (R11/esc44): UpdateLaneLink 0x1A0B00 lost offset=EDX/car=ESI to the stack and
// CTrafficRoute::Attach 0x1A09F0 its this=EBX. Called through these wrappers (no aligned object) both keep the
// game's convention, and then Advance's own `this` arrives in EAX and is copied to ESI as in the game (R3f: it
// is forwarded to UpdateLaneLink's ESI parameter); before, it came directly in ESI.
static __forceinline void CallUpdateLaneLink(CPathLanes *path, CTrafficCar *car)
{
    UpdateLaneLink(path, 3, car);
}
static __forceinline void CallAttach(CTrafficRoute *route, CTrafficPath *path, bool scripted, bool flags)
{
    route->Attach(path, scripted, flags);
}

// FUNCTION: 0x0019f1c0 ?Advance@CTrafficCar@@QAE_N_N@Z
// Moves a lane car along its path by speed * frame time. Bit 0 of m_flags is set when it crosses a path point; the
// car's frame (g_trafficFrames[m_49]) is rebuilt with GetFrame and shifted sideways by the clamped lane offset
// m_lateral. On a crossing it re-links the lane (unless the driver is scripted) and re-attaches the route.
// Returns false when the car is inactive or ran off the end of the path.
bool CTrafficCar::Advance(bool flags)
{
    m_flags &= 0xFE;
    if (!mode)
        return false;
    CTrafficFrame *frame = &g_trafficFrames[m_49];
    CTrafficPath *p = (path == 0xFF) ? 0 : &g_trafficPaths[path];
    int numPoints = p->curve.m_table->count;
    float step = m_2C * g_frameTime;
    float newParam = step / m_20 + pathParam;
    int segment = (int)pathParam;
    pathParam = newParam;
    if (newParam > (float)numPoints) {
        mode = 0;
        return false;
    }
    float frac = newParam - (float)segment;
    while (segment < numPoints && frac >= 1.0f) {
        float prevLen = m_20;
        m_flags |= 1;
        segment++;
        CDistanceEntry *e = &p->curve.m_table->entries[segment];
        float len = e->distance - e[-1].distance;
        m_20 = len;
        if (len > 0.0f) {
            // Two statements: `(frac - 1.0f) * prevLen / len` in one expression compiles as divide-then-multiply.
            frac = (frac - 1.0f) * prevLen;
            frac /= len;
        }
        pathParam = (float)segment + frac;
    }
    GetFrame(pathParam, frame);
    frame->m_40 = frame->m.row[3];
    if (m_lateral != 0.0f) {
        float maxOffset = p->curve.m_table->entries[segment].m_04 * g_k3A5A58;
        float offset = ClampF(0.0f - m_lateral, 0.0f - maxOffset, maxOffset);
        frame->m_40 += frame->m.row[0] * offset;
    }
    CB3TrafficVehicle *driver = &g_trafficDrivers[m_4A];
    if ((m_flags & 1) && !(m_flags & 4)) {
        if (!(driver->m_174 & 4))
            CallUpdateLaneLink((CPathLanes *)p, this);
        CallAttach((CTrafficRoute *)this, p, (driver->m_174 >> 2) & 1, flags);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// mvp_loop25: the traffic per-frame update. Harness-visible since esc43 (p485_mix had kept it as an MVP draft).
#include "world/trafficjunction.h"
#define TW_AT(T, off) (*(T *)((char *)tw + (off)))
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
#define g_trafficFrozenView IN_OBJECT(g_game, 0x28bf0, CQuatPos *)  // 0x004CFD90 (CQuatPos; +0x10 position used as the velocity row)
// The driver update 0x1A6B40 (this=EAX, racers and count pushed, ret 8) is real source in traffic_003.cpp (p495_mix);
// the harness here uses a stand-in (harness/world/trafficmodels.update.cpp).

typedef unsigned short (__fastcall *PFN_RacerProgress)(void *racer, int);          // vtable +0x18 (thiscall)
typedef CVec4 *(__fastcall *PFN_RacerVelocity)(void *car, int, CVec4 *out);         // vtable +0x14 (thiscall, ret 4)
// The racer's virtual calls Update makes (the same slots as the two typedefs above).
struct CRacerCalls
{
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual CVec4 Velocity();                       // +0x14
    virtual int Progress();                         // +0x18 (k3x: a 32-bit result, 0x1A20F0's store order)
};

// esc43: Update holds 16-aligned objects (the CTrafficRacer view[], the CVec4 velocity temporary) and an `and esp`
// frame, as in the game. A direct call from such a body puts the callee's subtree in alignment mode and re-homes
// the EBX parameters below it (ReleaseCar's car, AdvanceLink's link, StepLinks/UpdateLinks' loop counters: four
// MATCHes lost, p485_mix). The re-home is decided by the pre-inlining direct caller (ltcg-matching.md esc43/esc44
// rule 4), so the TU callees are called through these forceinline wrappers, which hold no aligned object.
static __forceinline void TrafficStepSectionLoad(void *tw, float now)
{
    StepSectionLoad((CLoadWorld *)tw, now);
}
static __forceinline void TrafficUpdateRacerSection(int key, void *tw, float now, int idx)
{
    UpdateRacerSection(key, (CTrafficWorldView *)tw, now, idx);
}
static __forceinline void TrafficUpdateNodeLinks(CRoadNode *node, bool frozen, int racer, float now, bool loading)
{
    node->UpdateLinks(frozen, racer, 0, now, loading);
}

// Removed drivers whose ring counter runs out go back to the pending queue (inlined in Update).
static __forceinline void TrafficDrainRemoved(CB3TrafficSystem *ts)
{
    char *tw = (char *)ts;
    CB3TrafficVehicle *d = ts->m_removedHead;
    if (!d)
        return;
    int k = TW_AT(unsigned char, 0x36398);
    for (;;) {
        bool moved = false;
        if (--ts->m_removedRing[k] == 0) {
            CB3TrafficVehicle *next = (CB3TrafficVehicle *)ts->m_removedHead->m_108;
            if (next) {
                ts->m_removedHead = next;
            } else {
                ts->m_removedHead = 0;
                ts->m_removedTail = 0;
            }
            d->m_108 = 0;
            if (++TW_AT(unsigned char, 0x36398) >= 0x20)
                TW_AT(unsigned char, 0x36398) = 0;
            if (ts->m_pendingHead == 0) {
                ts->m_pendingHead = d;
                ts->m_pendingTail = d;
                d->m_108 = 0;
            } else {
                ts->m_pendingTail->m_108 = (int)d;
                d->m_108 = 0;
                ts->m_pendingTail = d;
            }
            ts->m_numPending--;
            moved = true;
        }
        CB3TrafficVehicle *h = ts->m_removedHead;
        if (!h || d == ts->m_removedTail)
            return;
        if (moved) {
            d = h;
            k = TW_AT(unsigned char, 0x36398);
        } else {
            d = (CB3TrafficVehicle *)d->m_108;
            if (++k >= 0x20)
                k = 0;
        }
    }
}

// esc568: Update aligns (and esp); its direct call to CTrafficJunction::Update took EBX away from UpdateLane 0x19C3B0
// below it in ltcgfull (esc57/esc65). A call written in a forceinline helper carries no aligned context (esc500).
static __forceinline void TrafficUpdate_Junction(CTrafficJunction *j, bool flag, float now) { j->Update(flag, now); }

// CTrafficRacer (traffic/trafficcar.h) with every field Update fills in.
struct __declspec(align(16)) CRacerViewRec
{
    CMatrix       m_matrix;             // +0x00 the car's matrix (row 3 = CTrafficRacer::pos)
    CVec4         m_pos;                // +0x40 position from the entity slot
    CVec4         m_vel;                // +0x50
    int           m_60, m_64;           // +0x60 x and z of the physics object's +0xE80 vector
    unsigned char active;               // +0x68
    unsigned char m_69;
};

// 0x1A20F0 CB3TrafficSystem::Update (traffic=EBX): drains the removed-driver ring into the pending queue, reads the
// racers' progress, decides when the section load starts (+0x363BD), builds the racers' view of themselves
// (CTrafficRacer x count), then updates the lane cars (speed, advance, settle), the drivers, junctions, lights and
// the racers' sections or the road nodes' links.
// h3d 0x1A20F0, 159 -> 148: progress[0] stored before leadLap, +0x363A0 read at both uses, the inactive racer's flags
// stored after its position. About 270 forms: `pos` as a CVec4 local or a pointer 193-268 (it is an __m128), the
// lane-car loop with its own count local, for loops or a bitmap pointer (all 148-160).
// m13s (60 builds, scratch 29 with volatile reads and one equal arm, build/agent_m13s/h9.py `y1`): in the game nothing keeps EDI over the
// racer loop. Our counter, then the entity cursor, then the racer count each took it as soon as the one before was in memory. All three
// read back through volatile, a second counter `j` for view[] / the cursor, and the latch's cursor held in `ent`: the loop is right but
// for the latch's cursor (game EDI, ours ECX) and the last arm's vtable load. Else left: leadProgress shares its slot with the cursor
// (game: with the counter) and progress[0] is stored before it. A border behind leadProgress moves the whole frame (182).
// t8x (34 -> 22, 22 forms): the active arm in the game's order, `ent` kept live by equal arms on the position's store; both arms of the racer
// loop are now the game's. The same arms on m_60 / m_64 / active or with `ent` as the condition fold early (143). Left: leadProgress in the
// slot of `cursor` (game: the slot of `i`), its store after progress[0]'s, and the vtable load for Velocity below the last matrix row's store.
// FUNCTION: 0x001a20f0 (k3x: 22 -> MATCH: Progress() returns 32 bits (the store of the full EAX then does not wait six cycles); 0x1A6B40's stand-in
// only reads `view`, so the vtable load does not wait for the stores into it; leadProgress's slot, see the equal arms. Older notes: m1w 49 -> 34:CTrafficCar::Advance takes a bool, not an int (`xor edx,edx; mov dl`). Left: with m_69
// stored first and x read before z the active arm is the game's exactly, but the entity pointer then stays in EDX (game EDI) and `i`
// takes EDI (143; about 25 forms that keep the pointer live or read it per arm: 143-274); the vtable load for Velocity one store
// late; leadProgress / progress[0] store order. i5v 61 -> 49: the inactive arm reads the physics pointer before the position;
// h19c 72 -> 61: `word++` in the lane-car loop's increment (after base) and the
// entity pointer read once before the arms, which puts i in [esp+0x14] and the cursor in [esp+0x18] as in the game.
// Left there: the game reads the entity pointer after +0x1920 and into EDI, and arm 1 stores m_69 before it reads the
// body pointer; 250 forms of the head, the arm's reads and its stores: 61. h17c 95 -> 72 (link 217 -> 192): the entity position read in each arm of the racer
// loop;
// the forms that give arm 1 exactly put the slot pointer in EDI and split the matrix / velocity tail (118-241); about 40
// hand forms, 269 climbed. h15c 140 -> 95 (link 239 -> 217): the bitmap word counters are unsigned short and
// the first loop declares b, nb, bits in that order; about 350 more climbed forms of the racer view and progress parts.
// The link's extra rows come from UpdateSpeed 0x19F560 (this in EAX, game EDI). h12c 148 -> 140: two declaration orders in the bitmap loops, 223 climbed forms;h2d 192 -> 159: the racer views are a typed array (CRacerViewRec view[]), the two fields copied from the physics object are both loaded before they are stored, and the lane-car bitmap loop has its own n / word / pointer names. Left: slots [esp+0x14] / [esp+0x18] still swapped, n in EDI and bits in memory in the lane-car loop (ours the reverse), the one-racer branch's store order. The permuter (480 s) reached 146; its 151 needed a dummy local and an int bit counter, not used (the 146 variant was not read); w51l 257 -> 192, insns 467 -> 465: the car's physics pointer is one local per arm of the racer view loop (`char *phys = *(char **)(car + 0x50)`, then +0xE80 / +0xE88 read through it: the game reads [car+0x50] once, ours reloaded it between the two field copies because the stores to r may alias car); declared AFTER the byte store in arm 1 it is 268 (463 insns), so it stays first in both arms; left: the pair [esp+0x14]/[esp+0x18] is swapped everywhere (game: leadProgress/i at +0x14, the slot pointer at +0x18; ours the other way round; swapping the n/w declarations, a function-scope `i`, the slot/r declaration order: no change), the game schedules the pos store after the two field loads and takes phys in EAX (ours EDI, hoisted above the byte store), the lead stores before progress[0] in the one-racer branch; w49h 366 -> 257: traffic=EBX now matches; the racer count and cars are read through g_raceState (numRacers / racers[i]: the game indexes the global array `[i*4+0x73A1A8]`, no induction pointer: 366 -> 331) and g_hudCarCount is read into a local before the UpdateSpeed loop (the game hoists it and spills it: 331 -> 257). Left: the racer-view loop keeps i and the slot pointer in memory in the game ([esp+0x14]/[esp+0x18]; ESI=r, EDI=slot temp) where ours keeps i in ESI; the lane-car bitmap loop keeps n in EDI and `bits` in memory `test [esp+0x30],eax` (ours the other way: bits in EDI, n in memory; hoisting `bits` to function scope 288 worse); n/w slots swapped ([esp+0x14]/[esp+0x18]); ours has 0x10 bytes less frame between the small slots and the view array; earlier: harness-visible since esc43 with its TU callees called through the forceinline wrappers above)
// Callee stand-ins: harness/world/trafficmodels.update.cpp (Advance/driver Update this=EAX, UpdateTrailerPosition
// and Junction::Update EDI, Light::Update ESI, CQuatPos::ToMatrix).
void TrafficUpdate_1A20F0(void *traffic)
{
    char *tw = (char *)traffic;
    unsigned short progress[2];
    int racers;
    CRacerViewRec view[TRAFFIC_MAX_RACERS];
    char *list[TRAFFIC_MAX_CARS];
    if (!TW_AT(char, 0x363BB))
        return;
    TrafficDrainRemoved((CB3TrafficSystem *)tw);
    // Racer progress: the leader's when two racers drive (+0x363B9), else racer 0's.
    char *em = (char *)&g_world;
    unsigned short leadProgress;    // esc635: unset when no racer's +0x1358 is > 0; the game has no initialiser either
    unsigned char leadLap;
    if (TW_AT(char, 0x363B9)) {
        char *rcs[2];
        float best = 0.0f;
        racers = 2;
        for (int r = 0; r < 2; r++) {
            char *rc = em + 0x12B7D0 + r * 0x27E0;
            rcs[r] = rc;
            unsigned short p = ((CRacerCalls *)rc)->Progress();
            progress[r] = p;
            float v = *(float *)(rc + 0x1358);
            if (v > best) {
                leadProgress = p;
                leadLap = (unsigned char)(*(unsigned char *)(rc + 0x10E4) + 1);
                best = v;
            }
        }
    } else {
        char *rc = em + 0x12B7D0;
        racers = 1;
        int p = ((CRacerCalls *)rc)->Progress();
        // k3x: three equal arms, no code: one more counted reference puts leadProgress in the stack slot of `i`, as in
        // the game (two arms fold too early to count).
        if (p > 7)
            leadProgress = p;
        else if (p > 3)
            leadProgress = p;
        else
            leadProgress = p;
        leadLap = (unsigned char)(*(unsigned char *)(rc + 0x10E4) + 1);
        progress[0] = p;
    }
    float now = g_worldTime;
    if (TW_AT(char, 0x363BD)) {
        TrafficStepSectionLoad(tw, now);
    } else if (TW_AT(char, 0x363B7)) {
        if (TW_AT(float, 0x363A0) > 0.0f && now > TW_AT(float, 0x363A0))
            TW_AT(char, 0x363BD) = 1;
    } else {
        unsigned short from = TW_AT(unsigned short, 0x363A4);
        unsigned char lap = TW_AT(unsigned char, 0x363A6);
        if ((int)lap + (int)from > 0 && leadProgress >= from
            && (int)leadProgress <= (int)(TW_AT(int, 0x36340) + from) && leadLap == lap)
            TW_AT(char, 0x363BD) = 1;
    }
    // The racers as the traffic sees them.
    int count = g_raceState.numRacers;
    for (int i = 0; i < count; i++) {
        char *car = (char *)g_raceState.racers[i];
        // The entity's position is read in each arm (VC hoists the common load above the test, as in the game).
        const char *ent = *(char **)((char *)g_entitySlots + 0xC + i * 0x30);
        if (*(int *)(car + 0x1920) == 0) {
            CVec4 pos;
            pos = *(const CVec4 *)(ent + 0xB0);
            view[i].m_69 = car[0x18FD];
            const char *phys = *(char **)(car + 0x50);
            int x = *(int *)(phys + 0xE80);
            int z = *(int *)(phys + 0xE88);
            // t8x: equal arms, no code: they keep `ent` live into this arm, so it takes EDI and `i` its stack slot, as in the game.
            if ((int)ent > 3)
                view[i].m_pos = pos;
            else
                view[i].m_pos = pos;
            view[i].m_64 = z;
            view[i].active = 1;
            view[i].m_60 = x;
            if (g_trafficFrozenFlag) {
                view[i].m_matrix = g_trafficFrozenView.ToMatrix();
                view[i].m_vel = *(CVec4 *)((char *)&g_trafficFrozenView + 0x10);
            } else {
                view[i].m_matrix = *(CMatrix *)(car + 0x10);
                view[i].m_vel = ((CRacerCalls *)car)->Velocity();
            }
        } else {
            CVec4 pos;
            const char *phys = *(char **)(car + 0x50);      // i5v: read before pos in this arm (61 -> 49)
            pos = *(const CVec4 *)(ent + 0xB0);
            int x = *(int *)(phys + 0xE80);
            int z = *(int *)(phys + 0xE88);
            view[i].active = 0;
            view[i].m_pos = pos;
            view[i].m_60 = x;
            view[i].m_64 = z;
            view[i].m_69 = 0;
            view[i].m_matrix = *(CMatrix *)(car + 0x10);
            view[i].m_vel = ((CRacerCalls *)car)->Velocity();
        }
    }
    for (int i = 0; i < count; i++) {
        TW_AT(char, 0x36350 + i) = 0;
        TW_AT(char, 0x36356 + i) = 0;
        TW_AT(char, 0x3635C + i) = 0;
    }
    // Lane cars in use (bitmap +0x36300 over the 254 records at +0x2A4D0).
    char *laneCar = tw + 0x2A4D0;
    int n = 0;
    unsigned short word = 0;
    for (int base = 0; base < 0xFE; base += 0x20, word++) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        unsigned bits = TW_AT(unsigned, 0x36300 + word * 4);
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = laneCar;
            b <<= 1;
            laneCar += 0x50;
        } while (--j);
    }
    int hudCars = g_hudCarCount;
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->UpdateSpeed(hudCars, TW_AT(bool, 0x363B7), TW_AT(bool, 0x363B8));
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->Advance(TW_AT(bool, 0x363B8));
    for (int i = 0; i < n; i++)
        if (list[i][0x4B] & 1)
            ((CTrafficCar *)list[i])->SettleOnLane();
    // Active drivers (bitmap +0x362E0 over the records at +0x127D0, +0x363AB of them).
    char *rec = tw + 0x127D0;
    unsigned short w = 0;
    n = 0;
    unsigned bits = TW_AT(unsigned, 0x362E0);
    for (int base = 0; base < TW_AT(unsigned char, 0x363AB); base += 0x20) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = rec;
            b <<= 1;
            rec += 0x180;
        } while (--j);
        w++;
        bits = TW_AT(unsigned, 0x362E0 + w * 4);
    }
    for (int i = 0; i < n; i++)
        ((CB3TrafficVehicle *)list[i])->Update((CTrafficRacer *)view, count);
    for (int i = 0; i < n; i++)
        if (*(int *)(list[i] + 0x10C))
            ((CB3TrafficVehicle *)list[i])->UpdateTrailerPosition();
    for (int i = 0; i < TW_AT(unsigned char, 0x363B0); i++)
        TrafficUpdate_Junction((CTrafficJunction *)(tw + 0x116EC + i * 0x20), TW_AT(bool, 0x363BA), now);
    for (int i = 0; i < TW_AT(unsigned char, 0x363AF); i++)
        ((CTrafficLight *)(tw + 0x117CC + i * 0x18))->Update(now);
    if (TW_AT(char, 0x363BD))
        return;
    if (!TW_AT(char, 0x363B8) && !TW_AT(char, 0x363B7)) {
        for (int i = 0; i < racers; i++)
            TrafficUpdateRacerSection(progress[i], tw, now, i);
        return;
    }
    for (int k = 0; k < TW_AT(unsigned char, 0x363AD); k++)
        for (int i = 0; i < racers; i++)
            TrafficUpdateNodeLinks((CRoadNode *)(tw + 4 + k * 0x118), TW_AT(bool, 0x363B8), i, now,
                                   TW_AT(bool, 0x363B7));
}
#undef TW_AT

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float kTrafficFixedStep = 45.0f;            // 0x003B1770
int g_btvLoadMark = -1;                                  // 0x003F7644
SVec4Init g_axisXData = { 1.0f, 0.0f, 0.0f, 0.0f };      // 0x004175F0
SVec4Init g_axisYData = { 0.0f, 1.0f, 0.0f, 0.0f };      // 0x00417600
SVec4Init g_glowVecsData[5] = {                          // 0x00417620
    { 1.8f, 0.0f, 0.0f, 0.0f }, { 2.0f, 1.4f, 0.2f, 0.0f }, { 0.8f, 2.0f, 0.8f, 0.0f }, { 0.0f, 0.5f, 0.0f, 0.0f },
    { 0.0f, -0.5f, 0.0f, 0.0f },
};
unsigned char g_trafficLaneMask[0x3E80];                 // 0x00494F00
unsigned char g_edgeBits[4000];                          // 0x00498D80
float g_trafficDrawDist2 = StartValue(75625.0f);         // 0x0060E944
// ==== end of data ====
