// The camera that flies along a path over the wrecks after a crash event (vtable 0x3A93BC) and looks at a point a little further
// along it. The points come from Data\After.kfs (race/playerflow.cpp loads it); without m_fixed the more wrecks lie ahead, the
// slower it flies.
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
#include "camera/pathcamera.h"
#include <xmmintrin.h>
#include "core/conv.h"

// The file's own constants, in the game's order.
const float krPathLookBack  = 40.0f;
const float krPathLookAhead = 40.0f;
const float krPathSmooth    = 0.1f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants432(float r) { return r * krPathSmooth; }

#include "race/playerflow.h"            // CB3PlayerCameraManager::mgpCameraBuffer
#include "core/maths.h"
struct CFlowPathV; struct CFlowRecordV;    // crashcamera.cpp's views of the path and the record
void __fastcall FlowProjectCars(int unused, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi);   // 0x165140 (crashcamera.cpp)

// The points of the flight lie twice in the camera data (CRaceCamData): as the clip came from the file (keys of 0x20 bytes at
// +0x994, that is m_afterClip + 0x14), and as a plain list at its beginning. PrepareCameraBuffer 0x167220 makes the list from the
// clip and then clears the clip.
struct SReplayCamKey
{
    float x, y, z;
    float w;
    unsigned int flags;                 // the top bit is set in every key; the first one without it ends the list
    char pad[0x20 - 0x14];
};
// The plain list of points.
struct SReplayCamData
{
    int   count;
    char  pad04[0xC];
    CVec4 pts[1];
};

// FUNCTION: 0x00159750
// Enter: builds the path from the points, finds the part of it with cars on it (from 40 m before the first to 16 m behind the
// last; m_fixed takes the whole path) and works out the first pose. (With m_fixed the points are read from the clip, which
// PrepareCameraBuffer has cleared by then, so such a path would be empty (sic); m_fixed seems never to be set in play.)
bool CB3BehaviourAftermath::Prepare(CCamOut *out)
{
    ((CVec4 *)&m_pad0C[4])->v = _mm_setzero_ps();
    CCamPathObj *path = m_path;
    path->m_numKeys = 0;
    path->m_length = 0.0f;
    if (m_fixed) {
        SReplayCamKey *keys = (SReplayCamKey *)(CB3PlayerCameraManager::mgpCameraBuffer + 0x994);
        if ((keys->flags & 0x80000000) == 0x80000000) {
            // Walks the keys' y members, 0x20 bytes apart, as PrepareCameraBuffer (0x167220) does.
            const float *src = &keys->y;
            do {
                CVec4 t;
                t.x = src[-1];
                t.y = src[0];
                t.z = src[1];
                CVec4 p = t;
                AddPoint(m_path, &p);
                src += 8;
            } while ((((const unsigned int *)src)[3] & 0x80000000) == 0x80000000);
        }
    } else {
        SReplayCamData *base = (SReplayCamData *)CB3PlayerCameraManager::mgpCameraBuffer;
        for (int i = 0; i < base->count; i++)
            AddPoint(m_path, &base->pts[i]);
    }
    m_path->BuildTangents();
    float limit;
    if (m_fixed) {
        m_speed = 25.0f;
        m_t = 0.0f;
        limit = 1.0f;
    } else {
        FlowProjectCars(0, (CFlowPathV *)m_path, (CFlowRecordV *)m_scan, (float *)&m_pad3C[0], (float *)&m_pad3C[4]);
        float *hi = (float *)&m_pad3C[4];
        float start = *(float *)&m_pad3C[0] - krPathLookBack;
        *(float *)&m_pad3C[0] = start;
        m_speed = g_camScanSpeedMid;
        m_t = start / m_path->m_length;
        m_limit = (*hi + 16.0f) / m_path->m_length;
        m_t = MaxF(0.0f, m_t);
        limit = MinF(1.0f, m_limit);
    }
    m_limit = limit;
    m_reached = false;
    // Must stay one local: the camera's position is row 3 of the matrix the quaternion is later read from.
    CMatrix q;
    q.row[3].v = m_path->PosAt(m_t).v;
    float len = m_path->m_length;
    Target() = m_path->PosAt(m_t + krPathLookAhead / len);
    Target().y -= 4.0f;
    CVec4 dir = Vec4Sub(Target(), q.row[3]);
    dir.Normalise();
    CMatrix basis = LookBasisCall(dir, g_camUp);
    basis.row[3] = q.row[3];
    CMatrix m = basis;
    q.row[0].v = m.row[0].v;
    q.row[1].v = m.row[1].v;
    q.row[2].v = m.row[2].v;
    q.row[3].v = m.row[3].v;
    CVec4 *outQuat = &out->quat;
    GetQuatOf(*outQuat, q);
    outQuat[1].v = m.row[3].v;
    out->m_fov = 60.0f;
    return true;
}

// The game calls CMatrix::GetQuat out of line.
#pragma inline_depth(0)

// FUNCTION: 0x00159a80
// Advances the camera along its path, the slower the more crashed cars lie in the next 40 m (a fixed flight keeps its 25 m/s),
// then aims it at a point 4 m below the path 40 m further on.
void CB3BehaviourAftermath::Update(CCamOut *out, float dt)
{
    CONV_STACK_ASM(out);
    CCamPathObj *pathObj = m_path;
    float pathPos = pathObj->m_length * m_t;
    if (!m_fixed) {
        float targetSpeed;
        int entryCount = FlowScanEntries(m_scan, pathPos, krPathLookAhead);
        if (entryCount == 0) {
            targetSpeed = g_camScanSpeed0;
        } else {
            if (7 < entryCount) {
                targetSpeed = g_camScanSpeedHigh;
            } else {
                targetSpeed = g_camScanSpeedMid;
            }
        }
        m_speed += (targetSpeed - m_speed) * 0.05f;
    }
    m_t += (m_speed * dt) / m_path->m_length;
    float lookAheadT = 40.0f / m_path->m_length;
    if (m_limit < lookAheadT + m_t) {
        m_reached = true;
    }
    if (1.0f > lookAheadT + m_t) {
        CMatrix camMatrix;
        camMatrix.row[3].v = m_path->PosAt(m_t).v;
        ((CVec4 *)m_targetRaw)->v = m_path->PosAt(m_t + lookAheadT).v;
        ((CVec4 *)m_targetRaw)->y -= 4.0f;
        // One full expression, so that the returned temporary outlives the copies (an inline helper is called here:
        // inline_depth(0)).
        const CMatrix *lookMatrix;
        lookMatrix = &CamLookAt(&camMatrix, (CVec4 *)m_targetRaw, &g_camUp),
            camMatrix.row[0].v = lookMatrix->row[0].v,
            camMatrix.row[1].v = lookMatrix->row[1].v,
            camMatrix.row[2].v = lookMatrix->row[2].v,
            camMatrix.row[3].v = lookMatrix->row[3].v;
        CVec4 *outQuat = &out->quat;
        GetQuatOf(*outQuat, camMatrix);
        outQuat[1].v = camMatrix.row[3].v;
    }
}
#pragma inline_depth()

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_challengeDataPaths[5] = { "/ProgData", "/Champ", "/Series", "/Chall", "/Stage" }; // 0x003F70F0 (nothing reads them)
float g_camScanSpeed0 = 30.0f;                           // 0x003F7104 m/s with no wreck in the next 40 m
float g_camScanSpeedMid = 12.0f;                         // 0x003F7108 with 1 to 7
float g_camScanSpeedHigh = 7.5f;                         // 0x003F710C with more
// ==== end of data ====
