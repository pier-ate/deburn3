// The soft shadow under each car. See include/render/carshadow.h.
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
#include "render/carshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/maths.h"
#include "core/conv.h"
#include "game/b3game.h"
#include "race/playerflow.h"
#include "world/trafficsystem.h"
#include "world/worldstream.h"
#include "traffic/trafficcar.h"
#include "vehicle/carentity.h"
#include "vehicle/poolcar.h"
#include "physics/cardamage.h"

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

#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (world/worldstream.h; stride 0x1CC)
struct CHudCar;
#define g_numCrashedTraffic IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C (cartags.cpp)
#define g_flowCarTags IN_OBJECT(g_world, 0x123490, CHudCar *(*)[])  // 0x00731E90 (cartags.cpp)

struct CLightBlock { unsigned int v[4]; };  // CCarShadowView::eye, copied at once
struct CRows3 { CVec4 r[3]; };          // the rotation rows of a CMatrix

// FUNCTION: 0x0019a3e0
// Draws the shadow of the one car that the garage shows (0x1AE6F0, world/entitymgr.cpp): fills the view (the camera's place, the
// negated sun direction) and draws the car's box on the ground (y = 0) with a look-at matrix.
void DrawCarShadow(CCarShadowView *view, int racerIndex)
{
    CRacer *racer = g_raceState.racers[racerIndex];
    *(CLightBlock *)view->eye = *(const CLightBlock *)g_graphicsManager.m_eye;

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
            *(CRows3 *)&m = *(const CRows3 *)&LookAt(dir2, racer->At());
        }
        SCarPartModel *car = (SCarPartModel *)racer->model;
        __m128 from = car->boxMax.v;
        m.row[3].v = _mm_setzero_ps();
        m.row[3].y = 0.005f;

        {
            CMoveSegment a;
            a.to = car->boxMin;
            int i = ((SCarPartModel *)racer->model)->numWheels;
            SCarPartModel *base = (SCarPartModel *)racer->model;
            a.to.y = 0.0f;
            a.from.v = from;
            a.from.y = 0.0f;
            CMoveSegment b;
            b.to = a.to;
            b.from = a.from;
            b.to.z = base->wheelRest[i - 2].row[3].z;
            b.from.z = car->wheelRest[1].row[3].z;
            ShadowDrawSegments(&a, &b, &m, 1.0f, 1.0f, 0.0f);
        }
    }
    SetAlphaBlendStages();
}

// FUNCTION: 0x0019a580 ?DrawBlobShadows@@YGXPAUCCarShadowView@@H@Z
// sv = g_environment+0x640 (0x60E680), view = the index of the player's view. Notes the camera's
// place and the sun, then calls DrawShadow 0x19A7C0 for every visible racer, every near traffic car of this view's racer and
// every traffic car that has become a physics car. The players' cars get none while this view's camera sits in its own player's car
// (IsPlayerVisible); on a split screen that is so for the other player's car too.
void __stdcall DrawBlobShadows(CCarShadowView *sv, int view)
{
    CONV_STACK(sv);
    CONV_STACK(view);
    int numRacers = g_raceState.numRacers;
    if (!g_graphicsManager.m_blobShadowsOn)
        return;
    sv->stream = &g_worldStreams[view];
    *(CLightBlock *)sv->eye = *(const CLightBlock *)g_graphicsManager.m_eye;
    {
        CVec4 dir = *(CVec4 *)&g_environment.m_entries[g_environment.m_entry];
        sv->negSun = -dir;
    }
    int idx = g_raceState.racerPool[view].progress.slot;
    SetupBlobShadow();
    for (int i = 0; i < numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (!r->progress.visible)
            continue;
        if (r->progress.kind == RACERKIND_PLAYER) {
            if (g_playerFlows[view].IsPlayerVisible()) {
                ((CCarShadowCaster *)r->matrix)->DrawShadow(&CVec4(r->Ground().v), r->ground[3], krShadowPlaneOffset);
            }
        } else {
            ((CCarShadowCaster *)r->matrix)->DrawShadow(&CVec4(r->Ground().v), r->ground[3], krShadowPlaneOffset);
        }
    }
    CB3TrafficSystem *traffic = &g_trafficSystem;
    for (int i = 0; i < traffic->m_numInRange[idx]; i++) {
        CB3TrafficVehicle *d = (CB3TrafficVehicle *)traffic->m_drivers[traffic->m_inRangeIndices[idx][i]];
        if (d->m_flags & 4)             // a special type (6 to 10)
            continue;
        if (d->m_placeFlags & 2)        // the camera is inside it
            continue;
        if (!d->m_visible)
            continue;
        SCarPartModel *model = (SCarPartModel *)traffic->m_models[d->m_modelIndex];
        if (!model)
            continue;
        ((CCarShadowCaster *)&d->m_matrix)->DrawShadow(&d->m_matrix.row[1], model->wheelScale, krShadowPlaneOffset);
    }
    for (int i = 0; i < g_numCrashedTraffic; i++) {
        CPoolCar *c = (CPoolCar *)g_flowCarTags[i];
        if (!c->m_ownDef.visible)
            continue;
        ((CCarShadowCaster *)&c->m_ownDef)->DrawShadow(&CVec4(((CVec4 *)c->m_ownDamage.groundNormal)->v), c->m_ownDamage.groundDist, krShadowPlaneOffset);
    }
    SetAlphaBlendStages();
}


// FUNCTION: 0x0019a7c0 ?DrawShadow@CCarShadowCaster@@QAEXPBUCVec4@@MM@Z
// Draws the shadow of the car under the caster: a matrix that lies on the ground (its up vector is the ground's normal, the
// car's heading the forward one) at the caster's position lowered by `height`, the car's box scaled by 1 + 0.4 * rise and
// faded by alpha = 1 - min(0.8 * rise, 1), where rise = height - wheelScale (the height of a standing car) is how far the
// car is above the ground. The quads are drawn `planeOffset` above it.
void CCarShadowCaster::DrawShadow(const CVec4 *groundNormal, float height, float planeOffset)
{
    float twiceStrength = strength * 2.0f;
    float standingHeight = model->wheelScale;
    float darkness = MinF(1.0f, twiceStrength * (10.0f / 3.0f));
    float rise = height - standingHeight;               // from the wheel points on: the scale of the box
    float alpha = MinF(rise * 0.8f, 1.0f);
    alpha = 1.0f - alpha;
    if (alpha > 0.0f) {
        CMatrix m2;
        m2 = LookAt(*groundNormal, at);
        m2.row[3] = pos;
        m2.row[3].y -= height;
        {
        // must stay: the points through the local `c`, the wheel's position through the member
        SCarPartModel *c = model;
        CMoveSegment a;
        a.to = c->boxMin;
        a.to.y = 0.0f;
        a.from = c->boxMax;
        a.from.y = 0.0f;
        CMoveSegment b;
        b.to = a.to;
        b.from = a.from;
        b.to.z = model->wheelRest[model->numWheels - 2].row[3].z;
        b.from.z = c->wheelRest[1].row[3].z;
        rise = rise * krShadowGrowth + 1.0f;      // the shadow grows with the height above the ground...
        a.to = a.to * rise;
        a.from = a.from * rise;
        b.to = b.to * rise;
        b.from = b.from * rise;
        ShadowDrawSegments(&a, &b, &m2, alpha, darkness, planeOffset);   // ...and fades out as it rises
        }
    }
}
