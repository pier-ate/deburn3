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
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorytable.h"
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"
#include "physics/corona.h"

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
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

#define tw this
#undef tw
#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "world/worldstream.h"
#include "cg1/intersection.h"
#include "render/water.h"
#include <stdlib.h>
struct CModelBlurState;
struct SModelBlurLights;
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (0x1CC each, by view)
#define g_racePlayerRacer73BB8C IN_OBJECT(g_world, 0x12d18c, char (*)[])  // 0x0073BB8C (0x27E0 per view: the view's racer)
extern char g_blurSlotTable[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_blurSlotTable, 0, CModelBlurState *)  // 0x004D6C90
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 (g_playerFlows[n]+0xC20, stride 0xC50)
#include "core/vec4init.h"
extern SVec4Init g_axisXData;  // 0x004175F0 (1, 0, 0, 0)
#define g_axisX ((CVec4 &)g_axisXData)
extern SVec4Init g_axisYData;  // 0x00417600 (0, 1, 0, 0)
#define g_axisY ((CVec4 &)g_axisYData)
extern CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
extern SVec4Init g_glowVecsData[];  // 0x00417620 (glow colours red / amber / green, then origin offsets (0,0.5,0) (0,-0.5,0))
#define g_glowVecs ((CVec4 *)g_glowVecsData)
void SetupModelBlur(SModelBlurLights *s);                // 0x31690
void ResetBlurDeviceState();                             // 0x31800
void __stdcall DrawModelAtLod(CModelBlurState *state, CMatrix *placement, void *block, int lod);   // 0x303D0
#define TF(T, p, off) (*(T *)((char *)(p) + (off)))

// A drawn traffic car: sorted by distance (CompareByFloat4), then by model (CompareByKeyByte9).
struct STrafficDraw
{
    char          *d;                   // +0x00 the driver
    float          dist2;               // +0x04
    signed char    lod;                 // +0x08
    unsigned char  model;               // +0x09
    char           pad[2];
};
// A drawn flow car (16 bytes): sorted by distance, then by the dword at +0xC, which the game never writes.
struct SFlowDraw
{
    char          *car;                 // +0x00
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
// The batch the stream's blocks fill (AddStreamUnitToCache: which stream block a point lies in) and whether each block shows.
// It is the part of a CDriverBatch from +0x7D0 on.
struct SViewBatch
{
    CMatrix3       matrices[9];         // +0x7D0
    int            ids[9];              // +0x980
    unsigned char  vis[12];             // +0x9A4
    int            count;               // +0x9B0
};

// The draw lists sit in the 0x7D0 bytes in front of the batch, and the whole object is the CDriverBatch that the stream's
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
static __forceinline unsigned char StreamBlockShows(char *stream, int id)
{
    for (int j = 0; j < 0x11; j++) {
        if (TF(int, stream, 0xC4 + j * 4) == TF(int, stream, 0x17C + id * 4))
            return (TF(unsigned char, stream, 0x58 + j * 2) & 3) != 0;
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
static __forceinline void RenderTraffic_CarFx(char *car) { DrawCarLightGlow(&g_effectsManager, car, 0); }

// The frustum test of the view's sphere (+0x30, radius = model+0x14) into view+0x5B, and whether any wheel of the flag block
// shows 3. view = car+0x1360, flags = car+0x13E0.
void __stdcall PrepareTrafficView(char *view, char *flags);   // 0x314F0 (src/render/radialblur.cpp)

// The frustum test of a drawn car's view part (a traffic driver's starts at +0x70, a player car's at +0x1360): the
// sphere at +0x30 with the model's radius; the result is kept at +0x5B. The first lines of 0x314F0, expanded here.
static __forceinline unsigned char ViewVisible(char *view)
{
    CVec4 sphere;
    sphere.x = TF(float, view, 0x30);
    sphere.y = TF(float, view, 0x34);
    sphere.z = TF(float, view, 0x38);
    sphere.w = TF(float, TF(char *, view, 0x40), 0x14);
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)g_graphicsManager.m_viewFrustum);
    TF(unsigned char, view, 0x5B) = vis;
    return vis;
}

// A traffic LOD distance, scaled for the current view and squared.
static __forceinline float LodDist2(float lod)
{
    float d = lod;
    d *= TF(float, g_graphicsManager.m_currentView, 0x90);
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
void AddStreamUnitToCache(CB3TrafficVehicle *driver, int id, CDriverBatch *batch)
{
    CVec4 t;
    t.v = driver->m_matrix.row[0].v;
    CMatrix3 *dst = &batch->matrices[batch->count];
    CMatrix3 *tmp2 = dst;
    CVec4 *tmp0 = tmp2->row;
    dst->row[0].v = t.v;
    t.v = driver->m_matrix.row[1].v;
    dst->row[1].v = t.v;
    t.v = driver->m_matrix.row[2].v;
    tmp0[2].v = t.v;
    batch->ids[batch->count] = id;
    batch->count++;
}

// FUNCTION: 0x001a4490
// The id of the batch entry whose four edges all have the point on their inner side, or -1.
int FindStreamUnitAt(const float *pos, CDriverBatch *batch)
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

// Draws the traffic of one view:
// 1. which stream blocks show;
// 2. the traffic drivers near the view's racer: distance (unless the "very important" bit 4 of +0x174 is set), level of detail,
//    block, frustum, and not when the camera is inside the car (+0x17A bit 1);
// 3. the flow cars (g_flowCars: cars with a physics body, which a traffic car becomes once it has been hit);
// 4. sorted by distance and limited to 8 important ones, 32 cars and 32 flow cars, then lit and drawn with turned wheels;
// 5. the car lights, and the glows of the traffic lights.
// This form is fragile: the shared counter, the shared vectors and the statement order must stay.
// FUNCTION: 0x001a4710 ?RenderTraffic@@YGXPAVCB3TrafficSystem@@H@Z
void __stdcall RenderTraffic(CB3TrafficSystem *traffic, int view)
{
    char *tw = (char *)traffic;
    char *cam = TF(char *, g_graphicsManager.m_currentView, 0x68);
    CVec4 eye = TF(CVec4, cam, 0x30);
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (!*(int *)tw || !g_graphicsManager.m_trafficDrawOn)
        return;
    float lodDist2[2];                          // far, near
    // ONLY-MATCHING: the volatile reads.
    lodDist2[1] = LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodNear);
    lodDist2[0] = LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodFar);
    int racer = g_racePlayerRacer73BB8C[view * 0x27E0];

    SRenderFrame frame;
    SViewBatch &sb = frame.sb;
    SDrawList<STrafficDraw, 64> &list = frame.list;
    SDrawList<STrafficDraw, 16> &vip = frame.vip;
    SDrawList<SFlowDraw, 64> &flow = frame.flow;
    CDriverBatch *batch = (CDriverBatch *)&frame;
    sb.count = 0;
    list.n = 0; vip.n = 0; flow.n = 0;
    CWorldStream *stream = &g_worldStreams[view];
    g_worldStreams[view].ForEachB((CWorldStream::BlockFn)AddStreamUnitToCache, &frame);
    for (int i = 0; i < sb.count; i++) {
        unsigned char v;
        int id = sb.ids[i];
        if (!TF(char, stream, 0x44)) {
            v = 1;
        } else if (id == -1) {
            v = 0;
        } else {
            v = StreamBlockShows((char *)stream, id);
        }
        sb.vis[i] = v;
    }

    for (int k = 0; k < traffic->m_numInRange[racer]; k++) {
        char *d = (char *)traffic->m_drivers[traffic->m_racerFlag[racer][k]];
        unsigned char fl = TF(unsigned char, d, 0x174);
        if (!(fl & 1))
            continue;
        float dsq;
        float d2 = DistSq4(((CB3TrafficVehicle *)d)->m_matrix.row[3], eye, dsq);
        if (d2 > krCarRangeSq && !(fl & 4))
            continue;
        int lod = d2 > lodDist2[1] ? 0 : (d2 > lodDist2[0] ? 1 : 2);
        const float *at = &TF(float, d + 0x70, 0x30);
        if (fl & 4) {
            TF(signed char, d, 0xCA) = (signed char)FindStreamUnitAt(at, batch);
        } else {
            signed char s = (signed char)FindStreamUnitAt(at, batch);
            TF(signed char, d, 0xCA) = s;
            if (!BatchShows(sb, s))
                continue;
        }
        ViewVisible(d + 0x70);
        unsigned char vis = TF(unsigned char, d, 0xCB);
        if (!vis)
            continue;
        unsigned char inside = 0;
        if ((*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 4) && vis == 1) {
            float r = TF(float, TF(char *, d, 0xB0), 0x14);
            if (r * r > d2) {
                CMatrix m;
                m = ((CB3TrafficVehicle *)d)->m_matrix;
                NormaliseLook(&m);
                // The model's box. Must stay a struct: a CVec4[2] would call the array constructor.
                struct SModelBox { CVec4 hi, lo; } bb;
                CVec4 lp;
                const CVec4 *box = (const CVec4 *)(TF(char *, d, 0xB0) + 0xE80);
                bb.hi.v = box[0].v;
                bb.lo.v = box[1].v;
                lp = TransformPoint(m, eye);
                inside = lp.x >= bb.lo.x && lp.y >= bb.lo.y && lp.z >= bb.lo.z
                    && bb.hi.x >= lp.x && bb.hi.y >= lp.y && bb.hi.z >= lp.z;
            }
        }
        if (!inside) {
            if (TF(unsigned char, d, 0x174) & 4) {
                if (vip.n < 16) {
                    vip.e[vip.n].lod = lod;
                    vip.e[vip.n].d = d;
                    vip.e[vip.n].dist2 = d2;
                    vip.e[vip.n].model = TF(unsigned char, d, 0x176);
                    vip.n++;
                }
            } else {
                if (list.n < 64) {
                    list.e[list.n].lod = lod;
                    list.e[list.n].d = d;
                    list.e[list.n].dist2 = d2;
                    list.e[list.n].model = TF(unsigned char, d, 0x176);
                    list.n++;
                }
            }
            TF(unsigned char, d, 0x17A) &= 0xFD;
        } else {
            TF(unsigned char, d, 0x17A) |= 2;
        }
    }

    int i;                                      // one counter for this loop, the near-list model loop and the two effect loops
    for (i = 0; i < g_hudCarCount; i++) {
        char *car = (char *)g_flowCars[i];
        float dsq;
        float d2 = DistSq4(TF(CVec4, TF(char *, car, 0x204), 0x30), eye, dsq);
        if (d2 > krCarRangeSq)
            continue;
        int lod = d2 > lodDist2[1] ? 0 : (d2 > lodDist2[0] ? 1 : 2);
        signed char s = (signed char)FindStreamUnitAt(&TF(float, car, 0x1390), batch);
        TF(signed char, car, 0x13BA) = s;
        if (!BatchShows(sb, s))
            continue;
        PrepareTrafficView(car + 0x1360, car + 0x13E0);
        if (TF(char, car, 0x13BB) || TF(char, car, 0x2402)) {
            if (flow.n < 64) {
                flow.e[flow.n].lod = lod;
                flow.e[flow.n].car = car;
                flow.e[flow.n].dist2 = d2;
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

    char *cars[32];
    char *flowCars[32];
    signed char lods[32];
    signed char flowLods[32];
    for (int i = 0; i < n; i++) {
        char *d = list.e[i].d;
        cars[i] = d;
        lods[i] = list.e[i].lod;
        stream->SampleLight(TF(signed char, d, 0xCA), &TF(CVec4, d, 0xA0), (SLight *)(d + 0xCC),
                            TF(float, TF(char *, d, 0xB0), 0x14));
    }
    int nf = flow.n;
    int f = 0;
    if (nf > 0) {
        // ONLY-MATCHING: walks the list by its lod member.
        const int *lod = &flow.e[0].lod;
        do {
            flowCars[f] = ((const SFlowDraw *)((const char *)lod - offsetof(SFlowDraw, lod)))->car;
            flowLods[f] = (signed char)*lod;
            f++;
            lod = (const int *)((const char *)lod + sizeof(SFlowDraw));
        } while (f < nf);
    }

    SetupModelBlur((SModelBlurLights *)&g_modelBlurState);
    char *block = tw + 0x363C0;
    memset(block, 0, 0x410 * 4);
    for (i = n - 1; i >= 0; i--) {
        char *d = cars[i];
        char *model = TF(char *, tw, 0x343F0 + TF(unsigned char, d, 0x176) * 4);
        float inv = 1.0f / TF(float, model, 0x18);
        for (int j = 0; j < TF(signed char, model, 0xD); j++)
            TF(float, tw, 0x36890 + j * 4) = TF(float, model, 0x18);
        for (int j = 0; j < TF(signed char, model, 0xC); j++)
            TF(CMatrix, tw, 0x36540 + j * 0x40) = TF(CMatrix, model, 0xD00 + j * 0x40);
        CMatrix spinA, spinB, steer;
        spinA = AxisAlignedRotation(g_axisX, TF(float, d, 0x128));
        spinB = AxisAlignedRotation(g_axisX, 0.0f - TF(float, d, 0x128));
        steer = AxisAlignedRotation(g_axisY, 0.0f - TF(float, d, 0x130));
        for (int j = 0; j < TF(signed char, model, 0xD); j++) {
            TF(float, tw, 0x368A8 + j * 4) = TF(float, d, 0xC4) * inv;
            // Must stay stored once after the switch, not in each arm. The front wheels (0 and 1) also steer.
            CMatrix wheel;
            switch (j) {
            case 0:
                wheel = (spinA * steer) * TF(CMatrix, model, 0xB80);
                break;
            case 1:
                wheel = (spinB * steer) * TF(CMatrix, model, 0xBC0);
                break;
            default:
                if (j % 2 == 0)
                    wheel = spinA * TF(CMatrix, model, 0xB80 + j * 0x40);
                else
                    wheel = spinB * TF(CMatrix, model, 0xB80 + j * 0x40);
                break;
            }
            TF(CMatrix, tw, 0x363C0 + j * 0x40) = wheel;
        }
        TF(char, tw, 0x373E3) = 0;
        if (TF(signed char, model, 0x16C8) > 0)
            TF(char *, tw, 0x373E4) = TF(char *, model, 0x16C0) + TF(unsigned char, d, 0x171) * 0xC;
        else
            TF(char *, tw, 0x373E4) = 0;
        DrawModelAtLod(&g_modelBlurState, (CMatrix *)(d + 0x70), block, lods[i]);
    }
    for (int i = nf - 1; i >= 0; i--)
        DrawModelAtLod(&g_modelBlurState, (CMatrix *)(flowCars[i] + 0x1360), flowCars[i] + 0x13E0, flowLods[i]);
    ResetBlurDeviceState();

    for (i = 0; i < n; i++) {
        char *car = cars[i] + 0x70;             // the drawn frame; its effect flag is at +0x58
        if (TF(char, car, 0x58))
            RenderTraffic_CarFx(car);
    }
    for (i = nf - 1; i >= 0; i--) {
        char *car = flowCars[i] + 0x1360;
        if (TF(char, car, 0x58))
            RenderTraffic_CarFx(car);
    }

    CGlowModelRef *glow = (CGlowModelRef *)tw;
    CVec4 vel, origin;                          // shared by the two light loops
    for (int i = 0; i < TF(int, *(char **)tw, 0x38); i++) {
        char *light = tw + 0x117CC + i * 0x18;
        switch (TF(unsigned char, light, 0x14)) {
        case 0:
            vel = g_glowVecs[2];
            origin = g_glowVecs[4];
            break;
        case 2:
            vel = g_glowVecs[0];
            origin = g_glowVecs[3];
            break;
        default:
            vel = g_glowVecs[1];
            origin.v = _mm_setzero_ps();
            break;
        }
        for (int k = 0; k < TF(unsigned char, *(char **)light, 0x14); k++) {
            // ONLY-MATCHING: the point list by its own address, and both arms of ?: do the same. It is light->ids[k].
            unsigned char *ids = *(unsigned char **)light + 0x10;
            int at = k ? k : k;
            int idx = ids[at];
            if (!TF(char, tw, 0x363BA)) {
                CVec4 pu = glow->model->points[idx].up * -1.0f;
                CVec4 cr = Vec4Cross(up, pu);
                switch (TF(unsigned char, light, 0x14)) {
                case 0:
                    origin = cr * krHalfWidth;
                    break;
                case 2:
                    origin = cr * -0.5f;
                    break;
                }
            }
            glow->Streak(idx, &origin, &vel, (const CTrafficRacer *)cam);
        }
    }
    unsigned word = TF(unsigned, tw, 0x36320);
    int w = 0;
    vel = g_glowVecs[2];
    origin = g_glowVecs[4];
    unsigned bit = 1;
    for (int i = 0; i < TF(int, *(char **)tw, 0xB0); i++) {
        if (bit & ~word) {
            if (!TF(char, tw, 0x363BA)) {
                CVec4 pu = glow->model->points[i].up * -1.0f;
                origin = Vec4Cross(up, pu);
                origin *= krHalfWidth;
            }
            glow->Streak(i, &origin, &vel, (const CTrafficRacer *)cam);
        }
        if (bit < 0x7f000000) {
            bit <<= 1;
        } else {
            w++;
            bit = 1;
            word = ((unsigned *)(tw + 0x36320))[w];
        }
    }
}
// FUNCTION: 0x001a55d0
// The glow of one traffic light, larger with its distance from the camera (passed as `racer`). `vel` holds its colour.
// `model->points[i]` must stay written out twice.
void CGlowModelRef::Streak(int i, const CVec4 *origin, const CVec4 *vel, const CTrafficRacer *racer)
{
    CVec4 up = model->points[i].up * -1.0f;
    CVec4 pos = Vec4Add(model->points[i].pos, *origin);
    CVec4 diff = Vec4Sub(pos, racer->pos);
    float size = diff.NormaliseLength() * 0.004f + krMinStreakSize;
    FxGlowStreak(&diff, &up, (struct SFxGlowOwner *)g_corona, (const RwV3d *)&pos, vel, size);
}

SVec4Init g_axisXData(1.0f, 0.0f, 0.0f, 0.0f);           // 0x004175F0
SVec4Init g_axisYData(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00417600
SVec4Init g_unread417610(0.0f, 0.0f, 1.0f, 0.0f);        // 0x00417610 nothing reads it
SVec4Init g_glowVecsData[5] = {                          // 0x00417620
    SVec4Init(1.8f, 0.0f, 0.0f, 0.0f), SVec4Init(2.0f, 1.4f, 0.2f, 0.0f), SVec4Init(0.8f, 2.0f, 0.8f, 0.0f),
    SVec4Init(0.0f, 0.5f, 0.0f, 0.0f), SVec4Init(0.0f, -0.5f, 0.0f, 0.0f),
};
