// Boost visual effects (config/tu_split.csv tu 474, 0x1797F0-0x17A0F0). Despite the tu_split
// subsystem ("AI drivers") these work on the racer's boost bar (include/score/boostbar.h) and
// sit directly before the Boost Bar module (boostbar.cpp, 0x17A0F0).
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "score/boostbar.h"
#include "score/boostfx.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "vehicle/carentity.h"
#include <math.h>
#include "core/conv.h"

// Flame colours, normal and strong (.data 0x00415CC0).

// The file's own constants, in the game's order (row 474 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBlurIdleScale     = 1.0f;                                 // the radial blur without and with a full boost bar
const float krBlurFullScale     = 0.45f;
const float krBlurIdleAmount    = 0.0f;
const float krBlurFullAmount    = 1.0f;
const float krBlurIdleFade      = 0.995f;
const float krBlurFullFade      = 0.985f;
const float krBlurCentreX       = 0.5f;
const float krBlurCentreY       = 0.5f;
const float krBlurShare         = 0.9f;                                 // no reader is known
const float krFlameSpeedLow     = 100.0f;                               // mph from which the flame grows and where it is full
const float krFlameSpeedHigh    = 165.0f;
const float krFlameGrowth       = 1.75f;                                // no reader is known
const float krFlameHeldLevel    = 1.0f;
const float krFlameStartLevel   = 2.0f;
const float krFlameHeldDrop     = 2.5f;
const float krFlameLevel        = 0.65f;
const float krFlameHalf         = 0.5f;
const float krFlameTenth        = 0.1f;
const float krFlameUnit         = 1.0f;
const float krBlurLeanGain      = 2.5f;
const float krBlurBackSign      = -1.0f;
const float krBlurBackGain      = 4.0f;
const float krFlameCarriedShare = 0.4f;
const float krFlameMiddle       = 0.5f;
const float krNormalFlameScale  = 0.6f;
const float krStrongFlameScale  = 0.72f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants474(float r) { return r * krBlurFullScale + r * krBlurFullAmount + r * krBlurFullFade + r * krBlurShare + r * krFlameGrowth + r * krFlameHeldLevel + r * krFlameHeldDrop + r * krFlameLevel + r * krFlameHalf + r * krFlameTenth + r * krFlameUnit + r * krBlurBackSign + r * krFlameMiddle; }
#include "core/vec4init.h"
static CVec4F s_flameColour[2] = {      // 0x00415CC0 (dp1: with a constructor, by their block)
    CVec4F(0.7f, 0.72f, 0.75f, 0.0f),
    CVec4F(0.8f, 0.8f, 0.8f, 0.0f),
};

// TODO(merge): include/audio/soundmgr.h declares this too.
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC frame time

// FUNCTION: 0x001797F0 ?UpdateEffects@CBoostBar@@
// f20a 33 -> MATCH: (1) `float pending = m_pending; pending += dt; m_pending = pending;` (esc592's local form)
// gives the game's load-member / add-register roles at all three adds (33 -> 2: the m_04 / m_08 adds followed
// it); (2) the flag byte in AL: the flag is a `char` local tested twice, `if (held && m_flame == 0)` and
// `if (held || m_self->m_boosting) .. else ..`; VC threads the second test away and lays the else arm out at
// the end, so the older goto form is not needed (2 -> MATCH; a `bool` / `int` local 60 / 49).
// History (before f20a): f19a 74 -> 33, see the f19a note below; w25a 103 -> 74: `step = dt * 2.0f` computed before the t block (not after it) puts the hoisted 2.0 in the game's XMM6 (more uses of it ranks it higher; 7 -> 6); load/declaration order of mph/lo/hi/dt: all 24 permutations tried, 74-76, none moves hi to XMM2 / mph to XMM3 / zero to XMM4; esc427 250 -> 103: the not-boosting flame arm is an `else if (!m_self->m_boosting) { ..; goto flame_done; }` (the game lays it out at the end and jumps back into the shared MaxF store tail; the `bool grow` form inlined it); left: XMM register numbering only (permuter); earlier: XMM allocation differs: game dt=xmm1 zero=xmm4 2.0=xmm6 mph=xmm3 lo=xmm5 hi=xmm2, ours zero=xmm3 2.0=xmm7 mph=xmm2 hi=xmm4; flag byte in AL vs DL; tried: clamp as two statements, local order x3, no bool temp)
// f19a 74 -> 33 (236 instructions as the game): the game stores the stepped value to m_04 / m_08 BEFORE the
// clamp (`addss; movss [ecx+4]; ..minss..; movss [ecx+4]`), so the two tail blocks are the same two-statement
// form as the blocks above (`m_04 = m_04 + dt * 2.0f; m_04 = MinF(m_04, t);`), not `MinF(m_04 + step, t)`
// (79 with a `step` local after the t block, 49 before it); `dt * 2.0f` written out in the four statements
// (38) and mph read first (33) give the game's XMM homes (mph XMM3, lo XMM5, hi XMM2, zero XMM4, 2.0 XMM6).
// Left: the flag byte in DL (game AL), and three adds where the game loads the member and adds the register
// (`movss xmm2,[ecx+4]` reused from the compare, m_08 loaded above the branch, `m_pending + dt`) while ours
// copies the register and adds the member. Lead, not kept (implausible): reading the flag as
// `*(int *)(state + 0x1033) & 0xFF` gives all three adds (21, only AL/DL and m_pending left), so the operand
// roles follow something early in the function, not the tail's source. Tried, no change (33): flag as bool /
// unsigned char / `!= 0` / int local / struct member / state pointer local / forceinline accessors returning
// bool, char, int, unsigned; `+=` forms; `dt * 2.0f + m_04`; `m_pending += dt`, `dt + m_pending`, a local.
// Worse: `== true` (51), `float cur = m_04` locals (49), `dt *= 2.0f` (79), one `top` local for +0x13D4 (206).
// Per-frame blur/flame animation of the boost bar (called from CBoostBar::Update): eases the
// flame strength and the three blur blend factors (m_04, m_08, m_0c, m_10, m_20) from the boost
// state and the car's speed (in mph).
void CBoostBar::UpdateEffects(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float mph = car->m_speed * 2.2369363f;
    float lo = *(float *)((char *)car + 0x13D4) * 0.0f;
    float hi = *(float *)((char *)car + 0x13D4) * 0.3f;
    float dt = g_timeStep;

    // f20a: the flag is tested twice (VC threads the second test away); as a char local it lives in AL.
    char boostHeld = *(char *)(*(char **)((char *)car + 0xCC4) + 0x1033);
    if (boostHeld && m_flame == 0.0f) {
        m_flame = krFlameStartLevel;
        m_carried = MinF(m_pending * krFlameCarriedShare, m_self->m_fill / g_boostBarSizes[3]);
        m_pending = 0.0f;
    }
    if (boostHeld || m_self->m_boosting)
        { m_flame = m_flame - dt * krFlameHeldDrop; m_flame = MaxF(m_flame, 1.0f); }
    else
        { m_flame = m_flame - dt * 2.0f; m_flame = MaxF(m_flame, 0.0f); }

    const CBoostBar *self = m_self;
    if (self->m_boosting && self->m_fill / g_boostBarSizes[3] > 0.1f) {
        { m_10 = dt * 0.571428597f + m_10; m_10 = MinF(m_10, 1.0f); }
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
        float pending = m_pending;      // f20a: read into a local, then stepped (esc592): the game loads the member and adds dt's register
        pending += dt;
        m_pending = pending;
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
    if (m_04 > t)
        { m_04 = m_04 + dt * 2.0f; m_04 = MinF(m_04, t); }
    else
        { m_04 = m_04 - dt * 2.0f; m_04 = MaxF(m_04, t); }

    float u;
    if (mph > krFlameSpeedLow) {
        if (mph >= krFlameSpeedHigh)
            u = 1.0f;
        else
            u = (mph - krFlameSpeedLow) * 0.015384615f;
    } else {
        u = 0.0f;
    }
    if (m_04 > u)
        { m_08 = m_08 + dt * 2.0f; m_08 = MinF(m_08, u); }
    else
        { m_08 = m_08 - dt * 2.0f; m_08 = MaxF(m_08, u); }
}

// FUNCTION: 0x00179c90 ?ComputeBoostFx@@ (ddc port: matches with __stdcall (include/score/boostfx.h declaration changed, merge item), CONV_ALIGN_NEED, the blur scales stored through a MATCH_VOLATILE pointer (the game treats the CQuat::ToMatrix calls as writing *fx), per-arm quat copy + car lookup after ToMatrix)
// Steering lean of the boost blur: the blur centre follows how much the car turns against the
// flow's orientation, scaled by the boost bar. Both branches measure the car's direction
// (the matrix up row, or the previous direction while bit 5 of the flow's flags is set).
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CBoostView *view, CRacer *racer, CBoostFx *fx,
                              CPlayerFlow *flow)
{
    CONV_ALIGN_NEED();
    float a = LerpF(krBlurIdleScale, 0.45f, bar->m_04);
    float b = LerpF(krBlurIdleFade, 0.985f, bar->m_04);
    float v = LerpF(krBlurIdleAmount, 1.0f, bar->m_04);
    // MATCH_VOLATILE (documented exception): the game treats the CQuat::ToMatrix calls below as writing
    // *fx and re-reads the blur scales after them (`fadd [esi+8]`, the tail's [esi+0xc]); every
    // plain form tried carries `a` across the call instead.
    MATCH_VOLATILE float *scale = &fx->m_08;
    fx->m_00 = krBlurCentreX;
    fx->m_04 = krBlurCentreY;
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
        fx->m_08 += fabs(d) * krBlurLeanGain;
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
        fx->m_08 += fabs(d) * krBlurBackGain;
        fx->m_dir = dir;
    }

    float inv = 1.0f / view->m_70;
    float s = view->m_74 * inv * 0.75f;
    fx->m_08 *= inv;
    fx->m_0c *= s;
}

// FUNCTION: 0x00179f30
// Caller 0x18720A (the car renderer): ecx = racer+0x119C, out in EAX, the racer's +0x1901 pushed.
void CBoostBar::GetFlame(CBoostFlame *out, bool strong) const
{
    if (m_flame > 0.0f) {
        CVec4 colour;
        float scale;
        if (strong) {
            colour.v = s_flameColour[1].v;
            scale = krStrongFlameScale;
            out->type = 2;
        } else {
            colour.v = s_flameColour[0].v;
            scale = krNormalFlameScale;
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

// FUNCTION: 0x00179fd0 (esc302 MATCH: the neutral block writes the blur scales and the fade pair through
// pointer locals (`scale`, `fade`, as ComputeBoostFx's head does), which keeps the stores in source order;
// plain field stores let the scheduler hoist m_18 above m_10/m_14 (13-17))
// Boost blur parameters for a racer: the live values while the racer is boosting (or its player
// flow is in the right state), the neutral ones otherwise.
void SetupBoostFx(const CBoostView *view, CRacer *racer, CBoostFx *fx)
{
    // esc696: the game's 4-byte pad (`sub esp,0xc`) in the whole-program link: an 8-aligned object of its own
    // (deleted). ComputeBoostFx's alone leaves this function NEED-only, and its `and esp,-8` callers
    // (0x1A6A0, 0x1AD00, 0x20B30) did not align for it there (the harness driver's provider hid that).
    CONV_ALIGN_NEED();
    fx->m_50 = g_boostFxA;
    fx->m_54 = g_boostFxB;
    CPlayerFlow *flow;
    if (racer && (flow = &g_playerFlows[racer->progress.playerIndex],
                  (flow->m_flags & 4) || (flow->m_flags & 8) || (flow->m_flags & 0x10) || flow->TestFlag(5))) {
        fx->m_58 = racer->progress.boostBar.m_08 * 0.399999976f + 0.5f;   // game 0x3B1844 = 0x3ECCCCCC (esc308)
        ComputeBoostFx(&racer->progress.boostBar, view, racer, fx, flow);
    } else {
        fx->m_58 = 0.5f;
        fx->m_00 = krBlurCentreX;
        fx->m_04 = krBlurCentreY;
        float *scale = &fx->m_08;
        scale[0] = krBlurIdleScale;
        scale[1] = krBlurIdleScale;
        float *fade = &fx->m_10;
        fade[0] = krBlurIdleFade;
        fade[1] = fade[0];
        fx->m_18 = 1.0f;
        fx->m_1c = 0.0f;
    }
    fx->m_94 = 0.0f;
}
