// Boost visual effects: the flame at the exhausts and the radial blur, both driven by the racer's boost bar
// (include/score/boostbar.h; the bar itself is score/boostbar.cpp). No AI in here, despite the folder.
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
#include "physics/cardamage.h"
#include "cg1/viewcamera.h"
#include <math.h>
#include "core/conv.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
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
static CVec4F s_flameColour[2] = {      // 0x00415CC0 flame colours, normal and strong
    CVec4F(0.7f, 0.72f, 0.75f, 0.0f),
    CVec4F(0.8f, 0.8f, 0.8f, 0.0f),
};

// include/audio/soundmgr.h declares this too.
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC frame time

// FUNCTION: 0x001797F0 ?UpdateEffects@CBoostBar@@
// Per-frame blur/flame animation of the boost bar (called from CBoostBar::Update): eases the
// flame strength and the blur blend factors (m_speedBlur, m_blurStrength, m_lateRamp, m_boostRamp, m_onsetPulse) from the boost
// state and the car's speed (in mph).
// Must stay: every step written as two statements (step, then clamp), `dt * 2.0f` written out each time.
// The steps for m_speedBlur and m_blurStrength look odd (above the wanted value it adds and clamps down to it: a jump), and m_blurStrength's test looks
// at m_speedBlur; both are in the original.
void CBoostBar::UpdateEffects(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float mph = car->m_speed * 2.2369363f;
    float lo = car->m_maxSpeedInBoost * 0.0f;
    float hi = car->m_maxSpeedInBoost * 0.3f;
    float dt = g_timeStep;

    // Must be a char local, tested twice.
    char boostHeld = car->m_damage->boostStart;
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
        { m_boostRamp = dt * 0.571428597f + m_boostRamp; m_boostRamp = MinF(m_boostRamp, 1.0f); }
        if (m_boostRamp > 0.5f)
            { m_lateRamp = dt * 0.5f + m_lateRamp; m_lateRamp = MinF(m_lateRamp, 1.0f); }
        if (m_boostRamp > 0.5f)
            { m_onsetPulse = m_onsetPulse - dt * 2.0f; m_onsetPulse = MaxF(m_onsetPulse, 0.0f); }
        else
            { m_onsetPulse = dt * 10.0f + m_onsetPulse; m_onsetPulse = MinF(m_onsetPulse, 1.0f); }
    } else {
        { m_boostRamp = m_boostRamp - dt; m_boostRamp = MaxF(m_boostRamp, 0.0f); }
        { m_lateRamp = m_lateRamp - dt * 0.5f; m_lateRamp = MaxF(m_lateRamp, 0.0f); }
        { m_onsetPulse = m_onsetPulse - dt * 2.0f; m_onsetPulse = MaxF(m_onsetPulse, 0.0f); }
        float pending = m_pending;      // must go through a local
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
    if (m_speedBlur > t)
        { m_speedBlur = m_speedBlur + dt * 2.0f; m_speedBlur = MinF(m_speedBlur, t); }
    else
        { m_speedBlur = m_speedBlur - dt * 2.0f; m_speedBlur = MaxF(m_speedBlur, t); }

    float u;
    if (mph > krFlameSpeedLow) {
        if (mph >= krFlameSpeedHigh)
            u = 1.0f;
        else
            u = (mph - krFlameSpeedLow) * 0.015384615f;
    } else {
        u = 0.0f;
    }
    if (m_speedBlur > u)
        { m_blurStrength = m_blurStrength + dt * 2.0f; m_blurStrength = MinF(m_blurStrength, u); }
    else
        { m_blurStrength = m_blurStrength - dt * 2.0f; m_blurStrength = MaxF(m_blurStrength, u); }
}

// FUNCTION: 0x00179c90 ?ComputeBoostFx@@
// Steering lean of the boost blur: the blur centre follows how much the car turns against the
// flow's orientation, scaled by the boost bar. Both branches measure the car's direction
// (the matrix up row, or the previous direction while bit 5 of the flow's flags is set).
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CViewCamera *view, CRacer *racer, CBoostFx *fx,
                              CB3PlayerCameraManager *flow)
{
    CONV_ALIGN_NEED();
    float a = LerpF(krBlurIdleScale, 0.45f, bar->m_speedBlur);
    float b = LerpF(krBlurIdleFade, 0.985f, bar->m_speedBlur);
    float v = LerpF(krBlurIdleAmount, 1.0f, bar->m_speedBlur);
    // MATCH_VOLATILE (ONLY-MATCHING): the game reads the blur scales again after the CQuat::ToMatrix calls below.
    MATCH_VOLATILE float *scale = &fx->m_scaleX;
    fx->m_centreX = krBlurCentreX;
    fx->m_centreY = krBlurCentreY;
    scale[0] = a;
    scale[1] = a;
    fx->m_fade0 = b;
    fx->m_fade1 = fx->m_fade0;
    fx->m_18 = 1.0f;
    fx->m_amount = v;

    if (flow->m_flags & 0x20) {
        CQuat q = *(const CQuat *)flow->m_pose.m_orientation;
        CMatrix m = q.ToMatrix();
        CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        CVec4 dir = car->m_direction;
        unsigned short state = car->m_surface;
        fx->m_30 = (state & 0x200) || (state & 0x2000);
        float d = fx->m_dir.Dot(m.row[0]);
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->m_centreX = d + 0.5f;
        fx->m_scaleX += fabs(d) * krBlurLeanGain;
        fx->m_dir = dir;
    } else {
        CQuat q = *(const CQuat *)flow->m_pose.m_orientation;
        CMatrix m = q.ToMatrix();
        CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        CVec4 dir = car->m_matrix->row[2];
        unsigned short state = car->m_surface;
        fx->m_30 = (state & 0x200) || (state & 0x2000);
        float d = m.row[0].Dot(dir) * -1.0f;
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->m_centreX = d + 0.5f;
        fx->m_scaleX += fabs(d) * krBlurBackGain;
        fx->m_dir = dir;
    }

    float inv = 1.0f / view->m_windowScale;
    float s = view->m_aspect * inv * 0.75f;
    fx->m_scaleX *= inv;
    fx->m_scaleY *= s;
}

// FUNCTION: 0x00179f30
// The flame to draw at the exhausts, for the car renderer (0x18720A): type, colour and size. `strong` is the racer's +0x1901.
// Below strength 1 the colour fades, above it the flame grows.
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

// FUNCTION: 0x00179fd0
// Boost blur parameters for a racer: the live values while the racer is boosting (or its player
// flow is in the right state), the neutral ones otherwise. The pointer locals `scale` and `fade` must stay (store order).
void SetupBoostFx(const CViewCamera *view, CRacer *racer, CBoostFx *fx)
{
    // Must stay for the whole-program link: it makes the callers (0x1A6A0, 0x1AD00, 0x20B30) align the stack.
    CONV_ALIGN_NEED();
    fx->m_50 = g_boostFxA;
    fx->m_54 = g_boostFxB;
    CB3PlayerCameraManager *flow;
    if (racer && (flow = &g_playerFlows[racer->progress.playerIndex],
                  (flow->m_flags & 4) || (flow->m_flags & 8) || (flow->m_flags & 0x10) || flow->TestFlag(5))) {
        fx->m_strength = racer->progress.boostBar.m_blurStrength * 0.399999976f + 0.5f;   // not 0.4f: 0x3B1844 holds 0x3ECCCCCC
        ComputeBoostFx(&racer->progress.boostBar, view, racer, fx, flow);
    } else {
        fx->m_strength = 0.5f;
        fx->m_centreX = krBlurCentreX;
        fx->m_centreY = krBlurCentreY;
        float *scale = &fx->m_scaleX;
        scale[0] = krBlurIdleScale;
        scale[1] = krBlurIdleScale;
        float *fade = &fx->m_fade0;
        fade[0] = krBlurIdleFade;
        fade[1] = fade[0];
        fx->m_18 = 1.0f;
        fx->m_amount = 0.0f;
    }
    fx->m_94 = 0.0f;
}
