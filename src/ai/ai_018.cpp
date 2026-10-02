// Boost visual effects (config/tu_split.csv tu 474, 0x1797F0-0x17A0F0). Despite the tu_split
// subsystem ("AI drivers") these work on the racer's boost bar (include/score/boostbar.h) and
// sit directly before the Boost Bar module (boostbar.cpp, 0x17A0F0).
#include "score/boostbar.h"
#include "score/boostfx.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "vehicle/carentity.h"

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

// FUNCTION: 0x00179c90  (NONMATCHING: convention and maths written out; the game has flow=ECX, racer=EDI, view=EBX, fx=ESI and the bar on the stack, flags tested before the ToMatrix calls; this build homes racer/bar differently. 4 attempts)
// Steering lean of the boost blur: the blur centre follows how much the car turns against the
// flow's orientation, scaled by the boost bar. Both branches measure the car's direction
// (the matrix up row, or the previous direction while bit 5 of the flow's flags is set).
void ComputeBoostFx(CPlayerFlow *flow, const CBoostBar *bar, const CBoostView *view, CRacer *racer,
                    CBoostFx *fx)
{
    float t = bar->m_04;
    float u = bar->m_04;
    float v = bar->m_04;
    fx->m_00 = 0.5f;
    fx->m_04 = 0.5f;
    float a = t * -0.55f + 1.0f;
    float b = u * -0.00999999f + 0.995f;
    fx->m_08 = a;
    fx->m_0c = a;
    fx->m_10 = b;
    fx->m_14 = b;
    fx->m_18 = 1.0f;
    fx->m_1c = v;

    CQuat q = *(const CQuat *)((char *)flow + 0x270);
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    CMatrix m;
    CVec4 dir;
    float d;
    if (flow->m_flags & 0x20) {
        m = q.ToMatrix();
        dir = *(const CVec4 *)((char *)car + 0xC0);
        fx->m_30 = (*(unsigned short *)((char *)car + 0x1160) & 0x2200) != 0;
        d = fx->m_dir.Dot(m.row[0]);
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->m_00 = d + 0.5f;
        fx->m_08 = Abs(d) * 2.5f + fx->m_08;
    } else {
        m = q.ToMatrix();
        dir = car->m_matrix->row[2];
        fx->m_30 = (*(unsigned short *)((char *)car + 0x1160) & 0x2200) != 0;
        d = m.row[0].Dot(dir) * -1.0f;
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->m_00 = d + 0.5f;
        fx->m_08 = Abs(d) * 4.0f + fx->m_08;
    }
    fx->m_dir = dir;

    float inv = 1.0f / view->m_70;
    fx->m_08 = fx->m_08 * inv;
    fx->m_0c = fx->m_0c * (view->m_74 * inv * 0.75f);
}

// FUNCTION: 0x00179fd0  (NONMATCHING: not compared in detail; depends on ComputeBoostFx's convention)
// Boost blur parameters for a racer: the live values while the racer is boosting (or its player
// flow is in the right state), the neutral ones otherwise.
void SetupBoostFx(CRacer *racer, const CBoostView *view, CBoostFx *fx)
{
    fx->m_50 = g_boostFxA;
    fx->m_54 = g_boostFxB;
    if (racer) {
        CPlayerFlow *flow = &g_playerFlows[racer->progress.playerIndex];
        unsigned __int64 flags = flow->m_flags;
        if ((flags & 4) || (flags & 8) || (flags & 0x10) || flow->TestFlag(5)) {
            fx->m_58 = racer->progress.boostBar.m_08 * 0.4f + 0.5f;
            ComputeBoostFx(flow, &racer->progress.boostBar, view, racer, fx);
            fx->m_94 = 0.0f;
            return;
        }
    }
    fx->m_58 = 0.5f;
    fx->m_00 = 0.5f;
    fx->m_04 = 0.5f;
    fx->m_08 = 1.0f;
    fx->m_0c = 1.0f;
    fx->m_10 = 0.995f;
    fx->m_14 = 0.995f;
    fx->m_18 = 1.0f;
    fx->m_1c = 0.0f;
    fx->m_94 = 0.0f;
}
