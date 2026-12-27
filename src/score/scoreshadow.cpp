// The soft shadow under each car. See include/score/scoreshadow.h ("score" in the names is only a placeholder).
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
#include "score/scoreshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/maths.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "race/playerflow.h"
#include "world/trafficnet.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krShadowPlaneOffset = 0.06f;                                // shadow caster: the third argument of DrawShadow
const float krShadowValueA      = 1.25f;                                // A to D: no reader found, the meaning is not known
const float krShadowValueB      = 5.0f;
const float krShadowGrowth      = 0.4f;                                 // the shadow grows with the height above the ground
const float krShadowValueC      = 0.7f;
const float krShadowValueD      = 0.4f;
const float krShadowRange200    = 200.0f;                               // five distances, of which the squares are taken below; no reader found
const float krShadowRange40     = 40.0f;
const float krShadowRange15     = 15.0f;
const float krShadowRange30     = 30.0f;
const float krShadowRange50     = 50.0f;

const float krFar200Sq = krShadowRange200 * krShadowRange200;           // 0x0060E670 40000
const float krFar40Sq = krShadowRange40 * krShadowRange40;              // 0x0060E6C4 1600
const float krFar15Sq = krShadowRange15 * krShadowRange15;              // 0x0060E678 225
const float krLimit30Sq = krShadowRange30 * krShadowRange30;            // 0x0060E65C 900
const float krShadowFar50SquaredDistance = krShadowRange50 * krShadowRange50; // 0x0060E660 2500

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants497(float r) { return r * krShadowValueA + r * krShadowValueB + r * krShadowValueC + r * krShadowValueD; }

class CWorldStream;
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (world/worldstream.h; stride 0x1CC)
struct CHudCar;
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C (cartags.cpp)
#define g_hudCars IN_OBJECT(g_world, 0x123490, CHudCar *(*)[])  // 0x00731E90 (cartags.cpp)

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

struct CLightBlock { unsigned int v[4]; };
struct CRows3 { CVec4 r[3]; };          // the rotation rows of a CMatrix

// FUNCTION: 0x0019a3e0
// Builds the light view for the racer's score shadow: the graphics manager's light vector, the
// negated sun direction, and a segment pair (the car's two tracked points) drawn with a look-at
// matrix.
void SetupScoreShadow(CScoreShadowView *view, int racerIndex)
{
    CRacer *racer = g_raceState.racers[racerIndex];
    RawAt<CLightBlock>(view, 0) = RawAt<CLightBlock>(&g_graphicsManager, 0x660);

    {
        CVec4 dir = *(CVec4 *)&g_environment.m_entries[g_environment.m_entry];
        view->negSun = -dir;
    }
    SetupBlobShadow();

    {
        // Must stay in this function: the blocks, only the three rotation rows copied, the car and its `from` point read
        // before row 3 is set, and the wheel index and the car pointer read again from the racer after a.to.
        CMatrix m;
        {
            CVec4 dir2;
            dir2.x = 0.0f;
            dir2.y = 1.0f;
            dir2.z = 0.0f;
            *(CRows3 *)&m = *(const CRows3 *)&LookAt(dir2, RawAt<CVec4>(racer, 0x30));
        }
        char *car = RawAt<char *>(racer, 0x50);
        __m128 from = RawAt<CVec4>(car, 0xE80).v;
        m.row[3].v = _mm_setzero_ps();
        m.row[3].y = 0.005f;

        {
            CMoveSegment a;
            a.to = RawAt<CVec4>(car, 0xE90);
            int i = RawAt<signed char>(RawAt<char *>(racer, 0x50), 0xD);
            char *base = RawAt<char *>(racer, 0x50);
            a.to.y = 0.0f;
            a.from.v = from;
            a.from.y = 0.0f;
            CMoveSegment b;
            b.to = a.to;
            b.from = a.from;
            b.to.z = RawAt<float>(base, i * 0x40 + 0xB38);
            b.from.z = RawAt<float>(car, 0xBF8);
            ShadowDrawSegments(&a, &b, &m, 1.0f, 1.0f, 0.0f);
        }
    }
    SetAlphaBlendStages();
}

// FUNCTION: 0x0019a580 ?DrawBlobShadows@@YGXPAUCScoreShadowView@@H@Z
// sv = g_environment+0x640 (0x60E680), view = the index of the player's view. Fills the light
// block, then draws a DrawShadow 0x19A7C0 for every visible racer (caster racer+0x10), every near
// traffic car of this view's racer (caster driver+0x70) and every HUD car (caster +0x1360).
void __stdcall DrawBlobShadows(CScoreShadowView *sv, int view)
{
    CONV_STACK(sv);
    CONV_STACK(view);
    int numRacers = g_raceState.numRacers;
    if (!RawAt<char>(&g_graphicsManager, 0x5F))
        return;
    RawAt<void *>(sv, 0x10) = (char *)g_worldStreams + view * 0x1CC;
    RawAt<CLightBlock>(sv, 0) = RawAt<CLightBlock>(&g_graphicsManager, 0x660);
    {
        CVec4 dir = *(CVec4 *)&g_environment.m_entries[g_environment.m_entry];
        sv->negSun = -dir;
    }
    int idx = RawAt<signed char>(&g_raceState, 0x4C + view * 0x27E0 + 0x19BC);
    SetupBlobShadow();
    for (int i = 0; i < numRacers; i++) {
        char *r = (char *)g_raceState.racers[i];
        if (!r[0x18F8])
            continue;
        if (RawAt<int>(r, 0x1920) == 0) {
            if (((CB3PlayerCameraManager *)((char *)&g_game + 0x28980 + view * 0xC50))->CanContinue()) {
                ((CScoreShadowCaster *)(r + 0x10))->DrawShadow(&CVec4(RawAt<CVec4>(r, 0x520).v), RawAt<float>(r, 0x52C), krShadowPlaneOffset);
            }
        } else {
            ((CScoreShadowCaster *)(r + 0x10))->DrawShadow(&CVec4(RawAt<CVec4>(r, 0x520).v), RawAt<float>(r, 0x52C), krShadowPlaneOffset);
        }
    }
    char *tw = (char *)&g_trafficSystem;
    for (int i = 0; i < (unsigned char)tw[0x36350 + idx]; i++) {
        char *d = tw + 0x127D0 + (unsigned char)tw[0x35C24 + idx * 0xFE + i] * 0x180;
        if (d[0x174] & 4)
            continue;
        if (d[0x17A] & 2)
            continue;
        if (!d[0xCB])
            continue;
        char *model = RawAt<char *>(tw, 0x343F0 + (unsigned char)d[0x176] * 4);
        if (!model)
            continue;
        ((CScoreShadowCaster *)(d + 0x70))->DrawShadow((const CVec4 *)(d + 0x80), RawAt<float>(model, 0x18), krShadowPlaneOffset);
    }
    for (int i = 0; i < g_hudCarCount; i++) {
        char *c = (char *)g_hudCars[i];
        if (!c[0x13BB])
            continue;
        ((CScoreShadowCaster *)(c + 0x1360))->DrawShadow(&CVec4(RawAt<CVec4>(c, 0x1870).v), RawAt<float>(c, 0x187C), krShadowPlaneOffset);
    }
    SetAlphaBlendStages();
}


// FUNCTION: 0x0019a7c0 ?DrawShadow@CScoreShadowCaster@@QAEXPBUCVec4@@MM@Z
// Draws the shadow of the car under the caster: a look-along matrix at the caster's position (lowered by `height`), the
// car's two tracked points scaled by 1 + 0.4 * age and faded by x = 1 - min(0.8 * age, 1), where age = height - car+0x18
// is how far the car is above the ground.
void CScoreShadowCaster::DrawShadow(const CVec4 *fwd, float height, float fade)
{
    float s2 = strength * 2.0f;
    float ground = RawAt<float>(car, 0x18);
    float k = MinF(1.0f, s2 * (10.0f / 3.0f));
    float age = height - ground;
    float x = MinF(age * 0.8f, 1.0f);
    x = 1.0f - x;
    if (x > 0.0f) {
        CMatrix m2;
        m2 = LookAt(*fwd, up);
        m2.row[3] = pos;
        m2.row[3].y -= height;
        {
        // must stay: the points through the local `c`, the wheel's position through the member
        char *c = car;
        CMoveSegment a;
        a.to = RawAt<CVec4>(c, 0xE90);
        a.to.y = 0.0f;
        a.from = RawAt<CVec4>(c, 0xE80);
        a.from.y = 0.0f;
        CMoveSegment b;
        b.to = a.to;
        b.from = a.from;
        b.to.z = RawAt<float>(car, RawAt<signed char>(car, 0xD) * 0x40 + 0xB38);
        b.from.z = RawAt<float>(c, 0xBF8);
        age = age * krShadowGrowth + 1.0f;        // the shadow grows with the height above the ground...
        a.to = a.to * age;
        a.from = a.from * age;
        b.to = b.to * age;
        b.from = b.from * age;
        ShadowDrawSegments(&a, &b, &m2, x, k, fade);   // ...and fades out (x) as it rises
        }
    }
}
