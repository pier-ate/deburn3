// Boost visual effects (config/tu_split.csv tu 474, 0x1797F0-0x17A0F0). Despite the tu_split
// subsystem ("AI drivers") these work on the racer's boost bar (include/score/boostbar.h) and
// sit directly before the Boost Bar module (boostbar.cpp, 0x17A0F0).
#include "score/boostbar.h"
#include "score/boostfx.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "vehicle/carentity.h"
#include <math.h>
#include "core/conv.h"

// Flame colours, normal and strong (.data 0x00415CC0).
static __m128 s_flameColour[2] = {
    { 0.7f, 0.72f, 0.75f, 0.0f },
    { 0.8f, 0.8f, 0.8f, 0.0f },
};

// FUNCTION: 0x00179f30
// Caller 0x18720A (the car renderer): ecx = racer+0x119C, out in EAX, the racer's +0x1901 pushed.
void CBoostBar::GetFlame(CBoostFlame *out, bool strong) const
{
    if (m_flame > 0.0f) {
        CVec4 colour;
        float scale;
        if (strong) {
            colour.v = s_flameColour[1];
            scale = 0.72f;
            out->type = 2;
        } else {
            colour.v = s_flameColour[0];
            scale = 0.6f;
            out->type = 1;
        }
        if (m_flame >= 1.0f) {
            out->intensity = scale * m_flame;
            out->colour = colour;
        } else {
            out->intensity = scale;
            out->colour = colour * m_flame;
        }
    } else {
        out->intensity = 0.0f;
    }
}

// TODO(merge): include/audio/soundmgr.h declares this too.
extern float g_audio4AE1FC;             // 0x004AE1FC frame time

// FUNCTION: 0x001797F0 (NONMATCHING structure/branch layout matches the original but XMM allocation differs: game dt=xmm1 zero=xmm4 2.0=xmm6 mph=xmm3 lo=xmm5 hi=xmm2, ours zero=xmm3 2.0=xmm7 mph=xmm2 hi=xmm4; flag byte in AL vs DL; tried: clamp as two statements, local order x3, no bool temp)
// Per-frame blur/flame animation of the boost bar (called from CBoostBar::Update): eases the
// flame strength and the three blur blend factors (m_04, m_08, m_0c, m_10, m_20) from the boost
// state and the car's speed (in mph).
void CBoostBar::UpdateEffects(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float mph = car->m_speed * 2.23694f;
    float lo = *(float *)((char *)car + 0x13D4) * 0.0f;
    float hi = *(float *)((char *)car + 0x13D4) * 0.3f;
    float dt = g_audio4AE1FC;

    bool grow;
    if (*(char *)(*(char **)((char *)car + 0xCC4) + 0x1033)) {
        if (m_flame == 0.0f) {
            m_flame = 2.0f;
            m_carried = MinF(m_pending * 0.4f, m_self->m_fill / g_boostBarSizes[3]);
            m_pending = 0.0f;
        }
        grow = true;
    } else {
        grow = m_self->m_boosting;
    }
    if (grow)
        { m_flame = m_flame - dt * 2.5f; m_flame = MaxF(m_flame, 1.0f); }
    else
        { m_flame = m_flame - dt * 2.0f; m_flame = MaxF(m_flame, 0.0f); }

    const CBoostBar *self = m_self;
    if (self->m_boosting && self->m_fill / g_boostBarSizes[3] > 0.1f) {
        { m_10 = dt * 0.571429f + m_10; m_10 = MinF(m_10, 1.0f); }
        if (m_10 > 0.5f)
            { m_0c = dt * 0.5f + m_0c; m_0c = MinF(m_0c, 1.0f); }
        if (m_10 > 0.5f)
            { m_20 = m_20 - dt * 2.0f; m_20 = MaxF(m_20, 0.0f); }
        else
            { m_20 = dt * 10.0f + m_20; m_20 = MinF(m_20, 1.0f); }
    } else {
        { m_10 = m_10 - dt; m_10 = MaxF(m_10, 0.0f); }
        { m_0c = m_0c - dt * 0.5f; m_0c = MaxF(m_0c, 0.0f); }
        { m_20 = m_20 - dt * 2.0f; m_20 = MaxF(m_20, 0.0f); }
        m_pending = m_pending + dt;
    }

    float t;
    if (mph > lo) {
        if (mph >= hi)
            t = 1.0f;
        else
            t = (mph - lo) / (hi - lo);
    } else {
        t = 0.0f;
    }
    float step = dt * 2.0f;
    if (m_04 > t)
        m_04 = MinF(m_04 + step, t);
    else
        m_04 = MaxF(m_04 - step, t);

    float u;
    if (mph > 100.0f) {
        if (mph >= 165.0f)
            u = 1.0f;
        else
            u = (mph - 100.0f) * 0.015384615f;  // 1/65 (0x3C7C0FC1 at 0x3B1894; 0.0153846f rounds to 0x3C7C0FB0)
    } else {
        u = 0.0f;
    }
    if (m_04 > u)
        m_08 = MinF(m_08 + step, u);
    else
        m_08 = MaxF(m_08 - step, u);
}

// FUNCTION: 0x00179c90 ?ComputeBoostFx@@ (ddc port: matches with __stdcall (include/score/boostfx.h declaration changed, merge item), CONV_ALIGN_NEED, the blur scales stored through a MATCH_VOLATILE pointer (the game treats the CQuat::ToMatrix calls as writing *fx), per-arm quat copy + car lookup after ToMatrix)
// Steering lean of the boost blur: the blur centre follows how much the car turns against the
// flow's orientation, scaled by the boost bar. Both branches measure the car's direction
// (the matrix up row, or the previous direction while bit 5 of the flow's flags is set).
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CBoostView *view, CRacer *racer, CBoostFx *fx,
                              CPlayerFlow *flow)
{
    CONV_ALIGN_NEED();
    float a = LerpF(1.0f, 0.45f, bar->m_04);
    float b = LerpF(0.995f, 0.985f, bar->m_04);
    float v = LerpF(0.0f, 1.0f, bar->m_04);
    // MATCH_VOLATILE (documented exception): the game treats the CQuat::ToMatrix calls below as writing
    // *fx and re-reads the blur scales after them (`fadd [esi+8]`, the tail's [esi+0xc]); every
    // plain form tried carries `a` across the call instead.
    MATCH_VOLATILE float *scale = &fx->m_08;
    fx->m_00 = 0.5f;
    fx->m_04 = 0.5f;
    scale[0] = a;
    scale[1] = a;
    fx->m_10 = b;
    fx->m_14 = fx->m_10;
    fx->m_18 = 1.0f;
    fx->m_1c = v;

    if (flow->m_flags & 0x20) {
        CQuat q = *(const CQuat *)((char *)flow + 0x270);
        CMatrix m = q.ToMatrix();
        CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        CVec4 dir = *(const CVec4 *)((char *)car + 0xC0);
        unsigned short state = *(unsigned short *)((char *)car + 0x1160);
        fx->m_30 = (state & 0x200) || (state & 0x2000);
        float d = fx->m_dir.Dot(m.row[0]);
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->m_00 = d + 0.5f;
        fx->m_08 += fabs(d) * 2.5f;
        fx->m_dir = dir;
    } else {
        CQuat q = *(const CQuat *)((char *)flow + 0x270);
        CMatrix m = q.ToMatrix();
        CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        CVec4 dir = car->m_matrix->row[2];
        unsigned short state = *(unsigned short *)((char *)car + 0x1160);
        fx->m_30 = (state & 0x200) || (state & 0x2000);
        float d = m.row[0].Dot(dir) * -1.0f;
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->m_00 = d + 0.5f;
        fx->m_08 += fabs(d) * 4.0f;
        fx->m_dir = dir;
    }

    float inv = 1.0f / view->m_70;
    float s = view->m_74 * inv * 0.75f;
    fx->m_08 *= inv;
    fx->m_0c *= s;
}

// FUNCTION: 0x00179fd0  (NONMATCHING: 31 -> 17 with __stdcall ComputeBoostFx + ddc driver (ALIGN_PROVIDER, global racers/view/fx); left: the neutral-path stores are scheduled around pop edi/esi (ours stores m_18 before m_10/m_14, xorps early); tried: field-order permutations, SetBlur inline, shared m_94 tail; esc291 17 -> 13: m_18 = 1.0 written before the two 0.995 stores (ours then reuses xmm0 for 0.995; the game loads 0.995 into xmm1 at the block's top and keeps 1.0 in xmm0); no better: 0.995 first (24), m_1c before m_18 (23), chained `m_14 = m_10 = 0.995`, `m_18 = m_08`, named float locals, `m_94 = m_1c = 0` (all 17); best score 13)
// Boost blur parameters for a racer: the live values while the racer is boosting (or its player
// flow is in the right state), the neutral ones otherwise.
void SetupBoostFx(const CBoostView *view, CRacer *racer, CBoostFx *fx)
{
    fx->m_50 = g_boostFxA;
    fx->m_54 = g_boostFxB;
    if (racer) {
        CPlayerFlow *flow = &g_playerFlows[racer->progress.playerIndex];
        if ((flow->m_flags & 4) || (flow->m_flags & 8) || (flow->m_flags & 0x10) || flow->TestFlag(5)) {
            fx->m_58 = racer->progress.boostBar.m_08 * 0.4f + 0.5f;
            ComputeBoostFx(&racer->progress.boostBar, view, racer, fx, flow);
            fx->m_94 = 0.0f;
            return;
        }
    }
    fx->m_58 = 0.5f;
    fx->m_00 = 0.5f;
    fx->m_04 = 0.5f;
    fx->m_08 = 1.0f;
    fx->m_0c = 1.0f;
    fx->m_18 = 1.0f;
    fx->m_10 = 0.995f;
    fx->m_14 = 0.995f;
    fx->m_1c = 0.0f;
    fx->m_94 = 0.0f;
}
