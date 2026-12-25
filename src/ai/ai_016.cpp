// AI road/planner helpers (config/tu_split.csv tu 472, 0x1718A0-0x179760). Only the small
// functions are decompiled so far. Names are placeholders.
#define OWN_g_pickupState            // (b6x) config/inobject_keep.txt
#include "ai/airoad.h"
#include "ai/aiplanner.h"
#include "core/rdataconst.h"
#include "ai/aibehaviour.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include <string.h>
#include "game/racers.h"
#include <stdlib.h>
#include "core/conv.h"
#include "core/maths.h"
#include "world/worldenv.h"
#include "camera/cameratuning.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "core/vec2.h"
#include "core/assign.h"
#include "ai/aispline.h"
#include "ai/aicar.h"
#include "audio/sound3d.h"
#include <math.h>

// Link-only (RULES p572): the game reloads g_worldTime after stores through pointers (AIBehaviour_End, CAIPlanner::Reset)
// and never takes its address; the harness escapes it, in the final link LTCG would hoist its loads. /OPT:REF drops it.
__declspec(selectany) void *volatile g_linkEscapeAiWorldTime[] = { &g_worldTime };

// FUNCTION: 0x00172780
// qsort comparator: entries with the flag clear sort after those with it set, then by m_4, m_0.
int CompareSortEntries(const CAISortEntry *a, const CAISortEntry *b)
{
    if (a->m_8 == b->m_8) {
        int x = a->m_4;
        int y = b->m_4;
        if (x == y) {
            x = a->m_0;
            y = b->m_0;
        }
        return x - y;
    }
    return a->m_8 ? -1 : 1;
}

// FUNCTION: 0x001746f0
void CRoadSeg::Func1746F0(unsigned short node, CVec4 *out)
{
    CONV_STACK(node);
    CVec4 v;
    Point(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}

// An entry of a track's point list: two indices into the road point table.
struct SRoadPtPair { unsigned short m_a, m_b; };

// FUNCTION: 0x00174740 ?Point@CRoadSeg@@QAEXGPAUCVec4@@@Z
// h7a 50 -> MATCH: this entry read as PTS[node] at each use (a pointer p for entries node and node + 1: 50-62) and the
// first arm's PTS[node + 2] read twice; PTS[node + 1] without a pointer as well: 132.
// (formerly NONMATCHING 50; h6a 62 -> 50: the first arm reads its entry through a pointer
// (~480 climbed forms of the arms, entry pointers and sums; the same pointer in the last arm does not help). h1a 62 unchanged: the game gives EBX to `this` and rematerialises the track, ours keeps the track in EBX; tried: the entries exposed 177, out / self exposed 62 / 68, table and int node locals 62, sum locals 65, arms duplicated 66; (match_m12: convention and frame now match, node=EAX, this and out on the stack via CONV_STACK_THIS/CONV_STACK(out), and the callers 0x1746F0/0x1754B0 keep MATCH with this body; score 150) the game keeps `this` in EBX for the whole body and re-reads this->m_track in each arm and before the sums (rematerialised), ours caches the track in EBX and lets `this` die, so e0..e3 get other registers and the sums are scheduled differently; tried: t/pts locals, m_track-> re-read everywhere (current), e2/e3 declared first, unsigned short e's, split sums, mixed local/re-read; permuter 8 min best 147; esc210: the point table T re-read per use (macro) 150 -> 138; p and pair re-read everywhere 170-173; esc543 (esc541's lead): e0..e3 written through a forceinline out-pointer pair helper `RoadPair(m_track, i, &e2, &e3)`: ushort e's 217, unsigned 150, the stores do not kill the track CSE; f38v 138 -> 62: the sum part now equals the game's (three XMM registers; ours used XMM0-XMM4, which cost CalcRiskOfPosition 0x16FB50 its XMM4 zero in the whole-program link: relink f38v_a1 +0x16FB50, 0 lost): two three-term Vec4Add nests in named CVec4 locals, the fourth term of each added inside the Vec4Sub call (one _mm_add_ps chain or one add per statement loads all four p terms first: 138-150; two four-term nests: 101; the fourth terms as statements: 138), and `e2 = e0 = ..` in the shared-end arm (the game loads e0/e1 and copies to e2/e3; this alone gives the game's index homes ECX/EDX/ESI/EDI, 138 -> 109). Left, the head only: the game keeps `this` in EBX and the entry's m_track in EDX for the two count tests and both m_loops tests, re-reads m_track for each arm's body (arm 1: `mov ecx,edx` copy; arm 2: `mov ecx,[ebx+4]` above the je) and before `p`, and leaves a dead `lea ecx,[ecx+edx*4]` after arm 1's PTS[count] reads; ours keeps m_track in EBX from the entry to `p` and `this` in ECX. Tried f38v: a `t` local for the tests (same code), `&PTS[node]` (same), no CONV_STACK_THIS (this=ECX, same CSE, 6 MATCHes lost), a by-value `SRoadPtPair RoadPair(track, i)` helper with pair locals (dword copies + shr, 217, 7 MATCHes lost))
// out =(sum of the four points of the next two entries) - (sum of the four points of this entry
// and the next); the entries are index pairs into the road point table (g_pickupState[4]).
void CRoadSeg::Point(unsigned short node, CVec4 *out)
{
    CONV_STACK_THIS();      // no pin on out: it made the callers' vectors escape (h3s: 0x1772A0 105 -> 84)
#define PTS ((const SRoadPtPair *)m_track->m_points)
    unsigned e0, e1, e2, e3;
    if (node == m_track->m_count - 2) {
        if (m_track->m_loops) {
            e2 = PTS[1].m_a;
            e3 = PTS[1].m_b;
        } else {
            e2 = PTS[m_track->m_count].m_a;
            e3 = PTS[m_track->m_count].m_b;
        }
        e0 = PTS[node + 2].m_a;
        e1 = PTS[node + 2].m_b;
    } else if (node == m_track->m_count - 1) {
        if (m_track->m_loops) {
            e0 = PTS[1].m_a;
            e1 = PTS[1].m_b;
            e2 = PTS[2].m_a;
            e3 = PTS[2].m_b;
        } else {
            e2 = e0 = PTS[m_track->m_count].m_a;
            e3 = e1 = PTS[m_track->m_count].m_b;
        }
    } else {
        e0 = PTS[node + 2].m_a;
        e1 = PTS[node + 2].m_b;
        e2 = PTS[node + 3].m_a;
        e3 = PTS[node + 3].m_b;
    }
    // h7a: this entry is indexed through the track at each use and only the next one through a pointer; the extra
    // uses of `this` give it EBX and make every arm re-read m_track, as in the game.
    const SRoadPtPair *next = PTS + node + 1;
#define T ((const CVec4 *)g_pickupState[4])    // esc210: re-read per use (local T: 150)
    CVec4 lo = Vec4Add(Vec4Add(T[PTS[node].m_a], T[PTS[node].m_b]), T[next->m_a]);
    CVec4 hi = Vec4Add(Vec4Add(T[e0], T[e1]), T[e2]);
    *out = Vec4Sub(Vec4Add(hi, T[e3]), Vec4Add(lo, T[next->m_b]));
#undef T
#undef PTS
}

// FUNCTION: 0x00174a50
// True when node a is ahead of node b along the track (within half its length on a loop).
// m49x: plain, so callers see a read-only leaf (h12a's reference to `half` made it a memory writer): 0x176AF0 keeps m_216 over the call
// and, short of registers, loads it twice (`mov cx,[+216h]; movzx ebx,cx` .. `mov ax,[+216h]`), as in the game.
bool CRoadSeg::IsBefore(unsigned short a, unsigned short b)
{
    CRoadTrack *t = m_track;
    int half = t->m_count >> 1;
    int d = a - b;
    if (t->m_loops) {
        if (d < 0)
            half = -half;
        if (d < half)
            return true;
        return false;
    }
    if (d >= 0)
        return true;
    return false;
}

// FUNCTION: 0x00174fe0
// Neighbour segment across `link` from *node (0 if none); advances *node onto it.
// Parameter order (node, seg, link) and the re-read seg->m_track chain give link=EAX->ESI, seg=ECX, node=EDI.
CRoadSeg *RoadNextOnLink(unsigned short *node, CRoadSeg *seg, int link)
{
    unsigned char id = seg->m_track->m_nodes[*node].m_seg[link];
    if (id == 0xFF)
        return 0;
    *node = seg->m_track->m_nodes[*node].m_next[link];
    return &g_roadSegs[id];
}

// FUNCTION: 0x00175360
CRoadSeg *CRoadSeg::Step(unsigned short *node, int link)
{
    unsigned char id = m_id;
    RoadFind(this, *node, link, &id, node, true);
    return &g_roadSegs[id];
}

// The key table behind a CKeyHandle (+0x04): word pairs (the two points of a segment) indexing the point array.
struct CKeySegPoints { unsigned short m_a, m_b; };
struct CKeyHandleView
{
    char             pad00[4];
    CKeyIndex       *m_index;           // +0x04
};

// 2D cross product on the road plane (x, z of the CVec4 points).
static __forceinline float KeyCross(const CVec2 &a, const CVec2 &b)
{
    return a.y * b.x - b.y * a.x;
}

// `s` plus the cross product of a and b, added term by term.
static __forceinline float KeyCrossAdd(float s, const CVec2 &a, const CVec2 &b)
{
    return s - b.y * a.x + a.y * b.x;
}

// FUNCTION: 0x00173790 ?Score@CKeyHandle@@QAEMGPAUCKeyCtx@@@Z (MATCH h8a, was 342: an if / else-if / else chain (the
// merged ratio tail then sits in arm 1 with arm 2 jumping back: 157), the four differences in the SAME four function-scope
// CVec2 a, b, c, d in every arm (the game's slots -8, -0x10, -0x18, -0x20 are shared by position, not by meaning: 109), in
// the order g, p, u, v, and the middle coefficient summed term by term through a const-reference helper (0). With the
// terms spelled out on the locals 109, `KeyCross(b, a) + KeyCross(c, d)` 147)
// Where `ctx` lies across the quad of the key's two segments (corners A, B of the first segment, C, D of
// the second), as a 0..1 parameter along A->B: the inverse bilinear solve for the quad A + s*u + t*v +
// s*t*g (u = B-A, v = C-A, g = A-B-C+D). Segments with a repeated end point are triangles and give the
// ratio of the cross products against the long edge instead.
float CKeyHandle::Score(unsigned short idx, CKeyCtx *ctx)
{
    const CKeySegPoints *e = (const CKeySegPoints *)((CKeyHandleView *)this)->m_index->m_idx + idx;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    unsigned short ia = e[0].m_a, ib = e[0].m_b, ic = e[1].m_a, id = e[1].m_b;
    CVec2 A, B, C, D, pos;
    A.x = pts[ia].x; A.y = pts[ia].z;
    B.x = pts[ib].x; B.y = pts[ib].z;
    C.x = pts[ic].x; C.y = pts[ic].z;
    D.x = pts[id].x; D.y = pts[id].z;
    pos.x = ((const CVec4 *)ctx)->x; pos.y = ((const CVec4 *)ctx)->z;
    CVec2 a, b, c, d;
    if (ic == id) {
        a = pos - A;                    // p
        b = B - A;                      // the long edge
        c = C - A;                      // the side
        return KeyCross(a, b) / KeyCross(c, b);
    } else if (ia == ib) {
        a = pos - C;
        b = D - C;
        c = A - C;
        return KeyCross(a, b) / KeyCross(c, b);
    } else {
        a = A - B - C + D;              // g
        b = pos - A;                    // p
        c = B - A;                      // u
        d = C - A;                      // v
        float qa = KeyCross(a, d);
        float qb = KeyCrossAdd(KeyCross(b, a), c, d);
        float qc = KeyCross(b, c);
        float disc = qb * qb - qc * qa * 4.0f;
        float root = Sqrt(disc);
        if (Abs(qa) < g_k3A7ED8)
            return 0.0f - qc / qb;
        return (root - qb) / (qa * 2.0f);
    }
}

// FUNCTION: 0x00173ae0 ?ScoreAlt@CKeyHandle@@QAEMGPAUCKeyCtx@@@Z (MATCH esc371: each mid-point is `Vec4Add(b, a) * 0.5f` through the header CVec4::operator*(float) (its `float t = s; _mm_load1_ps(&t)` copy stores the splat after the add, once per call); the old forceinline KeyMid helper splatting its by-value float param scored 80)
// How far along the line through the key's two segment mid-points `ctx` is: the distance from the first mid-point
// to the position, over the mid-point separation, clamped to [0, 1] (0 when the mid-points coincide).
float CKeyHandle::ScoreAlt(unsigned short idx, CKeyCtx *ctx)
{
    const CKeySegPoints *e = (const CKeySegPoints *)((CKeyHandleView *)this)->m_index->m_idx + idx;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 hi = Vec4Add(pts[e[1].m_b], pts[e[1].m_a]) * 0.5f;
    CVec4 lo = Vec4Add(pts[e[0].m_b], pts[e[0].m_a]) * 0.5f;
    CVec4 d;
    d.v = _mm_sub_ps(hi.v, lo.v);
    float len = d.Length();
    if (IsNearZero(len))
        return 0.0f;
    CVec4 off;
    off.v = _mm_sub_ps(((const CVec4 *)ctx)->v, lo.v);
    float t = off.Length() / len;
    return ClampF(t, 0.0f, 1.0f);
}

// FUNCTION: 0x00173c40
// j1a: the node is an unsigned short, not airoad.h's int: 0x176951 pushes the caller's EDI as loaded (`mov di,[..]`).
bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start)
{
    CONV_STACK(start);
    if (slot == 0xFF)
        return false;
    return g_roadSegs[slot].m_track->ClearAhead(start, count);
}

// FUNCTION: 0x00173c60
bool CRoadTrack::ClearAhead(unsigned short from, unsigned short count)
{
    // h10a: the node is stepped through a pointer. The code is the same, but the callers (0x175B10, 0x176290) then
    // take the call as one that writes memory and re-read the planner and the driver after it, as the game does.
    unsigned short node = from;
    unsigned short *next = &node;
    while (count != 0) {
        count--;
        if ((m_nodes[node].m_flags & 7) == 5)
            return false;
        (*next)++;
        if (node >= m_count) {
            if (!m_loops)
                return true;
            *next = 0;
        }
    }
    return true;
}

// CRoadTrack::ClearAhead (0x173C60) expanded in place: AILanePoint, AILaneLength and UpdateCurrentSegment's
// lane hop inline it (the copy in ai_014.cpp serves that TU).
static __forceinline bool ClearAheadInline(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & 7) == 5)
            return false;
        from++;
        if (from >= t->m_count) {
            if (!t->m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// RoadRangeClear 0x173C40 for one node, as its callers expand it (h2a: AILaneAfter 73 -> 0). SegNodeClear keeps the
// ClearAhead call, SegNodeClearInline expands that too. `slot` = segment id, 0xFF = none (not clear).
static __forceinline bool SegNodeClear(unsigned char slot, unsigned short node)
{
    if (slot == 0xFF)
        return false;
    return g_roadSegs[slot].m_track->ClearAhead(node, 1);
}
static __forceinline bool SegNodeClearInline(unsigned char slot, unsigned short node)
{
    if (slot == 0xFF)
        return false;
    return ClearAheadInline(g_roadSegs[slot].m_track, node, 1);
}

// FUNCTION: 0x00178190
// The planner's current road segment (+0x1D4) and node (+0x210); caller set: 0x176E33.. (this=EBX).
void CAIPlanner::UpdateRoadDistance()
{
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    *(float *)((char *)this + 0x1DC) = seg->Distance(m_node210, &m_200, 0.0f);
}

// FUNCTION: 0x00178aa0
// The path's current direction (m_70 when m_151 is set, else m_10); returned through a hidden
// slot in EAX (the caller 0x16AC10 passes `lea eax,[esp+0x2c]`).
CVec4Raw CAIPathState::GetDirection()
{
    if (m_151) {
        return *((const CVec4Raw *) & m_70);
    }
    return *((const CVec4Raw *) & m_10);
}

struct CRoadDist { float m_d; float m_pad; };       // 8-byte entries at CRoadTrack+0x04

// FUNCTION: 0x00175190 (MATCH m12s, 17 -> 0: id / next read in front of the loop and again at the latch, as in AILanePoint 0x175390; VC joins the
// two copies late, so the loop head gets no pad. The dead asm must not name a variable: CONV_EXPOSE(next) or (link) 33.
// Attempts before: i2a, about 10,000 forms in a micro harness: 17. h5a 17 unchanged, 21 more forms. h2a 17 unchanged: SegNodeClearInline as the whole test 85 (4 loop forms). h1a 17 unchanged: next = EDI / count = ESI (game the reverse); AILaneLength's recipe (id/next at the latch, dead asm in the body) 33-64, ClearAheadInline 85, `from` before `count` 21, `n = &nodes[next]` 17; the permuter's 9 only adds a dead second use of `next`, which shows its use count decides the register; w21b (twin 0x1750C0 FollowLink, MATCH): its `while (seg)` outer loop with a pre-loop id check and the bottom reload of id/next through g_roadSegs[id].m_track->m_nodes[next] = 85 here (worse than the done-flag loop); a static inline recursive walk helper under `#pragma inline_recursion(on)` + inline_depth(2) (pragmas also around RoadStepFind) stays an out-of-line call = 214, so the recursion hypothesis cannot be tested with source-level inlining; the twin's inner ClearAhead loop is the same count/from form as ours; esc259: 91 -> 17 with ddc's body (n = &nodes[nd] row pointer, ClearAhead written out as a count/from loop with a CRoadSeg *c0 copy); left: next ESI vs count EDI swapped and a 3-byte loop-head pad before the unrotated walk (tried: from before count 21, int count 27, next loaded first 81, no n 60, do-while 17; esc291: goto top / for(;;) / goto in the if arm 74 (rotated); a tail-recursive static helper walk(n, nodes, nd, link, outSeg, outNode) stays out of line but gets the game's next=ESI/count=EDI and no outer pad: the game's outer loop may be a tail call turned jump; a __forceinline helper holding the loop did not build in tryfn --variants); earlier: original reloads g_roadSegs[id].m_track in the ClearAhead loop (keeps id*8 in EDX) and keeps next in ESI, ours keeps the track in EBP and spills id; tried: ClearAhead call, expanded ClearAhead, nodes cached vs reloaded, for(;;) vs while, CONV_STACK all params; r3b: no tn local (g_roadSegs[id].m_track-> at each use) and a CRoadSeg *s local: 66/67 diff lines vs 58 now; esc171: the outer walk as a done-flag loop is unrotated like the game, 123 -> 91 (esc164 do-while same 91; ClearAhead as a call 140; failure as done=true 91; tn local 93; no CONV_STACK 93-103); esc580: a recursive walk helper (forceinline or inline) 110, a goto loop 74, count/next declared at function scope 17, `unsigned count` 27, from before count 21, permuter 600 s 17)
// Follows `link` from `node` of `seg` through successive segments while the node reached is
// clear (CRoadTrack::ClearAhead(next, 1)); outSeg/outNode get the last clear segment and node
// (0xFF / 0xFFFF when there is none).
void __stdcall RoadStepFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode)
{
    CONV_STACK(seg);
    CONV_STACK(node);
    CONV_STACK(link);
    CONV_STACK(outSeg);
    CONV_STACK(outNode);
    unsigned short *outNode_0 = outNode;
    *outSeg = 0xFF;
    *outNode_0 = 0xFFFF;
    unsigned char id = seg->m_track->m_nodes[node].m_seg[link];
    unsigned short next = seg->m_track->m_nodes[node].m_next[link];
    for (;;) {
        LOOP_UNROTATED();
        if (0xFF == id)
            return;
        if (!ClearAheadInline(g_roadSegs[id].m_track, next, 1))
            return;
        *outSeg = id;
        *outNode_0 = next;
        CRoadSeg *w = &g_roadSegs[id];
        id = w->m_track->m_nodes[next].m_seg[link];
        next = w->m_track->m_nodes[next].m_next[link];
    }
}

// FUNCTION: 0x001752a0
// From `node` of `seg`, follows link `link` road to road until the node reached is a stop (forwards: kind 4 or 5;
// backwards: kind 5 with no further link); reports the segment id and node. No link: the start itself.
// (f22a: seg=EAX, node=DX with the four others on the stack comes from the body, not from a pin: `node` is never
// reassigned (the walk has its own cursor `next`, initialised from it and used for the first test) and the track's
// node array is re-read at each use. With `node = next` in the loop the word param stayed on the stack and link
// arrived in ESI (regs edx/esi, score 76-118); an `unsigned int n = node` cursor next to `next`: 96.)
void __stdcall RoadFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode,
                        bool fwd)
{
    unsigned short next = node;
    unsigned short *cursor = &next;         // h10a: as in ClearAhead: the callers (0x15F5E0) re-read memory after the call
    if (seg->m_track->m_nodes[next].m_seg[link] == 0xFF) {
        *outSeg = seg->m_id;
        *outNode = node;
        return;
    }
    unsigned char id;
    for (;;) {
        id = seg->m_track->m_nodes[next].m_seg[link];
        *cursor = seg->m_track->m_nodes[next].m_next[link];
        seg = &g_roadSegs[id];
        if (fwd) {
            unsigned char kind = seg->m_track->m_nodes[next].m_flags & 7;
            if (kind == 5 || kind == 4)
                break;
        } else {
            CRoadNode *p = &seg->m_track->m_nodes[next];
            if ((p->m_flags & 7) == 5 && p->m_seg[link] == 0xFF)
                break;
        }
    }
    *outNode = next;
    *outSeg = id;
}

// FUNCTION: 0x00174880
// The unit right-hand vector of the lane at a node (point x up); this=ECX is the lane/segment.
void __stdcall AILaneRight(CAISegHolder *lane, unsigned short seg, CVec4 *out)
{
    CRoadSeg *s = (CRoadSeg *)lane;
    CVec4 v;
    s->Point(seg, &v);
    *out = Vec4Cross(v, g_vecUp);
}

// FUNCTION: 0x00175250
CRoadSeg *CRoadSeg::StepSeg(unsigned short *node, int link)
{
    unsigned char id = m_id;
    unsigned short n = *node;
    RoadStepFind(this, n, link, &id, &n);
    if (id == 0xFF)
        return this;
    *node = n;
    return &g_roadSegs[id];
}

static __forceinline float RoadNodeEnd(CRoadSeg *s, unsigned short n)
{
    int i = n - 1;
    if (i < 0)
        return 0.0f;
    return ((const CRoadDist *)s->m_track->m_04)[i].m_d;
}

// FUNCTION: 0x00174a90
// (esc89: the jns/jmp layout of the first node read comes from an inlined helper with an early `return 0.0f`
// (RoadNodeEnd); the XMM numbering came from one result variable assigned in both arms, single return)
float CRoadSeg::Span(unsigned short a, unsigned short b)
{
    float fa = RoadNodeEnd(this, a);
    float fb = 0.0f;
    int ib = b - 1;
    if (ib >= 0)
        fb = ((const CRoadDist *)m_track->m_04)[ib].m_d;
    float r;
    if (b <= a)
        r = fa - fb;
    else
        r = ((const CRoadDist *)m_track->m_04)[m_track->m_count - 1].m_d - fb + fa;
    return r;
}

// FUNCTION: 0x001782b0
float CAIPlanner::DistanceToCarSeg()
{
    char *car = *(char * *)((char *)m_driver + 0x2440);
    CVec4 pos = *(CVec4 *)(*(char * *)(car + 0x204) + 0x30);
    return (*(CRoadSeg * *)((char *)this + 0x1D4))->DistanceTo(m_node, &pos);
}

// FUNCTION: 0x001787d0
// (formerly not matching: the zero in EDX (xor edx,edx; cmp ecx,edx; mov [eax+0x212],dl) comes from four guard
// clauses each with its own `= false` store: zero stores are counted before tail merging (esc50 rule))
void CAIPlanner::UpdateDriftFlag()
{
    char *p = (char *)this;
    if (m_1fc != 0) {
        *(bool *)(p + 0x212) = false;
        return;
    }
    if (m_1f8 != 1 && m_1f8 != 2) {
        *(bool *)(p + 0x212) = false;
        return;
    }
    if (!(*(float *)(p + 0x1EC) > *(float *)(p + 0x298))) {
        *(bool *)(p + 0x212) = false;
        return;
    }
    if (*(float *)(*(char **)((char *)m_driver + 0x2440) + 0xBC) > g_aiTuning.m_driftSpeedThreshold) {
        *(bool *)(p + 0x212) = true;
        return;
    }
    *(bool *)(p + 0x212) = false;
}

// FUNCTION: 0x00178250
// (formerly not matching: formerly not matching: 4-line schedule diff, original loads the last CVec4 dword (mov edx,[edx+0xc]) before push edi, ours after; tried: seg-first, node temp, float temp; permuter candidate)
// esc519: `extern inline` (esc514/esc516): 0x1712E0 and 0x178100 spill XMM values across it (a COMDAT).
extern inline __declspec(noinline) float CAIPlanner::DistanceToCarSegFwd()
{
    char *car = *(char **)((char *)m_driver + 0x2440);
    CVec4 pos = *(CVec4 *)(*(char **)(car + 0x204) + 0x30);
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    return seg->Distance(m_node, &pos, 0.0f);
}

// FUNCTION: 0x00174e70
// The track distance at fractional node t (linear between the cumulative distances).
float CRoadSeg::DistanceAtNode(float t)
{
    CRoadTrack *tr = m_track;
    int count = tr->m_count;
    const CRoadDist *d = (const CRoadDist *)tr->m_04;
    unsigned short k = (unsigned short)(unsigned)t;
    if (k > count)
        k = (unsigned short)count;
    int i = k;
    int im1 = i - 1;
    float lo = (im1 >= 0) ? d[im1].m_d : 0.0f;
    if (i < count)
        return lo + (d[i].m_d - lo) * (t - (float)i);
    return lo;
}

// FUNCTION: 0x00174610 ?Right0@CAILaneView@@
bool CAILaneView::Right0(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[0].m_a], ((const CVec4 *)g_pickupState[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

// FUNCTION: 0x00174680 ?Right1@CAILaneView@@
bool CAILaneView::Right1(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[1].m_b], ((const CVec4 *)g_pickupState[4])[l[0].m_b]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

// Lane flags contributed by one node of a track for a planner (the body of LaneState, accumulating).
// With a human-driven planner (driver+0x1920 == 0) the first loop of LanesAreSideBySide adds 1 only
// for kind-4 nodes, the other two loops add 1 for every node (`test edi,edi; jne; or eax,1` at
// 0x178420 and 0x1784A0, no node test): checkKind.
static __forceinline void LaneNodeFlags(unsigned &r, const CRoadNode *nd, const char *p, bool checkKind)
{
    if (*(int *)(*(char **)(p + 4) + 0x1920) == 0) {
        if (!checkKind || (nd->m_flags & 7) == 4)
            r |= 1;
    } else {
        if (!p[0x1F1] && (nd->m_flags & 7) == 4)
        {
            if (p[0x291])
                r |= 1;
            else
                r |= 4;
        }
        if (!p[0x1F0] && ((nd->m_flags & 7) == 1 || (nd->m_flags & 7) == 3) && *(int *)(p + 0x1FC))
        {
            if (p[0x292])
                r |= 1;
            else
                r |= 4;
        }
    }
}

// FUNCTION: 0x00178310
// Lane flags over the nodes from..to of this segment's track (wrapping on a loop; clamped to the
// last node with bit 2 set on an open track): 4 = a blocked node at the start, else the OR of
// each node's LaneNodeFlags.
int CRoadSeg::LanesAreSideBySide(unsigned short from, CAIPlanner *pl, unsigned short to)
{
    CONV_STACK(pl); CONV_STACK(to);
    unsigned r = 0;
    if ((m_track->m_nodes[from].m_flags & 7) == 5)
        return 4;
    if (to >= m_track->m_count) {
        if (m_track->m_loops)
            to -= m_track->m_count;
        else {
            to = m_track->m_count - 1;
            r = 2;
        }
    }
    unsigned short i;
    if (from > to) {
        for (i = from; i < m_track->m_count; i++)
            LaneNodeFlags(r, &m_track->m_nodes[i], (const char *)pl, true);
        for (i = 0; i <= to; i++)
            LaneNodeFlags(r, &m_track->m_nodes[i], (const char *)pl, false);
    } else {
        for (i = from; i <= to; i++)
            LaneNodeFlags(r, &m_track->m_nodes[i], (const char *)pl, false);
    }
    return r;
}

// Dot(*a - b, n) over xyz into float `r`, spelled out because inline_depth(0) (below) stops CVec4::Dot /
// Vec4Sub inlining (and __forceinline does not override it).
#define SIDE_DOT(r, a, b, n)     {         __m128 sq_ = _mm_mul_ps(_mm_sub_ps((a)->v, (b).v), (n).v);         __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39);         __m128 sum_ = _mm_add_ss(sq_, yzwx_);         __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39);         sum_ = _mm_add_ss(sum_, zwxy_);         _mm_store_ss(&(r), sum_);     }

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x00173e40
// esc149: MATCH once 0x174610/0x174680 became CAILaneView members (Right0/Right1): a member call sets `this`
// (ECX) up last, the game's `mov eax,ebx; mov ecx,esi`.
// Which of the four lane edges around link `node` of the view the position `pos` is on the outer side of
// (further than `thr` along the edge's normalised right vector): 4 = next link's start edge, 1 / 2 = this link's
// start / end edges, 8 = the end edge's mirror. Caller 0x170b30.
unsigned CAILaneView::SideFlags(CVec4 *pos, unsigned short node, float thr)
{
    CONV_STACK(node);
    const CAILaneLink *l = m_links->m_links + node;
    unsigned flags = 0;
    unsigned short b0 = l[0].m_b;
    unsigned short a1 = l[1].m_a;
    CVec4 right;
    if (AILaneRight2(this, (unsigned short)(node + 1), &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[a1], right)
        if (d > thr)
            flags = 4;
    }
    if (Right0(node, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[a1], right)
        if (d > thr)
            flags |= 1;
    }
    if (Right1(node, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[b0], right)
        if (d > thr)
            flags |= 2;
    }
    if (AILaneRight3(node, this, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[b0], right)
        if (d > thr)
            flags |= 8;
    }
    return flags;
}
#pragma inline_depth()

// FUNCTION: 0x001785c0
// 4 = no route; otherwise whether the lanes from..to on a slot's track are side by side.
// j1a: the planner comes first (it is a planner member in all but name): the callers then work out the slot's node
// address before they push the planner, as the game does at 0x177E28 (0x177B90 37 -> 25).
int __stdcall RoadLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to)
{
    CONV_STACK(a); CONV_STACK(from); CONV_STACK(to);
    int d = to - from;
    if (d < 0)
        d += g_roadSegs[slot].m_track->m_count;
    // Both failures jump to one shared return block (esc23 'Block layout': goto keeps it a single
    // block placed after the last test; two `return 4;` get shrink-wrapped apart, `||` puts it last).
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)d))
        goto none;
    return g_roadSegs[slot].LanesAreSideBySide(from, a, to);
none:
    return 4;
}

// FUNCTION: 0x00174f70
// Moves *node by delta along this segment (wrapping on a loop); off the end it steps to a
// neighbouring segment (link 0, then 1) and returns it.
// esc24: `n` declared after the early returns stays in CX until the &n store; the wrap re-reads
// seg->m_track (the `mov ecx,edx` copy); the nested `if (!r) return 0;` keeps the second test.
// esc256: node is declared before delta: the one game call site (0x1757CE) sets DL before EDI (R9).
CRoadSeg *RoadAdvanceNode(unsigned short *node, signed char delta, CRoadSeg *seg)
{
    int v = *node + delta;
    if (v >= 0 && v < seg->m_track->m_count) {
        *node = (unsigned short)v;
        return seg;
    }
    if (seg->m_track->m_loops) {
        *node = (unsigned short)((v + seg->m_track->m_count) % seg->m_track->m_count);
        return seg;
    }
    unsigned short n = *node;
    CRoadSeg *r = seg->StepLink(0, &n);
    if (!r) {
        r = seg->StepLink(1, &n);
        if (!r)
            return 0;
    }
    return r;
}

// FUNCTION: 0x00178830
bool CAIPathReset(CAIPathState *p, int v)
{
    char *b = (char *)p;
    *(int *)(b + 0x154) = v;
    b[0x151] = 0;
    b[0x150] = 0;
    CVec4 *q = (CVec4 *)b;
    q[0xE].v = _mm_setzero_ps();
    q[0xF].v = _mm_setzero_ps();
    q[0xC].v = _mm_setzero_ps();
    q[0xD].v = _mm_setzero_ps();
    q[0x11].v = _mm_setzero_ps();
    q[0x13].v = _mm_setzero_ps();
    q[0x10].v = _mm_setzero_ps();
    q[0x12].v = _mm_setzero_ps();
    q[0x14].v = _mm_setzero_ps();
    for (int i = 0; i < 6; i++) {
        q[i].v = _mm_setzero_ps();
        q[i + 6].v = _mm_setzero_ps();
    }
    return true;
}

// FUNCTION: 0x001744f0
// The right-hand vector of a lane link (a flat link has equal ends, so the next link is used).
// mvploop86: the game's v=ESI, out=EDI (callee-saved, frameless leaf) appear only when every use re-reads
// v->m_links->m_links[...] and g_pickupState[4] (no shared `l`/`pts` locals) and each branch ends in its own
// cross-product store; with shared locals v went to ECX and out to the stack.
bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out)
{
    unsigned a = v->m_links->m_links[i].m_a, b = v->m_links->m_links[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_a].v,
                              ((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_b].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[a].v, ((const CVec4 *)g_pickupState[4])[b].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

// FUNCTION: 0x00174580
// (m31: the harness reports MATCH (v=ESI, out=EDI as in 0x1744F0); the old NONMATCHING note was stale)
bool AILaneRight3(unsigned short i, CAILaneView *v, CVec4 *out)
{
    unsigned a = v->m_links->m_links[i].m_a, b = v->m_links->m_links[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_b].v,
                              ((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_a].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[b].v, ((const CVec4 *)g_pickupState[4])[a].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

// FUNCTION: 0x001748d0
float CAILaneView::SegLength(unsigned short i)
{
    const CAILaneLink *l = m_links->m_links + i;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 d = Vec4Sub(pts[l->m_a], pts[l->m_b]);
    d.y = 0.0f;
    return d.Length();
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001781c0
// The point `dist` (a fraction of the link's flat length) along the planner's current link.
void CAIPlanner::PointAlong(unsigned short node, float dist, CVec4 *out)
{
    const CAILaneLink *l = (*(CAILaneView **)((char *)this + 0x1D4))->m_links->m_links + node;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 a;
    a.v = pts[l->m_a].v;
    CVec4 d;
    d.v = _mm_sub_ps(pts[l->m_b].v, a.v);
    d.Normalise();
    float s = (*(CAILaneView *MATCH_VOLATILE *)((char *)this + 0x1D4))->SegLength(node) * dist;   // MATCH_VOLATILE: only form found (plain loses 0x1781C0)
    CVec4 t;
    t.v = _mm_mul_ps(d.v, _mm_load1_ps(&s));
    out->v = _mm_add_ps(t.v, a.v);
}
#pragma inline_depth()

// FUNCTION: 0x00178100
void CAIPlanner::SetAheadPoint(unsigned short node, CVec4 *out)
{
    float lo = 0.4f;
    *(unsigned char *)&m_260[1] = 0xFF;
    *(unsigned short *)&m_264[1] = 0xFFFF;
    m_26c[1] = 16;
    float d = MaxF(DistanceToCarSegFwd(), lo);
    float hi = 0.6f;
    d = MinF(d, hi);
    PointAlong(node, d, out);
}

// FUNCTION: 0x00174ee0 ?AdvanceNode@CRoadSeg@@QAEPAU1@PAGC@Z
// Moves *node by delta along this segment (wrapping on a loop); off the end of a non-looped
// track it steps onto the first reachable neighbour (link 0, then 1). Returns the segment.
// Same shape as RoadAdvanceNode 0x174F70 (esc24), with the link-0 step expanded.
CRoadSeg *CRoadSeg::AdvanceNode(unsigned short *node, signed char delta)
{
    CONV_STACK(delta);
    int v = *node + delta;
    if (v >= 0 && v < m_track->m_count) {
        *node = (unsigned short)v;
        return this;
    }
    if (m_track->m_loops) {
        *node = (unsigned short)((v + m_track->m_count) % m_track->m_count);
        return this;
    }
    unsigned short n = *node;
    CRoadSeg *r;
    unsigned char id = m_track->m_nodes[n].m_seg[0];   // RoadNextOnLink(&n, this, 0) expanded
    if (id == 0xFF)
        r = 0;
    else {
        n = m_track->m_nodes[n].m_next[0];
        r = &g_roadSegs[id];
    }
    if (!r) {
        r = RoadNextOnLink(&n, this, 1);
        if (!r)
            return 0;
    }
    return r;
}

// FUNCTION: 0x00171d90
// Grants the boost the AI has been waiting for (m_a2c reached) and tracks the request flags.
void CB3AIDriver::UpdateBoostGrant()
{
    if (m_a2c != -1.0f) {
        if (m_a2c < g_worldTime)
            m_a2c = -1.0f;
        m_a18 = true;
    }
    if (m_a18) {
        char *car = (char *)m_racer;
        float amount = *(float *)(car + 0x11D0);
        ((CBoostBar *)(car + 0x119C))->Add(amount);
        m_a17 = false;
        m_a18 = false;
        m_a19 = true;
        return;
    }
    m_a19 = m_a17 != false;
    m_a17 = false;
    m_a18 = false;
}

// FUNCTION: 0x00175020 ?StepLink@CRoadSeg@@QAEPAU1@HPAG@Z
// Steps along link 0/1 to the neighbouring segment if its first node ahead is not blocked.
// esc24: re-reading m_track->m_nodes (no `nodes` local) gives this=ECX/link=EAX; the
// RoadNextOnLink-shaped null result and one shared `return 0` give the entry pushes; the
// ClearAhead(next, 1) expansion declares its count before its cursor (ESI=count, EDX=cursor).
CRoadSeg *CRoadSeg::StepLink(int link, unsigned short *node)
{
    CRoadSeg *s = 0;
    unsigned short next;
    unsigned char id = m_track->m_nodes[*node].m_seg[link];
    if (id != 0xFF) {
        next = m_track->m_nodes[*node].m_next[link];
        s = &g_roadSegs[id];
    }
    if (s) {
        CRoadTrack *t = s->m_track;                 // ClearAhead(next, 1) expanded here
        unsigned short left = 1;
        unsigned short k = next;
        bool ok = true;
        while (left != 0) {
            left--;
            if ((t->m_nodes[k].m_flags & 7) == 5) { ok = false; break; }
            k++;
            if (k >= t->m_count) {
                if (!t->m_loops)
                    break;
                k = 0;
            }
        }
        if (ok) {
            *node = next;
            return s;
        }
    }
    return 0;
}
// FUNCTION: 0x00178520 ?RoadLaneState@@YGIPAUCAIPlanner@@PAUCRoadSeg@@G@Z
// (esc295: declared pl first, unpinned __stdcall: LTCG still homes seg=ECX, pl=EDX, node on the stack, ret 4 (MATCH
// kept), and the caller 0x178B80 now sets ECX (seg) before EDX (pl) as the game does (esc293: right to left in
// declaration order); the explicit __fastcall (seg, pl) set EDX first.
// esc247: seg=ECX, pl=EDX, node on the stack, ret 4 is plain __fastcall; as the member CRoadSeg::LaneState
// `this` went to the stack and node to ECX, every body form tried kept that; airoad.h's member declaration is unused now.)
// Lane state of node `node` on this segment for the planner: 4 = blocked, 1 = lane free, 4/1
// from the planner's side flags otherwise.
unsigned __stdcall RoadLaneState(CAIPlanner *pl, CRoadSeg *seg, unsigned short node)
{
    unsigned r = 0;
    unsigned char kind = seg->m_track->m_nodes[node].m_flags & 7;
    const char *p = (const char *)pl;
    if (kind == 5)
        return 4;
    if (*(int *)((char *)pl->m_driver + 0x1920) == 0) {
        if (kind == 4)
            return 1;
    } else {
        if (!p[0x1F1] && kind == 4)
            r = p[0x291] ? 1 : 4;
        if (!p[0x1F0] && (kind == 1 || kind == 3) && *(int *)(p + 0x1FC)) {
            if (p[0x292])
                return r | 1;
            return r | 4;
        }
    }
    return r;
}

// FUNCTION: 0x001727c0 ?CalcDifficultyIndex@CB3AIDriver@@QAEHXZ
// Ranks the racers (human-controlled first, then by m_4) and returns this car's place.
// numRacers is re-read, not cached in a local: the CSE temporary gets EDI, a declared local got ESI.
int CB3AIDriver::CalcDifficultyIndex()
{
    CAISortEntry entries[6];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        unsigned v = 0;
        if (i < g_pickupState[7])
            v = ((unsigned char *)g_pickupState[3])[0x97 + i * 0x98];
        entries[i].m_4 = v;
        entries[i].m_0 = i;
        entries[i].m_8 = *(int *)((char *)g_raceState.racers[i] + 0x1920) == 1;
    }
    qsort(entries, g_raceState.numRacers, sizeof(CAISortEntry), (int (*)(const void *, const void *))CompareSortEntries);
    int idx;
    for (idx = 0; idx < g_raceState.numRacers; idx++) {
        if (entries[idx].m_0 == *((signed char *)m_racer + 0x19BC))
            return idx;
    }
    return 0;
}

// p565: UpdateCurrentSegment is harness-visible again (the driver calls it). UpdateTarget below cost UpdateRoadDistance
// 0x178190 its match (this=EBX -> stack) until esc58 called 0x176AF0 through a forceinline wrapper (esc44).
// The segment reached from node `n` of `s` along link `link` (0 / 1), or 0 at the end of the track.
static inline CRoadSeg *MvpLinkSeg(CRoadSeg *s, unsigned short n, int link, unsigned short *next)
{
    const CRoadNode &nd = s->m_track->m_nodes[n];
    *next = nd.m_next[link];
    return nd.m_seg[link] == 0xFF ? 0 : &g_roadSegs[nd.m_seg[link]];
}

// The driver's road position (CB3AIDriver +0x18C4 segment, +0x18C8 node), read fresh at each use as the game does.
static __forceinline CRoadSeg *DriverRoadSeg(const char *drv)
{
    return *(CRoadSeg *const *)(drv + 0x18C4);
}
static __forceinline unsigned short DriverRoadNode(const char *drv)
{
    return *(const unsigned short *)(drv + 0x18C8);
}

// UpdateCurrentSegment's view of the planner: the road position it keeps.
struct SPlannerRoad
{
    char           pad0[0x04];
    const char    *m_driver;            // +0x004
    char           pad8[0x1D4 - 0x08];
    CRoadSeg      *m_seg;               // +0x1D4
    unsigned short m_node;              // +0x1D8
    char           pad1DA[0x290 - 0x1DA];
    unsigned char  m_290;               // +0x290
};

#if defined(_M_IX86) && _MSC_VER < 1400
#define HOPPED_FLAG(name) bool name             // unset, as in the original
#else
#define HOPPED_FLAG(name) bool name = false
#endif
// One walk of UpdateCurrentSegment's lane hop: from node `n` of the planner's segment along `link`, stop at the first
// segment whose node range is not clear ahead (or at the end of the track), hop to the first one whose lane check fails.
static __forceinline bool HopAlongLink(CAIPlanner *pl, SPlannerRoad &road, CRoadSeg *s, unsigned short n, int link)
{
    int slot = s->m_track->m_nodes[n].m_seg[link];
    int next = s->m_track->m_nodes[n].m_next[link];
    while (SegNodeClearInline(slot, next)) {
        if (!RoadLaneCheck(pl, slot, next, next + 8)) {
            road.m_seg = &g_roadSegs[slot];
            road.m_node = next;
            road.m_290 = 0;
            pl->ResetLanes();
            return true;
        }
        const CRoadNode &nx = g_roadSegs[slot].m_track->m_nodes[next];
        slot = nx.m_seg[link];
        next = nx.m_next[link];
    }
    return false;
}

// Two equal arms: no instruction and no change of meaning, it only moves the EAX / ECX / EDX rotation at that place (m5s).
#define EQ_ARMS(cond, value) ((cond) ? (value) : (value))

// m9s 91 -> MATCH (about 95 builds more): m5s's five equal arms and `unsigned short dnode` (each still needed), HopAlongLink reads the slot
// BEFORE the node index (plain C++, 13 -> 2), and slot1 gets an early dead assignment (2 -> 0). The notes below are older.
// m5s: 16 reached (59 builds), not used because it needs equal-arm conditionals (`pl ? X : X`, no change of behaviour) and is
// not 0. On top of the code below: `const CRoadNode &nd1 = (pl ? road.m_seg : road.m_seg)->m_track->m_nodes[0];` in the bit-4 arm;
// `pl ? &road.m_290 : &road.m_290` as the third argument of the first two FindClosest calls (&carPos), of the bit-4 arm's last
// one and of the bit-8 arm's last one; `unsigned short dnode` for `int dnode` (61 -> 24 on top of the arms, by itself worse).
// Left at 16: the two bool stores at 0x176361 / 0x176365 exchanged (arms on either SegNodeClear call: no change), HopAlongLink's row address
// (game `lea edx,[eax+ecx]` for link 0, [ecx+eax] for link 1; equal arms on the slot or the next read 17, both 44).
// m7s (45 more builds): 13 with `unsigned char z = ..m_seg[link]; int slot = z ? z : z;` in HopAlongLink on top (link 0's row then gets its
// own register, ESI for EDX). slot0 / slot1 read in the order 0, 1 fixes the two stores but turns the two reloads behind each call (18).
// FUNCTION: 0x00176290 UpdateCurrentSegment (older notes: m5s 100 -> 91: the bit-8 arm's last position passed directly; k1a 117 -> 100 (~600 generated forms): one `next` variable for the links
// of both end-of-track arms, the segment stored before the node in both, slot1 read before slot0. Left: `xor ecx,ecx; mov cx` for the
// driver's node (an unsigned short dnode gives it, but moves the code after it by three bytes: 110), the hop row's pointer
// (`lea edx,[eax+ecx]`), the end-of-track slots, a register rotation at the last two FindClosest calls; `pos` in the bit-4
// arm through CCarEntity::GetPosition 564; FindClosest through a wrapper (4 forms) changes nothing; j1a 322 -> 117 from the branch targets: four arms on both flags, each end-of-track arm with its own flag; i4a 331 -> 322 (1,515 climbed forms): the track's
// last-node compare reads the node member, `at` after it, the link-0 fields through the full path. i2a 370 -> 331 (176 climbed forms): the hop helper reads
// next before slot, both through the full path, and the latch through a node reference; c.Dot(right). Older: h11a no change, 94 climbed forms; h10a 624 -> 370: ClearAhead 0x173C60 now counts as writing memory
// (the game reads the driver's segment and node again after it), the planner through the SPlannerRoad view, FindClosest
// called in each arm, the lane centre as by-value Vec4Add / Vec4Sub, the hop's slot an int read through a row pointer, the
// end-of-track rows read again for link 1. Left: the game keeps pl in EBX through both hop loops with the slot as a dword in
// [esp+0x10], ours has the slot in EBX and reads pl again from [ebp+8]; `c` and `right` have crossed slots; 385 further
// forms of the hop loops (slot / next types, one shared hop tail, index from the byte or the dword) 384 at best. h2a 733 -> 624: the slot tests as the inlined RoadRangeClear (SegNodeClear, 682), the lane hop's `next` a dword read through the segment (624; 24 forms of the hop tried: next / slot as byte / word / dword, row reference, track local, test spelled out: 673-782). w32c 1145 -> 733 (mnemonic skeleton diff 328 -> 149): the driver's segment/node read fresh at each use (DriverRoadSeg/Node, no locals), the link slots kept as bytes (`slot != 0xFF && g_roadSegs[slot].m_track->ClearAhead(next, 1)`, the pointer only where stored), clear0 left unset like the game, ONE FindClosest call after the arms (`find` flag), the lane hop = HopAlongLink twice (`if (!Hop(0)) Hop(1)`), end-of-track arms as `if (node == last) {..} else node++` / `node == 0 ... else node--`; left: the game homes pl in EBX (ours EDI, `&node` ESI, dseg EBX), so ~80 regalloc rows and the [ebp+8] reloads; the hop walks' register use; earlier note: harness-visible draft from the disassembly (mvploop50, p556); ret 4, planner on the stack; not tuned; esc148 1227 -> 1169: the lane hop's node test is the whole ClearAheadInline(track, next, 1) loop, as the game expands it at 0x1765A0/0x176651)
// CB3AITarget::UpdateCurrentSegment. Keeps the planner's segment/node (+0x1D4/+0x1D8) on the car:
// - no node yet: the driver's segment/node if clear, else the clear neighbour along link 0/1 (both clear: the
//   side of the lane centre the driver is on), else the nearest drivable segment (0x173CB0);
// - when the lanes beside the node are not side by side (0x178310), hop to the first linked segment whose lane
//   check (0x1785C0) fails, along link 0 then link 1;
// - then KeyNodeFlags 0x174050 against the car position steps the node +1 (bit 4) or -1 (bit 8), wrapping on a
//   looped track and handing over to the linked segment (or the nearest one) at the ends.
// The end-of-track arms' flag [esp+0xf] ("the link-0 hop was taken") is only ever set to true: the original declares it
// without a value, so when link 0 is not clear it reads stack garbage and may skip link 1. HOPPED_FLAG keeps that for the
// matching build and starts it at false everywhere else (j1a: this flag and the four `clear0 && !clear1` arms, 322 -> 117).
// Always returns true. __stdcall: the game pops the planner itself (ret 4; esc460, the caller 0x175B10 has no
// add esp after the call).
bool __stdcall UpdateCurrentSegment(CAIPlanner *pl)
{
    SPlannerRoad &road = *(SPlannerRoad *)pl;
    const char *drv = road.m_driver;
    const char *car = *(const char *const *)(drv + 0x2440);
    CVec4 carPos = *(const CVec4 *)(*(const char *const *)(car + 0x204) + 0x30);
    if (road.m_node == 0xFFFF) {
        // The driver's segment/node are read again where the game reads them (no local copies).
        CRoadSeg *dseg = DriverRoadSeg(drv);
        if (dseg) {
            unsigned short dnode = DriverRoadNode(drv);
            if (dseg->m_track->ClearAhead(dnode, 1)) {
                road.m_seg = dseg;
                road.m_node = DriverRoadNode(drv);
            } else {
                const CRoadNode &nd = *DriverRoadSeg(drv)->Node(DriverRoadNode(drv));
                unsigned char slot1 = 0;    // m9s: assigned here only to number it first: the game stores slot0 first
                unsigned char slot0 = nd.m_seg[0];                      // and reloads slot1 last
                slot1 = nd.m_seg[1];
                unsigned short next0 = nd.m_next[0];
                unsigned short next1 = nd.m_next[1];
                bool clear0 = SegNodeClear(slot0, next0);
                bool clear1 = SegNodeClear(slot1, next1);
                if (clear0 && !clear1) {
                    road.m_seg = &g_roadSegs[slot0];
                    road.m_node = next0;
                } else if (!clear0 && clear1) {
                    road.m_seg = &g_roadSegs[slot1];
                    road.m_node = next1;
                } else if (clear0 && clear1) {
                    // Both clear: the side of this node's lane centre the driver is on.
                    const unsigned short *w = (const unsigned short *)DriverRoadSeg(drv)->m_track->m_points
                                              + DriverRoadNode(drv) * 2;
                    const CVec4 *P = (const CVec4 *)g_pickupState[4];
                    CVec4 c = Vec4Add(Vec4Add(Vec4Add(P[w[0]], P[w[1]]), P[w[2]]), P[w[3]]);
                    c *= 0.25f;
                    c = Vec4Sub(*(const CVec4 *)(drv + 0x40), c);
                    CVec4 right;
                    dseg->Func1746F0(dnode, &right);
                    if (c.Dot(right) > 0.0f) {
                        road.m_seg = &g_roadSegs[slot0];
                        road.m_node = next0;
                    } else {
                        road.m_seg = &g_roadSegs[slot1];
                        road.m_node = next1;
                    }
                } else {
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, EQ_ARMS(pl, &road.m_290), &carPos);
                }
            }
        } else {
            FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, EQ_ARMS(pl, &road.m_290), &carPos);
        }
    }

    // Lanes not side by side: hop to the first linked segment that fails the lane check, along link 0 then link 1
    // (the game expands the walk twice).
    {
        CRoadSeg *s = road.m_seg;
        unsigned short n = road.m_node;
        if (s->LanesAreSideBySide(n, pl, (unsigned short)(n + 8))) {
            if (!HopAlongLink(pl, road, road.m_seg, n, 0))
                HopAlongLink(pl, road, road.m_seg, n, 1);
        }
    }

    unsigned flags = road.m_seg->KeyNodeFlags(road.m_node, (CKeyCtx *)&carPos);
    unsigned short next;                // k1a: one variable for every link's node (117 -> 100 with the two orders)
    if (flags & 4) {
        CRoadSeg *s = road.m_seg;
        if (road.m_node == s->m_track->m_count - 1) {
            int at = road.m_node;
            if (s->m_track->m_loops) {
                road.m_node = 0;
                return true;
            }
            HOPPED_FLAG(hopped);
            next = s->m_track->m_nodes[at].m_next[0];
            unsigned char slot0 = s->m_track->m_nodes[at].m_seg[0];
            if (SegNodeClear(slot0, next)) {
                road.m_seg = &g_roadSegs[slot0];
                road.m_node = next;
                hopped = true;
            }
            if (!hopped) {
                unsigned char slot1 = s->m_track->m_nodes[at].m_seg[1];
                next = s->m_track->m_nodes[at].m_next[1];
                if (SegNodeClear(slot1, next)) {
                    road.m_seg = &g_roadSegs[slot1];
                    road.m_node = next;
                } else {
                    road.m_node = 0xFFFF;
                    const char *ent = *(const char *const *)(road.m_driver + 0x2440);
                    CVec4 pos = *(const CVec4 *)(*(const char *const *)(ent + 0x204) + 0x30);
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, EQ_ARMS(pl, &road.m_290), &pos);
                }
            }
            pl->ResetLanes();
        } else {
            road.m_node++;
        }
        return true;
    }
    if (flags & 8) {
        if (road.m_node == 0) {
            CRoadSeg *s = road.m_seg;
            if (s->m_track->m_loops) {
                road.m_node = s->m_track->m_count - 1;
                return true;
            }
            const CRoadNode &nd0 = road.m_seg->m_track->m_nodes[0];
            unsigned char slot0 = nd0.m_seg[0];
            next = nd0.m_next[0];
            HOPPED_FLAG(hopped);
            if (SegNodeClear(slot0, next)) {
                road.m_seg = &g_roadSegs[slot0];
                road.m_node = next;
                hopped = true;
            }
            if (!hopped) {
                const CRoadNode &nd1 = EQ_ARMS(pl, road.m_seg)->m_track->m_nodes[0];
                unsigned char slot1 = nd1.m_seg[1];
                next = nd1.m_next[1];
                if (RoadRangeClear(slot1, 1, next)) {
                    road.m_seg = &g_roadSegs[slot1];
                    road.m_node = next;
                } else {
                    road.m_node = 0xFFFF;
                    // The returned position is passed directly, as in the game (m5s: a local `pos` 100, this 91).
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, EQ_ARMS(pl, &road.m_290),
                                                      &(const CVec4 &)(*(CCarEntity *const *)(road.m_driver + 0x2440))->GetPosition());
                }
            }
            pl->ResetLanes();
        } else {
            road.m_node--;
        }
        return true;
    }
    return true;
}

// esc58 (esc44 recipe): UpdateTarget's CVec4 locals make it a 16-class caller; calling 0x176AF0 directly from its
// body re-homes UpdateRoadDistance 0x178190's EBX `this` (two levels down) on the stack. The game keeps EBX.
static __forceinline void CallNextTargetPosition(CAIPlanner *pl)
{
    pl->CalculateNextTargetPosition();
}
// esc210: the same for CalculateSplineVectors 0x178E10 (this=EBX in the game): called straight from this
// 16-class body its EBX `this` went to the stack once AILaneLerp 0x178AD0 lost its CONV_STACKs.
static __forceinline void CallSplineVectors(CAISplineBlock *b)
{
    b->CalculateSplineVectors();
}

// The driver's road position (CB3AIDriver +0x18C4 segment, +0x18C8 node, +0x18CA lane).
struct SDriverRoad
{
    char           pad0[0x18C4];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    unsigned char  m_lane;              // +0x18CA
};

// UpdateTarget's walk from the planner's position along `link` towards the driver's segment `dseg`: true when it is
// reached, false at the end of the track. `end` is the last segment passed.
static __forceinline bool WalkToDriver(CAIPlanner *pl, int link, CRoadSeg *dseg, CRoadSeg *&end)
{
    // MATCH_VOLATILE (i8a): the game's own load of the node at 0x175BBD, in front of the segment's.
    unsigned short n = *(unsigned short MATCH_VOLATILE *)((char *)pl + 0x1D8);
    end = *(CRoadSeg **)((char *)pl + 0x1D4);
    while (end->Node(n)->m_seg[link] != 0xFF) {
        unsigned char slot = end->Node(n)->m_seg[link];
        n = end->Node(n)->m_next[link];
        end = &g_roadSegs[slot];
        if (end == dseg)
            return true;
    }
    return false;
}

// The second try (link 1). MATCH_VOLATILE: only form found; the game loads the planner's segment again here (0x175C1E), as
// CalculateNearEdgePosition 0x1778C0 does; with plain reads the node stays in DX from the first walk (202). i8a: the
// node's own read is plain again (the first walk's is the volatile one: 100 -> 94).
static __forceinline bool WalkToDriverAgain(CAIPlanner *pl, int link, CRoadSeg *dseg, CRoadSeg *&end)
{
    end = *(CRoadSeg *MATCH_VOLATILE *)((char *)pl + 0x1D4);
    unsigned short n = *(unsigned short *)((char *)pl + 0x1D8);
    while (end->Node(n)->m_seg[link] != 0xFF) {
        unsigned char slot = end->Node(n)->m_seg[link];
        n = end->Node(n)->m_next[link];
        end = &g_roadSegs[slot];
        if (end == dseg)
            return true;
    }
    return false;
}

// The same walk, given up at the first segment whose node reached is not clear ahead.
// `next` is the caller's (m2s: 54 -> 42): one variable for both clear walks. With a local in each, its stack slot had
// fewer references than dseg's and the two slots were exchanged. It must be 16 bits wide (int / unsigned: 79).
static __forceinline bool WalkToDriverWhileClear(CAIPlanner *pl, int link, CRoadSeg *dseg, CRoadSeg *&end, unsigned short &next)
{
    end = *(CRoadSeg **)((char *)pl + 0x1D4);
    unsigned char slot = end->m_track->m_nodes[*(unsigned short *)((char *)pl + 0x1D8)].m_seg[link];
    next = end->m_track->m_nodes[*(unsigned short *)((char *)pl + 0x1D8)].m_next[link];
    while (SegNodeClear(slot, next)) {
        end = &g_roadSegs[slot];
        if (end == dseg)
            return true;
        const CRoadNode &nd = *end->Node(next);
        slot = nd.m_seg[link];
        next = nd.m_next[link];
    }
    return false;
}

// Its second try (link 1): one row pointer for the whole walk (k1a: 82 -> 54 together with slot1 before n1 below).
static __forceinline bool WalkToDriverWhileClearAgain(CAIPlanner *pl, int link, CRoadSeg *dseg, CRoadSeg *&end, unsigned short &next)
{
    end = *(CRoadSeg **)((char *)pl + 0x1D4);
    const CRoadNode *nd = &end->m_track->m_nodes[*(unsigned short *)((char *)pl + 0x1D8)];
    unsigned char slot = nd->m_seg[link];
    next = nd->m_next[link];
    while (SegNodeClear(slot, next)) {
        end = &g_roadSegs[slot];
        if (end == dseg)
            return true;
        nd = end->Node(next);
        slot = nd->m_seg[link];
        next = nd->m_next[link];
    }
    return false;
}

// True if x lies strictly between -k and k.
static __forceinline bool WithinRange(float x, float k)
{
    return k > x && x > -k;
}

// m12s (39 forms, 42 holds): first walks with the node as an int, by byte offset, peeled or with their own segment variable 52-193; the
// compare through locals or equal arms 42-97.
// m21s (26 forms, 42 holds): the clear walk's node read once into a local 52 (unsigned) / 81; an unsigned first-walk node and a volatile second one 55; byte-offset
// rows 133, the first test peeled off the free walk 136-193.
// m17s (13 forms, 42 holds): compare through an aggregate or memcpy, `seg = dseg` first, a volatile segment in the clear walk 42; others 77-191.
// m51x (42 kept, 15 builds): both arms of the game begin with `movzx eax,[planner + 1D8h]` (moved in front of the jne), ours with the [1D4h] load:
// each first walk needs the node index before the segment. Index in a local there 69-133, with the segment re-read 42.
// FUNCTION: 0x00175b10 ?UpdateTarget@CAIPlanner@@QAEXXZ (NONMATCHING 42; m2s 54 -> 42: the clear walks share one `next`, all slots
// agree now. After it: the node read once after ClearAhead's result and passed to both first walks (it is then loaded in front of the
// jne, as in the game) 47-180, the free walk's node as a plain read 179. k2a unchanged (~255 forms): the node read once after ClearAhead's result
// and passed to the first walk 89-94, to both first walks 100-152; the first clear walk with one row pointer 142, with a 16-bit `next` 55;
// a volatile +0x1D4 for the compare 91; k1a 82 -> 54 (~1,600 generated forms): the last walk keeps one row
// pointer, slot1 is read before n1. Left: the slots of dseg and next are exchanged (12 rows), the planner's node is loaded in front
// of the jne at 0x175BC4, `mov eax,[seg]; cmp eax,esi` at 0x175B51 (locals for the compare change nothing); i8a 100 -> 82 (~1,650 climbed forms): the forms of the
// four walk helpers above (see their comments); the slots of dseg / next and the load before the compare are unchanged.
// i5a 154 -> 100 (~1,300 climbed forms): the link-1 free walk
// reads the planner again, segment first; the clear walk reads the row through the full path. Left: dseg in [esp+0x14] /
// next in [esp+0x10] (ours the reverse, 13 rows), +0x1D4 loaded before the compare with dseg, the free walk's node loaded
// before its segment (in front of the ClearAhead branch). i3a 167 -> 154, ~1,100 climbed forms: the range test through an
// inlined helper, `!(seg == dseg)`, n1 read before slot1; h11a no change, 15 hand forms (the free walk's node stored through
// a pointer / reference or by a step helper 167-224, the compare reversed 167) and 70 climbed ones; h10a 304 -> 167: ClearAhead 0x173C60 steps its node
// through a pointer, so its callers re-read the planner after it (the walks below need it: 420 with the old body); the free
// walk reads the node before the segment, the clear walk keeps the row in a pointer. Left: the game reads the node again
// for link 1 of the free walk (ours keeps it in DX, which rotates EDX / EDI / ECX there), loads +0x1D4 before the
// compare, and has dseg in [esp+0x14] / next in [esp+0x10] (ours the reverse); 45 hand forms of the walks and their calls
// (by-value or reference arguments, step helpers, one search helper, `last` set early) 167-396. h8a 503 -> 304, frame 0x34 = the game's: the free
// and the clear walk are two helpers (the free one tests and steps through its by-reference segment, re-reading the row at
// each use), each starting from the planner itself; no `dnode` local; the fallback re-reads the row for link 1; both
// differences are the by-value Vec4Sub of the position returned. Left: the game loads m_driver, +0x1D4 and +0x1D8 again
// after the walks and keeps `here` in [esp+0x1c], ours carries drv in [esp+0x14] (a volatile read of m_driver there scores
// 251, not used); tried: walks through pointer / walker-class locals 326-475, CONV_EXPOSE in the loops 304-450, drv
// re-read at every use 338. Older: w49j 539 -> 503: `last` is no longer initialised from seg at the top: WalkToDriverSeg sets `*last = from` at the head of the link-1 walk (the game's `mov esi,[ebx+0x1d4]` at the walk start; seg no longer stays live across LanesAreSideBySide): 519; `int here = DriverRoadNode(drv)` (dword, zero-extended once: the game's `mov [esp+0x1c],ecx`): 503; `int dnode` 521 (worse, kept ushort); left: seg is still cached in ESI/ECX across the call (frame 0x54 vs 0x34), the game compares `mov eax,[ebx+0x1d4]; cmp eax,esi` and keeps dseg ESI / drv EDI; older w49e (no change, 539): the frame 0x54 vs 0x34 is spill slots, not vector slots: ours spills drv (EAX -> [esp+0x20]), dseg ([esp+0x1c]) and the dnode word ([esp+0x2c]) around LanesAreSideBySide because `seg` (loaded into ESI before the call) and `last = seg` stay live across it (ours CSEs the [this+0x1D4] load over the call, the game reloads it at every walk start and keeps only dseg in [esp+0x14] and `here` in [esp+0x1c]); one function-scope `CVec4 v` for carPos / dir (the game's shared slot) left the frame at 0x54 and scored 546 (reverted); rocallee.py: callee pairs SAME-RO/SAME-W, not the esc370 lever; older: w33a 832 -> 539 (skeleton diff 202 -> 129, insns 294 -> 358 of 363): (1) the driver walk is the game's FOUR expanded walks, `if (!dseg->m_track->ClearAhead(here, 1)) {walk link 0 || walk link 1 without the per-step ClearAhead} else {both with it}` through WalkToDriverSeg(.., checkClear, &last) (832 -> 671); (2) the driver re-read from m_driver after each call, `here` re-read after LanesAreSideBySide, the second ClearAhead(here, 1) re-called and the m_290 store through a re-read driver (671 -> 655); (3) the car distance as `CVec4 d = m_200 - m_driver->m_car->GetPosition()` (4-dword copy), `d.Length()` and `dir.Dot(d)` (the game's mulps + shufps sums, 655 -> 539). Tried: unchecked walk through the segment itself (`s->m_track->m_nodes[n]` re-read at the head, the game's pointer idiom) 551 (worse), the walk's `last` as a by-reference loop variable 542, blocks around carPos (same). Left: the game's frame is 0x34 (ours 0x54: carPos / dir / Length temp share slot 0x20 in the game), the unchecked walks' pointer idiom (`ecx = &seg->m_track; [ecx]`), dseg/seg/drv homes (game drv=EDI, dseg=ESI, [esp+0x14] spill). Older: harness-visible draft from the disassembly (mvploop16, p556); not tuned; esc58: out of B3_MVP, UpdateRoadDistance 0x178190 kept by the CallNextTargetPosition wrapper; esc460 836 -> 832: UpdateCurrentSegment is __stdcall (no add esp after the call). Left: the game homes this in EBX and seg in ESI/EDI at entry, ours this=ESI with an extra [esp+0x18] copy of m_owner; the game re-reads [edi+0x18c8] (no node16 local) and its ClearAhead-miss arm walks the node table inline (0x175BBA..0x175C1E) where ours goes straight to the call)
// CB3AITarget::Update. Keeps the planner's target segment/node (+0x1D4/+0x1D8) in step with the driver's road
// position (driver+0x18C4/+0x18C8/+0x18CA), advances the lane-change state m_1f8 (0 -> 1 -> 2 -> 4) when the car
// passes the lane nodes m_214/m_216/m_218 (or is close to / level with its target point), and refreshes the
// target offset (+0x280), distance (+0x1E0), brake distance, spline vectors and behaviour.
// mvploop50: the round-16 draft replaced UpdateCurrentSegment 0x176290 with "first node only", so the node never
// followed the car (rivals steered at a point behind them from GO). Both 0x176290 and the re-sync are drafted now.
void CAIPlanner::UpdateTarget()
{
    char *self = (char *)this;
    CRoadSeg *&seg = *(CRoadSeg **)(self + 0x1D4);
    unsigned short &node = *(unsigned short *)(self + 0x1D8);
    bool force = false;
    if (m_296) {
        m_296 = false;
        force = true;
    }
    if (!UpdateCurrentSegment(this))
        return;
    const SDriverRoad *drv = (const SDriverRoad *)m_driver;
    CRoadSeg *dseg = drv->m_seg;
    if (!(seg == dseg)) {
        if (!dseg->LanesAreSideBySide(drv->m_node, this, (unsigned short)(drv->m_node + 8))) {
            seg = dseg;
            node = drv->m_node;
            self[0x290] = drv->m_lane;
        } else {
            unsigned short here = drv->m_node;
            unsigned short next;                // [esp+0x10]: the node reached, one variable for both clear walks
            CRoadSeg *last;                     // ESI at 0x175C79: the last segment of the link-1 walk (set by it)
            // The driver's segment reached along a link: the planner keeps its own position.
            if (!dseg->m_track->ClearAhead(here, 1)) {
                if (WalkToDriver(this, 0, dseg, last) || WalkToDriverAgain(this, 1, dseg, last))
                    goto located;
            } else {
                if (WalkToDriverWhileClear(this, 0, dseg, last, next) || WalkToDriverWhileClearAgain(this, 1, dseg, last, next))
                    goto located;
            }
            if (dseg->m_track->ClearAhead(here, 1)) {
                const SDriverRoad *d1 = (const SDriverRoad *)m_driver;
                seg = dseg;
                node = d1->m_node;
                self[0x290] = d1->m_lane;
            } else {
                // The driver's node index read in the last segment's track (as the original does).
                const SDriverRoad *d2 = (const SDriverRoad *)m_driver;
                unsigned char slot = last->m_track->m_nodes[d2->m_node].m_seg[0];
                const CRoadNode &nd = last->m_track->m_nodes[d2->m_node];
                int n0 = nd.m_next[0];
                if (RoadRangeClear(slot, 1, (unsigned short)n0)) {
                    seg = &g_roadSegs[slot];
                    node = n0;
                    self[0x290] = d2->m_lane;
                } else {
                    const CRoadNode &nd1 = last->m_track->m_nodes[d2->m_node];
                    unsigned char slot1 = nd1.m_seg[1];
                    unsigned short n1 = nd1.m_next[1];
                    if (RoadRangeClear(slot1, 1, (unsigned short)n1)) {
                        seg = &g_roadSegs[slot1];
                        node = n1;
                        self[0x290] = d2->m_lane;
                    }
                }
            }
        }
        ResetLanes();
        force = true;
    }
located:
    CVec4 d;
    d = Vec4Sub(m_200, m_driver->m_car->GetPosition());
    float len = d.Length();
    if (g_aiTuning.m_distUpdateTargetPos > len)
        force = true;
    CRoadSeg *s = seg;
    unsigned short n = node;
    CVec4 dir;
    s->Point(n, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float dot = dir.Dot(d);
    bool step = WithinRange(dot, g_aiTuning.m_perpDistUpdateTargetPos) ? true : force;
    bool calc = false;
    switch (m_1f8) {
    case 0:
        if (step || s->IsBefore(n, (unsigned short)m_214)) {
            m_1f8 = 1;
            calc = true;
        }
        break;
    case 1:
        if (step || s->IsBefore(n, (unsigned short)m_216)) {
            m_1f8 = 2;
            calc = true;
        }
        break;
    case 2:
        if (step || s->IsBefore(n, (unsigned short)m_node218)) {
            m_1f8 = 4;
            m_1fc = 2;
            calc = true;
        }
        break;
    }
    if (calc) {
        CallNextTargetPosition(this);
        UpdateDriftFlag();
    }
    ((CVec4 *)(self + 0x280))->v = Vec4Sub(m_200, m_driver->m_car->GetPosition()).v;
    *(float *)(self + 0x1E0) = DistanceToCarSeg();
    UpdateBrakeDistance();
    CallSplineVectors((CAISplineBlock *)&m_path);
    ((CAIBehaviour *)&m_170)->Update();
}

// FUNCTION: 0x00176090 ?ResetLanes@CAIPlanner@@QAEXXZ
// Resets the lane-tracking state to "no lane": nodes follow the planner's node, side slots empty.
void CAIPlanner::ResetLanes()
{
    m_1fc = m_1f8 = 2;
    m_node218 = m_node;
    m_1f4 = 5;
    m_1f3 = 0;
    *(unsigned short *)& m_214 = 0xFFFF;
    m_node210 = m_node;
    *(unsigned short *)& m_216 = 0xFFFF;
    *(unsigned short *)& m_2a4 = 0xFFFF;
    *(unsigned short *)& m_2a6 = 0xFFFF;
    m_220.v = _mm_setzero_ps();
    m_230.v = _mm_setzero_ps();
    m_240.v = _mm_setzero_ps();
    (*m_260) = 0xFF;
    *(unsigned short *)& (*m_264) = 0xFFFF;
    (*m_26c) = 16;
    m_260[1] = 0xFF;
    *(unsigned short *)& m_264[1] = (signed char) 0xFF;
    m_26c[1] = 16;
    m_260[2] = 0xFF;
    *(unsigned short *)& 2 [m_264] = 0xFFFF;
    m_26c[2] = 16;
    m_250.v = _mm_setzero_ps();
}


// FUNCTION: 0x00175390 ?AILanePoint@@YGXPAUCAISegHolder@@GHPAUCVec4@@@Z (MATCH h1a, 73 -> 0)
// h1a: id/next read in front of the loop and again at the latch (not once at the head), a segment walker with the
// track read through it at each use, and CONV_EXPOSE(next) inside the body (same recipe as AILaneLength 0x1742F0).
// (Attempts before h1a, for the record: f43c 108 -> 73:the loop variable is the SEGMENT, the `lane` parameter reassigned after the ClearAhead test (`lane = &g_roadSegs[id]`) with the track read through it at every use (no `t` local): the game's three separate `[ecx+4]` loads at entry, the m_track reload after the ClearAhead loop and the one in each arm (`mov edx,[edx+0x60ea30]; mov ecx,[edx+8]`) all come out; the assignment before the ClearAhead call 118, after the arms (arms through g_roadSegs[id]) 127, a separate CRoadSeg local 118, a `nodes` pointer variable (before the loop + end of body / in each arm) 95-98 (the entry m_track loads are CSE'd), the same with no lane assignment 151. Left (73): the game's loop is unrotated with the latch (link reload, pt store, nodes load) duplicated into both arms, each ending `jmp` to the head BEHIND its nodes load; ours rotates (head test duplicated at the bottom, pt carried in EDI on the entry path, pt/next slots 0x14/0x18 swapped). Same code (73): continue in the first arm, do-while(true) / while(true), the link read duplicated (`while (id != 0xFF && Clear..) {..; id = ..; next = ..;}`), declaration orders of node/pt/link, CONV_EXPOSE / CONV_STACK on pt, a `pts` local before the side test, `node = next` in each arm; esc164's `do {..} while (id != 0xFF)` and the done-flag walk are unrotated with a jmp per arm but keep `&lane->m_track` as the loop pointer and next as a dword (107; with a nodes variable 110-140); next read before id 139, the lane assignment inside each arm 88; the walk through a forceinline copy of CRoadSeg::StepLink 0x175020's body (`s = Step(lane, link, &node); if (!s) break; lane = s;`, node or a copy passed by address, the ClearAhead part written out or through ClearAheadInline) 109-129: unrotated, but with a pointer null test and `lea` the game does not have; both exits as `*out = ..; return;` inside the loop 114 (still rotated). Older: (match_m12: harness score 189 -> 108) entry, link/pt slots and the expanded ClearAhead loop match; left: the game keeps `next` in a word stack slot ([esp+0x14]) and reloads g_roadSegs[id].m_track after the ClearAhead loop (EBX there), ours keeps next in EBX and the track in EDX, and rotates the loop (duplicated head); tried (m12): track/nodes/segment loop variable, next/id at function scope, writing next into seg/node directly, RoadNextOnLink(&n, s, link) call (worse), the ClearAhead member call (worse). Earlier: SLaneEdge helper, clear flag; esc171: done-flag walk (with the track or a nodes pointer, failure as break or done=true) and esc164's do-while are unrotated like the game but flip the parameter homes to lane=EAX/seg=ECX (game ECX/AX): 108 -> 111; kept the for(;;); esc506: the game's reloads of lane->m_track in each arm look like pt/link being aliased memory, but address-taking them in dead code changes nothing and volatile pointers to them give 128)
// The road point at a node's left (side == 1) or right edge, after following the node's link
// (side == 1: link 0, else link 1) through successive segments while the node reached is clear.
// seg=EAX (node), lane=ECX (the segment), side and out on the stack; declared (lane, seg) as the call
// sites set them up (mvploop75: this was also declared as AILanePointAt, which the MVP link left a trap).
void __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out)
{
    unsigned short node = seg;
    unsigned pt;
    int link;
    if (side == 1) {
        pt = ((const SRoadPtPair *)((CRoadSeg *)lane)->m_track->m_points)[node].m_a;
        link = 0;
    } else {
        pt = ((const SRoadPtPair *)((CRoadSeg *)lane)->m_track->m_points)[node].m_b;
        link = 1;
    }
    CRoadSeg *w = (CRoadSeg *)lane;
    unsigned char id = w->m_track->m_nodes[node].m_seg[link];
    unsigned short next = w->m_track->m_nodes[node].m_next[link];
    for (;;) {
        CONV_EXPOSE(next);              // h1a: in the loop body: keeps the walk top-tested, as in the game
        if (id == 0xFF)
            break;
        if (!ClearAheadInline(g_roadSegs[id].m_track, next, 1))
            break;
        w = &g_roadSegs[id];
        if (side == 1)
            pt = ((const SRoadPtPair *)w->m_track->m_points)[next].m_a;
        else
            pt = ((const SRoadPtPair *)w->m_track->m_points)[next].m_b;
        id = w->m_track->m_nodes[next].m_seg[link];
        next = w->m_track->m_nodes[next].m_next[link];
    }
    *out = ((const CVec4 *)g_pickupState[4])[pt];
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001754b0
// Signed distance of `pos` from the lane's start point along the lane's flat right vector
// (point x up, y cleared, normalised), divided by the lane length. lane=EDI, seg=ESI.
float __stdcall AILaneOffset(CAISegHolder *lane, unsigned short seg, const CVec4 *pos)
{
    float len = AILaneLength(seg, lane, seg);
    CVec4 dir;
    ((CRoadSeg *)lane)->Point(seg, &dir);
    // Vec4Cross(dir, g_vecUp), written out: inline_depth(0) would also out-line the header inline
    __m128 a1 = _mm_shuffle_ps(dir.v, dir.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    dir.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    dir.y = 0.0f;
    dir.Normalise();
    CVec4 p;
    AILanePoint(lane, seg, 1, &p);
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, p.v), dir.v);       // Dot(pos - p, dir)
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float d;
    _mm_store_ss(&d, sum3);
    return d / len;
}
#pragma inline_depth()

// A node of a road track (10 bytes): the links to the next segments live at +4/+5 (segment) and +6/+8 (node).
struct SRoadNodeLinks
{
    unsigned short m_0;
    unsigned short m_2;
    unsigned char  m_seg;               // +0x04
    unsigned char  m_seg2;              // +0x05
    unsigned short m_node;              // +0x06
    unsigned short m_node2;             // +0x08
};

// CRoadSeg::IsBefore 0x174A50 as CalculateNextTargetPosition expands it: one compare per sign.
static __forceinline bool SegIsBefore(const CRoadSeg *s, unsigned short a, unsigned short b)
{
    CRoadTrack *t = s->m_track;
    int half = t->m_count >> 1;
    int d = a - b;
    if (t->m_loops) {
        if (d >= 0) {
            if (d < half)
                return true;
            return false;
        }
        if (d >= -half)
            return false;
        return true;
    }
    if (d >= 0)
        return true;
    return false;
}

// UpdateRoadDistance 0x178190 as CalculateNextTargetPosition expands it at its last two exits.
static __forceinline void UpdateRoadDistanceInl(CAIPlanner *p)
{
    *(float *)((char *)p + 0x1DC) = (*(CRoadSeg **)((char *)p + 0x1D4))->Distance(p->m_node210, &p->m_200, 0.0f);
}

// The lane's three edge points (current, middle, far) on the side the lane step picked (1 = left, 2 = right).
// k1a: the side and the first node are parameters: after the lane step the game tests its own copies (0x177075, 0x1770A6).
static __forceinline void LaneEdgeSetup(CAIPlanner *p, const int &side, const unsigned short &first)
{
    if (side == 2) {
        p->CalculateNearEdgePosition(first, 2, &p->m_220, (unsigned char *)&p->m_260[0], (unsigned short *)&p->m_264[0]);
        p->CalculateNearEdgePosition(p->m_node218, 2, &p->m_240, (unsigned char *)&p->m_260[2], (unsigned short *)&p->m_264[2]);
        p->CalculateEdgePosition(p->m_216, p->m_214, 1, &p->m_230, (unsigned char *)&p->m_260[1], (unsigned short *)&p->m_264[1]);
        p->m_26c[0] = 2;
        p->m_26c[1] = 1;
        p->m_26c[2] = 2;
    } else {
        p->CalculateNearEdgePosition(first, 1, &p->m_220, (unsigned char *)&p->m_260[0], (unsigned short *)&p->m_264[0]);
        p->CalculateNearEdgePosition(p->m_node218, 1, &p->m_240, (unsigned char *)&p->m_260[2], (unsigned short *)&p->m_264[2]);
        p->CalculateEdgePosition(p->m_216, p->m_214, 2, &p->m_230, (unsigned char *)&p->m_260[1], (unsigned short *)&p->m_264[1]);
        p->m_26c[0] = 1;
        p->m_26c[1] = 2;
        p->m_26c[2] = 1;
    }
}

// Moves the planner onto a node of another segment and forgets its lane.
static __forceinline void StepOntoRoad(CAIPlanner *p, CRoadSeg *road, unsigned short node)
{
    SPlannerRoad &at = *(SPlannerRoad *)p;
    at.m_seg = road;
    at.m_node = node;
    at.m_290 = 0;
}

// The planner's current road segment (m34x). TODO(header): CAIPlanner's +0x1D4 as a member.
static __forceinline CRoadSeg *&SegOf(CAIPlanner *p)
{
    return ((SPlannerRoad *)p)->m_seg;
}

// The lane node to head for, with the state that says which of the three it is (0 near, 1 middle, 2 far).
static __forceinline void ChooseLaneNode(CAIPlanner *p, int state, unsigned short node)
{
    p->m_1f8 = state;
    p->m_node210 = node;
}

// m49x 60 -> 6 (68 builds), all plain C++: IsBefore 0x174A50 is a read-only leaf again (the word load in the first test, the reload of
// m_216, one `push 0`, one `mov eax,ebp`), each path ends with its own copy of ApplyLaneChoice + distance (they merge, but the copy
// behind the first part comes earlier in the EAX / ECX / EDX rotation, tools/scratchorder.py), and the byte at +0x212 is addressed
// through `this` (its stores no longer depend on the others). Left: `movzx eax,[+1D8h]` one row early in the first hop loop. Cause known
// (tools/schedorder.py): RoadLaneCheck must not count as a memory writer either. With a plain ClearAhead 0x173C60 this function is at 0,
// but UpdateCurrentSegment 0x176290 (0 -> 526) and UpdateTarget 0x175B10 (42 -> 140) are fitted to the writer. Without that change: the
// CONV_STACKs of RoadLaneCheck / this dropped, or the node / track read through volatile, 6; the node's row through volatile 49.
// FUNCTION: 0x00176af0 (NONMATCHING 6; history: m34x 68 -> 60: the fields as members instead of reference locals (24 builds); m7s 74 -> 68; k2a 76 -> 74 (~200 forms of the first test, the first two exits, the half-way start and the
// result block): m_node218 stored before m_216; exits through one inline setter that also applies the choice 76-79 (212-239 with
// UpdateRoadDistanceInl); k1a 97 -> 76 (~1,570 generated forms): LaneEdgeSetup takes the side and the first node as parameters
// (the game tests and passes its own copies after the lane step), m_214 stored after the three floats, the last lane choice and the
// road step as inline setters. All six choices through ChooseLaneNode 130. h15a 134 -> 97: `n` first and the track read through the segment in the arms (134 -> 116: no track
// local), the step results stored in AILaneStep's parameter order. Left: the +0x216 word load before its zero-extension in the
// first test (no form of SegIsBefore's arguments or of a local moves it), `mov eax,ebp` places, the result block's schedule (a climb over
// its order broke off early, so that search is not exhausted). h12a 283 -> 134 (~400 climbed forms): the lane step is two whole AILaneStep calls in an if / else
// (VC hoists the ten shared pushes and tail-merges: the ternary that no other form put behind them), the last two exits expand
// UpdateRoadDistance (UpdateRoadDistanceInl), LaneEdgeSetup stores the three sides as constants at the end of each arm, IsBefore
// writes through a reference to its local (callers re-read memory), `road` / `first` locals for the three tests. Left: +0x216 is
// loaded as a word before its zero-extension, `mov eax,ebp` in front of some store groups, i / j byte slots exchanged, startNode slot.
// h8a 311 -> 277: BUG fixed: the lane step ahead is tested against its FIRST node
// (`seg->IsBefore(ahead, a)`, 0x176F8F: ESI = [esp+0x20], later stored to +0x214), ours tested b (301); the +0x216 test is
// IsBefore expanded (SegIsBefore, 294 -> 284); `side` set before the middle edge point (277). No change: declaration order
// and names of the ten step results (the game has j in [esp+0x13] and i in [esp+0x38], ours the reverse), store order of the
// result block (338 in the game's emitted order), two AILaneStep calls 328 / through a helper 274-415, the node ternary as an
// address or a reference helper 275. Left: that ternary still in front of the ten pushes. Older: f42n 373 -> 311 (stmtsweep: `m_1fc = h` after `m_260[0] = -1`; a further sweep: m_214 = a after 13 positions 306, m_1f3 / m_node218 earlier 309 / 310, not landed: the game stores 0x214 second after 0x1f4); w49j 486 -> 373: (1) the three `-1` byte stores and three `-1` word stores of the slot reset alternate per index (m_260[0], m_264[0], m_260[1], ..): 473 -> 431 -> 404 (both copies); (2) startNode (`int startNode = (unsigned short)m_node`) and `int ahead = (unsigned short)n` are dword locals zero-extended once (the game spills `movzx eax,..; mov [esp+..],eax` and has `movzx esi,ax` at the join): 486 -> 473, 404 -> 400; (3) `unsigned short first = m_214` read once before IsBefore and stored to chosen (the game reuses SI): 400 -> 373; the header `unsigned short node` of AILaneStep is RIGHT (an int parameter gives 476 but 0x1771D0 MATCH -> 50: the caller then needs movzx instead of `xor ecx,ecx; mov cx,[..]`, and AILaneStep 105 -> 133; the callee reads it with `movzx edx, word ptr [ebp+0x10]`); tried w49j, no change: the node ternary as an `unsigned short` / `int` local before the call, a static __forceinline helper returning the ternary / if-return (ushort or `(unsigned short)` int: movzx instead of mov ax, same count), plain `m_216 : m_2a6`; `side` as a variable passed to the second CalculateNearEdgePosition 404 -> 409; left: the node ternary still evaluated BEFORE the nine pointer pushes (the game: after them, each arm `xor eax,eax; mov ax,..`), m_count loaded before the m_loops test (the game loads it per arm), the game's neg-arm layout; older w49e (no change, 486): the AILaneStep node argument `g_pickupState[6] > 0 ? (ushort)m_216 : (ushort)m_2a6` is evaluated AFTER the nine pointer pushes in the game (the compare is hoisted above them by the scheduler, the arms sit between `lea`/`push` pairs, each arm `xor eax,eax; mov ax,[..]`), ours evaluates it first and loads `mov ax,[..]` without the xor (the header's `unsigned short node` parameter lets VC drop the zero-extension: an int parameter in include/ai/aiplanner.h is the likely lever, not editable here); the loop-arm test as `if (diff < 0) { if (-half > diff) .. } else if (half > diff)` compiles to the identical 486 (VC canonicalises it; the game's `jl neg-arm; cmp; jge; jmp` layout with the neg block placed after the body is not reached by source order); older: w32c 770 -> 486 (skeleton diff 252 -> 105): the StepLanes arm FIRST (`if (m_1fc != 0 && m_1fc != 1)`, the lane-step state machine is its else) with both walks as `do { check; if (&4) goto ..; advance } while (!StepLanes())` (a `for (;;)` was loop-rotated: the check block duplicated), the order check as direct tests (no `bool check`: it made a setge), the two IsBefore arms each with their own ApplyLaneChoice/UpdateRoadDistance/return, `switch (state)` {1: break; 2: ..; default: return} (the game's dec/je/dec/jne); left: the ternary lane-node argument of AILaneStep is evaluated before the argument pushes (the game pushes the later args first and branches in the middle), zero-extend `xor eax,eax; mov ax,[..]` loads, regalloc. Earlier: first draft: structure follows the original (two link-walking loops, edge set-up for both sides, then the lane step and the order checks); not diffed in detail; AILaneStep's 16-bit out values are modelled as separate variables where the original reads them as dwords; tried: nothing beyond the first compile; esc284: `state = 2` before the m_210 word copy at apply_node218 (esc281 rule 1), 776 -> 770)
// Moves the planner's target on to the next lane step and chooses between the node slots.
void CAIPlanner::CalculateNextTargetPosition()
{
    CONV_STACK_THIS();
    char *base = (char *)this;
    // m34x: the segment, the state (m_1f8) and the chosen node (m_node210) are used as members, all three; reference locals
    // for any of them make the later stores depend on each other (68). m49x: the same for the byte at +0x212 (m_212).

    if (m_1fc != 0 && m_1fc != 1) {
        // Lane following is off (or being re-acquired): step the lanes, hopping to the linked segments until
        // one has a lane step (link 0 first, then link 1).
        if (!StepLanes()) {
            CRoadSeg *startSeg = SegOf(this);
            int startNode = (unsigned short)m_node;
            do {
                int here = (unsigned short)m_node;
                const SRoadNodeLinks *nl = (const SRoadNodeLinks *)SegOf(this)->m_track->m_nodes + here;
                unsigned char next = nl->m_seg;
                unsigned short nextNode = nl->m_node;
                if (RoadLaneCheck(this, next, nextNode, nextNode + 8) & 4) {
                    SegOf(this) = startSeg;
                    m_node = startNode;
                    goto link1;
                }
                StepOntoRoad(this, &g_roadSegs[next], nextNode);
                ResetLanes();
            } while (!StepLanes());
            goto stepped;
        link1:
            do {
                int here = (unsigned short)m_node;
                const SRoadNodeLinks *nl = (const SRoadNodeLinks *)SegOf(this)->m_track->m_nodes + here;
                unsigned char next = nl->m_seg2;
                unsigned short nextNode = nl->m_node2;
                if (RoadLaneCheck(this, next, nextNode, nextNode + 8) & 4)
                    goto noStep;
                StepOntoRoad(this, &g_roadSegs[next], nextNode);
                ResetLanes();
            } while (!StepLanes());
            goto stepped;
        noStep:
            // no lane step found: start from the node itself, half way along its track
            m_1f4 = 0;
            m_214 = m_node;
            m_node218 = SegOf(this)->m_track->m_count - 1;
            m_216 = (short)(((unsigned short)m_node218 + (unsigned short)m_214) / 2);
            *(float *)(base + 0x298) = 5000.0f;
            *(float *)(base + 0x29C) = 5000.0f;
            *(float *)(base + 0x2A0) = 0.1f;
            m_1f4 = 0;
            m_1fc = 1;
            *(char *)(base + 0x213) = 0;
        }
    stepped:
        m_260[0] = -1;
        m_264[0] = -1;
        m_260[1] = -1;
        m_264[1] = -1;
        m_260[2] = -1;
        m_264[2] = -1;
        if (m_1f4 != 0)
            LaneEdgeSetup(this, m_1f4, *(const unsigned short *)&m_214);
        {
            if (SegIsBefore(SegOf(this), m_node, m_216))
                goto apply_node218;
            unsigned short first = (unsigned short)m_214;
            if (SegOf(this)->IsBefore((unsigned short)m_node, first)) {
                m_node210 = m_216;
                m_1f8 = 1;
                ApplyLaneChoice();
                UpdateRoadDistance();
                return;
            }
            m_1f8 = 0;
            m_node210 = first;
            *(char *)&m_212 = 0;
            ApplyLaneChoice();
            UpdateRoadDistance();
            return;
        }
    apply_node218:
        ChooseLaneNode(this, 2, m_node218);     // k1a: the node is loaded before the state is stored (97 -> 91)
        ApplyLaneChoice();                      // m49x: every path has its own copy of the end
        UpdateRoadDistanceInl(this);
        return;
    } else {
        switch (m_1f8) {
        case 1:
            ApplyLaneChoice();
            UpdateRoadDistanceInl(this);
            return;
        case 2: {
            {
                CRoadSeg *s = SegOf(this);
                int n = (unsigned short)m_node218 + 12;
                if (s->m_track->m_loops)
                    n = (n + s->m_track->m_count) % s->m_track->m_count;
                else
                    n = Clamp(n, 0, s->m_track->m_count - 1);
                int ahead = (unsigned short)n;
                unsigned short a, b, c;
                float d, e, f;
                char i, j;
                int g, h;
                bool ok;
                if (g_pickupState[6] > 0)
                    ok = AILaneStep(this, SegOf(this), (unsigned short)m_216, (short *)&a, (short *)&b, (short *)&c, &d, &e,
                                    &f, &g, &h, &i, &j);
                else
                    ok = AILaneStep(this, SegOf(this), (unsigned short)m_2a6, (short *)&a, (short *)&b, (short *)&c, &d, &e,
                                    &f, &g, &h, &i, &j);
                if (ok && g != 0) {
                    CRoadSeg *road = SegOf(this);
                    unsigned short first = a;
                    if (road->IsBefore(ahead, first)) {
                        unsigned short here = (unsigned short)m_node;
                        m_1fc = 0;
                        if (road->IsBefore(first, here)) {
                            m_1f8 = 0;
                            m_node210 = first;
                            *(char *)&m_212 = 0;
                        } else if (road->IsBefore(b, here)) {
                            m_1f8 = 1;
                            m_node210 = b;
                        } else {
                            m_1f8 = 2;
                            m_node210 = c;
                        }
                        // m7s: the order of the loads' registers in the game (DX, AX, ECX, EDX, AL, CL), not of its stores
                        m_216 = b;
                        m_node218 = c;
                        m_1f4 = g;
                        *(float *)(base + 0x298) = d;
                        *(float *)(base + 0x29C) = e;
                        *(float *)(base + 0x2A0) = f;
                        m_1fc = h;
                        *(char *)(base + 0x213) = i;
                        m_1f3 = j;
                        m_214 = first;
                        m_260[0] = -1;
                        m_264[0] = -1;
                        m_260[1] = -1;
                        m_264[1] = -1;
                        m_260[2] = -1;
                        m_264[2] = -1;
                        LaneEdgeSetup(this, g, a);
                        ApplyLaneChoice();
                        UpdateRoadDistance();
                        return;
                    }
                }
            }
            ApplyLaneChoice();
            UpdateRoadDistanceInl(this);
            return;
        }
        default:
            return;
        }
    }
}

// w49j: StepLanes MATCHes only with AILaneStep's `unsigned short node` (the pushed node is `xor ecx,ecx; mov cx,[this+0x1D8]`;
// an int parameter makes it `movzx ecx,word ptr`: 0 -> 50), so the header type is the game's.
// FUNCTION: 0x001771d0
// Steps the planner's lane state: from its lane-following node (+0x210) or, when that is unset,
// from the planner's node (+0x1D8). The two calls differ only in that argument.
bool CAIPlanner::StepLanes()
{
    char *base = (char *)this;
    if ((unsigned short)m_node210 == 0xFFFF) {
        return AILaneStep(this, *(CRoadSeg **)(base + 0x1D4), (unsigned short)m_node, &m_214, &m_216, &m_node218,
                          (float *)(base + 0x298), (float *)(base + 0x29C), (float *)(base + 0x2A0),
                          &m_1f4, &m_1fc, base + 0x213, &m_1f3);
    }
    return AILaneStep(this, *(CRoadSeg **)(base + 0x1D4), (unsigned short)m_node210, &m_214, &m_216, &m_node218,
                      (float *)(base + 0x298), (float *)(base + 0x29C), (float *)(base + 0x2A0),
                      &m_1f4, &m_1fc, base + 0x213, &m_1f3);
}

// An entry of the lane-step table (g_pickupState[2], 12 bytes, sorted by m_seg; count g_pickupState[6]).
struct SLaneStepEntry
{
    unsigned short m_a;                 // +0x00
    unsigned short m_node;              // +0x02
    unsigned short m_c;                 // +0x04
    unsigned short m_d;                 // +0x06 (a float for the caller)
    unsigned char  m_seg;               // +0x08
    unsigned char  m_09;
    unsigned char  m_flags;             // +0x0A bit 2: j; low two bits: the state
    unsigned char  m_0b;
};
#define LANE_TABLE ((SLaneStepEntry *)g_pickupState[2])

// Node `x` moved within the track: wrapped on a loop, else clamped to the range.
// h3s: the track is read from the segment at each use (a track parameter: AILaneStep 21 -> 54).
static __forceinline unsigned short LaneWrapNode(const CRoadSeg *seg, int x)
{
    if (seg->m_track->m_loops)
        return (unsigned short)((x + seg->m_track->m_count) % seg->m_track->m_count);
    return (unsigned short)Clamp(x, 0, seg->m_track->m_count - 1);
}

// Moves a node `delta` along the segment's track (wrapping on a loop, clamped otherwise).
// h3s: two returns, not one reassigned node (AILaneStep 0x1772A0 84 -> 54: the game's xor + 16-bit load of the node).
static __forceinline unsigned short LaneStepNode(const CRoadSeg *seg, unsigned short node, short delta)
{
    if (!delta)
        return node;
    return LaneWrapNode(seg, node + delta);
}

// The tail of the lane step: the angle (degrees) between the directions at the two nodes.
#define LANE_STEP_ANGLE(self, seg)     do {         (seg)->Point((self)->m_214, &p0);         (seg)->Point((self)->m_node218, &p1);         p0.Normalise();         p1.Normalise();         *(float *)((char *)(self) + 0x2A0) = AIAcosf(p0.Dot(p1)) * 57.29578f;     } while (0)

// FUNCTION: 0x001772a0 (h5a MATCH, 13 -> 0: `*i = 0` in the second loop's first arm and once after the nested st == 1
// test (13 -> 1: the arms' stores are merged but each pointer load has taken a scratch register); a local copy of `seg`
// for the two LaneStepNode calls (1 -> 0: `lea eax,[edx+esi]`). h3s 105 -> 13: no CONV_STACK(out) in CRoadSeg::Point 0x174740, so p0 / p1 do not escape
// (84, slots as in the game); LaneStepNode with two returns (54); LaneWrapNode reads seg->m_track at each use (21); one
// named `short step` for both calls (13). Left: `lea eax,[edx+esi]` operand order in the first wrap, and one scratch
// register of rotation from the second loop's `*g = 2` arm on. No help: count + x / delta + node, a count or sum local,
// `*i = 0` also in that loop's first arm (20) or in every arm (63), p1 before p0. History: h1a 105 unchanged: *a / *c through an exposed unsigned short local (h1c rule 9) 128-150, the step written in place 157-166; w22b 122 -> 105: ONE `CVec4 p0, p1` pair at function scope for both arms' angle tail
// (the macro's block-scoped pair gave each arm other slots, so the compiler could not cross-jump the second Normalise;
// declaration order p1,p0 same 105); left: the slot order (ours p0 > p1 > sqrt scratch, game scratch > p0 > p1: the
// game's scratch float sits highest, the same as the block-scoped pair gave in arm 1), the 16-bit loads below;
// esc543 135 -> 122: the node read as a `short` (LaneStepNode's param; same as
// `short na = *a;`) gives the game's 16-bit `mov dx,[ebx]` and no movzx at the join (ushort: 139, int result: 135);
// left: the xor before each 16-bit load, `test cx,cx` placement, the angle tail's cross-jump. esc413 177 -> 135: each node is stored ONCE after its `if (back)` (game: the
// false arm jumps straight to `mov [ebx],dx`, 177 -> 146); `unsigned short total` gives the per-arm
// `xor ecx,ecx; mov cx,ax` (139); na/nc as int zero-extended loads (135; the game still re-extends with movzx at the
// add and loads with xor+mov16, ours movzx + an extra movzx at the join); tried esc413: base local + add after the
// join (156), ternary stores (139, same as if), LaneWrapNode returning int (140). Left: the xor+mov16 loads of *a/*c,
// regalloc, and the second Normalise is not cross-jumped into the shared tail (ours jumps 0x2A later).
// Earlier: (esc247 252 -> 177: second loop's dist reads m_c (+4) not m_node, total = extra + base in each arm; left: the game zero-extends extra with `xor ecx,ecx; mov cx,ax` per arm and loads *a (`xor edx,edx; mov dx,[ebx]`) before the `if (back)` test, ours movzx and sinks the load; tried (esc247): int/unsigned extra with the add after the join (185), per-arm ushort extra local (177). Earlier: loops, Clamp/idiv wrap and the Point/Normalise/Dot tail match; the corner-distance block differs: original keeps (ushort)ftol in ECX via `xor ecx,ecx; mov cx,ax` in each arm with the base in EAX, a=EBX, seg=EDI, self=ESI and *a/*c loaded into DX/AX before the test, ours has self in EDI, total in ESI/EDI and extends after the join; tried: ushort extra, base+extra order, loading *a/*c into locals first, split mulss; permuter candidate)
// Looks the segment up in the lane table, from the planner's node onward: the first entry ahead
// gives the lane state; the nodes are then moved by the corner distance (more when drifting).
bool __stdcall AILaneStep(CAIPlanner *self, CRoadSeg *seg, unsigned short node, short *a, short *b, short *c,
                          float *d, float *e, float *f, int *g, int *h, char *i, char *j)
{
    CONV_STACK(self); CONV_STACK(seg); CONV_STACK(node); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(g); CONV_STACK(h); CONV_STACK(i); CONV_STACK(j);
    CVec4 p0, p1;                       // the angle tail's two directions (one pair for both arms: the compiler then
                                        // cross-jumps the shared Normalise code, 122 -> 105 (w22b); the slots
                                        // come out p0 > p1 > temp, the game has temp > p0 > p1)
    int best = 10000;
    for (int k = 0; k < g_pickupState[6]; k++) {
        int ent = LANE_TABLE[k].m_seg;
        int id = *(int *)seg;
        if (id == ent) {
            int dist = LANE_TABLE[k].m_node - node;
            if (dist < 0)
                dist = seg->m_track->m_loops ? dist + seg->m_track->m_count : 10000;
            if (dist < best && dist > 0) {
                best = dist;
                *a = LANE_TABLE[k].m_a;
                *b = LANE_TABLE[k].m_node;
                *c = LANE_TABLE[k].m_c;
                *d = (float)LANE_TABLE[k].m_d;
                *j = (LANE_TABLE[k].m_flags & 4) == 4;
                *e = 0.0f;
                *f = 0.0f;
                unsigned char st = LANE_TABLE[k].m_flags & 3;
                if (st == 0) {
                    *g = 0;
                    *h = 1;
                    *i = 0;
                } else if (st == 1) {
                    *g = 2;
                    *h = 0;
                } else {
                    *g = 4;
                    *h = 0;
                }
            }
        } else if (id < ent) {
            break;
        }
    }
    if (best < 10000) {
        float v = self->m_driver->m_car->m_speed * 2.2369363f;
        v = v * 0.00666666683f;             // 1/150 (0x3BDA740E at 0x3B1B60; esc208: was 0.00666667f)
        float t = MinF(v, 1.0f);
        unsigned short total;
        unsigned short extra;
        if (*(float *)((char *)self + 0x1EC) > *d) {
            *i = 1;
            extra = (unsigned short)(g_aiTuning.m_cornerExtraSegmentsDrifting * t);
            total = extra + g_aiTuning.m_cornerStartSegmentsDrifting;
        } else {
            *i = 0;
            extra = (unsigned short)(g_aiTuning.m_cornerExtraSegments * t);
            total = extra + g_aiTuning.m_cornerStartSegments;
        }
        short step = (short)total;
        const CRoadSeg *road = seg;         // a local, not the parameter: operand order of the wrap's sum (h5a: 1 -> 0)
        *a = LaneStepNode(road, *a, (short)-step);
        *c = LaneStepNode(road, *c, step);
        LANE_STEP_ANGLE(self, seg);
        return true;
    }
    for (int k = 0; k < g_pickupState[6]; k++) {
        int id = *(int *)seg;
        if (id == LANE_TABLE[k].m_seg) {
            int dist = LANE_TABLE[k].m_c - node;     // esc247: +4 (`movzx eax,[esi-4]` at 0x1776B0), not m_node
            if (dist < 0) {
                if (!seg->m_track->m_loops)
                    continue;
                dist += seg->m_track->m_count;
            }
            if (dist >= 10000 || dist <= 0)
                continue;
            *a = LANE_TABLE[k].m_a;
            *b = LANE_TABLE[k].m_node;
            *c = LANE_TABLE[k].m_c;
            *d = (float)LANE_TABLE[k].m_d;
            *j = (LANE_TABLE[k].m_flags & 4) == 4;
            *e = 0.0f;
            *f = 0.0f;
            unsigned char st = LANE_TABLE[k].m_flags & 3;
            if (st == 0) {
                *g = 0;
                *h = 1;
                *i = 0;                     // written in both arms of the outer test (h5a: 13 -> 1)
            } else {
                if (st == 1) {
                    *g = 2;
                    *h = 0;
                } else {
                    *g = 4;
                    *h = 0;
                }
                *i = 0;
            }
            LANE_STEP_ANGLE(self, seg);
            return true;
        } else if (id < LANE_TABLE[k].m_seg) {
            break;
        }
    }
    return false;
}

// 0x178B80 (defined below). f37d: a free function declared (at, v, node, unk, out): the three register
// parameters arrive node=EAX, v=ECX, at=EDX (the last-declared takes EAX here) and the caller sets them up
// right to left as the game does.
void __stdcall AILaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int unk, CVec4 *out);

// f37d: the call to 0x178B80 goes through an inline with no vector of its own. A direct call from a function
// whose own frame is aligned leaves the callee two scratch-register parameters (R11); the edge that counts is the
// pre-inlining caller, so the wrapper keeps all three.
static __forceinline void LaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int unk, CVec4 *out)
{
    AILaneAfter(at, v, node, unk, out);
}

// The point `t` (a fraction of the flat link length) along link `node`; a degenerate link gives its end point.
// The same sum as CAILaneView::PointAlong (0x1781C0) plus the degenerate arm. Defined under inline_depth(0): the
// game calls CVec4::Normalise (0x11640) and SegLength out of line here, and the depth travels with the body
// into AILaneLerp (esc548: the same body at the normal depth scored 35).
#pragma inline_depth(0)
static __forceinline void LanePointAt(CAILaneView *v, unsigned short node, CVec4 *out, float t)
{
    const CAILaneLink *l = v->m_links->m_links + node;
    if (l->m_a != l->m_b) {
        CVec4 a;
        a.v = ((const CVec4 *)g_pickupState[4])[l->m_a].v;
        CVec4 d;
        d.v = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[l->m_b].v, a.v);
        d.Normalise();
        float s = v->SegLength(node) * t;
        CVec4 m;
        m.v = _mm_mul_ps(d.v, _mm_load1_ps(&s));
        out->v = _mm_add_ps(m.v, a.v);
    } else {
        unsigned short ia = l->m_a;
        out->v = ((const CVec4 *)g_pickupState[4])[ia].v;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00178ad0 (f37d MATCH, 11 -> 0: the body is two inlines, LanePointAt and the LaneAfter wrapper, with ONE After call after the if/else, and 0x178B80 is the free AILaneAfter declared (at, v, node, unk, out). Root cause: R11 at this function's own aligned frame, lifted by the wrapper (the esc44 lever; esc574's "R11 counterexample" moved the vectors, not the call), then the register roles by declaration order. History: w21b: twin 0x1781C0 (PointAlong) shares only the then-arm (no else arm, no After call, `this` is a member), nothing to port; the remaining 11 is the After call set-up (game node=EAX this=ECX at=EDX, ours this pushed) = After's convention, see below; esc210 59 -> 11: declaration (unk, v, node, out, t) (register params after v, so node/out get EDI/ESI and v stays a stack arg; t last keeps the caller's lanes-first set-up), no CONV_STACKs, g_pickupState[4] re-read per use, 0x178B80 a CAILaneView member; left: the else-arm table load registers and the After call set-up, because our After 0x178B80 still takes this on the stack/node=ECX/at=EAX (game this=ECX, node=EAX, at=EDX); earlier tries: param order x2, CONV_STACK on the stack args, out stored/call in each arm; hk3_21: table local `tbl` for both arms 59->82 worse, pointer-form else arm 11, ushort/int index copy in else 11, else-only table local 11; suspect: After 0x178B80 convention in the driver (stand-in AILaneAfter, not a member with this=ECX/node=EAX/at=EDX), so the call set-up (extra push ebx, esi/edi swap) is not this function's body; esc574: the game's AILaneLerp is itself aligned (`and esp,-16`) yet After keeps three register params, so R11 is not what limits ours: moving every vector (a, d, m and both out stores) into depth-0 forceinline helpers left identical code (After still regs[eax ecx] + this on the stack); permuter 600 s mix 11; best score 11)
// The point `t` (a fraction of the flat link length) along link `node` of a lane view, written to
// *out; then handed on to 0x178B80.
void __stdcall AILaneLerp(int unk, CAILaneView *v, unsigned short node, CVec4 *out, float t)
{
    LanePointAt(v, node, out, t);
    LaneAfter(out, v, node, unk, out);
}

// esc548: the game calls CVec4::Normalise (0x11640) and SegLength out of line in Distance; only these forwarding
// wrappers sit under inline_depth(0), so CVec4::Dot expands in the function body.
#pragma inline_depth(0)
static __forceinline void DistNormalise(CVec4 &d) { d.Normalise(); }
static __forceinline float DistSegLength(CAILaneView *v, unsigned short node) { return v->SegLength(node); }
#pragma inline_depth()

// FUNCTION: 0x00175930
// esc657: MATCH with one result variable for both arms (`r = dot - f; r = r / (len - f * 2); else r = 0.5f;
// return r;`): the value that crosses the if/else join is allocated before the parameter f, so it takes XMM3 and
// f XMM4 (two `return` expressions gave f XMM3). History (esc565: re-measured 7, xmmclobber agrees for both callees, 600 s permuter 7; esc210 15 -> 7: g_pickupState[4] re-read per use (no pts local) gives the game's a=AX and late base load; left: f lives in XMM4/dot-f in XMM3, ours swapped (pure tie); tried (esc210): 2.0f*f, f+f, f-f, num/den/len/f2 locals, r /= den, f copy, -f + dot, a/b locals (22), l re-read (31); earlier: compare order, dot -= f, named rel CVec4, forceinline helpers; esc548: CVec4::Dot inlined (Normalise/SegLength wrappers, no function-wide depth 0): identical code, 7; best score 7)
// How far `pos` is along link `node`'s flat direction, between `f` from either end, as a
// fraction of the usable length (0.5 for a degenerate link). this=EDI is a lane view.
// esc519: `extern inline` (esc514/esc516): 0x178E10 spills XMM values across both its calls (a COMDAT).
extern inline __declspec(noinline) float CRoadSeg::Distance(unsigned short node, CVec4 *pos, float f)
{
    CAILaneView *v = (CAILaneView *)this;
    const CAILaneLink *l = v->m_links->m_links + node;
    float r;                            // esc657: one result variable, built in two steps (r = dot - f; r = r / ..)
    if (l->m_b != l->m_a) {
        CVec4 p0;
        p0.v = ((const CVec4 *)g_pickupState[4])[l->m_a].v;
        CVec4 d;
        d.v = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[l->m_b].v, p0.v);
        DistNormalise(d);
        CVec4 rel;
        rel.v = _mm_sub_ps(pos->v, p0.v);
        float dot = rel.Dot(d);
        r = dot - f;
        r = r / (DistSegLength(v, node) - f * 2.0f);
    } else
        r = 0.5f;
    return r;
}

// FUNCTION: 0x00175860 (w61c: MinF is the maths.h inline; only Normalise goes through the DistNormalise depth-0 wrapper, still 0)
// Fraction (capped at 1) of the way along link `node`'s span that `pos` projects to. this=EDI.
float CRoadSeg::DistanceTo(unsigned short node, CVec4 *pos)
{
    // esc210: every distance read goes through m_track again (no dist/cur local): the game's
    // then-arm load/sub plus dead `lea ecx,[edx+esi*8]` and the else-arm's own load.
    float len;
    if (node > 0)
        len = ((const CRoadDist *)m_track->m_04)[node].m_d - ((const CRoadDist *)m_track->m_04)[node - 1].m_d;
    else
        len = ((const CRoadDist *)m_track->m_04)[node].m_d;
    CVec4 dir;
    Point(node, &dir);
    DistNormalise(dir);                 // 0x175860 calls CVec4::Normalise (0x11640) and Point out of line
    const CAILaneLink *l = ((const CAILaneLinks *)m_track)->m_links + node;
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, ((const CVec4 *)g_pickupState[4])[l->m_a].v), dir.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float dot;
    _mm_store_ss(&dot, sum3);
    float one = 1.0f;
    float t = dot / len;
    return MinF(t, one);
}

#pragma inline_depth(0)             // FollowLink / GetSplineIndices below: the game calls the helpers out of line

// FUNCTION: 0x001750c0 ?FollowLink@CRoadSeg@@QAEPAU1@PAGH@Z
// Follows `link` from *node, hopping segment to segment while the node reached is blocked
// (kind 5); returns the segment where it settled (0 if the link runs out) and updates *node.
// esc24: same building blocks as StepLink 0x175020 (re-read m_track chain, count before cursor,
// one shared `return 0`).
CRoadSeg *CRoadSeg::FollowLink(unsigned short *node, int link)
{
    CRoadSeg *seg = 0;
    unsigned short next;
    unsigned char id = m_track->m_nodes[*node].m_seg[link];
    if (id != 0xFF) {
        next = m_track->m_nodes[*node].m_next[link];
        seg = &g_roadSegs[id];
    }
    while (seg) {
        CRoadTrack *t = seg->m_track;           // ClearAhead(next, 1) expanded here
        unsigned short left = 1;
        unsigned short k = next;
        bool ok = true;
        while (left != 0) {
            left--;
            if ((t->m_nodes[k].m_flags & 7) == 5) { ok = false; break; }
            k++;
            if (k >= t->m_count) {
                if (!t->m_loops)
                    break;
                k = 0;
            }
        }
        if (ok) {
            *node = next;
            return seg;
        }
        id = seg->m_track->m_nodes[next].m_seg[link];
        if (id == 0xFF)
            break;
        next = seg->m_track->m_nodes[next].m_next[link];
        seg = &g_roadSegs[id];
    }
    return 0;
}

// FUNCTION: 0x00178d20 ?GetSplineIndices@CRoadTrack@@QAE_NGPAH@Z
// The six spline control indices around `node` (node-1, node, node+1 .. node+4), wrapped on a
// looped track or with the index clamped to the track otherwise; false when the track has fewer
// than six nodes. esc24: the looped arm uses the parameter itself; an `int p = node` copy moved
// node to EDI and this to EDX (original this=EAX, node=DX).
bool CRoadTrack::GetSplineIndices(unsigned short node, int *out)
{
    int count = m_count;
    if (count < 6)
        return false;
    if (m_loops) {
        out[0] = node - 1;
        out[2] = node + 1;
        out[3] = node + 2;
        out[4] = node + 3;
        out[5] = node + 4;
        out[1] = node;
        if (node == count - 4) {
            out[5] = 0;
        } else if (node == count - 3) {
            out[4] = 0;
            out[5] = 1;
        } else if (node == count - 2) {
            out[3] = 0;
            out[4] = 1;
            out[5] = 2;
        } else if (node == count - 1) {
            out[2] = 0;
            out[3] = 1;
            out[4] = 2;
            out[5] = 3;
        } else if (node == 0) {
            out[0] = count - 1;
        }
    } else {
        int p = (unsigned short)Clamp(node, 1, count - 5);
        out[0] = p - 1;
        out[2] = p + 1;
        out[1] = p;
        out[3] = p + 2;
        out[4] = p + 3;
        out[5] = p + 4;
    }
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x00174960
// esc190: the 4-byte bigger frame was the alignment pad (driver calls it from an ALIGN_PROVIDER helper, as the
// game's realign16 callers do); the shared `return false` block sits after KeyFind because the zero-ctx test is
// an early return; Score's XMM0 return needs core/maths.h Sqrt there (sqrtf left it on x87).
// Keeps a car's key (handle *hp, index *idxp) up to date for the position ctx (its first three
// floats): finds a key when there is none yet, re-looks it up, and optionally scores it into *out.
// False when ctx is the zero vector or the key table is empty.
bool KeyAcquire(CKeyHandle **hp, unsigned char *flag, float *out, bool alt, unsigned short *idxp, CKeyCtx *ctx)
{
    CONV_STACK(hp);
    unsigned short idx = *idxp;
    CKeyHandle *h = *hp;
    const float *c = (const float *)ctx;
    if ((c[0] == 0.0f && c[1] == 0.0f && c[2] == 0.0f) || g_pickupState[5] <= 0)
        return false;
    if (h == 0 || idx == -1) {
        KeyFind(&h, &idx, flag, ctx);
        if (h == 0)
            return false;
        *hp = h;
        *idxp = idx;
        *flag = 0;
    }
    unsigned short found = idx;
    h = KeyLookup(idx, (unsigned)h, &found, ctx);
    *hp = h;
    *idxp = found;
    *flag = 0;
    if (out != 0) {
        if (alt)
            *out = h->ScoreAlt(found, ctx);
        else
            *out = h->Score(found, ctx);
    }
    return true;
}

// FUNCTION: 0x00174050 (matched; esc293: a CRoadSeg member, unpinned, so LTCG homes node=ECX, this=EDX; `flags` declared first puts it in EAX and ctx in EBX; the four CVec4 temporaries are declared up front, the negation applies to the Cross result in one expression)
// Classifies the key node `node` of `seg` against the position `ctx` (a CVec4): returns a mask: 4 = continue
// forwards along the node list, 8 = backwards, 1 / 2 = leave the segment through link 0 / 1. Each bit is the
// side of a lane edge (the edge's flat right vector against the offset from its start point) the position is on.
unsigned CRoadSeg::KeyNodeFlags(unsigned short node, CKeyCtx *ctx)
{
    // The point table holds one index pair per node: this node's (left0, right0) and the next node's (left1, right1).
    unsigned flags = 0;
    const unsigned short *indices = (const unsigned short *)m_track->m_points + 2 * node;
    CVec4 backEdge;
    CVec4 rightEdgeNormal;
    CVec4 leftEdgeNormal;
    CVec4 offset;
    unsigned short left0 = indices[0], left1 = indices[2], right0 = indices[1], right1 = indices[3];
#define POS (*(const CVec4 *)ctx)
#define PT(i) (((const CVec4 *)g_pickupState[4])[i])
    if (left1 != right1) {
        leftEdgeNormal = -Vec4Cross(Vec4Sub(PT(right1), PT(left1)), g_vecUp);
        offset = Vec4Sub(POS, PT(left1));
        if (offset.Dot(leftEdgeNormal) > 0.0f) {
            flags = 4;
        }
    }
    {
        leftEdgeNormal = -Vec4Cross(Vec4Sub(PT(left1), PT(left0)), g_vecUp);
        if (Vec4Sub(POS, PT(left0)).Dot(leftEdgeNormal) > 0.0f) {
            flags = 1 | flags;
        }
    }
    {
        rightEdgeNormal = Vec4Cross(Vec4Sub(PT(right1), PT(right0)), g_vecUp);
        offset = Vec4Sub(POS, PT(right0));
        if (offset.Dot(rightEdgeNormal) > 0.0f) {
            flags |= 2;
        }
    }
    if (right0 != left0) {
        backEdge = Vec4Sub(PT(right0), PT(left0));
        if (Vec4Sub(POS, PT(left0)).Dot(Vec4Cross(backEdge, g_vecUp)) > 0.0f) {
            flags |= 8;
        }
    }
    return flags;
}
#undef PT
#undef POS

// FUNCTION: 0x00175570 ?KeyLookup@@YIPAUCKeyHandle@@GIPAGPAUCKeyCtx@@@Z
// esc585 19 -> MATCH: node read from *idx first and cur copied from it (the game's xor ebp,ebp; mov bp,[idx]; mov
// edi,ebp), which alone left `from` and cur in swapped EBX/EDI (22, a pure two-variable swap); the swap went with
// the per-arm `next` locals: the 1/2 arms assign cur directly (`cur = nd->m_next[0]; .. node = cur;`), so cur has
// no copy partner and takes EDI. History (esc301: 22 -> 19 with cur read from *idx first and node copied from it (from now EBX as in the game); left: the *idx load lands in EDI and ESI/EDI are pushed before it (game: xor ebp,ebp; mov bp,[eax], then push esi/edi, EDI the copy stored to cur); tried: from declared first/after count/last (27), from unsigned (22), node int (59), `node = cur = *idx` (19), `cur = node = *idx` (22), *idx read twice (39), seg declared after (45); esc293: 24 -> 22 with KeyNodeFlags a CRoadSeg member; esc259: 119 -> 24 with ddc's body (for loop re-calling KeyNodeFlags in the increment, cur an unsigned short, arms index the nodes by cur, from set before node); left only from EBX vs node EDI swapped (tried: declaration orders 24-29, unsigned from 24, seg declared last 56); earlier: ops, branches and arm order match; register homes differ: the game keeps node in EBP (xor ebp,ebp; mov bp,[idx]) and reloads ctx from its stack slot for every KeyNodeFlags call, with EDI a free temp for the next node, ours keeps ctx in EBP and the node in EDI and splits the loop-entry loads; tried: next-node ushort locals per arm, CONV_STACK(idx/ctx), volatile ctx (count then moves to EBP); permuter candidate)
// Walks the road from `seg` (passed as `id`) and node *idx towards the node that `ctx` is nearest (at most 0x80
// steps, never reversing the direction it came from), writes that node to *idx and returns its segment.
CKeyHandle * __fastcall KeyLookup(unsigned short idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    CRoadSeg *seg = (CRoadSeg *) id;
    unsigned short node = *idx;
    unsigned short cur = node;
    int from = 16;
    int count = 0;
    unsigned flags;
    for (flags = seg->KeyNodeFlags(node, ctx); flags; flags = seg->KeyNodeFlags(node, ctx)) {
        if (0x80 == ++count) {
            break;
        }
        if (flags & 4) {
            if (from == 8) {
                break;
            }
            CRoadSeg *s = seg->AdvanceNode(&cur, 1);
            if (!s) {
                break;
            }
            from = 4;
            node = cur;
            seg = s;
        } else if (flags & 8) {
            if (from == 4) {
                break;
            }
            CRoadSeg *s = seg->AdvanceNode(&cur, -1);
            if (!s) {
                break;
            }
            from = 8;
            node = cur;
            seg = s;
        } else if (flags & 1) {
            if (from == 2) {
                break;
            }
            CRoadNode *nd = &seg->m_track->m_nodes[cur];
            if (nd->m_seg[0] == 0xFF) {
                break;
            }
            cur = nd->m_next[0];
            CRoadSeg *s = &g_roadSegs[nd->m_seg[0]];
            if (!s) {
                break;
            }
            from = 1;
            node = cur;
            seg = s;
        } else if (flags & 2) {
            if (from == 1) {
                break;
            }
            CRoadNode *nd = &seg->m_track->m_nodes[cur];
            if (nd->m_seg[1] == 0xFF) {
                break;
            }
            cur = nd->m_next[1];
            CRoadSeg *s = &g_roadSegs[nd->m_seg[1]];
            if (!s) {
                break;
            }
            from = 2;
            node = cur;
            seg = s;
        }
    }
    *idx = node;
    return (CKeyHandle *) seg;
}

// FUNCTION: 0x00175a10
// Starts the planner: resets the path follower and the behaviour timer, clears every lane/steering
// slot and sets the "no node yet" markers. Always returns true.
bool CAIPlanner::Start175A10()
{
    CAIPathReset((CAIPathState *)&m_path, (int)m_driver);
    ((CAIBehaviour *)&m_170)->Start((CAIOwner *)m_driver);
    char *b = (char *)this;
    m_200.v = _mm_setzero_ps();
    m_1d0 = 0.0f;
    ((CVec4 *)(b + 0x280))->v = _mm_setzero_ps();
    b[0x212] = 0;
    b[0x213] = 0;
    *(int *)(b + 0x1D4) = 0;
    m_296 = true;
    *(float *)(b + 0x1DC) = 0.0f;
    *(float *)(b + 0x1E0) = 0.0f;
    *(unsigned short *)&m_node = 0xFFFF;
    *(unsigned char *)(b + 0x290) = 0xFF;
    ResetLanes();
    b[0x1F1] = 0;
    b[0x294] = 0;
    b[0x295] = 0;
    m_2a4 = 0;
    m_2a6 = 0;
    m_1f3 = 0;
    *(float *)(b + 0x298) = 0.0f;
    *(float *)(b + 0x29C) = 0.0f;
    *(float *)(b + 0x2A0) = 0.0f;
    *(float *)(b + 0x1E4) = 0.0f;
    *(float *)(b + 0x1E8) = 0.0f;
    *(float *)(b + 0x1EC) = 0.0f;
    b[0x1F0] = 1;
    b[0x1F2] = 1;
    b[0x291] = 1;
    b[0x292] = 1;
    b[0x293] = 1;
    m_250.v = _mm_setzero_ps();
    return true;
}

static __forceinline bool AIOwnerCarFlag(CAIOwner *o)
{
    return o->m_car && o->m_car->m_1550;
}

// What 0x172E80 reads of the driver's racer: the car's mode word (+0x1524) behind the car pointer (+0x2440).
struct CAISpeedCarView { char pad00[0x1524]; int m_mode; };
struct CAISpeedRacerView { char pad00[0x2440]; CAISpeedCarView *m_car; };
// The driver fields 0x172E80 reads: +0x213 flag, +0x7A0 racer, +0x9C0 steering angle, +0xA08 speed cap.
struct CAISpeedDriverView
{
    char    pad000[0x213];
    bool    m_213;
    char    pad214[0x7A0 - 0x214];
    CAISpeedRacerView *m_racer;
    char    pad7A4[0x9C0 - 0x7A4];
    float   m_9c0;
    char    pad9C4[0xA08 - 0x9C4];
    float   m_a08;
};

// The pickup-state record the target-speed functions read through g_pickupState[0] (0x73A164): +0x10 count,
// 16-byte entries from +0x24 whose first float is the road speed (0 = none).
struct CAITargetSpeedEntry { float m_speed; float m_pad[3]; };
struct CAISpeedLapRacer { char pad00[0x10E4]; int m_lap; };
// The driver fields 0x172BC0 / 0x172D20 read.
struct CAITargetSpeedDriver
{
    char    pad000[0x7A0];
    CAISpeedLapRacer *m_racer;
    char    pad7A4[0xA04 - 0x7A4];
    float   m_a04;
    char    padA08[0xA10 - 0xA08];
    signed char m_a10;
};
// g_session's vtable: slot 6 (+0x18) is read by 0x172BC0 / 0x172D20.
struct CSnapSessionSlots
{
    virtual void Slot0(); virtual void Slot1(); virtual void Slot2(); virtual void Slot3();
    virtual void Slot4(); virtual void Slot5(); virtual int Slot6();
};

// The 0x98-byte per-car record at g_pickupState[3] (+0x10/+0x50: two 16-entry blend weight tables).
struct CAIProfileRec
{
    char          pad00[0x10];
    float         m_wA[16];             // +0x10
    float         m_wB[16];             // +0x50
    unsigned char m_90, m_91, m_92, m_93, m_94;
    signed char   m_95;
    unsigned char m_96, m_97;
};
// The road speed entries from g_pickupState[0]+0x24 (16 bytes each).
struct CAIProfileEntry { float m_speed, m_a, m_b, m_c; };
// g_pickupState[0] header: +0x10 entry count, entries from +0x24.
struct CAIProfileRoad { char pad00[0x10]; unsigned m_count; char pad14[0x24 - 0x14]; CAIProfileEntry m_entries[1]; };

// FUNCTION: 0x00172870 ?GenerateProfile@CB3AIDriver@@QAEXXZ
// (esc247: matched once the driver escapes &g_session; unescaped, LTCG hoisted the g_session load above the
// m_9f4/m_a12 stores.)
// Builds the driver's speed profile: the 8 x entry-count tables at +0x7C0 / +0x8C0 (index j * 8 + i) and
// the handicap values at +0x9E0..+0x9F8 (this=EAX). Free-for-all uses fixed values, a car with a
// record blends its two weight tables over the road entries, otherwise the road speed is scaled by the
// top / minimum speed.
void CB3AIDriver::GenerateProfile()
{
#define T7(j, i) (((float *)m_7c0)[(j) * 8 + (i)])
#define T8(j, i) (((float *)m_8c0)[(j) * 8 + (i)])
#define ROAD ((CAIProfileRoad *)g_pickupState[0])
    if (*(int *)((char *)m_racer + 0x2450) == 1) {
        m_9e8 = 1.0f;
        m_9ec = 1.0f;
        m_9f0 = 1.0f;
        m_9f4 = 1.0f;
        m_9e0 = 1.0f;
        m_a12 = false;
        m_9f8 = 2;
        for (int i = 0; i < 8; i++)
            for (unsigned j = 0; j < ROAD->m_count; j++) {
                T7(j, i) = 0.0f;
                T8(j, i) = 100000.0f;
            }
        return;
    }
    if (g_pickupState[0]) {
        int slot;
        if (g_pickupState[3] != 0 && (slot = *(signed char *)((char *)m_racer + 0x19BC)) < g_pickupState[7]) {
            const CAIProfileRec *rec = (const CAIProfileRec *)g_pickupState[3] + slot;
            m_9e4 = rec->m_97 * g_k3A7ED8;
            m_9e8 = rec->m_93 * g_k3A7ED8;
            m_9ec = g_k3A7ED8 * rec->m_90;
            m_9f0 = rec->m_92 * g_k3A7ED8;
            m_9f4 = rec->m_91 * g_k3A7ED8;
            m_9e0 = m_9ec;
            m_9f8 = rec->m_95;
            m_a12 = (rec->m_96 & 1) == 1;
            int laneCount = ((CSnapSessionSlots *)g_session)->Slot6();
            if (laneCount == 0) {
                laneCount = 1;
            }
            unsigned total = ROAD->m_count * laneCount;
            for (int lane = 0; lane < laneCount; lane++) {
                for (unsigned entry = 0; entry < ROAD->m_count; entry++) {
                    unsigned weightIdx = ((ROAD->m_count * lane + entry) * 16) / total;
                    const CAIProfileEntry *e = &ROAD->m_entries[entry];
                    float weightB = rec->m_wB[weightIdx];
                    float weightA = rec->m_wA[weightIdx];
                    T7(entry, lane) = LerpF(e->m_b, e->m_a, weightB);
                    T8(entry, lane) = LerpF(e->m_b, e->m_a, weightA);
                }
            }
        } else {
            g_game.IsShowingReplay();
            m_9e8 = 0.0f;
            m_9f0 = 0.1f;
            m_9ec = 0.0f;
            m_9f4 = 1.0f;
            m_9e0 = 0.0f;
            m_9f8 = 1;
            m_a12 = false;
            for (int lane = 0; lane < 8; lane++) {
                for (unsigned entry = 0; entry < ROAD->m_count; entry++) {
                    const CAIProfileEntry *e = &ROAD->m_entries[entry];
                    T7(entry, lane) = e->m_speed / g_aiTuning.m_topSpeedMps;
                    T8(entry, lane) = e->m_speed / g_aiTuning.m_minSpeedMps;
                }
            }
        }
    }
#undef ROAD
#undef T7
#undef T8
}

// FUNCTION: 0x00172bc0 ?TargetSpeedA@CB3AIDriver@@QAEMXZ
// Speed the driver wants from the pickup-state record for its lane (this=EBX, result XMM0); falls back to
// the minimum speed when there is no road speed. Table of per-lap float offsets at +0x8C0 (8 per entry).
float CB3AIDriver::TargetSpeedA()
{
    const CAITargetSpeedDriver *d = (const CAITargetSpeedDriver *)this;
    char *rec = (char *)g_pickupState[0];
    if (rec && d->m_a10 >= 0 && *(int *)(rec + 0x10)) {
        int idx = Min(d->m_a10, *(int *)(rec + 0x10) - 1);
        const CAITargetSpeedEntry *e = (const CAITargetSpeedEntry *)((char *)g_pickupState[0] + 0x24) + idx;
        if (e->m_speed == 0.0f)
            return g_aiTuning.m_minSpeedMps;
        int lap = ((CSnapSessionSlots *)g_session)->Slot6();
        if (lap)
            lap = Clamp(d->m_racer->m_lap, 0, 7);
        float adj = ClampF(d->m_a04, -4.0f, 4.0f);
        float k = *(const float *)((const char *)this + (lap + idx * 8 + 0x230) * 4) + adj;
        if (k < g_k3A7ED8)
            k = g_k3A7ED8;
        return ClampF(e->m_speed / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_minSpeedMps;
}

// FUNCTION: 0x00172d20 ?TargetSpeedB@CB3AIDriver@@QAEMXZ
// Same as TargetSpeedA with the per-lap table at +0x7C0 and the top speed as the fallback.
float CB3AIDriver::TargetSpeedB()
{
    const CAITargetSpeedDriver *d = (const CAITargetSpeedDriver *)this;
    char *rec = (char *)g_pickupState[0];
    if (rec && d->m_a10 >= 0 && *(int *)(rec + 0x10)) {
        int idx = Min(d->m_a10, *(int *)(rec + 0x10) - 1);
        const CAITargetSpeedEntry *e = (const CAITargetSpeedEntry *)((char *)g_pickupState[0] + 0x24) + idx;
        if (e->m_speed == 0.0f)
            return g_aiTuning.m_topSpeedMps;
        int lap = ((CSnapSessionSlots *)g_session)->Slot6();
        if (lap)
            lap = Clamp(d->m_racer->m_lap, 0, 7);
        float adj = ClampF(d->m_a04, -4.0f, 4.0f);
        float k = *(const float *)((const char *)this + (lap + idx * 8 + 0x1F0) * 4) + adj;
        if (k < g_k3A7ED8)
            k = g_k3A7ED8;
        return ClampF(e->m_speed / k, g_aiTuning.m_minSpeedMps, g_aiTuning.m_topSpeedMps);
    }
    return g_aiTuning.m_topSpeedMps;
}

// FUNCTION: 0x00172e80
// Speed the driver wants given the road's speed `speed` (called from CalculateDesiredSpeed 0x1724F0): slower the
// harder it steers, never above the road speed or the cap at +0xA08. this=EAX, speed on the stack (ret 4).
float CB3AIDriver::SpeedForSteering(float speed)
{
    const CAISpeedDriverView *d = (const CAISpeedDriverView *)this;
    float k = MaxF(0.0f, 1.0f - Abs(d->m_9c0) / g_aiTuning.m_angleWantMinSpd);
    int mode = d->m_racer->m_car->m_mode;
    float want = (mode == 2 || mode == 1) ? speed : k * speed;
    float v = g_aiTuning.m_minSpeedMps + want;
    float r;
    if (d->m_213) {
        v *= g_k3A2AB4;
        r = MinF(v, speed);
    } else
        r = MinF(v, speed);
    return MinF(r, d->m_a08);
}

// FUNCTION: 0x00173690
// Chooses the speed the driver aims for (+0xA08). Fields without a name yet are read through offsets:
// car+0x1554 slot of the human the car follows, car+0x1558 state, driver+0xA31 "rubber band" flag.
void CB3AIDriver::UpdateTargetSpeed()
{
    CONV_STACK_THIS();
    char *self = (char *)this;
    float a = TargetSpeedA();
    float b = TargetSpeedB();
    CAIOwner *o = AIOwner(m_racer);
    if (AIOwnerCarFlag(o)) {
        if (self[0xA31]) {
            CRacer *target;
            if (g_raceState.numLocal == 0)
                target = 0;
            else
                target = &g_raceState.racerPool[*((signed char *)((CAIDriver *)m_racer)->m_car + 0x1554)];
            float lim = AIOwner(target)->m_car->m_speed - 4.4704f;
            *(float *)(self + 0xA08) = MaxF(lim, a);
        } else {
            *(float *)(self + 0xA08) = g_aiTuning.m_topSpeedMps;
        }
    } else {
        float r = b;
        if (*(int *)((char *)AIOwner(m_racer)->m_car + 0x1558) == 2)
            r = a;
        *(float *)(self + 0xA08) = r;
    }
}

// The two inlined copies of CRoadSeg::DistanceAtNode in RoadSpanBetween.
static __forceinline float RoadDistanceAt(CRoadTrack *tr, float t)
{
    int count = tr->m_count;
    const CRoadDist *d = (const CRoadDist *)tr->m_04;
    unsigned short k = (unsigned short)(unsigned)t;
    if (k > count)
        k = (unsigned short)count;
    int i = k;
    int im1 = i - 1;
    float lo = (im1 >= 0) ? d[im1].m_d : 0.0f;
    float r = lo;
    if (i < count)
        r = lo + (d[i].m_d - lo) * (t - (float)i);
    return r;
}

// FUNCTION: 0x00174be0
// (formerly not matching: second inlined DistanceAtNode had lo in XMM1 and an extra jmp; esc89: lo and the result
// are one variable (`db = lo-or-0; if (i < n) db = db + (d[i] - db) * t;`): the game computes into a fresh XMM and
// copies back with movaps, and the else arm disappears)
// Track distance travelled from node b to node a (fractional nodes); a looped track adds a full lap
// when b is past a.
float __stdcall RoadSpanBetween(CRoadSeg *seg, float a, float b)
{
    CONV_STACK(seg);
    // MATCH_VOLATILE (3 reads of seg->m_track below): the game reloads it each time; plain loses MATCH 0x174BE0
    CRoadTrack *t1 = *(CRoadTrack *MATCH_VOLATILE *)&seg->m_track;
    float count = (float)t1->m_count;
    float da;
    {
        int n = t1->m_count;
        const CRoadDist *d = (const CRoadDist *)t1->m_04;
        unsigned short k = (unsigned short)(unsigned)a;
        if (k > n)
            k = (unsigned short)n;
        int i = k;
        int im1 = i - 1;
        if (im1 >= 0)
            da = d[im1].m_d;
        else
            da = 0.0f;
        float lo = da;
        if (i < n)
            da = lo + (d[i].m_d - lo) * (a - (float)i);
    }
    float db;
    {
        CRoadTrack *t2 = *(CRoadTrack *MATCH_VOLATILE *)&seg->m_track;
        int n = t2->m_count;
        const CRoadDist *d = (const CRoadDist *)t2->m_04;
        unsigned short k = (unsigned short)(unsigned)b;
        if (k > n)
            k = (unsigned short)n;
        int i = k;
        int im1 = i - 1;
        db = (im1 >= 0) ? d[im1].m_d : 0.0f;
        if (i < n)
            db = db + (d[i].m_d - db) * (b - (float)i);
    }
    float r = da - db;
    if ((*(CRoadTrack *MATCH_VOLATILE *)&seg->m_track)->m_loops && b > a)
        r += seg->DistanceAtNode(count);
    return r;
}

// FUNCTION: 0x00176150 ?UpdateBrakeDistance@CAIPlanner@@QAEXXZ
// esc194: the inline_depth(0) region ends above this function (MinF expands); esc210: f re-reads the
// speed field in each arm (a copy local stored once before the branch scored 18).
// Sets the distance the planner brakes for (+0x1D0) from the speed at +0x298 (scaled 1.02 when the flag at
// +0x213 is set), plus the tuning factor times how far the car is across the node's span when no lane
// change is pending; otherwise the driver's own value (+0x2408). Never more than the driver's value. this=EDI.
void CAIPlanner::UpdateBrakeDistance()
{
    char *self = (char *)this;
    if (m_1fc == 0 && *(float *)(self + 0x298) > 0.0f) {
        // esc210: each arm re-reads +0x298 (the game stores f in each arm)
        float f;
        if (*(bool *)(self + 0x213))
            f = *(float *)(self + 0x298) * 1.02f;
        else
            f = *(float *)(self + 0x298);
        if (m_1f8 == 0) {
            CRoadSeg *seg = *(CRoadSeg **)(self + 0x1D4);
            float span = seg->Span((unsigned short)m_214, (unsigned short)m_node);
            char *car = *(char **)((char *)m_driver + 0x2440);
            CVec4 pos = *(CVec4 *)(*(char **)(car + 0x204) + 0x30);
            float d = span - seg->LateralOffset(&pos, (unsigned short)m_node);
            m_1d0 = g_aiTuning.m_distToBrakeSpeedFactor * d + f;
        } else
            m_1d0 = f;
    } else
        m_1d0 = *(float *)((char *)m_driver + 0x2408);
    m_1d0 = MinF(m_1d0, *(float *)((char *)m_driver + 0x2408));
}

#pragma inline_depth(0)             // the game tail-jumps to CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001769e0
// The copies go through _mm_store_ps on a float pointer: `m_200.v = ...` let the word load of the node hoist above the movaps store.
// Latches the lane chosen by the lane picker (m_1f8 = which of the three candidates; m_1fc = 0: take the
// stored candidate position, otherwise aim at the point ahead on that candidate's node).
void CAIPlanner::ApplyLaneChoice()
{
    if (m_1fc == 0) {
        switch (m_1f8) {
        case 2:
            _mm_store_ps(&m_200.x, m_240.v);
            m_node210 = m_node218;
            if (m_260[2] != -1) {
                g_roadSegs[(unsigned char)m_260[2]].Point(m_264[2], &m_250);
                m_250.Normalise();
            } else {
                m_250.v = _mm_setzero_ps();
            }
            break;
        case 1:
            _mm_store_ps(&m_200.x, m_230.v);
            m_node210 = m_216;
            break;
        case 0:
            _mm_store_ps(&m_200.x, m_220.v);
            m_node210 = m_214;
            break;
        }
    } else {
        switch (m_1f8) {
        case 2: {
            unsigned short n = m_node218;
            m_node210 = n;
            SetAheadPoint(n, &m_200);
            break;
        }
        case 1: {
            unsigned short n = m_216;
            m_node210 = n;
            SetAheadPoint(n, &m_200);
            break;
        }
        case 0: {
            unsigned short n = m_214;
            m_node210 = n;
            SetAheadPoint(n, &m_200);
            break;
        }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00174af0 (w61c: MinF is the maths.h inline; only Normalise goes through the DistNormalise depth-0 wrapper, still 0)
// How far along link `node` the position `pos` is, measured on the link's flat right vector from the link's
// start point, capped to the link's own length. Caller 0x176204 (0x176150).
float CRoadSeg::LateralOffset(CVec4 *pos, unsigned short node)
{
    // esc210: the span length re-reads m_track->m_04 at every use (no dist/dp local), as DistanceTo
    // 0x175860: the game's then-arm dead `lea ecx,[edx+eax*8]` and separate else-arm load.
    float len;
    if (node > 0)
        len = ((const CRoadDist *)m_track->m_04)[node].m_d - ((const CRoadDist *)m_track->m_04)[node - 1].m_d;
    else
        len = ((const CRoadDist *)m_track->m_04)[node].m_d;
    CVec4 diff;
    diff.v = _mm_sub_ps(pos->v, ((const CVec4 *)g_pickupState[4])[((const SRoadPtPair *)m_track->m_points)[node].m_a].v);
    CVec4 right;
    if (!AILaneRight2((CAILaneView *)this, node, &right))
        Point(node, &right);
    DistNormalise(right);               // the game calls CVec4::Normalise (0x11640) out of line here
    __m128 sq = _mm_mul_ps(diff.v, right.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float d;
    _mm_store_ss(&d, sum3);
    return MinF(d, len);
}

// FUNCTION: 0x001718a0 ?Prepare@CB3AIDriver@@QAE_NXZ
// Resets the driver's steering state (this = the planner block at driver+0x1A00), then builds
// the profile and difficulty index. Returns false if the planner has no steering to start.
bool CB3AIDriver::Prepare()
{
    m_a17 = false;
    m_a12 = false;
    m_a18 = false;
    m_a19 = false;
    m_9c4 = 0.0f;
    m_9c8 = 1.0f;
    m_7b0.v = _mm_setzero_ps();
    m_9c0 = 0.0f;
    m_9cc = 0.0f;
    m_9d0 = 0.0f;
    m_9d4 = 0.0f;
    m_a13 = false;
    m_a14 = false;
    m_a15 = false;
    m_a16 = false;
    m_9e0 = 0.0f;
    m_9e4 = 0.0f;
    m_9e8 = 0.0f;
    m_9ec = 0.0f;
    m_9f0 = 0.0f;
    m_9f4 = 0.0f;
    m_difficulty = 0;
    m_9f8 = 0;
    m_a08 = 0.0f;
    m_a10 = 0xFF;
    m_a04 = 0.0f;
    m_9fc = -1.0f;
    m_a00 = -1.0f;
    m_a31 = false;
    memset(m_7c0, 0, sizeof(m_7c0));
    memset(m_8c0, 0, sizeof(m_8c0));
    m_a1c = 0;
    m_a20 = 0.0f;
    m_a24 = 0.0f;
    m_a28 = 0.0f;
    m_a2c = -1.0f;
    m_a30 = false;
    m_9d8 = 0.0f;
    m_9dc = 0.0f;
    m_a0c = -1.0f;
    if (!((CAIPlanner *)this)->InitSteering())
        return false;
    GenerateProfile();
    m_difficulty = (unsigned char)CalcDifficultyIndex();
    return true;
}

// FUNCTION: 0x00174cf0
// Finds the road segment and key-quad nearest to the position ctx (its first three floats must not be all
// zero): the quad's four road points are averaged and compared by squared distance. *out gets the segment,
// *idx the quad's index in its track, *flag 0; *out is null / *idx 0xFFFF when nothing is found.
void KeyFind(CKeyHandle **out, unsigned short *idx, unsigned char *flag, CKeyCtx *ctx)
{
    *out = 0;
    *idx = 0xFFFF;
    const float *c = (const float *)ctx;
    if (g_pickupState[5] != 0 && (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_pickupState[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CKeySegPoints *e = (const CKeySegPoints *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_pickupState[4];
                float quarter = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 d;
                d.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&quarter)), ((const CVec4 *)ctx)->v);
                float d2 = d.Dot(d);
                if (d2 < best) {
                    best = d2;
                    *out = (CKeyHandle *)seg;
                    *idx = (unsigned short)i;
                    *flag = 0;
                }
            }
        }
    }
}

// RoadAdvanceNode's body (0x174F70), expanded in line by KeyLookupSeg's forward step.
static __forceinline CRoadSeg *RoadAdvanceNodeInl(signed char delta, unsigned short *node, CRoadSeg *seg)
{
    int v = *node + delta;
    if (v >= 0 && v < seg->m_track->m_count) {
        *node = (unsigned short)v;
        return seg;
    }
    if (seg->m_track->m_loops) {
        *node = (unsigned short)((v + seg->m_track->m_count) % seg->m_track->m_count);
        return seg;
    }
    unsigned short n = *node;
    CRoadSeg *r = seg->StepLink(0, &n);
    if (!r) {
        r = seg->StepLink(1, &n);
        if (!r)
            return 0;
    }
    return r;
}

// FUNCTION: 0x001756e0 ?KeyLookupSeg@@YIPAUCRoadSeg@@HPAU1@PAGPAUCKeyCtx@@@Z
// (matched esc293: KeyNodeFlags 0x174050 is an unpinned CRoadSeg member (this=EDX set up last, after node's ECX), not
// a free __fastcall(node, seg, ctx), which sets EDX first. History: esc267 score 2: the loop's KeyNodeFlags takes `node` (the game's EBP, `mov ebp,edi` = node = cur), not cur; esc256 8 -> 2: RoadAdvanceNode 0x174F70 declared (node, delta, seg) - the game sets DL (delta) before EDI (&cur), right to left in declaration order (R9); 0x174F70 MATCH kept; left: at the KeyNodeFlags call cur is in EDI, the game's in EBP (mov ecx,ebp before mov edx,esi); esc252 118 -> 8 (ddc's form): unsigned short node/cur, a forceinline RoadAdvanceNodeInl returning seg/0 for the forward step, each branch `s = step(&cur); if (!s) break; node = cur; seg = s;`, flags re-read with cur; left: RoadAdvanceNode's `or dl,0xff` before `lea edi` and cur in EDI where the game has EBP at the KeyNodeFlags call (ddc 8 too); before: branch/call structure and ops match except two things: the game does not know seg != 0 after the in-line forward step (one shared `test eax,eax` before `from = 4`, the first StepLink success jumps past it) where ours drops the test and duplicates `mov ebx,4`, and the register homes of the 0x175570 sibling (node in EBP via xor ebp,ebp/mov bp,[idx], ctx re-read from its slot, edi = next) differ in the prologue; tried: forceinline AdvanceNode(+1) helper (test appears but node moves to memory, worse), node/cur/next variable layouts, PIN_FUNC(KeyNodeFlags); esc228 declaration orders: __fastcall (unused, seg, idx, ctx) 118, plain (idx, ctx, seg) 121, (seg, idx, ctx) 121: seg's EDX is not the declaration (the game forwards it to KeyNodeFlags' EDX and loads idx into EAX first; ours copies seg EAX->ESI before the idx load): a body cause; permuter candidate)
// Same walk as KeyLookup (0x175570) but with the forward step (AdvanceNode, +1) expanded in line and
// the other steps (RoadAdvanceNode -1, StepLink 0/1) called: starts at node *idx of `seg` (EDX), follows
// the key flags towards the node nearest ctx (at most 0x80 steps, never reversing), writes the node to *idx
// and returns the segment reached.
CRoadSeg * __fastcall KeyLookupSeg(int unused, CRoadSeg *start, unsigned short *idx, CKeyCtx *ctx)
{
    CRoadSeg *seg = start;
    unsigned short node = *idx;
    int from = 16;
    int count = 0;
    unsigned short cur = node;
    unsigned flags = seg->KeyNodeFlags(node, ctx);
    while (flags) {
        if (++count == 0x80)
            break;
        if (flags & 4) {
            if (from == 8)
                break;
            CRoadSeg *s = RoadAdvanceNodeInl(1, &cur, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 4;
        } else if (flags & 8) {
            if (from == 4)
                break;
            CRoadSeg *s = RoadAdvanceNode(&cur, -1, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 8;
        } else if (flags & 1) {
            if (from == 2)
                break;
            CRoadSeg *s = seg->StepLink(0, &cur);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 1;
        } else if (flags & 2) {
            if (from == 1)
                break;
            CRoadSeg *s = seg->StepLink(1, &cur);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 2;
        }
        flags = seg->KeyNodeFlags(node, ctx);
    }
    *idx = node;
    return seg;
}
static __forceinline __m128 AIDriftCross(__m128 a, __m128 b)
{
    __m128 a1 = _mm_shuffle_ps(a, a, 0xC9);
    __m128 b1 = _mm_shuffle_ps(b, b, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    return _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
}

// What 0x171BE0 reads of the driver (+0x1F4 mode, +0x200 target point, +0x788 flag, +0x7A0 racer, +0x9C0
// steering angle) and of its car (+0x30 heading, +0x40 position, +0x2440 -> car data with the speed at +0xBC).
struct CAIDriftCarData { char pad00[0xBC]; float m_speed; };
struct CAIDriftRacer
{
    char            pad00[0x30];
    CVec4           m_30;
    CVec4           m_40;
    char            pad50[0x2440 - 0x50];
    CAIDriftCarData *m_2440;
};
struct CAIDriftDriver
{
    char            pad000[0x1F4];
    int             m_1f4;
    char            pad1F8[0x200 - 0x1F8];
    CVec4           m_200;
    char            pad210[0x788 - 0x210];
    bool            m_788;
    char            pad789[0x7A0 - 0x789];
    CAIDriftRacer  *m_racer;
    char            pad7A4[0x9C0 - 0x7A4];
    float           m_9c0;
    char            pad9C4[0xA13 - 0x9C4];
    bool            m_a13, m_a14, m_a15;
};

// FUNCTION: 0x00171be0 ?CheckForDrift@CB3AIDriver@@QAEXXZ
// Decides whether the AI should start a drift: mode 4 with the steering angle negative or mode 2 with it
// positive, and the target point on the matching side of the car's heading.
void CB3AIDriver::CheckForDrift()
{
    CAIDriftDriver *d = (CAIDriftDriver *)this;
    d->m_a13 = false;
    d->m_a14 = false;
    if (!d->m_788)
        return;
    float t;
    CVec4 diff;
    if (d->m_1f4 == 4 && 0.0f > d->m_9c0) {
        CAIDriftRacer *car = d->m_racer;
        d->m_a13 = true;
        d->m_a14 = false;
        CVec4 side;
        diff.v = _mm_sub_ps(d->m_200.v, car->m_40.v);
        side.v = AIDriftCross(diff.v, g_vecUp.v);
        if (car->m_30.Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / car->m_2440->m_speed;
    } else if (d->m_1f4 == 2 && d->m_9c0 > 0.0f) {
        CAIDriftRacer *car = d->m_racer;
        d->m_a13 = false;
        d->m_a14 = true;
        CVec4 side;
        diff.v = _mm_sub_ps(d->m_200.v, car->m_40.v);
        side.v = AIDriftCross(g_vecUp.v, diff.v);
        if (car->m_30.Dot(side) > 0.0f)
            goto none;
        t = diff.Length() / car->m_2440->m_speed;
    } else {
        return;
    }
    // Two separate tests, each with its own store and return (one `||` test puts the "none" block first).
    if (g_aiTuning.m_timeUntilHitApexDriftingSeconds > t) {
        d->m_a15 = true;
        return;
    } else if (-g_aiTuning.m_angleDriftStarted > d->m_9c0) {
        d->m_a15 = true;
        return;
    }
none:
    d->m_a15 = false;
}

// FUNCTION: 0x00173cb0
// Walks every segment (g_pickupState[5] of them) that does not start on a kind-5 node, and every node of
// its track: the centre of the four points of the lane edge starting there, scaled by 0.25, is compared
// with `pos` by squared distance. The best segment/node are written to the outputs (*outFlag = 0 with them).
void FindClosestDriveableAILaneSegment(CRoadSeg **outSeg, unsigned short *outNode, unsigned char *outFlag, const CVec4 *pos)
{
    *outSeg = 0;
    *outNode = 0xFFFF;
    const float *c = (const float *)pos;
    if (g_pickupState[5] != 0 && (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_pickupState[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            if ((seg->m_track->m_nodes[0].m_flags & 7) == 5)
                continue;
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CKeySegPoints *e = (const CKeySegPoints *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_pickupState[4];
                float q = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 d;
                d.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&q)), pos->v);
                float dist = d.Dot(d);
                if (best > dist) {
                    *outSeg = seg;
                    *outNode = (unsigned short)i;
                    *outFlag = 0;
                    best = dist;
                }
            }
        }
    }
}

// CRoadTrack::ClearAhead (0x173C60) as the game expands it inside RoadLinkReaches.
static __forceinline bool LaneClearAhead(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & 7) == 5)
            return false;
        from++;
        if (from >= t->m_count) {
            if (!t->m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// m5s (12 forms, 14 holds): equal arms on the segment, the track, the node array and the index 14-110; a block border between
// the index and the node load 44-49.
// m8s (17 forms, 14 holds, 14-69).
// m11s (47 forms, 14 holds): `CRoadNode *ns = &tr->m_nodes[i]` with the id still read through `tr->m_nodes[i]` (31) puts the index before the loads
// and gives the link-1 start its game registers; then track / nodes are one step off (ECX / EAX, game EAX / ECX) and the folded read is lost.
// m12s (21 forms, 14 holds): LOOP_UNROTATED in the walks changes nothing; the index and the node read through locals, by reference or
// through a segment pointer 14-38.
// m17s (12 forms, 14 holds): a node pointer formed before the loads puts the index sum in front as in the game (31, or 38 with a named * 5), then the
// two loads come out in front of it and the next one takes EAX for EDX; second names (equal arms) on track or index 14 or 110-116.
// FUNCTION: 0x00178630 (MATCH, m37x 14 -> 0, plain C++: the walker starts at `seg` in front of id and n. VC numbers a variable at its FIRST USE, and of two
// equal operand trees it computes the one with the variable met first later: the walker met before n gives the game's index in front of the
// track load. Both walks then step alike. Superseded notes: i2a 30 -> 14 (about 17,000 forms in a micro harness, build/agent_i2a/m178.py): the
// link-0 start through a byte offset, the link-1 walk with its own node index and link 0's walker. Left: the order of
// `movzx; lea` and the two loads in the link-0 step, one scratch register at the link-1 start. Older: h12a 30, 113 forms; h5a 30 unchanged, hill climb of 308 variants. h2a 30 unchanged: 19 more forms (the link reads as full paths or through a Node() accessor 49, the second walk carrying a node pointer 65, a byte offset 46, a start-node local or SegNodeClearInline in either walk 30). h1a 65 -> 30: link-1 id/n read in front of the loop and again at the latch (36), each latch through a named index taken before the node array (30); left: the game forms the index before it loads the track (`movzx; lea; mov eax,[ecx+4]; mov ecx,[eax+8]`), ours after, the link-1 start's seg/track/nodes temps EDX/EAX/EDX, `[edx+ecx+4]` operand order; tried ~60 forms: AILaneLength's recipe (CONV_EXPOSE(n) in the walk 85, no index local 49), node exposed 53, a Node() accessor 49, link-0 as for/while 85, a permuter 21 uses a sign-extended `char` index (wrong); f43g 120 -> 65: CONV_EXPOSE(count) instead of the dead CONV_STACK(count) pin: a really exposed variable's store in the loop (`--count`) kills every indirect load, so seg->m_track is no longer hoisted / shared: the game's re-reads through seg at the link-1 start and at the step, nodes in [esp+0x14], the node offset in [esp+0x10] and the split latch (`jbe exit; mov edx,[esp+0x14]; jmp head`) all come out (72); the link-0 step reads the id indexed through a `ns` nodes local before the pointer is formed (65). Left: the walker `&g_roadSegs[id]` is built in ESI in place (game: `lea ecx,[esi+..]`, a new register) in both walks, the link-1 walk keeps nd in EAX / id in BL / n spilled (game ECX / AL / BX), `[ecx+edx+4]` operand order at the link-0 start. Tried with count exposed: one walker variable for both walks set from seg (73), node exposed too (82), target exposed (65, same code), the walker assigned before the ClearAhead test in either walk (80-104), no `s` local (66), n read after the 0xFF test (82), `nodes + node`, declaration orders (65). Without any pin seg arrives in EAX (ret 0xc: wrong convention, 74). Older: right ops and result but different structure: the game is one loop over the nodes with the link-0 walk and the link-1 walk sharing the node-pointer state (ecx=nodes+node*10, al=[+4]/[+5], bx=[+6]/[+8]), ClearAhead(.,1) expanded in both walks (counter in DX), blocked link-0 falls into the link-1 start, blocked link-1 returns 0, success steps the node (wrap on loops) and decrements count; ours has the same logic as two nested walks with stack args pinned; tried: ClearAhead call vs forceinline copy, CONV_STACK on all four args; esc171: both walks as done-flag loops with &g_roadSegs[id] after the ClearAhead test, found = goto step: 193 -> 157, the link-0 walk now has the game's shape; the link-1 walk keeps its flag in a stack byte (a separate flag 157, esc164 do-while 302, id/n loaded at the latch 316); esc408 157 -> 125: the link-0 walk as a plain `while (id != 0xFF)` with break, the link-1 walk as for(;;) returning false on 0xFF/blocked, `nodes = seg->m_track->m_nodes` hoisted above the loop (the game's [esp+0x14], reloaded at the latch); left: ours loads nodes before the count test and CSEs link-1's seg->m_track->m_nodes into it (the game re-reads it through seg); tried esc408: if + do-while(--count) with nodes inside the if (149, differs 62 lines in variants.py), same without nodes (66 lines); esc541 125 -> 120: the link-0 walk as an esc164 do-while (`if (id == 0xFF) break;` first, `while (s0 != target)` decided by the goto: unrotated like the game), then the outer `if (count > 0) { nodes = ..; do { } while (--count > 0); }` (jbe tests; alone it was 149, with the unrotated walk 122/120); left: ours CSEs seg->m_track into a second slot and the link-1 start reuses `nodes` (the game re-reads seg->m_track->m_nodes there and at the step), and loads nodes at the loop head instead of before the back jump; `nd = &seg->m_track->m_nodes[node]` in the body instead of `nodes` 151; f13b: the game's latch (`jbe exit; mov edx,[esp+0x14]; jmp head`) is the rotated loop's back edge split for a reload of `nodes` (live in EDX at the head), not another loop form; the step through a __forceinline helper taking `&node` (to make node's stores kill the hoisted seg->m_track) changed nothing (120))
// For each of `count` nodes starting at `node` (wrapping on a looped track), the lane has to reach `target`:
// walk from the node along link 0 (stopping when the next node is of kind 5), else along link 1.
bool __stdcall RoadLinkReaches(CRoadSeg *seg, CRoadSeg *target, unsigned short node, unsigned short count)
{
    CONV_STACK(seg); CONV_STACK(target); CONV_STACK(node); CONV_EXPOSE(count);
    if (count > 0) {
    // f43g: `count` is really exposed (CONV_EXPOSE, not the dead CONV_STACK pin): its store in the loop then
    // kills every indirect load, so seg->m_track is re-read at the link-1 start and at the step as in the game
    // and only this explicit local stays hoisted
    CRoadNode *nodes = seg->m_track->m_nodes;   // the game's [esp+0x14], reloaded at the latch (esc408)
    do {
        CRoadSeg *s0 = seg;                         // m37x: the walker, in front of id and n (see the note above)
        unsigned off = node * sizeof(CRoadNode);    // i2a: the byte offset is the base (game: [edx+ecx+4])
        unsigned char id = ((CRoadNode *)((char *)nodes + off))->m_seg[0];
        unsigned short n = ((CRoadNode *)((char *)nodes + off))->m_next[0];
        do {
            if (id == 0xFF)
                break;
            if (!LaneClearAhead(g_roadSegs[id].m_track, n, 1))
                break;
            s0 = &g_roadSegs[id];
            if (s0 == target)
                goto step;
            CRoadNode *ns = s0->m_track->m_nodes + n;
            id = ns->m_seg[0];
            n = ns->m_next[0];
        } while (s0 != target);
        // link 1 starts again from the node, re-read through seg (game: add ecx,[seg->m_track+8])
        unsigned short n1;              // i2a: a node index of its own, the walker shared with link 0
        id = seg->m_track->m_nodes[node].m_seg[1];
        n1 = seg->m_track->m_nodes[node].m_next[1];
        for (;;) {
            if (id == 0xFF)
                return false;
            if (!LaneClearAhead(g_roadSegs[id].m_track, n1, 1))
                return false;
            s0 = &g_roadSegs[id];
            if (s0 == target)
                break;
            CRoadNode *ns = s0->m_track->m_nodes + n1;
            id = ns->m_seg[1];
            n1 = ns->m_next[1];
        }
    step:
        node++;
        if (node >= seg->m_track->m_count) {
            if (!seg->m_track->m_loops)
                return false;
            node -= seg->m_track->m_count;
        }
    } while (--count > 0);
    }
    return true;
}

// FUNCTION: 0x00178b80 (MATCH h2a 73 -> 0: the test `id == 0xFF || !ClearAhead` is the inlined RoadRangeClear 0x173C40 (SegNodeClear, call kept: 33; SegNodeClearInline in the loop: 0), with the `k = 4` arm first. Before: h1a 85 -> 73: the next segment id read once in front of the `k & 1` test; left: the game keeps id*8 in ESI over the ClearAhead call and reloads side from [esp+0x18], ours keeps side in ESI and spills id*8, n in slot 0x1c (ours 0x14); tried ~23 forms: a segment walker, a step helper, side exposed, do-while (73), walker pointer 84, first ClearAhead inlined 190, `k = 4` as initialiser 155, no CONV_EXPOSE(n) 113; f43k 119 -> 85: CONV_EXPOSE(n), the game keeps the node index in [esp+0x1c]; f37d 135 -> 119: a free __stdcall AILaneAfter(at, v, node, unk, out) called through AILaneLerp's LaneAfter wrapper: three register parameters and the game's entry (node=EAX, v=ECX, at=EDX copied to EDI/EBX/ESI); the member form gave at=EAX/node=ECX/this=EDX and (node, v, at) the mirror image, the last-declared takes EAX; include/ai/airoad.h still declares the old CAILaneView::After member, unused; left: the side/n stack slots and the first-step block layout; older: esc295 167 -> 135: RoadLaneState declared __stdcall (pl, seg, node), the game sets seg's ECX before pl's EDX (esc293 rule); esc247 185 -> 167 via RoadLaneState's __fastcall; ruled out for the stack `this`: aligned ancestors (all vectors stripped from AILaneLerp/AISplineEval and no CalculateSplineVectors: unchanged), extra driver call sites (now #if 0), CONV_STACK(unk/out) (dropped, no effect), *out = *at, a free __fastcall AILaneAfter(v, at, node, ..) (v still on the stack, and it was inlined into AILaneLerp); esc148 315 -> 192: the first step is peeled (out-of-line ClearAhead call, the loop's copy expanded), the k&1 arm re-reads the node through the saved n and the other arm through nd->m_next[side], and `*out = *at` (CVec4 copy) gives the game's `and esp,-16` frame; left: node arrives on the stack and at in EAX (game: node=EAX, view=ECX, at=EDX, copied to EDI/EBX/ESI), probably the AILaneLerp 0x178AD0 caller's shape (its own note); esc210: now a CAILaneView member (192 -> 185; ours this=stack, node=ECX, at=EAX). Knob test: with AILaneLerp's two calls removed it gets three register params (at=EAX, node=ECX, this=EDX: picked by the first use, the KeyNodeFlags fastcall set-up) = the R11 two-register limit comes in through the AILaneLerp edge (not from AILaneLerp's own CVec4s: removing them changed nothing; a forceinline wrapper on AISplineEval's call made everything worse); the game's node=EAX/this=ECX/at=EDX is plain declaration order (node, view, at), so the KeyNodeFlags call must not demand ECX/EDX first in the real source)
// Walks the lane from `node` of the view (a road segment) along the side (link 0 or 1) that KeyNodeFlags(at)
// selects, one node at a time while the next node is clear and its lane state (0x178520) has bit 4 clear; with
// neither side selected the position is passed through unchanged (*out = *at).
void __stdcall AILaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int unk, CVec4 *out)
{
    CRoadSeg *seg = (CRoadSeg *)v;
    unsigned f = seg->KeyNodeFlags(node, (CKeyCtx *)at);
    int side;
    if (f & 1) {
        side = 0;
    } else if (f & 2) {
        side = 1;
    } else {
        *out = *at;
        return;
    }
    CRoadNode *nd = &seg->m_track->m_nodes[node];
    unsigned char id = nd->m_seg[side];
    unsigned short n = nd->m_next[side];
    CONV_EXPOSE(n);                     // f43k: the game keeps n in [esp+0x1c] (stored 0x178BD8 / 0x178C77, read as a word 0x178C42)
    unsigned k;
    if (!SegNodeClear(id, n))
        k = 4;
    else
        k = RoadLaneState((CAIPlanner *)(*(char **)((char *)unk + 0x154) + 0x1A00), &g_roadSegs[id], n);
    while (!(k & 4)) {
        unsigned char ahead = nd->m_seg[side];      // read once, in front of the test (h1a: 85 -> 73)
        if (k & 1)
            nd = &g_roadSegs[ahead].m_track->m_nodes[n];
        else
            nd = &g_roadSegs[ahead].m_track->m_nodes[nd->m_next[side]];
        id = nd->m_seg[side];
        n = nd->m_next[side];
        if (!SegNodeClearInline(id, n))
            k = 4;
        else
            k = RoadLaneState((CAIPlanner *)(*(char **)((char *)unk + 0x154) + 0x1A00), &g_roadSegs[id], n);
    }
}

// What 0x1724F0 reads of the driver's racer and its car.
struct CAIDesiredCar
{
    char        pad0000[0x1550];
    bool        m_1550;                 // +0x1550
    char        pad1551[3];
    signed char m_slot;                 // +0x1554 index into the racer pool
    char        pad1555[3];
    int         m_1558;                 // +0x1558 (3 = special mode)
};
struct CAIDesiredRacer
{
    char            pad0000[0x10DC];
    float           m_time;             // +0x10DC race time
    char            pad10E0[0x134C - 0x10E0];
    int             m_state;            // +0x134C 0 = not racing
    char            pad1350[0x18FA - 0x1350];
    bool            m_18fa;             // +0x18FA
    char            pad18FB[0x1920 - 0x18FB];
    int             m_kind;             // +0x1920
    char            pad1924[0x2440 - 0x1924];
    CAIDesiredCar  *m_car;              // +0x2440
    char            pad2444[0x2450 - 0x2444];
    int             m_2450;             // +0x2450
};
extern float g_aiNoRaceSpeed;           // 0x005A9770 (.data, 0.0 at boot; set elsewhere)

// FUNCTION: 0x001724f0
// Picks the speed the driver aims for this frame (m_9c4): the road speed limited by the steering angle
// (SpeedForSteering), then by the lane's target speed (TargetSpeedA, when the car is in the special mode and
// its slot's racer flag is set), or while racing as a catch-up / speed-match value, floored at the tuned minimum;
// finally eased down when the steering rate (m_9d4) is high. this=EAX.
void CB3AIDriver::CalculateDesiredSpeed()
{
    bool useTarget = false;
    CAIDesiredRacer *racer = (CAIDesiredRacer *)m_racer;
    if (!AIOwnerCarFlag(AIOwner(m_racer))) {
        if (racer->m_car->m_1558 == 3) {
            const CAIDesiredRacer *slot;
            if (g_raceState.numLocal == 0)
                slot = 0;
            else
                slot = (const CAIDesiredRacer *)&g_raceState.racerPool[racer->m_car->m_slot];
            if (slot->m_18fa)
                useTarget = true;
        }
    }
    float road = SpeedForSteering(*(float *)((char *)this + 0x780));
    float speed = road;
    m_9d0 = road;
    m_9c4 = road;
    racer = (CAIDesiredRacer *)m_racer;
    if (racer->m_state == 0) {
        float cap = g_aiNoRaceSpeed;
        m_9c4 = cap;
        m_9c4 = MinF(cap, speed);
    } else if (racer->m_kind == 1 && !useTarget) {
        speed = CalcSpeedMatchSpeed(speed);
        m_9c4 = speed;
        racer = (CAIDesiredRacer *)m_racer;
        if (!m_a31 && racer->m_time > m_a0c)
            m_9c4 = CalcCatchupSpeed(speed);
        else
            m_9dc = 0.0f;
        racer = (CAIDesiredRacer *)m_racer;
        if (racer->m_2450 != 1)
            m_9c4 = MaxF(m_9c4, g_aiTuning.m_minSpeedMps);
        else
            m_9c4 = MaxF(m_9c4, 0.0f);
        useTarget = false;
    }
    if (useTarget)
        m_9c4 = MinF(m_9c4, TargetSpeedA());
    if (Abs(m_9d4) > 1.0f) {
        float k = ClampF(Abs(m_9d4) * 0.125f, 0.0f, 1.0f);
        m_9c4 = (1.0f - k) * m_9c4;
    }
}

// The CVec4 copy lives in a forceinline helper that calls nothing: written in Update's own body it makes Update a
// 16-class caller, which re-homes TargetSpeedA/B's EBX `this` (two levels down, through UpdateTargetSpeed) on the stack
// in the harness (esc43 rule 2 / esc44). The game realigns Update and keeps them in EBX.
static __forceinline void CopyDriverDir(CB3AIDriver *d)
{
    d->m_7b0 = *(CVec4 *)((char *)d + 0x770);
}

// FUNCTION: 0x00171a10
// Per-frame update of the AI driver (the planner block at driver+0x1A00): target speed, steering,
// lap-time bookkeeping against the racer's lap, drift, desired speed and the boost grant.
void CB3AIDriver::Update()
{
    unsigned char slot;
    char *self = (char *)this;
    UpdateTargetSpeed();
    ((CAIPlanner *)this)->UpdateSteering(false);
    char *car = (char *)m_racer;
    int lap = Clamp(*(int *)(car + 0x10E4), 0, 7);
    {
        slot = m_a10;
        {
            if (slot == 0xFF) {
                m_a10 = (unsigned char)((char *)(char *)m_racer)[0x245C];
            } else if (slot != (unsigned char)((char *)(char *)m_racer)[0x245C]) {
                m_a04 = 0.0f;
                if (m_9fc < 0.0f) {
                    m_9fc = *(float *)(((char *)(char *)m_racer) + 0x10DC);
                    m_a00 = *(float *)(((char *)(char *)m_racer) + 0x10DC);
                } else {
                    int s = (signed char) slot;
                    m_9fc = ((float *)(self + 0x8C0))[s * 8 + lap] + m_9fc;
                    if (*(float *)(((char *)(char *)m_racer) + 0x10DC) > m_9fc)
                        m_a04 = m_9fc - (*(float *)(((char *)(char *)m_racer) + 0x10DC));
                    m_a00 = ((float *)(self + 0x7C0))[s * 8 + lap] + m_a00;
                    if (*(float *)(((char *)(char *)m_racer) + 0x10DC) < m_a00)
                        m_a04 = m_a00 - *(float *)(((char *)(char *)m_racer) + 0x10DC);
                }
                m_a10 = ((char *)(char *)m_racer)[0x245C];
            }
        }
    }
    CopyDriverDir(this);
    m_9c8 = *(float *)(self + 0x784);
    m_7b0.Normalise();
    CalculateSteerAngle();
    CheckForDrift();
    CalculateDesiredSpeed();
    UpdateBoostGrant();
    if (m_a04 > 0.0f && m_a31)
        if (m_a31) {
            *(*(char * *)((char *)m_racer + 0x2440) + 0x1553) = 1;
        }
}

// A human player (kind 0) holds one of the few places ahead of `prog`; the slack depends on the game mode.
static __forceinline bool HumanJustAhead(const CRaceProgress *prog)
{
    static const int kRankSlack[7] = { 1, 1, 2, 2, 3, 3, 1 };      // 0x3A29EC
    int mode = *(int *)((char *)&g_raceState.racerPool[0] + 0x1980);
    int slack = (mode != 8) ? kRankSlack[mode] : 2;
    short rank = prog->rank;
    int lo = rank - slack;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *other = g_raceState.racers[i];
        short r = other->progress.rank;
        if (r >= lo && r < rank && other->progress.kind == 0)
            return true;
    }
    return false;
}

// FUNCTION: 0x001734c0 (MATCH h2a 24 -> 0: one `return speed` for both arms with speed raised between the boost's load and its two steps (5), the boost read through o->m_car instead of the `car` local (permuter, 0). Before: h1a 76 -> 24: a `chase` flag set in the switch arms and one `return speed` after it puts the shared exit where the game has it (goto forms and early returns all 76); left: the racer / car spill slots swapped and so the ECX/EDI/EBX reload order, and `speed + 45` computed between the load and the mulss of the boost; no effect: speed += 45 first, boost in steps, declaration orders, no owner local; f12a 139 -> 76: (1) `frac = 0.0f` in the else arm of the lap test instead of an initialiser (the initialiser took XMM0 before the compare: -1.0 is XMM0 and lapStart XMM1 now, 122); (2) the tail tests `AIOwner(m_racer)`, the member read again, not the `racer` local: the re-read is kept as the game's top-of-function racer spill + `mov edi,[slot]; mov eax,[edi+0x2440]` in the tail instead of being merged with the case's car (76); the rank loop is a TU-local forceinline HumanJustAhead (same code as the goto form). Left: racer/car slots swapped (game car 0xc, racer 0x10; declaring car first changes nothing), block layout (the game puts the shared `return speed` after the rank loop and case 1 is `jne ret; jmp found`, ours puts it after case 1 with `je found`), and the tail's speed+45 scheduled before the boost. Tried: `if (Human..) break; return speed;` 76 (same code), a `bool chase` set per case with one `if (!chase) return speed;` 77 (sete/test). Older: branch structure, ops and callee set-up match; the game keeps -1.0 in XMM0 / lapStart in XMM1 (no movaps copy), the count in ESI and the racer in EDI spilled to [esp+0x10] with a sub esp,8 frame, and re-reads racer+0x2440 in the tail (reloading racer and car from slots); ours has the count in EDI, racer in ESI, a push ecx frame and CSEs the second car load; tried: lapStart/numLaps locals, LapDistance()-ls form, nested ifs; permuter candidate; esc541 148 -> 139: a per-case `car` local (sub esp,8 frame, the boost reads the case's car), `(mode != 8) ? table : 2` (table load first) and the boost product as a named local (`x*k + k` was folded to `(x+1)*k`); left: ours hoists the two case loads of o->m_car above the switch and CSEs the tail's AIOwner(racer)->m_car with car (the game reloads both; a second view type for the case loads changed nothing), and duplicates case 1's return)
// Rubber-band speed for the AI: speed + 45 when a human player is within a few places ahead (the
// slack depends on the game mode; m_9dc gets the boost scale then), otherwise the speed unchanged.
// A driver past its lap-fraction trigger (m_9e8) resets its catch-up latch (m_a04/m_a31) instead.
float CB3AIDriver::CalcCatchupSpeed(float speed)
{
    CONV_STACK_THIS();
    CRacer *racer = m_racer;
    CRaceProgress *prog = &racer->progress;
    m_9dc = 0.0f;
    float frac;
    if (prog->lapStart != -1.0f && prog->numLaps > 0)
        frac = prog->LapProgress() / RaceLength(prog->numLaps);
    else
        frac = 0.0f;
    if (frac >= m_9e8 && !m_a31) {
        m_a04 = 0.0f;
        m_a31 = true;
        return speed;
    }
    CAIOwner *o = AIOwner(racer);
    CCarEntity *car;
    bool chase = false;                 // one flag set in the arms, one exit: the game's shared `return speed` after the rank loop (h1a)
    switch (o->m_2450) {
    case 0:
        car = o->m_car;
        if (*(int *)((char *)car + 0x1558) == 3 && HumanJustAhead(prog))
            chase = true;
        break;
    case 1:
        car = o->m_car;
        if (*(int *)((char *)car + 0x1558) == 3)
            chase = true;
        break;
    }
    if (!chase)
        return speed;
    if (AIOwnerCarFlag(AIOwner(m_racer))) {
        // one return for both arms, speed raised between the boost's load and its two steps (h2a: 24 -> 5)
        float boost = *(float *)((char *)o->m_car + 0x155C);    // through the owner, not `car` (spill slots: 5 -> 0)
        speed = speed + 45.0f;
        boost *= 17.8816f;
        boost += 17.8816f;
        m_9dc = boost;
    } else {
        speed = g_aiTuning.m_topSpeedMps + 45.0f;
    }
    return speed;
}

// What CAIPlannerPath::Direction reads (offsets from the path, planner+0x10; names are placeholders).
struct CAIPathRacerView
{
    char    m_pad000[0x40];
    CVec4   m_pos;                      // +0x40
    char    m_pad050[0x1BF8 - 0x50];
    int     m_1bf8;                     // +0x1BF8 2 = following a lane
    int     m_1bfc;                     // +0x1BFC
    char    m_pad1C00[0x1C40 - 0x1C00];
    CVec4   m_1c40;                     // +0x1C40
    CVec4   m_1c50;                     // +0x1C50
    char    m_pad1C60[2];
    unsigned char m_1c62;               // +0x1C62 0xFF = none
    char    m_pad1C63[0x2440 - 0x1C63];
    CCarEntity *m_car;                  // +0x2440
};
struct CAIPathView
{
    char    m_pad000[0x110];
    CVec4   m_110, m_120, m_130, m_140;
    char    m_pad150;
    bool    m_151;                      // +0x151 selects the second pair
    char    m_pad152[2];
    CAIPathRacerView *m_racer;          // +0x154
};

// FUNCTION: 0x001788a0
// esc126: MATCH. The *80 step is two statements (`*out = *out * 80.0f; out->v = _mm_add_ps(out->v, d.v);`: the
// game reloads *out, 27 -> 14) and the lane point is stored as `out->v = ...m_1c50.v` (the game reloads the racer
// before the store; `*out = ...` through CVec4::operator= reused the condition's EDX, 14 -> 0).
// The direction the planner steers along (written to out, normalised unless the lane-following
// shortcut applies) and its distance term (XMM0): the shortcut returns the projection of the
// next lane point onto the lane direction, scaled by speed and clamped to 0.1..0.5.
float CAIPlannerPath::Direction(CVec4 *out)
{
    CAIPathView *p = (CAIPathView *)this;
    if (p->m_racer->m_1bfc == 0 && p->m_racer->m_1bf8 == 2) {
        int mode = *(int *)((char *)p->m_racer->m_car + 0x1524);
        if ((mode == 2 || mode == 1) && p->m_racer->m_1c62 != 0xFF) {
            out->v = p->m_racer->m_1c50.v;
            CVec4 d = Vec4Sub(p->m_racer->m_1c40, p->m_racer->m_pos);
            float speed = p->m_racer->m_car->m_speed;
            float len;
            if (speed > 1.0f)
                len = out->Dot(d) / speed;
            else
                len = out->Dot(d);
            return ClampF(len, 0.1f, 0.5f);
        }
    }
    CVec4 b;
    if (p->m_151) {
        b.v = p->m_140.v;
        out->v = p->m_130.v;
    } else {
        b.v = p->m_120.v;
        out->v = p->m_110.v;
    }
    CVec4 d = Vec4Sub(b, p->m_racer->m_pos);
    float speed = p->m_racer->m_car->m_speed;
    float len;
    if (speed > 1.0f)
        len = d.Length() / speed;
    else
        len = d.Length();
    *out = *out * 80.0f;
    out->v = _mm_add_ps(out->v, d.v);
    out->Normalise();
    return len;
}

// CRoadTrack::ClearAhead (0x173C60) is expanded in place by AILaneLength too: ClearAheadInline above.

// FUNCTION: 0x001742f0 (MATCH h1a, 178 -> 0)
// h1a: three things together: CONV_EXPOSE(node) INSIDE the loop body (dead asm in a loop stops the rotation: the
// game's walks are top-tested), a segment walker with the track read through it at each use, and id read before
// node at both entries.
// (Attempts before h1a, for the record: f43c: AILanePoint 0x175390's lever (the walker is the segment: `w = &g_roadSegs[id]` after the ClearAhead test, track read through it) does not transfer: both walks as whiles with a walker local, one shared or one each, or the second on `s` itself 189, both as for(;;) with the id / next read at the top 216; w49ah: still 178; the game's first walk keeps n in EBX, nodes in EDI, count in ESI, id*8 in EDX and has no register left for the track (re-read at the m_count test: rematerialised under pressure), ours spills n and keeps the track in ESI; `b` declared before `a` 184 (the game's slot order is a above b, node lowest, n dword at +0x1c); logic and the two expanded ClearAhead walks right, `to` on the stack and from=EAX; the game keeps (a, b, node) as word spills with the node/seg state in EDX/ECX/EDI and the point lookups ordered differently, ours uses ESI/EDI/EBX homes with the first walk's id in AL; tried: ClearAhead call (out of line, conv wrong), forceinline copy, unsigned vs unsigned short a/b, CONV_STACK(to), g_roadSegs[id].m_track-> at every use (worse); permuter candidate; esc171: the game's two walks are top-tested (`cmp dl,0xff; je` alone at the head, id/next loaded in front and at the latch, next in a dword stack slot); done-flag forms give the unrotated shape but merge the id load into the head too: 189 -> 198 (done-flag around this while), 196 (plus &g_roadSegs[id] after ClearAhead), 244 (a nodes-pointer walk); kept the while form; esc413: esc164's do { if (id == 0xFF) break; .. } while (id != 0xFF) on both walks 178 -> 198 (ours enters with a jmp to the bottom test); the game keeps node in a DWORD slot [esp+0xc] (word store at entry, movzx dword stores at the latch) and re-reads g_roadSegs[id].m_track at the inlined ClearAhead's m_count test (`mov eax,[edx+0x60ea30]`, edx = id*8 kept), so ClearAhead may be inlined on &g_roadSegs[id] rather than on a track local; f13b: that form tested (`ClearAheadInline(g_roadSegs[id].m_track, node, 1)` with `tr` read after it) together with node read before id at both walk entries (the game's entry order): 181, the track is still CSE'd into ESI and the walks stay rotated; the game's first walk has n in EBX (so the track gets no register and is re-read) while its second walk keeps the track in EBX and reloads n from [esp+0x1c])
// Horizontal length of the lane between its start and end node: the two road points are taken from
// the end node, then replaced by those reached by following link 0 (start point) and link 1 (end
// point) of the start node through successive segments while the node reached is clear.
// from=EAX, lane and to on the stack (ret 8), result XMM0.
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to)
{
    CONV_STACK(to);
    CRoadSeg *s = (CRoadSeg *)lane;
    int n = to - from;
    unsigned short a = ((const SRoadPtPair *)s->m_track->m_points)[from + n].m_a;   // esc210: no pp local (189 -> 178)
    unsigned short b = ((const SRoadPtPair *)s->m_track->m_points)[from + n].m_b;
    unsigned char id = s->m_track->m_nodes[from].m_seg[0];
    unsigned short node = s->m_track->m_nodes[from].m_next[0];
    for (;;) {
        CONV_EXPOSE(node);
        if (id == 0xFF)
            break;
        if (!ClearAheadInline(g_roadSegs[id].m_track, node, 1))
            break;
        CRoadSeg *w = &g_roadSegs[id];
        a = ((const SRoadPtPair *)w->m_track->m_points)[node + n].m_a;
        id = w->m_track->m_nodes[node].m_seg[0];
        node = w->m_track->m_nodes[node].m_next[0];
    }
    id = s->m_track->m_nodes[from].m_seg[1];
    node = s->m_track->m_nodes[from].m_next[1];
    for (;;) {
        CONV_EXPOSE(node);
        if (id == 0xFF)
            break;
        if (!ClearAheadInline(g_roadSegs[id].m_track, node, 1))
            break;
        CRoadSeg *w = &g_roadSegs[id];
        b = ((const SRoadPtPair *)w->m_track->m_points)[node + n].m_b;
        id = w->m_track->m_nodes[node].m_seg[1];
        node = w->m_track->m_nodes[node].m_next[1];
    }
    const CVec4 *tbl = (const CVec4 *)g_pickupState[4];
    CVec4 d = Vec4Sub(tbl[a], tbl[b]);
    d.y = 0.0f;
    return d.Length();
}

// FUNCTION: 0x001792f0 ?AISplineEval@@YGXPAUCAISplineBlock@@PBHPAUCAILaneView@@PBMPAUCVec4@@444@Z (MATCH m5v 2 -> 0: the powers' products below. History: l1a 9 -> 2 (k2v's form): the powers of t through a CVec4's by-value reads. Left: the cube, `movaps xmm6,xmm5; mulss xmm6,xmm7` in the game (t2 copied), ours copies t and multiplies by t2; 23 more forms of it 2-3 (steps, helpers, a second vector, zero / one terms) or 58-115. k1a 9 unchanged, 248 generated forms; h5a 9 unchanged: 15 spellings of t2 / t3 (in place, Square / Cube inlines, declaration order), 9-10 or 58-62. esc210 146 -> 9: AILaneLerp 0x178AD0's convention fixed (node=EDI, out=ESI) and CONV_STACK(seg) (the game reloads seg from [ebp+0x10] per call); left: a few register/operand rows; permuter candidate; esc280: the 9 rows are the t/t2/t3 homes (game t=XMM7, t2 = `movaps xmm5,xmm7; mulss xmm5,xmm5`, t3 = t2*t in XMM6; ours t=XMM6, t3 in XMM7 from t*t2); tried t*t2, t*t*t (58), `t2 = t; t2 *= t2`, declaration orders, Sq()/Mul() local-struct helpers (106-156), macros (126): all others 9; esc657 (9 unless noted): a by-value / const-ref / plain-inline Sq(t) helper with t2*t, t*t2 or `t3 = t2; t3 *= t`, `t2 = t; t2 *= t` (10), a tt copy (10), `t * t * t` with `t * t` in either order or Sq/Cube helpers (58-60), a Weights(basis, t3, t2, t) inline helper in three parameter forms, t2/t3 inside that helper (147), a pw[3] array, t reassigned through ClampF, t3 first holding t*t (9; with t2 = t3 59), the three locals declared at the top in three orders, t3 finished under `if (p8 || !p8)`, t3 set in both arms of an if (41); the 0x175930 lever (a value assigned on both sides of a join is allocated first) found no form here; f4b (9 unless noted): the game's `movaps xmm5,xmm7; mulss xmm5,xmm5` reads t ONCE for t2 (ours `mulss xmm5,xmm6` twice), which looks like a by-value copy squared in place, but VC copy-propagates every source form of it: `t2 = t; t2 *= t2`, a __forceinline `Sq(float x) { x *= x; return x; }` (10), a Powers(t, t2&, t3&) helper, t3 = t * t2; t as memory (the clamp's asm writing t directly 21 with t3 = copy of t2 as in the game but t still XMM6, `const float &t` 10), `t = m_t; t = ClampF(t, ..)`; best score 9)
// Evaluates the cubic spline through six lane points: each point is AILaneLerp'ed along its lane, then the
// racer's clamped parameter gives the basis weights; `pos` (p8) is the point between the middle control
// points, p5/p6/p7 the tangents through the first, middle and last four. Near the end of an open track the
// missing tangents are copied from the neighbouring one. All arguments are on the stack (ret 0x20).
void __stdcall AISplineEval(CAISplineBlock *s, const int *nodes, CAILaneView *seg, const float *lanes,
                            CVec4 *p5, CVec4 *p6, CVec4 *p7, CVec4 *p8)
{
    CONV_STACK(seg);    // esc210: all eight on the stack (ret 0x20); seg is reloaded from [ebp+0x10] per AILaneLerp call
    CVec4 *pts = s->m_second ? s->m_pts2 : s->m_pts;
    for (int i = 0; i < 6; i++)
        AILaneLerp((int)s, seg, (unsigned short)nodes[i], &pts[i], lanes[i]);
    CVec4 powers;               // t^3, t^2, t: the by-value reads give the game's `movaps xmm5,xmm7; mulss xmm5,xmm5`
    // m5v: the late `* one` gives the clamped value a new number, the equal arms on the flag tested right behind raise its
    // register rank; both arms are the same product. Each part alone 8.
    float one = 1.0f;
    powers.z = ClampF(s->m_racer->m_t, 0.0f, 1.0f) * one;
    powers.y = (int)p8 > 0 ? powers.GetZ() * powers.GetZ() : powers.GetZ() * powers.GetZ();
    powers.x = (int)p8 > 0 ? powers.GetY() * powers.GetZ() : powers.GetY() * powers.GetZ();
    float t = powers.z, t2 = powers.y, t3 = powers.x;
    if (p8) {
        CVec4 w = Vec4Add(Vec4Add(Vec4Add(g_splineBasis[0] * t3, g_splineBasis[1] * t2), g_splineBasis[2] * t),
                          g_splineBasis[3] * 1.0f);
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[1] * w.x, pts[2] * w.y), pts[3] * w.z), pts[4] * w.w);
        p8->v = r.v;
    }
    CVec4 w = Vec4Add(Vec4Add(Vec4Add(g_splineBasis[4] * t3, g_splineBasis[5] * t2), g_splineBasis[6] * t),
                      g_splineBasis[7] * 1.0f);
    float wx = w.x, wy = w.y, wz = w.z;
    if (p5) {
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[0] * wx, pts[1] * wy), pts[2] * wz), pts[3] * w.w);
        p5->v = r.v;
    }
    if (p6) {
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[1] * wx, pts[2] * wy), pts[3] * wz), pts[4] * w.w);
        p6->v = r.v;
    }
    if (p7) {
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[2] * wx, pts[3] * wy), pts[4] * wz), pts[5] * w.w);
        p7->v = r.v;
    }
    CRoadTrack *tr = ((CRoadSeg *)seg)->m_track;
    if (!tr->m_loops) {
        int count = tr->m_count;
        int node = nodes[1];
        if (node == count - 3) {
            if (p7) {
                if (p6) {
                    p7->v = p6->v;
                    return;
                }
                if (p5)
                    p7->v = p5->v;
            }
        } else if (node == count - 2 || node == count - 1) {
            if (p7 && p5)
                p7->v = p5->v;
            if (p6 && p5)
                p6->v = p5->v;
        }
    }
}

// The planner fields 0x1778C0 reads: the lane's segment (+0x1D4), an offset distance (+0x298) and the owning
// racer (+4, whose +0x2444 is a scale).
struct CAINearEdgeOwner { char pad00[0x2444]; float m_2444; };
struct CAINearEdgeView
{
    char              pad00[4];
    CAINearEdgeOwner *m_owner;          // +0x04
    char              pad08[0x1D4 - 0x08];
    CRoadSeg         *m_seg;            // +0x1D4
    char              pad1D8[0x298 - 0x1D8];
    float             m_298;            // +0x298
};

// The inlined copy of RoadLaneCheck in the 0x1778C0 loop.
static __forceinline int NearLaneCheck(unsigned char slot, CAIPlanner *a, unsigned short from, unsigned short to)
{
    int d = to - from;
    if (d < 0)
        d += g_roadSegs[slot].m_track->m_count;
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)d))
        goto none;
    return g_roadSegs[slot].LanesAreSideBySide(from, a, to);
none:
    return 4;
}

// esc547: the game calls CVec4::Normalise (0x11640) out of line in CalculateNearEdgePosition but inlines
// NearLaneCheck there: only this wrapper is under inline_depth(0), so the caller keeps its inline budget
#pragma inline_depth(0)
static __forceinline void NormaliseOutOfLine(CVec4 &d)
{
    d.Normalise();
}
#pragma inline_depth()

// FUNCTION: 0x001778c0 ?CalculateNearEdgePosition@CAIPlanner@@QAEXGHPAUCVec4@@PAEPAG@Z
// esc547 170 -> MATCH: only the Normalise wrapper is under inline_depth(0), so NearLaneCheck inlines (170 -> 4 with
// the m_seg re-read); rnode declared before rseg (spill order, -> 2); a `track` local in the loop head (-> 0).
// esc436 had written NearLaneCheck out because the function-wide pragma blocked it.
// Walks the lane (link `side`) from `node` along the following segments while the lanes ahead stay clear and
// side by side, stores the segment and node reached, and the point `m_298 / cornerRadius` (clamped) of the way
// along the edge there, from the start point of the first link, to *out.
void CAIPlanner::CalculateNearEdgePosition(unsigned short node, int side, CVec4 *out, unsigned char *outSeg, unsigned short *outNode)
{
    CONV_STACK_THIS();
    CAINearEdgeView *v = (CAINearEdgeView *)this;
    int lane = 1;
    // esc210: the point pairs and the point table are re-read at each use (pp/ep/P locals: 351 -> 313)
    // esc547: the game re-reads this->m_seg in each arm and once more after: rseg is read after the if
    unsigned startPt;
    if (side == 1) {
        startPt = ((const SRoadPtPair *)v->m_seg->m_track->m_points)[node].m_a;
        lane = 0;
    } else {
        startPt = ((const SRoadPtPair *)v->m_seg->m_track->m_points)[node].m_b;
    }
    unsigned short rnode = node;
    // MATCH_VOLATILE: only form found; the game re-reads m_seg after the arms' reads (plain: 55, a
    // CAILaneView path / int cast / other this cast in the arms or here: same CSE, 55-57)
    CRoadSeg *rseg = *(CRoadSeg *MATCH_VOLATILE *)&v->m_seg;
    unsigned char rid = rseg->m_id;
    unsigned short first = rseg->m_track->m_nodes[node].m_next[lane];
    int flags = RoadLaneCheck(this, rseg->m_track->m_nodes[node].m_seg[lane], first, first + 8);
    while (!(flags & 4)) {
        CRoadTrack *track = rseg->m_track;
        unsigned char nid = track->m_nodes[rnode].m_seg[lane];
        unsigned short nx = track->m_nodes[rnode].m_next[lane];
        CRoadSeg *nseg = &g_roadSegs[nid];
        unsigned short n2 = nseg->m_track->m_nodes[nx].m_next[lane];
        flags = NearLaneCheck(nseg->m_track->m_nodes[nx].m_seg[lane], this, n2, n2 + 8);
        if (flags & 4)
            break;
        rid = nid;
        rnode = nx;
        rseg = nseg;
    }
    *outSeg = rid;
    *outNode = rnode;
#define EP ((const SRoadPtPair *)rseg->m_track->m_points)
    short b = EP[rnode].m_b;
    short a = EP[rnode].m_a;
    if (b == a) {
        if (rnode > 0)
            rnode--;
        else
            rnode++;
        b = EP[rnode].m_b;
        a = EP[rnode].m_a;
    }
#undef EP
    float f = ClampF(v->m_298 / g_aiTuning.m_cornerRadiusGiveMaxOffsetPos, 0.0f, 1.0f);
#define P ((const CVec4 *)g_pickupState[4])
    CVec4 d;
    if (side == 1)
        d.v = _mm_sub_ps(P[b].v, P[a].v);
    else
        d.v = _mm_sub_ps(P[a].v, P[b].v);
    CVec4 r;
    if (IsNearZero(d)) {
        r.v = _mm_setzero_ps();
    } else {
        NormaliseOutOfLine(d);
        float s = v->m_owner->m_2444 * f;
        r.v = _mm_mul_ps(d.v, _mm_load1_ps(&s));
    }
    out->v = _mm_add_ps(r.v, P[startPt].v);
#undef P
}

// What CalculateSplineVectors reads of the car at spline-block+0x154 (the same object CAISplineRacer views).
struct CSplineVecRacer
{
    char           pad00[0x1BD4];
    CRoadSeg      *m_seg;               // +0x1BD4
    unsigned short m_node;              // +0x1BD8
    char           pad1BDA[2];
    float          m_lane;              // +0x1BDC lane offset the six points are placed at
    char           pad1BE0[0x1BF3 - 0x1BE0];
    bool           m_1bf3;              // +0x1BF3
    char           pad1BF4[0x1BF8 - 0x1BF4];
    int            m_mode;              // +0x1BF8 1 / 2 = a diversion is active
    int            m_1bfc;              // +0x1BFC
    char           pad1C00[0x1C14 - 0x1C00];
    unsigned short m_n0, m_n1, m_n2;    // +0x1C14, +0x1C16, +0x1C18
    char           pad1C1A[0x1C20 - 0x1C1A];
    CVec4          m_pos1;              // +0x1C20
    CVec4          m_pos2;              // +0x1C30
};

// Normalise expanded in place (the game's first four copies in CalculateSplineVectors are inline; the fifth is the
// out-of-line CVec4::Normalise 0x11640).
static __forceinline void NormaliseInline(CVec4 *p)
{
    __m128 v = p->v;
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    __m128 inv = _mm_div_ss(_mm_load1_ps(&kVec4One), len);
    p->v = _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
}

// t7x (34 holds, 14 builds): +0x130 / +0x140 as struct members instead of p130 / p140 60: the late racer read is then joined with the loop's and sits in EAX,
// as the game has it, but is not read again (4 instructions short); `m_second` through a bool pointer brings the read back, behind that store (62). The
// game reads it at its place in the argument list. No effect: the pin of AISplineEval's `seg`, `(rc = m_racer)->m_seg` in the argument.
// m12s (29 builds, 44 holds; 38 in scratch): equal arms on `(int)c0 > (int)e0` around the outer `m_diverted = false` put c0 / e0 in
// ESI / EDI and make the first half right. Left: the racer pointer at the two late calls has to count twice (first free register) and
// still be read behind p140's push; every form that counts it twice reads it in front (38-49).
// m51x (34 kept, 43 builds): the late racer must be a named value in EAX loaded between the pushes. The racer passed as one more AISplineEval
// argument that the callee never reads (LTCG drops it) does that: 35 with only p140's register, one reload and a pad left; not kept.
// FUNCTION: 0x00178e10 ?CalculateSplineVectors@CAISplineBlock@@QAEXXZ (NONMATCHING 34; t3x 44 -> 34: ESI / EDI right, left: m12s's racer pointer at the two late calls and the scratch registers behind it; i3a, 463 generated forms; i1a unchanged: 173 climbed forms (the spline
// evaluation through inlined wrappers, pointer locals per arm / late / as expressions, a switch on the mode, a cross helper); h6a unchanged: ~480 climbed forms (vector locals, statement order). h2a unchanged: the block's vectors as typed members instead of the pointer locals 90-95 (4 forms), permuter 1535 variants nothing; f16b lead: `CVec4 *e0` declared ABOVE the GetSplineIndices call gives the game's c0=ESI/e0=EDI everywhere (e0's web then overlaps the idx argument in ESI) but emits `lea edi,[ebx+0xe0]` before that call and moves one shufps: 48, 26 rows instead of 32, not kept; the game's lea sits at the push, so the real cause is another overlap with ESI. f16b also tried without change (44): a CVec4 copy for the first cross too (49), e0 / c0 as member expressions in the cross, the normalise or the call, `*p110 = *c0`, p140 declared before p130, a `view` local for the seg argument; worse: p140 or p130+p140 as expressions at the calls (70), `m_second = true` after the call (140), c0 declared above the call (57), all pointer locals at the top (48). esc532 65 -> 44:mode-2 arm `int n2 = car->m_n2;` before the span call (unsigned short local: 60; int: movzx + cvtsi2ss as the game), c0 read into a CVec4 copy for the second cross (55); left: c0=EDI/e0=ESI swap (p110 copy through a member expression, e0 declared first: no change) and the m_racer load before AISplineEval placed before the p140 push in both arms; esc390 119 -> 65: a `track` local read before the GetSplineIndices call (the game loads seg->track before node; arguments evaluate right to left, so an inline `this` expression is read last); left: c0=EDI/e0=ESI where the game has c0=ESI/e0=EDI (c0/e0 declaration order and member expressions instead of pointer locals are identical), the 1.0 address register (ECX vs EDX), the second cross's load order and the mode-2 arm's m_n2 load placement; earlier notes: all ops, branches, calls and the two arm bodies match; register homes differ: the game keeps c0=ESI/e0=EDI (ours swapped), racer in ECX at entry (ours EAX), and the 1.0 constant address in ECX/EDX; tried: out-of-line Normalise (game expands 4 inline, so NormaliseInline), operator= vs .v vs _mm_store_ps for the cross stores (only the store form reproduces the reload), decl order of e0/c0, car local vs m_racer, local n for node/float; permuter candidate)
// Builds the six control points through the car's current segment/node (the six nodes from GetSplineIndices)
// and derives the edge directions m_e0/m_c0 (tangents at the ends of the middle span, normalised), their right
// vectors m_f0/m_d0 (up x dir) and the extra position m_100. While a diversion is active (car mode 1 or 2) it
// builds a second spline whose lane offsets blend from the distance to the car's diversion point to the
// car's lane offset; the second set (m_130/m_140) is flagged in m_151, otherwise m_120/m_110 copy m_100/m_c0.
void CAISplineBlock::CalculateSplineVectors()
{
    int idx[6];
    float lanes[6];
    CRoadTrack *track = ((CSplineVecRacer *)m_racer)->m_seg->m_track;
    if (!track->GetSplineIndices(((CSplineVecRacer *)m_racer)->m_node, idx))
        return;
    CVec4 *c0 = (CVec4 *)((char *)this + 0xC0);
    CVec4 *e0 = (CVec4 *)((char *)this + 0xE0);
    CVec4 *f0 = (CVec4 *)((char *)this + 0xF0);
    CVec4 *d0 = (CVec4 *)((char *)this + 0xD0);
    CVec4 *p100 = (CVec4 *)((char *)this + 0x100);
    CVec4 *p110 = (CVec4 *)((char *)this + 0x110);
    CVec4 *p120 = (CVec4 *)((char *)this + 0x120);
    CVec4 *p130 = (CVec4 *)((char *)this + 0x130);
    CVec4 *p140 = (CVec4 *)((char *)this + 0x140);
    float lane = ((CSplineVecRacer *)m_racer)->m_lane;
    m_second = false;
    lanes[0] = lane; lanes[1] = lane; lanes[2] = lane; lanes[3] = lane; lanes[4] = lane; lanes[5] = lane;
    AISplineEval(this, idx, (CAILaneView *)((CSplineVecRacer *)m_racer)->m_seg, lanes, e0, 0, c0, p100);
    NormaliseInline(e0);
    NormaliseInline(c0);
    _mm_store_ps((float *)f0, Vec4Cross(g_vecUp, *e0).v);
    NormaliseInline(f0);
    {
        // c0 read into a register copy first: the game loads it before g_vecUp for this cross (esc532).
        CVec4 c;
        c.v = c0->v;
        _mm_store_ps((float *)d0, Vec4Cross(g_vecUp, c).v);
    }
    NormaliseInline(d0);
    CSplineVecRacer *car = (CSplineVecRacer *)m_racer;
    if (car->m_1bfc == 0 && car->m_1bf3) {
        if (car->m_mode == 1) {
            CRoadSeg *seg = car->m_seg;
            unsigned short n = car->m_n0;
            float b = (float)n;
            float span = RoadSpanBetween(seg, (float)car->m_n1, b);
            float d = seg->Distance(n, &car->m_pos1, 0.0f);
            float inv = 1.0f / span;
            for (int i = 0; i < 6; i++) {
                float x = RoadSpanBetween(seg, (float)idx[i], b) * inv;
                lanes[i] = (1.0f - x) * d + ((CSplineVecRacer *)m_racer)->m_lane * x;
            }
            m_second = true;
            AISplineEval(this, idx, (CAILaneView *)((CSplineVecRacer *)m_racer)->m_seg, lanes, 0, 0, p130, p140);
            p130->Normalise();
            m_diverted = true;
        } else if (car->m_mode == 2) {
            CRoadSeg *seg = car->m_seg;
            unsigned short n = car->m_n1;
            float b = (float)n;
            int n2 = car->m_n2;
            float span = RoadSpanBetween(seg, (float)n2, b);
            float d = seg->Distance(n, &car->m_pos2, 0.0f);
            float inv = 1.0f / span;
            for (int i = 0; i < 6; i++) {
                float x = RoadSpanBetween(seg, (float)idx[i], b) * inv;
                lanes[i] = (1.0f - x) * d + ((CSplineVecRacer *)m_racer)->m_lane * x;
            }
            m_second = true;
            AISplineEval(this, idx, (CAILaneView *)((CSplineVecRacer *)m_racer)->m_seg, lanes, 0, 0, p130, p140);
            p130->Normalise();
            m_diverted = true;
        } else {
            m_diverted = false;
        }
    } else {
        m_diverted = false;
    }
    if (!m_diverted) {
        p120->v = p100->v;
        p110->v = p100[-4].v;           // t3x: +0xC0 counted from +0x100; through c0 its register live range is split and e0 is coloured first (44 -> 34)
    }
}

// What CalcSpeedMatchSpeed reads of the two cars (the driver's own at +0x7A0 and the one it is matching at +0x794).
struct CSpeedMatchRacer
{
    char                pad0000[0x10DC];
    float               m_10dc;         // +0x10DC race time (CRaceProgress::time of the progress block at +0x10D0)
    char                pad10E0[0x11C0 - 0x10E0];
    float               m_11c0;         // +0x11C0
    char                pad11C4[0x11D0 - 0x11C4];
    float               m_11d0;         // +0x11D0
    float               m_11d4;         // +0x11D4
    char                pad11D8[0x11EE - 0x11D8];
    bool                m_11ee;         // +0x11EE
    char                pad11EF[0x1394 - 0x11EF];
    int                 m_1394;         // +0x1394
    char                pad1398[0x16BC - 0x1398];
    struct CSpeedMatchRacer *m_16bc;    // +0x16BC (its +0x1920 = kind)
    float               m_16c0;         // +0x16C0
    char                pad16C4[0x1920 - 0x16C4];
    int                 m_kind;         // +0x1920
    char                pad1924[0x19BC - 0x1924];
    signed char         m_slot;         // +0x19BC
    char                pad19BD[0x2440 - 0x19BD];
    struct CSpeedMatchCar *m_car;       // +0x2440
    char                pad2444[0x2450 - 0x2444];
    int                 m_2450;         // +0x2450
    CRaceProgress      *Progress() { return (CRaceProgress *)((char *)this + 0x10D0); }
};
// The racer's progress block (+0x10D0) as CalcSpeedMatchSpeed's boost test reads it.
struct CSpeedMatchProg
{
    char  pad000[0xC];
    float time;                         // +0x00C (racer +0x10DC)
    char  pad010[0xF0 - 0x10];
    float m_f0;                         // +0x0F0 (racer +0x11C0)
    char  pad0F4[0x11E - 0xF4];
    bool  m_11e;                        // +0x11E (racer +0x11EE)
    char  pad11F[0x5F0 - 0x11F];
    float m_5f0;                        // +0x5F0 (racer +0x16C0) a race time, -1 = unset
    bool  BoostedFor(float t) { return m_11e && time - m_f0 > t; }
};
struct CSpeedMatchCar
{
    char  pad00[0x1570];
    float m_1570;                       // +0x1570
};
// The block at racer+0x119C whose +0x34/+0x38 floats CalcSpeedMatchSpeed compares (the game keeps the dead
// `add eax,0x119c` of this pointer).
struct CSpeedMatchSteer
{
    char  pad00[0x34];
    float m_34;                         // +0x34 (racer +0x11D0)
    float m_38;                         // +0x38 (racer +0x11D4)
    float Diff() { return Abs(m_34 - m_38); }
};
struct CSpeedMatchDriver
{
    char               pad000[0x790];
    int                m_mode;          // +0x790 how the driver treats the car it matches (0 = none, 1..5)
    CSpeedMatchRacer  *m_target;        // +0x794 the car it is matching
    char               pad798[8];
    CSpeedMatchRacer  *m_racer;         // +0x7A0
};

// FUNCTION: 0x00172fa0 ?CalcSpeedMatchSpeed@CB3AIDriver@@QAEMM@Z (f2b MATCH: numLaps read as `me->m_1394` (the game's [ebx+0x1394]) AND the target's LapDistance through a `d->m_target` re-read instead of `t`: with one use fewer the target web (EBP, shared with the zero) ranks below me (EBX) again; `me->m_1394` alone: 25. Before: 1 (w16a 15 -> 1:the me/mp home swap was a use-count difference, tools/regwebs.py: the game's &me->progress web (EDI) must outrank me (EBX), so the two progress fields +0x5F0 (racer +0x16C0) and numLaps (racer +0x1394) are read through mp; left: `mov eax,[ebx+0x1394]` in the game vs `[edi+0x2c4]` here; with m_1394 through me (16c0 through mp) mp is right but me and the zero/target register swap EBX/EBP: 25; both through me: 15; mixed 16c0 reads are two loads: 55/65; re-reads of d->m_racer are CSE'd and move nothing). esc259: 199 -> 15 with ddc's body (0.01f literal, ClampF(..) * speedB, CSpeedMatchSteer::Diff for the dead add eax,0x119c, CSpeedMatchProg::BoostedFor, combined && tests, goto tail); left only me EBX vs &me->progress EDI swapped (tried: mp via Progress(), mp after flag, mp first, mp from d->m_racer, limit local, split declarations: all 15); earlier: all ops/branches match (284 vs 284 insns, only the dead fabs, constants and register homes differ); the game keeps a zero constant in XMM5 (xorps at entry) and EBP (live into mode 4 until the target is loaded there), me=EBX, &me.progress=EDI, target=EBP, ours uses EBX for zero, EDI for me and a register for &target.progress, loads 0.0/0.01 etc. from memory; the game also has a dead `add eax,0x119c` before the Abs; the m_a30 = ahead && gap>10 tail is sete/xor in ours vs the game's shared al=1 / xor eax,eax with the hoisted EAX=1; tried: cached racer locals vs reloads, progress pointer local, dead Abs, real LapFraction body in the harness; permuter candidate)
// The speed the driver aims for while matching another car's pace (this=ESI, road speed on the stack, ret 4):
// the target car's speed adjusted by their gap, the lap distances and the tuned thresholds. Sets the boost
// request (m_a17), the "ahead" memory (m_a30) and the remembered target (m_a1c). Modes 1/2/3 simply follow the
// target's speed or the road speed, mode 4 is the full catch-up logic, mode 5 clamps to +-1 of the own speed.
float CB3AIDriver::CalcSpeedMatchSpeed(float speed)
{
    CSpeedMatchDriver *d = (CSpeedMatchDriver *) this;
    if (d->m_mode == 0) {
        m_a1c = 0;
        return speed;
    }
    float speedA = g_slotCars[d->m_racer->m_slot].car->velocity.w;
    float speedB = g_slotCars[d->m_target->m_slot].car->velocity.w;
    float gap = CarGapAhead((const CCarEntity *) d->m_racer, (const CCarEntity *) d->m_target);
    bool ahead = gap > 0.0f;
    float adj = ClampF(gap * 0.01f, -1.0f, 1.0f) * speedB;
    float matched = MaxF(g_aiTuning.m_minSpeedMps, adj + speedB);
    if (d->m_mode == 5) {
        float r = ClampF(matched, speedA - 1.0f, speedA + 1.0f);
        m_9d8 = r;
        m_a1c = 0;
        CSpeedMatchRacer *t_0 = d->m_target;
        bool boost = false;
        if (t_0->m_11ee && ((CSpeedMatchProg *) t_0->Progress())->BoostedFor(1.5f)) {
            boost = true;
        }
        m_a17 = boost;
        m_a18 = boost;
        return r;
    }
    if (d->m_mode == 4) {
        float steerDiff = ((CSpeedMatchSteer *)((char *) d->m_racer + 0x119C))->Diff();
        CSpeedMatchRacer *me = d->m_racer;
        CRaceProgress *mp = &((CRacer *) me)->progress;
        bool flag = true;
        // w16a: +0x16C0 is read through the progress pointer (mp +0x5F0): that gives mp more uses than me,
        // so mp takes EDI and me EBX as in the game (through `me` they come out swapped). numLaps is read
        // through me (racer +0x1394) as the game does; me then keeps EBX over the target (EBP) only while
        // the target's LapDistance below re-reads d->m_target instead of using `t` (f2b).
        if (((CSpeedMatchProg *) mp)->m_5f0 != -1.0f && !(mp->time > ((CSpeedMatchProg *) mp)->m_5f0 + 1.0f)) {
            CSpeedMatchRacer *other = *(CSpeedMatchRacer * *)((char *) mp + 0x5EC);
            if (other && other->m_kind == 0)
                flag = false;
        }
        if (d->m_target->Progress()->LapFraction() == 0.0f && me->m_1394 > 0 && g_pickupState[0])
            flag = false;
        float result = speed;
        CSpeedMatchRacer *t = d->m_target;
        if (me->m_2450 != 1) {
            float myDist = mp->LapDistance();
            float tDist = d->m_target->Progress()->LapDistance();
            float dd = tDist - myDist;
            if (m_a1c == (int) t) {
                bool done = false;
                float pred = tDist + (speedB + 5.0f) - (myDist + speedA);
                if (flag && dd > 0.0f) {
                    result = g_aiTuning.m_topSpeedMps;
                    m_a17 = true;
                    done = true;
                }
                if (!done) {
                    if (dd < 10.0f && pred > 10.0f) {
                        if (speedA - speedB > 13.4112f) {
                            m_a17 = true;
                        }
                    }
                    float want = MaxF(speedB, pred + speedA);
                    result = want;
                    if (Abs(dd) > g_aiTuning.m_closeTargetCarProperSpeedMatching) {
                        if (dd > 0.0f)
                            result = want * 2.0f;
                        else
                            result = MaxF(want * g_aiTuning.m_slowerThanPlayerDriveWhileSpeed, speed - 20.0f);
                    }
                }
            } else {
                m_a30 = ahead;
            }
            m_a1c = (int) d->m_target;
            m_a20 = speedA;
            m_a24 = speedB;
        } else {
            result = matched;
            if (m_a1c == (int) t) {
                if (m_a30 && flag) {
                    if (gap > m_9e0 * g_aiTuning.m_extraDistanceFrontBoostRelativeAggression + g_aiTuning.m_farFrontBoostSpeedMatchingPlayer) {
                        result = g_aiTuning.m_topSpeedMps;
                        m_a17 = true;
                    }
                }
            } else {
                m_a30 = ahead && gap > 10.0f;
                m_a1c = (int) t;
            }
        }
        if (m_a17) {
            if (m_a2c == -1.0f) {
                if (g_worldTime > m_a28) {
                    m_a2c = g_worldTime + 2.0f;
                    m_a28 = m_a2c + 2.0f;
                }
            }
        }
        if (m_a19 && !m_a17) {
            d->m_racer->m_car->m_1570 = g_worldTime + 1.0f;
        }
        return result;
    }
    m_a1c = 0;
    if (d->m_mode != 3) {
        if (!ahead) {
            if (d->m_mode != 2)
                goto road;
        } else {
            if (d->m_mode != 1)
                goto road;
        }
    }
    return g_slotCars[d->m_target->m_slot].car->velocity.w;
road:
    return speed;
}

// 0x00171E30 CB3AIDriver::CalculateSteerAngle (this=ESI; called from Update 0x171A10). Sets the steering angle
// m_9c0 from the angle between the wanted direction m_7b0 and the car's heading.
// - Slow powerslide (car +0x1550 set and below +0x13AC mph, or state +0x1524 1/2): the heading is the velocity
//   (+ the forward row unless m_1f8 == 1); the angle (radians) / m_9c8 against the yaw rate +0xD4 gives a
//   counter-steer m_9c0 = (angle - yawRate) * speed^2 * k, clamped to +-90, with m_9d4 = yawRate - angle, m_9cc = 0.
// - Otherwise: the heading is velocity * (1 - t) + forward * t (t = g_aiTuning "How much carAt affects
//   steering"); m_9c0 = the angle in degrees, signed by the right row, slewed against the last value m_9cc by
//   at most 2.4 deg away from / 8.1 deg back towards zero per call.
struct CAISteerCar
{
    char          pad000[0xBC];
    float         m_speed;              // +0xBC
    CVec4         m_vel;                // +0xC0
    CVec4         m_angVel;             // +0xD0 (+0xD4 yaw rate)
    char          pad0E0[0x204 - 0xE0];
    const CMatrix *m_matrix;            // +0x204
    char          pad208[0x13AC - 0x208];
    float         m_13AC;               // +0x13AC powerslide speed limit (mph)
    char          pad13B0[0x1524 - 0x13B0];
    int           m_1524;               // +0x1524 drive state
    char          pad1528[0x1550 - 0x1528];
    bool          m_1550;               // +0x1550
};
struct CAISteerRacer
{
    char          pad00[0x10];
    CVec4         m_right;              // +0x10 (matrix row 0)
    char          pad20[0x30 - 0x20];
    CVec4         m_at;                 // +0x30 (matrix row 2)
    char          pad40[0x2440 - 0x40];
    CAISteerCar  *m_car;                // +0x2440
};
struct CAISteerDriver
{
    char          pad000[0x1F8];
    int           m_1f8;                // +0x1F8
    char          pad1FC[0x7A0 - 0x1FC];
    CAISteerRacer *m_racer;             // +0x7A0
    char          pad7A4[0x7B0 - 0x7A4];
    CVec4         m_7b0;                // +0x7B0 wanted direction
    char          pad7C0[0x9C0 - 0x7C0];
    float         m_9c0;                // +0x9C0 steering angle
    char          pad9C4[0x9C8 - 0x9C4];
    float         m_9c8;                // +0x9C8
    float         m_9cc;                // +0x9CC last steering angle
    float         m_9d0;                // +0x9D0
    float         m_9d4;                // +0x9D4
};
static __forceinline float AISteerDot(const CVec4 &a, const CVec4 &b)
{
    return a.Dot(b);
}
static __forceinline float AISteerMph(const CAISteerCar &c) { return c.m_speed * 2.2369363f; }
// The car is in a powerslide it can still steer in: slow enough, or in drive state 1 / 2.
static __forceinline bool AISteerSliding(const CAISteerRacer *r)
{
    const CAISteerCar *c = r->m_car;
    if (c && c->m_1550) {
        if (c->m_13AC >= AISteerMph(*c))
            return true;
        if (c->m_1524 == 2 || c->m_1524 == 1)
            return true;
    }
    return false;
}
static __forceinline float AISteerLenSq(const CVec4 &a)
{
    return LengthSq(a);
}
// pi/2 - atan2(d, sqrt(1 - d^2)) with d clamped to [-1, 1] (the fpatan form of acos; the game inlines the
// maths.h helpers: maxss/minss through stack slots, sqrtss, fpatan).
static __forceinline float AISteerAcos(float d)
{
    d = ClampF(d, -1.0f, 1.0f);
    float s = Sqrt(1.0f - d * d);
    return 1.5707964f - ATan2(d, s);
}
// esc454: writable .data globals (the game reads them from .data at every use; never folded).
float kAISteerOppSign = 1.0f;                   // 0x41A508 (.data; image 1.0): the gain when angle and yaw rate differ in sign
float kAISteerGainA = 0.04f;                    // 0x41A50C (.data; image 0.04)
float kAISteerGainB = 0.01f;                    // 0x41A510 (.data; image 0.01)
// The rate limits' initialisers: a const float is not a constant expression in C++, so a function static
// initialised from one gets a guard bit and a first-call store (0x754B2C), as in the game.
static const float kAISteerRateUp = 2.4f;       // 0x3895AC
static const float kAISteerRateBack = 8.1f;     // 0x3A2AB0
// m5s lead (59 builds, 60 holds): `CVec4 h = own->m_vel;` first, then `fwd.v = own->m_matrix->row[2].v` through the volatile re-read
// `own`, with the plain `vel` line kept, scores 154 but has the game's structure (one row address, the matrix load in its place,
// the car read again at 0x172276). What is left there is racer / car in ECX / EAX (game EAX / ECX), one scratch-register step and
// the zero in XMM5 for XMM4. Testing `r->m_car` before `c = r->m_car` (139) puts the mode in the game's register; about 25
// equal-arm places do not move the racer to EAX.
// m17s (8 forms, 60 holds): the else arm's car read volatile gives the game's `mov ecx,[eax+0x2440]` and all 388 instructions, but 67; others 108-150.
// t8x (20 forms, 60 holds): racer / car take the game's EAX / ECX when m_9d4's store stands in three equal arms on the racer (nested tests), with the volatile
// `own` for velocity, matrix and the else arm: 129, or 73 with the matrix read first. Left there: the row address in EDX (ours ECX), the zero in XMM4.
// FUNCTION: 0x00171e30 ?CalculateSteerAngle@CB3AIDriver@@QAEXXZ (NONMATCHING 60; k2a unchanged (~410 forms): with the slide test's car read
// through a volatile access and the velocity copied first (`CVec4 h = car->m_vel`) the game's row address is formed once (`lea r,[car+0xc0]`,
// four loads), but racer / car then take ECX / EAX for the game's EAX / ECX (149, whatever the test's form or argument); i8a 72 -> 60, ~600 climbed forms: the car is
// loaded again for the velocity, and the slide test returns early on one car pointer; the same two rows are left (the car
// pointer's copy for the speed test, the zero's register); h11a no change, 62 climbed forms; h7a 96 -> 72: every rate arm stores its own m_9c0 and
// the first clamp test reads it into a local (racer EDI / car EBX as the game now). Left: the copy of the car pointer for the speed test
// (~160 predicate forms: helper on racer or car, early returns, mode local keep it), what follows from it, the zero in XMM5 (game XMM4). 96, 388 of 388 instructions; h6a 134 -> 96: the slide test in an
// inline predicate and one `own` car pointer for the velocity and the matrix (106 with the chain re-read), the mode test a
// switch (107 with `!= 1`), 1 - t in its own slot and velocity * u first, the last rate arm one factor per statement, the
// clamp on the member. Left: a copy of the car pointer for the speed test, the order of the velocity copy and the matrix
// load, racer EDI / car EBX in the body (ours swapped), the zero in XMM4 (ours XMM5). ~1500 climbed forms.
// Before: h2a 134 unchanged: about 95 forms (by-value getters for velocity / spin, switch or `- 1` for the mode test, inline predicates, no racer / car locals): 134 at best. h1a 218 -> 134: m_9cc re-read at each use in the rate limit (185), the rate products as one statement per factor (VC reassociates one long product: 147), at * t before vel * (1 - t) (137), a speed local in every arm (134); left: racer EAX / car ECX at the top (ours swapped), racer EDI / car EBX in the body (ours swapped), the zero in XMM4 (ours XMM5), the m_1f8 test as `dec eax` (a switch gives it no better: 161); w58c 293 -> 218: `fwd` declared and loaded BEFORE `h` (the game loads the matrix row ahead of the velocity dword copy: 293 -> 251), `d->m_9d4 = 0.0f` before the `racer` load (the game loads racer after the xorps: 246), and a named `float sp = d->m_racer->m_car->m_speed` in the yaw>0/angle>yaw arm and in the yaw<=0/angle>yaw arm (238, 218): the two GainA arms were textually identical, so VC tail-merged them; with `sp` in one of them all four arms stay separate with the game's scratch registers edx/eax/ecx/edx (`sp` in arm 2 too, or in arm 4: 250 / 244). Tried, no gain: no named racer/car (racer or d->m_racer->m_car everywhere: 246 / 299), `switch (m_1f8) { case 1: break; default: .. }` after the reorder (250), `float u = 1.0f - t` / at*t first (246: the game keeps t and 1-t in two live argument slots 0x1c/0x18, ours shares 0x1c). Left (218): racer/car homes swapped (game racer EAX car ECX at entry, then EDI/EBX after Normalise; ours the reverse), VC reassociates every arm to a*sp*sp*G*k (k last, one shared tail `mulss xmm0,xmm2`) where the game keeps `sp sp k G` per arm (and `k G sp sp` in arm 4), the +0x6f..+0xb5 vel copy order (`lea edx,[eax+0xc0]; mov ecx,[edx]` / `mov eax,[esi+0x1f8]; dec eax`), the two operator*(float) argument slots. Earlier: score 293 (w51e, was 333): the yaw rate read as `d->m_racer->m_car->m_angVel` instead of the named `car` (car no longer lives across the Normalise call: 329) and the non-slide heading as `CVec4 vel = racer->m_car->m_vel` (the game's dword copy into [esp+0x20]) then `Vec4Add(vel * (1.0f - t), racer->m_at * t)` with CVec4::operator*(float) (the game stores t to [esp+0x1c], 1-t to [esp+0x18] and reads them through lea + movss + shufps; 329 -> 293). Tried, no gain: `float u = 1.0f - t` first (folds), `switch (m_1f8) { case 1: break; default: h += fwd }` gives the game's `mov eax,[esi+0x1f8]; dec eax; je` but the rest of the block moves (296). Left: the game re-reads racer->m_car at +0x69 (`mov eax,[eax+0x2440]`) where ours CSEs it, the four gain arms (game keeps arms 2 and 3 separate: scratch regs edx/eax/ecx/edx; ours merges the two GainA arms), the car/racer homes (game ECX/EAX, then EDI/EBX reloaded after the Normalise call). Earlier: score 333; esc454 528 -> 333: writable gain globals, the rate-limit statics initialised from const floats (guard word), h copied as a struct and fwd as .v, `lenSq < K ? fwd : Normalise`, the sign test as ai_003's bit-masked +-1.0 through one MATCH_VOLATILE slot, the four gain arms as if/else re-reading d->m_racer->m_car->m_speed. Left: our compiler tail-merges the two identical GainA arms (the game keeps all four), the shrink-wrapped EBX/EDI pushes below)
// Promoted from the MVP draft (behaviour unchanged; the ai_016 driver's stand-in is deleted, Update 0x171A10 and the
// TU's 43 matches are unchanged). The op stream now agrees (Dot/LengthSq/ClampF/Sqrt/ATan2 are the maths.h inlines:
// maxss/minss, sqrtss, fpatan, Normalise out of line). Differs: the game tests racer->m_car in ECX and pushes
// EBX/EDI only after that test (shrink-wrapped) and re-reads racer/car/matrix at every use, so fwd/h/cross
// operands load through fresh chains; ours keeps racer=EBX and car=EDI for the whole body, pushes both at entry and
// shifts every block. Tried: helpers as the maths.h inlines (stream now agrees), re-reading racer->m_car for
// fwd/h and d->m_racer->m_car->m_matrix for the cross row (no change in the register homes).
void CB3AIDriver::CalculateSteerAngle()
{
    CAISteerDriver *d = (CAISteerDriver *)this;
    d->m_9d4 = 0.0f;
    if (AISteerSliding(d->m_racer)) {
        // MATCH_VOLATILE (i8a): the game loads the racer's car again here (0x171E99).
        CAISteerCar *own = *(CAISteerCar *MATCH_VOLATILE *)&d->m_racer->m_car;
        const CVec4 &moving = own->m_vel;
        CVec4 fwd;
        fwd.v = d->m_racer->m_car->m_matrix->row[2].v;
        CVec4 h = moving;
        switch (d->m_1f8) {                     // `dec eax; je`: a switch, not `!= 1` (h6a)
        case 1:
            break;
        default:
            h = Vec4Add(h, fwd);
            break;
        }
        if (AISteerLenSq(h) < 2.3283064e-10f)
            h = fwd;
        else
            h.Normalise();
        float angle = AISteerAcos(AISteerDot(d->m_7b0, h));
        CVec4 c = Vec4Cross(h, d->m_racer->m_car->m_matrix->row[0]);
        if (AISteerLenSq(c) < 2.3283064e-10f)
            c = Vec4Cross(h, fwd);
        CVec4 up = Vec4Cross(c, h);
        up.Normalise();
        if (AISteerDot(up, d->m_7b0) < 0.0f)
            angle = 0.0f - angle;
        angle = angle / d->m_9c8;
        CVec4 av = d->m_racer->m_car->m_angVel;
        float yaw = av.y;
        // The signs as +-1.0 by bit masking through one shared slot (ai_003's form, esc345/esc454).
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = angle;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sa = s.f;
        s.f = yaw;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sy = s.f;
        float k = 1.0f;
        if (sa != sy)
            k = kAISteerOppSign;
        d->m_9d4 = yaw - angle;
        // The speed is re-read through d->m_racer in every arm (the game loads it per arm). Every arm stores its own
        // result: VC merges the four stores only after counting the uses, which gives racer EDI and car EBX (h7a).
        float r;
        if (yaw > 0.0f) {
            if (angle > yaw) {
                // One statement per factor keeps the game's multiply order (one long product is reassociated: h1a).
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainB;
                d->m_9c0 = r;
            } else {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainA;
                d->m_9c0 = r;
            }
        } else {
            if (angle > yaw) {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= sp;
                r *= sp;
                r *= k;
                r *= kAISteerGainA;
                d->m_9c0 = r;
            } else {
                float sp = d->m_racer->m_car->m_speed;
                r = angle - yaw;
                r *= k;
                r *= kAISteerGainB;
                r *= sp;
                r *= sp;
                d->m_9c0 = r;
            }
        }
        float now = d->m_9c0;
        if (now > 90.0f)
            d->m_9c0 = 90.0f;
        if (-90.0f > d->m_9c0)
            d->m_9c0 = -90.0f;
        d->m_9cc = 0.0f;
        return;
    }
    float t = g_aiTuning.m_carAtAffectsSteering;
    float u = 1.0f - t;
    CVec4 vel = d->m_racer->m_car->m_vel;       // dword copy; t and u are splatted from their own stack slots
    CVec4 h = Vec4Add(CVec4(_mm_mul_ps(vel.v, _mm_load1_ps(&u))), CVec4(_mm_mul_ps(d->m_racer->m_at.v, _mm_load1_ps(&t))));
    h.Normalise();
    float dot = AISteerDot(d->m_7b0, h);
    d->m_9c0 = dot;
    float angle = AISteerAcos(dot) * 57.29578f;
    d->m_9c0 = angle;
    if (AISteerDot(d->m_racer->m_right, d->m_7b0) < 0.0f)
        d->m_9c0 = 0.0f - angle;
    static float s_up = kAISteerRateUp;         // 0x754B28 (function static, guard bit 1 of 0x754B2C)
    static float s_back = kAISteerRateBack;     // 0x754B24 (function static, guard bit 2)
    float delta = d->m_9c0 - d->m_9cc;          // m_9cc re-read at each use, as in the game (h1a)
    if (d->m_9cc > 0.0f) {
        if (delta > s_up)
            d->m_9c0 = d->m_9cc + s_up;
        if (0.0f - s_back > delta)
            d->m_9c0 = d->m_9cc - s_back;
    } else {
        if (delta > s_back)
            d->m_9c0 = d->m_9cc + s_back;
        if (0.0f - s_up > delta)
            d->m_9c0 = d->m_9cc - s_up;
    }
    d->m_9cc = d->m_9c0;
}

// `*out` = the point `dist` from p[from] towards p[to].
static __forceinline void PointAlongEdge(CVec4 *out, const CVec4 *p, int from, int to, float dist)
{
    CVec4 dir;
    dir.v = _mm_sub_ps(p[to].v, p[from].v);
    dir.Normalise();
    *out = Vec4Add(dir * dist, p[from]);
}

// The node `step` nodes on from `node` on the segment's track: wrapped on a loop, else held at the ends.
static __forceinline unsigned short StepNode(CRoadSeg *seg, unsigned short node, short step)
{
    if (step == 0)
        return node;
    int n = node + step;
    if (seg->m_track->m_loops)
        return (n + seg->m_track->m_count) % seg->m_track->m_count;
    return Clamp(n, 0, seg->m_track->m_count - 1);
}

// RoadLaneCheck as 0x177B90's walk expands it.
static __forceinline int EdgeLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to)
{
    int d = to - from;
    if (d < 0)
        d += g_roadSegs[slot].m_track->m_count;
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)d))
        goto none;
    return g_roadSegs[slot].LanesAreSideBySide(from, a, to);
none:
    return 4;
}

// FUNCTION: 0x00177B90 ?CalculateEdgePosition@CAIPlanner@@QAEXGGHPAUCVec4@@PAEPAG@Z (MATCH k1a, also in the link: EdgeLaneCheck takes both
// nodes as unsigned short and the loop's tail passes the next node by its full path, not through a local. History: j1a 37 -> 20:
// RoadLaneCheck takes the planner first, EdgeLaneCheck; i5a 268 -> 37 (about 2,200 climbed forms): the tail is an inlined helper called once per side (268 -> 161: one statement after the if merges the copies), the
// node step an inlined helper on a re-read m_seg, the walk's node an unsigned short assigned in each arm (no `next`
// temporary), &g_roadSegs[ns] written at each use (no `hop`). Left: the first RoadLaneCheck's `this` in EAX and pushed after
// the node address, and NearLaneCheck's `to - from` widening `to` first (the game `from`, through [esp+0x2c]); 60 helper and
// argument forms of each change nothing. i4a 377 -> 268 (about 2,300 climbed
// forms): the link walk is a plain `while (!(r & 4))` with one distance test behind it (no first-node arm), its slot a
// byte, the `r & 1` arm first, the hop segment a local, and the track read through curSeg at each use; cur set before
// the out stores. Left: the game has two full copies of the tail (Normalise to the return, 0x178033 and 0x178092), one
// per side; ours merges them after the first loads in all 32 tail forms tried. i2a 426 -> 377 (191 climbed forms): curSeg set before the
// three out stores in both walks, `if (cur > 0) cur--; else cur++;`. h11a 441 -> 426: the track read before `n`, `cur`
// set before *outNode (78 climbed forms); h10a 658 -> 441 (~1700
// climbed forms): node, link and count locals are dwords, the rows are indexed at each use (no row pointer), one segment
// variable curSeg (no `seg`), the end point as Vec4Add. h2a 658 unchanged: both node tests now SegNodeClearInline, the inlined RoadRangeClear, same code. w48d 659 -> 658, insns 380 -> 387 of 420 (`cur` declared before `curSeg`; tried and worse: the `node216 + 8` end node as one `unsigned short top` shared by the two first lane tests (665: the game does `add ebx,8` in place and reloads node216 from [ebp+0xc] for the later uses, ours keeps ebx and does `lea eax,[ebx+8]` twice), lane/other computed before seg (677), `cur` declared after the lane if/else (669); the remaining gap is spill homes, not structure: the game keeps curSeg in [esp+0x14] and cur in [esp+0x1c] and frees EDI for the ClearAhead counter (`mov edi,1 .. add edi,0xffff`) because it reloads curSeg from [esp+0x14] on the blocked exit, ours keeps curSeg live in EDI through both walks so the counter spills to [esp+0x24]; game slots curSeg 0x14 / lane 0x18 / cur 0x1c / other 0x20, ours cur 0x14 / curSeg 0x18 / lane 0x1c / other 0x20; the third walk's region is 743 bytes in the game vs 635 in ours with the same shape (the NearLaneCheck expansion and its 0x173C60 call agree)); w45a 857 -> 659 (harness MATCHes of the TU unchanged); (1) EdgeNodeClear is `static __forceinline` and calls ClearAheadInline(track, node, 1): the game expands the whole ClearAhead loop (`mov edi,1 .. add edi,0xffff .. test di,di`) at both lane walks; as `static inline` it stayed an out-of-line call (insns 365 -> 420 = the game's count); (2) both lane walks are `do { .. if (ns == 0xFF || !EdgeNodeClear(ns, nn)) break; ..; curSeg = &g_roadSegs[ns]; } while (curSeg->LanesAreSideBySide(nn, this, nn + 8) != 0)` with the pre-test `if (LanesAreSideBySide(cur) != 0)` before it (the game jumps into the loop body from the pre-test and back-edges to a `mov esi,[esp+0x18]` lane reload): the first walk's body is now the game's instruction sequence (loop 1 +0xe2..+0x18b rows all agree up to registers), the for(;;)/break form was 858; (3) `cur` declared right after curSeg (the game initialises it before the side test); the `(unsigned short)(x + 8)` casts on the first two lane tests are neutral; left: our insn count is 380 (game 420: the second walk's and the final walk's expansions are still compressed: ours emits `xor eax,eax; mov ax,[..]` zero-extending loads of the next node where the game keeps `mov ax,..` and one more LanesAreSideBySide re-push; skeleton diff 254 -> 318 although the score fell 858 -> 659, so judge with both); register homes unchanged: game node216=EBX/seg=EDI/lane=ESI, cur/curSeg in [esp+0x1c]/[esp+0x14]; earlier: MVP draft promoted, RoadLaneCheck call for the first lane test + inlined NearLaneCheck in the walk loop)
// CAIPlanner::CalculateEdgePosition (this on the stack, ret 0x1C), from the disassembly.
// From node216 on the planner's segment: while the lanes there are blocked, step along link `lane` (then from the
// start along the other link) to the first node whose lanes are free; from there walk link `lane` while the lanes
// ahead stay clear (taking a step only when RoadLinkReaches says the lane reaches it from node214 within
// min(node216 - node214, 20) nodes). *outSeg/*outNode get the last step taken (0xFF/0xFFFF if none). *out is the
// edge point of the node reached, moved along the edge (towards the other point of its pair) by the owner's
// +0x2444 (0 if the walk ended on a different segment), + that again if m_1f3, + "far away from true apex" if m_213.
struct CAIEdgeView
{
    char              pad00[4];
    CAINearEdgeOwner *m_owner;          // +0x04
    char              pad08[0x1D4 - 0x08];
    CRoadSeg         *m_seg;            // +0x1D4
    char              pad1D8[0x1F3 - 0x1D8];
    bool              m_1f3;            // +0x1F3
    char              pad1F4[0x213 - 0x1F4];
    bool              m_213;            // +0x213
};
void CAIPlanner::CalculateEdgePosition(unsigned short node216, unsigned short node214, int side, CVec4 *out,
                                       unsigned char *outSeg, unsigned short *outNode)
{
    CAIEdgeView *v = (CAIEdgeView *)this;
    *outSeg = 0xFF;
    *outNode = 0xFFFF;
    unsigned short cur = node216;
    CRoadSeg *curSeg = v->m_seg;
    unsigned lane, other;
    if (side == 1) {
        lane = 0;
        other = 1;
    } else {
        lane = 1;
        other = 0;
    }
    // MATCH_VOLATILE: the game re-reads m_seg here, as its twin 0x1778C0 does (plain: 45 worse)
    unsigned cnt = Min(StepNode(*(CRoadSeg *MATCH_VOLATILE *)&v->m_seg, node216, (short)-(short)node214), 0x14);
    CRoadSeg *edgeSeg = curSeg;
    if (curSeg->LanesAreSideBySide(node216, this, node216 + 8) & 4) {
        // blocked here: find the first free node along link `lane`, else along the other link from the start
        if (curSeg->LanesAreSideBySide(node216, this, node216 + 8) != 0) {
            unsigned nn;
            do {
                unsigned char ns = curSeg->m_track->m_nodes[cur].m_seg[lane];
                nn = curSeg->m_track->m_nodes[cur].m_next[lane];
                if (!SegNodeClearInline(ns, nn))
                    break;
                cur = nn;
                curSeg = &g_roadSegs[ns];
                *outSeg = ns;
                *outNode = nn;
            } while (curSeg->LanesAreSideBySide(nn, this, nn + 8) != 0);
        }
        edgeSeg = curSeg;
        if (curSeg->LanesAreSideBySide(cur, this, cur + 8) != 0) {
            curSeg = v->m_seg;
            cur = node216;
            unsigned nn;
            do {
                unsigned char ns = curSeg->m_track->m_nodes[cur].m_seg[other];
                nn = curSeg->m_track->m_nodes[cur].m_next[other];
                if (!SegNodeClearInline(ns, nn))
                    break;
                cur = nn;
                curSeg = &g_roadSegs[ns];
                *outSeg = ns;
                *outNode = nn;
            } while (curSeg->LanesAreSideBySide(nn, this, nn + 8) != 0);
            edgeSeg = curSeg;
        }
    }
    // the walk along link `lane` from (curSeg, cur)
    float dist;
    {
        curSeg = edgeSeg;
        CRoadSeg *walkSeg = curSeg;
        unsigned short node = cur;
        unsigned first = walkSeg->m_track->m_nodes[node].m_next[lane];
        int r = RoadLaneCheck(this, walkSeg->m_track->m_nodes[node].m_seg[lane], first, (unsigned short)(first + 8));
        while (!(r & 4)) {
            unsigned char ns = walkSeg->m_track->m_nodes[node].m_seg[lane];
            if (r & 1) {
                node = walkSeg->m_track->m_nodes[node].m_next[lane];
                walkSeg = &g_roadSegs[ns];
            } else {
                if (!RoadLinkReaches(v->m_seg, &g_roadSegs[ns], node214, (unsigned short)cnt))
                    break;
                cur = walkSeg->m_track->m_nodes[node].m_next[lane];
                *outSeg = ns;
                *outNode = cur;
                node = walkSeg->m_track->m_nodes[node].m_next[lane];
                curSeg = &g_roadSegs[ns];
                walkSeg = &g_roadSegs[ns];
            }
            r = EdgeLaneCheck(this, walkSeg->m_track->m_nodes[node].m_seg[lane], walkSeg->m_track->m_nodes[node].m_next[lane],
                              walkSeg->m_track->m_nodes[node].m_next[lane] + 8);
        }
        if (walkSeg == curSeg)
            dist = v->m_owner->m_2444;
        else
            dist = 0.0f;
    }
    if (v->m_1f3)
        dist = v->m_owner->m_2444 + dist;
    if (v->m_213)
        dist = g_aiTuning.m_farAwayFromTrueApexMove + dist;
#define PP ((const SRoadPtPair *)curSeg->m_track->m_points)
    if (PP[cur].m_b == PP[cur].m_a) {
        if (cur > 0)
            cur--;
        else
            cur++;
    }
#define P ((const CVec4 *)g_pickupState[4])
    if (side == 1)
        PointAlongEdge(out, P, PP[cur].m_a, PP[cur].m_b, dist);
    else
        PointAlongEdge(out, P, PP[cur].m_b, PP[cur].m_a, dist);
#undef P
#undef PP
}

// FUNCTION: 0x00175a00
// acosf wrapper (cdecl, result in ST0); also called from the RenderWare audio code (0x1F7EAE).
float AIAcosf(float x)
{
    return (float)acos(x);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const float g_k3A2AB4 = 1.45f;                    // 0x003A2AB4
extern const float g_k3A7ED8 = 0.01f;                    // 0x003A7ED8
CAITuning g_aiTuning;                                    // 0x0047A140
float g_aiNoRaceSpeed = StartValue(22.352f);             // 0x005A9770
// ==== end of data ====
