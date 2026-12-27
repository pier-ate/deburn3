// Works out a player's radial blur for the frame: its centre, scale and strength. zoomblur in render_023.cpp draws it.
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
#include "render/radialblur.h"
#include "core/matrix.h"
#include "core/vec2.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "hud/racestate.h"
#include "render/water.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
#include "core/vec4init.h"
const float krBoostBlurTime   = 0.3f;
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
const CVec4F kBoostBlurAmplitude(2.5f, 2.5f, 2.5f, 2.5f);               // 0x003FC750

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

// The block BlurSetup fills; it lives at g_graphicsManager.m_currentView2 + 0x60.
struct SBlurParams
{
    CVec4 pos;                          // +0x00 view position + 10 * forward
    CVec2 centre;                       // +0x10 blur centre (0.5 +- offset)
    float f18, f1c;                     // +0x18 blur scale
    float f20;                          // +0x20 blur strength
    float f24;                          // +0x24 time stamp (g_audioTime)
};

// Field view of the racer for the blur: the boost car (+0x2440), and three values read for the
// player (0x73B388/8C/BE in g_raceState.racerPool for the first one).
struct CBlurRacerView
{
    char       pad0000[0x11B8];
    float      f11B8, f11BC;
    char       pad11C0[0x11EE - 0x11C0];
    bool       f11EE;
    char       pad11EF[0x2440 - 0x11EF];
    CPlayerCar *car;                    // +0x2440 g_playerCar for racerPool[0]
    char       pad2444[0x27E0 - 0x2444];
};
typedef char CheckSize_CBlurRacerView[sizeof(CBlurRacerView) == 0x27E0 ? 1 : -1];

#include "core/vec4init.h"

static __forceinline float Radius(const CVec2 &v) { return Sqrt(v.x * v.x + v.y * v.y); }
static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }
static __forceinline float BoostBlend(float x, float y)
{
    float b = y - 1.0f;     // b must come first
    float a = x - 1.0f;
    return (1.0f - a * a) * (1.0f - b * b) * 0.65f;
}
// The four rows of a matrix taken straight from a call's result. Must stay: a CMatrix would be copied to the stack.
struct SMatrixRows
{
    __m128 r0, r1, r2, r3;
    __forceinline SMatrixRows(const CMatrix &m) { r0 = m.row[0].v; r1 = m.row[1].v; r2 = m.row[2].v; r3 = m.row[3].v; }
};

// FUNCTION: 0x000459c0
// Fills the blur block of one player (called from EntityMgr_Prepare 0x1AE620); false = no blur. In the first 0.3 s after
// lastBoostTime the centre swings about the middle of the screen. After that, while a bit of the player's flow or the car's
// own values ask for it, the centre is the point the camera moves towards, and the strength grows with its speed.
bool BlurSetup(int player, SBlurParams *p)
{
#define racer (((CBlurRacerView *)g_raceState.racerPool)[player])
    CVec4 oldPos;
    oldPos.v = p->pos.v;
    float oldTime = p->f24;
    float now = g_audioTime;
    char *cam = (char *)*(void **)((char *)g_graphicsManager.m_currentView + 0x68);
    SMatrixRows view(((CQuatPos *)(cam + 0x20))->ToMatrix());
    p->pos.v = _mm_add_ps(view.r3, ScaleRow(view.r2, krBlurAimDistance));
    p->f24 = now;
    p->f20 = 0.0f;
    if (!racer.car)
        return false;
    {
        CVec4 q;                                // the early branch's cosine, then the old position in view space (must stay one local)
        float last = racer.car->lastBoostTime;
        if (last > 0.0f && !(g_playerFlows[player].m_flags & 0x2000))
        {
            float t = g_worldTime - racer.car->lastBoostTime;   // must be read again, not `last`
            if (t < krBoostBlurTime)
            {
                float tt = t;
                q.v = _mm_mul_ps(kCentreWaves.v, _mm_load1_ps(&tt));
                q.v = CosV(q).v;
                q *= kBoostBlurAmplitude;
                p->centre.Set(q.x + q.y, q.z + q.w);
                float len = Sqrt(p->centre.x * p->centre.x + p->centre.y * p->centre.y);
                float reach = len + 0.5f;
                p->centre += CVec2(0.5f, 0.5f);
                // ONLY-MATCHING: equal arms, for the choice of registers
                float u = p ? t * 3.3333333f : t * 3.3333333f;
                float s = 1.0f - u * u;
                p->f20 = s;
                p->f1c = p->f18 = 1.0f - ((p->f20 * 0.9f + 0.1f) / reach) * krBlurZoom;
                return true;
            }
        }
        bool strong = (g_playerFlows[player].m_flags & 0x400) != 0;
        if (!strong)
        {
            if (!racer.f11EE || !(BoostBlend(racer.f11B8, racer.f11BC) > 0.0f))
                return false;
        }
        float dt = now - oldTime;
        CMatrix look;
        look.row[0].v = view.r0;
        look.row[1].v = view.r1;
        look.row[2].v = view.r2;
        look.row[3].v = view.r3;
        NormaliseLook(&look);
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
                float mn = MaxF(q.z, 0.01f);
                q *= 0.998f / mn;
                float ox = 0.0f;
                if (!(q.x > 0.0f))
                    ox = 1.0f;
                float oy = 0.0f;
                if (!(q.y > 0.0f))
                    oy = 1.0f;
                p->centre.x = q.x + 0.5f;
                p->centre.y = q.y + 0.5f;
                CVec2 d = p->centre - CVec2(ox, oy);
                float len = Radius(d);
                float half = 0.5f;
                // ONLY-MATCHING: equal arms, or the compiler makes this (amount + 1) * half
                float w = p ? amount * half : amount * half;
                w += half;
                float v = 1.0f - w / len * krBlurZoom;
                p->f18 = v;
                p->f1c = v;
                p->f20 = amount;
                if (racer.f11EE && (g_playerFlows[player].TestFlag(2) || g_playerFlows[player].TestFlag(5)))
                {
                    float b2 = racer.f11BC - 1.0f;      // must come before a2, see BoostBlend
                    float a2 = racer.f11B8 - 1.0f;
                    float grip = (1.0f - a2 * a2) * (1.0f - b2 * b2) * 0.65f;
                    p->f20 = grip * amount;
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
