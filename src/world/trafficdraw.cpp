// Drawing the traffic of one view (RenderTraffic): which cars show and in which detail, their wheels, lights and shadows of the
// view, and the glows of the traffic lights.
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
#include "core/rdataconst.h"
#include "world/trafficsystem.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
#include "game/gameobj.h"
#include "hud/playercars.h"
#include "vehicle/entitytable.h"
#include "fx/effectsmanager.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krHalfWidth           = 0.5f;
const float krMinStreakSize       = 1.5f;
const float krTrafficDrawDistance = 275.0f;

extern const float krCarRangeSq = krTrafficDrawDistance * krTrafficDrawDistance; // 0x0060E944 75625 275 m squared

extern struct CB3EffectsManager g_effectsManager;  // 0x005A9A00
#define g_corona IN_OBJECT(g_effectsManager, 0, char (*)[])  // 0x005A9A00
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
#include "core/matrix.h"
#include "core/maths.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "game/memoryblock.h"
#include "physics/vehiclestats.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

#include "world/trafficaxle.h"
#include "game/memoryblock.h"
#include "physics/vehiclestats.h"
#include "world/worldstream.h"
#include "cg1/intersection.h"
#include "render/viewrender.h"
#include <stdlib.h>
#include "cg1/viewcamera.h"
#include "physics/cardamage.h"
#include "vehicle/poolcar.h"
#include "vehicle/carfields.h"
struct SModelDrawState;
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (0x1CC each, by view)
#define g_viewRacerSlots IN_OBJECT(g_world, 0x12d18c, char (*)[])  // 0x0073BB8C (0x27E0 per view: the view's racer)
extern char g_modelDrawState[];  // 0x004D6C90
#define g_modelDrawVars IN_OBJECT(g_modelDrawState, 0, SModelDrawState *)  // 0x004D6C90
#include "race/playerflow.h"
#include "core/vec4init.h"
extern SVec4Init g_axisXData;  // 0x004175F0 (1, 0, 0, 0)
#define g_axisX ((CVec4 &)g_axisXData)
extern SVec4Init g_axisYData;  // 0x00417600 (0, 1, 0, 0)
#define g_axisY ((CVec4 &)g_axisYData)
extern CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
extern SVec4Init g_glowVecsData[];  // 0x00417620 (glow colours red / amber / green, then origin offsets (0,0.5,0) (0,-0.5,0))
#define g_glowVecs ((CVec4 *)g_glowVecsData)
void BeginVehicleRendering(SModelDrawState *state);     // 0x31690
void EndVehicleRendering();                             // 0x31800
void __stdcall DrawModelAtLod(SModelDrawState *state, SCarDefinition *car, SCarDamage *damage, int lod);   // 0x303D0

// A drawn traffic car: sorted by distance (CompareByFloat4), then by model (CompareByKeyByte9).
struct STrafficDraw
{
    CB3TrafficVehicle *d;               // +0x00
    float          dist2;               // +0x04
    signed char    lod;                 // +0x08
    unsigned char  model;               // +0x09
    char           pad[2];
};
// A drawn flow car (16 bytes): sorted by distance, then by the dword at +0xC, which the game never writes.
struct SFlowDraw
{
    CPoolCar      *car;                 // +0x00
    float          dist2;               // +0x04
    int            lod;                 // +0x08
    int            key;                 // +0x0C (uninitialised in the game)
};
// A draw list with its count. The count must stay behind the array in one struct.
template <class T, int N> struct SDrawList
{
    T              e[N];
    int            n;
};
// The batch the stream's blocks fill (AddBlockOutline: which stream block a point lies in) and whether each block shows.
// It is the part of a CBlockOutlines from +0x7D0 on.
struct SViewBatch
{
    CMatrix3       matrices[9];         // +0x7D0
    int            ids[9];              // +0x980
    unsigned char  vis[12];             // +0x9A4
    int            count;               // +0x9B0
};

// The draw lists sit in the 0x7D0 bytes in front of the batch, and the whole object is the CBlockOutlines that the stream's
// blocks fill.
struct SRenderFrame
{
    SDrawList<STrafficDraw, 64> list;       // +0x000 (count +0x300)
    SDrawList<STrafficDraw, 16> vip;        // +0x304 (count +0x3C4)
    SDrawList<SFlowDraw, 64>    flow;       // +0x3C8 (count +0x7C8)
    SViewBatch                  sb;         // +0x7D0
};

// Whether the batch entry with the id `s` shows; an absent one does not. Must stay a loop that returns from inside.
static __forceinline unsigned char BatchShows(const SViewBatch &sb, signed char s)
{
    for (int i = 0; i < sb.count; i++) {
        if (sb.ids[i] == s)
            return sb.vis[i];
    }
    return 0;
}

// Whether the stream block slot that holds entry `id` shows (flags & 3); an entry in no slot shows.
static __forceinline unsigned char StreamBlockShows(CWorldStream *stream, int id)
{
    for (int j = 0; j < kStreamLinks; j++) {
        if (stream->m_near[1][j] == stream->m_blocksB[id])
            return ((unsigned char)stream->m_visible[j] & 3) != 0;
    }
    return 1;
}

// The squared distance. `t` only holds the result; it must stay a variable of the caller.
static __forceinline float DistSq4(const CVec4 &a, const CVec4 &b, float &t)
{
    CVec4 d;
    d.v = _mm_sub_ps(a.v, b.v);
    __m128 sq = _mm_mul_ps(d.v, d.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    _mm_store_ss(&t, len);
    return t;
}

// ONLY-MATCHING: RenderTraffic has aligned locals, so it must call this function through a wrapper.
static __forceinline void RenderTraffic_CarFx(SCarDefinition *car) { DrawCarLightGlow(&g_effectsManager, car, 0); }

// The frustum test of a car, and whether a part or a wheel of it is gone.
void __stdcall PrepareTrafficView(SCarDefinition *car, SCarDamage *damage);   // 0x314F0 (src/render/carmeshdraw.cpp)

// The definition of a traffic driver's car lies in the driver itself, at its matrix.
#define DRIVER_DEF(d) ((SCarDefinition *)&(d)->m_matrix)

// The frustum test of a drawn car: the sphere around its model. The first lines of 0x314F0, expanded here.
static __forceinline unsigned char ViewVisible(SCarDefinition *def)
{
    CVec4 sphere;
    sphere.x = def->m.row[3].x;
    sphere.y = def->m.row[3].y;
    sphere.z = def->m.row[3].z;
    sphere.w = def->model->boundRadius;
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)g_graphicsManager.m_viewFrustum);
    def->visible = vis;
    return vis;
}

// A traffic LOD distance, scaled for the current view and squared.
static __forceinline float LodDist2(float lod)
{
    float d = lod;
    d *= ((SRenderView *)g_graphicsManager.m_currentView)->lodScale;
    return d * d;
}
#include "world/trafficjunction.h"
#include "core/startvalue.h"
#include "core/vec4init.h"
extern SVec4Init g_axisXData;
extern SVec4Init g_axisYData;
extern SVec4Init g_glowVecsData[5];

// FUNCTION: 0x001a4420
// Adds a stream block's outline (four edges, in rows) and its id to the batch; ForEachB calls it for each block.
// ONLY-MATCHING: tmp2 and tmp0 are second names for dst.
void AddBlockOutline(SStreamBlock *block, int id, CBlockOutlines *batch)
{
    CVec4 t;
    t.v = ((const CMatrix3 *)block->bounds)->row[0].v;
    CMatrix3 *dst = &batch->matrices[batch->count];
    CMatrix3 *tmp2 = dst;
    CVec4 *tmp0 = tmp2->row;
    dst->row[0].v = t.v;
    t.v = ((const CMatrix3 *)block->bounds)->row[1].v;
    dst->row[1].v = t.v;
    t.v = ((const CMatrix3 *)block->bounds)->row[2].v;
    tmp0[2].v = t.v;
    batch->ids[batch->count] = id;
    batch->count++;
}

// FUNCTION: 0x001a4490
// The id of the batch entry whose four edges all have the point on their inner side, or -1.
int FindBlockAt(const float *pos, CBlockOutlines *batch)
{
    int i = 0;
    if (batch->count > 0) {
        float x = pos[0];
        float z = pos[2];
        do {
            const CMatrix3 *m = &batch->matrices[i];
            CVec4 r;
            r.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(m->row[0].v, _mm_load1_ps(&x)),
                                        _mm_mul_ps(m->row[1].v, _mm_load1_ps(&z))), m->row[2].v);
            if (!(r.x < 0.0f) && !(r.y < 0.0f) && !(r.z < 0.0f) && !(r.w < 0.0f))
                return batch->ids[i];
            i++;
        } while (i < batch->count);
    }
    return -1;
}

// FUNCTION: 0x001a4540
// Rotation by `radians` about an axis-aligned unit axis (the cross terms of a general axis rotation are
// dropped, so `axis` must have a single non-zero component).
CMatrix AxisAlignedRotation(const CVec4 &axis, float radians)
{
    CVec4 sinCos;
    sinCos.x = Sin(radians);
    sinCos.y = Cos(radians);
    CVec4 angle = sinCos;
    float one = 1.0f;
    angle.y = one - angle.y;
    CVec4 diagonal = -axis;
    diagonal = diagonal + one;
    diagonal *= angle.y;
    CMatrix rotation;
    CVec4 axisSin = axis * angle.x;
    rotation.row[0].x = one - diagonal.x;
    rotation.row[0].y = axisSin.z;
    rotation.row[0].z = -axisSin.y;
    rotation.row[1].x = -axisSin.z;
    rotation.row[1].y = one - diagonal.y;
    rotation.row[1].z = axisSin.x;
    rotation.row[2].x = axisSin.y;
    rotation.row[2].y = -axisSin.x;
    rotation.row[2].z = one - diagonal.z;
    rotation.row[3].v = _mm_setzero_ps();
    return rotation;
}

// FUNCTION: 0x001a46b0
int CompareByFloat4(const void *a, const void *b)
{
    float x = ((const float *)a)[1];
    float y = ((const float *)b)[1];
    if (y > x)
        return -1;
    return 1;
}

// FUNCTION: 0x001a46d0
int CompareByKeyByte9(const void *a, const void *b)
{
    char x = ((const char *)a)[9];
    char y = ((const char *)b)[9];
    return (x >= y) ? 1 : -1;
}

// FUNCTION: 0x001a46f0
int CompareByKeyDword12(const void *a, const void *b)
{
    return ((const unsigned *)a)[3] < ((const unsigned *)b)[3] ? -1 : 1;
}

// The damage block that a driver's car is drawn with. Must stay a macro: a pointer to it would be kept in a register.
#define DRAW_POSE ((SCarDamage *)traffic->m_drawPose)

// Draws the traffic of one view:
// 1. which stream blocks show;
// 2. the traffic drivers near the view's racer: distance and block (neither is asked of the special types, TRAFFICFLAG_SPECIAL), level
//    of detail, frustum, and not when the camera is inside the car (bit 1 of m_placeFlags; only asked while the player's camera is
//    the one behind his car, CAMVIEW_BEHIND, and for a car that is partly in the picture);
// 3. the flow cars (g_crashedTraffic: cars with a physics body, which a traffic car becomes once it has been hit);
// 4. sorted by distance and limited to 32 cars, at most 8 of them special ones (`vip`), and 32 flow cars. The traffic cars are then lit
//    and drawn with turned wheels, the flow cars drawn as their physics left them;
// 5. the car lights, and the glows of the traffic lights.
// This form is fragile: the shared counter, the shared vectors and the statement order must stay.
// FUNCTION: 0x001a4710 ?RenderTraffic@@YGXPAVCB3TrafficSystem@@H@Z
void __stdcall RenderTraffic(CB3TrafficSystem *traffic, int view)
{
    const CViewTarget *cam = g_graphicsManager.m_currentView->m_target;
    CVec4 eye = cam->m_placement.pos;
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (!traffic->m_data || !g_graphicsManager.m_trafficDrawOn)
        return;
    float lodDist2[2];                          // near, far (squares): the finest model is level 2, the coarsest 0
    // ONLY-MATCHING: the volatile reads.
    lodDist2[1] = LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodFar);
    lodDist2[0] = LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodNear);
    int racer = g_viewRacerSlots[view * 0x27E0];

    SRenderFrame frame;
    SViewBatch &sb = frame.sb;
    SDrawList<STrafficDraw, 64> &list = frame.list;
    SDrawList<STrafficDraw, 16> &vip = frame.vip;
    SDrawList<SFlowDraw, 64> &flow = frame.flow;
    CBlockOutlines *batch = (CBlockOutlines *)&frame;
    sb.count = 0;
    list.n = 0; vip.n = 0; flow.n = 0;
    CWorldStream *stream = &g_worldStreams[view];
    g_worldStreams[view].ForEachB((CWorldStream::BlockFn)AddBlockOutline, &frame);
    for (int i = 0; i < sb.count; i++) {
        unsigned char shows;
        int id = sb.ids[i];
        if (!stream->m_ringsLoaded) {
            shows = 1;
        } else if (id == -1) {
            shows = 0;
        } else {
            shows = StreamBlockShows(stream, id);
        }
        sb.vis[i] = shows;
    }

    for (int k = 0; k < traffic->m_numInRange[racer]; k++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)traffic->m_drivers[traffic->m_inRangeIndices[racer][k]];
        unsigned char flags = driver->m_flags;
        if (!(flags & TRAFFICFLAG_USED))
            continue;
        float distSqOut;
        float distSq = DistSq4(driver->m_matrix.row[3], eye, distSqOut);
        if (distSq > krCarRangeSq && !(flags & TRAFFICFLAG_SPECIAL))
            continue;
        int lod = distSq > lodDist2[1] ? 0 : (distSq > lodDist2[0] ? 1 : 2);
        const float *at = &driver->m_matrix.row[3].x;
        if (flags & TRAFFICFLAG_SPECIAL) {
            driver->m_streamSection = (signed char)FindBlockAt(at, batch);
        } else {
            signed char block = (signed char)FindBlockAt(at, batch);
            driver->m_streamSection = block;
            if (!BatchShows(sb, block))
                continue;
        }
        ViewVisible(DRIVER_DEF(driver));
        unsigned char vis = driver->m_visible;
        if (!vis)
            continue;
        unsigned char inside = 0;
        if ((g_playerFlows[view].m_flags & 4) && vis == SPHERETEST_CROSSING) {
            float radius = DRIVER_DEF(driver)->model->boundRadius;
            if (radius * radius > distSq) {
                CMatrix toCar;
                toCar = driver->m_matrix;
                InvertRigid(&toCar);
                // The model's box. Must stay a struct: a CVec4[2] would call the array constructor.
                struct SModelBox { CVec4 hi, lo; } bb;
                CVec4 localEye;
                const CVec4 *box = &driver->m_body->boxMax;
                bb.hi.v = box[0].v;
                bb.lo.v = box[1].v;
                localEye = TransformPoint(toCar, eye);
                inside = localEye.x >= bb.lo.x && localEye.y >= bb.lo.y && localEye.z >= bb.lo.z
                    && bb.hi.x >= localEye.x && bb.hi.y >= localEye.y && bb.hi.z >= localEye.z;
            }
        }
        if (!inside) {
            if (driver->m_flags & TRAFFICFLAG_SPECIAL) {
                if (vip.n < 16) {
                    vip.e[vip.n].lod = lod;
                    vip.e[vip.n].d = driver;
                    vip.e[vip.n].dist2 = distSq;
                    vip.e[vip.n].model = driver->m_modelIndex;
                    vip.n++;
                }
            } else {
                if (list.n < 64) {
                    list.e[list.n].lod = lod;
                    list.e[list.n].d = driver;
                    list.e[list.n].dist2 = distSq;
                    list.e[list.n].model = driver->m_modelIndex;
                    list.n++;
                }
            }
            driver->m_placeFlags &= 0xFD;
        } else {
            driver->m_placeFlags |= 2;
        }
    }

    int i;                                      // one counter for this loop, the near-list model loop and the two effect loops
    for (i = 0; i < g_numCrashedTraffic; i++) {
        CPoolCar *car = (CPoolCar *)g_crashedTraffic[i];
        float distSqOut;
        float distSq = DistSq4(((CCarFieldsAfter<CCarVtbl> *)car)->m_matrix->row[3], eye, distSqOut);
        if (distSq > krCarRangeSq)
            continue;
        int lod = distSq > lodDist2[1] ? 0 : (distSq > lodDist2[0] ? 1 : 2);
        signed char block = (signed char)FindBlockAt(&car->m_ownDef.m.row[3].x, batch);
        car->m_ownDef.streamSection = block;
        if (!BatchShows(sb, block))
            continue;
        PrepareTrafficView(&car->m_ownDef, &car->m_ownDamage);
        if (car->m_ownDef.visible || car->m_ownDamage.somethingGone) {
            if (flow.n < 64) {
                flow.e[flow.n].lod = lod;
                flow.e[flow.n].car = car;
                flow.e[flow.n].dist2 = distSq;
                flow.n++;
            }
        }
    }

    qsort(vip.e, vip.n, sizeof(STrafficDraw), CompareByFloat4);
    qsort(list.e, list.n, sizeof(STrafficDraw), CompareByFloat4);
    qsort(flow.e, flow.n, sizeof(SFlowDraw), CompareByFloat4);
    if (vip.n > 8)
        vip.n = 8;
    if (list.n > 32 - vip.n)
        list.n = 32 - vip.n;
    if (flow.n > 32)
        flow.n = 32;
    for (int k = 0; k < vip.n; k++)
        list.e[list.n + k] = vip.e[k];
    list.n += vip.n;
    qsort(list.e, list.n, sizeof(STrafficDraw), CompareByKeyByte9);
    qsort(flow.e, flow.n, sizeof(SFlowDraw), CompareByKeyDword12);
    int n = list.n;

    CB3TrafficVehicle *cars[32];
    CPoolCar *flowCars[32];
    signed char lods[32];
    signed char flowLods[32];
    for (int i = 0; i < n; i++) {
        CB3TrafficVehicle *driver = list.e[i].d;
        cars[i] = driver;
        lods[i] = list.e[i].lod;
        stream->SampleLight(driver->m_streamSection, &driver->m_matrix.row[3], (SLight *)driver->m_light,
                            DRIVER_DEF(driver)->model->boundRadius);
    }
    int nf = flow.n;
    int flowIndex = 0;
    if (nf > 0) {
        // ONLY-MATCHING: walks the list by its lod member.
        const int *lod = &flow.e[0].lod;
        do {
            flowCars[flowIndex] = ((const SFlowDraw *)((const char *)lod - offsetof(SFlowDraw, lod)))->car;
            flowLods[flowIndex] = (signed char)*lod;
            flowIndex++;
            lod = (const int *)((const char *)lod + sizeof(SFlowDraw));
        } while (flowIndex < nf);
    }

    BeginVehicleRendering(&g_modelDrawVars);
    SCarDamage *pose = DRAW_POSE;
    memset(pose, 0, 0x410 * 4);
    for (i = n - 1; i >= 0; i--) {
        CB3TrafficVehicle *driver = cars[i];
        const SCarPartModel *model = (const SCarPartModel *)traffic->m_models[driver->m_modelIndex];
        float inv = 1.0f / model->wheelScale;
        for (int j = 0; j < model->numWheels; j++)
            DRAW_POSE->wheelRadius[j] = model->wheelScale;
        for (int j = 0; j < model->numParts; j++)
            DRAW_POSE->partBase[j] = model->partBase[j];
        CMatrix spinA, spinB, steer;
        spinA = AxisAlignedRotation(g_axisX, driver->m_wheelAngle);
        spinB = AxisAlignedRotation(g_axisX, 0.0f - driver->m_wheelAngle);
        steer = AxisAlignedRotation(g_axisY, 0.0f - driver->m_steerSin);
        for (int j = 0; j < model->numWheels; j++) {
            DRAW_POSE->wheelSpinRate[j] = driver->m_speed * inv;
            // Must stay stored once after the switch, not in each arm. The front wheels also steer.
            CMatrix wheel;
            switch (j) {
            case CARWHEEL_FRONT_RIGHT:
                wheel = (spinA * steer) * model->wheelRest[CARWHEEL_FRONT_RIGHT];
                break;
            case CARWHEEL_FRONT_LEFT:
                wheel = (spinB * steer) * model->wheelRest[CARWHEEL_FRONT_LEFT];
                break;
            default:
                if (j % 2 == 0)
                    wheel = spinA * model->wheelRest[j];
                else
                    wheel = spinB * model->wheelRest[j];
                break;
            }
            DRAW_POSE->wheelMatrix[j] = wheel;
        }
        DRAW_POSE->payloadDropped = 0;
        if (model->numPayloads > 0)
            DRAW_POSE->payload = &model->payloads[driver->m_payload];
        else
            DRAW_POSE->payload = 0;
        DrawModelAtLod(&g_modelDrawVars, DRIVER_DEF(driver), pose, lods[i]);
    }
    for (int i = nf - 1; i >= 0; i--)
        DrawModelAtLod(&g_modelDrawVars, &flowCars[i]->m_ownDef, &flowCars[i]->m_ownDamage, flowLods[i]);
    EndVehicleRendering();

    for (i = 0; i < n; i++) {
        SCarDefinition *car = DRIVER_DEF(cars[i]);
        if (car->lights)
            RenderTraffic_CarFx(car);
    }
    for (i = nf - 1; i >= 0; i--) {
        SCarDefinition *car = &flowCars[i]->m_ownDef;
        if (car->lights)
            RenderTraffic_CarFx(car);
    }

    CB3TrafficSystem *glow = traffic;
    CVec4 colour, offset;                       // shared by the two light loops; offset: from the light's middle to the lamp that is lit
    for (int i = 0; i < traffic->m_data->numLights; i++) {
        const CTrafficLight *light = &traffic->m_lights[i];
        switch (light->m_phase) {
        case LIGHTPHASE_GREEN:
            colour = g_glowVecs[2];
            offset = g_glowVecs[4];
            break;
        case LIGHTPHASE_RED:
            colour = g_glowVecs[0];
            offset = g_glowVecs[3];
            break;
        default:
            colour = g_glowVecs[1];
            offset.v = _mm_setzero_ps();
            break;
        }
        for (int k = 0; k < light->m_lanes->numGlows; k++) {
            // ONLY-MATCHING: the list by its own address, and both arms of ?: do the same. It is m_lanes->glows[k].
            const unsigned char *ids = light->m_lanes->glows;
            int at = k ? k : k;
            int idx = ids[at];
            // Where traffic drives on the left the lamps lie side by side, green on the driver's left, red on his right.
            if (!traffic->m_crossingSide) {
                CVec4 away = glow->m_data->glowPoints[idx].facing * -1.0f;
                CVec4 left = Vec4Cross(up, away);
                switch (light->m_phase) {
                case LIGHTPHASE_GREEN:
                    offset = left * krHalfWidth;
                    break;
                case LIGHTPHASE_RED:
                    offset = left * -0.5f;
                    break;
                }
            }
            glow->DrawLightGlow(idx, &offset, &colour, (const CTrafficRacer *)cam);
        }
    }
    // The lights that nothing controls always show green.
    unsigned word = traffic->m_controlledGlows[0];
    int wordIndex = 0;
    colour = g_glowVecs[2];
    offset = g_glowVecs[4];
    unsigned bit = 1;
    for (int i = 0; i < traffic->m_data->numGlows; i++) {
        if (bit & ~word) {
            if (!traffic->m_crossingSide) {
                CVec4 away = glow->m_data->glowPoints[i].facing * -1.0f;
                offset = Vec4Cross(up, away);
                offset *= krHalfWidth;
            }
            glow->DrawLightGlow(i, &offset, &colour, (const CTrafficRacer *)cam);
        }
        if (bit < 0x7f000000) {
            bit <<= 1;
        } else {
            wordIndex++;
            bit = 1;
            word = traffic->m_controlledGlows[wordIndex];
        }
    }
}
// FUNCTION: 0x001a55d0
// The glow of one lamp of a traffic light, larger with its distance from the camera (which is passed as `racer`); seen only from the
// side it shines to.
// `m_data->glowPoints[i]` must stay written out twice.
void CB3TrafficSystem::DrawLightGlow(int i, const CVec4 *offset, const CVec4 *colour, const CTrafficRacer *racer)
{
    CVec4 away = m_data->glowPoints[i].facing * -1.0f;
    CVec4 pos = Vec4Add(m_data->glowPoints[i].pos, *offset);
    CVec4 diff = Vec4Sub(pos, racer->pos);
    float size = diff.NormaliseLength() * 0.004f + krMinStreakSize;
    FxGlowStreak(&diff, &away, (struct SFxGlowOwner *)g_corona, (const RwV3d *)&pos, colour, size);
}

SVec4Init g_axisXData(1.0f, 0.0f, 0.0f, 0.0f);           // 0x004175F0
SVec4Init g_axisYData(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00417600
SVec4Init g_axisZData(0.0f, 0.0f, 1.0f, 0.0f);        // 0x00417610 nothing reads it
SVec4Init g_glowVecsData[5] = {                          // 0x00417620
    SVec4Init(1.8f, 0.0f, 0.0f, 0.0f), SVec4Init(2.0f, 1.4f, 0.2f, 0.0f), SVec4Init(0.8f, 2.0f, 0.8f, 0.0f),
    SVec4Init(0.0f, 0.5f, 0.0f, 0.0f), SVec4Init(0.0f, -0.5f, 0.0f, 0.0f),
};
