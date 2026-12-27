# Matching notes: src/ai/ailane.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Which side of the road is free ahead: scores of the key nodes and lane segments (0x173790-0x1746F0; names are ours).
Part of aiplanner.cpp until q22x (row 472 of config/xcu/row_functions.csv).

`#define OWN_g_pickupState`
(b6x) config/inobject_keep.txt

## 0x00173790 CKeyHandle::Score

FUNCTION: 0x00173790 ?Score@CKeyHandle@@QAEMGPAUCKeyCtx@@@Z (MATCH h8a, was 342: an if / else-if / else chain (the
merged ratio tail then sits in arm 1 with arm 2 jumping back: 157), the four differences in the SAME four function-scope
CVec2 a, b, c, d in every arm (the game's slots -8, -0x10, -0x18, -0x20 are shared by position, not by meaning: 109), in
the order g, p, u, v, and the middle coefficient summed term by term through a const-reference helper (0). With the
terms spelled out on the locals 109, `KeyCross(b, a) + KeyCross(c, d)` 147)
Where `ctx` lies across the quad of the key's two segments (corners A, B of the first segment, C, D of
the second), as a 0..1 parameter along A->B: the inverse bilinear solve for the quad A + s*u + t*v +
s*t*g (u = B-A, v = C-A, g = A-B-C+D). Segments with a repeated end point are triangles and give the
ratio of the cross products against the long edge instead.

## 0x00173AE0 CKeyHandle::ScoreAlt

FUNCTION: 0x00173ae0 ?ScoreAlt@CKeyHandle@@QAEMGPAUCKeyCtx@@@Z (MATCH esc371: each mid-point is `Vec4Add(b, a) * 0.5f` through the header CVec4::operator*(float) (its `float t = s; _mm_load1_ps(&t)` copy stores the splat after the add, once per call); the old forceinline KeyMid helper splatting its by-value float param scored 80)
How far along the line through the key's two segment mid-points `ctx` is: the distance from the first mid-point
to the position, over the mid-point separation, clamped to [0, 1] (0 when the mid-points coincide).

## 0x00173C40 RoadRangeClear

FUNCTION: 0x00173c40
j1a: the node is an unsigned short, not airoad.h's int: 0x176951 pushes the caller's EDI as loaded (`mov di,[..]`).

## 0x00173C60 CRoadTrack::ClearAhead

m60x: plain again. h10a stepped the node through a pointer, which made this function a memory writer for its callers. That made RoadLaneCheck
0x1785C0 a writer too, and 0x176AF0 shows that it is none in the game. The two direct callers read their fields again by ClearAheadSeen.

## 0x00173CB0 FindClosestDriveableAILaneSegment

FUNCTION: 0x00173cb0
Walks every segment (g_pickupState[5] of them) that does not start on a kind-5 node, and every node of
its track: the centre of the four points of the lane edge starting there, scaled by 0.25, is compared
with `pos` by squared distance. The best segment/node are written to the outputs (*outFlag = 0 with them).
`side` is never read (m60x: PS2 signature; 0x176290 passes the planner's +0x290 for it).

## 0x00173E40 CAILaneView::SideFlags

FUNCTION: 0x00173e40
esc149: MATCH once 0x174610/0x174680 became CAILaneView members (Right0/Right1): a member call sets `this`
(ECX) up last, the game's `mov eax,ebx; mov ecx,esi`.
Which of the four lane edges around link `node` of the view the position `pos` is on the outer side of
(further than `thr` along the edge's normalised right vector): 4 = next link's start edge, 1 / 2 = this link's
start / end edges, 8 = the end edge's mirror. Caller 0x170b30.

## 0x00174050 CRoadSeg::KeyNodeFlags

FUNCTION: 0x00174050 (matched; esc293: a CRoadSeg member, unpinned, so LTCG homes node=ECX, this=EDX; `flags` declared first puts it in EAX and ctx in EBX; the four CVec4 temporaries are declared up front, the negation applies to the Cross result in one expression)
Classifies the key node `node` of `seg` against the position `ctx` (a CVec4): returns a mask: 4 = continue
forwards along the node list, 8 = backwards, 1 / 2 = leave the segment through link 0 / 1. Each bit is the
side of a lane edge (the edge's flat right vector against the offset from its start point) the position is on.

## 0x001742F0 AILaneLength

FUNCTION: 0x001742f0 (MATCH h1a, 178 -> 0)
h1a / n1x: top-tested walks with the inlined bool helper as their test (no dead asm: that made this function a memory
writer for its caller 0x16D420), a segment walker with the track read through it at each use, id read before node.
(Attempts before h1a, for the record: f43c: AILanePoint 0x175390's lever (the walker is the segment: `w = &g_roadSegs[id]` after the ClearAhead test, track read through it) does not transfer: both walks as whiles with a walker local, one shared or one each, or the second on `s` itself 189, both as for(;;) with the id / next read at the top 216; w49ah: still 178; the game's first walk keeps n in EBX, nodes in EDI, count in ESI, id*8 in EDX and has no register left for the track (re-read at the m_count test: rematerialised under pressure), ours spills n and keeps the track in ESI; `b` declared before `a` 184 (the game's slot order is a above b, node lowest, n dword at +0x1c); logic and the two expanded ClearAhead walks right, `to` on the stack and from=EAX; the game keeps (a, b, node) as word spills with the node/seg state in EDX/ECX/EDI and the point lookups ordered differently, ours uses ESI/EDI/EBX homes with the first walk's id in AL; tried: ClearAhead call (out of line, conv wrong), forceinline copy, unsigned vs unsigned short a/b, CONV_STACK(to), g_roadSegs[id].m_track-> at every use (worse); permuter candidate; esc171: the game's two walks are top-tested (`cmp dl,0xff; je` alone at the head, id/next loaded in front and at the latch, next in a dword stack slot); done-flag forms give the unrotated shape but merge the id load into the head too: 189 -> 198 (done-flag around this while), 196 (plus &g_roadSegs[id] after ClearAhead), 244 (a nodes-pointer walk); kept the while form; esc413: esc164's do { if (id == 0xFF) break; .. } while (id != 0xFF) on both walks 178 -> 198 (ours enters with a jmp to the bottom test); the game keeps node in a DWORD slot [esp+0xc] (word store at entry, movzx dword stores at the latch) and re-reads g_roadSegs[id].m_track at the inlined ClearAhead's m_count test (`mov eax,[edx+0x60ea30]`, edx = id*8 kept), so ClearAhead may be inlined on &g_roadSegs[id] rather than on a track local; f13b: that form tested (`ClearAheadInline(g_roadSegs[id].m_track, node, 1)` with `tr` read after it) together with node read before id at both walk entries (the game's entry order): 181, the track is still CSE'd into ESI and the walks stay rotated; the game's first walk has n in EBX (so the track gets no register and is re-read) while its second walk keeps the track in EBX and reloads n from [esp+0x1c])
Horizontal length of the lane between its start and end node: the two road points are taken from
the end node, then replaced by those reached by following link 0 (start point) and link 1 (end
point) of the start node through successive segments while the node reached is clear.
from=EAX, lane and to on the stack (ret 8), result XMM0.

`unsigned short a = ((const SRoadPtPair *)s->m_track->m_points)[from + n].m_a;`
esc210: no pp local (189 -> 178)

## 0x00174580 AILaneRight3

FUNCTION: 0x00174580
(m31: the harness reports MATCH (v=ESI, out=EDI as in 0x1744F0); the old NONMATCHING note was stale)
