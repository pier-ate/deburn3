// AI driver (vtable 0x3B1204, config/tu_split.csv tu 470, 0x1706A0-0x1717B0). Only the small
// functions are decompiled so far. Names are placeholders.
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
#include "core/consts/oldnames.h"
#include "ai/aidriver.h"
#include "game/racers.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "ai/aigaps.h"
#include "ai/airoad.h"
#include "ai/aicar.h"
#include "vehicle/vehiclesim.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include "debug/entitymgr.h"
#include "core/maths.h"
#include <string.h>
#include "world/worldenv.h"
#include "core/matrix.h"
#include "vehicle/vtcar.h"
#include "fx/fxtypes.h"

// The file's own constants, in the game's order (row 469 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFarGap      = 100.0f;
const float krFarthestGap = 200.0f;
const float krFullPace    = 1.0f;
const float krFastGap     = 75.0f;
const float krMediumGap   = 70.0f;
const float krStartGap    = 50.0f;
const float krGapAhead    = 1.0f;
const float krGapBehind   = 5.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants469(float r) { return r * krFarGap + r * krFarthestGap + r * krFullPace + r * krFastGap + r * krMediumGap; }

// TODO(merge): CRaceState +0x16 (0x0073A19A) is inside pad15 in game/racers.h.
static inline bool RaceState16() { return *((bool *)&g_raceState + 0x16); }

// The road position of the AI driver (+0x18C4 segment, +0x18C8 node), as 0x1709F0 reads it.
struct CAIDriverRoadView
{
    char           pad00[0x18C4];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
};
extern void __stdcall Func_18E3E0(CB3PlayerCar *self);     // 0x18E3E0 (ret 4; vehiclemodel.cpp)

// The driver fields Slot1 (0x170820) touches.
struct CAIDriverUpdateView
{
    char           pad00[0x16C8];
    int            m_16c8;              // +0x16C8
    char           pad16CC[0x18C4 - 0x16CC];
    CRoadSeg      *m_seg;               // +0x18C4
    char           pad18C8[0x18D0 - 0x18C8];
    int            m_18d0;              // +0x18D0
    char           pad18D4[0x1904 - 0x18D4];
    int            m_1904;              // +0x1904
    char           pad1908[0x1BE4 - 0x1908];
    float          m_1be4;              // +0x1BE4
    float          m_1be8;              // +0x1BE8
    char           pad1BEC[4];
    bool           m_1bf0;              // +0x1BF0
    char           pad1BF1[0x2440 - 0x1BF1];
    void          *m_car;               // +0x2440
    char           pad2444[0x244C - 0x2444];
    float          m_244c;              // +0x244C
    char           pad2450[0x245A - 0x2450];
    unsigned short m_245a;              // +0x245A
    char           pad245C[2];
    bool           m_245e;              // +0x245E
    char           pad245F;
    int            m_2460;              // +0x2460
};
extern void Func_1714F0(int value, void *carField, CRacer *driver);    // 0x1714F0 (below)
// 0x18D790 (vehiclemodel.cpp): the family base's own slot 1, virtual and called qualified (esc680).
class CModelSlot1 { public: virtual void S0(); virtual void Func_18D790(); };
// Only slot 9 is called (jmp [vtable+0x24]); never instantiated, so no vtable is emitted.
struct CAIDriverSlotView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
};

// What Slot0 (0x1706A0) reads off the session: the object at +0x1B8 whose vtable slot 14 returns a car.
// Never instantiated, so no vtable is emitted.
struct CSessionSlotObj
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
    virtual void S10(); virtual void S11(); virtual void S12(); virtual void S13();
    virtual CRacer *Slot14();
};
struct CSnapSessionView
{
    char             pad00[0x1B8];
    CSessionSlotObj *m_obj;             // +0x1B8
};

// The driver fields Slot0 (0x1706A0) sets up.
struct CAIDriverStartView
{
    char           pad00[0x50];
    char          *m_car;               // +0x50 (floats at +0xE80..+0xE98)
    char           pad54[0x19E0 - 0x54];
    float          m_19e0[8];           // +0x19E0
    char           pad1A00[0x1BE4 - 0x1A00];
    float          m_1be4;              // +0x1BE4
    float          m_1be8;              // +0x1BE8
    float          m_1bec;              // +0x1BEC
    unsigned char  m_1bf0;              // +0x1BF0
    char           pad1BF1;
    unsigned char  m_1bf2;              // +0x1BF2
    char           pad1BF3[0x213C - 0x1BF3];
    float          m_213c;              // +0x213C
    char           pad2140[0x2444 - 0x2140];
    float          m_2444;              // +0x2444
    float          m_2448;              // +0x2448
    float          m_244c;              // +0x244C
    CRacer        *m_2450;              // +0x2450
    float          m_2454;              // +0x2454
    unsigned short m_2458;              // +0x2458
    unsigned short m_245a;              // +0x245A
    signed char    m_245c;              // +0x245C
    bool           m_245d;              // +0x245D
    bool           m_245e;              // +0x245E
    char           pad245F;
    int            m_2460;              // +0x2460
    int            m_2464;              // +0x2464
};

// FUNCTION: 0x001706a0 ?Slot0@CB3AICar@@UAE_NXZ
// Loads the model, then (once a race is set up) resets the driver's steering state and the
// lane/boost tuning. Returns false if the model failed or the planner could not start.
bool CB3AICar::Slot0()
{
    if (!((CModelBase *)this)->CModelBase::Slot0())
        return false;
    if ((g_raceState.f10 | g_raceState.f0c) == 0)
        goto done;
    CAIDriverStartView *v = (CAIDriverStartView *)this;
    switch (m_2464) {
    case 1:
    case 0x18:
        m_2464 = 0x17;
    case 0x17:
        break;
    default:
        goto done;
    }
    m_19c0.v = _mm_setzero_ps();
    m_19d0.v = _mm_setzero_ps();
    v->m_245e = false;
    v->m_245d = false;
    v->m_2448 = *(float *)(v->m_car + 0xE88) - *(float *)(v->m_car + 0xE98);
    v->m_2444 = *(float *)(v->m_car + 0xE80) - *(float *)(v->m_car + 0xE90);
    v->m_244c = 0.0f;
    v->m_245c = -1;
    v->m_2460 = 0;
    v->m_2454 = 0.0f;
    v->m_2458 = 0xFFFF;
    v->m_245a = 0xFFFF;
    // Cleared byte by byte (the compiler widens it to eight dword stores of a fresh zero: esc110/esc116).
    for (int i = 0; i < 0x20; i++)
        ((unsigned char *)v->m_19e0)[i] = 0;
    CSessionSlotObj *obj = ((CSnapSessionView *)g_session)->m_obj;
    if (obj)
        v->m_2450 = obj->Slot14();
    else
        v->m_2450 = 0;
    if (!((CB3AIDriver *)&m_planner)->Prepare())
        return false;
    v->m_213c = 20.0f;
    v->m_1be4 = krStartGap;
    v->m_1be8 = 0.0f;
    v->m_1bf2 = 1;
    v->m_1bf0 = 0;
    v->m_1bec = 170.0f;
done:
    return true;
}

// FUNCTION: 0x00170820
// Per-frame driver update: runs the two-phase (down, then up) timer pair at +0x1BE4/+0x1BE8, steps the shared model,
// then, once the car is on the road and the driver is active, keeps the spline position (rebasing the car when the
// position drifts past 200) and runs the planner; a driver that is not flagged finished re-enters slot 9.
void CB3AICar::Slot1()
{
    CAIDriverUpdateView *v = (CAIDriverUpdateView *)this;
    if (v->m_1bf0) {
        v->m_1be8 -= g_frameTime;
        if (v->m_1be8 < 0.0f) {
            v->m_1bf0 = false;
            v->m_1be4 = krStartGap;
        }
    } else {
        v->m_1be4 -= g_frameTime;
        if (v->m_1be4 < 0.0f) {
            v->m_1bf0 = true;
            v->m_1be8 = krStartGap;
        }
    }
    ((CModelSlot1 *)this)->CModelSlot1::Func_18D790();
    if (!v->m_seg || !v->m_car || !m_19a8)
        return;
    if (v->m_245e) {
        v->m_245e = false;
        return;
    }
    if (v->m_16c8 == 0) {
        Update1714C0();
        return;
    }
    Func_1711B0();
    if (v->m_1904 > 200) {
        Func_1714F0(v->m_245a - 8, 0, (CRacer *)this);
        ((CVehicle *)v->m_car)->Func_1204C0(g_aiTuning.m_minSpeedMps * 0.44704f);
        v->m_1904 = 0;
        v->m_2460 = 0;
        return;
    }
    if (!m_18fa) {
        ((CB3AIDriver *)&m_planner)->Update();
        Func_1712E0();
        if (!((CAIDriver *)this)->IsCarFlag1550())
            ((CAIDriverSlotView *)this)->S9();
        return;
    }
    v->m_245a = (unsigned short)v->m_18d0;
    v->m_244c = 0.0f;
    v->m_2460 = 0;
}

// FUNCTION: 0x00170990
void CB3AICar::Slot2()
{
    m_2410 = 0xFF;
    Func_18DD20();
    m_2464 = 0x18;
}

// FUNCTION: 0x001709b0
void CB3AICar::Slot4()
{
    Func_1709F0(this, RaceState16());
    m_18fa = false;
    m_18fb = true;
    m_19c0.v = _mm_setzero_ps();
    m_19d0.v = _mm_setzero_ps();
    m_planner.Reset();
}

// FUNCTION: 0x001709f0 ?Func_1709F0@CB3AICar@@SGXPAV1@_N@Z
// (matched esc293: FindFreeRoadNode 0x18E2F0 is an unpinned CRoadSeg member, so `this` (seg, EDX) is set up after
// node's ECX, as at the game's three sites. History: esc291 17 -> 4: PIN_FUNC(FindFreeRoadNode) in the driver (unpinned, LTCG had re-homed the stand-in to node=EDX + seg as a fifth stack dword); left: the two call set-ups are `mov edx,edi; mov ecx,esi` (explicit __fastcall sets EDX first, R9b), the game `mov ecx,esi; mov edx,edi` at all three sites (0x170A9F, 0x170ADF, 0x18C9D6): 0x18E2F0 is probably not declared __fastcall in the game (merge item for vehiclemodel.h); implicit/u16 node arguments and a seg copy: still 4. Earlier: score 17, was 177: esc255 from ddc: `int side = toPoint != 0`, an int node, a `nodes` local re-read per step, `ok = Find(..) ? true : found` then `while (!ok) { ..; if (Find(..) || node == start) break; }`. Before: structure and ops match but the register allocation differs: the game keeps seg in EDI and node (zero-extended) in ESI through the walk with d turned into &d->m_node in EBP, ours keeps seg in ESI, node as BP/EAX words and nodes in EDI; tried: nodes local vs re-read, pnode/pseg pointers, unsigned node/next, v->m_seg inline; permuter candidate)
// Puts the car back on the road after a restart: walks the road links (link 1 when `toPoint`, else link 0) to the
// end of the road, then searches backwards from three nodes before it for the first free node (FindFreeRoadNode
// stores it in the driver's +0x18C4/+0x18C8) and re-bases the model there (0x18E3E0).
void __stdcall CB3AICar::Func_1709F0(CB3AICar *d, bool toPoint)
{
    CAIDriverRoadView *v = (CAIDriverRoadView *)d;
    CRoadSeg *seg = v->m_seg;
    if (!seg)
        return;
    int side = toPoint != 0;
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned short *pnode = &v->m_node;
    int node = *pnode;
    unsigned char id = nodes[node].m_seg[side];
    unsigned short next = nodes[node].m_next[side];
    MATCH_VOLATILE bool found = false;   // MATCH_VOLATILE: only form found (plain: score 177 -> 188)
    while (id != 0xFF) {
        seg = &g_roadSegs[id];
        node = next;
        nodes = seg->m_track->m_nodes;
        id = nodes[node].m_seg[side];
        next = nodes[node].m_next[side];
    }
    node -= 3;
    if (node < 0) {
        if (seg->m_track->m_loops)
            node += seg->m_track->m_count;
        else
            node = 0;
    }
    CRoadSeg **pseg = &v->m_seg;
    bool ok = seg->FindFreeRoadNode(node, (CRacer *)d, toPoint, pseg, pnode) ? true : found;
    int start = node;
    while (!ok) {
        node--;
        if (node < 0) {
            if (seg->m_track->m_loops)
                node += seg->m_track->m_count;
            else
                node = start;
        }
        if (seg->FindFreeRoadNode(node, (CRacer *)d, toPoint, pseg, pnode) || node == start)
            break;
    }
    if ((*pseg)->m_track->m_nodes[*pnode].m_flags & 0xC0)
        Func_18E3E0((CB3PlayerCar *)d);
    else
        Func_18E3E0((CB3PlayerCar *)d);
}

// The spline table g_pickupState[0] points at (as 0x1711B0 reads it): a length at +0x8, the entry count at +0x10
// and 16-byte entries from +0x30 whose first word is the entry's position.
struct CAISplineEntry { unsigned short m_pos; char pad02[14]; };
struct CAISplineTable
{
    char            pad00[8];
    int             m_08;
    char            pad0c[4];
    unsigned        m_count;            // +0x10
    char            pad14[0x30 - 0x14];
    CAISplineEntry  m_e[1];             // +0x30
};
// The driver fields 0x1711B0 touches.
struct CAIDriverSplineView
{
    char            pad00[0x10DC];
    float           m_10dc;             // +0x10DC
    char            pad10E0[0x18D0 - 0x10E0];
    int             m_18d0;             // +0x18D0
    char            pad18D4[0x19E0 - 0x18D4];
    float           m_19e0[8];          // +0x19E0
    char            pad1A00[0x2454 - 0x1A00];
    float           m_2454;             // +0x2454
    unsigned short  m_2458;             // +0x2458
    char            pad245A[2];
    signed char     m_245c;             // +0x245C
};

static inline CAISplineTable *SplineTable() { return (CAISplineTable *)g_pickupState[0]; }
// The driver fields Func_170B30 touches: the model matrix (rows right, up, at, position) at +0x10, the road
// position, the wanted direction and its previous value, and the car (the tuning/physics object at +0x2440).
struct CAIMoveCar
{
    char  pad00[0xBC];
    float m_bc;                         // +0xBC
    char  padC0[0x870 - 0xC0];
    float m_870;                        // +0x870
    char  pad874[0x13D4 - 0x874];
    float m_13d4;                       // +0x13D4
};
struct CAIDriverMoveView
{
    char           pad00[0x10];
    CMatrix        m_mat;               // +0x10
    char           pad50[0x18C4 - 0x50];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char           pad18CA[0x19C0 - 0x18CA];
    CVec4          m_19c0;              // +0x19C0 direction
    CVec4          m_19d0;              // +0x19D0 previous direction
    char           pad19E0[0x21B0 - 0x19E0];
    CVec4          m_21b0;              // +0x21B0 desired direction
    char           pad21C0[0x23C4 - 0x21C0];
    float          m_23c4;              // +0x23C4
    char           pad23C8[0x2440 - 0x23C8];
    CAIMoveCar    *m_car;               // +0x2440
    float          m_2444;              // +0x2444
    char           pad2448[0x244C - 0x2448];
    float          m_244c;              // +0x244C
};

// 0xFF270 CMatrix::Orthonormalise (core/matrix.h; net/C_vt_003AC6E8.cpp; the matrix in ESI)

// esc550: the game calls Normalise (0x11640), Rotation (0x11900) and TransformPoint (0x13CA0) out of line here;
// only these forwarding wrappers sit under inline_depth(0), the other CVec4 helpers expand.
#pragma inline_depth(0)
static __forceinline void AiNormalise(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()

static __forceinline bool AiIsZero(const CVec4 &d)
{
    return d.x == 0.0f && d.y == 0.0f && d.z == 0.0f;
}

// FUNCTION: 0x00170b30
// h5a MATCH, 177 -> 0: Rotation called once per arm (the game pushes the return slot in each), `prev` a reference copied
// after the point reads, AiIsZero inline (the tests go through one pointer), `want` and `c` named copies, seg->m_track
// read again in the edge arms (-> 66); the lane points indexed by v->m_node read a second time, not by `node` (-> 25: the
// scratch registers fall into place from the first load); `prev` declared after the points and `pos` a reference
// (-> 13); the real KeyLookupSeg body in the harness, which drops its unused first argument (-> 0).
// No gain on the way: Rotation of a ternary (173), the axis as a pointer local, the y sum and dot operand orders, the
// copy before the point reads (116-149). History (before the match): w51l 237 -> 231: the lane's right vector is `dir` reused (Right0/Right1 write into it; the game has one 16-byte slot at B+0x20 for dir and right, frame unchanged at 0xb4 vs 0xa4); still left: the game's TransformPoint return slot IS that slot (ours keeps a second 16-byte slot at B+0x70 between rot and the Rotation temp: the 16 extra frame bytes); no change in the frame from: `c` as an expression (no named cross local), the two `diff` locals as expressions, dir as a `const CVec4 &` bound to Vec4Sub's temporary + const_cast (237), a forceinline AiRoadDirection() helper returning the vector by value (287, frame 0xc4); w49n 269 -> 237: CMatrix::Rotation and TransformPoint are called directly (the AiRotation / AiTransformPoint forwarding wrappers made the Rotation result read through its stack slot `movaps xmm0,[esp+0x44]` where the game reads [eax]; the wrappers are only needed for Normalise); tried: Rotation through an out-parameter wrapper (`out = Rotation()` passes &rot as the return slot: 314), TransformPoint through a CVec4 & out wrapper into a scratch vector shared with dir/right (frame 0xc4, 263-270), `dir` declared at function scope and assigned from TransformPoint then the road direction (identical code, still a separate temp slot: the game's TransformPoint temp IS dir's slot B+0x20, frame 0xa4 vs ours 0xb4); older: w22b 380 -> 266: `node` is an `unsigned short` (was `unsigned` read through a (unsigned short *) cast: the node then sat in a dword slot, the game keeps a word at [esp+0x10] and re-extends it per arm, which also keeps the two flag arms' dot products from being cross-jumped, 380 -> 269); a `CVec4 &right = dir` alias (one 16-byte local like the game) scored 266 but is a misleading reuse, so `right` is its own local: 269 (the game shares one slot for dir/right); named dot/k locals vs one expression: no change; TransformPoint result through a named `turned` local: no change; left: the game's frame 0xa4 vs 0xb4 (our TransformPoint return slot is not shared with dir), the opening loads (`xor eax,eax; mov ax,..` + p1 spilled), the first cross/dot schedule (game loads m_21b0 early into xmm3), ang/side register roles (game: ang XMM2, side XMM1), float temps at [esp+0xc]/[esp+0x18] per arm (ours 0x10); earlier: esc550 386 -> 380: out of the function-wide inline_depth(0); Normalise/Rotation/TransformPoint through forwarding wrappers, the V4_SUB/V4_CROSS/V4_DOT/V4_ADD_SCALED macros replaced by Vec4Sub/Vec4Cross/Dot/`+= v * s`; left: the frame (0xb4 vs 0xa4), node loaded `xor eax,eax; mov ax,[..]` by the game (ours movzx), the first cross/dot schedule; structure/ops follow the disassembly, this=ECX/EBX and the matrix pointer in ESI-or-EDI, esc31: CMatrix::Rotation (0x11900) now gets the game convention (axis=EAX, pushed slot) from the driver's /d2:"-inlT56 -inlfcsw20", but the frame stays 0xC4 vs the game's 0xA4 (body-level: the opening loads/order differ too); also p0/p1 homes (game: p0 in EDI, p1 spilled, matrix pointer ESI; ours ESI/EDI swapped) and the TransformPoint arg copies; tried: table local vs reloaded g_pickupState[4] (reload is right), unsigned vs ushort p0/p1/node, matrix reference hoisted to the top, rot = Rotation vs const-ref row copy, extra variable-axis Rotation caller in the harness; permuter candidate; esc182: the Rotation result read through a pointer to the temporary gives the game's [eax] read, 475 -> 454; esc525 397 -> 386: SideFlags 0x173E40 real body in the harness (this EAX, conv SAME), each arm stores m_19c0 itself (no `dir` local: the game re-reads m_19c0 after Normalise, 0x170CCA), p0 declared before p1 (p1 spilled, p0 in EDI). Left: frame 0xB4 vs 0xA4, node loaded `xor eax,eax; mov ax,..` and read back as a word in the flag arms, and ours cross-jumps the two flag arms' dot product (the game keeps both copies, 0x170F07/0x170FEC); tried: `CVec4 &prev = v->m_19d0` (426), `__m128 dir` (no change))
// Slot 9 of the driver/model vtables (called through the vtable only): re-aims the model matrix along the road
// (the previous direction turned towards the wanted one by at most the tuning angle), re-bases the position on
// the road lane edges and writes the matrix to the car.
void CB3AICar::Func_170B30()
{
    CAIDriverMoveView *v = (CAIDriverMoveView *)this;
    CMatrix &m = v->m_mat;
    CRoadSeg *seg = v->m_seg;
    unsigned short node = v->m_node;
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    const CAILaneLink *p = &pts[v->m_node];     // this lane point and the next (p[1])
    CVec4 &prev = v->m_19d0;
    unsigned p0 = p[0].m_a, p1 = p[1].m_a;
    prev.v = v->m_19c0.v;
    if (!AiIsZero(prev) && AngleBetween(&v->m_21b0, &prev) > g_aiTuning.m_maxDesDirAngleChangeOOR) {
        CVec4 want;
        want.v = v->m_21b0.v;
        CVec4 c;
        c = Vec4Cross(v->m_19d0, g_vecUp);
        float side = c.Dot(want);
        CMatrix rot;
        if (side > 0.0f)
            rot = CMatrix::Rotation(g_vecUp, 0.0f - g_aiTuning.m_maxDesDirAngleChangeOOR);
        else
            rot = CMatrix::Rotation(g_vecUp, g_aiTuning.m_maxDesDirAngleChangeOOR);
        v->m_19c0.v = TransformPoint(rot, v->m_19d0).v;
    } else {
        v->m_19c0.v = v->m_21b0.v;
    }
    CVec4 dir = Vec4Sub(((const CVec4 *)g_pickupState[4])[p1], ((const CVec4 *)g_pickupState[4])[p0]);   // reused below as the lane's right vector (the game's one 16-byte slot)
    AiNormalise(dir);
    m.row[2].v = v->m_19c0.v;
    m.row[2].y = m.row[2].y + dir.y;
    CVec4 &pos = m.row[3];
    pos.y = (pos.y - v->m_244c) + v->m_car->m_870;
    m.row[1].v = g_vecUp.v;
    m.row[0].v = Vec4Cross(m.row[1], m.row[2]).v;
    AiNormalise(m.row[0]);
    m.row[1].v = Vec4Cross(m.row[2], m.row[0]).v;
    AiNormalise(m.row[1]);
    m.row[3] += v->m_19c0 * (v->m_car->m_bc * g_frameTime);
    {
        unsigned short n = node;
        unsigned short cnt = 1;
        CRoadTrack *track = seg->m_track;
        do {
            cnt--;
            if ((track->m_nodes[n].m_flags & 7) == 5) {
                CRoadSeg *s = v->m_seg;
                node = v->m_node;
                seg = s->FollowLink((unsigned short *)&node, 0);
                if (!seg) {
                    node = v->m_node;
                    seg = s->FollowLink((unsigned short *)&node, 1);
                    if (!seg)
                        seg = s;
                }
                break;
            }
            n++;
            if (n >= track->m_count) {
                if (!track->m_loops)
                    break;
                n = 0;
            }
        } while (cnt);
    }
    seg = KeyLookupSeg(0, seg, (unsigned short *)&node, (CKeyCtx *)&m.row[3]);
    unsigned flags = ((CAILaneView *)seg)->SideFlags(&m.row[3], node, v->m_2444 * -0.5f);
    CRoadTrack *track;                  // h10a: kept over ClearAhead, which counts as writing memory
    if (flags & 1) {
        track = seg->m_track;
        const CRoadNode *nd = &track->m_nodes[node];
        if (nd->m_seg[0] == 0xFF || !g_roadSegs[nd->m_seg[0]].m_track->ClearAhead(nd->m_next[0], 1)) {
            ((CAILaneView *)seg)->Right0(node, &dir);
            AiNormalise(dir);
            m.row[3] += dir * (0.0f - (v->m_2444 * 0.5f + dir.Dot(Vec4Sub(m.row[3], ((const CVec4 *)g_pickupState[4])[((const unsigned short *)track->m_points)[node * 2]]))));
            goto placed;
        }
    }
    if (flags & 2) {
        unsigned n = node;
        track = seg->m_track;
        const CRoadNode *nd = &track->m_nodes[node];
        if (nd->m_seg[1] == 0xFF || !g_roadSegs[nd->m_seg[1]].m_track->ClearAhead(nd->m_next[1], 1)) {
            ((CAILaneView *)seg)->Right1(node, &dir);
            AiNormalise(dir);
            m.row[3] += dir * (0.0f - (v->m_2444 * 0.5f + dir.Dot(Vec4Sub(m.row[3], ((const CVec4 *)g_pickupState[4])[((const unsigned short *)track->m_points)[n * 2 + 1]]))));
        }
    }
placed:
    m.Orthonormalise();
    SetCarMatrix((CVtCar *)v->m_car, &m);
    CAIMoveCar *car = v->m_car;
    float diff = car->m_bc - v->m_23c4;
    float lim = g_aiTuning.m_outRangeSpeedDecreaseRate;
    float k = car->m_13d4 * 0.0010309279f;
    if (diff > lim) {
        ((CVehicle *)car)->Func_1204C0(car->m_bc - lim);
    } else if (diff < 0.0f - k) {
        ((CVehicle *)car)->Func_1204C0(car->m_bc + k);
    } else {
        ((CVehicle *)car)->Func_1204C0(v->m_23c4);
    }
}

// The in-use flag at +0xC5 of an AI engine voice (as in vehiclemodel.cpp).
struct CAIVoiceFlag
{
    char pad00[0xC5];
    bool m_c5;
    char pad_c6[0x168 - 0xC6];
};

// FUNCTION: 0x00171100 ?Slot7@CB3AICar@@UAE_NXZ
// (esc244, ddc body: an unsigned i<5 index loop over a CVehicleAudioSet pointer with a goto to the shared
// `found = 0` exit, and the voice / id read into locals before Init.)
// Claims an AI engine voice (as the shared C_vt_003B11C8::Slot7 does) and starts it; nothing to do
// until the race counters are set.
bool CB3AICar::Slot7()
{
    C_vt_003B11C8 *car = (C_vt_003B11C8 *)this;
    if ((g_raceState.f10 | g_raceState.f0c) == 0)   // esc62: operand order = the game's load order reversed
        return true;
    if (car->m_voice == 0) {
        CVehicleAudioAI *found = 0;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceFlag *)&set->m_ai[i])->m_c5) {
                    ((CAIVoiceFlag *)&set->m_ai[i])->m_c5 = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        car->m_voice = found;
    }
    CVehicleAudioAI *v = car->m_voice;
    if (v) {
        CgsID id = *(CgsID *)&car->m_1970;
        return v->Init(id, car->m_slot);
    }
    return true;
}

// FUNCTION: 0x001711b0
// Tracks which spline entry the car is at: if the car's position (+0x18D0) has not moved on from the remembered
// entry (+0x245C) by more than one, keep it, else search for the last entry before the position; when the entry is
// valid store the float change (+0x10DC - +0x2454) at +0x19E0[entry] and advance the entry round the table.
void CB3AICar::Func_1711B0()
{
    CAIDriverSplineView *v = (CAIDriverSplineView *)this;
    if (!SplineTable() || !SplineTable()->m_count)
        return;
    int pos = v->m_2458;
    int diff;
    if (pos > v->m_18d0)
        diff = AbsInt(pos - SplineTable()->m_08 - v->m_18d0);
    else
        diff = AbsInt(pos - v->m_18d0);
    if (v->m_245c != -1 && diff <= 1) {
        if (SplineTable()->m_e[v->m_245c].m_pos != v->m_18d0)
            goto done;
    } else {
        for (unsigned i = 0; i < SplineTable()->m_count; i++) {
            if (SplineTable()->m_e[i].m_pos < v->m_18d0)
                v->m_245c = (signed char)i;
        }
        if (v->m_245c == -1)
            goto done;
    }
    {
        int slot = v->m_245c;
        v->m_19e0[slot] = v->m_10dc - v->m_2454;
        v->m_2454 = v->m_10dc;
        v->m_245c = (signed char)((unsigned)(v->m_245c + 1) % SplineTable()->m_count);
    }
done:
    v->m_2458 = (unsigned short)v->m_18d0;
}

// The driver fields 0x1712E0 touches (the road position, the lane fraction and the progress counters).
struct CAIDriverFollowView
{
    char           pad00[0x44];
    float          m_44;                // +0x44 height of the car
    char           pad48[0x18C4 - 0x48];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char           pad18CA[6];
    unsigned short m_18d0;              // +0x18D0
    char           pad18D2[0x1BD8 - 0x18D2];
    unsigned short m_1bd8;              // +0x1BD8 (0xFFFF = none)
    char           pad1BDA[6];
    float          m_1be0;              // +0x1BE0
    char           pad1BE4[0x2440 - 0x1BE4];
    char          *m_car;               // +0x2440
    char           pad2444[0x244C - 0x2444];
    float          m_244c;              // +0x244C
    char           pad2450[0x245A - 0x2450];
    unsigned short m_245a;              // +0x245A
    char           pad245C[4];
    int            m_2460;              // +0x2460
};

// FUNCTION: 0x001712e0
// esc529 55 -> MATCH, four source facts: (1) m_1bd8 is `unsigned short` compared with 0xFFFF (the game's imm16
// `66 81 /7 ffff`; `(unsigned short)x` on a short field and `!= -1` both give imm8); (2) `n = v->m_node` read
// BEFORE the pts chain (seg ECX / node AX as the game; after it: EAX/CX); (3) a `p = &pts[n]` pointer with
// p[0]/p[1] (the game's one `lea` base; pts[n]/pts[n+1] fold the index into every movzx), declared a, c, b, d
// (c from the folded index first, then the base); (4) ya named before yb. Earlier: esc373 82 -> 55.
// Checks how far the car has sunk below the road point it is following (the height of the point at the planner's
// distance and the lane fraction minus the car's height, relative to the car's own offset +0x870): above the
// threshold the progress is remembered (+0x245A), far below it for long enough the driver is put back (0x1714F0).
void CB3AICar::Func_1712E0()
{
    CAIDriverFollowView *v = (CAIDriverFollowView *)this;
    if (v->m_seg && v->m_node != 0xFFFF && v->m_1bd8 != 0xFFFF) {
        unsigned n = v->m_node;
        const CAILaneLink *pts = (const CAILaneLink *)v->m_seg->m_track->m_points;
        const CAILaneLink *p = &pts[n];         // this lane point and the next (p[1])
        unsigned a = p[0].m_a, c = p[1].m_a, b = p[0].m_b, d = p[1].m_b;
        float t1 = ClampF(v->m_1be0, 0.0f, 1.0f);
        float t2 = ClampF(m_planner.DistanceToCarSegFwd(), 0.0f, 1.0f);
        const CVec4 *T = (const CVec4 *)g_pickupState[4];
        float ya = T[a].y;
        float yb = T[b].y;
        float bd = (T[d].y - yb) * t1 + yb;
        float ac = (T[c].y - ya) * t1 + ya;
        float y = (ac - bd) * t2 + bd;
        v->m_244c = v->m_44 - y;
        float diff = v->m_244c - *(float *)(v->m_car + 0x870);
        if (diff > -krGapAhead) {
            v->m_245a = v->m_18d0;
            v->m_2460 = 0;
        } else if (-krGapBehind > diff) {
            if (++v->m_2460 > 60) {
                Func_1714F0(v->m_245a - 8, 0, (CRacer *)this);
                v->m_2460 = 0;
            }
        } else
            v->m_2460 = 0;
        return;
    }
    v->m_244c = 0.0f;
    v->m_245a = v->m_18d0;
    v->m_2460 = 0;
}

// FUNCTION: 0x001714c0
// Caller 0x1708E4 (Slot1) calls this before 0x1711B0.
void CB3AICar::Update1714C0()
{
    if (!m_18fa && m_1920 == 1 && m_19a8) {
        m_19a8 = false;
        Slot8(0);
    }
}

// The driver fields 0x1714F0 touches, and the car's force accumulators it clears.
struct CAICarForces
{
    char  pad00[0xF0];
    CVec4 m_f0, m_f1, m_f2, m_f3, m_f4; // +0xF0..+0x13F
};
struct CAIDriverPlaceView
{
    char           pad00[0x18C4];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char           pad18CA[6];
    int            m_18d0;              // +0x18D0
    char           pad18D4[0x2440 - 0x18D4];
    CAICarForces  *m_car;               // +0x2440
    char           pad2444[0x245A - 0x2444];
    short          m_245a;              // +0x245A
};
extern void Func_10A960(CPlayerCar *car);       // 0x10A960 (src/vehicle/C_vt_003B1108.cpp)

// FUNCTION: 0x001714f0 ?Func_1714F0@@YAXHPAXPAUCRacer@@@Z
// Puts the AI driver at spline position `value` (wrapped round the lap count, or clamped on a point-to-point
// track): re-bases the road node by the change in position, clears the car's force accumulators and the steering
// state, replans, and re-places the car on the road. `carField` is the matrix to apply first, when given.
void Func_1714F0(int value, void *carField, CRacer *driver)
{
    CAIDriverPlaceView *d = (CAIDriverPlaceView *)driver;
    if (carField)
        SetMasterMatrix((SMatHolder *)d->m_car, (const SMat4 *)carField);
    d->m_18d0 = value;
    if (value >= g_raceState.numSplits) {
        if (g_raceState.pointToPoint)
            d->m_18d0 = g_raceState.numSplits - 1;
        else
            d->m_18d0 = value % g_raceState.numSplits;
    }
    d->m_245a = (short)d->m_18d0;
    CRoadSeg *seg = d->m_seg;
    int node = d->m_node;
    unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
    unsigned short next = seg->m_track->m_nodes[node].m_next[0];
    while (id != 0xFF) {
        seg = &g_roadSegs[id];
        node = next;
        id = seg->m_track->m_nodes[node].m_seg[0];
        next = seg->m_track->m_nodes[node].m_next[0];
    }
    int start = *(short *)&seg->m_track->m_nodes[node];
    d->m_seg = seg;
    int delta = d->m_18d0 - start;
    bool loops = seg->m_track->m_loops;
    node += delta;
    if (loops) {
        if (node < 0)
            node += seg->m_track->m_count;
        if (node > seg->m_track->m_count)
            node -= seg->m_track->m_count;
    } else {
        if (node < 0)
            node = 0;
        if (node > seg->m_track->m_count)
            node = seg->m_track->m_count - 1;
    }
    d->m_node = (unsigned short)node;
    CAICarForces *car = d->m_car;
    car->m_f0.v = _mm_setzero_ps();
    car->m_f1.v = _mm_setzero_ps();
    car->m_f2.v = _mm_setzero_ps();
    car->m_f3.v = _mm_setzero_ps();
    car->m_f4.v = _mm_setzero_ps();
    CB3AICar *a = (CB3AICar *)driver;
    a->m_19c0.v = _mm_setzero_ps();
    a->m_19d0.v = _mm_setzero_ps();
    a->m_planner.Reset();
    CB3AICar::Func_1709F0(a, RaceState16());
    Func_10A960((CPlayerCar *)d->m_car);
}

// FUNCTION: 0x00171650
// Slot 8: restart the (shared) vehicle model; on a restart the AI also clears its steering state,
// otherwise the car's matrix is reset (+0x10) and the car's master matrix is re-applied.
void CB3AICar::Slot8(bool restart)
{
    ((C_vt_003B11C8 *)this)->C_vt_003B11C8::Slot8(restart);
    if (restart) {
        m_19c0.v = _mm_setzero_ps();
        m_19d0.v = _mm_setzero_ps();
        m_planner.Reset();
        Func_1709F0(this, RaceState16());
        *((bool *)this + 0x245E) = true;
        return;
    }
    SMat4 *m = (SMat4 *)((char *)this + 0x10);
    m->r[3].y = -100000.0f;
    SetMasterMatrix(*(SMatHolder **)((char *)this + 0x2440), m);
}

// FUNCTION: 0x001716d0
// How far apart a and b are sideways: |(a - b) . right|, both flattened (a's right vector,
// used as-is when it has no horizontal length). a=EAX, b=ECX.
float CarGapOther(const CCarEntity *a, const CCarEntity *b)
{
    CVec4 diff = Vec4Sub(a->m_world.row[3], b->m_world.row[3]);
    CVec4 dir = a->m_world.row[0];
    dir.y = 0.0f;
    diff.y = 0.0f;
    CVec4 u;
    if (!(LengthSq(dir) < kVec4ZeroLenSq)) {
        dir.Normalise();
        u = dir;
    } else
        u = a->m_world.row[0];
    return Abs(diff.Dot(u));
}
