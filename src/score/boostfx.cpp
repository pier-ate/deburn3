// Visual effects of boost and speed: the flame at the exhausts, the radial blur of the picture and how long its bloom stays. Their
// strengths are kept in the racer's boost bar (include/score/boostbar.h; the bar itself is score/boostbar.cpp). The blur comes with speed, boosting or not.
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
const float krBlurIdleScale     = 1.0f;                                 // the radial blur of a standing car and at speed (m_speedBlur 0 and 1)
const float krBlurFullScale     = 0.45f;
const float krBlurIdleAmount    = 0.0f;
const float krBlurFullAmount    = 1.0f;
const float krBlurIdleFade      = 0.995f;
const float krBlurFullFade      = 0.985f;
const float krBlurCentreX       = 0.5f;
const float krBlurCentreY       = 0.5f;
const float krBlurShare         = 0.9f;                                 // no reader is known
const float krFlameSpeedLow     = 100.0f;                               // mph: m_bloomTrail is 0 at the first and 1 at the second. Despite the names no flame reads them
const float krFlameSpeedHigh    = 165.0f;
const float krFlameGrowth       = 1.75f;                                // no reader is known
const float krFlameHeldLevel    = 1.0f;
const float krFlameStartLevel   = 2.0f;
const float krFlameHeldDrop     = 2.5f;
const float krFlameLevel        = 0.65f;                                // the blur of a boost at its strongest (render/blursetup.cpp)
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

// Constants the game's file also has. ComputeBoostFx has some of their values as plain numbers (0.45, 0.985, 1, -1); where the others
// are read is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants474(float r) { return r * krBlurFullScale + r * krBlurFullAmount + r * krBlurFullFade + r * krBlurShare + r * krFlameGrowth + r * krFlameHeldLevel + r * krFlameHalf + r * krFlameTenth + r * krFlameUnit + r * krBlurBackSign + r * krFlameMiddle; }
#include "core/vec4init.h"
static CVec4F s_flameColour[2] = {      // 0x00415CC0 flame colours, normal and strong
    CVec4F(0.7f, 0.72f, 0.75f, 0.0f),
    CVec4F(0.8f, 0.8f, 0.8f, 0.0f),
};

// include/audio/soundmgr.h declares this too.
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC frame time

// Must stay in this file: krFlameLevel is the 0.65 that the whole program reads.
extern __forceinline float BoostBlurStrength(float carried, float onsetPulse)
{
    float b = onsetPulse - 1.0f;    // b must come first
    float a = carried - 1.0f;
    return (1.0f - a * a) * (1.0f - b * b) * krFlameLevel;
}
// The flame's strength one step later, while the boost lasts. Must stay a function of its own: through it krFlameHeldDrop is the 2.5
// that the whole program reads.
static __forceinline float HeldFlame(float flame, float dt) { return flame - dt * krFlameHeldDrop; }

// FUNCTION: 0x001797F0 ?UpdateEffects@CBoostBar@@
// Per-frame blur/flame animation of the boost bar (called from CBoostBar::Update): the
// flame strength and the factors m_lateRamp, m_boostRamp and m_onsetPulse follow the boost, m_speedBlur and m_bloomTrail the car's
// speed (in mph; m_maxSpeedInBoost is in mph too). m_speedBlur alone is the blur; m_bloomTrail only makes the bloom stay longer.
// Must stay: every step written as two statements (step, then clamp), `dt * 2.0f` written out each time.
// The easing of m_speedBlur is the wrong way round in the original: above the wanted value it adds and clamps down to it, below it
// subtracts and clamps up, so it has the wanted value at once. The test of m_bloomTrail looks at m_speedBlur, again as in
// the original: while the speed blur is above the wanted value, it rises by 2 a second and falls at once.
void CBoostBar::UpdateEffects(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    float mph = car->m_speed * 2.2369363f;
    float lo = car->m_maxSpeedInBoost * 0.0f;
    float hi = car->m_maxSpeedInBoost * 0.3f;
    float dt = g_timeStep;

    // The flash of flame of a boost start comes without the bar boosting. Must be a char local, tested twice.
    char boostHeld = car->m_damage->boostStart;
    if (boostHeld && m_flame == 0.0f) {
        m_flame = krFlameStartLevel;
        m_carried = MinF(m_pending * krFlameCarriedShare, m_self->m_fill / g_boostBarSizes[3]);
        m_pending = 0.0f;
    }
    if (boostHeld || m_self->m_boosting)
        { m_flame = HeldFlame(m_flame, dt); m_flame = MaxF(m_flame, 1.0f); }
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
        { m_bloomTrail = m_bloomTrail + dt * 2.0f; m_bloomTrail = MinF(m_bloomTrail, u); }
    else
        { m_bloomTrail = m_bloomTrail - dt * 2.0f; m_bloomTrail = MaxF(m_bloomTrail, u); }
}

// FUNCTION: 0x00179c90 ?ComputeBoostFx@@
// The blur for a car in motion: grows with its speed (m_speedBlur), and its centre moves sideways by how far the car's
// heading points away from the camera's. In the bumper view, whose camera turns with the car, the previous frame's direction of
// travel is compared instead.
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CViewCamera *view, CRacer *racer, SBlurView *fx,
                              CB3PlayerCameraManager *flow)
{
    CONV_ALIGN_NEED();
    float size = LerpF(krBlurIdleScale, 0.45f, bar->m_speedBlur);
    float tap = LerpF(krBlurIdleFade, 0.985f, bar->m_speedBlur);
    float amount = LerpF(krBlurIdleAmount, 1.0f, bar->m_speedBlur);
    // MATCH_VOLATILE (ONLY-MATCHING): the game reads the blur scales again after the CQuat::ToMatrix calls below.
    MATCH_VOLATILE float *scale = &fx->sizeW;
    fx->centreX = krBlurCentreX;
    fx->centreY = krBlurCentreY;
    scale[0] = size;
    scale[1] = size;
    fx->tapX = tap;
    fx->tapY = fx->tapX;
    fx->f18 = 1.0f;
    fx->strength = amount;

    if (flow->m_flags & (1 << CAMVIEW_BUMPER)) {
        CQuat q = *(const CQuat *)flow->m_pose.m_orientation;
        CMatrix m = q.ToMatrix();
        CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        CVec4 dir = car->m_direction;
        unsigned short state = car->m_surface;
        fx->oneQuad = (state & 0x200) || (state & 0x2000);
        float d = fx->dir.Dot(m.row[0]);
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->centreX = d + 0.5f;
        fx->sizeW += fabs(d) * krBlurLeanGain;
        fx->dir = dir;
    } else {
        CQuat q = *(const CQuat *)flow->m_pose.m_orientation;
        CMatrix m = q.ToMatrix();
        CCarEntity *car = g_playerSlots[racer->progress.slot].car;
        CVec4 dir = car->m_matrix->row[2];
        unsigned short state = car->m_surface;
        fx->oneQuad = (state & 0x200) || (state & 0x2000);
        float d = m.row[0].Dot(dir) * -1.0f;
        if (d > 0.49f)
            d = 0.49f;
        else if (d < -0.49f)
            d = -0.49f;
        fx->centreX = d + 0.5f;
        fx->sizeW += fabs(d) * krBlurBackGain;
        fx->dir = dir;
    }

    float inv = 1.0f / view->m_windowScale;
    float s = view->m_aspect * inv * 0.75f;
    fx->sizeW *= inv;
    fx->sizeH *= s;
}

// FUNCTION: 0x00179f30
// The flame to draw at the exhausts, for the car renderer (0x1871E0, fx/effectsmanager.cpp): type, colour and size. `strong` is
// CRaceProgress::strongFlame, which the car sets (vehicle/vehiclemodel.cpp). Below strength 1 the colour fades, above it the flame grows.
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
// Speed blur parameters for the view of a player: the live values while the camera shows one of the views from the car
// (CAMVIEW_BEHIND to CAMVIEW_BUMPER, 2 to 5), boosting or not, the neutral ones otherwise. Also the settings of the bloom: the track's
// threshold and intensity, and how much of the last frame's bloom stays, which is more at speed.
// The pointer locals `scale` and `fade` must stay (store order).
void SetupBoostFx(const CViewCamera *view, CRacer *racer, SBlurView *fx)
{
    // Must stay for the whole-program link: it makes the callers (0x1A6A0, 0x1AD00, 0x20B30) align the stack.
    CONV_ALIGN_NEED();
    fx->bloom[0] = g_bloomThreshold;
    fx->bloom[1] = g_bloomIntensity;
    CB3PlayerCameraManager *flow;
    if (racer && (flow = &g_playerFlows[racer->progress.playerIndex],
                  (flow->m_flags & (1 << CAMVIEW_BEHIND)) || (flow->m_flags & (1 << 3))        // 3: a second chase camera, which no code found shows
                      || (flow->m_flags & (1 << CAMVIEW_LOOK_BACK)) || flow->TestFlag(CAMVIEW_BUMPER))) {
        fx->bloom[2] = racer->progress.boostBar.m_bloomTrail * 0.399999976f + 0.5f;   // not 0.4f: 0x3B1844 holds 0x3ECCCCCC
        ComputeBoostFx(&racer->progress.boostBar, view, racer, fx, flow);
    } else {
        fx->bloom[2] = 0.5f;
        fx->centreX = krBlurCentreX;
        fx->centreY = krBlurCentreY;
        float *scale = &fx->sizeW;
        scale[0] = krBlurIdleScale;
        scale[1] = krBlurIdleScale;
        float *fade = &fx->tapX;
        fade[0] = krBlurIdleFade;
        fade[1] = fade[0];
        fx->f18 = 1.0f;
        fx->strength = 0.0f;
    }
    fx->f94 = 0.0f;
}
