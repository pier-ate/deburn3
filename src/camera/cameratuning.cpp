// Camera tuning and replay keyframes (config/tu_split.csv tu 447, 0x15DC60-0x163DF0). Only the
// small functions are decompiled so far. Placeholder names.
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

int FindVehicleIndex(CgsID id);         // 0x00157720 (include/assets/vehicledb.h)
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30 (include/frontend/online/screens_C_vt_003ABF34.h)
extern int g_replayCameraBase;          // 0x0047A134
#define g_pickupState IN_OBJECT(g_world, 0x12b764, int (*)[10])  // 0x0073A164

// FUNCTION: 0x0015dc60
bool C_vt_003A975C::Prepare(CShotParams *p)
{
    if (m_slot >= 5 && m_slot <= 7)
        p->m_fov = 60.0f;
    else
        p->m_fov = 90.0f;
    m_carId = ((CShotCar *)g_slotCars[m_racer].car)->m_204;
    return true;
}

// 0x000FF270 CMatrix::Orthonormalise (core/matrix.h; this = ESI), as 0x160080 needs (esc562): after a member call
// VC re-leas `&a` for the next call (the game's lea eax,[esp+0x20]) where a free function's pointer argument stays CSE'd
// in ESI. (esc564 made it the real member tree-wide, replacing esc562's TU-local CMatrixOrthoView.)

// FUNCTION: 0x0015dcb0
// GetQuatOf(q, m) (core/matrix.h): the game sets up the matrix (EAX) before the quat pointer (ECX); a member call sets `this` last (match_m35).
// Places the shot for one of the in-car/chase views (m_slot): the car's matrix with its row 3 moved to the
// eye point and, for the look-at views, turned towards the aim point; the result goes to out as a quaternion
// and position. The CVec4 operators and TransformPoint are called out of line here (inline_depth(0)).
void C_vt_003A975C::V04(CCamOut *out, float dt)
{
    if (m_slot == 4)
        return;
    CMatrix m;
    m = *(CMatrix *)m_carId;
    CVec4 v;
    switch (m_slot) {
    case 1:
        v = *m_0c;
        v.y += 0.25f;
        m.row[2] *= -1.0f;
        m.row[0] *= -1.0f;
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, v);
        break;
    case 0:
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, *m_0c);
        {
            float d = ((CShotRacer *)g_raceState.racers[m_racer])->m_boost - 1.0f;
            out->m_10 = (1.0f - d * d) * g_k3A795C + 90.0f;
        }
        break;
    case 2:
        v = TransformPoint(*(CMatrix *)m_carId, m_0c[1]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, m_0c[0]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 3:
        v = TransformPoint(*(CMatrix *)m_carId, m_0c[1]);
        m.row[3] += *m_0c;
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 5:
        v = TransformPoint(*(CMatrix *)m_carId, g_camAimPts[m_08][0]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, g_camEyePts[m_08][0]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 6:
        v = TransformPoint(*(CMatrix *)m_carId, g_camAimPts[m_08][1]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, g_camEyePts[m_08][1]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    case 7:
        v = TransformPoint(*(CMatrix *)m_carId, g_camAimPts[m_08][2]);
        m.row[3] = TransformPoint(*(CMatrix *)m_carId, g_camEyePts[m_08][2]);
        m = CamLookAt(&m, &v, &g_camUp);
        break;
    }
    CQuatPos *pose = (CQuatPos *)&out->quat;
    GetQuatOf(pose->rot, m);
    pose->pos.v = m.row[3].v;
}

static __forceinline CVec4 DivSplat(const CVec4 &v, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(v.v, _mm_load1_ps(&t));
    return r;
}

// Sign of x as +-1.0 (sign bit with the exponent of 1.0).
static __forceinline float UnitSignF(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}

extern float g_camAimLimit;             // 0x003F7228 (0.2)
extern float g_camAimStep;              // 0x003F722C (0.3)
struct CAimRacer { char pad00[0x40]; CVec4 m_pos; };    // +0x40 position
// The same racer seen from +0x10 (V04 0x160080 forms racer + 0x10 first: esc250, from decompdecomp).
struct CAimRacerBody { char pad10[0x30]; CVec4 m_pos; };    // racer +0x40 position

// FUNCTION: 0x00160080 ?V04@C_vt_003A9AB8@@UAEXPAUCCamOut@@M@Z
// esc562: 4 -> MATCH: Orthonormalise called as a CMatrix member (then a TU-local view, the real member since esc564): after the member call VC
// re-leas &a for GetQuatOf (the game's lea eax,[esp+0x20]); with the free Orthonormalise(&a) it keeps &a in ESI.
// GetQuat as a member of the quaternion (this = q, the old lead) gave the order but still mov eax,esi (4).
// History (best score 4: esc250 ported ddc's body (racer + 0x10, look = a, CMatrix temporaries, ternary roll, quat/pos stored back) and made g_k395D78 opaque (cameratuning.rdata.nogl.cpp: a known 57.29578 lets VC fold `0.0f - x*k`), 319 -> 6; GetQuatOf(pose->rot, a) gives the game's EAX-before-ECX order (4) but passes &a in ESI kept from Orthonormalise where the game re-does lea eax,[esp+0x20] (the game's 0xFF270 never writes ESI); a.GetQuat: lea right, order wrong (6); esc271: (CMatrix*)a.row, *(CMatrix*)&a.row[0], a CMatrix* local, a const reference, forceinline pointer wrappers in either parameter order all 4 (mov eax,esi). The game re-leas &a after 0xFF270 at 0x15CDCB too, but keeps ESI across the call at 0x109A27, so ESI is known preserved; only the member call form re-leas here. Lead: 0x11B10 as a member of the quaternion (this = q in ECX, set up last; matrix in EAX); needs a header change. Before: the same shape as CCamRig::Prepare 0x15A970 (aim matrix steered by capped yaw/pitch steps, roll levelled, Orthonormalise), so expect the same slot-layout and register differences; tried: nothing yet)
// Re-aims the shot held in `out` at racer m_10: the quat/pos in out give the current pose; the yaw and
// pitch toward the racer are capped by steps scaled by out->m_10 (the fov), the roll is levelled, the
// fov follows FovFromDist of the distance to the racer, and the new pose is stored back.
void C_vt_003A9AB8::V04(CCamOut *out, float dt)
{
    if (m_20 != 0)
        return;
    CMatrix rot;
    CAimRacerBody *racer = (CAimRacerBody *)((char *)g_raceState.racers[m_10] + 0x10);
    CQuatPos *pose = (CQuatPos *)&out->quat;
    CMatrix a;
    a = pose->ToMatrix();
    CMatrix look;
    look = a;
    NormaliseLook(&look);
    CVec4 d;
    d.v = TransformPoint(look, racer->m_pos).v;
    float s = d.Length();
    float yaw = ATan2(d.x, d.GetZ()) * g_k395D78;
    s = d.y / s;
    float pn = 0.0f - ATan2(s, Sqrt(1.0f - s * s)) * g_k395D78;
    float step = out->m_10 / out->m_40->m_74 * g_camAimStep;
    float lim = out->m_10 * g_camAimLimit;
    if (Abs(yaw) > lim)
        yaw = yaw - UnitSignF(yaw) * lim;
    else
        yaw = 0.0f;
    if (Abs(pn) > step) {
        pn = pn - UnitSignF(pn) * step;
    } else {
        float r = a.row[2].y;
        float p2 = ATan2(r, Sqrt(1.0f - r * r)) * g_k395D78;
        float x2 = UnitSignF(p2) * step + pn;
        pn = (Abs(p2) > Abs(x2)) ? x2 : p2;
    }
    CVec4 d4;
    d4.v = _mm_sub_ps(racer->m_pos.v, a.row[3].v);
    CVec4 q;
    q.z = FovFromDist(d4.Length()) - out->m_10;
    q.x = pn;
    q.y = yaw;
    CVec4 ang;
    ang.v = q.v;
    out->m_10 = out->m_10 + ang.z;
    CVec4 saved;
    saved.v = a.row[3].v;
    a.row[3].v = _mm_setzero_ps();
    rot = CMatrix::Rotation(a.row[1], ang.y);
    {
        CMatrix t = a * rot;
        a = t;
    }
    rot = CMatrix::Rotation(a.row[0], ang.x);
    {
        CMatrix t = a * rot;
        a = t;
    }
    float roll;
    if (Abs(a.row[0].y) <= g_k384208) {
        roll = (a.row[1].Dot(g_camUp) < 0.0f) ? 180.0f : 0.0f;
    } else {
        float r = a.row[0].y;
        roll = 0.0f - ATan2(r, Sqrt(1.0f - r * r)) * g_k395D78;
    }
    rot = CMatrix::Rotation(a.row[2], roll);
    {
        CMatrix t = a * rot;
        a = t;
    }
    a.row[3].v = saved.v;
    a.Orthonormalise();
    GetQuatOf(pose->rot, a);
    pose->pos.v = a.row[3].v;
}

// mvp_loop52 draft constants (.rdata of 0x15F5E0).
static const float kShotMinDist = 15.0f;        // 0x003B16B4
static const float kShotMaxDist = 50.0f;        // 0x003B16B8
#define kShotSide g_k3A7F34                     // 0x003A7F34 10.0f side offset of the far edge (mode 1)
static const float kShotEyeHeight = 4.25f;      // 0x003A1514 (mode 1)
static const float kShotFovAhead = 60.0f;       // 0x003B17E8 (mode 1)
static const float kShotRoadsideHeight = 2.5f;  // 0x003A2D50 (mode 0)
#define kShotFovRoadside g_k3A795C              // 0x003A795C 25.0f (mode 0)

// (f22a: RoadFind 0x1752A0 lives in its home TU, src/ai/ai_016.cpp; the MVP copy that sat here is gone)

// The arguments are references: the game reads the members again in each arm (k2p).
static __forceinline CVec4 ShotLanePoint(const int &side, const unsigned short &node, CRoadSeg *const &seg)
{
    CVec4 v;
    if (side == 1)
        ((CAILaneView *)seg)->Right0(node, &v);
    else
        ((CAILaneView *)seg)->Right1(node, &v);
    v.Normalise();
    return v;
}

// FUNCTION: 0x0015f5e0?V02@C_vt_003A9AB8@@UAE_NPAUCCamOut@@@Z (MATCH since m16r, 22 -> 0: `m_1C == 0` in an int in front and NO `seg` local, m_08 read in the call itself, plus the volatile g_camAimLimit; history: m15r unchanged, 21 forms on top of the volatile g_camAimLimit: `m_1C == 0` in an int before `seg` gives the game's `sete al` and push order, but the seg / node reads go wrong (106); m8r unchanged, 43 forms of the last BlendKeys on top of the volatile g_camAimLimit (16): m_1C == 0 as a local or a ternary, equal arms on each argument 16-218, `m_1C ? m_18 : m_18` gives other registers but 35; m4c unchanged, 47 forms: 16 with g_camAimLimit read through volatile, not kept; k2p 103 -> 22: BlendKeys writes
// its two points through a pointer (so the members are read again after it), `seg` read before the last BlendKeys with ShotLanePoint's arguments by
// reference (46; either alone 183-224), the mode-0 tail in an `if (m_20 == 0)` block, which gives every stack slot of the game. Left: `sete al` (ours cl) and
// the push order of the last BlendKeys, `lim`'s operand order (4 forms, no effect). i9p unchanged, 16 forms: references or
// pointers to m_08 / m_18, m_1C == 0 written otherwise, the lim product in 3 operand orders (all 103); ShotLanePoint inline in the
// body 208, its arguments by reference 163. The callees write what the game's do. i8p 148 -> 103: RoadWalk without its pin; one `look` for both modes 117, the tail of mode 0 in a helper 153. i5p 440 -> 148 (~2,100 climbed forms + 60 by hand): mode 1 keeps the eye and the
// pose in one matrix as V04 0x15DCB0 does (`look = CamLookAt(&look, ..)`), the way ahead is scaled and added in d itself; mode 0 reads both node indices
// before the first search, takes both BlendKeys results before subtracting the racer's position, adds the lane point last; the yaw reads d.GetZ(), `rel` is a const
// reference, the roll is named (its Rotation result then has a slot of its own: frame 0x234). Left: the game reads m_1C / m_18 / m_08 again after mode 0's
// last BlendKeys (ours keeps them in registers; exposing w or an array changes nothing), the clamps' slots, mode 1's matrix slot. h18a 506 -> 440: RoadWalk's
// frac and idx without pins (474), road->m_track read into a local before the first BlendKeys; h11a 515 -> 506: `rel` by Vec4Sub, the roll written
// in the Rotation call (252 climbed forms); left: EBX / ESI for +0x18 / +8 swapped, the three clamp slots, the node index in EDI; w60d 555 -> 515 with a HARNESS repair only (harness/camera/cameratuning.drv.cpp: the RoadFind stand-in stores a global, so its callers cannot keep a memory load or the Score result across it: mode 0's XMM4 forward is gone, the game re-reads [this+0xC]; the real RoadFind is a pure leaf in the harness but the game's callers treat it as writing memory); tried and reverted (w60d): `unsigned short n = load; m_18 = n;` before the stores (533) and `m_18 = load; n = m_18;` right after it (543; the game forwards the loaded DX into n with a late zero-extension, ours reloads [esi]; that extra read gives &m_18 4 references against the game's 3, hence the ESI/EBX home swap), a file-local ClampF taking (lo, hi, x) for the slot order lo 0x10 / hi 0x18 / x 0x24 (515, no change); w53c 555 unchanged (insns 614 of 626, skeleton diff 92): the node test reads `CRoadNode *nd = m_08->Node(m_18)` / `nd->m_seg[1]` (same code as the byte offsets, readable); tried and reverted: the eye copied as four scalar `from.row[3].x = m.x ..` statements gives the game's four integer-register copy and one insn less (627 of 626) but `from` drops to the bottom of the frame (0x244, 618); `float *frac = &m_0C; *frac = Score(..)` (685); left: mode 0 keeps the Score result in XMM4 and reads it for both BlendKeys calls where the game re-reads [this+0xC] (the value is forwarded across the two RoadFind calls in ours: the game does not forward it, cause not found), ClampF slot order (game lo 0x10 / hi 0x18 / x 0x24); w49a 597 -> 555, frame now 0x234 = the game's: mode 1 copies the Lerp midpoint into the eye (`from.row[3] = m`, the game's four integer-register copy right after the Lerp) BEFORE the AILaneRight3 / Normalise / t computation, and adds the eye height with `from.row[3].y = from.row[3].y + kShotEyeHeight` after t (the game reads [eye.y] there); `CVec4 m; m = Lerp()` gives the same code as `CVec4 m = Lerp()`; `from.row[3] = Lerp(..)` with t read from `from.row[3]` gives the game's GPR copy straight from the Lerp slot but puts `from` at the top of the frame (572, 163 !s rows) -- the game keeps both a Lerp slot m (0x40, re-read for t) and an eye copy, so m is a variable, the copy is GPR; left: slot order (ClampF's x/lo/hi slots 0x24/0x10/0x18 in the game vs 0x10/0x18/0x24, `this` at [esp+0x1c] vs 0x20), ebx/esi homes of &m_08/&m_18; previously: w39c 966 -> 597 (insns 622 of 626, skeleton diff 208 -> 86), structural repair of the MVP draft: `switch (m_20) { case 1: .. case 0: .. }` with case 1 FIRST (the game tests 0 then 1 with `sub ecx,0; je; dec ecx; jne` and lays case 1 out first); the distance clamps are core/maths.h ClampF(x, 15, 50) (the game's stack-slot maxss/minss; 966 -> 828); the lane arms write ONE vector q in place (`Right0(n, &q); q.Normalise(); q = p + q * kShotSide`, so VC merges the identical tails as the game does; operator*(float) = the spill + lea + movss chain; the old per-arm `v` locals gave duplicated tails) 828 -> 614; the shot's mid point is `Lerp(p, q, 0.5f)` (the game's esi/edi pointer asm, exact); `from` has only row 3 written (CamLookAt reads the eye; the draft's identity rows were extra stores); `CMatrix look; look = CamLookAt(..)` (the game copies the four rows out of the return slot); mode 0 builds `a`/`look` rows from g_vecX/Y/Z (`.v` movaps loads, the game reads .rdata 0x3F8110..), `{ CMatrix t = a * rot; a = t; }` for the three products (as V04 0x160080), `rel.Dot(*(CVec4 *)(rc + 0x10))` without a fwd copy. Left (597): stack-slot rows (frame 0x234 vs 0x224, 183 !s rows), regalloc (ebx/esi home swap for &m_18/&m_08, edx/ecx), and mode 0 caches the Score result in XMM4 (`movaps xmm4,xmm0`) where the game stores it and re-reads `[this+0xc]` for each BlendKeys argument (not found; RoadFind/BlendKeys real bodies are linked, Score is a stand-in: mode 1's re-reads agree); the lim/step order: with lim first VC turns step into (g_camAimStep / m_74) * m_10, with step first lim's multiply operands swap (`movss xmm3,[m_10]; mulss xmm3,[g_camAimLimit]`); tried `lim = m_10 * g_camAimLimit` (same))
// Activates the shot (CPlayerFlow::Func_167CE0 calls slot 2 with flow+0x250 when it switches to this camera; the
// race finish switches to it). The shot follows racer m_10's road position (m_08/m_18, the fraction m_0C from the
// key score). Mode 1: a point 15..50 m (the racer's +0x64) ahead on the road, halfway to the road's edge, looks
// further along the road from 4.25 m up (fov 60). Mode 0: the farther of the two neighbouring roads (or the side
// the racer's road continues on) at 2 x speed (15..50 m) ahead, 2.5 m up at the lane edge, aimed at the racer
// with capped steps (as V04), fov 25, then Place(out, 5).
bool C_vt_003A9AB8::V02(CCamOut *out)
{
    CAimRacer *racer = (CAimRacer *)g_raceState.racers[m_10];
    char *rc = (char *)racer;
    m_18 = *(unsigned short *)(rc + 0x18C8);
    m_08 = *(CRoadSeg **)(rc + 0x18C4);
    m_0C = ((CKeyHandle *)m_08)->Score(m_18, (CKeyCtx *)&racer->m_pos);
    switch (m_20) {
    case 1: {
        float ahead = ClampF(*(float *)(rc + 0x64), kShotMinDist, kShotMaxDist);
        m_18 = *(unsigned short *)(rc + 0x18C8);
        m_08 = *(CRoadSeg **)(rc + 0x18C4);
        m_0C = 0.0f;
        unsigned short n = m_18;
        unsigned char sid = m_08->m_id;
        RoadFind(m_08, n, 0, &sid, &n, true);
        CRoadSeg *road = &g_roadSegs[sid];
        RoadWalk(ahead, &m_0C, &road, &n, 0);
        CVec4 p;
        p.v = BlendKeys(n, (CKeyIndex *)road->m_track, 1, m_0C).v;
        CRoadNode *nd = m_08->Node(m_18);
        CVec4 q;
        if (nd->m_seg[1] == 0xFF) {
            ((CAILaneView *)road)->Right0(n, &q);
            q.Normalise();
            q.v = _mm_add_ps(p.v, (q * kShotSide).v);
        } else if (nd->m_seg[0] == 0xFF) {
            ((CAILaneView *)road)->Right1(n, &q);
            q.Normalise();
            q.v = _mm_add_ps(p.v, (q * kShotSide).v);
        } else {
            unsigned short n2 = n;
            CRoadSeg *seg2 = road->Step(&n2, 1);
            q = BlendKeys(n2, (CKeyIndex *)seg2->m_track, 0, m_0C);
        }
        CMatrix look;       // only the eye (row 3) is read by CamLookAt: rows 0-2 stay unset as in the game
        look.row[3] = Lerp(p, q, 0.5f);
        CVec4 d;
        AILaneRight3(n, (CAILaneView *)road, &d);
        d.Normalise();
        d = d * ahead;
        d = Vec4Add(d, look.row[3]);
        look.row[3].y = look.row[3].y + kShotEyeHeight;
        look = CamLookAt(&look, &d, &g_camUp);
        out->Pose().FromMatrix(look);
        out->m_10 = kShotFovAhead;
        break;
    }
    case 0: {
        m_18 = *(unsigned short *)(rc + 0x18C8);
        m_08 = *(CRoadSeg **)(rc + 0x18C4);
        m_0C = ((CKeyHandle *)m_08)->Score(m_18, (CKeyCtx *)&racer->m_pos);
        unsigned short nA = m_18, nB = m_18;    // both before the first search, as in the game
        unsigned char sidA = m_08->m_id;
        RoadFind(m_08, nA, 0, &sidA, &nA, true);
        CRoadSeg *roadA = &g_roadSegs[sidA];
        unsigned char sidB = m_08->m_id;
        RoadFind(m_08, nB, 1, &sidB, &nB, true);
        CRoadSeg *roadB = &g_roadSegs[sidB];
        if (roadA == m_08)
            m_1C = 0;
        else if (roadB == m_08)
            m_1C = 1;
        else {
            CVec4 da, db;
            da = BlendKeys(nA, (CKeyIndex *)roadA->m_track, 1, m_0C);
            db = BlendKeys(nB, (CKeyIndex *)roadB->m_track, 0, m_0C);
            da = Vec4Sub(da, racer->m_pos);
            db = Vec4Sub(db, racer->m_pos);
            if (da.Length() > db.Length()) {
                m_18 = nA;
                m_08 = roadA;
                m_1C = 0;
            } else {
                m_18 = nB;
                m_08 = roadB;
                m_1C = 1;
            }
        }
        float dist = ClampF(*(float *)(rc + 0x64) * 2.0f, kShotMinDist, kShotMaxDist);
        RoadWalk(dist, &m_0C, &m_08, &m_18, m_1C);
        CVec4 w;
        int entry = m_1C == 0;      // m16r: the end of the segment, worked out before m_08 is read
        w.v = BlendKeys(m_18, (CKeyIndex *)m_08->m_track, entry, m_0C).v;
        CVec4 r = ShotLanePoint(m_1C, m_18, m_08);
        w.v = _mm_add_ps(w.v, (r * 1.0f).v);
        w.y = w.y + kShotRoadsideHeight;
        out->pos = w;
        break;
    }
    }
    if (m_20 == 0) {    // a block of its own: its locals share stack slots with mode 1's (k2p)
        // Mode 0: aim the roadside shot at the racer (the V04 steps without the pitch fallback).
        out->m_10 = kShotFovRoadside;
        CMatrix a;
        a.row[0].v = g_vecX.v;
        a.row[1].v = g_vecY.v;
        a.row[2].v = g_vecZ.v;
        a.row[3] = out->pos;
        CMatrix look;
        look.row[0].v = g_vecX.v;
        look.row[1].v = g_vecY.v;
        look.row[2].v = g_vecZ.v;
        look.row[3].v = a.row[3].v;
        NormaliseLook(&look);
        CVec4 d;
        d.v = TransformPoint(look, racer->m_pos).v;
        float len = d.Length();
        float yaw = ATan2(d.x, d.GetZ()) * g_k395D78;
        float s = d.y / len;
        float pn = 0.0f - ATan2(s, Sqrt(1.0f - s * s)) * g_k395D78;
        float step = out->m_10 / out->m_40->m_74 * g_camAimStep;
        // m16r: MATCH_VOLATILE: the game loads the limit first, every plain form loads m_10 first (6)
        float lim = *(MATCH_VOLATILE float *)&g_camAimLimit * out->m_10;
        if (Abs(pn) > step)
            pn = pn - UnitSignF(pn) * step;
        else
            pn = 0.0f;
        const CVec4 &rel = Vec4Sub(a.row[3], racer->m_pos);
        yaw = (((CVec4 *)(rc + 0x10))->Dot(rel) > 0.0f) ? lim + yaw : yaw - lim;
        CVec4 saved;
        saved.v = a.row[3].v;
        a.row[3].v = _mm_setzero_ps();
        CMatrix rot;
        rot = CMatrix::Rotation(a.row[1], yaw);
        {
            CMatrix t = a * rot;
            a = t;
        }
        rot = CMatrix::Rotation(a.row[0], pn);
        {
            CMatrix t = a * rot;
            a = t;
        }
        float r0 = a.row[0].y;
        float roll = 0.0f - ATan2(r0, Sqrt(1.0f - r0 * r0)) * g_k395D78;    // named: its Rotation result gets a slot of its own (i5p)
        rot = CMatrix::Rotation(a.row[2], roll);
        {
            CMatrix t = a * rot;
            a = t;
        }
        a.row[3].v = saved.v;
        a.Orthonormalise();
        out->Pose().FromMatrix(a);
        Place((CCamPath *)out, (int)out->m_40, 5.0f, m_14);
    }
    return true;
}

// FUNCTION: 0x00160690
CReplaySlot *AcquireSlot(unsigned __int64 id)
{
    CReplayCam *cam = (CReplayCam *)g_replayCameraBase;
    CReplaySlot *a = &cam->m_slots[0];
    CReplaySlot *b = &cam->m_slots[1];
    if (a->m_id == id)
        return a;
    if (b->m_id == id)
        return b;
    CReplaySlot *s;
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
    CReplayCam *cam = (CReplayCam *)g_replayCameraBase;
    CReplaySlot *a = &cam->m_slots[0];
    CReplaySlot *b = &cam->m_slots[1];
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

extern const char kCameraCfgDir[] = "../Export/ValueDB/Camera/";    // 0x003A15DC (p5x: a constant array in the game)

// FUNCTION: 0x00160790
// Builds "../Export/ValueDB/Camera/<id>.cfg" into the slot (the slot's CgsID is at +0xA0, the path at +0xA8).
void BuildSlotPath(CReplaySlot *s)
{
    char name[CGSID_MAX_CHARS + 1];
    CgsIDToString(s->m_id, name);
    for (char *p = name + CGSID_MAX_CHARS - 1; *p == ' ' && p >= name; p--)
        *p = 0;
    char *path = (char *)s + 0xA8;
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
void InitSlot(CReplaySlot *s)
{
    BuildSlotPath(s);
    float *f = (float *)s;
    const char *cfg = (const char *)s + 0xA8;
    {
        float *bumper = &f[12];
        bumper[1] = bumper[0] = 0.0f;
        bumper[2] = 0.0f;
        f[16] = 0.0f; f[17] = 0.0f; f[18] = 0.0f;
        RegisterVector("Camera Offset", "Camera/Bumper/", bumper, cfg);
    }
    float *look = f;
    // Chained stores through a second copy of the pointer: the game stores the Look Back zeros before
    // pushing the Register args (plain stores, or a chain through `look` alone, move them after the pushes).
    float *look0 = look;
    look[1] = look0[0] = 0.0f;
    f[4] = look[2] = 0.0f;
    f[5] = 0.0f; f[6] = 0.0f;
    RegisterVector("Camera Offset", "Camera/Look Back/", look, cfg);
    float *camOff = &f[24];
    camOff[0] = 0.0f; camOff[1] = g_k3A69B8; camOff[2] = -6.8f;
    float *focus = &f[28];
    focus[0] = 0.0f; focus[1] = g_k39B2B0; focus[2] = 2.0f;
    float *spring = &f[32];
    spring[0] = g_k387C04; spring[1] = g_k3A69C4; spring[2] = 5.0f;
    float *down = &f[36];
    *down = g_k3B03EC;
    RegisterVector("Camera Offset", "Camera/Follow/", camOff, cfg);
    RegisterVector("Focus Offset", "Camera/Follow/", focus, cfg);
    RegisterVector("Spring Coeff", "Camera/Follow/", spring, cfg);
    g_valueDB->m_registry.RegisterFloat("Down Angle", "Camera/Follow/", down, cfg, 0.0f, 0.0f, 0, 0);
}

// w16b: one inlined three-float store per vector (the game's per-vector unit). With the 18 stores of an effect block
// written out as plain `f[i] = k;` statements the scheduler hoists the Register argument pushes and `lea ebp` right
// behind the first vector (250); with one SetVec3 per vector they sink between the vectors as in the game (0).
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
    f[8] = g_k3A69C4;
    f[9] = 0.5f;
    RegisterVector("Spring Coeff", "Crash/HandyCam/", spring, cfg);
    RegisterVector("Damping", "Crash/HandyCam/", damping, cfg);
    g_valueDB->m_registry.RegisterFloat("Safe FOV Horiz", "Crash/HandyCam/", &f[8], cfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Safe FOV Vert", "Crash/HandyCam/", &f[9], cfg, 0.0f, 0.0f, 0, 0);
    float *sp0 = &f[12];
    SetVec3(sp0, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[16], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[20], 0.0f, 0.0f, 50.0f);
    SetVec3(&f[24], 150.0f, 150.0f, 150.0f);
    SetVec3(&f[28], 1.0f, 1.0f, 1.0f);
    SetVec3(&f[32], 0.0f, 0.0f, 0.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Burnout/Position/", sp0, cfg);
    RegisterVector("Damping", "InGame/Effect/Burnout/Position/", &f[16], cfg);
    RegisterVector("Force", "InGame/Effect/Burnout/Position/", &f[20], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Burnout/Angular/", &f[24], cfg);
    RegisterVector("Damping", "InGame/Effect/Burnout/Angular/", &f[28], cfg);
    RegisterVector("Force", "InGame/Effect/Burnout/Angular/", &f[32], cfg);
    float *sp1 = &f[36];
    SetVec3(sp1, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[40], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[44], 0.0f, 0.0f, 20.0f);
    SetVec3(&f[48], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[52], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[56], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunt/Position/", sp1, cfg);
    RegisterVector("Damping", "InGame/Effect/Shunt/Position/", &f[40], cfg);
    RegisterVector("Force", "InGame/Effect/Shunt/Position/", &f[44], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunt/Angular/", &f[48], cfg);
    RegisterVector("Damping", "InGame/Effect/Shunt/Angular/", &f[52], cfg);
    RegisterVector("Force", "InGame/Effect/Shunt/Angular/", &f[56], cfg);
    float *sp2 = &f[60];
    SetVec3(sp2, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[64], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[68], 0.0f, 0.0f, -20.0f);
    SetVec3(&f[72], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[76], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[80], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunted/Position/", sp2, cfg);
    RegisterVector("Damping", "InGame/Effect/Shunted/Position/", &f[64], cfg);
    RegisterVector("Force", "InGame/Effect/Shunted/Position/", &f[68], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Shunted/Angular/", &f[72], cfg);
    RegisterVector("Damping", "InGame/Effect/Shunted/Angular/", &f[76], cfg);
    RegisterVector("Force", "InGame/Effect/Shunted/Angular/", &f[80], cfg);
    float *sp3 = &f[84];
    SetVec3(sp3, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[88], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[92], 0.0f, 0.0f, 0.0f);
    SetVec3(&f[96], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[100], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[104], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Slam/Position/", sp3, cfg);
    RegisterVector("Damping", "InGame/Effect/Slam/Position/", &f[88], cfg);
    RegisterVector("Force", "InGame/Effect/Slam/Position/", &f[92], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Slam/Angular/", &f[96], cfg);
    RegisterVector("Damping", "InGame/Effect/Slam/Angular/", &f[100], cfg);
    RegisterVector("Force", "InGame/Effect/Slam/Angular/", &f[104], cfg);
    float *sp4 = &f[108];
    SetVec3(sp4, 15.0f, 15.0f, 15.0f);
    SetVec3(&f[112], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[116], 0.0f, 0.0f, 0.0f);
    SetVec3(&f[120], 15.0f, 15.0f, 15.0f);
    SetVec3(&f[124], 10.0f, 10.0f, 10.0f);
    SetVec3(&f[128], 0.0f, 0.0f, 20.0f);
    RegisterVector("Spring Coeff", "InGame/Effect/Shake/Position/", sp4, cfg);
    RegisterVector("Damping", "InGame/Effect/Shake/Position/", &f[112], cfg);
    RegisterVector("Force", "InGame/Effect/Shake/Position/", &f[116], cfg);
    RegisterVector("Spring Coeff", "InGame/Effect/Shake/Angular/", &f[120], cfg);
    RegisterVector("Damping", "InGame/Effect/Shake/Angular/", &f[124], cfg);
    RegisterVector("Force", "InGame/Effect/Shake/Angular/", &f[128], cfg);
}

// FUNCTION: 0x00161990
// Drops every ValueDB registration of the camera tuning block (52 variables, called from CB3World::Release).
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

// One step of the clip loader: opens Data\{Intro,After,Replay}.kfs, reads its 0x800-byte directory into
// buf, finds the record for the current event id, seeks to it and reads the clip.
struct CKfsRec { CgsID id; int size; int offset; };

// The work of the current state (inlined below, after the poll).
static __forceinline int KfsRunState(CKfsLoad *ld, void *buf, int mode)
{
    char path[64];
    char name[16];
    switch (ld->m_state) {
    case 0: {
        if (mode == 1)
            memcpy(path, "Data\\Intro.kfs", 15);
        else if (mode == 3)
            memcpy(path, "Data\\After.kfs", 15);
        else
            memcpy(path, "Data\\Replay.kfs", 16);
        ld->m_file = g_fileDevice->OpenFile(path, FILEOPEN_READ | FILEOPEN_ASYNC);
        ld->m_state = 1;
        break;
    }
    case 1:
        if (!ld->m_file) {
            ld->m_state = 0;
            return 0;
        }
        ld->m_file->Read(buf, 0x800);
        ld->m_state = 2;
        break;
    case 2: {
        const CKfsRec *rec = (const CKfsRec *)((int *)buf + 2);
        int count = ((const int *)rec)[-2];     // the record count stands in the 8 bytes in front of the records
        CgsID id;
        if (mode == 3) {
            sprintf(name, "%012d", FindVehicleIndex(g_tourEvent) + 1);
            id = CgsIDFromString(name);
        } else if (mode == 1) {
            id = g_tourEvent;
        } else {
            id = *(CgsID *)&g_raceState.f0c;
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
            ld->m_state = 0;
            return 0;
        }
        // matching: the two arms are the same on purpose. No test is left in the code, but the condition is one more use of
        // `count` (it then takes EDI and `rec` EBP) and the second arm one more of `i` (ECX).
        ld->m_file->Seek(i < count ? rec[i].offset : rec[i].offset, 1);
        ld->m_size = rec[i].size;
        ld->m_state = 3;
        return 1;
    }
    case 3:
        ld->m_file->Read(buf, ld->m_size);
        ld->m_state = 4;
        break;
    case 4:
        ld->m_file->Close();
        ld->m_file = 0;
        ld->m_state = 0;
        return 2;
    }
    return 1;
}

// FUNCTION: 0x00161de0
// l4c 14 -> MATCH: a `found` flag instead of the repeated `i >= count` test, and the record's offset read in two equal
// arms on `i < count`: that gives count EDI and rec EBP (EBP / EDI without it, 21 at best).
// h18a 139 -> 14: the state switch in an inlined helper (its returns get their own epilogues,
// buf is re-read from its stack home and EBP is pushed after the poll) and the count read through the record pointer.
// Older (171 -> 139 as one function): the address pins, the poll through a file local, the hit handled after the loop.)
int __stdcall KfsLoadStep(CKfsLoad *ld, void *buf, int mode)
{
    CONV_STACK_ASM(ld);
    if (ld->m_file) {
        switch (ld->m_file->Poll()) {
        case 3:
            ld->m_state = 0;
            return 0;
        case 0:
        case 2:
            return 1;
        }
    }
    return KfsRunState(ld, buf, mode);
}

// FUNCTION: 0x00160ad0
// Drops the slot's six registered values.
void ClearSlot(CReplaySlot *s)
{
    UnregisterValue((char *)s + 0x30);
    UnregisterValue(s);
    UnregisterValue((char *)s + 0x60);
    UnregisterValue((char *)s + 0x70);
    UnregisterValue((char *)s + 0x80);
    UnregisterValue((char *)s + 0x90);
}

// The point a shot looks at: the live subject position when the timer is low, else the cached
// one. One Emit call: the compiler tail-duplicates it per branch. Writing two Emit calls makes `this`
// arrive in ECX and get copied to ESI (a register forwarded at two call sites is not homed directly).
static inline CVec4 SubjectPos(const CShotSubject *s)
{
    if (g_k3A69C4 > s->m_timer) {
        CVec4 r;
        r.v = s->m_live->m_pos.v;
        return r;
    }
    return s->m_cached;
}

// FUNCTION: 0x00162a30
// CQuatPos::ToMatrix is called out of line (0x13E50, a plain function, see core/matrix.h); the
// assignment (not copy-initialisation) reads the rows through the returned pointer.
bool Place(CCamPath *p, int a, float s, int b)
{
    CMatrix m;
    m = p->m_pose.ToMatrix();
    CVec4 pos = Vec4Add(m.row[3], m.row[2] * s);
    return PlaceAt(p, &pos, (const CCamLens *)a, b);
}

// FUNCTION: 0x00162f60
// Builds the camera basis in ctl (a CMatrix: right, up, at, pos): looks along `look` flattened to the
// horizontal plane (straight down +Z when it is nearly vertical), up is the world up.
void Emit(CCamCtl *ctl, CShotSubject *s, const CVec4 *look)
{
    CMatrix *m = (CMatrix *)ctl;
    CVec4 *at = &m->row[2];
    m->row[0] = g_vecX;
    m->row[1] = g_vecY;
    m->row[2] = g_vecZ;
    m->row[3] = g_vecOrigin;
    SubjectEye(s, &m->row[3]);
    m->row[1] = g_camUp;
    if (Abs(look->y) > g_k3A69C0) {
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


// FUNCTION: 0x001630d0
// esc150: matched with FLT_MAX read from the .rdata constant 0x3B172C (defined outside LTCG, so the no-hit
// compare is not folded and FLT_MAX stays in XMM4) and the stream indexed in each call (imul in place + lea).
// Snaps a position to the ground: casts a 60 m vertical segment (30 above to 30 below) through the lighting
// block holding it, taking the nearest hit ShotAllowed accepts; y moves by that distance.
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
    float best = g_k3B172C;
    range[1] = best;
    int slot = WorldSectionAt(&g_worldStreams[stream], pos);
    SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
    if (block) {
        ((CShotTree *)block->m_A0)->Cast(seg, ShotAllowed, range);
        best = range[1];
    }
    if (best != g_k3B172C)
        out.y += best;
    return out;
}

// FUNCTION: 0x00162350 ?RecipExtent@CMoveSegment@@QBE?AUCVec4@@XZ
// Per-axis reciprocal of the segment's extent (to - from); a near-zero extent gives FLT_MAX. A member (esc102):
// both game call sites (0x1AFA8C, 0x1AFD91) set up the hidden return slot before `this`.
// t3x: the inline copy: its two callers (0x1AF980, 0x1AFC90) keep no XMM register over the call.
extern inline __declspec(noinline) CVec4 CMoveSegment::RecipExtent() const
{
    CVec4 d = Vec4Sub(to, from);
    CVec4 r;
    if (Abs(d.x) <= g_k384208) r.x = 3.402823466e+38f; else r.x = 1.0f / d.x;
    if (Abs(d.y) <= g_k384208) r.y = 3.402823466e+38f; else r.y = 1.0f / d.y;
    if (Abs(d.z) <= g_k384208) r.z = 3.402823466e+38f; else r.z = 1.0f / d.z;
    return r;
}

// FUNCTION: 0x001631e0
// esc150: matched as 0x1630D0 (FLT_MAX via g_k3B172C, g_worldStreams[stream] in each call).
// The short variant of SnapToGroundShort: the segment runs from 5 m above the position down to it.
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
    float best = g_k3B172C;
    range[1] = best;
    int slot = WorldSectionAt(&g_worldStreams[stream], pos);
    SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
    if (block) {
        ((CShotTree *)block->m_A0)->Cast(seg, ShotAllowed, range);
        best = range[1];
    }
    if (best != g_k3B172C)
        out.y += best;
    return out;
}

// FUNCTION: 0x00163440 ?BlendKeys@@YA?AUCVec4@@GPAUCKeyIndex@@HM@Z
// h1g MATCH (18 -> 0, after about 90 forms in earlier batches): the two points are copied into a CVec4 v[2] array
// (v[0] first) once both indices are in locals and the point base has been read. Two named CVec4 locals (31) or
// references (22) put the base in EDI and swap XMM0 / XMM1; v[1] first 4; index expressions inside the copies 27.
// The point `t` of the way from key i to key i + 1 along end `base` (0 / 1) of the key line.
CVec4 BlendKeys(unsigned short i, CKeyIndex *tbl, int base, float t)
{
    unsigned ia = ((const CKeyPair *)tbl->m_idx)[i].k[base], ib = ((const CKeyPair *)tbl->m_idx)[i + 1].k[base];
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 v[2];
    CVec4 *p = v;       // written through a pointer: the callers read their members again after the call (0x15F5E0, k2p)
    p[0].v = pts[ia].v;
    p[1].v = pts[ib].v;
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

// BlendKeys as the game expands it inside KeyApply and SubjectEye.
static __forceinline CVec4 BlendKeysInl(unsigned short i, CKeyIndex *tbl, int base, float t)
{
    unsigned ia = ((const CKeyPair *)tbl->m_idx)[i].k[base], ib = ((const CKeyPair *)tbl->m_idx)[i + 1].k[base];
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 v[2];
    v[0].v = pts[ia].v;
    v[1].v = pts[ib].v;
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

// The part of CKeyHandle ProjectOnKeyLine reads.
struct CKeyHandleTable
{
    char       pad00[4];
    CKeyIndex *m_tbl;           // +0x04
};

// The point on the key line nearest ctx: the key pair of h at idx is lerped by f between g_pickupState[4]
// points into a line (a, b) (two BlendKeys, inlined), and ctx is projected onto it.
// h1g: the table is read from the handle in both calls. VC merges the two m_tbl loads but then no longer merges the
// m_idx loads behind them, and the game has exactly that; a `tbl` local merges both (0x162D70 38, 0x1632E0 68 vs 0 / 0).
static __forceinline CVec4 ProjectOnKeyLine(CKeyHandle *h, unsigned short idx, float f, const CVec4 *ctx)
{
    CVec4 a = BlendKeysInl(idx, ((CKeyHandleTable *)h)->m_tbl, 0, f);
    CVec4 b = BlendKeysInl(idx, ((CKeyHandleTable *)h)->m_tbl, 1, f);
    CVec4 dir = Vec4Sub(b, a);
    dir.Normalise();
    float d = dir.Dot(Vec4Sub(*ctx, a));
    return Vec4Add(a, dir * d);
}

// The shot subject as SubjectEye sees it.
struct CShotLiveEye
{
    char  pad00[0x30];
    CVec4 m_pos;                // +0x30
};
struct CShotSubjectEye
{
    char          pad00[0x204];
    CShotLiveEye *m_live;       // +0x204
    char          pad208[0x215 - 0x208];
    unsigned char m_mode;       // +0x215
    char          pad216[0x13F4 - 0x216];
    CKeyObj      *m_key;        // +0x13F4
};

// esc481: built everywhere now (was B3_MVP || B3_FINAL_DRAFTS only; mvploop20 found it as a per-frame trap of the
// race camera C_vt_003A9C28::V04 when stubbed). The convention is SAME (p=EAX, pos=ECX, lens/stream on the stack) and
// Place 0x162A30 stays MATCH. The cause was the source order of pos's and stream's first uses (see the call below).
// FUNCTION: 0x00162a90
// h3g MATCH (79 -> 0): ext.x is built in place, one factor per statement, instead of a scalar hx (-72), and the ray runs
// from the far corner back to the lens plane: seg[0] is the far end (-7). The old order was a behaviour bug (the hit
// fraction was measured from the wrong end); f13b's missed difference rows were the swapped slots 0x50 / 0x60.
// History: esc481 227 -> 188, conv SAME: the game keeps the matrix rows 2/3 in XMM4/XMM6
// across WorldSectionAt and the dot reads them (ours reloads m.row[2]/[3] from the stack), 1.0 in XMM5, and pos/lens
// in EDI/ESI (ours ESI/EDI); tried earlier (p534/esc471): range declared first/after ToMatrix, WorldSectionAt before
// ToMatrix, pos dereferenced first, pos copied to a local; esc578 188 -> 187: `fov * 0.5f * pi/180` in one expression
// was folded to one multiply by pi/360 (tools/datacheck.py --report FLOAT row), the half-fov is its own statement;
// f13b 187 -> 79: (1) the driver's WorldSectionAt stand-in wrote sink globals; the game's 0x1AD4A0 only reads
// (rocallee READONLY-WRITES), which is why the game keeps rows 2/3 in registers across the call: read-only
// stand-in whose four float temporaries give the XMM0..3 clobber set (an __asm clobber helper counts as a
// writer; without the clobbers SnapToGround 0x1630D0 / 0x1631E0 lose their MATCH); (2) ext.y / ext.z use the
// l74 / l84 locals (they re-read lens); (3) `if (range != 1.0f) { .. return true; } return false;` is the
// game's block order; (4) l70 is read before the dot and l74 / l84 after it (the game reuses row 2's XMM4
// for l74).
// Moves the pose forward along its view axis to the first surface the frustum's four corner rays hit: each
// corner (half-extents from the lens fov/aspect at the lens distance) is cast `depth` along the view axis
// through the world block under `pos`; the shortest accepted hit fraction moves the pose's position.
bool PlaceAt(CCamPath *p, const CVec4 *pos, const CCamLens *lens, int stream)
{
    CONV_STACK(lens);
    CONV_STACK(stream);
    CMatrix m;
    m = p->m_pose.ToMatrix();
    float range = 1.0f;
    // esc481: the stream index inside the call (the stdcall arguments are evaluated right to left, so pos is
    // used first and wins ECX; a separate `ws = &g_worldStreams[stream]` statement before it gave stream ECX).
    int slot = WorldSectionAt(&g_worldStreams[stream], pos);
    CWorldStream *ws = &g_worldStreams[stream];
    float l70 = lens->m_70;
    float along = Vec4Sub(*pos, m.row[3]).Dot(m.row[2]);
    float l74 = lens->m_74, l84 = lens->m_84;
    float depth = along - l84;
    float halfFov = lens->m_6c * 0.5f;   // a separate statement: in one expression VC folds 0.5f * pi/180 (esc435)
    CVec4 ext;
    ext.x = Tan(halfFov * 0.017453292f);
    ext.x *= l70;
    ext.x *= l84;
    ext.y = ext.x / l74;
    ext.z = l84;
    CVec4 seg[2];
    for (int i = 0; i < 4; i++) {
        switch (i) {
        case 1:
        case 3:
            ext.x = 0.0f - ext.x;
            break;
        case 2:
            ext.y = 0.0f - ext.y;
            break;
        }
        // cast from the far end back towards the lens plane, so the hit fraction is measured from the far end
        seg[1] = TransformPoint(m, ext);
        seg[0] = Vec4Add(seg[1], m.row[2] * depth);
        SStreamBlock *block = ws->ReadyB(slot);
        if (block)
            ((CShotTree *)block->m_A0)->Cast(seg, (bool (*)(CShotPick *, float *))ShotAllowed2, &range);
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
// h1g MATCH (64 -> 0): the whole difference was in the two inlined helpers (see BlendKeysInl / ProjectOnKeyLine).
// Where a shot's eye sits: the live position, or (modes 1-3, not in a replay) that position projected
// onto the key line of the subject's key object. Mode 1 reads the stored fraction, 2 and 3 score it.
void SubjectEye(CShotSubject *s, CVec4 *out)
{
    CShotSubjectEye *e = (CShotSubjectEye *)s;
    CShotLiveEye *live = e->m_live;
    if (!g_game.IsShowingReplay() && (e->m_mode == 1 || e->m_mode == 2 || e->m_mode == 3)) {
        CKeyObj *o = e->m_key;
        unsigned short idx = o->m_18C8;
        CKeyHandle *h = (CKeyHandle *)o->m_18C4;
        float f;
        if (e->m_mode == 1)
            f = *(float *)((char *)o + 0x18CC);
        else
            f = h->Score(idx, (CKeyCtx *)&live->m_pos);
        *out = ProjectOnKeyLine(h, idx, f, &live->m_pos);
        return;
    }
    *out = live->m_pos;
}

// FUNCTION: 0x00162ef0
void CCamCtl::Select(CShotSubject *s)
{
    CVec4 pos = SubjectPos(s);
    Emit(this, s, &pos);
}

// FUNCTION: 0x00163040
bool ShotAllowed(CShotPick *p, float *range)
{
    unsigned short flags = p->m_60->m_flags;
    unsigned type = flags & 0xFF;
    if (type != 0x22 && type != 0x23 && type != 0x24 && type != 0x20 && !(flags & 0x800)) {
        float d = p->m_04 - range[0];
        if (p->m_14 > 0.5f) {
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

// FUNCTION: 0x001632e0
// h1g MATCH (107 -> 0): BlendKeysInl / ProjectOnKeyLine as below BlendKeys, and no CONV_STACK on arg / ctx / idx (with
// them the `lea edx,[ecx+eax]` of the key pair has its operands exchanged: 1).
// h in EAX, f in XMM3; arg is the hidden return slot (a CVec4 *), returned in EAX.
unsigned KeyApply(CKeyHandle *h, unsigned arg, CKeyCtx *ctx, unsigned short idx, float f)
{
    *(CVec4 *)arg = ProjectOnKeyLine(h, idx, f, (const CVec4 *)ctx);
    return arg;
}

// FUNCTION: 0x001633f0
unsigned KeyUpdate(CKeyObj *o, unsigned arg, CKeyCtx *ctx)
{
    unsigned short idx = o->m_18C8;
    CKeyHandle *h = KeyLookup(idx, o->m_18C4, &idx, ctx);
    float f = h->Score(idx, ctx);
    KeyApply(h, arg, ctx, idx, f);
    return arg;
}

// The racer's car as the mount camera sees it: its pose matrix is at +0x204.
struct CMountCar
{
    char           pad00[0x204];
    const CMatrix *m_mat;               // +0x204
};

// FUNCTION: 0x00163d60
// esc337 MATCH: the 0.5 splat is its own named float + _mm_load1_ps declared right after the divide
// (gives the game's slot reuse with 3.0 and the early tangent load); history: (the game loads k[0].pos, k[1].pos and k[1].tan up front into xmm0/xmm2/xmm3, spills the 3.0 splat to [esp+8] before the subtract, and builds the 0.5 splat before the divide (ours after the subtract); the dt copy sits at [esp+0xc] in ours and [esp+8] in the game; tried: DivSplat forceinline, copy-first m1, vectors-up-front locals, d copy then -=, dt local early/late, r = (q-tan)*0.5 split, hoisted half/three locals, 14 variants in all; best kept = r-split with half_top ordering; suspect: the game's source computes the 0.5 scale or the tangent through a shared helper that hoists its operand loads, as BuildTangents 0x163870 does; esc265 (ddc's shape): `d *= 3.0f`, a copy q = d passed to DivSplat (without the copy 55), r assigned after declaration, `return r * 0.5f`: 55 -> 35; left: k[1].tan loaded late (the game loads it up front into xmm3) and the 0.5 splat/dt slots swapped; best score 35)
CVec4 CKey::Tangent(int i)
{
    CKey *k = this + i;
    CVec4 d = Vec4Sub(k[1].pos, k[0].pos);
    d *= 3.0f;
    CVec4 q = d;
    CVec4 r;
    r = DivSplat(q, k->dt);
    float h = 0.5f;
    __m128 hv = _mm_load1_ps(&h);
    r = Vec4Sub(r, k[1].tan);
    r.v = _mm_mul_ps(r.v, hv);
    return r;
}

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

// FUNCTION: 0x0015f0a0
// h3g: 16 -> MATCH with AILaneRight2 0x1744F0 taking (view, node, out) instead of (node, view, out).
// h1g: the eye is row 3 of the pose matrix itself (`pose.row[3] = TransformPoint(..)`, the game's slot 0x80 inside the
// matrix at 0x50), not a CVec4 q: with no block scopes that gives the game's frame (63 -> 30). car and live are read
// before out->m_10 is written. The look-at point is its own vector (`at`; 24 -> 17), `rise` is named (row.y + h operand
// order), and the pose's position comes from the LookBasis copy r, not from the matrix GetQuat reads (17 -> 16).
// The last 16 were the spill of car: the game loads m_drv into ECX and spills EAX after it. Tried for it, no change: a CShotSubject local, a view / node local, live declared before its load, the 60.0f named
// (31), car re-read from g_slotCars (57).
// Enter (slot 2): the orbit camera's first pose. Same maths as Update but the basis is built facing along the
// lane (AILaneRight2 + Emit), there is no ground snap and no Place; mvploop86: with this a trap the takedown
// camera (CFlowTimer::Apply -> state Enter) kept a zero pose and the screen went white.
bool C_vt_003A94FC::V02(CCamOut *out)
{
    CFollowCar *car = (CFollowCar *)g_slotCars[m_slot].car;
    CFollowLive *live = car->m_live;
    out->m_10 = 60.0f;
    m_50 = m_54;
    CVec4 right;
    AILaneRight2(car->m_drv->m_view, car->m_drv->m_node, &right);
    Emit((CCamCtl *)m_matRaw, (CShotSubject *)car, &right);
    float lim = 5.5f - m_60;
    float rise = live->m_pos.y - Mat().row[3].y;
    float h = MinF(rise, lim);
    Mat().row[3].v = live->m_pos.v;
    Mat().row[3].y += h;
    CVec4 p;
    p.x = 0.0f;
    p.y = m_60;
    p.z = m_64;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), p);
    CVec4 at;
    at.v = live->m_pos.v;
    at.y = m_68 + at.y;
    CVec4 d;
    d = Vec4Sub(at, pose.row[3]);
    d.Normalise();
    CMatrix m = LookBasisCall(d, g_camUp);
    m.row[3] = pose.row[3];
    CMatrix r = m;
    pose = r;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = r.row[3].v;
    return true;
}

// FUNCTION: 0x0015f270 ?Update@C_vt_003A94FC@@ (h16a MATCH, 35 -> 0: the eye height raised in place through `float &y = eye.y` (12: the same
// `y += h` on a plain local or on eye.y itself is still 35), and the real WorldSectionAt loop in the driver, unpinned (0))
// History, before h16a: 35, in the whole-program link 23; the stand-in without its pin on pos cost 0x1630D0 / 0x1631E0 /
// 0x162A90 their match.
// h3g (35 unchanged, about 50 forms): the snap result named or bound to a const reference 68-70, one variable shared by
// at / d / off 35-37, y summed in a local before the store 34 (not used). The driver's WorldSectionAt stand-in without its
// pin on pos: 25, but 0x162A90 / 0x1630D0 / 0x1631E0 lose their matches, also when CallSnap passes caller locals. Left: SnapToGroundShort's result has its own
// slot in the game (frame 0x114, ours 0x104) and the eye.y + h operand order.
// h1g: V02's levers (see there): `pose.row[3]` is the eye, `at` its own vector, the position from r; the sin / cos pair
// is a new vector `off`, and the distance is p.Length(). Left: SnapToGroundShort's return slot (the game gives it its
// own 0x10 at 0xd0, ours shares 0x20 with the other vectors: frame 0x114 vs 0x104), the this / car / rise spill order
// (44 / 4c / 48, ours 48 / 44 / 48), `eye.y + h` (ours h + eye.y). Tried, no change: y / h / lim / rise named or not,
// a pos reference, `at` declared first, m_stream result through a CVec4 (70), v[2] for the vectors (93).
// Orbits the followed car: the camera sits on a circle (angle m_50, radius m_64, height m_60) around the
// car's eye point, snapped onto the ground, and looks at the car; the shot's pose goes to `out`.
void C_vt_003A94FC::Update(CCamOut *out, float dt)
{
    m_50 += m_58 * (m_5c * dt);
    CFollowCar *car = (CFollowCar *)g_slotCars[m_slot].car;
    CFollowLive *live = car->m_live;
    CVec4 eye;
    SubjectEye((CShotSubject *)car, &eye);
    float &y = eye.y;                   // h16a: raised in place through a reference
    float h = MinF(live->m_pos.y - y, 5.5f - m_60);
    Mat().row[3].v = live->m_pos.v;
    y += h;
    Mat().row[3].y = y;
    float rad = m_50 * g_k3A1248;
    CVec4 off;
    off.x = Sin(rad);
    off.y = Cos(rad);
    off = off * m_64;
    CVec4 p;
    p.x = off.x;
    p.y = m_60;
    p.z = off.y;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), p);
    pose.row[3].y -= 1.0f;
    pose.row[3] = SnapToGroundShort(&pose.row[3], m_stream);
    pose.row[3].y += 1.0f;
    CVec4 at;
    at.v = live->m_pos.v;
    at.y = m_68 + at.y;
    CVec4 d;
    d = Vec4Sub(at, pose.row[3]);
    d.Normalise();
    CMatrix m = LookBasisCall(d, g_camUp);
    m.row[3] = pose.row[3];
    CMatrix r = m;
    pose = r;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = r.row[3].v;
    out->m_10 = 60.0f;
    Place((CCamPath *)out, (int)out->m_40, p.Length() - car->m_radius, m_stream);
}

// FUNCTION: 0x0015f550
float __stdcall FovFromDist(float d)
{
    float t = 10.0f / d;
    float deg = AtanDeg(t) * 0.5f;
    return ClampF(deg, g_fovMin, g_fovMax);
}

// The car as the box test sees it: pose matrix at +0x70, local box corners at +0x1D0/+0x1E0, the live
// record (position at +0x30) at +0x204. Both g_slotCars[].car and g_flowCars[] point at it.
struct CBoxCar
{
    char          pad00[0x70];
    CMatrix       m_matrix;             // +0x070
    char          pad0B0[0x1CC - 0xB0];
    float         m_radius;             // +0x1CC
    CVec4         m_boxA;               // +0x1D0 (the corner the point is tested against from above)
    CVec4         m_boxB;               // +0x1E0
    char          pad1F0[0x204 - 0x1F0];
    CFollowLive  *m_live;               // +0x204
    char          pad208[0x210 - 0x208];
    bool          m_210;                // +0x210
    char          pad211[0x218 - 0x211];
    signed char   m_slot;               // +0x218
};

// A traffic car's collision body as the box test sees it: radius at +0x14, local box at +0xE80/+0xE90.
struct CBoxBody
{
    char  pad00[0x14];
    float m_radius;                     // +0x14
    char  pad18[0xE80 - 0x18];
    CVec4 m_boxA;                       // +0xE80
    CVec4 m_boxB;                       // +0xE90
};

static __forceinline bool InBox(const CVec4 &lp, const CVec4 &a, const CVec4 &b)
{
    return lp.x >= b.x - 1.5f && lp.y >= b.y - 1.5f && lp.z >= b.z - 1.5f
        && a.x + 1.5f >= lp.x && a.y + 1.5f >= lp.y && a.z + 1.5f >= lp.z;
}
static __forceinline CVec4 TransformPointInl(const CMatrix &m, const CVec4 &p) { return TransformPoint(m, p); }

// FUNCTION: 0x00162440
// esc536: MATCH (83 -> 26 -> 2 -> 0): the traffic count is read in the loop condition each pass (game
// `movzx eax, byte [edi+0x649b30]; cmp ebx, eax` at the loop end), the box corners are one `CVec4 box[2]`
// array (two named locals got swapped slots in any declaration order), and d is computed before the body
// pointer is read.
// True when `pos` lies inside (a margin of 1.5 around) the box of a car near it: the flow cars of
// the same slot, any racer, or the traffic cars listed near racer `slot`.
bool Func_162440(const CVec4 &pos, int slot)
{
    CVec4 box[2];
    CBoxCar *car = (CBoxCar *)g_slotCars[slot].car;
    if (car->m_210) {
        int id = car->m_slot;
        for (int i = 0; i < g_hudCarCount; i++) {
            CBoxCar *f = (CBoxCar *)g_flowCars[i];
            if (f->m_slot == id) {
                CVec4 d = Vec4Sub(f->m_live->m_pos, pos);
                float r = f->m_radius + 1.5f;
                if (r * r >= LengthSq(d)) {
                    box[0] = f->m_boxA;
                    box[1] = f->m_boxB;
                    CMatrix m;
                    m = f->m_matrix;
                    CVec4 lp;
                    lp = TransformPoint(m, pos);
                    if (InBox(lp, box[0], box[1]))
                        return true;
                }
            }
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CBoxCar *f = (CBoxCar *)g_slotCars[i].car;
        CVec4 d = Vec4Sub(f->m_live->m_pos, pos);
        float r = f->m_radius + 1.5f;
        if (r * r >= LengthSq(d)) {
            box[0] = f->m_boxA;
            box[1] = f->m_boxB;
            CMatrix m;
            m = f->m_matrix;
            CVec4 lp = TransformPointInl(m, pos);
            if (InBox(lp, box[0], box[1]))
                return true;
        }
    }
    for (int j = 0; j < g_trafficSystem.m_36350[slot]; j++) {
        CB3TrafficVehicle *drv = &g_trafficDrivers[g_trafficSystem.m_racerFlag[slot][j]];
        CVec4 d = Vec4Sub(drv->m_matrix.row[3], pos);
        CBoxBody *body = (CBoxBody *)drv->m_body;
        float r = body->m_radius + 1.5f;
        if (r * r >= LengthSq(d)) {
            box[0] = body->m_boxA;
            box[1] = body->m_boxB;
            CMatrix m;
            m = drv->m_matrix;
            NormaliseLook(&m);
            CVec4 lp = TransformPointInl(m, pos);
            if (InBox(lp, box[0], box[1]))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x001629a0
bool ShotAllowed2(CShotPick2 *p, float *range)
{
    unsigned short flags = p->m_60->m_flags;
    unsigned type = flags & 0xFF;
    if (type == 0x22 || type == 0x23 || type == 0x24 || type == 0x20)
        return true;
    if (*range > p->m_50) {
        if ((flags & 0x800) && *range - p->m_50 < 0.5f)
            *range = p->m_50;
        else if ((flags & 0x400) && *range - p->m_50 < 10.0f) {
            *range = p->m_50;
            return true;
        } else if (!(flags & 0x400) && !(flags & 0x800))
            *range = p->m_50;
    }
    return true;
}

// FUNCTION: 0x001622c0
// esc519: `extern inline` (esc514/esc516): 0x1C09E0 spills XMM values across both its calls (a COMDAT).
extern inline __declspec(noinline) CVec4 TransformVec4(const CMatrix *m, const float *v)
{
    __m128 r0 = m->row[0].v, r1 = m->row[1].v, r2 = m->row[2].v, r3 = m->row[3].v;
    float x = v[0], y = v[1], z = v[2], w = v[3];
    r3 = _mm_mul_ps(r3, _mm_load1_ps(&w));
    r2 = _mm_mul_ps(r2, _mm_load1_ps(&z));
    r1 = _mm_mul_ps(r1, _mm_load1_ps(&y));
    r0 = _mm_mul_ps(r0, _mm_load1_ps(&x));
    CVec4 o;
    o.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(r0, r1), r2), r3);
    return o;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_fovMin = 25.0f;                                  // 0x003f7220
// ==== end datadefs ====

// FUNCTION: 0x001637c0 ?AddPoint@@YAXPAUCCamPathObj@@PBUCVec4@@@Z
// (formerly NONMATCHING score 16, EAX/ECX swapped: fixed by storing m_960 in each arm and indexing keys + (m_964 - 1), as ddc)
// Appends a key at p; the previous key's segment time is its distance to p, and the path length
// grows by the previous segment time.
void AddPoint(CCamPathObj *path, const CVec4 *p)
{
    CKey *keys = (CKey *)path;
    if (0 == path->m_964) {
        path->m_960 = 0.0f;
    } else {
        CVec4 d = Vec4Sub((keys + (path->m_964 - 1))->pos, *p);
        __m128 sq = _mm_mul_ps(d.v, d.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        CVec4 t;
        t.v = _mm_add_ss(_mm_add_ss(sq, yzwx), _mm_shuffle_ps(yzwx, yzwx, 0x39));
        t.v = _mm_sqrt_ss(t.v);
        float dist;
        _mm_store_ss(&dist, t.v);
        (keys + (path->m_964 - 1))->dt = dist;
        path->m_960 = path->m_960 + keys[path->m_964 - 1].dt;
    }
    keys[path->m_964].pos = *p;
    path->m_964++;
}

extern float g_hermiteK;                // 0x00414B00 (2.0)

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

// esc25: the game convention (prev=ESI direct, next=ECX, m1=EAX, m0 loaded into EDX, ret slot=EDI) comes out exactly
// when Hermite is a member of the *previous* key, declared `CVec4 CKey::Hermite(const CVec4 *m1, const CKey *next,
// const CVec4 *m0, float t)` (R9: the call site sets up m0, next, m1 in that order; called `k->Hermite(&m1, &keys[i + 1],
// &m0, t)`), with no CONV_STACK on m0 and m0 first used after m1 (rows filled 0, 1, 3, 2). As a member of *this* key the
// first-declared candidate (this) is the one pushed out of EAX/ECX/EDX and lands in ESI. Still open: the row 2/3 store
// order, HermiteBasis (0x162070) then takes the return slot on the stack (ours) instead of EAX, and PosAt 0x163C90 swaps
// its m0/m1 stack slots (tried: local declaration orders, m1 computed first). Experiments: build/agent_esc25/c/.
// p427_mix: enabled with that declaration (the harness stand-in is gone); see the FUNCTION line for what is left.
// FUNCTION: 0x00163630 ?Hermite@CKey@@QAE?AUCVec4@@PBU2@PBU1@0M@Z
// (MATCH since the ddc import; older note:) convention and body match except the 1.0 literal: ours hoists it into XMM5 before the matrix
// copy-back, the game loads it into XMM0 just before the TransformVec4 call (so the v[] stores and the final w
// differ in register). Tried: decl (m1,next,m0,t) -> m0/m1 registers swapped; decl (m0,next,m1,t) -> convention
// right and PosAt 0x163C90 MATCH; basis local + g = basis; r assigned after declaration; v[] store order.
// The cubic Hermite segment from this (the previous key) to *next with tangents m0/m1 at parameter t:
// the geometry matrix (this, next, m0, m1) is run through the basis, then evaluated at (t^3, t^2, t, 1).
// The result keeps w = 1.
CVec4 CKey::Hermite(const CVec4 *m0, const CKey *next, const CVec4 *m1, float t)
{
    CVec4 o;
    CMatrix g;
    {
        g.row[0].x = pos.x;
    }
    g.row[0].y = pos.y;
    g.row[0].z = pos.z;
    g.row[0].w = 0.0f;
    g.row[1].x = next->pos.x;
    g.row[1].y = next->pos.y;
    g.row[1].z = next->pos.z;
    g.row[2].x = m0->x;
    g.row[2].y = m0->y;
    g.row[2].z = m0->z;
    g.row[1].w = 0.0f;
    g.row[2].w = 0.0f;
    g.row[3].x = m1->x;
    g.row[3].y = m1->y;
    g.row[3].z = m1->z;
    g.row[3].w = 0.0f;
    CMatrix basis = HermiteBasis(&g, &g_hermiteK);
    g = basis;
    float v[4];
    v[0] = t * (t * t);
    v[1] = t * t;
    v[2] = t;
    v[3] = 1.0f;
    {
        CVec4 r;
        r = TransformVec4(&g, v);
        o.x = r.x;
        o.y = r.y;
        o.z = r.z;
    }
    // PORT: o.w is never assigned in C; the game returns w = v[3] = 1 because o's w slot is v[3]'s (the
    // matching build does the same). `o.w = v[3];` is the portable form, but it loses this MATCH (2026-11-01).
    CVec4 tmp1 = o;
    tmp1.w = v[3];
    return o;
}

// ---- the shots' slot-1 'stop' bodies (CPlayerFlow_Stop+0xA7 at the race -> front-end exit) ----
// FUNCTION: 0x0015e040
// Releases the shot's replay camera slot (the 64-bit id at +0x20).
void C_vt_003A975C::V01()
{
    ReleaseSlot(*(const unsigned __int64 *)((const char *)this + 0x20));
}

// FUNCTION: 0x0015ef00
// Releases the mount shot's replay camera slot (the 64-bit id at +0x10).
void C_vt_003A9C28::V01()
{
    ReleaseSlot(*(const unsigned __int64 *)((const char *)this + 0x10));
}

struct CRoadDist { float m_cum; float m_pad; };         // cumulative length at the end of each node
struct CRoadTrackView
{
    void           *m_points;           // +0x00
    CRoadDist      *m_dist;             // +0x04
    CRoadNode      *m_nodes;            // +0x08
    unsigned short  m_count;            // +0x0C
    bool            m_loops;            // +0x0E
};
#define TRK(seg) ((CRoadTrackView *)(seg)->m_track)
// FUNCTION: 0x001634a0 (MATCH m4c, see the next lines. Before: h5a 60 unchanged: hill climb over both loops, segment and index read again at any use (same code); 59 with a `cum` pointer in each backward arm, not kept. h3g: 8 parameter orders of RoadWalk, 60 (current, and lane last) or 93-106. h1g (60 unchanged, 30 forms + 600 s permuter, 59 only with junk copies): forceinline step / length helpers, seg = &g_roadSegs[..] before i, a named next node (111), a length helper on the track pointer (136); XMM registers and both loops match (the old XMM0/XMM1 shift was the missing dist < 0 loop); left: i lives in CX (game DX), the backward loop's m_dist load is not hoisted above the i == 0 test, and the forward node path reuses no track register (game reloads seg->m_track); tried: n pointer, 16-bit seg temp, per-use node expressions (kept), hoisted m_dist local in the backward loop (CSEs the track, sends lane to the stack, 60->88), i declared before seg (same code); suspect: forward seg/i ECX<->EDX swap is a regalloc tie, backward m_dist hoist needs a shape that does not CSE m_track; best score 60; tried esc530 (backward loop only, differing lines 39 base): i read first, ternary len, `m_dist->m_cum`, `if (i != 0)` (41), a pointer local per arm (40), `&m_dist[i]` pointer with p[-2] / d[-1] (37, not kept: the m_dist hoist still missing), the pointer form in both loops (57); f9b (44 variants, none below 59): seg / i / len at function scope, either load order in either loop, an `int k = i` index, `d = m_dist` in the else arm only (71), reversed arms (70); the game's backward m_dist "hoist" is the two arms starting with the same two instructions (base in EDX in both, index in EBP), merged after register allocation: ours has the base in EBP and the index in EDX in the else arm, so nothing merges; a source-level hoist CSEs m_track, which the game reloads. NB the harness --show rows for this VA print the next function's window, use --dump RoadWalk to compare)
// m4c 60 -> MATCH, three levers, all needed: equal arms on the segment in loop 1 (without them 21) and on the index in loop 2 (11), both l4c's,
// and in loop 2 the track pointer read once through volatile in front of the `i == 0` test (39 without). The volatile read is
// what keeps the later reads of m_track (the game loads it again for m_loops) while both arms use one m_dist in EDX.
// Walks `dist` metres along a lane of the road graph from position *frac (0..1) of segment *idx of
// *road. Forwards (dist > 0) whole segments are consumed by stepping to the next node, wrapping a
// looped track or crossing onto the neighbouring road through the node's link for `lane`; backwards
// (dist < 0) the same in reverse. The remainder moves *frac on.
void RoadWalk(float dist, float *frac, CRoadSeg **road, unsigned short *idx, int lane)
{
    // i8p: no CONV_STACK pin on any pointer: they keep the stack without one, and a pin moves 0x15F5E0's locals (148 -> 103)
    while (dist > 0.0f) {
        unsigned short i = *idx;
        CRoadSeg *seg = i ? *road : *road;      // equal arms: matching only (turns i / seg to EDX / ECX), no code
        float len;
        if (i == 0)
            len = TRK(seg)->m_dist[0].m_cum;
        else
            len = TRK(seg)->m_dist[i].m_cum - TRK(seg)->m_dist[i - 1].m_cum;
        float rem = (1.0f - *frac) * len;
        if (dist > rem) {
            if (i < TRK(seg)->m_count - 1) {
                i++;
            } else if (TRK(seg)->m_loops) {
                i = 0;
            } else {
                unsigned short s = TRK(seg)->m_nodes[i].m_seg[lane];
                i = TRK(seg)->m_nodes[i].m_next[lane];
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
        unsigned short i = seg ? *idx : *idx;   // equal arms: matching only
        CRoadTrackView *track = *(CRoadTrackView *MATCH_VOLATILE *)&seg->m_track;   // matching only: read before the test, and again below
        float len;
        if (i == 0)
            len = track->m_dist[0].m_cum;
        else
            len = track->m_dist[i].m_cum - track->m_dist[i - 1].m_cum;
        float rem = *frac * len;
        if (-dist > rem) {
            if (i > 0) {
                i--;
            } else if (TRK(seg)->m_loops) {
                i = TRK(seg)->m_count - 1;
            } else {
                unsigned short s = TRK(seg)->m_nodes[i].m_seg[lane];
                i = TRK(seg)->m_nodes[i].m_next[lane];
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

void SmoothTangents(CCamPathObj *path);     // not static: the final link's /ORDER needs the name, LNK4037

// FUNCTION: 0x00163870 ?BuildTangents@CCamPathObj@@
// esc392: both end keys in CKey::Tangent's MATCHing (esc337) form (`d *= 3.0f; q = d; r = DivSplat(q, dt);`
// then the named 0.5 splat). esc396: the last key reads through an int index `j = m_964 - 1` (the game's
// undistributed `lea ecx,[eax+eax*2-3]; shl ecx,4`) and stores through k[m_964 - 1] (the distributed
// `[n*48+esi-0x20]`): two index forms of one element, 33 -> MATCH.
// Fills the path's key tangents: interior keys from the unit directions to their neighbours, the end
// keys from their one segment, then three smoothing passes.
void CCamPathObj::BuildTangents()
{
    CKey *k = (CKey *)this;
    for (int i = 1; i < m_964 - 1; i++) {
        CVec4 a = Vec4Sub(k[i + 1].pos, k[i].pos);
        CVec4 b = Vec4Sub(k[i - 1].pos, k[i].pos);
        a.Normalise();
        b.Normalise();
        k[i].tan = Vec4Sub(a, b);
        k[i].tan.Normalise();
    }
    {
        CVec4 d = Vec4Sub(k[1].pos, k[0].pos);
        d *= 3.0f;
        CVec4 q = d;
        CVec4 r;
        r = DivSplat(q, k->dt);
        float h = 0.5f;
        __m128 hv = _mm_load1_ps(&h);
        r = Vec4Sub(r, k[1].tan);
        r.v = _mm_mul_ps(r.v, hv);
        k[0].tan = r;
    }
    {
        int j = m_964 - 1;
        CVec4 d = Vec4Sub(k[j].pos, k[j - 1].pos);
        d *= 3.0f;
        CVec4 q = d;
        CVec4 r;
        r = DivSplat(q, k[j - 1].dt);
        float h = 0.5f;
        __m128 hv = _mm_load1_ps(&h);
        r = Vec4Sub(r, k[j - 1].tan);
        r.v = _mm_mul_ps(r.v, hv);
        k[m_964 - 1].tan = r;
    }
    SmoothTangents(this);
    SmoothTangents(this);
    SmoothTangents(this);
}

// One-sided Hermite tangent estimate ((p1 - p0) * 3 / dt - tan) * 0.5 in CKey::Tangent's statement form
// (0x163D60: `d *= 3.0f; q = d; r = DivSplat(q, dt);`, then the named 0.5 splat).
static __forceinline CVec4 TanEst(const CVec4 &p1, const CVec4 &p0, float dt, const CVec4 &tan)
{
    CVec4 d = Vec4Sub(p1, p0);
    d *= 3.0f;
    CVec4 q = d;
    CVec4 r;
    r = DivSplat(q, dt);
    float h = 0.5f;
    __m128 hv = _mm_load1_ps(&h);
    r = Vec4Sub(r, tan);
    r.v = _mm_mul_ps(r.v, hv);
    return r;
}

// FUNCTION: 0x00163a90 ?SmoothTangents@@
// f43a 179 -> MATCH: every estimate is CKey::Tangent's MATCHing statement form (0x163D60; BuildTangents' end
// keys use it too): the tail written that way with the `int j` index (179 -> 119: the 3.0 / 0.5 loads now sit
// above the loop guard and are reloaded behind the loop), the two loop estimates through the forceinline
// TanEst (51; the same statements written out in the loop body 91, by-value __m128 parameters 152), and the
// sum splat as its own `__m128 sv = _mm_load1_ps(&sum)` ahead of the prev store with the add inside the
// divide (51 -> MATCH; DivSplat(ab, sum) adds before the splat).
// (history: w49ah: still 179; the two splat-constant loads sit in the guard block in the game (before `mov ecx,1`, with the tail reloading them in swapped registers) and in the preheader after the `jle` in ours; the same loop as `int i = 1; while (i < n - 1) {..; i++}` 179; ours also enters the loop with `jmp head; pad` (the jmp over the pad: see 0x17F360); older: prologue, Tangent call and loop body now track the game (`prev = k->Tangent(0)` as a plain assignment, `* 3.0f` per fa/fb, `* 0.5f` then `* dt`); the 3.0/0.5 splat constants are hoisted above the loop guard in the game (xmm0/xmm2 loaded before `mov ecx,1`) but loaded inside the loop in ours, and the splat registers come out in another order; tried: prev copy-init vs assign vs temp, sum-first, b-before-a, scale-then-dt, named consts, count local, dt locals, tail ordering; suspect: the game hoists the two constants to the function head (a source shape that keeps them live across the guard); best score 183; esc413 183 -> 179: the two tail stores index k[path->m_964 - 1] / k[path->m_964 - 2] (the game re-reads m_964 for the last store and rebuilds n*48 for the first); tried esc413: non-const `float three/half` locals before the loop (183, propagated), `int n1 = m_964 - 1` for last (179, same); left: the game's tail stores 3.0 into the splat slot and loads last[-1].tan/dt BEFORE the subtract (like an inlined helper's arguments), and the head constants are live across the guard and reloaded after the loop = one value flowing to the tail; esc543: the three estimates through one forceinline helper `(Vec4Sub(p1, p0) * 3 / dt - tan) * 0.5` (179, same; the constants still load after the guard))
// One smoothing pass: each interior tangent becomes the dt-weighted mean of the two one-sided Hermite
// estimates; the new tangent of key i-1 is stored one step late.
void SmoothTangents(CCamPathObj *path)
{
    CKey *k = (CKey *)path;
    CVec4 prev;
    prev = k->Tangent(0);
    for (int i = 1; i < path->m_964 - 1; i++) {
        CVec4 a = TanEst(k[i + 1].pos, k[i].pos, k[i].dt, k[i + 1].tan) * k[i - 1].dt;
        CVec4 b = TanEst(k[i].pos, k[i - 1].pos, k[i - 1].dt, k[i - 1].tan) * k[i].dt;
        float sum = k[i].dt + k[i - 1].dt;
        __m128 sv = _mm_load1_ps(&sum);
        k[i - 1].tan = prev;
        prev.v = _mm_div_ps(_mm_add_ps(b.v, a.v), sv);
    }
    {
        int j = path->m_964 - 1;
        CVec4 d = Vec4Sub(k[j].pos, k[j - 1].pos);
        d *= 3.0f;
        CVec4 q = d;
        CVec4 r;
        r = DivSplat(q, k[j - 1].dt);
        float h = 0.5f;
        __m128 hv = _mm_load1_ps(&h);
        r = Vec4Sub(r, k[j - 1].tan);
        r.v = _mm_mul_ps(r.v, hv);
        k[path->m_964 - 1].tan = r;
    }
    k[path->m_964 - 2].tan = prev;
}

// FUNCTION: 0x00163c90
// The point at fraction t of the path length: find the segment holding it and evaluate the cubic
// between the two keys, with both tangents scaled by the segment time.
CVec4 CCamPathObj::PosAt(float t)
{
    CKey *keys = (CKey *)this;
    float target = m_960 * t;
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

// The car object of a slot as the camera sees it (the racer holding the lane and segment at +0x13F4, the
// live record whose +0x30 is the position at +0x204), and the lane's segment table.
struct CChaseCar
{
    char          pad00[0x204];
    CShotLiveEye *m_live;       // +0x204
    char          pad208[0x13F4 - 0x208];
    CKeyObj      *m_key;        // +0x13F4
};
struct CLaneSeg                 // 10 bytes
{
    char          pad00[3];
    unsigned char m_type;       // +3 (low 3 bits: 5 = corner)
    unsigned char m_4;          // +4 0xFF = no outer lane
    unsigned char m_5;          // +5 0xFF = no inner lane
    char          pad06[4];
};
struct CLaneTable
{
    char            pad00[8];
    CLaneSeg       *m_segs;     // +8
    unsigned short  m_count;    // +0xC
    bool            m_wrap;     // +0xE
};
struct CLaneHolder { char pad00[4]; CLaneTable *m_table; };

// FUNCTION: 0x0015ef20 ?Setup@CChaseState@@QAEXHH@Z
// (esc300 3 -> MATCH: the last ECX/EAX pair was the &pos temp; a `CShotLiveEye *live = car->m_live;` local
// and `&live->m_pos` in the call give the game's `mov ecx,[ecx+0x204]; add ecx,0x30`. Older note: convention (this=EBX, slot=EAX, mode=EDX), registers (idx=ESI, lane=EDI), blocks and branches match; the compiler schedules the idx*5 computation after the table loads (game: before) and uses ECX-first/DL-temp in the segment tests; tried: ternary vs if for the 90/35 pitch, member vs free function, goto vs flag for the corner result, declaration order of idx/lane; esc148 79 -> 71: the corner walk decrements its counter first (ClearAhead's `count--` at the top, `while (n != 0)`), so `add ecx,0xffff` sits before the cmp as in the game; the corner decision as a __forceinline bool helper scored 108; hk6_05: seg local vs lane->m_table->m_segs[idx] re-read at each test, is5 local, m_5c store before the pitch, if-statements for the pitch (88), o-based table reload: all 71 or worse; suspect: the game does not hoist the [lane+4]/[table+8] table load above the mode test, ours CSEs it into a pre-branch load (edx) and the idx*5 temp lands in EAX not EDX; esc254 from ddc 71 -> 20: no `c` copy (plain member stores), lane read before idx straight through car->m_key, if/else pitch, seg after the pitch, pos local, the corner walk re-reading lane->m_table each test; esc297 20 -> 3: a `found` flag set in the loop (break) and `if (!found) inner = d > 0.5f; else inner = 0.5f > d;` after it gives the game's cross-jump direction (the found tail owns the shared jbe/mov al,1; a ternary, `if (found)` first, or goto found all keep 20); left: ECX/EAX for the dead &pos temp (pos inline in the call 20, pos declared before the seg tests 23, seg local vs re-read, inner declared earlier: all 3); best score 3)
// Sets the chase camera up behind racer `slot`: mode 0/1/2 pick the pitch (90 / 0 / 90 or 35) and which side
// of the lane the camera swings to (the lane's corner direction one segment ahead decides).
void CChaseState::Setup(int slot, int mode)
{
    m_6c = slot;
    m_60 = 2.0f;
    m_64 = 6.0f;
    m_68 = 0.0f;
    m_74 = true;
    CChaseCar *car = (CChaseCar *)g_slotCars[slot].car;
    CLaneHolder *lane = (CLaneHolder *)car->m_key->m_18C4;
    float ang;
    unsigned short idx = car->m_key->m_18C8;
    if (mode == 2) {
        if ((lane->m_table->m_segs[idx].m_type & 7) == 5)
            ang = 90.0f;
        else
            ang = 35.0f;
        m_5c = 60.0f;
    } else {
        m_5c = 0.0f;
        if (mode == 1)
            ang = 0.0f;
        else
            ang = 90.0f;
    }
    CLaneSeg *seg = &lane->m_table->m_segs[idx];
    bool inner;
    if (seg->m_4 == 0xFF) {
        inner = false;
    } else if (seg->m_5 == 0xFF) {
        inner = true;
    } else {
        CShotLiveEye *live = car->m_live;
        float d = AILaneOffset((CAISegHolder *)lane, idx, &live->m_pos);
        unsigned short n = 1;
        bool found = false;
        do {
            n--;
            if ((lane->m_table->m_segs[idx].m_type & 7) == 5) {
                found = true;
                break;
            }
            ++idx;
            if (idx >= lane->m_table->m_count) {
                if (!lane->m_table->m_wrap)
                    break;
                idx = 0;
            }
        } while (n != 0);
        if (!found)
            inner = d > 0.5f;
        else
            inner = 0.5f > d;
    }
done:
    m_54 = 180.0f;
    if (inner) {
        m_54 = 180.0f - ang;
        m_58 = 1.0f;
    } else {
        m_54 = ang + 180.0f;
        m_58 = -1.0f;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k3A795C = 25.0f;                    // 0x003A795C
extern const float g_k3A7F34 = 10.0f;                    // 0x003A7F34
extern const float g_k3B03EC = 1.8f;                     // 0x003B03EC
float g_camFramesPerSec = 60.0f;                         // 0x003F720C
float g_camMountFovHigh = 110.0f;                        // 0x003F7210
float g_camMountFov = 90.0f;                             // 0x003F7214
float g_camMountPull = 2.3f;                             // 0x003F7218
float g_camMountSpeedMax = 50.0f;                        // 0x003F721C
float g_fovMax = 60.0f;                                  // 0x003F7224
float g_camAimLimit = 0.2f;                              // 0x003F7228
float g_camAimStep = 0.3f;                               // 0x003F722C
float g_hermiteK = 2.0f;                                 // 0x00414B00
// ==== end of data ====
