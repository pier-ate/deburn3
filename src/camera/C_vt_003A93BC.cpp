// A camera that follows a path (config/tu_split.csv, 0x159750-0x159C00, vtable 0x3A93BC). Only slot 4
// is decompiled so far. Placeholder names.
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
#include "camera/C_vt_003A93BC.h"
#include <xmmintrin.h>
#include "core/conv.h"

// The file's own constants, in the game's order (row 432 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPathLookBack  = 40.0f;
const float krPathLookAhead = 40.0f;
const float krPathSmooth    = 0.1f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants432(float r) { return r * krPathSmooth; }

extern int g_replayCameraBase;          // 0x0047A134
#include "core/maths.h"
struct CFlowPathV; struct CFlowRecordV;    // race_001.cpp's views of the path and the record
void __fastcall FlowProjectCars(int unused, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi);   // 0x165140 (race_001.cpp)

// A replay-camera record: key points (x, y, z + a flag word at +0x10, stride 0x20) at +0x994, or a
// plain list of CVec4 points at +0x10 with the count at +0.
struct SReplayCamKey
{
    float x, y, z;
    float w;
    unsigned int flags;
    char pad[0x20 - 0x14];
};
struct SReplayCamData
{
    int   count;
    char  pad04[0xC];
    CVec4 pts[1];
};

// FUNCTION: 0x00159750
// h5a MATCH, 36 -> 0: the key loop as a guarded do-while over a float pointer at the first key's y (36 -> 8), and the
// scan start stored through the member instead of the `lo` pointer (8 -> 0: m_path loads before the store).
// History (before the match): f42k 55 -> 36: the replay-key loop indexed over a `keys` pointer (f42b's
// rule; it was a `k++` walk): the loop pointer is set up behind the guard, copy registers and store order agree.
// Left: the game biases it to &keys[i].y (`lea edi,[eax+0x998]`, guard through the base), ours adds 0x994 before
// the guard. Same code (36): an explicit guard + do-while, a while form, a key reference, an unsigned index;
// worse: the array as a member of a view struct over the base (45), other t component orders (38-59), `p`
// assigned or by fields (85 / 118), `!= 0` (73), stmtsweep's 31 moves (37+). f10b 73 -> 55: the position is row 3 of the matrix `q` that GetQuat reads
// (the game's pos slot [esp+0x70] is row 3 of the matrix at [esp+0x40]; frame 0xF4 now), and the scan start is
// a `start` local stored to *lo and divided (the game does not reload *lo after the m_speed store). Left: the
// replay-key loop pointer bias (+4), m_scan loaded into EAX with m_path before the pushes (named scan / flow
// locals before the call: no change), EAX/ECX/EDX rotation after it. esc518 181 -> 73: real FlowProjectCars/AddPoint bodies in the harness
// (C_vt_003A93BC.flow.cpp / .addpoint.cpp), pos.v = PosAt(..).v, a `len` local, the row-by-row CMatrix copy q
// that the game's GetQuat reads (movaps copy after the rep movsd one), outQuat / outQuat[1], a `path` local for
// the zero stores; left: frame 0xC4 vs the game's 0xF4 (the second PosAt slot and pos sit 0x40 apart in the
// game), the replay-key loop pointer is biased +4 in the game (lea edi,[eax+0x998]), the g_camScanSpeedMid
// load is scheduled before the *lo store; tried: q/basis in their own scopes (81/110), q declared first (73),
// Target via a temp or .v (81/73), key loop by index (114), speed read into a local first (no change).
// Older: esc232: LookBasisCall (slot in EBX) 229 -> 215)
// Differs: this lands in EDI (game ESI) and the zero in ESI (game EDI), frame 0xB4 vs the game's 0xF4,
// the game's AddPoint arg in EDX (stand-in gives ECX). Tried: hoisted vs per-arm g_replayCameraBase
// load, CVec4 temp + copy for the key point (matches the game's x/y/z stack shuffle), pointer walk vs
// index, `int i = 0` shared with m_964, AddPoint stand-in shapes. Logic follows the disassembly.
bool C_vt_003A93BC::V02(CCamOut *out)
{
    ((CVec4 *)&m_pad0C[4])->v = _mm_setzero_ps();
    CCamPathObj *path = m_path;
    path->m_964 = 0;
    path->m_960 = 0.0f;
    if (m_fixed) {
        SReplayCamKey *keys = (SReplayCamKey *)(g_replayCameraBase + 0x994);
        if ((keys->flags & 0x80000000) == 0x80000000) {
            // Walks the keys' y members, 0x20 bytes apart, as EntityMgr_LoadRaceFlow (0x167220) does.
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
        SReplayCamData *base = (SReplayCamData *)g_replayCameraBase;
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
        m_t = start / m_path->m_960;
        m_limit = (*hi + 16.0f) / m_path->m_960;
        m_t = MaxF(0.0f, m_t);
        limit = MinF(1.0f, m_limit);
    }
    m_limit = limit;
    m_reached = false;
    // The camera's position lives in row 3 of the matrix the quaternion is later read from (one local in the
    // game: its slot at [esp+0x70] is row 3 of the matrix at [esp+0x40]).
    CMatrix q;
    q.row[3].v = m_path->PosAt(m_t).v;
    float len = m_path->m_960;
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
    out->m_10 = 60.0f;
    return true;
}

// The game calls CMatrix::GetQuat out of line.
#pragma inline_depth(0)

// FUNCTION: 0x00159a80
// Advances the camera along its path at a speed eased towards a target chosen by how many flow
// entries lie ahead, then aims the camera at a point a little further along the path.
void C_vt_003A93BC::Update(CCamOut *out, float dt)
{
    CONV_STACK_ASM(out);
    CCamPathObj *pathObj = m_path;
    float pathPos = pathObj->m_960 * m_t;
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
    m_t += (m_speed * dt) / m_path->m_960;
    float lookAheadT = 40.0f / m_path->m_960;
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
const char *g_challengeDataPaths[5] = { "/ProgData", "/Champ", "/Series", "/Chall", "/Stage" }; // 0x003F70F0 (q27x: nothing reads them)
float g_camScanSpeed0 = 30.0f;                           // 0x003F7104
float g_camScanSpeedMid = 12.0f;                         // 0x003F7108
float g_camScanSpeedHigh = 7.5f;                         // 0x003F710C
// ==== end of data ====
