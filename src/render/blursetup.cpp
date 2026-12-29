// Works out a player's zoom blur for the frame: its centre, scale and strength. DrawScreenBlur (zoomblur.cpp) draws it.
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
#include "render/carmeshdraw.h"
#include "core/matrix.h"
#include "core/vec2.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "cg1/viewcamera.h"
#include "world/entitymgr.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "hud/playercars.h"
#include "render/viewrender.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
#include "core/vec4init.h"
const float krExplosionBlurTime   = 0.3f;
const float krSwingWidth      = 2.5f;
const float krSwingHeight     = 2.5f;
const float krBlurMinSpeed    = 1.0f;
const float krBlurMaxSpeed    = 50.0f;
const float krBlurAimDistance = 10.0f;                                  // in front of the camera
const float krBlurFarDistance = 5000.0f;
const float krBlurZoom        = 0.012f;

const float krSwingARate = krTwoPi * 4.1f;                              // 0x0054F254 25.7611 the blur centre's four waves
const float krSwingBRate = krTwoPi * 9.9f;                              // 0x0054F278 62.2035
const float krSwingCRate = krTwoPi * 5.3f;                              // 0x0054F25C 33.3009
const float krSwingDRate = krTwoPi * 7.8f;                              // 0x0054F244 49.0088
const CVec4F kCentreWaves(krSwingARate, krSwingBRate, krSwingCRate, krSwingDRate); // 0x0054F230 25.7611 62.2035 33.3009 49.0088
const CVec4F kExplosionBlurAmplitude(2.5f, 2.5f, 2.5f, 2.5f);               // 0x003FC750

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants92(float r) { return r * krSwingWidth + r * krSwingHeight + r * krBlurMaxSpeed + r * krBlurFarDistance; }

// FUNCTION: 0x000458c0 ??_0CVec4@@QAE?AU0@M@Z
// Divides in place and returns a copy.
CVec4 CVec4::operator/=(float s)
{
    float t = s;
    v = _mm_div_ps(v, _mm_load1_ps(&t));
    return *this;
}

// FUNCTION: 0x00045910
CVec4 CosV(const CVec4 &a)
{
    CVec4 r;
    r.x = CosF(a.x);
    r.y = CosF(a.y);
    r.z = CosF(a.z);
    r.w = CosF(a.w);
    return r;
}

#include "core/vec4init.h"

static __forceinline float Radius(const CVec2 &v) { return Sqrt(v.x * v.x + v.y * v.y); }
static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }
// The blur's strength while boosting, from CBoostBar::m_carried and m_onsetPulse.
static __forceinline float BoostBlend(float carried, float onsetPulse)
{
    float b = onsetPulse - 1.0f;    // b must come first
    float a = carried - 1.0f;
    return (1.0f - a * a) * (1.0f - b * b) * 0.65f;
}
// The four rows of a matrix taken straight from a call's result. Must stay: a CMatrix would be copied to the stack.
struct SMatrixRows
{
    __m128 r0, r1, r2, r3;
    __forceinline SMatrixRows(const CMatrix &m) { r0 = m.row[0].v; r1 = m.row[1].v; r2 = m.row[2].v; r3 = m.row[3].v; }
};

// FUNCTION: 0x000459c0
// Fills the blur block of one player (called from RenderWorldView 0x1AE620); false = no blur. In the first 0.3 s after
// the player's car last exploded (its crashbreaker, or in a crash event a big vehicle that blew up when the car hit it) the centre
// swings about the middle of the screen, up to five screens away, so that the picture smears to the sides like a shake; not in the
// aftermath flight. Otherwise, while the camera moves over from one view to another or the car boosts, the centre is the point the
// camera moves towards, and the strength grows with its speed.
bool BlurSetup(int player, SBlurParams *p)
{
#define racer (g_raceState.racerPool[player].progress)
    CVec4 oldPos;
    oldPos.v = p->pos.v;
    float oldTime = p->time;
    float now = g_audioTime;
    CViewTarget *cam = g_graphicsManager.m_currentView->m_target;
    SMatrixRows view(cam->m_placement.ToMatrix());
    p->pos.v = _mm_add_ps(view.r3, ScaleRow(view.r2, krBlurAimDistance));
    p->time = now;
    p->strength = 0.0f;
    if (!racer.car)
        return false;
    {
        CVec4 q;                                // the early branch's cosine, then the old position in view space (must stay one local)
        float last = ((CVehicle *)racer.car)->m_lastExplosionTime;
        if (last > 0.0f && !(g_playerFlows[player].m_flags & PLAYERFLOW_AFTERMATH))
        {
            // The explosion: strongest at once, gone after 0.3 s.
            float since = g_worldTime - ((CVehicle *)racer.car)->m_lastExplosionTime;  // must be read again, not `last`
            if (since < krExplosionBlurTime)
            {
                float factor = since;
                q.v = _mm_mul_ps(kCentreWaves.v, _mm_load1_ps(&factor));
                q.v = CosV(q).v;
                q *= kExplosionBlurAmplitude;
                p->centre.Set(q.x + q.y, q.z + q.w);
                float len = Sqrt(p->centre.x * p->centre.x + p->centre.y * p->centre.y);
                float reach = len + 0.5f;
                p->centre += CVec2(0.5f, 0.5f);
                // ONLY-MATCHING: equal arms, for the choice of registers
                float share = p ? since * 3.3333333f : since * 3.3333333f;
                float strength = 1.0f - share * share;
                p->strength = strength;
                p->scaleY = p->scaleX = 1.0f - ((p->strength * 0.9f + 0.1f) / reach) * krBlurZoom;
                return true;
            }
        }
        bool blending = (g_playerFlows[player].m_flags & PLAYERFLOW_BLENDING) != 0;
        if (!blending)
        {
            if (!racer.boostBar.m_boosting || !(BoostBlend(racer.boostBar.m_carried, racer.boostBar.m_onsetPulse) > 0.0f))
                return false;
        }
        // Where the last picture's point in front of the camera is now, as the camera sees it: from that comes its speed.
        float dt = now - oldTime;
        CMatrix look;
        look.row[0].v = view.r0;
        look.row[1].v = view.r1;
        look.row[2].v = view.r2;
        look.row[3].v = view.r3;
        InvertRigid(&look);
        q.v = TransformPoint(look, oldPos).v;
        if (!(0.0f >= dt))
        {
            q.z -= krBlurAimDistance;
            q /= dt;                        // the speed of the camera, in view space
            float amount = (q.Length() - krBlurMinSpeed) * 0.020408163f;
            if (!(0.007843138f > amount))
            {
                if (amount > 1.0f)
                    amount = 1.0f;
                if (q.z < 0.0f)
                    q = -q;
                float depth = MaxF(q.z, 0.01f);
                q *= 0.998f / depth;
                // The farther the corner of the screen that is farthest from the centre, the smaller the zoom.
                float cornerX = 0.0f;
                if (!(q.x > 0.0f))
                    cornerX = 1.0f;
                float cornerY = 0.0f;
                if (!(q.y > 0.0f))
                    cornerY = 1.0f;
                p->centre.x = q.x + 0.5f;
                p->centre.y = q.y + 0.5f;
                CVec2 toCorner = p->centre - CVec2(cornerX, cornerY);
                float len = Radius(toCorner);
                float half = 0.5f;
                // ONLY-MATCHING: equal arms, or the compiler makes this (amount + 1) * half
                float zoom = p ? amount * half : amount * half;
                zoom += half;
                float scale = 1.0f - zoom / len * krBlurZoom;
                p->scaleX = scale;
                p->scaleY = scale;
                p->strength = amount;
                if (racer.boostBar.m_boosting && (g_playerFlows[player].TestFlag(CAMVIEW_BEHIND) || g_playerFlows[player].TestFlag(CAMVIEW_BUMPER)))
                {
                    float b2 = racer.boostBar.m_onsetPulse - 1.0f;      // must come before a2, see BoostBlend
                    float a2 = racer.boostBar.m_carried - 1.0f;
                    float boostBlend = (1.0f - a2 * a2) * (1.0f - b2 * b2) * 0.65f;
                    p->strength = boostBlend * amount;
                }
            }
        }
        return true;
    }
    return false;
}
#undef racer

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
// ==== end of data ====
