// Helpers of the cameras: tuning values registered with the ValueDB, loading of the keyframe clips (intro, aftermath, replay),
// keeping a camera out of the scenery, the road under a camera (its "cross line"), walking along the road graph, and smooth
// Hermite paths.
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
#include <xmmintrin.h>
#include "core/rdataconst.h"
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"
#include "camera/orbitcamera.h"
#include "camera/followcamera.h"
#include "camera/roadsidecamera.h"
#include "race/flowrecord.h"
#include "world/trafficsystem.h"
#include "traffic/trafficcar.h"
#include "render/viewrender.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/b3game.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "input/options.h"
#include "vehicle/surfacetypes.h"
#include <stdio.h>

extern const char kCameraCfgDir[] = "../Export/ValueDB/Camera/";    // 0x003A15DC

int FindCrashEventIndex(CgsID id);         // 0x00157720 (include/assets/progressiondata.h)
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30 (include/frontend/online/lobbypage.h)
extern int g_cameraBuffer;          // 0x0047A134
#define g_trackDataTables IN_OBJECT(g_world, 0x12b764, int (*)[10])  // 0x0073A164
void ReleaseSlot(unsigned __int64 id);

extern float g_camDeadZoneSide;             // 0x003F7228 (0.2)
extern float g_camDeadZoneUp;              // 0x003F722C (0.3)

static __forceinline CVec4 DivSplat(const CVec4 &v, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(v.v, _mm_load1_ps(&t));
    return r;
}

// FUNCTION: 0x00160690
// The camera tuning slot of car `id`: the one it has, else a free one with default values, else 0 (there are two).
CCarCameraTuning *AcquireSlot(unsigned __int64 id)
{
    CRaceCamData *cam = (CRaceCamData *)g_cameraBuffer;
    CCarCameraTuning *a = &cam->m_slots[0];
    CCarCameraTuning *b = &cam->m_slots[1];
    if (a->m_id == id)
        return a;
    if (b->m_id == id)
        return b;
    CCarCameraTuning *s;
    if (a->m_id == 0)
        s = a;
    else if (b->m_id == 0)
        s = b;
    else
        return 0;
    s->m_id = id;
    InitSlot(s);
    return s;
}

// FUNCTION: 0x00160710
void ReleaseSlot(unsigned __int64 id)
{
    CRaceCamData *cam = (CRaceCamData *)g_cameraBuffer;
    CCarCameraTuning *a = &cam->m_slots[0];
    CCarCameraTuning *b = &cam->m_slots[1];
    if (a->m_id == id) {
        a->m_id = 0;
        ClearSlot(a);
        return;
    }
    if (b->m_id == id) {
        b->m_id = 0;
        ClearSlot(b);
    }
}


// FUNCTION: 0x00160790
// Builds "../Export/ValueDB/Camera/<id>.cfg" into the slot.
void BuildSlotPath(CCarCameraTuning *s)
{
    char name[CGSID_MAX_CHARS + 1];
    CgsIDToString(s->m_id, name);
    for (char *p = name + CGSID_MAX_CHARS - 1; *p == ' ' && p >= name; p--)
        *p = 0;
    char *path = s->m_path;
    const char *src = kCameraCfgDir;
    char *dst = path;
    while ((*dst++ = *src++) != 0)
        ;
    dst--;
    strcat(path, name);
    strcat(path, ".cfg");
}

// Registers a vector variable (the inlined CValueRegistry::Register + entry set-up; type 5).
static __forceinline CValueEntry *RegisterVector(const char *name, const char *group, float *var, const char *cfg)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_VECTOR;
    e->var = var;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
    return e;
}

// FUNCTION: 0x00160840
// Sets the slot's default camera offsets and registers them with the ValueDB (cfg = the slot's path).
void InitSlot(CCarCameraTuning *s)
{
    BuildSlotPath(s);
    float *f = (float *)s;
    const char *cfg = s->m_path;
    {
        float *bumper = s->m_bumper;
        bumper[1] = bumper[0] = 0.0f;
        bumper[2] = 0.0f;
        f[16] = 0.0f; f[17] = 0.0f; f[18] = 0.0f;
        RegisterVector("Camera Offset", "Camera/Bumper/", bumper, cfg);
    }
    float *look = s->m_lookBack;
    // ONLY-MATCHING: chained stores through a second copy of the pointer, so that they come before the call's arguments.
    float *look0 = look;
    look[1] = look0[0] = 0.0f;
    f[4] = look[2] = 0.0f;
    f[5] = 0.0f; f[6] = 0.0f;
    RegisterVector("Camera Offset", "Camera/Look Back/", look, cfg);
    float *camOff = s->m_follow;
    camOff[0] = 0.0f; camOff[1] = kPoint95; camOff[2] = -6.8f;
    float *focus = s->m_followFocus;
    focus[0] = 0.0f; focus[1] = kPoint35; focus[2] = 2.0f;
    float *spring = s->m_followSpring;
    spring[0] = kPoint06; spring[1] = kTenth; spring[2] = 5.0f;
    float *down = &s->m_followAngle;
    *down = 1.8f;                                       // 0x003B03EC
    RegisterVector("Camera Offset", "Camera/Follow/", camOff, cfg);
    RegisterVector("Focus Offset", "Camera/Follow/", focus, cfg);
    RegisterVector("Spring Coeff", "Camera/Follow/", spring, cfg);
    g_valueDB->m_registry.RegisterFloat("Down Angle", "Camera/Follow/", down, cfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x00160ad0
// Drops the slot's six registered values.
void ClearSlot(CCarCameraTuning *s)
{
    UnregisterValue(s->m_bumper);
    UnregisterValue(s->m_lookBack);
    UnregisterValue(s->m_follow);
    UnregisterValue(s->m_followFocus);
    UnregisterValue(s->m_followSpring);
    UnregisterValue(&s->m_followAngle);
}

// InitCamTuning must set its effect vectors through this, not with plain stores.
static __forceinline void SetVec3(float *v, float x, float y, float z)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

// FUNCTION: 0x00160b90
// Sets the crash / burnout / shunt / shunted / slam / shake camera-effect spring defaults of the tuning
// block `p` and registers each vector (and the two safe-fov floats) with the ValueDB, cfg = the
// block's own path (+0x240, "../Export/ValueDB/Camera/Camera.cfg").
void InitCamTuning(char *p)
{
    float *f = (float *)p;
    char *cfg = p + 0x240;
    const char *src = kCameraCfgDir;
    char *dst = cfg;
    while ((*dst++ = *src++) != 0)
        ;
    strcat(cfg, "Camera.cfg");
    float *spring = f;
    spring[0] = 15.0f;
    spring[1] = 15.0f;
    spring[2] = 15.0f;
    float *damping = &f[4];
    damping[0] = 10.0f;
    damping[1] = 10.0f;
    damping[2] = 10.0f;
    f[8] = kTenth;
    f[9] = 0.5f;
    RegisterVector("Spring Coeff", "Crash/HandyCam/", spring, cfg);
    RegisterVector("Damping", "Crash/HandyCam/", damping, cfg);
    g_valueDB->m_registry.RegisterFloat("Safe FOV Horiz", "Crash/HandyCam/", &f[8], cfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Safe FOV Vert", "Crash/HandyCam/", &f[9], cfg, 0.0f, 0.0f, 0, 0);
    float *burnoutSpring = &f[12];
    SetVec3(burnoutSpring, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[16], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[20], 0.0f, 0.0f, 50.0f);
    SetVec3(&f[24], 150.0f, 150.0f, 150.0f);
    SetVec3(&f[28], 1.0f, 1.0f, 1.0f);
    SetVec3(&f[32], 0.0f, 0.0f, 0.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Burnout/Position/", burnoutSpring, cfg);
    RegisterVector("Damping", "InGame/Effect/Burnout/Position/", &f[16], cfg);
    RegisterVector("Force", "InGame/Effect/Burnout/Position/", &f[20], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Burnout/Angular/", &f[24], cfg);
    RegisterVector("Damping", "InGame/Effect/Burnout/Angular/", &f[28], cfg);
    RegisterVector("Force", "InGame/Effect/Burnout/Angular/", &f[32], cfg);
    float *shuntSpring = &f[36];
    SetVec3(shuntSpring, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[40], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[44], 0.0f, 0.0f, 20.0f);
    SetVec3(&f[48], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[52], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[56], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunt/Position/", shuntSpring, cfg);
    RegisterVector("Damping", "InGame/Effect/Shunt/Position/", &f[40], cfg);
    RegisterVector("Force", "InGame/Effect/Shunt/Position/", &f[44], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunt/Angular/", &f[48], cfg);
    RegisterVector("Damping", "InGame/Effect/Shunt/Angular/", &f[52], cfg);
    RegisterVector("Force", "InGame/Effect/Shunt/Angular/", &f[56], cfg);
    float *shuntedSpring = &f[60];
    SetVec3(shuntedSpring, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[64], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[68], 0.0f, 0.0f, -20.0f);
    SetVec3(&f[72], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[76], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[80], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunted/Position/", shuntedSpring, cfg);
    RegisterVector("Damping", "InGame/Effect/Shunted/Position/", &f[64], cfg);
    RegisterVector("Force", "InGame/Effect/Shunted/Position/", &f[68], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunted/Angular/", &f[72], cfg);
    RegisterVector("Damping", "InGame/Effect/Shunted/Angular/", &f[76], cfg);
    RegisterVector("Force", "InGame/Effect/Shunted/Angular/", &f[80], cfg);
    float *slamSpring = &f[84];
    SetVec3(slamSpring, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[88], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[92], 0.0f, 0.0f, 0.0f);
    SetVec3(&f[96], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[100], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[104], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Slam/Position/", slamSpring, cfg);
    RegisterVector("Damping", "InGame/Effect/Slam/Position/", &f[88], cfg);
    RegisterVector("Force", "InGame/Effect/Slam/Position/", &f[92], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Slam/Angular/", &f[96], cfg);
    RegisterVector("Damping", "InGame/Effect/Slam/Angular/", &f[100], cfg);
    RegisterVector("Force", "InGame/Effect/Slam/Angular/", &f[104], cfg);
    float *shakeSpring = &f[108];
    SetVec3(shakeSpring, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[112], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[116], 0.0f, 0.0f, 0.0f);
    SetVec3(&f[120], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[124], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[128], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Shake/Position/", shakeSpring, cfg);
    RegisterVector("Damping", "InGame/Effect/Shake/Position/", &f[112], cfg);
    RegisterVector("Force", "InGame/Effect/Shake/Position/", &f[116], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Shake/Angular/", &f[120], cfg);
    RegisterVector("Damping", "InGame/Effect/Shake/Angular/", &f[124], cfg);
    RegisterVector("Force", "InGame/Effect/Shake/Angular/", &f[128], cfg);
}

// FUNCTION: 0x00161990
// Drops every ValueDB registration of the camera tuning block (34 variables, called from CB3World::Release).
void UnregisterCamTuning(char *p)
{
    UnregisterValue(p + 0x30);
    UnregisterValue(p + 0x40);
    UnregisterValue(p + 0x50);
    UnregisterValue(p + 0x60);
    UnregisterValue(p + 0x70);
    UnregisterValue(p + 0x80);
    UnregisterValue(p + 0x90);
    UnregisterValue(p + 0xA0);
    UnregisterValue(p + 0xB0);
    UnregisterValue(p + 0xC0);
    UnregisterValue(p + 0xD0);
    UnregisterValue(p + 0xE0);
    UnregisterValue(p + 0xF0);
    UnregisterValue(p + 0x100);
    UnregisterValue(p + 0x110);
    UnregisterValue(p + 0x120);
    UnregisterValue(p + 0x130);
    UnregisterValue(p + 0x140);
    UnregisterValue(p + 0x150);
    UnregisterValue(p + 0x160);
    UnregisterValue(p + 0x170);
    UnregisterValue(p + 0x180);
    UnregisterValue(p + 0x190);
    UnregisterValue(p + 0x1A0);
    UnregisterValue(p + 0x1B0);
    UnregisterValue(p + 0x1C0);
    UnregisterValue(p + 0x1D0);
    UnregisterValue(p + 0x1E0);
    UnregisterValue(p + 0x1F0);
    UnregisterValue(p + 0x200);
    UnregisterValue(p);
    UnregisterValue(p + 0x10);
    UnregisterValue(p + 0x20);
    UnregisterValue(p + 0x24);
}

// An entry in the directory at the start of a .kfs file: the camera move that belongs to an event, where it lies and its size.
struct CKfsRec { CgsID id; int size; int offset; };

// The work of the loader's current state. Must stay an inline helper.
static __forceinline int KfsRunState(CB3CameraEditor *ld, void *buf, int mode)
{
    char path[64];
    char name[16];
    switch (ld->m_state) {
    case KFSSTATE_OPEN: {
        if (mode == KFS_INTRO)
            memcpy(path, "Data\\Intro.kfs", 15);
        else if (mode == KFS_AFTER)
            memcpy(path, "Data\\After.kfs", 15);
        else
            memcpy(path, "Data\\Replay.kfs", 16);
        ld->m_file = g_fileDevice->OpenFile(path, FILEOPEN_READ | FILEOPEN_ASYNC);
        ld->m_state = KFSSTATE_READ_DIRECTORY;
        break;
    }
    case KFSSTATE_READ_DIRECTORY:
        if (!ld->m_file) {
            ld->m_state = KFSSTATE_OPEN;
            return KFS_NONE;
        }
        ld->m_file->Read(buf, 0x800);
        ld->m_state = KFSSTATE_FIND;
        break;
    case KFSSTATE_FIND: {
        const CKfsRec *rec = (const CKfsRec *)((int *)buf + 2);
        int count = ((const int *)rec)[-2];     // the record count stands in the 8 bytes in front of the records
        CgsID id;                               // the crash event by its number, another event, or the track
        if (mode == KFS_AFTER) {
            sprintf(name, "%012d", FindCrashEventIndex(g_tourEvent) + 1);
            id = CgsIDFromString(name);
        } else if (mode == KFS_INTRO) {
            id = g_tourEvent;
        } else {
            id = *(CgsID *)&g_raceState.trackIdLo;
        }
        bool found = false;
        int i;
        for (i = 0; i < count; i++) {
            if (id == rec[i].id) {
                found = true;
                break;
            }
        }
        if (!found) {
            memset(buf, 0, 0x800);
            ld->m_file->Close();
            ld->m_file = 0;
            ld->m_state = KFSSTATE_OPEN;
            return KFS_NONE;
        }
        // ONLY-MATCHING: equal arms, for the choice of registers; no test is left in the code
        ld->m_file->Seek(i < count ? rec[i].offset : rec[i].offset, 1);
        ld->m_size = rec[i].size;
        ld->m_state = KFSSTATE_READ_CLIP;
        return KFS_WORKING;
    }
    case KFSSTATE_READ_CLIP:
        ld->m_file->Read(buf, ld->m_size);
        ld->m_state = KFSSTATE_CLOSE;
        break;
    case KFSSTATE_CLOSE:
        ld->m_file->Close();
        ld->m_file = 0;
        ld->m_state = KFSSTATE_OPEN;
        return KFS_LOADED;
    }
    return KFS_WORKING;
}

// FUNCTION: 0x00161de0
// One step of the loading of a camera move, a call per frame: opens the file, reads its 0x800-byte directory into buf, finds the
// record that belongs to the event or the track, and reads the clip over the directory.
int __stdcall KfsLoadStep(CB3CameraEditor *ld, void *buf, int mode)
{
    CONV_STACK_ASM(ld);
    if (ld->m_file) {
        switch (ld->m_file->Poll()) {
        case FILESTATE_ERROR:
            ld->m_state = KFSSTATE_OPEN;
            return KFS_NONE;
        case FILESTATE_CLOSED:
        case FILESTATE_BUSY:
            return KFS_WORKING;
        }
    }
    return KfsRunState(ld, buf, mode);
}

#include "core/vec4init.h"
extern CVec4F g_hermiteK[4];            // 0x00414B00 the Hermite basis

// FUNCTION: 0x00162070
// A general 4x4 product k * g (k a row-major float[16], g a matrix); the Hermite basis is `k`, the
// block at 0x414B00. The terms are summed (p0 + p1) + p2 + p3.
CMatrix __stdcall HermiteBasis(const CMatrix *g, const float *k)
{
    CONV_STACK(k);
    CMatrix r;
    r.row[0] = Vec4Add(Vec4Add(Vec4Add(g->row[0] * k[0], g->row[1] * k[1]), g->row[2] * k[2]), g->row[3] * k[3]);
    r.row[1] = Vec4Add(Vec4Add(Vec4Add(g->row[0] * k[4], g->row[1] * k[5]), g->row[2] * k[6]), g->row[3] * k[7]);
    r.row[2] = Vec4Add(Vec4Add(Vec4Add(g->row[0] * k[8], g->row[1] * k[9]), g->row[2] * k[10]), g->row[3] * k[11]);
    r.row[3] = Vec4Add(Vec4Add(Vec4Add(g->row[0] * k[12], g->row[1] * k[13]), g->row[2] * k[14]), g->row[3] * k[15]);
    return r;
}

// FUNCTION: 0x001622c0
// v (x, y, z, w) times the matrix. Must stay `extern inline`: its callers then assume that it changes every XMM register,
// as in the game (0x1C09E0).
extern inline __declspec(noinline) CVec4 TransformVec4(const CMatrix *m, const float *v)
{
    __m128 row0 = m->row[0].v, row1 = m->row[1].v, row2 = m->row[2].v, row3 = m->row[3].v;
    float x = v[0], y = v[1], z = v[2], w = v[3];
    row3 = _mm_mul_ps(row3, _mm_load1_ps(&w));
    row2 = _mm_mul_ps(row2, _mm_load1_ps(&z));
    row1 = _mm_mul_ps(row1, _mm_load1_ps(&y));
    row0 = _mm_mul_ps(row0, _mm_load1_ps(&x));
    CVec4 out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(row0, row1), row2), row3);
    return out;
}

// FUNCTION: 0x00162350 ?RecipExtent@CMoveSegment@@QBE?AUCVec4@@XZ
// Per-axis reciprocal of the segment's extent (to - from); a near-zero extent gives FLT_MAX. Must stay a member (calls at
// 0x1AFA8C, 0x1AFD91) and `extern inline` (for its callers 0x1AF980, 0x1AFC90, as TransformVec4).
extern inline __declspec(noinline) CVec4 CMoveSegment::RecipExtent() const
{
    CVec4 d = Vec4Sub(to, from);
    CVec4 r;
    if (Abs(d.x) <= kNearZero) r.x = 3.402823466e+38f; else r.x = 1.0f / d.x;
    if (Abs(d.y) <= kNearZero) r.y = 3.402823466e+38f; else r.y = 1.0f / d.y;
    if (Abs(d.z) <= kNearZero) r.z = 3.402823466e+38f; else r.z = 1.0f / d.z;
    return r;
}

// A traffic car's collision body as the box test sees it: radius at +0x14, local box at +0xE80/+0xE90.
struct CBoxBody
{
    char  pad00[0x14];
    float m_radius;                     // +0x14
    char  pad18[0xE80 - 0x18];
    CVec4 m_boxA;                       // +0xE80
    CVec4 m_boxB;                       // +0xE90
};

static __forceinline bool InBox(const CVec4 &lp, const CVec4 &boxMax, const CVec4 &boxMin)
{
    return lp.x >= boxMin.x - 1.5f && lp.y >= boxMin.y - 1.5f && lp.z >= boxMin.z - 1.5f
        && boxMax.x + 1.5f >= lp.x && boxMax.y + 1.5f >= lp.y && boxMax.z + 1.5f >= lp.z;
}
static __forceinline CVec4 TransformPointInl(const CMatrix &m, const CVec4 &p) { return TransformPoint(m, p); }

// FUNCTION: 0x00162440
// True when `pos` lies inside (a margin of 1.5 around) the box of a car near it: when car `slot` has crashed, the wrecked
// traffic of its crash (g_crashedTraffic), then any racer, or the traffic cars in range of racer `slot`.
bool IsCameraInVehicle(const CVec4 &pos, int slot)
{
    CVec4 box[2];                       // must be one array, not two vectors
    CCarEntity *car = g_slotCars[slot].car;
    if (car->m_crashed) {
        int id = car->m_racerIndex;
        for (int i = 0; i < g_numCrashedTraffic; i++) {
            CPoolCar *f = g_crashedTraffic[i];
            if (f->m_racerIndex == id) {
                CVec4 d = Vec4Sub(f->m_matrix->row[3], pos);
                float r = f->m_boundRadius + 1.5f;
                if (r * r >= LengthSq(d)) {
                    box[0] = f->m_boxMax;
                    box[1] = f->m_boxMin;
                    CMatrix m;
                    m = f->m_invMatrix;
                    CVec4 lp;
                    lp = TransformPoint(m, pos);
                    if (InBox(lp, box[0], box[1]))
                        return true;
                }
            }
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CCarEntity *f = g_slotCars[i].car;
        CVec4 d = Vec4Sub(f->m_matrix->row[3], pos);
        float r = f->m_boundRadius + 1.5f;
        if (r * r >= LengthSq(d)) {
            box[0] = f->m_boxMax;
            box[1] = f->m_boxMin;
            CMatrix m;
            m = f->m_invMatrix;
            CVec4 lp = TransformPointInl(m, pos);
            if (InBox(lp, box[0], box[1]))
                return true;
        }
    }
    for (int j = 0; j < g_trafficSystem.m_numInRange[slot]; j++) {
        CB3TrafficVehicle *drv = &g_trafficDrivers[g_trafficSystem.m_inRangeIndices[slot][j]];
        CVec4 d = Vec4Sub(drv->m_matrix.row[3], pos);
        CBoxBody *body = (CBoxBody *)drv->m_body;
        float r = body->m_radius + 1.5f;
        if (r * r >= LengthSq(d)) {
            box[0] = body->m_boxA;
            box[1] = body->m_boxB;
            CMatrix m;
            m = drv->m_matrix;
            InvertRigid(&m);
            CVec4 lp = TransformPointInl(m, pos);
            if (InBox(lp, box[0], box[1]))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x001629a0
// Hit filter of PlaceAt's rays: takes the hit's fraction of the ray (0..1) if it is smaller than the one so far, unless the
// surface is of a kind that cameras see through. A surface with flag 0x800 counts only when it shortens the ray by less than
// half; the limit of 10 for flag 0x400 can never be reached. Always goes on to the next surface.
bool CameraRayFilter(CShotPick2 *p, float *range)
{
    unsigned short flags = p->m_surface->m_flags;
    unsigned type = flags & 0xFF;
    if (type == SURFACE_CAMERA_COLLISION_ONLY || type == SURFACE_SHADOW || type == SURFACE_DRIVE_COLLIDE_ONLY || type == SURFACE_GAME_CHEVRONS)
        return true;
    if (*range > p->m_fraction) {
        if ((flags & 0x800) && *range - p->m_fraction < 0.5f)
            *range = p->m_fraction;
        else if ((flags & 0x400) && *range - p->m_fraction < 10.0f) {
            *range = p->m_fraction;
            return true;
        } else if (!(flags & 0x400) && !(flags & 0x800))
            *range = p->m_fraction;
    }
    return true;
}

// The way a car goes: the direction it moves in, or, when it (nearly) stands, the direction it faces.
// Must stay a helper: Select below must have one call of Emit, not one per branch.
static inline CVec4 SubjectDirection(const CCarEntity *s)
{
    if (kTenth > s->m_speed) {
        CVec4 r;
        r.v = s->m_matrix->row[2].v;
        return r;
    }
    return s->m_direction;
}

// FUNCTION: 0x00162a30
// PlaceAt for the point `distance` metres in front of the camera. (m must be assigned, not initialised. ToMatrix is 0x13E50.)
bool Place(CCamPath *p, int lens, float distance, int stream)
{
    CMatrix m;
    m = p->m_pose.ToMatrix();
    CVec4 pos = Vec4Add(m.row[3], m.row[2] * distance);
    return PlaceAt(p, &pos, (const CCamLens *)lens, stream);
}

// GetPositionAtParam as the game expands it inside NearestPointAcrossRoad and SubjectEye.
static __forceinline CVec4 GetPositionAtParamInl(unsigned short i, CRoadTrackNodes *tbl, int base, float t)
{
    unsigned ia = ((const CRoadEdgePair *)tbl->m_idx)[i].k[base], ib = ((const CRoadEdgePair *)tbl->m_idx)[i + 1].k[base];
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    CVec4 v[2];
    v[0].v = pts[ia].v;
    v[1].v = pts[ib].v;
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

// The part of CRoadSegView ProjectOnCrossLine reads.
struct CRoadSegTable
{
    char       pad00[4];
    CRoadTrackNodes *m_tbl;           // +0x04
};

// The point nearest `from` on the line straight across the road (the "cross line", camera/cameratuning.h), `fraction` of the way
// from node idx to the next. The table must be read from the handle in both calls, not kept in a local (0x162D70, 0x1632E0).
static __forceinline CVec4 ProjectOnCrossLine(CRoadSegView *h, unsigned short idx, float fraction, const CVec4 *from)
{
    CVec4 edge0 = GetPositionAtParamInl(idx, ((CRoadSegTable *)h)->m_tbl, 0, fraction);
    CVec4 edge1 = GetPositionAtParamInl(idx, ((CRoadSegTable *)h)->m_tbl, 1, fraction);
    CVec4 dir = Vec4Sub(edge1, edge0);
    dir.Normalise();
    float along = dir.Dot(Vec4Sub(*from, edge0));
    return Vec4Add(edge0, dir * along);
}

// FUNCTION: 0x00162a90
// Moves the camera forward along its view axis until no scenery stands between it and `pos`; returns whether it moved. Each
// corner (half-extents from the lens fov/aspect at the lens distance) is cast `depth` along the view axis
// through the world block under `pos`; the shortest accepted hit fraction moves the pose's position.
// Must stay: the order in which the lens fields are read, and ext.x built with one factor per statement.
bool PlaceAt(CCamPath *p, const CVec4 *pos, const CCamLens *lens, int stream)
{
    CONV_STACK(lens);
    CONV_STACK(stream);
    CMatrix m;
    m = p->m_pose.ToMatrix();
    float range = 1.0f;
    // the stream must be indexed inside the call, not through `ws`
    int slot = WorldSectionAt(&g_worldStreams[stream], pos);
    CWorldStream *ws = &g_worldStreams[stream];
    float windowScale = lens->m_windowScale;
    float along = Vec4Sub(*pos, m.row[3]).Dot(m.row[2]);
    float aspect = lens->m_aspect, nearDistance = lens->m_nearDistance;
    float depth = along - nearDistance;
    float halfFov = lens->m_fov * 0.5f;   // must stay a statement of its own, or the compiler folds 0.5f * pi/180
    CVec4 ext;
    ext.x = Tan(halfFov * 0.017453292f);
    ext.x *= windowScale;
    ext.x *= nearDistance;
    ext.y = ext.x / aspect;
    ext.z = nearDistance;
    CVec4 seg[2];
    // The four corners of the picture, one after the other: a change of sign each (the camera's x points to the left).
    enum { CORNER_TOP_LEFT, CORNER_TOP_RIGHT, CORNER_BOTTOM_RIGHT, CORNER_BOTTOM_LEFT };
    for (int i = 0; i < 4; i++) {
        switch (i) {
        case CORNER_TOP_RIGHT:
        case CORNER_BOTTOM_LEFT:
            ext.x = 0.0f - ext.x;
            break;
        case CORNER_BOTTOM_RIGHT:
            ext.y = 0.0f - ext.y;
            break;
        }
        // cast from the far end back towards the lens plane, so the hit fraction is measured from the far end
        seg[1] = TransformPoint(m, ext);
        seg[0] = Vec4Add(seg[1], m.row[2] * depth);
        SStreamBlock *block = ws->ReadyB(slot);
        if (block)
            ((CShotTree *)block->collision)->Cast(seg, (bool (*)(CShotPick *, float *))CameraRayFilter, &range);
    }
    if (range != 1.0f) {
        float t = (1.0f - range) * depth;
        m.row[3] = Vec4Add(m.row[3], m.row[2] * t);
        p->m_pose.FromMatrix(m);
        return true;
    }
    return false;
}

// FUNCTION: 0x00162d70 SubjectEye
// The place of a car for a camera: a racer's car, except in the crash mode, is put onto the road under it (the cross line), so
// that bumps and jumps do not move the camera. How far a local player is along his piece of road is known; for the others it is
// worked out.
void SubjectEye(CCarEntity *s, CVec4 *out)
{
    CCarEntity *car = s;
    const CMatrix *live = car->m_matrix;
    if (!g_game.IsCrashMode() && (car->m_driverKind == DRIVERKIND_LOCAL || car->m_driverKind == DRIVERKIND_AI || car->m_driverKind == DRIVERKIND_NETWORK)) {
        CRacer *racer = car->m_racer;
        unsigned short idx = racer->progress.roadNode;
        CRoadSegView *seg = (CRoadSegView *)racer->progress.roadSegment;
        float fraction;
        if (car->m_driverKind == DRIVERKIND_LOCAL)
            fraction = racer->progress.sliceFrac;
        else
            fraction = seg->GetFwdFrac(idx, (CWorldPos *)&live->row[3]);
        *out = ProjectOnCrossLine(seg, idx, fraction, &live->row[3]);
        return;
    }
    *out = live->row[3];
}
void Emit(CCamCtl *ctl, CCarEntity *s, const CVec4 *look);

// The frame a camera is placed in: at the car (SubjectEye), facing the way it goes, level (Emit).
// FUNCTION: 0x00162ef0
void CCamCtl::Select(CCarEntity *s)
{
    CVec4 look = SubjectDirection(s);
    Emit(this, s, &look);
}

// FUNCTION: 0x00162f60
// Builds the camera basis in ctl (a CMatrix: left, up, at, pos): looks along `look` flattened to the
// horizontal plane (along +Z when it is nearly vertical), up is the world up.
void Emit(CCamCtl *ctl, CCarEntity *s, const CVec4 *look)
{
    CMatrix *m = (CMatrix *)ctl;
    CVec4 *at = &m->row[2];
    m->row[0] = g_vecX;
    m->row[1] = g_vecY;
    m->row[2] = g_vecZ;
    m->row[3] = g_vecOrigin;
    SubjectEye(s, &m->row[3]);
    m->row[1] = g_camUp;
    if (Abs(look->y) > kPoint9) {
        at->x = 0.0f;
        at->y = 0.0f;
        at->z = 1.0f;
    } else {
        m->row[2] = *look;
        m->row[2].y = 0.0f;
        m->row[2].Normalise();
    }
    m->row[0] = Vec4Cross(m->row[1], m->row[2]);
}

// FUNCTION: 0x00163040
// Hit filter of SnapToGround: keeps the height difference (range[1]) of the nearest surface that a camera can stand on and
// that is flat enough. range[0] is the camera's height. Taking one (false) ends the search in that leaf of the collision tree: of
// two such surfaces in the same leaf the first one wins, not the nearest.
bool GroundRayFilter(CShotPick *p, float *range)
{
    unsigned short flags = p->m_surface->m_flags;
    unsigned type = flags & 0xFF;
    if (type != SURFACE_CAMERA_COLLISION_ONLY && type != SURFACE_SHADOW && type != SURFACE_DRIVE_COLLIDE_ONLY && type != SURFACE_GAME_CHEVRONS
        && !(flags & 0x800)) {
        float d = p->m_hitY - range[0];
        if (p->m_normalY > 0.5f) {
            float ad = Abs(d);
            float ar = Abs(range[1]);
            if (ad < ar) {
                range[1] = d;
                return false;
            }
        }
    }
    return true;
}


// FUNCTION: 0x001630d0
// Snaps a position to the ground: casts a 60 m vertical segment (30 above to 30 below) through the track
// block holding it, taking the hit that GroundRayFilter chooses; y moves by that distance (not at all without a hit).
// Must stay: FLT_MAX as kFloatMax (0x3B172C), not a literal, and the stream indexed in each call.
CVec4 SnapToGround(const CVec4 *pos, int stream)
{
    CVec4 seg[2];
    seg[0] = *pos;
    seg[1] = *pos;
    CVec4 out;
    out = *pos;
    seg[0].y = pos->y + 30.0f;
    seg[1].y = pos->y - 30.0f;
    float range[2];
    range[0] = pos->y;
    float best = kFloatMax;
    range[1] = best;
    int slot = WorldSectionAt(&g_worldStreams[stream], pos);
    SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
    if (block) {
        ((CShotTree *)block->collision)->Cast(seg, GroundRayFilter, range);
        best = range[1];
    }
    if (best != kFloatMax)
        out.y += best;
    return out;
}

// FUNCTION: 0x001631e0
// The short variant of SnapToGround 0x1630D0: the segment runs from 5 m above the position down to it.
CVec4 SnapToGroundShort(const CVec4 *pos, int stream)
{
    CVec4 seg[2];
    seg[0] = *pos;
    seg[1] = *pos;
    CVec4 out;
    out = *pos;
    seg[0].y = pos->y + 5.0f;
    seg[1].y = pos->y;
    float range[2];
    range[0] = pos->y;
    float best = kFloatMax;
    range[1] = best;
    int slot = WorldSectionAt(&g_worldStreams[stream], pos);
    SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
    if (block) {
        ((CShotTree *)block->collision)->Cast(seg, GroundRayFilter, range);
        best = range[1];
    }
    if (best != kFloatMax)
        out.y += best;
    return out;
}

// FUNCTION: 0x001632e0
// The point on the cross line nearest ctx; `arg` is a CVec4 * that takes the result, and is returned.
unsigned NearestPointAcrossRoad(CRoadSegView *h, unsigned arg, CWorldPos *ctx, unsigned short idx, float f)
{
    *(CVec4 *)arg = ProjectOnCrossLine(h, idx, f, (const CVec4 *)ctx);
    return arg;
}

// FUNCTION: 0x001633f0
// Finds the place of the road under ctx, starting from the racer's, and puts the nearest point on the line across the road there
// into `arg` (a CVec4 *).
unsigned NearestPointOnRoad(CRacer *o, unsigned arg, CWorldPos *ctx)
{
    unsigned short idx = o->progress.roadNode;
    CRoadSegView *h = WalkLanesToFindPosition(idx, (unsigned)o->progress.roadSegment, &idx, ctx);
    float f = h->GetFwdFrac(idx, ctx);
    NearestPointAcrossRoad(h, arg, ctx, idx, f);
    return arg;
}

// FUNCTION: 0x00163440 ?GetPositionAtParam@@YA?AUCVec4@@GPAUCRoadTrackNodes@@HM@Z
// The point `t` of the way from node i to node i + 1 along one edge of the road (`base` 0 or 1).
CVec4 GetPositionAtParam(unsigned short i, CRoadTrackNodes *tbl, int base, float t)
{
    unsigned ia = ((const CRoadEdgePair *)tbl->m_idx)[i].k[base], ib = ((const CRoadEdgePair *)tbl->m_idx)[i + 1].k[base];
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    CVec4 v[2];         // must be an array, not two vectors
    CVec4 *p = v;       // ONLY-MATCHING: written through a pointer, for a caller (0x15F5E0)
    p[0].v = pts[ia].v;
    p[1].v = pts[ib].v;
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

// FUNCTION: 0x001634a0
// Walks `dist` metres along a lane of the road graph from position *frac (0..1) of segment *idx of
// *road. Forwards (dist > 0) whole segments are consumed by stepping to the next node, wrapping a
// looped track or, at the end, going over to the lane beside it (`lane` = the side, 0 or 1); backwards
// (dist < 0) the same in reverse. The remainder moves *frac on. It does not check that there is a lane beside it (0xFF = none).
void RoadWalk(float dist, float *frac, CRoadSeg **road, unsigned short *idx, int lane)
{
    while (dist > 0.0f) {
        unsigned short i = *idx;
        CRoadSeg *seg = i ? *road : *road;      // ONLY-MATCHING: equal arms, for the choice of registers
        float len;
        if (i == 0)
            len = seg->m_track->m_distances[0].m_atEnd;
        else
            len = seg->m_track->m_distances[i].m_atEnd - seg->m_track->m_distances[i - 1].m_atEnd;
        float rem = (1.0f - *frac) * len;
        if (dist > rem) {
            if (i < seg->m_track->m_count - 1) {
                i++;
            } else if (seg->m_track->m_loops) {
                i = 0;
            } else {
                unsigned short s = seg->m_track->m_nodes[i].m_seg[lane];
                i = seg->m_track->m_nodes[i].m_next[lane];
                seg = &g_roadSegs[s];
            }
            *road = seg;
            dist -= rem;
            *idx = i;
            *frac = 0.0f;
        } else {
            *frac += dist / len;
            return;
        }
    }
    while (dist < 0.0f) {
        CRoadSeg *seg = *road;
        unsigned short i = seg ? *idx : *idx;   // ONLY-MATCHING: equal arms
        CRoadTrack *track = *(CRoadTrack *MATCH_VOLATILE *)&seg->m_track;   // ONLY-MATCHING: volatile, read before the test and again below
        float len;
        if (i == 0)
            len = track->m_distances[0].m_atEnd;
        else
            len = track->m_distances[i].m_atEnd - track->m_distances[i - 1].m_atEnd;
        float rem = *frac * len;
        if (-dist > rem) {
            if (i > 0) {
                i--;
            } else if (seg->m_track->m_loops) {
                i = seg->m_track->m_count - 1;
            } else {
                unsigned short s = seg->m_track->m_nodes[i].m_seg[lane];
                i = seg->m_track->m_nodes[i].m_next[lane];
                seg = &g_roadSegs[s];
            }
            *road = seg;
            dist += rem;
            *idx = i;
            *frac = 1.0f;
        } else {
            *frac += dist / len;
            return;
        }
    }
}

// FUNCTION: 0x00163630 ?Hermite@CKey@@QAE?AUCVec4@@PBU2@PBU1@0M@Z
// The cubic Hermite segment from this (the previous key) to *next with their tangents at parameter t:
// the geometry matrix (this, next, tangent, nextTangent) is run through the basis, then evaluated at (t^3, t^2, t, 1).
// The result keeps w = 1.
CVec4 CKey::Hermite(const CVec4 *tangent, const CKey *next, const CVec4 *nextTangent, float t)
{
    CVec4 out;
    CMatrix coeffs;                     // first the geometry matrix, then the cubic's coefficients
    {
        coeffs.row[0].x = pos.x;
    }
    coeffs.row[0].y = pos.y;
    coeffs.row[0].z = pos.z;
    coeffs.row[0].w = 0.0f;
    coeffs.row[1].x = next->pos.x;
    coeffs.row[1].y = next->pos.y;
    coeffs.row[1].z = next->pos.z;
    coeffs.row[2].x = tangent->x;
    coeffs.row[2].y = tangent->y;
    coeffs.row[2].z = tangent->z;
    coeffs.row[1].w = 0.0f;
    coeffs.row[2].w = 0.0f;
    coeffs.row[3].x = nextTangent->x;
    coeffs.row[3].y = nextTangent->y;
    coeffs.row[3].z = nextTangent->z;
    coeffs.row[3].w = 0.0f;
    CMatrix product = HermiteBasis(&coeffs, &g_hermiteK[0].x);
    coeffs = product;
    float powers[4];
    powers[0] = t * (t * t);
    powers[1] = t * t;
    powers[2] = t;
    powers[3] = 1.0f;
    {
        CVec4 point;
        point = TransformVec4(&coeffs, powers);
        out.x = point.x;
        out.y = point.y;
        out.z = point.z;
    }
    // PORT: out.w is never assigned here. The game returns w = 1 because out.w and powers[3] share a place on the stack. Portable
    // would be `out.w = powers[3];`, but that is other code than the game's.
    CVec4 unusedCopy = out;
    unusedCopy.w = powers[3];
    return out;
}

// FUNCTION: 0x001637c0 ?AddPoint@@YAXPAUCCamPathObj@@PBUCVec4@@@Z
// Appends a key at p; the previous key's segment time is its distance to p, and the path length
// grows by the previous segment time.
void AddPoint(CCamPathObj *path, const CVec4 *p)
{
    CKey *keys = (CKey *)path;
    if (0 == path->m_numKeys) {
        path->m_length = 0.0f;
    } else {
        CVec4 d = Vec4Sub((keys + (path->m_numKeys - 1))->pos, *p);
        __m128 sq = _mm_mul_ps(d.v, d.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        CVec4 t;
        t.v = _mm_add_ss(_mm_add_ss(sq, yzwx), _mm_shuffle_ps(yzwx, yzwx, 0x39));
        t.v = _mm_sqrt_ss(t.v);
        float dist;
        _mm_store_ss(&dist, t.v);
        (keys + (path->m_numKeys - 1))->dt = dist;
        path->m_length = path->m_length + keys[path->m_numKeys - 1].dt;
    }
    keys[path->m_numKeys].pos = *p;
    path->m_numKeys++;
}

void SmoothTangents(CCamPathObj *path);     // must not be static: the final link needs the name

// FUNCTION: 0x00163870 ?BuildTangents@CCamPathObj@@
// Fills the path's key tangents: interior keys from the unit directions to their neighbours, the end
// keys from their one segment, then three smoothing passes.
// Must stay: the end keys in the statements of CKey::Tangent, the last one read through `j` but stored through m_numKeys - 1.
void CCamPathObj::BuildTangents()
{
    CKey *k = (CKey *)this;
    for (int i = 1; i < m_numKeys - 1; i++) {
        CVec4 toNext = Vec4Sub(k[i + 1].pos, k[i].pos);
        CVec4 toPrev = Vec4Sub(k[i - 1].pos, k[i].pos);
        toNext.Normalise();
        toPrev.Normalise();
        k[i].tan = Vec4Sub(toNext, toPrev);
        k[i].tan.Normalise();
    }
    {
        CVec4 step = Vec4Sub(k[1].pos, k[0].pos);
        step *= 3.0f;
        CVec4 step3 = step;
        CVec4 tangent;
        tangent = DivSplat(step3, k->dt);
        float half = 0.5f;
        __m128 halves = _mm_load1_ps(&half);
        tangent = Vec4Sub(tangent, k[1].tan);
        tangent.v = _mm_mul_ps(tangent.v, halves);
        k[0].tan = tangent;
    }
    {
        int j = m_numKeys - 1;
        CVec4 step = Vec4Sub(k[j].pos, k[j - 1].pos);
        step *= 3.0f;
        CVec4 step3 = step;
        CVec4 tangent;
        tangent = DivSplat(step3, k[j - 1].dt);
        float half = 0.5f;
        __m128 halves = _mm_load1_ps(&half);
        tangent = Vec4Sub(tangent, k[j - 1].tan);
        tangent.v = _mm_mul_ps(tangent.v, halves);
        k[m_numKeys - 1].tan = tangent;
    }
    SmoothTangents(this);
    SmoothTangents(this);
    SmoothTangents(this);
}

// One-sided Hermite tangent estimate ((to - from) * 3 / dt - tan) * 0.5, in the statements of CKey::Tangent 0x163D60.
static __forceinline CVec4 TanEst(const CVec4 &to, const CVec4 &from, float dt, const CVec4 &tan)
{
    CVec4 step = Vec4Sub(to, from);
    step *= 3.0f;
    CVec4 step3 = step;
    CVec4 tangent;
    tangent = DivSplat(step3, dt);
    float half = 0.5f;
    __m128 halves = _mm_load1_ps(&half);
    tangent = Vec4Sub(tangent, tan);
    tangent.v = _mm_mul_ps(tangent.v, halves);
    return tangent;
}

// FUNCTION: 0x00163a90 ?SmoothTangents@@
// One smoothing pass: each interior tangent becomes the mean of the two one-sided Hermite estimates, that of the shorter
// segment counting more; the new tangent of key i-1 is stored one step late. The end keys as in BuildTangents.
void SmoothTangents(CCamPathObj *path)
{
    CKey *k = (CKey *)path;
    CVec4 prev;
    prev = k->Tangent(0);
    for (int i = 1; i < path->m_numKeys - 1; i++) {
        CVec4 after = TanEst(k[i + 1].pos, k[i].pos, k[i].dt, k[i + 1].tan) * k[i - 1].dt;
        CVec4 before = TanEst(k[i].pos, k[i - 1].pos, k[i - 1].dt, k[i - 1].tan) * k[i].dt;
        float sum = k[i].dt + k[i - 1].dt;
        __m128 sums = _mm_load1_ps(&sum);   // must stand here, not inside a DivSplat call
        k[i - 1].tan = prev;
        prev.v = _mm_div_ps(_mm_add_ps(before.v, after.v), sums);
    }
    {
        int j = path->m_numKeys - 1;
        CVec4 step = Vec4Sub(k[j].pos, k[j - 1].pos);
        step *= 3.0f;
        CVec4 step3 = step;
        CVec4 tangent;
        tangent = DivSplat(step3, k[j - 1].dt);
        float half = 0.5f;
        __m128 halves = _mm_load1_ps(&half);
        tangent = Vec4Sub(tangent, k[j - 1].tan);
        tangent.v = _mm_mul_ps(tangent.v, halves);
        k[path->m_numKeys - 1].tan = tangent;
    }
    k[path->m_numKeys - 2].tan = prev;
}

// FUNCTION: 0x00163c90
// The point at fraction t of the path length: find the segment holding it and evaluate the cubic
// between the two keys, with both tangents scaled by the segment time.
CVec4 CCamPathObj::PosAt(float t)
{
    CKey *keys = (CKey *)this;
    float target = m_length * t;
    float acc = 0.0f;
    int i = 0;
    while (target > keys[i].dt + acc && i < 50) {
        acc = keys[i].dt + acc;
        i++;
    }
    CKey *k = &keys[i];
    CVec4 m0 = k->tan * k->dt;
    CVec4 m1 = keys[i + 1].tan * k->dt;
    return k->Hermite(&m0, &keys[i + 1], &m1, (target - acc) / k->dt);
}

// FUNCTION: 0x00163d60
// The tangent at key i estimated from its segment to the next key alone: ((p1 - p0) * 3 / dt - next tangent) / 2.
// ONLY-MATCHING: the copy `step3` and the 0.5 as a named float right behind the divide.
CVec4 CKey::Tangent(int i)
{
    CKey *k = this + i;
    CVec4 step = Vec4Sub(k[1].pos, k[0].pos);
    step *= 3.0f;
    CVec4 step3 = step;
    CVec4 tangent;
    tangent = DivSplat(step3, k->dt);
    float half = 0.5f;
    __m128 halves = _mm_load1_ps(&half);
    tangent = Vec4Sub(tangent, k[1].tan);
    tangent.v = _mm_mul_ps(tangent.v, halves);
    return tangent;
}
float g_camDeadZoneSide = 0.2f;                              // 0x003F7228
float g_camDeadZoneUp = 0.3f;                               // 0x003F722C
// Names for the camera editor of the developers, which the retail game does not have: nothing reads them.
const char *g_camShotKindNames[3] = { "Static", "Rig Position", "Rig Orientation" }; // 0x003F7230
const char *g_camBlendNames[4] = { "Cut", "Linear", "Smooth In/Out", "Catmull" }; // 0x003F723C
const char *g_camFreezeNames[3] = { "Normal", "World Freeze", "World Unfreeze" }; // 0x003F724C
const char *g_camRecordNames[3] = { "Normal", "Recording Start", "Recording End" }; // 0x003F7258
const char *g_camSequenceNames[4] = { "Replay", "Intro", "Video", "Aftermath" }; // 0x003F7264
const char *g_camKeyFrameFile = "KeyFrames.dat";         // 0x003F7274
// ==== end of data ====
