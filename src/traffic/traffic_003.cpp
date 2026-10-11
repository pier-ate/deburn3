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

// FUNCTION: 0x001a8640 ?UpdateTrailerPosition@CTrafficDriver@@QAEXXZ (NONMATCHING)
// Differs: the game keeps the matrix pointer in a stack slot ([esp+0x14], spilled at entry) and derives the
// first `at` pointer from it with `add esi,0x20` (frame slots +4 vs ours); ours keeps the matrix in ESI and
// addresses [esi+0x20]. Prologue, hitch flag, vector maths and racer loop are the game's. Tried: m pointer
// local, old/mid as assignment (movaps) copies, if/else flag chain, separate at pointers for the two stretches.
// Per frame: re-places a towed vehicle (this=EDI) behind the vehicle it follows (m_10c): the hitch point
// is the lead's position plus its at row * m_134; the axles follow it, the frame is rebuilt from them, the
// wheel roll angle advances and the racer distance lists are refreshed (the PS2 build's
// CB3TrafficVehicle::UpdateTrailerPosition). A removed lead (m_17a & 1) just copies the lead's frame.
void CTrafficDriver::UpdateTrailerPosition()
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
    CTrafficDriver *p = (CTrafficDriver *)m_10c;
    CMatrix *m = &m_matrix;
    m_17a = p->m_17a;
    m_blink = p->m_blink;
    m_17b = p->m_17b;
    m_speed = p->m_speed;
    m_c8 = p->m_c8;
    if (!(m_17a & 1)) {
        CVec4 *at = &m->row[2];
        CVec4 old;
        old = ax[1].m_pos;
        CVec4 tgt = Vec4Add(p->m_matrix.row[3], p->m_matrix.row[2] * p->m_134);
        *at = Vec4Sub(tgt, old);
        if (at->NormaliseLength() == 0.0f)
            *at = p->m_matrix.row[2];
        m->row[3] = Vec4Add(tgt, *at * m_138);
        {
            CVec4 t = Vec4Add(m->row[3], *at * m_14c);
            ax[1].m_pos.x = t.x; ax[1].m_pos.y = t.y; ax[1].m_pos.z = t.z;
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
        CVec4 *at2 = &m_matrix.row[2];
        *at2 = Vec4Sub(tgt, ax[1].m_pos);
        if (at2->NormaliseLength() == 0.0f)
            at2->z = 1.0f;
        m_matrix.row[3] = Vec4Add(tgt, *at2 * m_138);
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
            if (m_128 > 628.3185f)
                m_128 -= 628.3185f;
            else if (-628.3185f > m_128)
                m_128 += 628.3185f;
        }
    } else {
        *m = p->m_matrix;
        unsigned char drv = ax[1].m_driver;
        ax[1] = *(CTrafficAxle *)((char *)p + 0x30);
        ax[1].m_driver = drv;
    }
    if (!(m_174 & 2)) {
        int numRacers = g_raceState.numRacers;
        for (int r = 0; r < numRacers; r++) {
            CVec4 d = Vec4Sub(m_matrix.row[3], *(CVec4 *)((char *)g_raceState.racers[r] + 0x40));
            d.y = 0.0f;
            float dist = d.Length();
            CTrafficWorld &w = g_trafficWorld;
            w.m_racerDist[r][m_index] = dist;
            if (dist < 16.0f)
                w.m_362AE[r][w.m_3635C[r]++] = m_index;         // g_nearTraffic / g_numNearTraffic
            if (dist < 100.0f)
                w.m_36218[r][w.m_36356[r]++] = m_index;         // g_aiNearCarIds / g_aiNearCarCount
            w.m_racerFlag[r][w.m_36350[r]++] = m_index;
        }
        if (follow) {
            m->row[2] = -m->row[2];
            m->row[0] = -m->row[0];
        }
    }
}

extern float g_frameTime;                               // 0x0060EA1C
extern const float g_trafficHornTimes[];                // 0x0041A440 (5 per horn cycle)

// The body of CTrafficCar::Reset (src/world/trafficmodels.cpp), expanded inline by Update's removal path.
static __forceinline void ResetRouteFields(CTrafficCar *c)
{
    c->m_flags &= 0xE2;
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

// FUNCTION: 0x001a6b40 ?Update@CTrafficDriver@@QAEXPAUCTrafficRacer@@H@Z (NONMATCHING this arrives in EDI direct (no push/copy) where the game gets it in EAX and copies it (push edi; mov edi,eax), so every later line is offset; block layout (nearAny arm, removal as the else-arm last), loops, timers and the inlined Remove now follow the game; tried: if/else restructure of the route test, local copies for the brake/blink/horn timers, driver loop with a live index in the harness; the callee-saved arrival is not understood)
// Per frame, per traffic vehicle (this=EAX; racers and count on the stack, ret 8): works out which racers are
// close (m_17b bit per racer, the g_trafficWorld near lists), removes a vehicle that ran off the end of its
// lane, then updates its link, places/reacts/drives it and runs the brake, indicator and horn timers.
void CTrafficDriver::Update(CTrafficRacer *racers, int count)
{
    bool nearAny = false;
    m_c8 = 0xD;
    for (int i = 0; i < count; i++) {
        if (!racers[i].active)
            continue;
        CVec4 d = Vec4Sub(m_matrix.row[3], racers[i].m_50);
        d.y = 0.0f;
        float d2 = LengthSq(d);
        if ((d2 < 75625.0f || (m_174 & 4)) && !(m_174 & 2)) {
            nearAny = true;
            if (d2 < 62500.0f || (m_174 & 4))
                m_17b |= (unsigned char)(1 << i);
            else
                m_17b &= (unsigned char)~(1 << i);
            g_trafficWorld.m_racerFlag[i][g_trafficWorld.m_36350[i]++] = m_index;
        } else {
            m_17b &= (unsigned char)~(1 << i);
        }
    }
    for (int i = 0; i < count; i++) {
        CVec4 d = Vec4Sub(m_matrix.row[3], racers[i].pos);
        d.y = 0.0f;
        float dist = d.Length();
        CTrafficWorld &w = g_trafficWorld;
        w.m_racerDist[i][m_index] = dist;
        if (nearAny && (dist < 100.0f || (m_174 & 4)) && !(m_174 & 2)) {
            if (dist < 16.0f && w.m_3635C[i] < 8)
                w.m_362AE[i][w.m_3635C[i]++] = m_index;
            if (w.m_36356[i] < 0x19)
                w.m_36218[i][w.m_36356[i]++] = m_index;
        }
    }
    CTrafficCar *route = (CTrafficCar *)m_route;
    if (!route)
        return;
    if (route->mode) {
        CTrafficPath *path = GetTrafficPath(route->path);
        if ((int)route->pathParam >= path->curve.m_table->count - 1 && !m_link) {
            Remove();
            return;
        }
        m_speed = route->m_2C;
        UpdateLink();
        if (nearAny) {
            if (m_17a & 1) {
                m_17a &= 0xFE;
                InitalisePosition();
            }
            if (!(m_174 & 4) && !g_trafficFrozen)
                ReactToRacers(racers, count);
            Drive();
            route = (CTrafficCar *)m_route;
            if (0.0f >= route->m_18) {
                if (0.5f > m_speed)
                    m_brakeTime = 0.0f;
                if ((route->mode == 1 ? -0.06f : -0.03f) > route->m_18)
                    m_brakeTime = 0.0f;
            }
            float brake = m_brakeTime;
            if (brake >= 0.0f) {
                brake += g_frameTime;
                m_brakeTime = brake;
                if (0.5f > brake)
                    m_c8 |= 0x10;
                else
                    m_brakeTime = -1.0f;
            }
            float blink = m_blinkTime;
            if (blink >= 0.0f) {
                float phase = (blink - (float)(int)(blink * 1.6666666f) * 0.6f) * 1.6666666f;
                m_blinkTime = m_blinkTime + g_frameTime;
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
            if (3.0f > m_hornTime) {
                float t = m_hornTime;
                t += g_frameTime;
                m_hornTime = t;
                if (m_racerAhead[m_hornRacer] > 0.0f) {
                    if (t > g_trafficHornTimes[m_hornCycle * 5 + m_hornStep])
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
        CTrafficCar *r = (CTrafficCar *)m_route;                // CTrafficWorld::FreeRoute, expanded
        ResetRouteFields(r);
        r->behind = g_trafficWorld.m_routeCursor->m_49;
        g_trafficWorld.m_routeCursor = r;
        ClearSlotBit(g_trafficWorld.m_freeRoutes, r->m_49);
        r->m_flags &= ~CARFLAG_FREE;
        m_route = 0;
        if (m_link) {
            m_link = 0;
            m_linkDist = -1.0f;
        }
        if (m_trailer && (g_trafficFrozen || !(m_174 & 2)))
            m_trailer->Remove();
        g_trafficWorld.ReleaseCar(this, true);
        m_174 = 0;
    }
}

#ifdef B3_MVP
// ---------------------------------------------------------------------------------------------
// mvp_loop32: the driving step. MVP draft from the disassembly (0x1A7910); not matched, not a harness
// target. Field access is by byte offset (the CTrafficDriver view in traffic/trafficcar.h has gaps).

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

// The member form of the driving step for the MVP link (real Update calls Drive; this=EDI in the original).
void CTrafficDriver::Drive() { Mvp_TrafficDrive_1A7910(this); }

// 0x1A4710 (the traffic render) now lives in src/world/trafficmodels.cpp as RenderTraffic (mvp_loop87).
#include "world/trafficnode.h"
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include <stdlib.h>
#include <string.h>

// 0x1A6070 RunLink: the MVP draft that lived here is superseded by the real source in
// src/world/trafficmodels.cpp (esc43; harness-visible and linked in the MVP too).
#undef DF
#undef DV
#endif
