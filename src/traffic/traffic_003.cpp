// Traffic vehicle update (config/tu_split.csv tu 514, 0x1A6B40-0x1A8C90). Placeholder names.
// Decompiled so far: Remove (0x1A75A0) and ReleaseRoute (0x1A8C30).
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"           // CTrafficWorld (g_trafficWorld), CTrafficCar

// FUNCTION: 0x001a75a0
// Takes the vehicle (and its trailer) out of the traffic. Seven callers.
void CTrafficDriver::Remove()
{
    m_17a |= 1;
    ReleaseRoute();
    if (g_trafficFrozen) {
        if (m_trailer)
            m_trailer->Remove();
    } else if (m_trailer && !(m_174 & 2)) {
        m_trailer->Remove();
    }
    g_trafficWorld.ReleaseCar(this, true);
    m_174 = 0;
}

// FUNCTION: 0x001a8c30
void CTrafficDriver::ReleaseRoute()
{
    if (m_route) {
        ((CTrafficCar *)m_route)->Unlink();
        m_route->Clear();
        g_trafficWorld.FreeRoute((CTrafficCar *)m_route);
        m_route = 0;
    }
    if (m_link) {
        m_link = 0;
        m_linkDist = -1.0f;
    }
}

#include "world/trafficaxle.h"
#include <math.h>
#include "game/racers.h"                // g_raceState.numRacers / racers (0x73A19C / 0x73A1A8)
extern const float g_trafficTypeLean[];                 // 0x003A5E74 (by CTrafficDriver::m_type; -> +0x15C)
extern const int   g_trafficModelTab[];                 // 0x004795E8 (stride 0xB0 by +0x176; dword 0 -> +0x168)
extern unsigned char g_trafficScriptLock;               // 0x00649B99
extern CTrafficDriver *g_trafficScriptDriver;           // 0x00739C68

static __forceinline void ResetAxle(CTrafficAxle &a)
{
    a.m_point = -1;
    a.m_pos.x = a.m_pos.y = a.m_pos.z = a.m_pos.w = 0.0f;
    a.m_dir.x = 0.0f; a.m_dir.y = 1.0f; a.m_dir.z = 0.0f;
    a.m_quad[0] = a.m_quad[1] = a.m_quad[2] = a.m_quad[3] = 0xFFFF;
    a.m_path = 0xFF;
    a.m_driver = 0xFF;
    a.m_points = 0;
}

// FUNCTION: 0x001a7210 ?Setup@CTrafficDriver@@QAE_NHH@Z (NONMATCHING store schedule differs: the game uses the zero in EBX (xor ebx,ebx, compares of the body flag bytes against BL), loads body (+0xB0) after the axle stores and keeps the axle stores in a different interleave (ax0 point/pos/dir/quads, route/link/points, ax1); the body-vector reads are movaps copies as in the game; tried: loop vs two forceinline ResetAxle calls, CVec4 local copies, integer vs movaps vector copies)
// Initialises a freshly popped driver for a vehicle type (a2 & 1: scripted).
bool CTrafficDriver::Setup(int type, int a2)
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    char *body = (char *)m_body;
    m_linkDist = -1.0f;
    ResetAxle(ax[0]);
    m_route = 0;
    m_link = 0;
    ResetAxle(ax[1]);
    m_10c = 0;
    m_trailer = 0;
    m_14c = 0.0f;
    m_150 = 0.0f;
    if (body) {
        float r = *(float *)(body + 0x18);
        m_120 = r;
        if (r < 0.1f)
            m_120 = 0.1f;
        CVec4 v;
        if (body[0x16BA]) { v = **(CVec4 **)(body + 0x169C); m_150 = v.z; }
        if (body[0x16BB]) { v = **(CVec4 **)(body + 0x16A0); m_14c = v.z; }
        if (body[0x16BC]) { v = **(CVec4 **)(body + 0x16A4); m_138 = v.z * -1.0f; }
        if (body[0x16BD]) { v = **(CVec4 **)(body + 0x16A8); m_134 = v.z; }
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
        m_158 = 0.2f / *(float *)(body + 0xE80);
        m_154 = 0.2f / *(float *)(body + 0xE88);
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
    float *light = (float *)((char *)this + 0xCC);
    light[0] = 0.3125f;
    light[1] = 0.247825757f;
    light[2] = -0.0931382477f;
    light[3] = 0.15f;
    light[4] = 0.146874994f;
    light[5] = -0.0851906464f;
    light[6] = -0.0785328001f;
    light[7] = -0.118749999f;
    light[8] = 0.065624997f;
    *(int *)&m_168 = g_trafficModelTab[m_176 * 0x2C];
    if (a2 & 1) {
        if (g_trafficScriptLock)
            return false;
        m_174 |= 8;
        g_trafficScriptDriver = this;
    }
    return true;
}

// FUNCTION: 0x001a7600 ?InitalisePosition@CTrafficDriver@@QAEXXZ
// Places the driver on its lane car's frame and attaches both axles (the PS2 build's
// CB3TrafficVehicle::InitalisePosition).
void CTrafficDriver::InitalisePosition()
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

// FUNCTION: 0x001a8220 ?InitaliseTrailerPosition@CTrafficDriver@@QAEXXZ (NONMATCHING one register swap: after the parent-frame copy the game keeps the parent's at row in XMM1 (copy for the multiply in XMM2, stored before the add) where we keep it in XMM2; everything else incl. the racer loop (members of g_trafficWorld, so the counts are inc-in-memory) is identical; tried: store row2 before/after the base sum, local copies of row2/row3, += form)
// Places every towed vehicle in the chain behind this one (this=EAX): copies the lead's state,
// derives the trailer's two axles from the lead's frame and refreshes the racer distance lists.
void CTrafficDriver::InitaliseTrailerPosition()
{
    CTrafficDriver *t = this;
    do {
        CTrafficDriver *p = (CTrafficDriver *)t->m_10c;
        if (!p)
            return;
        CTrafficAxle *ax = (CTrafficAxle *)t;
        t->m_17a = p->m_17a;
        t->m_blink = p->m_blink;
        t->m_17b = p->m_17b;
        t->m_speed = p->m_speed;
        t->m_matrix = p->m_matrix;
        CVec4 prod = p->m_matrix.row[2] * ((CTrafficDriver *)t->m_10c)->m_134;
        t->m_matrix.row[2] = p->m_matrix.row[2];
        CVec4 base = Vec4Add(p->m_matrix.row[3], prod);
        t->m_matrix.row[3] = Vec4Add(base, t->m_matrix.row[2] * t->m_138);
        if ((t->m_174 & 4) && t->m_10c && (t->m_type == 8 || t->m_type == 9)) {
            CVec4 v = Vec4Add(t->m_matrix.row[3], t->m_matrix.row[2] * t->m_150);
            ax[0].m_pos.x = v.x; ax[0].m_pos.y = v.y; ax[0].m_pos.z = v.z;
            ax[0].Attach(t);
        }
        {
            CVec4 v = Vec4Add(t->m_matrix.row[3], t->m_matrix.row[2] * t->m_14c);
            ax[1].m_pos.x = v.x; ax[1].m_pos.y = v.y; ax[1].m_pos.z = v.z;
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
            CTrafficWorld &w = g_trafficWorld;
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

#ifdef B3_MVP
// ---------------------------------------------------------------------------------------------
// mvp_loop32: the per-frame update and driving step. MVP drafts from the disassembly (0x1A6B40,
// 0x1A7910); not matched, not harness targets. Field access is by byte offset (the
// CTrafficDriver view in traffic/trafficcar.h has gaps).
extern float g_frameTime;                               // 0x0060EA1C
extern const float g_trafficHornTimes[];                // 0x0041A440 (5 per horn cycle)

#define DF(T, off) (*(T *)((char *)d + (off)))
#define DV(off) (*(CVec4 *)((char *)d + (off)))

static inline float Mvp_Len3(const CVec4 &v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
static inline void Mvp_Cross(CVec4 &o, const CVec4 &a, const CVec4 &b)
{
    float x = a.y * b.z - a.z * b.y, y = a.z * b.x - a.x * b.z, z = a.x * b.y - a.y * b.x;
    o.x = x; o.y = y; o.z = z; o.w = a.w * b.w - a.w * b.w;
}
static inline void Mvp_Madd(CVec4 &o, const CVec4 &a, const CVec4 &b, float s)
{
    o.x = a.x + b.x * s; o.y = a.y + b.y * s; o.z = a.z + b.z * s; o.w = a.w + b.w * s;
}
static inline void Mvp_Sub(CVec4 &o, const CVec4 &a, const CVec4 &b)
{
    o.x = a.x - b.x; o.y = a.y - b.y; o.z = a.z - b.z; o.w = a.w - b.w;
}
// at = axle0 - axle1 normalised (fallback z = 1); pos = axle0 - at * m_150.
static void Mvp_AxleAt(CTrafficDriver *d)
{
    CVec4 &at = DV(0x90);
    Mvp_Sub(at, DV(0x00), DV(0x30));
    if (Mvp_Len3(at) < 2.3283064e-10f || at.NormaliseLength() == 0.0f)
        at.z = 1.0f;
    Mvp_Madd(DV(0xA0), DV(0x00), at, -DF(float, 0x150));
}
// up = axle normals summed; right = up x at; up = at x right (each normalised with a fallback).
static void Mvp_Basis(CTrafficDriver *d)
{
    CVec4 &right = DV(0x70), &up = DV(0x80), &at = DV(0x90);
    up.x = DV(0x10).x + DV(0x40).x; up.y = DV(0x10).y + DV(0x40).y;
    up.z = DV(0x10).z + DV(0x40).z; up.w = DV(0x10).w + DV(0x40).w;
    if (up.NormaliseLength() == 0.0f)
        up.y = 1.0f;
    Mvp_Cross(right, up, at);
    if (right.NormaliseLength() == 0.0f)
        right.x = 1.0f;
    Mvp_Cross(up, at, right);
    if (up.NormaliseLength() == 0.0f)
        up.y = 1.0f;
}

#if 0   // superseded by the definitions above the #ifdef (p422_traffic)
// ---- 0x1A7210 CTrafficDriver::Setup (MVP draft; NONMATCHING, not a harness target; this=ECX, ret 8) ----
bool CTrafficDriver::Setup(int type, int a2)
{
    CTrafficDriver *d = this;
    char *body = (char *)m_body;
    DF(float, 0x11C) = -1.0f;
    for (int k = 0; k < 2; k++) {
        CTrafficAxle *ax = (CTrafficAxle *)((char *)d + k * 0x30);
        ax->m_pos.x = ax->m_pos.y = ax->m_pos.z = ax->m_pos.w = 0.0f;
        ax->m_dir.x = 0.0f; ax->m_dir.y = 1.0f; ax->m_dir.z = 0.0f;
        ax->m_quad[0] = ax->m_quad[1] = ax->m_quad[2] = ax->m_quad[3] = 0xFFFF;
        ax->m_points = 0;
        ax->m_point = -1;
        ax->m_path = 0xFF;
        ax->m_driver = 0xFF;
    }
    DF(int, 0x114) = 0;
    DF(int, 0x118) = 0;
    DF(int, 0x10C) = 0;
    DF(int, 0x110) = 0;
    DF(float, 0x14C) = 0.0f;
    DF(float, 0x150) = 0.0f;
    if (body) {
        float r = *(float *)(body + 0x18);
        DF(float, 0x120) = r < 0.1f ? 0.1f : r;
        if (body[0x16BA]) DF(float, 0x150) = *(float *)(*(char **)(body + 0x169C) + 8);
        if (body[0x16BB]) DF(float, 0x14C) = *(float *)(*(char **)(body + 0x16A0) + 8);
        if (body[0x16BC]) DF(float, 0x138) = *(float *)(*(char **)(body + 0x16A4) + 8) * -1.0f;
        if (body[0x16BD]) DF(float, 0x134) = *(float *)(*(char **)(body + 0x16A8) + 8);
    }
    if (DF(float, 0x14C) == 0.0f && DF(float, 0x150) == 0.0f)
        DF(float, 0x14C) = -0.5f;
    DF(unsigned char, 0x172) = 0;
    DF(unsigned char, 0x170) = 0xFF;
    DF(float, 0x130) = 0.0f;
    DF(float, 0xB4) = 0.0f;
    DF(float, 0xB8) = 1.0f;
    DF(float, 0xBC) = 0.0f;
    DF(float, 0xC0) = 1.0f;
    if (body) {
        DF(float, 0x158) = 0.2f / *(float *)(body + 0xE80);
        DF(float, 0x154) = 0.2f / *(float *)(body + 0xE88);
    } else {
        DF(float, 0x158) = 0.2f;
        DF(float, 0x154) = 0.2f;
    }
    DF(signed char, 0x173) = (signed char)type;
    DF(float, 0x15C) = g_trafficTypeLean[(signed char)type];
    DF(float, 0x164) = 0.0f;
    DF(float, 0x124) = 1.0f;
    for (int i = 0; i < TRAFFIC_MAX_RACERS; i++)
        DF(float, 0xF0 + i * 4) = 0.0f;
    signed char t = DF(signed char, 0x173);
    DF(unsigned char, 0x174) = (t > 5 && t < 11) ? 5 : 1;
    static const unsigned kLight[9] = {0x3EA00000, 0x3E7DC609, 0xBDBEBF44, 0x3E19999A, 0x3E166666,
                                       0xBDAE786F, 0xBDA0D5CE, 0xBDF33333, 0x3D866666};
    for (int i = 0; i < 9; i++)
        DF(unsigned, 0xCC + i * 4) = kLight[i];
    DF(int, 0x168) = g_trafficModelTab[DF(unsigned char, 0x176) * 0x2C];
    if (a2 & 1) {
        if (g_trafficScriptLock)
            return false;
        DF(unsigned char, 0x174) |= 8;
        g_trafficScriptDriver = this;
    }
    return true;
}

// 0x1A7600 (driver in ESI): places the driver on its lane car's frame and attaches both axles.
static void Mvp_TrafficPlace_1A7600(CTrafficDriver *d)
{
    DF(float, 0xB4) = 0.0f; DF(float, 0xBC) = 0.0f; DF(float, 0x130) = 0.0f;
    DF(float, 0xB8) = 1.0f; DF(float, 0xC0) = 1.0f;
    CTrafficFrame *fr = &g_trafficFrames[DF(CTrafficRoute *, 0x114)->m_49];
    *(CMatrix *)((char *)d + 0x70) = fr->m;
    CVec4 &at = DV(0x90), &pos = DV(0xA0);
    Mvp_Madd(pos, pos, DV(0x80), DF(float, 0x120));
    DV(0x60) = pos;
    DV(0x00).x = DV(0x60).x - at.x * 1.5f;
    DV(0x00).y = DV(0x60).y - at.y * 1.5f;
    DV(0x00).z = DV(0x60).z - at.z * 1.5f;
    Mvp_Madd(pos, DV(0x00), at, -DF(float, 0x150));
    DV(0x30).x = pos.x + at.x * DF(float, 0x14C);
    DV(0x30).y = pos.y + at.y * DF(float, 0x14C);
    DV(0x30).z = pos.z + at.z * DF(float, 0x14C);
    ((CTrafficAxle *)((char *)d + 0x00))->Attach(d);
    ((CTrafficAxle *)((char *)d + 0x30))->Attach(d);
    Mvp_Sub(at, DV(0x00), DV(0x30));
    if (!((at.x != 0.0f || at.y != 0.0f || at.z != 0.0f) && at.NormaliseLength() != 0.0f))
        at = *(CVec4 *)((char *)fr + 0x20);
    Mvp_Madd(pos, DV(0x00), at, -DF(float, 0x150));
    Mvp_Basis(d);
    // 0x1A8220 (trailer follow, when +0x110) is not drafted.
}
#endif

// 0x1A7910 (driver in EDI): one driving step along the lane frame.
static void Mvp_TrafficDrive_1A7910(CTrafficDriver *d)
{
    CVec4 old = DV(0x00);
    CTrafficRoute *route = DF(CTrafficRoute *, 0x114);
    CTrafficFrame *fr = &g_trafficFrames[route->m_49];
    const CVec4 &fRight = *(CVec4 *)((char *)fr + 0x00);
    const CVec4 &fUp = *(CVec4 *)((char *)fr + 0x10);
    const CVec4 &fAt = *(CVec4 *)((char *)fr + 0x20);
    Mvp_Madd(DV(0x60), fr->m_40, DV(0x80), DF(float, 0x120));
    CVec4 delta;
    Mvp_Sub(delta, DV(0x60), old);
    float dist = sqrtf(Mvp_Len3(delta));
    float side = route->m_lateral * (delta.x * fRight.x + delta.y * fRight.y + delta.z * fRight.z);
    float f = delta.x * fAt.x + delta.y * fAt.y + delta.z * fAt.z;
    float g;
    if (0.0f > f) {
        float nf = 0.0f - f;
        delta.x = fAt.x * nf; delta.y = fAt.y * nf; delta.z = fAt.z * nf; delta.w = fAt.w * nf;
        g = (f - 1.0f) * 0.1f + f * 2.0f;
    } else {
        g = (f - 1.0f) * 0.1f;
    }
    float dt = g_frameTime;
    float step = (DF(float, 0xC4) + g) * dt;
    if (step > dist) step = dist;
    if (0.0f > step) step = 0.0f;
    float k = side > 0.0f ? 2.0f : 1.0f / (DF(float, 0x124) * 2.0f);
    if (dt * 225.0f > DF(float, 0xC4) * step)
        k = k * dt * 2250.0f;
    else
        k = DF(float, 0xC4) * k * step * 10.0f;
    Mvp_Madd(delta, delta, fAt, k);
    if (Mvp_Len3(delta) < 2.3283064e-10f || delta.NormaliseLength() == 0.0f)
        delta.z = 1.0f;
    CVec4 &at = DV(0x90);
    float cx = delta.y * at.z - delta.z * at.y;
    float cy = delta.z * at.x - delta.x * at.z;
    float cz = delta.x * at.y - delta.y * at.x;
    float len = sqrtf(cx * cx + cy * cy + cz * cz);
    float s = cy > 0.0f ? len : 0.0f - len;
    float prev = DF(float, 0x130), diff = s - prev;
    if (prev <= 0.0f) {
        if (diff > 0.03f) s = prev + 0.03f;
        if (diff < -0.01f) s = prev - 0.01f;
    } else {
        if (diff > 0.01f) s = prev + 0.01f;
        if (diff < -0.03f) s = prev - 0.03f;
    }
    DF(float, 0x130) = s;
    float c = sqrtf(1.0f - s * s);
    DV(0x00).x = old.x + (at.x * c - s * at.z) * step;
    DV(0x00).y = old.y + delta.y * step;
    DV(0x00).z = old.z + (at.x * s + c * at.z) * step;
    DV(0x30).x = DV(0xA0).x + at.x * DF(float, 0x14C);
    DV(0x30).y = DV(0xA0).y + at.y * DF(float, 0x14C);
    DV(0x30).z = DV(0xA0).z + at.z * DF(float, 0x14C);
    signed char type = DF(signed char, 0x173);
    if (type == 8 || type == 9) {
        ((CTrafficAxle *)((char *)d + 0x00))->Follow(&DV(0x60));
        CVec4 tmp = DV(0x00);
        ((CTrafficAxle *)((char *)d + 0x30))->Follow(&tmp);
    }
    Mvp_AxleAt(d);
    if (!((CTrafficAxle *)((char *)d + 0x00))->Advance())
        DV(0x10) = fUp;
    if (!((CTrafficAxle *)((char *)d + 0x30))->Advance())
        DV(0x40) = DV(0x10);
    Mvp_AxleAt(d);
    CVec4 oldRight = DV(0x70);
    Mvp_Basis(d);
    char *body = (char *)DF(void *, 0xB0);
    if (body[0xD] > 0) {
        float a = step / DF(float, 0x120) + DF(float, 0x128);
        if (a > 628.31854f) a -= 628.31854f;
        else if (a < -628.31854f) a += 628.31854f;
        DF(float, 0x128) = a;
    }
    if (!(DF(unsigned char, 0x174) & 4)) {
        float lim = DF(float, 0x15C);
        float p = *(float *)((char *)route + 0x18) * DF(float, 0x158) * -0.05f + DF(float, 0xBC) * 0.95f;
        if (p <= 0.0f - lim) p = 0.0f - lim;
        if (lim <= p) p = lim;
        DF(float, 0xBC) = p;
        DF(float, 0xC0) = sqrtf(1.0f - p * p);
        float sp = DF(float, 0xC4);
        float r = DF(float, 0x154) * (at.x * oldRight.x + at.y * oldRight.y + at.z * oldRight.z) * sp * sp * 0.1f
                  + DF(float, 0xB4) * 0.9f;
        if (r <= 0.0f - lim) r = 0.0f - lim;
        if (lim <= r) r = lim;
        DF(float, 0xB4) = r;
        DF(float, 0xB8) = sqrtf(1.0f - r * r);
    }
}

// ---- 0x1A6B40 driver update (MVP draft; NONMATCHING, not a harness target; driver in EAX, ret 8) ----
void Mvp_TrafficDriverUpdate_1A6B40(void *p, CTrafficRacer *racers, int count)
{
    CTrafficDriver *d = (CTrafficDriver *)p;
    char *tw = (char *)&g_trafficWorld;
    bool nearAny = false;
    unsigned char idx = DF(unsigned char, 0x177);
    DF(unsigned char, 0xC8) = 0xD;
    for (int i = 0; i < count; i++) {
        const char *r = (const char *)&racers[i];
        if (!r[0x68])
            continue;
        float dx = DV(0xA0).x - *(const float *)(r + 0x50);
        float dz = DV(0xA0).z - *(const float *)(r + 0x58);
        float d2 = dx * dx + 0.0f + dz * dz;
        unsigned char fl = DF(unsigned char, 0x174);
        if ((d2 >= 75625.0f && !(fl & 4)) || (fl & 2)) {
            DF(unsigned char, 0x17B) &= ~(1 << i);
        } else {
            nearAny = true;
            if (d2 < 62500.0f || (fl & 4))
                DF(unsigned char, 0x17B) |= (unsigned char)(1 << i);
            else
                DF(unsigned char, 0x17B) &= ~(1 << i);
            unsigned char &n = *(unsigned char *)(tw + 0x36350 + i);
            *(unsigned char *)(tw + 0x35C24 + i * 0xFE + n) = idx;
            n++;
        }
    }
    for (int i = 0; i < count; i++) {
        const char *r = (const char *)&racers[i];
        float dx = DV(0xA0).x - *(const float *)(r + 0x30);
        float dz = DV(0xA0).z - *(const float *)(r + 0x38);
        float dist = sqrtf(dx * dx + 0.0f + dz * dz);
        g_trafficRacerDist[i][idx] = dist;
        unsigned char fl = DF(unsigned char, 0x174);
        if (nearAny && (dist < 100.0f || (fl & 4)) && !(fl & 2)) {
            if (dist < 16.0f && g_numNearTraffic[i] < 8)
                g_nearTraffic[i][g_numNearTraffic[i]++] = idx;
            unsigned char &n = *(unsigned char *)(tw + 0x36356 + i);
            if (n < 0x19) {
                *(unsigned char *)(tw + 0x36218 + i * 0x19 + n) = idx;
                n++;
            }
        }
    }
    CTrafficRoute *route = DF(CTrafficRoute *, 0x114);
    if (!route)
        return;
    if (!route->m_state) {
        DF(unsigned char, 0x17A) |= 1;
        d->Remove();   // ReleaseRoute + trailer + ReleaseCar(this, true) + m_174 = 0, inlined in the original
        return;
    }
    CTrafficPath *path = route->m_path == 0xFF ? 0 : &g_trafficPaths[route->m_path];
    if (path->curve.m_table->count - 1 <= (int)route->m_30 && !DF(void *, 0x118)) {
        d->Remove();
        return;
    }
    DF(float, 0xC4) = route->m_speed;
    d->UpdateLink();
    if (!nearAny) {
        DF(unsigned char, 0x17A) |= 1;
        *(CMatrix *)((char *)d + 0x70) = g_trafficFrames[DF(CTrafficRoute *, 0x114)->m_49].m;
        Mvp_Madd(DV(0xA0), DV(0xA0), DV(0x80), DF(float, 0x120));
        return;
    }
    if (DF(unsigned char, 0x17A) & 1) {
        DF(unsigned char, 0x17A) &= 0xFE;
        d->InitalisePosition();
    }
    if (!(DF(unsigned char, 0x174) & 4) && !g_trafficFrozen)
        d->ReactToRacers(racers, count);
    Mvp_TrafficDrive_1A7910(d);
    route = DF(CTrafficRoute *, 0x114);
    float r18 = *(float *)((char *)route + 0x18);
    if (r18 <= 0.0f) {
        if (DF(float, 0xC4) < 0.5f)
            DF(float, 0x148) = 0.0f;
        float thr = route->m_state != 1 ? -0.03f : -0.06f;
        if (r18 < thr)
            DF(float, 0x148) = 0.0f;
    }
    if (0.0f <= DF(float, 0x148)) {
        float t = DF(float, 0x148) + g_frameTime;
        DF(float, 0x148) = t;
        if (0.5f <= t)
            DF(float, 0x148) = -1.0f;
        else
            DF(unsigned char, 0xC8) |= 0x10;
    }
    float bt = DF(float, 0x140);
    if (0.0f <= bt) {
        DF(float, 0x140) = bt + g_frameTime;
        if (0.5f <= (bt - (float)(int)(bt * 1.6666666f) * 0.6f) * 1.6666666f) {
            if (!route->m_48) {
                CTrafficDriver *who = DF(CTrafficDriver *, 0x110) ? DF(CTrafficDriver *, 0x110) : d;
                if (*((unsigned char *)who + 0x5E) == route->m_path) {
                    DF(unsigned char, 0x175) = 0;
                    DF(float, 0x140) = -1.0f;
                }
            }
        } else {
            if (DF(unsigned char, 0x175) & 1) DF(unsigned char, 0xC8) |= 0x20;
            if (DF(unsigned char, 0x175) & 4) DF(unsigned char, 0xC8) |= 0x40;
        }
    }
    if (DF(unsigned char, 0x172) != 2)
        return;
    if (DF(float, 0x144) >= 3.0f) {
        DF(unsigned char, 0x172) = 1;
        DF(float, 0x144) = -1.0f;
        return;
    }
    float ht = DF(float, 0x144) + g_frameTime;
    DF(float, 0x144) = ht;
    if (DF(float, 0xF0 + DF(signed char, 0x170) * 4) <= 0.0f)
        return;
    if (ht > g_trafficHornTimes[DF(unsigned char, 0x178) * 5 + DF(unsigned char, 0x179)])
        DF(unsigned char, 0x179)++;
    if (DF(unsigned char, 0x179) & 1)
        return;
    DF(unsigned char, 0xC8) |= 2;
}

// ---- 0x1A4710 traffic render (MVP draft; NONMATCHING, not a harness target; stdcall(traffic, view)) ----
// Kept: the per-racer traffic list (+0x35C24 / +0x36350), the distance LOD (0x4D61E4/E8 x camera +0x90), the
// sphere-in-frustum test, the sort by distance, SampleLight per car, and DrawModelAtLod per car with the
// shared block at traffic+0x363C0 (wheel count/radius/rest matrices, livery). Omitted: the stream-block
// visibility table (0x73980C..), the "camera inside the box" flag (+0x17A bit 1), wheel spin/steer rotations
// (rest matrices instead), the rival list (0x731E90), the car lights (0x187C70), the traffic-light glows.
#include "world/worldstream.h"
#include "world/trafficnode.h"
#include "cg1/math_001.h"
#include <stdlib.h>
#include <string.h>
class CViewCamera;
struct CModelBlurState;
struct SModelBlurLights;
extern CViewCamera *g_currentView;                       // 0x004D6520
extern CWorldStream g_worldStreams[];                   // 0x007397C8 (0x1CC each, by view)
extern char g_racePlayerRacer73BB8C[];                  // 0x0073BB8C (0x27E0 per view: the view's racer)
extern CModelBlurState g_modelBlurState;                // 0x004D6C90
extern unsigned char g_trafficDrawOn;                   // 0x004D61CD
extern float g_trafficLodFar;                           // 0x004D61E4
extern float g_trafficLodNear;                          // 0x004D61E8
extern float g_trafficDrawDist2;                        // 0x0060E944
extern char g_viewFrustum[];                            // 0x004D67F0 (g_graphicsManager+0x680)
void SetupModelBlur(SModelBlurLights *s);
void ResetBlurDeviceState();
void __stdcall DrawModelAtLod(int lod, CModelBlurState *state, CMatrix *placement, void *block);

struct SMvpTrafficDraw { CTrafficDriver *d; float dist2; signed char lod; unsigned char model; char pad[2]; };
static int Mvp_ByDist(const void *a, const void *b)
{
    float x = ((const SMvpTrafficDraw *)a)->dist2, y = ((const SMvpTrafficDraw *)b)->dist2;
    return x < y ? -1 : x > y ? 1 : 0;
}

void __stdcall Mvp_RenderTraffic_1A4710(void *traffic, int view)
{
    char *tw = (char *)traffic;
    char *cam = *(char **)((char *)g_currentView + 0x68);
    CVec4 eye = *(CVec4 *)(cam + 0x30);
    if (!*(int *)tw || !g_trafficDrawOn)
        return;
    float camScale = *(float *)((char *)g_currentView + 0x90);
    float near2 = g_trafficLodNear * camScale; near2 *= near2;
    float far2 = g_trafficLodFar * camScale; far2 *= far2;
    int racer = g_racePlayerRacer73BB8C[view * 0x27E0];
    static CDriverBatch batch;
    batch.count = 0;
    g_worldStreams[view].ForEachB((CWorldStream::BlockFn)AddDriverToBatch, &batch);
    SMvpTrafficDraw list[64], vip[16];
    int n = 0, nv = 0;
    int cnt = *(unsigned char *)(tw + 0x36350 + racer);
    for (int k = 0; k < cnt; k++) {
        CTrafficDriver *d = (CTrafficDriver *)(tw + 0x127D0
                                               + *(unsigned char *)(tw + 0x35C24 + racer * 0xFE + k) * 0x180);
        unsigned char fl = DF(unsigned char, 0x174);
        if (!(fl & 1))
            continue;
        float dx = DV(0xA0).x - eye.x, dy = DV(0xA0).y - eye.y, dz = DV(0xA0).z - eye.z;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (!(d2 <= g_trafficDrawDist2 || (fl & 4)))
            continue;
        signed char lod = d2 <= near2 ? (d2 <= far2 ? 2 : 1) : 0;
        DF(signed char, 0xCA) = (signed char)FindDriverInBatch(&DV(0xA0).x, &batch);
        CVec4 sphere = DV(0xA0);
        sphere.w = *(float *)((char *)DF(void *, 0xB0) + 0x14);
        int vis = SphereInFrustum(&sphere, (const CFrustumPlanes *)g_viewFrustum);
        DF(unsigned char, 0xCB) = (unsigned char)vis;
        if (!vis)
            continue;
        SMvpTrafficDraw e = {d, d2, lod, DF(unsigned char, 0x176)};
        if (!(fl & 4)) {
            if (n < 64) list[n++] = e;
        } else if (nv < 16) {
            vip[nv++] = e;
        }
        DF(unsigned char, 0x17A) &= 0xFD;
    }
    qsort(vip, nv, sizeof(SMvpTrafficDraw), Mvp_ByDist);
    qsort(list, n, sizeof(SMvpTrafficDraw), Mvp_ByDist);
    if (nv > 8) nv = 8;
    if (n > 32 - nv) n = 32 - nv;
    for (int i = 0; i < nv; i++)
        list[n++] = vip[i];
    for (int i = 0; i < n; i++) {
        CTrafficDriver *d = list[i].d;
        g_worldStreams[view].SampleLight(DF(signed char, 0xCA), &DV(0xA0), (SLight *)((char *)d + 0xCC),
                                         *(float *)((char *)DF(void *, 0xB0) + 0x14));
    }
    SetupModelBlur((SModelBlurLights *)&g_modelBlurState);
    char *block = tw + 0x363C0;
    for (int i = n - 1; i >= 0; i--) {
        CTrafficDriver *d = list[i].d;
        memset(block, 0, 0x410 * 4);
        char *model = *(char **)(tw + 0x343F0 + DF(unsigned char, 0x176) * 4);
        float inv = 1.0f / *(float *)(model + 0x18);
        for (int j = 0; j < model[0xD]; j++)
            *(float *)(tw + 0x36890 + j * 4) = *(float *)(model + 0x18);
        for (int j = 0; j < model[0xC]; j++)
            memcpy(tw + 0x36540 + j * 0x40, model + 0xD00 + j * 0x40, 0x40);
        for (int j = 0; j < model[0xD]; j++) {
            *(int *)(tw + 0x368A8 + j * 4) = (int)(DF(float, 0xC4) * inv);
            memcpy(block + j * 0x40, model + 0xB80 + j * 0x40, 0x40);
        }
        tw[0x373E3] = 0;
        *(char **)(tw + 0x373E4) = model[0x16C8] > 0
            ? *(char **)(model + 0x16C0) + DF(unsigned char, 0x171) * 0xC : 0;
        DrawModelAtLod(list[i].lod, &g_modelBlurState, (CMatrix *)((char *)d + 0x70), block);
    }
    ResetBlurDeviceState();
}

// ---- 0x1A6070 RunLink (MVP draft; NONMATCHING, not a harness target): link=EBX, node=EDI, pos=EAX, point=EDX,
// stack (side, racers, count, mode), ret 0x10. Spawns the traffic of one node link over the point span
// [min(pos, point), max(pos, point)]: the number of cars is span / (speed mph * 0.44704) / 60 * the sum of the
// link's six rates; each one is placed at a (randomly spaced, +-30% jittered) parameter, checked with CanUse,
// typed with PickSlot / PickSpawnEntry and spawned with SpawnOnLink; a car within 160 m of a racer is removed.
void __stdcall RunLink(int link, CRoadNode *node, int pos, int point, int side, int racers, int count, int mode)
{
    int key2 = 0, key3 = 0;
    unsigned char weight2 = 0;
    int index = node->m_links->path[link];
    CTrafficPath *path = index == 0xFF ? 0 : &g_trafficPaths[index];
    if (node->m_links->m_pad0C & 2)
        return;
    int lo = point, hi = pos;
    if (pos < point) {
        lo = pos;
        hi = point;
    }
    const CDistanceEntry *e = path->curve.m_table->entries;
    float span;
    if (!mode) {
        span = e[hi].distance - e[lo].distance;
    } else {
        unsigned char c = g_laneCars[path->laneBase + lo];
        int end;
        if (c == 0xFF) {
            c = path->firstCar;
            end = path->curve.m_table->count - 1;
        } else {
            end = (int)*(float *)((char *)&g_trafficCars[c] + 0x30);
            c = *((unsigned char *)&g_trafficCars[c] + 0x45);
        }
        int start = c == 0xFF ? 0 : (int)*(float *)((char *)&g_trafficCars[c] + 0x30);
        if (end < hi)
            span = e[hi].distance - e[lo].distance;
        else if (end - hi >= lo - start)
            span = e[hi].distance - e[start].distance;
        else
            span = e[end].distance - e[lo].distance;
    }
    float sum = 0.0f;
    for (int k = 0; k < 6; k++)
        sum += node->m_times[link][k];
    if (!(sum > 0.0f))
        return;
    float speed = *(float *)node->m_00[link] * 0.44704f;
    if (!(speed > 0.0f))
        return;
    float n = span / speed * 0.016666668f * sum;
    if (!(n >= 0.5f))
        return;
    float spacing = span / n;
    int total = (int)(n + 0.5f);
    float flo = (float)lo, fhi = (float)hi;
    for (int i = 0; i < total; i++) {
        float r = spacing;
        if (!g_trafficFrozen && !g_trafficNoBlink)
            r = g_trafficRandom.Float() * spacing;
        float p = path->curve.ParamAt((float)i * r) + flo;
        p = (g_trafficRandom.Float() - 0.5f) * 2.0f * p * 0.3f + p;
        if (flo > p) p = flo;
        if (p > fhi) p = fhi;
        if (!node->CanUse(link, side, (int)p))
            continue;
        int slot = node->PickSlot(link, sum);
        int key0, key1;
        unsigned char weight;
        CSpawnEntry *se = PickSpawnEntry(slot);
        key0 = se->keyA;
        key1 = se->keyB;
        weight = ((CSpawnWeights *)se)->Pick();
        int mask = 0;
        if (slot == 4) {
            CSpawnEntry *s2 = PickSpawnEntry(11);
            key2 = s2->keyA;
            key3 = s2->keyB;
            weight2 = ((CSpawnWeights *)s2)->Pick();
            mask = 11;
        }
        CTrafficDriver *d = g_trafficWorld.SpawnOnLink(slot, key0, key1, mask, key2, key3, path, p,
                                                       *(float *)node->m_00[link], node->m_times[link][slot],
                                                       weight, weight2, 0);
        if (!d)
            return;
        char *route = (char *)d->m_route;
        CDistanceTable *t;
        if (node->m_tables[link]->count < 1) {
            route[0x47] = (char)0xFF;
            t = 0;
        } else {
            route[0x47] = node->m_cursor[link];
            node->m_cursor[link]++;
            node->m_cursor[link] = node->m_cursor[link] % node->m_tables[link]->count;
            if (!node->m_tables[link])
                route[0x47] = (char)0xFF;
            t = node->m_tables[link];
        }
        *(CDistanceTable **)(route + 0x38) = t;
        *(float *)route = *(float *)node->m_00[link];
        if (*(float *)(route + 0x38) == 0.0f && !g_trafficFrozen && !g_trafficNoBlink) {
            float f = g_trafficRandom.Float();
            *(float *)route = ((f - 0.5f) + (f - 0.5f)) * *(float *)route * 0.15f + *(float *)route;
        }
        for (int k = 0; k < count; k++) {
            const float *rp = *(const float **)(racers + k * 0x10);
            float dx = rp[0] - DV(0xA0).x, dz = rp[2] - DV(0xA0).z;
            if (sqrtf(dx * dx + 0.0f + dz * dz) < 160.0f) {
                d->Remove();
                break;
            }
        }
    }
}
#undef DF
#undef DV
#endif
