// C_vt_003A9C28: the game's source file of row 440 of config/xcu/header_profiles.csv. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <xmmintrin.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "camera/C_vt_003A94FC.h"
#include "camera/C_vt_003A9C28.h"
#include "camera/C_vt_003A9AB8.h"
#include "race/flowrecord.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "render/water.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/raceobj.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "input/options.h"
#include <stdio.h>

// The file's own constants, in the game's order (row 440 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMountFovWide         = 105.0f;
const float krMountFovNormal       = 90.0f;
const float krMountFramesPerSecond = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants440(float r) { return r * krMountFovWide + r * krMountFovNormal + r * krMountFramesPerSecond; }

// The racer's car as the mount camera sees it: its pose matrix is at +0x204.
struct CMountCar
{
    char           pad00[0x204];
    const CMatrix *m_mat;               // +0x204
};

// FUNCTION: 0x0015e060 ?Fill@C_vt_003A9C28@@
// GetQuatOf(q, m) as in 0x15DCB0 (match_m35).
// Mounts the camera on the racer's car: yaw (m_18) and pitch (m_1c) come from the car's pose, the
// shot's orientation is the car matrix with those angles removed, plus the mount's own roll.
bool C_vt_003A9C28::Fill(CCamOut *out)
{
    m_24 = true;
    CMatrix a;
    a = *((CMountCar *)g_slotCars[m_slot].car)->m_mat;
    if (m_flip) {
        a.row[2] = a.row[2] * -1.0f;
        a.row[0] = a.row[0] * -1.0f;
    }
    CVec4 t;
    t = TransformPoint(a, m_mount->row[1]);
    CMatrix b;
    b.row[0] = g_vecX;
    b.row[1] = g_vecY;
    b.row[2] = g_vecZ;
    b.row[3] = g_vecOrigin;
    b.row[3] = m_mount->row[0];
    float s = a.row[2].y;
    float pitch = ATan2(s, Sqrt(1.0f - s * s)) * g_k395D78;
    m_18 = 0.0f;
    m_1c = pitch;
    CMatrix rot;
    rot = CMatrix::Rotation(g_camRight, 0.0f - pitch);
    CMatrix r = b * rot;
    b = r;
    CVec4 e1;
    e1.x = a.row[2].x;
    e1.y = 0.0f;
    e1.z = a.row[2].z;
    CVec4 e2;
    e2.x = b.row[2].x;
    e2.y = 0.0f;
    e2.z = b.row[2].z;
    e1.Normalise();
    e2.Normalise();
    float c = ClampF(e1.Dot(e2), -1.0f, 1.0f);
    float ang = (g_k39A25C - ATan2(c, Sqrt(1.0f - c * c))) * g_k395D78;
    if (a.row[2].Dot(b.row[0]) < 0.0f)
        ang *= -1.0f;
    if (m_24)
        m_18 += ang;
    rot = CMatrix::Rotation(g_camUp, ang);
    CMatrix r2 = b * rot;
    b = r2;
    b.row[3] = Vec4Add(r2.row[3], t);
    rot = CMatrix::Rotation(g_camRight, m_mount->row[3].x);
    CMatrix r3 = rot * b;
    b = r3;
    CVec4 *q = &out->quat;
    GetQuatOf(*q, b);
    q[1] = b.row[3];
    GetQuatOf(*q, b);
    q[1] = b.row[3];
    out->m_10 = g_camMountFov;
    return true;
}

struct CMountRacer                      // the fields of the racer record V04 reads
{
    char  pad00[0x11AC];
    float m_11ac;                       // +0x11AC
    char  pad11B0[0x27D0 - 0x11B0];
    int   m_27d0;                       // +0x27D0 stream index
};
struct CMountCarFull
{
    char           pad00[0xBC];
    float          m_bc;                // +0xBC speed (m/s)
    char           padC0[0x204 - 0xC0];
    const CMatrix *m_mat;               // +0x204 (the live record: its pos is row 3)
};

// g23: in the whole-program link 0x15E550 needs g_camMountSpeedMax (0x3F721C, one reference in the image) NOT escaped
// (config/data_noescape.csv; relink g23_a +1 -0): the game loads it above the pose position store after GetQuat.

// FUNCTION: 0x0015e550 ?V04@C_vt_003A9C28@@UAEXPAUCCamOut@@M@Z
// (MATCH since f27a, 45 -> 0: the dot is taken on copy-constructed copies of the two normalised vectors, `CVec4 carFwd = e1;
// CVec4 camFwd = e2;`. Without them VC forwards e1's Normalise multiply into the dot's product and schedules it after e2's
// length (1/|e1| kept in xmm4, the 0.0 register in xmm6 for xmm5); with the copies e1 is scaled right after its divss and the
// dot multiplies e1's register in place (game 0x15EB4x `mulps xmm3,xmm2 .. mulps xmm3,xmm4; movaps xmm0,xmm3`). Only e1 copied
// 8 (the multiply lands below `e2.y = 0`); a copy by `n = e1` (operator=) 45; the copy between the two Normalise calls 52.
// History: f25a 54 -> 45: the position is re-read through
// the pose pointer after CQuat::ToMatrix (`pose->rot.ToMatrix(); m.row[3] = pose->pos`, game 0x15EE7E [esi+0x10]); `out->pos` twice
// was one value kept in a stack copy across the call. The PAL pow tail matches since f24a (66 -> 54, `cp = pow(cp, 1.2f)`; `powf`
// scores the same here).
// w16b 228 -> 66: `blend = 1 - blend` in place right
// after the damping loop (slots [esp+0x24]/[0x28] as the game), `pull` broadcast through its address (_mm_load1_ps(&pull): the
// extra address-taken scalar ranks `c` below the pitch blend), and `ang *= yawBlend` before the m_24 test with Rotation(g_camUp, ang)
// getting the damped angle (behaviour fix); left 66: xmm allocation through the two inlined Normalise calls (ours scales e1 after
// e2's length, the game right after its divss; tried: Normalise right after each vector 254, e2 first 80, e2.Dot(e1) 69, e2.y/e1
// order no change), the out->pos re-read after CQuat::ToMatrix (ours forwards a stack copy: the callee body is visible, the game's
// COMDAT copy is memory-opaque), the PAL pow tail's load order; older: esc459 638 -> 302: t = the inline-asm
// TransformPoint(a, mount row 1) (keeps `a` in memory: the game's four movaps row stores at entry), the speed re-read
// from car+0xBC at the end (no `speed` local), `row[2] * 5.0f` through CVec4::operator*, and the distance vector from
// [car+0x204]+0x30 (behaviour fix: was +0x208). Left: the blend loop: the game keeps pitchBlend/yawBlend in memory
// ([esp+0x24]/[esp+0x28], 8 multiplies then a store each); `float blend[2]` gives that loop exactly but costs 163
// in slots (frame 0x1d4 vs 0x1e4), so the scalars stay; older notes: semantics reconstructed from the disassembly/pseudo-C but not yet compared line by line: first harness build not examined; expect the same slot/temporary layout differences as 0x15E060 (Fill) and the unrolled damping loops; esc437 640 -> 638: the two esc435 `prod` folds split into named products, constset clean)
// The damped version of Fill: the car's pitch (m_1c) and yaw (m_18) follow the car's pose by
// (1 - p) where p = (1 - mount coefficient) * speed^n over the n = floor(60 dt + 0.5) frames of this
// step (PAL: raised to 1.2); the shot is the car matrix with those angles removed, a roll from the
// mount, a fov that grows when the car is not climbing (+0x11AC), pulled back by the fov; below
// 50 mph the shot is also placed (PlaceAt) 5 units ahead along the view.
void C_vt_003A9C28::V04(CCamOut *out, float dt)
{
    CMountRacer *racer = (CMountRacer *)g_raceState.racers[m_slot];
    CMountCar *car = (CMountCar *)g_slotCars[m_slot].car;
    CMatrix a;
    a = *car->m_mat;
    float mph = ((CMountCarFull *)car)->m_bc * 2.2369363f;   // esc437: named first, the game multiplies twice (no folded 0.0447)
    float k = mph * 0.02f;
    if (k > 1.0f)
        k = 1.0f;
    int n = (int)Floor(g_camFramesPerSec * dt + 0.5f);
    float cp = (1.0f - m_mount->row[2].x) * k;
    float cy = 1.0f - m_mount->row[2].y;
    float pitchBlend = 1.0f, yawBlend = 1.0f;
    if (g_pal50Hz) {
        // math.h's float overload (inline powf): the exponent is (double)1.2f (game 0x3B1DB8, esc308) and
        // the x87 result is stored late, after the reloads (f24a)
        cp = pow(cp, 1.2f);
        cy = pow(cy, 1.2f);
    }
    for (int i = 0; i < n; i++) {
        pitchBlend = pitchBlend * cp;
        yawBlend = yawBlend * cy;
    }
    pitchBlend = 1.0f - pitchBlend;     // from here on: how far this step follows the car
    yawBlend = 1.0f - yawBlend;
    if (m_flip) {
        a.row[2] = a.row[2] * -1.0f;
        a.row[0] = a.row[0] * -1.0f;
    }
    CVec4 t = TransformPoint(a, m_mount->row[1]);   // esc459: the inline asm TransformPoint (keeps a in memory)
    CMatrix b;
    b.row[0] = g_vecX;
    b.row[1] = g_vecY;
    b.row[2] = g_vecZ;
    b.row[3] = g_vecOrigin;
    b.row[3] = m_mount->row[0];
    float s = a.row[2].y;
    m_1c = (ATan2(s, Sqrt(1.0f - s * s)) * g_k395D78 - m_1c) * pitchBlend + m_1c;
    CMatrix rot;
    rot = CMatrix::Rotation(g_camRight, 0.0f - m_1c);
    CMatrix r = b * rot;
    b = r;
    rot = CMatrix::Rotation(g_camUp, m_18);
    CMatrix r1 = b * rot;
    b = r1;
    CVec4 e1;
    e1.x = a.row[2].x;
    e1.y = 0.0f;
    e1.z = a.row[2].z;
    CVec4 e2;
    e2.x = b.row[2].x;
    e2.y = 0.0f;
    e2.z = b.row[2].z;
    e1.Normalise();
    e2.Normalise();
    CVec4 carFwd = e1;                  // f27a: the dot is taken on copies (the game scales e1 right after its divss)
    CVec4 camFwd = e2;
    float c = ClampF(carFwd.Dot(camFwd), -1.0f, 1.0f);
    float ang = (g_k39A25C - ATan2(c, Sqrt(1.0f - c * c))) * g_k395D78;
    if (a.row[2].Dot(b.row[0]) < 0.0f)
        ang *= -1.0f;
    ang *= yawBlend;                // the step turns by the damped angle (the draft rotated by the full ang)
    if (m_24)
        m_18 += ang;
    rot = CMatrix::Rotation(g_camUp, ang);
    CMatrix r2 = b * rot;
    b = r2;
    b.row[3] = Vec4Add(r2.row[3], t);
    rot = CMatrix::Rotation(g_camRight, m_mount->row[3].x);
    CMatrix r3 = rot * b;
    b = r3;
    float z = racer->m_11ac - 1.0f;
    float fov = (1.0f - z * z) * (g_camMountFovHigh - g_camMountFov) + g_camMountFov;
    out->m_10 = fov;
    float halfFov = fov * 0.5f;         // esc437: no folded 0.5 * DEG_TO_RAD
    float pull = g_camMountPull - (1.0f / Tan(halfFov * DEG_TO_RAD)) * g_camMountPull;
    b.row[3].v = _mm_add_ps(b.row[3].v, _mm_mul_ps(b.row[2].v, _mm_load1_ps(&pull)));   // w10d: the game broadcasts from the stored scalar
    out->Pose().FromMatrix(b);
    if (((CMountCarFull *)car)->m_bc * 2.2369363f < g_camMountSpeedMax) {   // esc459: the game re-reads the speed
        CVec4 d;
        d.v = _mm_sub_ps(out->pos.v, ((CMountCarFull *)car)->m_mat->row[3].v);   // esc459: +0x204 (was +0x208)
        float dist = d.Length();
        (void)dist;
        CMatrix m;
        CQuatPos *pose = &out->Pose();  // f25a: the position is re-read through the pose (0x15EE7E [esi+0x10])
        m = pose->rot.ToMatrix();
        m.row[3] = pose->pos;
        CMatrix m2 = m;
        CVec4 ahead;
        ahead.v = _mm_add_ps(m2.row[3].v, (m2.row[2] * 5.0f).v);   // esc459: operator* (5.0 stored to a slot, load1)
        // esc481: the game passes out itself as the path (EAX = out, pose at +0x20) and pushes out->m_40 as
        // the lens (0x15EEC7 mov eax,[ebx+0x40]; 0x15EEDA push eax; 0x15EEE5 mov eax,ebx); the two were swapped.
        PlaceAt((CCamPath *)out, &ahead, (CCamLens *)out->m_40, racer->m_27d0);
    }
}

// FUNCTION: 0x0015ef00
// Releases the mount shot's replay camera slot (the 64-bit id at +0x10).
void C_vt_003A9C28::V01()
{
    ReleaseSlot(*(const unsigned __int64 *)((const char *)this + 0x10));
}
float g_camFramesPerSec = 60.0f;                         // 0x003F720C
float g_camMountFovHigh = 110.0f;                        // 0x003F7210
float g_camMountFov = 90.0f;                             // 0x003F7214
float g_camMountPull = 2.3f;                             // 0x003F7218
float g_camMountSpeedMax = 50.0f;                        // 0x003F721C

// (q38x) Two tables in the form of C_vt_003A975C.cpp's g_camEyePts / g_camAimPts with other values: where a camera stands beside the car and what it looks
// at, three points for each of twelve shots. Nothing reads them, nor the direction and the three points in front.
#include "core/vec4init.h"
CVec4F g_unread4142C0(0.0f, 0.0f, -1.0f, 0.0f);          // 0x004142C0
CVec4F g_unread4142D0[3] = { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 1.0f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) }; // 0x004142D0
CVec4F g_camMountEyePts[12][3] = {                       // 0x00414300
    { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 1.0f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 2.0f, 0.0f) },
    { CVec4F(2.0f, 1.0f, 3.0f, 0.0f), CVec4F(-2.0f, 1.0f, 2.0f, 0.0f), CVec4F(2.0f, 2.0f, 2.0f, 0.0f) },
    { CVec4F(0.5f, 1.0f, 3.0f, 0.0f), CVec4F(1.0f, 1.5f, 2.0f, 0.0f), CVec4F(2.0f, 2.0f, 0.0f, 0.0f) },
    { CVec4F(-0.5f, 1.0f, 3.0f, 0.0f), CVec4F(-1.0f, 1.5f, 2.0f, 0.0f), CVec4F(-2.0f, 2.0f, 0.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(0.0f, 0.0f, 3.0f, 0.0f), CVec4F(0.0f, 0.0f, 5.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f) },
    { CVec4F(2.0f, 1.0f, 3.0f, 0.0f), CVec4F(2.0f, 2.0f, 1.0f, 0.0f), CVec4F(-2.0f, 3.0f, -2.0f, 0.0f) },
    { CVec4F(-2.0f, 1.0f, 3.0f, 0.0f), CVec4F(-2.0f, 2.0f, 1.0f, 0.0f), CVec4F(2.0f, 3.0f, -2.0f, 0.0f) },
    { CVec4F(1.8f, 0.0f, 0.5f, 0.0f), CVec4F(1.8f, 0.0f, 0.5f, 0.0f), CVec4F(1.8f, 0.0f, -1.0f, 0.0f) },
    { CVec4F(-1.8f, 0.0f, 0.5f, 0.0f), CVec4F(-1.8f, 0.0f, 0.5f, 0.0f), CVec4F(-1.8f, 0.0f, -1.0f, 0.0f) },
};
#define AIM_BACK { CVec4F(0.0f, 0.0f, -1.0f, 0.0f), CVec4F(0.0f, 0.0f, -1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f) }
CVec4F g_camMountAimPts[12][3] = {                       // 0x00414540
    AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK, AIM_BACK,
    { CVec4F(1.8f, 0.0f, 1.0f, 0.0f), CVec4F(1.8f, 0.0f, 1.0f, 0.0f), CVec4F(1.8f, 0.0f, 1.0f, 0.0f) },
    { CVec4F(-1.8f, 0.0f, 1.0f, 0.0f), CVec4F(-1.8f, 0.0f, 1.0f, 0.0f), CVec4F(-1.8f, 0.0f, 1.0f, 0.0f) },
};
#undef AIM_BACK
