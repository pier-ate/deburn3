// Traffic-TU car helpers (config/tu_split.csv tu 380, 0x120800-0x121BC0). Placeholder names.
#include <string.h>
#include "core/conv.h"
#include "traffic/carview.h"
#include "vehicle/vehiclesim.h"
#include "traffic/c_vt_003b1188.h"


// 0x1270D0 (this=ESI, a=EAX, dir and dist on the stack, ret 8; physics_001.cpp)
// 0x115130 (surfaces.cpp, stdcall)

// FUNCTION: 0x00120800 (NONMATCHING the 12-byte second local sits at esp+0xc instead of esp+0x28 (frame slot order); tried: CVec3 locals, CVec4 down + temp CVec3, declaration orders, dead CVec4)
void CCarView::Func_120800(int arg)
{
    CVec4 down;
    down.x = 0.0f;
    down.y = -1.0f;
    down.z = 0.0f;
    Func_1270D0(CVec3(0.5f, 1.0f, 0.5f), (const CVec3 *)&down, 100000.0f);
    Func_1253C0(0);
    CarMgrCall(&g_carMgr, this, 0, arg);
}

#if defined(B3_MVP)
struct CVehicle;
void __fastcall Mvp_CrashParts_123000(CVehicle *car, int, float dt);       // 0x00123000 (playercarrumble.cpp; car=ECX, ret 4)

// FUNCTION: 0x00120f30 Mvp_PoolCarUpdate_120F30 (NONMATCHING MVP draft from the disassembly (mvploop63); slot 0 of
// C_vt_003B11EC, this=ECX, dt on the stack, ret 4: __fastcall with an unused EDX gives the same frame)
// The per-frame update of a crashed traffic car (a pool car set up by InitCrashRecord 0x120BA0): keeps the
// "in a section" state +0x242C in step with the section byte +0x216 (leaving: reset 0x104840; entering: forces
// cleared 0x1213C0), sets the settled flag +0x20E for itself and its tow partner (+0x2424), then runs the wreck
// step 0x123000. Not drafted: the tow link block (+0x2428 == 1, 0x121051-0x121383: spring between the car and
// its trailer, ReleaseTowed 0x121400), so a towed trailer separates freely in the MVP link.
void __fastcall Mvp_PoolCarUpdate_120F30(CCarView *self, int, float dt)
{
    char *car = (char *)self;
    if (!car[0x210])
        return;
    if (car[0x242C]) {
        if ((signed char)car[0x216] == -1) {
            car[0x242C] = 0;
            car[0x1353] |= 3;
            Func_104840(0, (CPlayerCar *)car);
        }
    } else if ((signed char)car[0x216] != -1) {
        car[0x242C] = 1;
        ResetForces(self);
    }
    if (!car[0x242C]) {
        car[0x1353] |= 3;
        Func_104840(0, (CPlayerCar *)car);
        if (!car[0x242C])
            return;
    }
    char *partner = *(char **)(car + 0x2424);
    if (partner) {
        if ((signed char)car[0x216] != -1 && (signed char)partner[0x216] != -1) {
            car[0x20E] = 0;
            partner[0x20E] = 0;
        } else {
            car[0x20E] = 1;
            partner[0x20E] = 1;
        }
        if (!car[0x20E] || !(*(char **)(car + 0x2424))[0x20E]) {
            car[0x20E] = 0;
            (*(char **)(car + 0x2424))[0x20E] = 0;
        }
    } else {
        car[0x20E] = (signed char)car[0x216] == -1;
    }
    Mvp_CrashParts_123000((CVehicle *)car, 0, dt);
}
#endif

// FUNCTION: 0x001213a0 ?V01@C_vt_003B11EC@@UAEXXZ
void C_vt_003B11EC::V01()
{
    V03();
}

// FUNCTION: 0x001213b0 ?V03@C_vt_003B11EC@@UAEXXZ
void C_vt_003B11EC::V03()
{
    if (m_armed)
        ((C_vt_003B1188 *)this)->Reset();
}

// FUNCTION: 0x001213c0
void ResetForces(CCarView *car)
{
    bool was = car->m_242C != 0;
    car->m_force[0].v = _mm_setzero_ps();
    car->m_force[1].v = _mm_setzero_ps();
    car->m_force[2].v = _mm_setzero_ps();
    car->m_force[3].v = _mm_setzero_ps();
    car->m_force[4].v = _mm_setzero_ps();
    if (!was) {
        car->m_1353 |= 3;
        Func_104840(0, (CPlayerCar *)car);
    }
}

// FUNCTION: 0x00121400
void CCarView::ReleaseTowed()
{
    m_2428 = 0;
    if (m_towed) {
        float f = m_towed->m_speed * 0.25f;
        if (f > m_speed) {
            CVec4 v = m_vel;
            v *= f;
            ((CVehicle *)this)->SetVelocity(v);
        }
        m_towed->m_towed = 0;
        m_towed = 0;
    }
}

// FUNCTION: 0x00121b50 NONMATCHING
// Convention here: this=ECX, x=XMM2, y on stack, ret 4. Ours: this=EDX (loop pointer takes ECX), y loaded to a register before the divss instead of used as a memory operand.
// Game body: count read first (cmp edx,eax before push esi), count RELOADED in each loop iteration (esi), pointer walks in EDX, loop entered by jmp.
// tried: stack y via CONV_STACK/volatile, a,b dummy float params to put x in XMM2 (works), y reused as the loop variable, while vs do-while, for(;i<m_count;) with indexed m_ratio (this->EAX, worse)
void CGearbox::Select(float a, float b, float x, volatile float y)
{
    float limit = m_limit * 0.10471976f;
    float k = x / y;
    int i = 1;
    float v;
    if (m_count > 1) {
        const float *p = &m_ratio[0];
        do {
            v = *p * m_final * k;
            if (!(limit < v))
                break;
            i++;
            p++;
        } while (i < m_count);
    } else {
        v = y;
    }
    m_result = v;
}

#ifdef B3_MVP
// MVP only (mvploop16): SelectGear is Select 0x121B50 under a second name whose callers also use the gear
// index it stopped at (EAX). Same body, returning i. MERGE ITEM: one declaration returning int.
int CGearbox::SelectGear(float a, float b, float x, volatile float y)
{
    float limit = m_limit * 0.10471976f;
    float k = x / y;
    int i = 1;
    float v;
    if (m_count > 1) {
        const float *p = &m_ratio[0];
        do {
            v = *p * m_final * k;
            if (!(limit < v))
                break;
            i++;
            p++;
        } while (i < m_count);
    } else {
        v = y;
    }
    m_result = v;
    return i;
}
#endif

// FUNCTION: 0x00120ec0
void CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst)
{
    CCarSnapshot &r = *dst;
    const CCarSnapshot *p = src;
    r.m_vec[0] = p->m_vec[0];
    r.m_vec[1] = p->m_vec[1];
    r.m_vec[2] = p->m_vec[2];
    r.m_vec[3] = p->m_vec[3];
    for (int i = 0; i < 6; i++)
        r.m_40[i] = p->m_40[i];
    r.m_58 = p->m_58;
    r.m_59 = p->m_59;
    r.m_5A = p->m_5A;
    r.m_5B = p->m_5B;
    memcpy(r.m_5C, p->m_5C, sizeof(r.m_5C));
}

// FUNCTION: 0x001214a0 (NONMATCHING the second reset block's integer stores are grouped together by the scheduler (5C,60,74..80 then 54,58,40,6C,68) where the original keeps source order, and m_38 is not loaded first; tried: loop form, ClearState helper, volatile m_38, two orders of the second block)
bool CGearbox::Init(CCarView *owner)
{
    ClearState();
    m_count = 0;
    while (m_ratio[m_count] > 0.0f && m_count < 6)
        m_count++;
    ClearState();
    m_8C = 0.0f;
    m_88 = 0.0f;
    m_90 = owner;
    return true;
}

// FUNCTION: 0x00120880
void DampRowVelocity1(CCarView *a, CCarView *b)
{
    float d = a->m_matrix->row[1].Dot(a->m_E0);
    CVec4 t = a->m_matrix->row[1] * d;
    t = t * 2.0f;
    a->m_E0 -= t;
    float e = b->m_matrix->row[1].Dot(b->m_E0);
    CVec4 u = b->m_matrix->row[1] * e;
    u = u * 2.0f;
    b->m_E0 -= u;
}

// FUNCTION: 0x00120990
void DampRowVelocity2(CCarView *a, CCarView *b)
{
    float d = a->m_matrix->row[2].Dot(a->m_E0);
    CVec4 t = a->m_matrix->row[2] * d;
    t = t * 1.5f;
    a->m_E0 -= t;
    float e = b->m_matrix->row[2].Dot(b->m_E0);
    CVec4 u = b->m_matrix->row[2] * e;
    u = u * 1.5f;
    b->m_E0 -= u;
}

// FUNCTION: 0x00120aa0
void FixSideVelocity(CCarView *a, CCarView *b)
{
    float d = a->m_matrix->row[0].Dot(a->m_E0);
    CVec4 t = a->m_matrix->row[0] * d;
    t = t * 1.5f;
    a->m_E0 -= t;
    float e = b->m_matrix->row[0].Dot(b->m_E0);
    CVec4 u = b->m_matrix->row[0] * e;
    u = u * 1.5f;
    b->m_E0 -= u;
}
