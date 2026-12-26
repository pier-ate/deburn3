// Traffic vehicle update (config/tu_split.csv tu 514, 0x1A6B40-0x1A8C90). Placeholder names.
// Decompiled so far: Remove (0x1A75A0) and ReleaseRoute (0x1A8C30).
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
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"           // CTrafficWorld (g_trafficWorld), CTrafficCar
#include "debug/entitymgr.h"
#include <string.h>

// The file's own constants, in the game's order (row 517 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/startvalue.h"
const float krUpdateRangeSq    = 62500.0f;
const float krOncomingRange    = 60.0f;
const float krDodgeKeepRange   = 20.0f;
const float krRacerPassedRange = 25.0f;
const float krDodgeRange       = 40.0f;
const float krDodgeSide        = 10.0f;
const float krFullLateral      = 1.0f;
const float krMinWheelRadius   = 0.1f;
const float krLateralFineStep  = 0.01f;
const float krLateralStep      = 0.03f;
const float krDodgePush        = 10.0f;
const float krBrakeSlope       = 0.1f;
const float krLeanLimit        = -0.05f;
const float krLeanStep         = 0.1f;
const float krRemoveRangeSq    = 75625.0f;
const float krCarSoundRange    = 100.0f;
const float krCarNearRange     = 16.0f;
const float krBlinkPeriod      = 0.6f;
const float krHornLength       = 3.0f;
const float krScanInterval     = 0.4f;
const float krSlowScanInterval = 0.8f;
const float krDodgeLateral     = 1.5f;
const float krFullBrake        = 1.0f;
const float krDodgeTimeNear    = 3.0f;
const float krDodgeTimeFar     = 2.0f;
const float krAxleSpeed        = 0.2f;

const float krHornTimes[25] = { 0.0f, 0.5f, 1.5f, 2.25f, StartValue(3.0f), 0.0f, 0.75f, 1.25f, 2.0f, 3.0f, 0.5f, 1.25f, 1.75f, 2.25f, 3.0f, 0.75f, 1.5f, 2.0f, 2.75f, 3.0f, 0.0f, 1.0f, 2.0f, 2.75f, 3.0f }; // 0x0041A440 the times of the horn's five patterns; the start-up function fills it from number 4 (0x0041A450) on

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants517(float r) { return r * krDodgeRange + r * krFullLateral + r * krMinWheelRadius + r * krBrakeSlope + r * krLeanLimit + r * krLeanStep + r * krFullBrake; }

// esc575: both ReleaseCar calls go through this forceinline helper (esc500: a call written in an inline candidate
// carries no aligned context). Written directly, under aligned callers (Update 0x1A6B40), they gave ReleaseCar
// 0x1A3970 this=EDI/car=ESI and RestartDriver 0x111680 an `and esp` frame with car on the stack in the whole-program
// link; with this and surfaces' SlotReleaseCar both keep the game's convention (ltcgfull sublink surfaces +
// trafficmodels + traffic_003).
static __forceinline void VehicleReleaseCar(CB3TrafficVehicle *v) { g_trafficSystem.ReleaseCar(v, true); }

#include "world/trafficaxle.h"
#include "core/conv.h"
#include <math.h>
#include "game/racers.h"                // g_raceState.numRacers / racers (0x73A19C / 0x73A1A8)

#include "core/maths.h"

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C

// The body of CTrafficCar::Reset (src/world/trafficmodels.cpp), expanded inline by Update's removal path.
// esc510: the matched ResetCarFields body verbatim (the flags read into a local first, stored after m_0C), as
// esc508 did in surfaces.cpp.
static __forceinline void ResetRouteFields(CTrafficCar *c)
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

// esc687 (esc568 wrapper): Update 0x1A6B40 is an aligned frame (CVec4 d); called straight from it, UpdateLink
// 0x1A8EE0 -> EnterLink 0x1A9040 handed the aligned context on to CTrafficRoute::Attach 0x1A09F0, which lost
// `this` = EBX in the whole-program link (hubscan: this object, depth 3).
static __forceinline void TrafficUpdateLink(CB3TrafficVehicle *v)
{
    v->UpdateLink();
}

// h3d 0x1A6B40, 15 -> MATCH: the trailer removal and the -0.06 / -0.03 brake test each written as two arms with their
// own call / store (VC merges the identical tails; the extra 0.0 store is the zero use that gives zero XMM2 and 0.5
// XMM3: 15 -> 11 -> 2), and m_blinkTime stepped through a float & (2 -> 0; `+=` on the member loads the global first).
// FUNCTION: 0x001a6b40 ?Update@CB3TrafficVehicle@@QAEXPAUCTrafficRacer@@H@Z (history: f15b, still 15: the trailer test through a `static __forceinline bool TrailerGoesToo(v)` helper with a return per arm 53 (setne + cmp al); `float brake = m_brakeTime; if (brake >= 0.0f) { brake += g_frameTime; ..` 48 with the two-arm tail (the add loads g_frameTime first); `!(m_racerAhead[..] <= 0.0f)` 35 with the two-arm tail (comiss with a memory operand); the XMM2/XMM3 tie is as f5a left it. f5a 35 -> 15: the trailer test as `(frozen && trailer) || (!frozen && trailer && !flag)` (15); two arms each calling Remove gave 11 (VC merges the calls into the game's `je end; jmp remove`) but is a duplicated call, not kept; a `?:` condition 55. Left, 10 register rows + the 0.5 load: after Drive() the game keeps zero in XMM2 and 0.5 in XMM3, ours the reverse (-1.0 is XMM4 in both). It is an allocation tie between the zero web (6 uses) and the 0.5 web (3 uses): diagnostics that change behaviour flip it (0.5 with two uses: zero XMM2, -1.0 XMM3, 0.5 XMM4; the `0.0f >= m_18` test written twice, or route->m_18 in a local: zero XMM2 / 0.5 XMM3 as the game but 1-2 extra instructions, 40-45), so the game's IL had one more zero use or one fewer 0.5 use that leaves no code. No change (11): `m_18 <= 0.0f`, `brake < 0.5f`, `m_speed < 0.5f`, a `half` / `zero` const local, m_brakeTime += and re-read, a `lim` local for the -0.06/-0.03 choice, the horn block nested instead of the early return, `float t = m_hornTime + g_frameTime`, `m_blinkTime +=`; worse: `!(0.0f > m_brakeTime)` 50, the brake else-arm first 20. Earlier, w3c 76 -> 35: permuter lead (not applied wholesale: it moved `m_blinkTime += g_frameTime` after the arms and added a `m_blink = 0` store = behaviour change; the game adds before the arms, 0x1A6EFC): no `blink` local, phase as `float t6 = m_blinkTime * k; phase = (m_blinkTime - (((int)t6) * 0.6f)) * k` (the named product makes the game's `movaps xmm5,xmm0` copy; 76 -> 50 without it, 35 with; `float blink` local 68), explicit parentheses, `0 != (...)` test and unbraced-cast-free m_17b ops (76 -> 50), while-loop for the second racer loop (neutral); left: zero/0.5 constants in xmm2/xmm3 swapped (game zero = xmm2), the trailer test order (game: `cmp [g_trafficFrozen]` first, then `cmp ecx` duplicated per arm; `(frozen || !(m_174&2)) && m_trailer` gives another layout, 40); older: esc510 93 -> 76: ResetRouteFields = the matched Reset 0x1A0940 body verbatim (flags local); esc414 184 -> 93: the driver now has the real call-free bodies of Unlink 0x1A06F0 / Clear 0x1A0600 (xmmclobber MORE!: the game keeps the loops' zero in XMM2 across them into the inlined FreeRoute; 128), `int param = (int)route->pathParam` converted before the mode test (the game's cvttss2si sits above the je, 97), the brake step as `float brake = m_brakeTime + g_frameTime` inside the test (93); no change: `m_blinkTime += g_frameTime`, `g_frameTime + brake` (97). Left: the brake add loads g_frameTime first (the game adds it as the memory operand to the compare's XMM0), and ours stores m_blinkTime + g_frameTime before the phase maths where the game re-reads m_blinkTime and adds after the 0.5 > phase compare; earlier esc45 note: `this` now arrives in EAX and is copied to EDI like the game, since Drive 0x1A7910 (this=EDI direct) is real source: a function that passes its own used `this` to a callee taking it directly in a callee-saved register receives it in EAX and copies it; first difference now the float constants/xmm homes of the near-racer test (game xmm3/xmm4, ours xmm2/xmm3) and the jle displacement; block layout (nearAny arm, removal as the else-arm last), loops, timers and the inlined Remove now follow the game; tried: if/else restructure of the route test, local copies for the brake/blink/horn timers, driver loop with a live index in the harness (no effect on the convention: a single call gives the same EAX copy))
// Per frame, per traffic vehicle (this=EAX; racers and count on the stack, ret 8): works out which racers are
// close (m_17b bit per racer, the g_trafficSystem near lists), removes a vehicle that ran off the end of its
// lane, then updates its link, places/reacts/drives it and runs the brake, indicator and horn timers.
void CB3TrafficVehicle::Update(CTrafficRacer *racers, int count)
{
    bool nearAny = false;
    m_c8 = 0xD;
    for (int i = 0; i < count; i++) {
        if (!racers[i].active)
            continue;
        CVec4 d = Vec4Sub(m_matrix.row[3], racers[i].m_50);
        d.y = 0.0f;
        float d2 = LengthSq(d);
        if (0 != (((d2 < krRemoveRangeSq) || (m_174 & 4)) && (!(m_174 & 2)))) {
            nearAny = true;
            if ((d2 < krUpdateRangeSq) || (m_174 & 4)) {
                m_17b |= (1 << i);
            } else {
                m_17b &= (~(1 << i));
            }
            g_trafficSystem.m_racerFlag[i][g_trafficSystem.m_36350[i]++] = m_index;
        } else {
            m_17b &= (~(1 << i));
        }
    }
    {
        int i = 0;
        while (i < count) {
            CVec4 d = Vec4Sub(m_matrix.row[3], racers[i].pos);
            d.y = 0.0f;
            float dist = d.Length();
            g_trafficSystem.m_racerDist[i][m_index] = dist;
            if (nearAny) {
                if ((dist < krCarSoundRange) || (m_174 & 4)) {
                    if (!(m_174 & 2)) {
                        if (dist < krCarNearRange) {
                            if (g_trafficSystem.m_3635C[i] < 8) {
                                g_trafficSystem.m_362AE[i][g_trafficSystem.m_3635C[i]++] = m_index;
                            }
                        }
                        if (0x19 > g_trafficSystem.m_36356[i]) {
                            g_trafficSystem.m_36218[i][g_trafficSystem.m_36356[i]++] = m_index;
                        }
                    }
                }
            }
            i++;
        }
    }
    CTrafficCar *route = (CTrafficCar *)m_route;
    if (!route)
        return;
    int param = (int)route->pathParam;  // esc414: converted before the mode test, as the game (cvttss2si above the je)
    if (route->mode) {
        CTrafficPath *path = GetTrafficPath(route->path);
        if (param >= path->curve.m_table->count - 1 && !m_link) {
            Remove();
            return;
        }
        m_speed = route->m_2C;
        TrafficUpdateLink(this);
        if (nearAny) {
            if (m_17a & 1) {
                m_17a &= 0xFE;
                InitalisePosition();
            }
            if (!(m_174 & 4) && !g_trafficFrozen)
                DoTrafficBehaviour(racers, count);
            Drive();
            route = (CTrafficCar *)m_route;
            if (0.0f >= route->m_18) {
                if (0.5f > m_speed)
                    m_brakeTime = 0.0f;
                if (route->mode == 1) {
                    if (-0.06f > route->m_18)
                        m_brakeTime = 0.0f;
                } else {
                    if (-0.03f > route->m_18)
                        m_brakeTime = 0.0f;
                }
            }
            if (m_brakeTime >= 0.0f) {
                float brake = m_brakeTime + g_frameTime;
                m_brakeTime = brake;
                if (0.5f > brake)
                    m_c8 |= 0x10;
                else
                    m_brakeTime = -1.0f;
            }
            if (m_blinkTime >= 0.0f) {
                float t6 = m_blinkTime * 1.6666666f;
                float phase = (m_blinkTime - (((int)t6) * krBlinkPeriod)) * 1.6666666f;
                float &blinkTime = m_blinkTime;     // the member is loaded first, then the frame time added
                blinkTime += g_frameTime;
                if (0.5f > phase) {
                    if (m_blink & 1)
                        m_c8 |= 0x20;
                    if (m_blink & 4)
                        m_c8 |= 0x40;
                } else if (m_trailer) {
                    if (!route->m_48 && ((CTrafficAxle *)m_trailer)[1].m_path == route->path) {
                        m_blink = 0;
                        m_blinkTime = -1.0f;
                    }
                } else {
                    if (!route->m_48 && ((CTrafficAxle *)this)[1].m_path == route->path) {
                        m_blink = 0;
                        m_blinkTime = -1.0f;
                    }
                }
            }
            if (m_hornState != 2)
                return;
            if (krHornLength > m_hornTime) {
                float t = m_hornTime;
                t += g_frameTime;
                m_hornTime = t;
                if (m_racerAhead[m_hornRacer] > 0.0f) {
                    if (t > krHornTimes[m_hornCycle * 5 + m_hornStep])
                        m_hornStep++;
                    if (m_hornStep % 2 == 0)
                        m_c8 |= 2;
                }
            } else {
                m_hornState = 1;
                m_hornTime = -1.0f;
            }
        } else {
            m_17a |= 1;
            m_matrix = g_trafficFrames[m_route->m_49].m;
            m_matrix.row[3] = Vec4Add(m_matrix.row[3], m_matrix.row[1] * m_120);
        }
    } else {
        m_17a |= 1;
        route->Unlink();
        m_route->Clear();
        CTrafficCar *r = (CTrafficCar *)m_route;                // CB3TrafficSystem::FreeRoute, expanded
        ResetRouteFields(r);
        r->behind = g_trafficSystem.m_routeCursor->m_49;
        g_trafficSystem.m_routeCursor = r;
        ClearSlotBit(g_trafficSystem.m_freeRoutes, r->m_49);
        r->m_flags &= ~CARFLAG_FREE;
        m_route = 0;
        if (m_link) {
            m_link = 0;
            m_linkDist = -1.0f;
        }
        if (g_trafficFrozen) {
            if (m_trailer)
                m_trailer->Remove();
        } else if (m_trailer && !(m_174 & 2)) {
            m_trailer->Remove();
        }
        VehicleReleaseCar(this);
        m_174 = 0;
    }
}
extern const float g_trafficTypeLean[];                 // 0x003A5E74 (by CB3TrafficVehicle::m_type; -> +0x15C)
#include "physics/vehiclestats.h"       // g_vehicleStats 0x00479560
#define g_trafficModelTab IN_OBJECT(g_vehicleStats, 0x88, const int (*)[])  // 0x004795E8, q30x: was a name of its own, defined nowhere (stride 0xB0 by +0x176; dword 0 -> +0x168)
#define g_trafficScriptLock IN_OBJECT(g_world, 0x3b199, unsigned char *)  // 0x00649B99
#define g_trafficScriptDriver IN_OBJECT(g_world, 0x12b268, CB3TrafficVehicle **)  // 0x00739C68

// (The MVP-only block that ended this file, p593: the Drive 0x1A7910 draft's helpers, the `#if 0` Setup 0x1A7210
// draft and some includes, all superseded by the real CB3TrafficVehicle::Setup/Drive above; 0x1A4710 RenderTraffic and
// 0x1A6070 RunLink live in src/world/trafficmodels.cpp.)

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_trafficTypeLean[12] = {             // 0x003A5E74
    0.2f, 0.03f, 0.01f, 0.01f, 0.01f, 0.005f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f,
};

// FUNCTION: 0x001a7210 ?Setup@CB3TrafficVehicle@@QAE_NHE@Z
// (esc244, ddc body.) The axles are reset by the inline member CTrafficAxle::Reset (a member, not a free helper:
// that keeps the body load below the axle stores), and the +0xCC floats are real members (m_cc) so the m_176
// load schedules above their stores.
// Initialises a freshly popped driver for a vehicle type (flags & 1: scripted).
bool CB3TrafficVehicle::Setup(int type, unsigned char flags)
{
    CTrafficAxle *axles = (CTrafficAxle *)this;
    m_linkDist = -1.0f;
    m_route = 0;
    m_link = 0;
    axles[0].Reset();
    axles[1].Reset();
    char *body = (char *)m_body;
    m_10c = 0;
    m_trailer = 0;
    m_14c = 0.0f;
    m_150 = 0.0f;
    if (body) {
        float radius = *(float *)(body + 0x18);
        m_120 = radius;
        if (radius < 0.1f)
            m_120 = 0.1f;
        CVec4 point;
        if ((unsigned char)body[0x16BA] > 0) { point = **(CVec4 **)(body + 0x169C); m_150 = point.z; }
        if ((unsigned char)body[0x16BB] > 0) { point = **(CVec4 **)(body + 0x16A0); m_14c = point.z; }
        if ((unsigned char)body[0x16BC] > 0) { point = **(CVec4 **)(body + 0x16A4); m_138 = point.z * -1.0f; }
        if ((unsigned char)body[0x16BD] > 0) { point = **(CVec4 **)(body + 0x16A8); m_134 = point.z; }
    }
    if (m_14c == 0.0f && m_150 == 0.0f)
        m_14c = -0.5f;
    m_hornState = 0;
    m_hornRacer = -1;
    m_130 = 0.0f;
    m_b4 = 0.0f;
    m_b8 = 1.0f;
    m_bc = 0.0f;
    m_c0 = 1.0f;
    if (body) {
        m_158 = krAxleSpeed / *(float *)(body + 0xE80);
        m_154 = krAxleSpeed / *(float *)(body + 0xE88);
    } else {
        m_158 = 0.2f;
        m_154 = 0.2f;
    }
    m_type = (signed char)type;
    m_15c = g_trafficTypeLean[m_type];
    m_nextScan = 0.0f;
    m_dodgeTime = 1.0f;
    for (int i = 0; i < TRAFFIC_MAX_RACERS; i++)
        m_racerAhead[i] = 0.0f;
    m_174 = 1;
    if (m_type > 5 && m_type < 11)
        m_174 = 5;
    m_cc[0] = 0.3125f;
    m_cc[1] = 0.247825757f;
    m_cc[2] = -0.0931382477f;
    m_cc[3] = 0.15f;
    m_cc[4] = 0.146874994f;
    m_cc[5] = -0.0851906464f;
    m_cc[6] = -0.0785328001f;
    m_cc[7] = -0.118749999f;
    m_cc[8] = 0.065624997f;
    *(int *)&m_168 = g_trafficModelTab[m_176 * 0x2C];
    if (flags & 1) {
        if (g_trafficScriptLock)
            return false;
        m_174 |= 8;
        g_trafficScriptDriver = this;
    }
    return true;
}

// FUNCTION: 0x001a75a0
// Takes the vehicle (and its trailer) out of the traffic. Seven callers.
void CB3TrafficVehicle::Remove()
{
    m_17a |= 1;
    ReleaseRoute();
    if (g_trafficFrozen) {
        if (m_trailer)
            m_trailer->Remove();
    } else if (m_trailer && !(m_174 & 2)) {
        m_trailer->Remove();
    }
    VehicleReleaseCar(this);
    m_174 = 0;
}

// FUNCTION: 0x001a7600 ?InitalisePosition@CB3TrafficVehicle@@QAEXXZ
// Places the driver on its lane car's frame and attaches both axles (the PS2 build's
// CB3TrafficVehicle::InitalisePosition).
void CB3TrafficVehicle::InitalisePosition()
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    m_bc = m_b4 = 0.0f;                 // (chained, and 1.0 stored between the zeros: the game's store order)
    m_b8 = 1.0f;
    m_130 = 0.0f;
    m_c0 = 1.0f;
    CTrafficFrame *fr = &g_trafficFrames[m_route->m_49];
    m_matrix = fr->m;
    m_matrix.row[3] = Vec4Add(m_matrix.row[3], m_matrix.row[1] * m_120);
    m_60 = m_matrix.row[3];
    {
        CVec4 t = Vec4Sub(m_60, m_matrix.row[2] * 1.5f);
        ax[0].m_pos.x = t.x; ax[0].m_pos.y = t.y; ax[0].m_pos.z = t.z;
    }
    m_matrix.row[3] = Vec4Sub(ax[0].m_pos, m_matrix.row[2] * m_150);
    {
        CVec4 t = Vec4Add(m_matrix.row[3], m_matrix.row[2] * m_14c);
        ax[1].m_pos.x = t.x; ax[1].m_pos.y = t.y; ax[1].m_pos.z = t.z;
    }
    ax[0].Attach(this);
    ax[1].Attach(this);
    CVec4 *at = &m_matrix.row[2];
    *at = Vec4Sub(ax[0].m_pos, ax[1].m_pos);
    if (!((at->x != 0.0f || at->y != 0.0f || at->z != 0.0f) && at->NormaliseLength() != 0.0f))
        *at = fr->m.row[2];
    m_matrix.row[3] = Vec4Sub(ax[0].m_pos, *at * m_150);
    m_matrix.row[1] = Vec4Add(ax[0].m_dir, ax[1].m_dir);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    m_matrix.row[0] = Vec4Cross(m_matrix.row[1], m_matrix.row[2]);
    if (m_matrix.row[0].NormaliseLength() == 0.0f)
        m_matrix.row[0].x = 1.0f;
    m_matrix.row[1] = Vec4Cross(m_matrix.row[2], m_matrix.row[0]);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    if (m_trailer)
        m_trailer->InitaliseTrailerPosition();
}

// at = axle0 - axle1 normalised (fallback z = 1); pos = axle0 - at * m_150 (inlined twice in Drive).
static __forceinline void DriveAxleDir(CB3TrafficVehicle *d)
{
    CTrafficAxle *ax = (CTrafficAxle *)d;
    d->m_matrix.row[2] = Vec4Sub(ax[0].m_pos, ax[1].m_pos);
    if (IsNearZero(d->m_matrix.row[2]) || d->m_matrix.row[2].NormaliseLength() == 0.0f)
        d->m_matrix.row[2].z = 1.0f;
}
static __forceinline void DriveAxleAt(CB3TrafficVehicle *d)
{
    CTrafficAxle *ax = (CTrafficAxle *)d;
    DriveAxleDir(d);
    d->m_matrix.row[3] = Vec4Sub(ax[0].m_pos, d->m_matrix.row[2] * d->m_150);
}

// h3d (90 holds; 548 toggle combinations and 9 forms): step / dt stepped through a `float &`, step built in two or
// three statements, g_frameTime at each use, k as if/else, other clamp spellings: none under 90 (123-164 by reference).
// h8v 90 -> 76: the axle position copied through a named reference (`from`).
// i1v 76 -> 43 (about 1100 builds): the first `delta * step` through the operator (60), then g_frameTime read into dt before
// the target is built (43). Left, besides jump distances: the 2250 arm multiplies by g_frameTime from memory in the game,
// ours reloads it into XMM2 first; and `movaps xmm1,[row 2]` stands one row later than in the game.
// m7s 43 -> 39 (36 builds): row 2 read into a local in front of the axle's stores, the splat as the first factor. The 2250 arm:
// g_frameTime or a volatile dt read there 121-183, `dt *= 225` 189.
// m11s (35 forms, 39 holds): dt read volatile / `* one` with g_frameTime in the arm 125-184, `m = _mm_mul_ps(fwd, splat)` in any form 53 (the
// product is then right but fwd takes XMM0 for XMM1), the operator on row 2 66, equal arms on the 2250 product 39.
// m21s (23 forms, 39 holds): g_frameTime instead of dt in step 84, in the 2250 arm 157, in the 225 test 129; the axle product split or accumulated 39 / 53.
// t8x (39 forms, 39 holds): no dt local, `step = speed + g; step *= g_frameTime;` and a volatile g_frameTime in the 2250 arm: 41, 518 instructions, all right
// but the arm's operand order (game: k times [g_frameTime]) and fwd / splat in XMM0 / XMM1 (keys tie at 72, fwd is defined first; arms 57-185).
// m47x (19 builds, 39 holds): the splat in two / three / nested equal arms or as an intrinsic inside the sum 53, in a helper 95; g_frameTime through a pointer in
// equal arms 113-184; k inside the block, or multiplied by the constant first 41-55.
// m58x 39 -> MATCH (47 builds, plain C++): (1) g_frameTime at each use, no local. The 2250 arm then multiplies g_frameTime by k, the game k by g_frameTime:
// VC puts the operand with the larger symbol number first, and k's number was 16h against 21h of the global. With ten or more named values in front of k (any ten:
// 10 to 24 dead locals also give 0) k is numbered in the next chunk (C0h). The names route .. dodge below are those ten; `lateral` + `right` and `slow` + `push` go
// together (each pair moves the later pointers' numbers by two, one pair alone gives 43). (2) Axle 0's stores through `this`, not `ax`: then row 2 can be read behind them
// in the source and the scheduler lifts the load over them, as in the game (0x1A7D6D).
// FUNCTION: 0x001a7910 ?Drive@CB3TrafficVehicle@@QAEXXZ (m58x MATCH; history: h2d 171 -> 90: `const float &speed = m_speed` (VC then loads the member first in each product), one `dt` local, the whole `delta = Vec4Add(..)` written in both arms (the game stores the splat scale separately in each), and the two DriveAxle offsets splatted from named floats. Left: the game multiplies step by dt in place and frees XMM2, then re-reads g_frameTime in the 2250 arm; ours loads dt first, keeps `old` in XMM7 and step in XMM6. Tried about 450 forms and combinations of parenthesised terms (Sqrt(1 - (s * s)) helps only with the global written in the arm: 106; `dt` in the arm: 90); w49aa 237 -> 171: the second DriveAxleAt is split: `DriveAxleDir(this); float rd = row[2].Dot(row[0]); row[3] = ax[0].pos - row[2] * m_150;` (the game computes rd BETWEEN the new row 2 and the row-3 store of the second axle step; the one-helper form put the Dot after both: 237 -> 171, 29 `moved` rows gone). Left (all one cascade): the game's step lives in XMM7 (`movss xmm7,[m_speed]; addss xmm7,xmm2; movss xmm2,[g_frameTime]; mulss xmm7,xmm2`, g_frameTime then destroyed in place by `* 225` and re-read for the 2250 arm), ours puts g_frameTime in XMM7 and step in XMM2 (spilled to [esp+0xc], so every later step use reads the slot). Tried this round, all worse: `float spd = m_speed` local (194), `g_frameTime * (m_speed + g)` (189), `step = m_speed + g; step *= g_frameTime` (189), `ft` local for step and the 225 test (178). w3c 255 -> 237: `step = ((m_speed + g) * g_frameTime)` (parenthesised, m_speed first as the game's movss xmm7,[m_speed]; addss xmm7,xmm2); parenthesising the 225/2250/10 expressions lost it again (255), `ft` local 244/260; left: ours keeps g_frameTime in XMM7 (game XMM7 = step, ft in XMM2 then reloaded from memory for the 2250 arm); esc435: the m_bc sway `x*-0.05f + m_bc` compiled to subss of +0.05; a named product `sway` keeps the game's mulss [-0.05] + addss (0x1A80DB): 289 -> 255; esc429 BEHAVIOUR FIX: the k test is `g_frameTime * 225 > m_speed * step` (the game multiplies XMM2 = g_frameTime by 225.0 at 0x1A7AE7), not `g * 225`; score 276 -> 289 with the fix (the game re-reads g_frameTime for the k arm, ours keeps it in XMM7; tried a `ft` local for step and the test, 297; `(m_speed + g) * g_frameTime`, 289). Older note: frame 0x38 and the first 88 lines agree; then the game loads m_speed into XMM7 and g_frameTime into XMM2 for step = (speed + g) * ft and keeps the g_frameTime operand in memory for k, where ours folds m_speed/g_frameTime as memory operands (and loads ft into a register for the k arm); the rest differs by that register cascade; tried: delta kept as one function-scope CVec4 (frame 0x48), dt/speed local copies, g_frameTime * (m_speed + g), m_route reloaded for the frame and lateral)
// One driving step along the lane frame (this=EDI): moves axle 0 toward the lane's target, then rebuilds
// the vehicle basis from the two axles and eases the steering/lean values.
void CB3TrafficVehicle::Drive()
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    CVec4 old;
    const CVec4 &from = ax[0].m_pos;
    old = from;
    // m58x: the named values from here to `dodge` are counted, see the note above
    CTrafficRoute *route = m_route;
    int frame = route->m_49;
    CTrafficFrame *fr = &g_trafficFrames[frame];
    m_60 = fr->m_40;
    float height = m_120;
    m_60 = Vec4Add(m_60, m_matrix.row[1] * height);
    CVec4 d0 = Vec4Sub(m_60, old);
    float dist = d0.Length();
    float lateral = m_route->m_lateral;
    float right = d0.Dot(fr->m.row[0]);
    float side = lateral * right;
    float f = d0.Dot(fr->m.row[2]);
    float g;
    if (0.0f > f) {
        d0 = fr->m.row[2] * (0.0f - f);
        float over = f - 1.0f;
        float slow = over * 0.1f;
        float push = f * 2.0f;
        g = slow + push;
    } else {
        float over = f - 1.0f;
        g = over * 0.1f;
    }
    const float &speed = m_speed;       // loaded first in each product, as the game does
    float pace = speed + g;
    float step = pace * g_frameTime;
    if (step > dist)
        step = dist;
    if (0.0f > step)
        step = 0.0f;
    float dodge = m_dodgeTime * 2.0f;
    float k = side > 0.0f ? 2.0f : 1.0f / dodge;
    {
    CVec4 delta;
    if (g_frameTime * 225.0f > speed * step)
        delta = Vec4Add(d0, fr->m.row[2] * (k * g_frameTime * 2250.0f));
    else
        delta = Vec4Add(d0, fr->m.row[2] * (speed * k * step * krDodgePush));
    if (IsNearZero(delta) || delta.NormaliseLength() == 0.0f)
        delta.z = 1.0f;
    CVec4 cr = Vec4Cross(delta, m_matrix.row[2]);
    float s;
    if (cr.y > 0.0f)
        s = cr.Length();
    else
        s = 0.0f - cr.Length();
    float diff = s - m_130;
    if (m_130 > 0.0f) {
        if (diff > krLateralFineStep)
            s = m_130 + krLateralFineStep;
        if (-krLateralStep > diff)
            s = m_130 - krLateralStep;
    } else {
        if (diff > krLateralStep)
            s = m_130 + krLateralStep;
        if (-krLateralFineStep > diff)
            s = m_130 - krLateralFineStep;
    }
    m_130 = s;
    float c = Sqrt(1.0f - s * s);
    delta.x = m_matrix.row[2].x * c - s * m_matrix.row[2].z;
    delta.z = m_matrix.row[2].x * s + c * m_matrix.row[2].z;
    float back = m_14c;
    delta = Vec4Add(old, delta * step);
    // m58x: axle 0 through `this`, not `ax`: the compiler then knows that these stores leave row 2 alone
    ((CTrafficAxle *)this)->m_pos.x = delta.x;
    ((CTrafficAxle *)this)->m_pos.y = delta.y;
    ((CTrafficAxle *)this)->m_pos.z = delta.z;
    delta = Vec4Add(m_matrix.row[3], CVec4(_mm_mul_ps(m_matrix.row[2].v, _mm_load1_ps(&back))));
    ax[1].m_pos.x = delta.x; ax[1].m_pos.y = delta.y; ax[1].m_pos.z = delta.z;
    }
    if (m_type == 8 || m_type == 9) {
        ax[0].Follow(&m_60);
        CVec4 tmp;
        tmp = ax[0].m_pos;
        ax[1].Follow(&tmp);
    }
    DriveAxleAt(this);
    if (!ax[0].Advance())
        ax[0].m_dir = fr->m.row[1];
    if (!ax[1].Advance())
        ax[1].m_dir = ax[0].m_dir;
    DriveAxleDir(this);
    float rd = m_matrix.row[2].Dot(m_matrix.row[0]);
    m_matrix.row[3] = Vec4Sub(ax[0].m_pos, m_matrix.row[2] * m_150);
    m_matrix.row[1] = Vec4Add(ax[0].m_dir, ax[1].m_dir);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    m_matrix.row[0] = Vec4Cross(m_matrix.row[1], m_matrix.row[2]);
    if (m_matrix.row[0].NormaliseLength() == 0.0f)
        m_matrix.row[0].x = 1.0f;
    m_matrix.row[1] = Vec4Cross(m_matrix.row[2], m_matrix.row[0]);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    if (*((signed char *)m_body + 0xD) > 0) {
        m_128 = step / m_120 + m_128;
        if (m_128 > 628.31854f)
            m_128 -= 628.31854f;
        else if (-628.31854f > m_128)
            m_128 += 628.31854f;
    }
    if (!(m_174 & 4)) {
        m_bc *= 0.95f;
        float sway = ((CTrafficCar *)m_route)->m_18 * m_158 * -0.05f;
        m_bc = sway + m_bc;
        m_bc = ClampF(m_bc, 0.0f - m_15c, m_15c);
        m_c0 = Sqrt(1.0f - m_bc * m_bc);
        m_b4 *= 0.9f;
        m_b4 = m_154 * rd * m_speed * m_speed * 0.1f + m_b4;
        m_b4 = ClampF(m_b4, 0.0f - m_15c, m_15c);
        m_b8 = Sqrt(1.0f - m_b4 * m_b4);
    }
}

// FUNCTION: 0x001a8220 ?InitaliseTrailerPosition@CB3TrafficVehicle@@QAEXXZ
// (esc114: the scaled row is `prod = at; prod = prod * k;`, a copy scaled in place; `prod = at * k` swapped
// the at/prod XMM registers, score 31.)
// Places every towed vehicle in the chain behind this one (this=EAX): copies the lead's state,
// derives the trailer's two axles from the lead's frame and refreshes the racer distance lists.
void CB3TrafficVehicle::InitaliseTrailerPosition()
{
    CB3TrafficVehicle *t = this;
    do {
        CB3TrafficVehicle *p = (CB3TrafficVehicle *)t->m_10c;
        if (!p)
            return;
        CTrafficAxle *ax = (CTrafficAxle *)t;
        t->m_17a = p->m_17a;
        t->m_blink = p->m_blink;
        t->m_17b = p->m_17b;
        t->m_speed = p->m_speed;
        t->m_matrix = p->m_matrix;
        CVec4 at;
        at = p->m_matrix.row[2];
        CVec4 prod = at;
        prod = prod * ((CB3TrafficVehicle *)t->m_10c)->m_134;
        CVec4 base = Vec4Add(p->m_matrix.row[3], prod);
        t->m_matrix.row[2] = at;
        t->m_matrix.row[3] = Vec4Add(base, t->m_matrix.row[2] * t->m_138);
        if ((t->m_174 & 4) && t->m_10c && (t->m_type == 8 || t->m_type == 9)) {
            CVec4 v = Vec4Add(t->m_matrix.row[3], t->m_matrix.row[2] * t->m_150);
            ax[0].m_pos.x = v.x; ax[0].m_pos.y = v.y; ax[0].m_pos.z = v.z;
            ax[0].Attach(t);
        }
        {
            CVec4 v = Vec4Add(t->m_matrix.row[3], t->m_matrix.row[2] * t->m_14c);
            CVec4 *pos = &ax[1].m_pos;
            pos->x = v.x; pos->y = v.y; pos->z = v.z;
        }
        ax[1].Attach(t);
        t->m_matrix.row[2] = Vec4Sub(base, ax[1].m_pos);
        if (t->m_matrix.row[2].NormaliseLength() == 0.0f)
            t->m_matrix.row[2].z = 1.0f;
        t->m_matrix.row[3] = Vec4Add(base, t->m_matrix.row[2] * t->m_138);
        t->m_matrix.row[1] = Vec4Add(p->m_matrix.row[1], ax[1].m_dir);
        if (t->m_matrix.row[1].NormaliseLength() == 0.0f)
            t->m_matrix.row[1].y = 1.0f;
        t->m_matrix.row[0] = Vec4Cross(t->m_matrix.row[1], t->m_matrix.row[2]);
        if (t->m_matrix.row[0].NormaliseLength() == 0.0f)
            t->m_matrix.row[0].x = 1.0f;
        t->m_matrix.row[1] = Vec4Cross(t->m_matrix.row[2], t->m_matrix.row[0]);
        if (t->m_matrix.row[1].NormaliseLength() == 0.0f)
            t->m_matrix.row[1].y = 1.0f;
        int numRacers = g_raceState.numRacers;
        for (int r = 0; r < numRacers; r++) {
            CVec4 d = Vec4Sub(t->m_matrix.row[3], *(CVec4 *)((char *)g_raceState.racers[r] + 0x40));
            d.y = 0.0f;
            float dist = d.Length();
            CB3TrafficSystem &w = g_trafficSystem;
            w.m_racerDist[r][t->m_index] = dist;
            if (dist < 16.0f)
                w.m_362AE[r][w.m_3635C[r]++] = t->m_index;      // g_nearTraffic / g_numNearTraffic
            if (dist < 100.0f)
                w.m_36218[r][w.m_36356[r]++] = t->m_index;      // g_aiNearCarIds / g_aiNearCarCount
            w.m_racerFlag[r][w.m_36350[r]++] = t->m_index;
        }
        t = t->m_trailer;
    } while (t);
}

// FUNCTION: 0x001a8640 ?UpdateTrailerPosition@CB3TrafficVehicle@@QAEXXZ
// h3d 103 -> MATCH: m lives in a slot because CVec4::operator-'s asm names it (`-m->row[0]`), not because it is exposed:
// CONV_EXPOSE removed, and the lead copy goes to m_matrix, not *m (458 -> 99); numRacers is read in front of the m_174 test
// (86); the rebuilt at row is m_matrix.row[2] at every use, no pointer (37 less); tgt in two statements (6);
// m is taken before the five lead copies, which keeps EAX busy, so the bytes go through DL (4 -> 0).
// Older notes. esc446: a CVec4 reference for ax[1].m_pos's xyz stores (217), the list caps
// (BEHAVIOUR FIX, 188), m_10c re-read for the axle copy (184), the copy through SAxleCopy (dword quad moves, 137).
// esc448: plain `ax[1] = *(CTrafficAxle *)..` copy with the header's named STrafficQuad union (the game's
// `add eax,0x30` source pointer and dword quad moves): 103. The anonymous-union form copied both members (192).
// Per frame: re-places a towed vehicle (this=EDI) behind the vehicle it follows (m_10c): the hitch point
// is the lead's position plus its at row * m_134; the axles follow it, the frame is rebuilt from them, the
// wheel roll angle advances and the racer distance lists are refreshed (the PS2 build's
// CB3TrafficVehicle::UpdateTrailerPosition). A removed lead (m_17a & 1) just copies the lead's frame.
void CB3TrafficVehicle::UpdateTrailerPosition()
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    bool follow;
    if (!(m_174 & 4))
        follow = false;
    else if (!m_10c)
        follow = false;
    else if (m_type == 8 || m_type == 9)
        follow = true;
    else
        follow = false;
    CB3TrafficVehicle *p = (CB3TrafficVehicle *)m_10c;
    CMatrix *m = &m_matrix;
    m_17a = p->m_17a;
    m_blink = p->m_blink;
    m_17b = p->m_17b;
    m_speed = p->m_speed;
    m_c8 = p->m_c8;
    if (!(m_17a & 1)) {
        CVec4 *at = &m->row[2];
        CVec4 old, tgt;
        old = ax[1].m_pos;
        tgt = p->m_matrix.row[2] * p->m_134;
        tgt = Vec4Add(p->m_matrix.row[3], tgt);
        *at = Vec4Sub(tgt, old);
        if (at->NormaliseLength() == 0.0f)
            *at = p->m_matrix.row[2];
        m->row[3] = Vec4Add(tgt, *at * m_138);
        {
            CVec4 t = Vec4Add(m->row[3], *at * m_14c);
            CVec4 &p1 = ax[1].m_pos;
            p1.x = t.x; p1.y = t.y; p1.z = t.z;
        }
        if (!ax[1].Advance())
            ax[1].m_dir = p->m_matrix.row[1];
        if (follow) {
            ax[0].m_pos.x = tgt.x; ax[0].m_pos.y = tgt.y; ax[0].m_pos.z = tgt.z;
            if (!ax[1].Advance())
                ax[0].m_dir = p->m_matrix.row[1];
            ax[0].Follow(&tgt);
            CVec4 mid;
            mid = ax[0].m_pos;
            ax[1].Follow(&mid);
        }
        m_matrix.row[2] = Vec4Sub(tgt, ax[1].m_pos);
        if (m_matrix.row[2].NormaliseLength() == 0.0f)
            m_matrix.row[2].z = 1.0f;
        m_matrix.row[3] = Vec4Add(tgt, m_matrix.row[2] * m_138);
        m_matrix.row[1] = Vec4Add(p->m_matrix.row[1], ax[1].m_dir);
        if (m_matrix.row[1].NormaliseLength() == 0.0f)
            m_matrix.row[1].y = 1.0f;
        m_matrix.row[0] = Vec4Cross(m_matrix.row[1], m_matrix.row[2]);
        if (m_matrix.row[0].NormaliseLength() == 0.0f)
            m_matrix.row[0].x = 1.0f;
        m_matrix.row[1] = Vec4Cross(m_matrix.row[2], m_matrix.row[0]);
        if (m_matrix.row[1].NormaliseLength() == 0.0f)
            m_matrix.row[1].y = 1.0f;
        float moved = Vec4Sub(ax[1].m_pos, old).Length();
        if (((signed char *)m_body)[0xD] > 0) {
            m_128 += moved / m_120;
            if (m_128 > 628.318542f)
                m_128 -= 628.318542f;
            else if (-628.318542f > m_128)
                m_128 += 628.318542f;
        }
    } else {
        m_matrix = p->m_matrix;
        unsigned char drv = ax[1].m_driver;
        ax[1] = *(CTrafficAxle *)((char *)m_10c + 0x30);
        ax[1].m_driver = drv;
    }
    int numRacers = g_raceState.numRacers;
    if (!(m_174 & 2)) {
        for (int r = 0; r < numRacers; r++) {
            CVec4 d = Vec4Sub(m_matrix.row[3], *(CVec4 *)((char *)g_raceState.racers[r] + 0x40));
            d.y = 0.0f;
            float dist = d.Length();
            CB3TrafficSystem &w = g_trafficSystem;
            w.m_racerDist[r][m_index] = dist;
            // esc446 BEHAVIOUR FIX: the game caps both lists (8 near cars, 25 AI candidates; 0x1A8B3D, 0x1A8B63).
            if (dist < 16.0f && w.m_3635C[r] < 8)
                w.m_362AE[r][w.m_3635C[r]++] = m_index;         // g_nearTraffic / g_numNearTraffic
            if (dist < 100.0f && w.m_36356[r] < 25)
                w.m_36218[r][w.m_36356[r]++] = m_index;         // g_aiNearCarIds / g_aiNearCarCount
            w.m_racerFlag[r][w.m_36350[r]++] = m_index;
        }
        if (follow) {
            m->row[2] = -m->row[2];
            m->row[0] = -m->row[0];
        }
    }
}

// FUNCTION: 0x001a8c30
void CB3TrafficVehicle::ReleaseRoute()
{
    if (m_route) {
        ((CTrafficCar *)m_route)->Unlink();
        m_route->Clear();
        g_trafficSystem.FreeRoute((CTrafficCar *)m_route);
        m_route = 0;
    }
    if (m_link) {
        m_link = 0;
        m_linkDist = -1.0f;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_trafficDodgeTime[14] = {            // 0x003A5EA4
    1.0f, 4.0f, 3.0f, 1.5f, 1.5f, 1.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.5f, 3.0f, 0.5f,
};
unsigned char g_trafficHornCycle;                        // 0x00499D20
// ==== end of data ====

// ---- traffic_004.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x001a8c90
// Three callers (the traffic set-up loops at 0x1A1100, 0x1A1813, 0x1A1E73).
// Matching notes: m_17a is read into a local right after the memset (esc297); the zero vector for m_60
// is formed at the top and stored late, so its XMM3 is live across the 0/-1/1 constants (esc303: also
// fixes the +0xC4/+0x11C store order); the driver must not escape g_trafficHornCycle (the pop edi
// placement before the tail stores).
void CB3TrafficVehicle::Reset()
{
    __m128 zero = _mm_setzero_ps();
    m_matrix.row[0] = g_vecX;
    m_matrix.row[1] = g_vecY;
    m_matrix.row[2] = g_vecZ;
    m_matrix.row[3] = g_vecOrigin;
    m_route = 0;
    m_link = 0;
    m_speed = 0.0f;
    m_linkDist = -1.0f;
    memset(&m_matrix, 0, 0x80);
    unsigned char f = m_17a;
    m_c8 = 0;
    m_blink = 0;
    m_17b = 0;
    m_index = 0;
    m_hornState = 0;
    m_16c = 0;
    m_type = 0;
    m_c9 = 0;
    m_10c = 0;
    m_trailer = 0;
    m_body = 0;
    m_108 = 0;
    m_174 = 0;
    m_bc = 0.0f;
    m_c0 = 1.0f;
    m_b4 = 0.0f;
    m_b8 = 1.0f;
    m_128 = 0.0f;
    m_12c = 0.0f;
    m_130 = 0.0f;
    m_120 = 0.0f;
    m_dodgeTime = 1.0f;
    m_13c = 0.0f;
    m_hornRacer = -1;
    for (int t = 0; t < 3; t++)
        (&m_blinkTime)[t] = -1.0f;
    m_14c = 0.0f;
    m_150 = 0.0f;
    m_154 = 0.0f;
    m_158 = 0.0f;
    m_15c = 0.0f;
    m_168 = 0.0f;
    m_pos = 0.0f;
    m_nextScan = 0.0f;
    m_134 = 0.0f;
    m_138 = 0.0f;
    m_17a = f | 1;
    m_60.v = zero;
    for (int i = 0; i < TRAFFIC_MAX_RACERS; i++)
        m_racerAhead[i] = 0.0f;
    m_176 = 0;
    m_171 = 0;
    m_hornStep = 0;
    m_hornCycle = 0;
    g_trafficHornCycle = 0;
}

// FUNCTION: 0x001a8e80
// Caller 0x1A8FCE (0x1A8EE0). Looks for the next link; when it finds one and the route asked for
// it, clears the request.
void CB3TrafficVehicle::TryLink()
{
    bool pending = (m_route->m_flags >> 2) & 1;
    if (m_route->FindLink(&m_link, &m_linkDist, &m_pos, m_route->m_4c, pending) && pending) {
        m_route->m_48 = 0;
        m_route->m_flags &= ~ROUTEFLAG_PENDING;
    }
}

// FUNCTION: 0x001a8ee0
// Caller 0x1A6DDD (0x1A6B40). While joining a path: slow down behind the car already on it, or
// switch over once past the join point. Otherwise looks for the next link and sets the indicators.
void CB3TrafficVehicle::UpdateLink()
{
    CTrafficPath *link = m_link;
    if (link) {
        CTrafficRoute *route = m_route;
        if (route->m_30 >= m_pos) {
            EnterLink(link, m_linkDist);
            if (m_route->m_state == 6 || m_route->m_state == 7)
                m_route->m_state = 1;
        } else {
            unsigned char laneCarId = g_laneCars[link->laneBase + (unsigned short)m_linkDist];
            CTrafficCar *carAhead;
            if (laneCarId != TRAFFICCAR_NONE)
                carAhead = GetTrafficCar(GetTrafficCar(laneCarId)->ahead);
            else
                carAhead = GetTrafficCar(link->firstCar);
            if (!carAhead)
                return;
            float gap = m_linkDist - carAhead->pathParam;
            if (gap < 3.0f) {
                if (m_pos - route->m_30 > gap)
                    route->m_state = 6;
                else
                    route->m_state = 7;
            }
        }
    } else if (m_route->m_48 > 0) {
        TryLink();
        if (m_link && m_route->m_48 > 0)
            m_route->m_48--;
        if (!g_trafficNoBlink) {
            if (m_route->m_4c)
                m_blink |= 1;
            else
                m_blink |= 4;
            if (m_blinkTime < 0.0f)
                m_blinkTime = 0.0f;
        }
    }
}

// FUNCTION: 0x001a9040
// Moves the vehicle onto `link` at parameter `dist`, with a random lateral offset.
void CB3TrafficVehicle::EnterLink(CTrafficPath *link, float dist)
{
    float offset = (float)((int)(g_trafficRandom.Int() % 1000) - 500) * 0.0002f + 0.5f;
    unsigned char ahead = m_route->m_45;
    if (ahead != TRAFFICCAR_NONE) {
        CTrafficRoute *car = TrafficRoute(ahead);
        if (car->m_owner == TRAFFICCAR_NONE) {
            if (m_trailer && !g_trafficFrozen)
                car->m_owner = m_trailer->m_index;
            else
                car->m_owner = m_index;
        }
    }
    m_route->Clear();
    m_route->Place(link, dist, offset, 1);
    m_route->GetFrame(m_route->m_30, &g_trafficFrames[m_route->m_49]);
    bool scripted = (m_174 >> 2) & 1;
    m_route->Attach(link, scripted, false);
    m_link = 0;
    m_linkDist = 0.0f;
    m_route->m_flags &= ~ROUTEFLAG_PENDING;
}
// ==== end of data ====

// ---- traffic_005.cpp until q2x (tools/filemerge.py) ----
// Starts honking at racer i (one horn pattern of five, handed out in turn). esc343: the game expands it
// in both callers (0x1A9360 idiv by 5 inline, 0x1A9600 too); plain `inline` left it out of line under
// the driver's -inlT56 thresholds, which cost both callers and DoTraffic's convention (147 -> 70, 213 -> 152).
__forceinline void CB3TrafficVehicle::StartHorn(int i)
{
    if (m_hornState == 0) {
        m_hornCycle = g_trafficHornCycle;
        m_hornState = 2;
        m_hornTime = 0.0f;
        m_hornStep = 0;
        g_trafficHornCycle = (g_trafficHornCycle + 1) % 5;
    }
    m_hornRacer = (signed char)i;
}

// FUNCTION: 0x001a9170
// f9a: MATCH (38 -> 0) with the first loop's difference as a declared-then-assigned CVec4 (`CVec4 rel; rel =
// Vec4Sub(..);`, the esc369 form of 0x1A9360): the game loads row3 before pos and copies the difference for the
// multiply; the loop-head padding went with it. `m_matrix.row[2].Dot(rel)` stays at 38, a `float *` walk 14.
// (history, when NONMATCHING: game this=EAX copied to ESI, now kept in XMM5 and the 0.4 store not tail-merged; ours this direct in ESI, now in XMM2; tried: named CVec4 d in loop 1, dropping the driver inliner-threshold line - both score-neutral; suspect: R3f - our ApplyNiceOncomingBehaviour 0x1A9600 takes this on the stack - push esi - where the game passes ESI; game ApplyNiceOncomingBehaviour re-reads m_route with no route local and keeps dodged in a stack byte, so drop its route local first; esc228: done (ApplyNiceOncomingBehaviour re-reads m_route, neutral for both); DoTrafficBehaviour' only register param is this, so no declaration order applies: the cause is ApplyNiceOncomingBehaviour's this-on-stack entry (R3f); best score 63; hk3_27 tried: `now` read after the vector loop (85), `reacted` inside the speed block (74), else-nested oncoming call (63, same): all no better; esc343: StartHorn __forceinline (the game expands it in both callees) 63 -> 60 and DoTraffic now takes this in EAX (convprobe SAME); left: Oncoming takes this in EDI (game ESI) so ours copies this to EBX/EDI, now XMM2 vs XMM5; an esc44 wrapper on the oncoming call is not needed (same 152 for the callee, 66 for this); best score 60; esc405: with 0x1A9600 matched (GetFrame stand-in this=ECX) 60 -> 38: left the first loop (ours jumps over loop-head padding, `jmp; lea esp,[esp]; nop`, the game has none) and its XMM numbering (game: row3 into XMM0 first, pos-row3 in XMM2 then copied to XMM0 for the multiply))
// Caller 0x1A6E20 (0x1A6B40).
void CB3TrafficVehicle::DoTrafficBehaviour(CTrafficRacer *racers, int count)
{
    // m47x: no CONV_STACK pins here or in the two callees: the conventions come out right without them, and the pins let
    // 0x1A20F0's `view` escape in the whole-program link (17 -> 3 rows there).
    float now = g_worldTime;
    bool reacted = false;

    for (int i = 0; i < count; i++) {
        CVec4 rel;
        rel = Vec4Sub(racers[i].pos, m_matrix.row[3]);
        m_racerAhead[i] = rel.Dot(m_matrix.row[2]);
    }

    if (now > m_nextScan) {
        m_route->m_lateral = 0.0f;
        m_dodgeTime = 1.0f;
        m_nextScan = now;
        if (m_speed > 2.0f) {
            for (int i = 0; i < count; i++) {
                float dist = g_trafficRacerDist[i][m_index];
                if (dist >= 0.0f && dist < krOncomingRange) {
                    float dot = m_matrix.row[2].Dot(racers[i].dir);
                    if (dot > 0.0f) {
                        if (ApplyNiceSameWayBehaviour(racers, i, dist)) {
                            m_nextScan = now + krScanInterval;
                            reacted = true;
                        }
                    } else if (ApplyNiceOncomingBehaviour(racers, i, dist)) {
                        m_nextScan = now + krSlowScanInterval;
                        reacted = true;
                    }
                }
            }
            if (reacted)
                return;
        }
        if (m_hornState == 1) {
            m_hornState = 0;
            m_hornRacer = -1;
        }
    }
}

// FUNCTION: 0x001a9360
// esc343: StartHorn expanded inline 147 -> 70. esc369: MATCH from three source changes: racers[i] read at
// each use with no racer pointer local (racer ESI / frame EAX as the game, 70 -> 28), the side vector as a
// declared-then-assigned CVec4 (`CVec4 rel; rel = Vec4Sub(..);`: the game loads row3/row0 before pos, 28 -> 6),
// and the 10 m check nested inside the `dist < 25 && ahead < 0` test (constant hoist order, 6 -> 0).
// A racer coming up behind: move over, away from its side.
bool CB3TrafficVehicle::ApplyNiceSameWayBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_49];

    if (racers[i].m_69) {
        if (dist < 40.0f && !(m_racerAhead[i] > 0.0f && dist >= krRacerPassedRange)) {
            CVec4 rel;
            rel = Vec4Sub(racers[i].pos, frame->m.row[3]);
            float side = rel.Dot(frame->m.row[0]);
            if (side > -krDodgeSide && side < krDodgeSide) {
                m_dodgeTime = MaxF(krDodgeTimeNear, m_dodgeTime);
                if (side > 0.0f)
                    m_route->m_lateral += krDodgeLateral;
                else
                    m_route->m_lateral -= krDodgeLateral;
                return true;
            }
        }
        return false;
    }

    if (dist < krRacerPassedRange && m_racerAhead[i] < 0.0f) {
        if (dist >= 10.0f)
            return false;
    }
    CVec4 rel;
    rel = Vec4Sub(racers[i].pos, frame->m.row[3]);
    float side = rel.Dot(frame->m.row[0]);
    if ((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)) {
        m_dodgeTime = MaxF(krDodgeTimeFar, m_dodgeTime);
        if (side > 0.0f)
            m_route->m_lateral += 1.0f;
        else
            m_route->m_lateral -= 1.0f;
        if (m_racerAhead[i] > 10.0f)
            StartHorn(i);
        return true;
    }
    return false;
}

// FUNCTION: 0x001a9600
// (esc405 match: the GetFrame stand-in takes this in ECX like 0x19FFA0, 152 -> 96; ONE `return dodged` at the end
// that the failed tests jump to (the game spills dodged=0 across the GetFrame call: `mov cl,[esp+0x13]`), 96 -> 50;
// the +-20 test as `!(side > -20 && side < 20)`, 50 -> 38; a `&racers[i].pos` pointer (`lea edi,[..+0x30]`), 38 -> 1;
// the GetFrame output local is a CMatrix (0x40 bytes: frame 0x68), 1 -> MATCH.)
// A racer ahead: swerve if it is beside the lane.
bool CB3TrafficVehicle::ApplyNiceOncomingBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_49];
    bool dodged = false;
    bool behind = true;

    if (m_racerAhead[i] < 0.0f) {
        if (dist >= krDodgeKeepRange)
            return false;
        behind = false;
    }

    const CVec4 *racerPos = &racers[i].pos;
    if (behind) {
        float side = Vec4Sub(*racerPos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!(side > -20.0f && side < 20.0f))
            goto done;
        CMatrix ahead;   // GetFrame writes only the matrix part of a frame (the game's local is 0x40 bytes)
        m_route->GetFrame(m_route->m_30 + m_racerAhead[i] * 0.16666667f, (CTrafficFrame *)&ahead);
        CVec4 d = Vec4Sub(*racerPos, ahead.row[3]);
        float side2 = d.Dot(ahead.row[0]);
        if (!((side2 > -6.0f && side2 < -1.0f) || (side2 > 1.0f && side2 < 6.0f)))
            goto done;
        if (side2 > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    } else {
        float side = Vec4Sub(*racerPos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)))
            goto done;
        if (side > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    }

    dodged = true;
    if (m_racerAhead[i] > 0.0f)
        StartHorn(i);
done:
    return dodged;
}
