// Front-end widget C_vt_003AB4E8, the car-stats showroom view (config/tu_split.csv tu 290,
// 0xBFAE0-0xC1630, .CRT$XCU segment 275: headers H1 H2 H3 H5 H4 H6). (W4D)
//
// Not decompiled yet: 0xBFB50/0xBFBE0 (header inline matrix helpers), 0xBFCB0 (Open), 0xC0080,
// 0xC0230, 0xC07E0, 0xC0960, 0xC1350, 0xC14D0 (Update), 0xC1530 (Release).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "camera/C_vt_003A93BC.h"      // CamLookAt
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "core/valuedb.h"
#include "audio/sfxplayer.h"
#include "cg1/cgsid.h"
#include <stdio.h>

// FUNCTION: 0x000bfae0 ?AtanDeg@@YAMM@Z
HEADER_INLINE(float AtanDeg(float t))

// FUNCTION: 0x000bfb10 ??ZCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-=(const CVec4 &o))

// The game calls the out-of-line Normalise (0x11640) and CamLookAt calls LookBasis out of line;
// inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining, so they are written out.
#pragma inline_depth(0)
// FUNCTION: 0x000bfb50 ?LookBasis@@YA?AUCMatrix@@ABUCVec4@@0@Z (NONMATCHING the game takes the hidden return slot directly in EBX (no push, no re-load) while here it arrives on the stack (`push ebx; mov ebx,[ebp+8]`); body, row order and shuffles match; tried: swapped row stores, a noinline vector-free driver caller)
// Orthonormal basis looking along `dir`: row 2 = dir, row 0 = normalise(up x dir), row 1 =
// dir x row 0. (Row 3 is left unset; the caller fills it.)
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    m.row[2].v = dir.v;
    m.row[1].v = up.v;
    __m128 a1 = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[0].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[0].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
}

// FUNCTION: 0x000bfbe0 ?CamLookAt@@YA?AUCMatrix@@PBU1@PBUCVec4@@1@Z (NONMATCHING follows LookBasis: the slot is passed in EBX in the game, pushed here)
// Camera matrix at `from` row 3 looking at *to with the given up vector.
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CVec4 pos;
    pos.v = from->row[3].v;
    CVec4 dir;
    dir.v = _mm_sub_ps(to->v, pos.v);
    dir.Normalise();
    CMatrix m = LookBasis(dir, *up);
    m.row[3].v = pos.v;
    return m;
}
#pragma inline_depth()

// FUNCTION: 0x000bfc40
void C_vt_003AB4E8::Init()
{
    Register(1);
    C_vt_003A9AEC *comp = &m_component;
    comp->Reset();
    m_fade = 0;
    m_flash = 0;
    m_vehicle = 0;
    m_ac = 0;
    m_a0 = 0;
    m_0c = 0;
    m_slotA = -1;
    m_slotB = -1;
}

// FUNCTION: 0x000c0020
void C_vt_003AB4E8::SetSelection(CgsID id, bool c)
{
    m_vehicle = id;
    m_a0 = c;
    m_ec = 0.0f;
    m_e8 = 0;
}

// FUNCTION: 0x000c0060
void C_vt_003AB4E8::SetSlotFlag(int v)
{
    if (m_slotB > -1)
        g_feShowCars[m_slotB].flag = v;
}

// The inlined CValueRegistry::RegisterFloat (0x1AEE20) with a zero range.
static __forceinline void RegisterPhysFloat(CValueRegistry *r, const char *name, const char *group,
                                            float *var, const char *cfg)
{
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->var   = var;
    e->type  = VALUE_FLOAT;
    e->count = 0;
    e->min   = 0.0f;
    e->max   = 0.0f;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x000c0080 (NONMATCHING orig computes each &widget->m_phys[slot][n] into EBP before the Register call and keeps slot in ESI, reloading widget/slot from the stack for block 2; ours sinks the lea and keeps slot in EBP; stand-in conventions/registers otherwise agree; tried: helper with expression arg, named float* locals, hand-inlined bodies, volatile widget)
void __stdcall RegisterVehicleValues(C_vt_003AB4E8 *widget, int slot)
{
    char name[16];
    char cfg[0x100];
    CgsIDToString(*(CgsID *)((char *)&g_feShowCars[slot] + 0x1970), name);
    char *p = name + 11;
    while (*p == ' ' && p >= name)
        *p-- = 0;
    sprintf(cfg, "../Export/ValueDB/VehiclePhysics/%s.cfg", name);
    CValueRegistry *r = &g_valueDB->m_registry;
    RegisterPhysFloat(r, "Mass (Kg)", "Physics/Vehicle", &widget->m_phys[slot][0], cfg);
    r = &g_valueDB->m_registry;
    RegisterPhysFloat(r, "Max Speed In Boost", "Physics/Race Car/Misc", &widget->m_phys[slot][1], cfg);
}

// FUNCTION: 0x000c01e0
void C_vt_003AB4E8::UnregisterValues(int slot)
{
    CONV_STACK_THIS();
    UnregisterValue(&m_phys[slot][0]);
    UnregisterValue(&m_phys[slot][1]);
}

// FUNCTION: 0x000c1270
void C_vt_003AB4E8::StartFlash(float length)
{
    if (!m_flashing) {
        m_flashTime = 0.0f;
        m_flashing = true;
        m_flashLength = length;
    }
}

// FUNCTION: 0x000c12a0 (NONMATCHING one swapped operand pair: the game loads m_flashTime then adds dt from [ebp+8]; here dt is loaded first; tried: CONV_STACK, `dt + m_flashTime`, `m_flashTime += dt`, unpinned)
void C_vt_003AB4E8::UpdateFlash(float dt)
{
    CONV_STACK(dt);
    if (m_flashing) {
        CVec4 colour;
        colour.v = g_feWhite.v;
        float t = m_flashTime + dt;
        float f = t / m_flashLength;
        m_flashTime = t;
        if (f < 0.1333f)
            f = f * 7.501875f;
        else
            f = 1.0f - (f - 0.1333f) * 1.1538018f;
        if (t >= m_flashLength) {
            f = 0.0f;
            m_flashing = false;
        }
        colour.w = f * 0.8f;
        m_flash->colour = colour;
    }
}

// FUNCTION: 0x000c14d0
// Slot 0: per-frame update; `arg` carries the frame time (float bits).
void C_vt_003AB4E8::Slot0(int arg)
{
    float dt = *(float *)&arg;
    m_b4 += dt;
    Func_C0230();
    if (m_e4) {
        Func_C0960(arg);
        UpdateFlash(dt);
    } else {
        Func_C07E0(arg);
    }
    if (!m_e4)
        Func_C1350(arg);
}

// FUNCTION: 0x000c1530 (NONMATCHING the game loads the component's vptr (`mov eax,[edi+0x20]`) before the `xor ebx,ebx` and the two stores; one scheduling difference (4 lines); tried: pointer local, stores before/after)
void C_vt_003AB4E8::Release()
{
    if (m_slotA != -1) {
        UnregisterValues(m_slotA);
        ((CFeShowCarIface *)&g_feShowCars[m_slotA])->Release();
        m_slotA = -1;
    }
    if (m_slotB != -1) {
        UnregisterValues(m_slotB);
        ((CFeShowCarIface *)&g_feShowCars[m_slotB])->Release();
        m_slotB = -1;
    }
    C_vt_003A9AEC *comp = &m_component;
    m_a4 = 0;
    m_active = false;
    comp->Slot3();
    if (m_fade) {
        g_feTexDict.Free(m_fade, m_layer);
        m_fade = 0;
    }
    if (m_flash) {
        g_feTexDict.Free(m_flash, m_layer);
        m_flash = 0;
    }
    ReleaseVoice(g_sfx.m_voice);
}
