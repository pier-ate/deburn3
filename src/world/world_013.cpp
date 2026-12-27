// World streaming / traffic TU (config/tu_split.csv tu 512, 0x19E2A0-0x19EBA0, .CRT$XCU
// segment 493; header blocks H1 H2 H3 H4 H5).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krQueueReach = 0.8f;                                        // a car stops for the light when its speed is above this share of the way left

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
#include "world/roadnet.h"
#include "world/trafficlight.h"
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"
#include "physics/corona.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include "render/water.h"
#include <stdlib.h>
#include "core/vec4init.h"
#include "world/trafficjunction.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order (row 512 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLaneStepUp     = 0.08f;                                  // the names from here on are guesses: no reader is known in this file
const float krLaneStepDown   = -0.1f;
const float krLaneSpreadUp   = 0.12f;
const float krLaneSpreadDown = -0.15f;
const float krLaneShare      = 0.8f;
const float krLaneHalf       = 0.5f;
const float krLaneGap        = 2.5f;
const float krLaneShareLow   = 0.45f;
const float krRoadWide       = 6.5f;
const float krRoadNarrow     = 3.5f;
const float krRoadSpeedLow   = 10.0f;
const float krRoadSpeedHigh  = 35.0f;
const float krRoadNear       = 10.0f;
const float krRoadFar        = 30.0f;
const float krRoadLanes      = 4.0f;
const float krRoadLanePair   = 2.0f;
const float krRoadEdgeA      = 0.15f;
const float krRoadEdgeB      = 0.12f;
const float krRoadEdgeC      = 0.12f;
const float krRoadWidth      = 3.5f;
const float krRoadWidthScale = 1.5f;
const float krRoadLength     = 15.0f;
const float krRoadWidthB     = 3.5f;
extern const float g_k3A5A58 = 0.28f;                                   // 0x003A5A58 the largest lane offset as a share of the segment's width (q37x: the copy all code reads)
#define krRoadSlope g_k3A5A58
const float krRoadEdgeD      = 0.15f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants512(float r) { return r * krLaneStepUp + r * krLaneStepDown + r * krLaneSpreadUp + r * krLaneSpreadDown + r * krLaneShare + r * krLaneHalf + r * krLaneGap + r * krLaneShareLow + r * krRoadWide + r * krRoadNarrow + r * krRoadSpeedLow + r * krRoadSpeedHigh + r * krRoadNear + r * krRoadFar + r * krRoadLanes + r * krRoadLanePair + r * krRoadEdgeA + r * krRoadEdgeB + r * krRoadEdgeC + r * krRoadWidth + r * krRoadWidthScale + r * krRoadLength + r * krRoadWidthB + r * krRoadSlope + r * krRoadEdgeD; }

// FUNCTION: 0x0019e6d0
// Phase timer: 0 -> 1 -> 2 -> 0, skipping phases with no time set.
void CTrafficLight::Update(float now)
{
    float elapsed = now - m_phaseStart;
    switch (m_phase) {
    case 0:
        ReleaseCars();
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[2] > 0.0f) {
                m_phase = 1;
                m_phaseLength = m_timing->phaseTime[2];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[0] > 0.0f) {
                m_phase = 0;
                m_phaseLength = m_timing->phaseTime[0];
                m_phaseStart = now;
            }
        }
        break;
    case 1:
        g_trafficLights.QueueCars(this);
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[0] > 0.0f) {
                m_phase = 2;
                m_phaseLength = m_timing->phaseTime[0];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[1] > 0.0f) {
                m_phase = 0;
                m_phaseLength = m_timing->phaseTime[1];
                m_phaseStart = now;
            }
        }
        break;
    case 2:
        g_trafficLights.QueueCars(this);
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[1] > 0.0f) {
                m_phase = 0;
                m_phaseLength = m_timing->phaseTime[1];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[2] > 0.0f) {
                m_phase = 1;
                m_phaseLength = m_timing->phaseTime[2];
                m_phaseStart = now;
            }
        }
        break;
    }
}

// FUNCTION: 0x0019e800
// Let every queued car drive on.
void CTrafficLight::ReleaseCars()
{
    for (int i = 0; i < m_lanes->numLanes; i++) {
        if (m_queued[i] != 0xFF) {
            CTrafficCar *car = &g_trafficCars[m_queued[i]];
            if (car->mode == TRAFFICCAR_STOPPING) {
                car->mode = TRAFFICCAR_DRIVING;
                car->stopDistance = -1.0f;
            }
            m_queued[i] = 0xFF;
        }
    }
}

static __forceinline int LaneCount(const CTrafficLight *light)
{
    int count = light->m_lanes->numLanes;   // a local of the inline: decides the registers of the loop test
    return count;
}

// FUNCTION: 0x0019e860
// h10c 12 -> 0: the loop bound through the inline LaneCount. Older history (same blocks and order, but the int conversion of stopAt is hoisted out of the car loop, which costs a register and shifts the allocation; esc135: the lane car's `ahead` read through GetTrafficCar(last)->ahead, as the game computes the car pointer (290 -> 281); dds2: the whole body in ddc's form, 47. esc671 (47 holds): the only real rows are the lane-car read, game `movzx eax,[laneBase]; mov esi,[g_laneCars]; add eax,edi; mov al,[eax+esi]`, ours with ESI/EAX exchanged (5-byte `mov eax,[abs]`, which shifts every jump after it); tried: an inline accessor over g_laneCars (49) or over the local (47), an index local with the global (49), `*(laneBase + approach + laneCars)` (47) / `+ g_laneCars` (49), `(laneBase + approach)[laneCars]` (47))
// f9a 47 -> 19: the lane byte read twice (in the test and again for the car; VC merges the loads) 35, the lane base in
// an int local 19; a second block-local copy of the laneCars pointer gave 7 but is a redundant alias of the local
// (not kept). Left at 7 with that copy, 3 rows:
// the game adds in place and keeps the table in ESI (`mov esi,[g_laneCars]; add eax,edi; mov al,[eax+esi]`), ours
// forms the index in ESI (`lea esi,[eax+edi]; mov eax,[g_laneCars]; mov al,[esi+eax]`). No change from: the index
// operand order, `(lane + base)[approach]`, mixed forms for the two reads, unsigned base; worse: an index local
// (35), `base += approach` (35), one read into a local (47), a slot pointer (49), g_laneCars read in the block
// (14), base read before approach (14), the else arm first (26).
// f38m 19 -> 12: the table pointer is a block local read from g_laneCars BEFORE approach and base (no function-level
// local): the lane read matches (table ESI, `add eax,edi`). Left, 12: the loop tail picks numLanes EAX / the i offset
// ECX, the game the reverse. The tail is right (and the lane read wrong, 7) only when a function-level
// `laneCars = g_laneCars` exists and the block copies it: the place of the first g_laneCars reference (before the
// loop or inside) decides the tail. No change (12): ++i, i declared outside, if/else instead of the continues, a
// guarded do-while, `cars` / `car` / `i` declared at function level and assigned in the block; worse: the copy
// after approach or base (14), `numLanes > i` (14), `i <= numLanes - 1` (28), an unsigned char i (154).
// While the light is not in phase 0: on each lane, keep the queued car's distance to the line up
// to date, or find the first car approaching the line that can still stop and queue it.
void CTrafficLights::QueueCars(CTrafficLight *light)
{
    for (int i = 0; i < LaneCount(light); i++) {
        int pathIndex = light->m_lanes->path[i];
        CTrafficPath *path = &g_trafficPaths[pathIndex];
        if (light->m_queued[i] != TRAFFICCAR_NONE) {
            CTrafficCar *car = &g_trafficCars[light->m_queued[i]];
            if (car->path != pathIndex) {
                if (car->mode == TRAFFICCAR_STOPPING) {
                    car->mode = TRAFFICCAR_DRIVING;
                    car->stopDistance = -1.0f;
                }
                light->m_queued[i] = TRAFFICCAR_NONE;
                continue;
            }
            float at = car->pathParam;
            float d = path->curve.DistanceAt((float)light->m_lanes->approachParam[i]) - path->curve.DistanceAt(at);
            if (d < 0.0f) {
                d = 0.0f;
            }
            if (TRAFFICCAR_STOPPING == car->mode) {
                car->stopDistance = d;
            }
            continue;
        }
        unsigned char *cars = g_laneCars;
        int approach = light->m_lanes->approachParam[i];
        int base = path->laneBase;
        CTrafficCar *car;
        if (cars[base + approach] != TRAFFICCAR_NONE)
            car = GetTrafficCar(GetTrafficCar(cars[base + approach])->ahead);
        else
            car = GetTrafficCar(path->firstCar);
        while (car) {
            float from = approach;
            float at = car->pathParam;
            float d = path->curve.DistanceAt(from) - path->curve.DistanceAt(at);
            float to = (float)light->m_lanes->stopParam[i];
            float past = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt(to);
            if (d > 0.0f && past > 0.0f) {
                if (car->m_2C > d * krQueueReach) {
                    if (car->mode != TRAFFICCAR_DRIVING) {
                        if (d < car->stopDistance) {
                            car->mode = TRAFFICCAR_STOPPING;
                            car->stopDistance = d;
                            light->m_queued[i] = car->m_49;
                        }
                    } else {
                        car->mode = TRAFFICCAR_STOPPING;
                        car->stopDistance = d;
                        light->m_queued[i] = car->m_49;
                    }
                    break;
                }
            }
            car = GetTrafficCar(car->ahead);
        }
    }
}

// ---- from trafficmodels.cpp (tools/filemerge.py --move) ----
// ---------------------------------------------------------------------------------------------
// Route frame spline (0x19EBA0 / 0x19FFA0)

// 0x00417390: the two 4x4 coefficient tables of the cubic spline used by GetFrame (rows: t^3, t^2, t, 1 weights
// for position; then the same for the derivative). Row r, column c weights point c. 16-aligned like the original:
// esc62: NOT the same object as include/ai/aispline.h's g_splineBasis (0x00415BA0, read by AISplineEval 0x1792F0):
// the game has two identical copies, and SplineBasis reads this one (it was named g_splineBasis here, so the
// harness, which masks addresses, matched while all 32 operands addressed 0x415BA0's name).
// (q34x) Vectors made by a constructor: LTCG puts them into the game's block of such objects, a brace list of floats among the plain values.
CVec4F g_splineBasisFrame[8] = {
    CVec4F(-1.0f / 6.0f, 0.5f, -0.5f, 1.0f / 6.0f),
    CVec4F(0.5f, -1.0f, 0.5f, 0.0f),
    CVec4F(-0.5f, 0.0f, 0.5f, 0.0f),
    CVec4F(1.0f / 6.0f, 2.0f / 3.0f, 1.0f / 6.0f, 0.0f),
    CVec4F(0.0f, 0.0f, 0.0f, 0.0f),
    CVec4F(-0.5f, 1.5f, -1.5f, 0.5f),
    CVec4F(1.0f, -2.0f, 1.0f, 0.0f),
    CVec4F(-0.5f, 0.0f, 0.5f, 0.0f),
};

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

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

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
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry);

// One point of a traffic path's lane table (0x12 bytes, CDistanceTable::m_08): per side (0..3) the
// offset into the next path and which path it leads to.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};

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
float TrafficCarJitter(const CTrafficCar *car);
float TrafficCarLaneOffset(CTrafficCar *car);
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other);

// FUNCTION: 0x0019eba0
// Blends four control points with the spline basis table: position matrix = rows 0-3, tangent matrix = rows 4-7 of g_splineBasisFrame.
void SplineBasis(const CVec4 *ctrl0, const CVec4 *ctrl1, const CVec4 *ctrl2, const CVec4 *ctrl3, CMatrix *posOut, CMatrix *tangentOut)
{
    CONV_STACK(ctrl3);
    CONV_STACK(posOut);
#define SPLINE_ROW(dst, r) {     CVec4 w3 = *ctrl3 * g_splineBasisFrame[r].w;     CVec4 w2 = *ctrl2 * g_splineBasisFrame[r].z;     CVec4 w1 = *ctrl1 * g_splineBasisFrame[r].y;     CVec4 w0 = *ctrl0 * g_splineBasisFrame[r].x;    (dst).v = _mm_add_ps(_mm_add_ps(_mm_add_ps(w0.v, w1.v), w2.v), w3.v); }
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
// m_49). Three climbs ended at 371. w49y: wrapping BOTH Func_111750 calls in `static __forceinline void BrakeForRacer(CRacer *, CB3TrafficVehicle *)` (esc568) gives the stand-in the game's convention (racer=EBX, mgr=ESI, ret 8; one wrapped site alone changes nothing), but the score goes 505 -> 599: c then coalesces with the precoloured EBX (game: c in ESI + `mov ebx,esi`, drv kept in EBX through the loop, i and fr in stack slots, frame 0x58 vs 0x48). `inline __declspec(noinline) float LengthOf(const CVec4 &)` on the racer loop's d.Length() (the game calls 0x13C10 out of line there, expands it in the flow loop) takes the wrapped form 599 -> 531 (557 insns, game 531) but is still 26 worse than this 505 (LengthOf alone on the direct calls: 518); tsweep -inlT 40..64: only T40 moves it (521) and loses 3 MATCHes. Reverted to the direct calls; variants in build/agent_w49y/tm_wrap_lenof.cpp. esc435: 0.153846160f (2/13, pool 0x3B1E38; was the rounded 0.153846f) and `mps = m_00 * krMphToMps` named before the * 0.55 / * 1.45 (ours folded the two constants into one): 524 -> 510; instruction stream, branches and constants follow the original, but registers differ: game keeps this=EDI, driver=EBX, loop car=ESI and the frame pointer in a stack slot reloaded at each use (mine this=EBX, frame=ESI, driver spilled), has a 0x58 frame (two CVec4 temporaries) vs mine 0x48, and inlines CVec4::Length only in the flow-car loop and the behind-car block (out of line 0x13C10 in the racer loop and the owner block) while inlining Dot(forward) in both loops; tried: plain, volatile frame pointer (stack layout closer, registers still differ), fixed racer view offset)
void CTrafficCar::UpdateSpeed(int numFlow, bool skipA, bool skipB)
{
    if (mode == 0)
        return;
    CB3TrafficVehicle *drv = &g_trafficDrivers[m_4A];
    if ((drv->m_174 & 4) && drv->m_type != 8) {
        m_18 = m_00 * krMphToMps - m_2C;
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
                if (lat < -3.5f || lat > krRoadWidth)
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
        float mps = m_00 * krMphToMps;
        m_18 = (mps * 0.55f - m_2C) * 0.153846160f;
        break;
    }
    case 7: {
        float mps = m_00 * krMphToMps;
        float f = mps * 1.45f - m_2C;
        if (!(m_flags & CARFLAG_PENDING_LINK))
            m_18 = f * 0.153846160f;
        else
            m_18 = f * 0.285714298f;   // 2/7: game 0x3B1E30 (esc308)
        break;
    }
    default:
        m_18 = m_00 * krMphToMps - m_2C;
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
    return ClampF(r, krLaneSpreadDown, krRoadEdgeC);      // (q37x) the file's constants by name: final-link.md "q37x"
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
    self->m_2C = self->m_00 * krMphToMps;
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

// FUNCTION: 0x001a0940
void CTrafficCar::Reset()
{
    ResetCarFields(this);
}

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
            float va = Abs(car->m_2C - car->m_00 * krMphToMps);
            if (va > Abs(n->m_2C - n->m_00 * krMphToMps)) {
                count = 1;
                float m;
                CLaneLimits *nl = (CLaneLimits *) n->m_38;
                if (!nl || (0xFF == n->m_47)) {
                    m = own;
                } else {
                    m = (nl->limit[n->m_47] + own) * 0.5f;
                }
                float over = Abs(dist) - m;
                if (Abs(over) > m * krRoadEdgeC) {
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
    float hi = car->m_00 * krRoadEdgeC;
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
        gap -= krRoadWidth;
    return gap;
}
