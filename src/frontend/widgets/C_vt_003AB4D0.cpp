// Event / vehicle picker C_vt_003AB4D0 (g_widgetMgr+0x70) and its flash sprites
// (config/tu_split.csv tu 316, 0xD6600-0xE21D0, .CRT$XCU segment 301: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"
#include "game/savegame.h"
#include "core/maths.h"
#include "core/conv.h"
#include "net/fesprites.h"
#include "net/netsession_min.h"
#include <string.h>

extern CVec4 g_feColourFade;            // 0x00408100 (1, 1, 1, 0.35)
extern CVec4 g_feColourOn;              // 0x004081A0 (1, 1, 1, 1)
extern CVec4 g_feColourOff;             // 0x004081B0
extern float g_feBlendScale;            // 0x00571718
int GetCourseStatus(CProfile *profile, int region, int course);   // 0x00157B40 (profile EBX)
void FeDrawFlash(CFeFlashSprite *spr, void *ctx);                 // 0x000D77A0

// The per-region entry counts: how many entries the region lists (9 / 12 / 7) and how many of
// them are courses (6 / 8 / 4).
static __forceinline void RegionCounts(int region, int &count, int &full)
{
    switch (region) {
    case 0: count = 9; break;
    case 1: count = 12; break;
    case 2: count = 7; break;
    default: count = 0; break;
    }
    switch (region) {
    case 0: full = 6; break;
    case 1: full = 8; break;
    case 2: full = 4; break;
    default: full = 0; break;
    }
}

// FUNCTION: 0x000d6600
// Fades the two sprites of a pair: 0.35 and 0.15 of the given alpha over the base colour.
void FeSetPairAlpha(CFeSpritePair *pair, float alpha)
{
    CVec4 c = g_feColourFade;
    c.w = alpha * 0.35f;
    pair->a->colour = c;
    c.w = alpha * 0.15f;
    pair->b->colour = c;
}

// FUNCTION: 0x000d76d0 ?CopyFrom@CFeFlashSprite@@QAEXPBU1@@Z  (NONMATCHING: the game copies the 0x20..0x37 block through `lea edx,[eax+0x20]` with ESI as the only temp and absolute [ecx+..] source offsets; ours copies via a source pointer (extra EDI/ESI); tried: member-wise stores, p = src->p, through a pointer, inline helper with 6 floats/ints)
void CFeFlashSprite::CopyFrom(const CFeFlashSprite *src)
{
    p = src->p;
    pos = src->pos;
    size = src->size;
    colour = src->colour;
    p.m_2c = 1.0f;
    draw = FeDrawFlash;
}

// FUNCTION: 0x000d7610
void CFeFlashSprite::Init(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *col,
                          float f30, int i20, bool b34, bool b35, bool b36)
{
    p.m_34 = b34;
    p.m_35 = b35;
    p.m_36 = b36;
    p.m_30 = f30;
    p.m_20 = i20;
    p.m_28 = 0.0f;
    p.m_24 = 0.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = *col;
    draw = FeDrawFlash;
    p.m_2c = 1.0f;
}

// FUNCTION: 0x000d7730 ?SetPhase@CFeFlashSprite@@QAEXMM@Z  (NONMATCHING: control flow identical, register allocation only: t arrives in XMM1 in the game, XMM2 here, and the game hoists the 2.0 and 1.0 constants only; tried: (this,t), (this,unused,t), source branch order; esc11: the game loads 0.5 into XMM2 after the zero compare (reusing the (int)t temp) while ours loads all three constants at entry; tried int local, implicit int->float, whole local, f*2 local, ternary, t >= 0.5)
// Two triangle waves of the time t: m_24 goes 0 -> 1 -> -1 -> 0 over each unit (-1 before 0),
// m_28 ramps 0 -> 1 over the first half.
void CFeFlashSprite::SetPhase(float unused, float t)
{
    float f = t - (float)(int)t;
    float a;
    if (t < 0.0f) {
        a = -1.0f;
    } else if (f >= 0.5f) {
        a = (f - 1.0f) * -2.0f;
    } else {
        a = f * 2.0f;
    }
    p.m_24 = a;
    if (0.5f <= t)
        p.m_28 = 1.0f;
    else
        p.m_28 = f * 2.0f;
}

// FUNCTION: 0x000d7e00 ?FeSetPulseRect@@YAXPAUCFeFlashSprite@@PBUCVec2@@1M@Z  (NONMATCHING: t arrives in XMM1 in the game, XMM3 here, and the game keeps size (ECX) alive using ESI/EDI temporaries for the colour copy; tried: parameter orders, anchor loaded first)
void FeSetPulseRect(CFeFlashSprite *spr, const CVec2 *anchor, const CVec2 *size, float t)
{
    float s = t * 0.8f + 0.2f;
    CVec2 sz(size->x * s, size->y * s);
    CVec4 c = *(CVec4 *)g_feCameraTarget;
    c.w = t;
    CVec2 half = sz * 0.5f;
    spr->pos = *anchor - half;
    spr->size = sz;
    spr->colour = c;
}

// FUNCTION: 0x000db480
// A ramp: the part of t inside [0.2 * step, 0.2 * step + 0.3], scaled.
float FeBlend(float t, int step)
{
    float lo = (float)step * 0.2f;
    float hi = lo + 0.3f;
    float c = ClampF(t, lo, hi);
    return (c - lo) * g_feBlendScale;
}

// FUNCTION: 0x000d84d0 ?IndexOfId@C_vt_003AB4D0@@QAEHH@Z  (NONMATCHING: the game keeps the skeleton of a second, dead region switch (sub eax,0 / je / dec / je / dec) before the loop; the compiler removes it here; tried: dead second switch, empty-case switch, inline helpers with two switches/out-params)
int C_vt_003AB4D0::IndexOfId(int id)
{
    int count, full;
    RegionCounts(m_region, count, full);
    int i = 0;
    if (count > 0) {
        int *p = &m_ids[m_region][0];
        do {
            if (*p == id)
                return i;
            i++;
            p++;
        } while (i < count);
    }
    return -1;
}

// FUNCTION: 0x000d8400
void C_vt_003AB4D0::RefreshStatus()
{
    CONV_STACK_THIS();
    CProfile *profile = (CProfile *)g_profile;
    int count, full;
    RegionCounts(m_region, count, full);
    for (int i = 0; i < count; i++) {
        int id = m_ids[m_region][i];
        if (id < full)
            Status(i) = GetRegionCourseStatus(m_region, id, profile);
        else
            Status(i) = GetCourseStatus(profile, m_region, id);
    }
}

// FUNCTION: 0x000e1130 ?MovePrev@C_vt_003AB4D0@@QAE_NXZ
// `on` lives for the whole block and `c` is declared in each branch: with both at the top the
// allocator gives c XMM0 and on XMM1, swapped against the game (esc11, XMM scope rule).
bool C_vt_003AB4D0::MovePrev()
{
    if (m_isVehicle) {
        CVec4 on;
        on = g_feColourOn;
        if (m_sel == 0) {
            CVec4 c;
            c = on;
            if (Scroll() <= 1)
                c = g_feColourOff;
            if (ArrowUp())
                ArrowUp()->colour = c;
            if (ArrowDown())
                ArrowDown()->colour = on;
            int n = Scroll();
            if (n > 0) {
                n--;
                Scroll() = n;
                ScrollFocus() = ScrollTrail(n);
                Rebuild();
                return true;
            }
            return false;
        }
        CVec4 c;
        c = on;
        if (Scroll() <= 1)
            c = g_feColourOff;
        if (ArrowUp())
            ArrowUp()->colour = c;
        if (ArrowDown())
            ArrowDown()->colour = on;
        Scroll()--;
    }
    if (m_sel == 0)
        return false;
    m_sel--;
    return true;
}

// FUNCTION: 0x000e11f0
bool C_vt_003AB4D0::MoveNext()
{
    if (m_isVehicle) {
        CVec4 c;
        c = g_feColourOn;
        int max = ScrollMax();
        if (m_sel == 5) {
            int last = max - 1;
            if (Scroll() + 1 >= last)
                c = g_feColourOff;
            if (ArrowUp())
                ArrowUp()->colour = g_feColourOn;
            if (ArrowDown())
                ArrowDown()->colour = c;
            int n = Scroll();
            if (n < last) {
                ScrollFocus() = m_entries[1].index;
                Scroll() = n + 1;
                Rebuild();
                return true;
            }
            return false;
        }
        if (Scroll() + 1 >= max - 1)
            c = g_feColourOff;
        if (ArrowUp())
            ArrowUp()->colour = g_feColourOn;
        if (ArrowDown())
            ArrowDown()->colour = c;
        Scroll()++;
    }
    if (m_sel + 1 >= Count())
        return false;
    m_sel++;
    return true;
}

// File-local layout constants (dynamic initialisers in the game: .bss copies 0x5715E0.. set up
// by the .CRT$XCU functions 0x2AEC60..0x2AEF60; names are placeholders).
static float kBarBase     = 240.0f;                 // 0x5716E0
static float kBarSpacing  = 33.5f;                  // 0x5715E0
static float kBarFarX     = 352.0f;                 // 0x5717A4
static float kBarNearX    = -64.0f;                 // 0x57166C
static float kBarSlide    = (kBarFarX - kBarNearX) * 2.0f;   // 0x5715E8
static float kBarPad      = 21.0f;                  // 0x571714
static float kBarWidthA   = 8.67f;                  // 0x571650
static float kBarEnd      = kBarBase + 16.0f;       // 0x571704
static float kBarFadeLen  = 0.1f;                   // 0x571658
static float kBarFadeInv  = 1.0f / kBarFadeLen;     // 0x5716B4
static float kBarFadeMul  = kBarBase - kBarPad;     // 0x571604

void __stdcall Func_D6D20(void *entry, float alpha, int flag);   // 0xD6D20 (same TU, not decompiled)

// FUNCTION: 0x000dd630
// Positions the highlight bar of the selected entry, `t` blending it in from the side.
void C_vt_003AB4D0::PlaceBar(float t)
{
    float **rect = (float **)EntryRaw(m_sel);
    float row = (float)m_sel * kBarSpacing + 144.0f;
    float x;
    if (*rect == 0) {
        x = 640.0f;
    } else {
        // the game reads two words of the object at 0x567174 here and drops them
        volatile int *v = (volatile int *)g_netEventSink;
        if (v) {
            int a = v[2];
            int b = v[3];
            (void)a; (void)b;
        }
        x = (*rect)[2] + (*rect)[0];
    }
    x = x - kBarPad;
    x = x + kBarWidthA * 2.0f;
    float s = x;
    float xt = (x - kBarSlide) * t + kBarSlide;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor((kBarFarX - kBarNearX) * t + kBarNearX, row);
    Bar()->SetupBar(&anchor, &pivot, 64.0f, xt, (const CVec4 *)g_feCameraTarget,
                    (kBarEnd - s) + xt + 64.0f);
}

// FUNCTION: 0x000dd740
// Fades each entry's bar by how far t has run through its slice of [0, 0.9], then places the bar.
void C_vt_003AB4D0::UpdateBars(float t)
{
    CVec2 dead(0.0f, 0.0f); (void)dead;
    if (Active() == 0)
        return;
    float step = 0.9f / (float)Count();
    Field700() = 0;
    memset((char *)this + 0x544, 0, 0x38);
    for (int i = 0; i < Count(); i++) {
        float lo = (float)i * step;
        float hi = kBarFadeLen + lo;
        float c = ClampF(t, lo, hi);
        float f = (c - lo) * kBarFadeInv;
        Func_D6D20(EntryRaw(i), (1.0f - f) * kBarFadeMul, 0);
    }
    Field700() = 0;
    PlaceBar(t);
}
