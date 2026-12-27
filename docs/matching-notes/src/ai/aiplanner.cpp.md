# Matching notes: src/ai/aiplanner.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_pickupState`
(b6x) config/inobject_keep.txt

## 0x00174740 CRoadSeg::Point

FUNCTION: 0x00174740 ?Point@CRoadSeg@@QAEXGPAUCVec4@@@Z
h7a 50 -> MATCH: this entry read as PTS[node] at each use (a pointer p for entries node and node + 1: 50-62) and the
first arm's PTS[node + 2] read twice; PTS[node + 1] without a pointer as well: 132.
(formerly NONMATCHING 50; h6a 62 -> 50: the first arm reads its entry through a pointer
(~480 climbed forms of the arms, entry pointers and sums; the same pointer in the last arm does not help). h1a 62 unchanged: the game gives EBX to `this` and rematerialises the track, ours keeps the track in EBX; tried: the entries exposed 177, out / self exposed 62 / 68, table and int node locals 62, sum locals 65, arms duplicated 66; (match_m12: convention and frame now match, node=EAX, this and out on the stack via CONV_STACK_THIS/CONV_STACK(out), and the callers 0x1746F0/0x1754B0 keep MATCH with this body; score 150) the game keeps `this` in EBX for the whole body and re-reads this->m_track in each arm and before the sums (rematerialised), ours caches the track in EBX and lets `this` die, so e0..e3 get other registers and the sums are scheduled differently; tried: t/pts locals, m_track-> re-read everywhere (current), e2/e3 declared first, unsigned short e's, split sums, mixed local/re-read; permuter 8 min best 147; esc210: the point table T re-read per use (macro) 150 -> 138; p and pair re-read everywhere 170-173; esc543 (esc541's lead): e0..e3 written through a forceinline out-pointer pair helper `RoadPair(m_track, i, &e2, &e3)`: ushort e's 217, unsigned 150, the stores do not kill the track CSE; f38v 138 -> 62: the sum part now equals the game's (three XMM registers; ours used XMM0-XMM4, which cost CalcRiskOfPosition 0x16FB50 its XMM4 zero in the whole-program link: relink f38v_a1 +0x16FB50, 0 lost): two three-term Vec4Add nests in named CVec4 locals, the fourth term of each added inside the Vec4Sub call (one _mm_add_ps chain or one add per statement loads all four p terms first: 138-150; two four-term nests: 101; the fourth terms as statements: 138), and `e2 = e0 = ..` in the shared-end arm (the game loads e0/e1 and copies to e2/e3; this alone gives the game's index homes ECX/EDX/ESI/EDI, 138 -> 109). Left, the head only: the game keeps `this` in EBX and the entry's m_track in EDX for the two count tests and both m_loops tests, re-reads m_track for each arm's body (arm 1: `mov ecx,edx` copy; arm 2: `mov ecx,[ebx+4]` above the je) and before `p`, and leaves a dead `lea ecx,[ecx+edx*4]` after arm 1's PTS[count] reads; ours keeps m_track in EBX from the entry to `p` and `this` in ECX. Tried f38v: a `t` local for the tests (same code), `&PTS[node]` (same), no CONV_STACK_THIS (this=ECX, same CSE, 6 MATCHes lost), a by-value `SRoadPtPair RoadPair(track, i)` helper with pair locals (dword copies + shr, 217, 7 MATCHes lost))
out =(sum of the four points of the next two entries) - (sum of the four points of this entry
and the next); the entries are index pairs into the road point table (g_pickupState[4]).

`CONV_STACK_THIS();`
no pin on out: it made the callers' vectors escape (h3s: 0x1772A0 105 -> 84)

h7a: this entry is indexed through the track at each use and only the next one through a pointer; the extra
uses of `this` give it EBX and make every arm re-read m_track, as in the game.

`#define T ((const CVec4 *)g_pickupState[4])`
esc210: re-read per use (local T: 150)

## 0x00174A50 CRoadSeg::IsBefore

FUNCTION: 0x00174a50
True when node a is ahead of node b along the track (within half its length on a loop).
m49x: plain, so callers see a read-only leaf (h12a's reference to `half` made it a memory writer): 0x176AF0 keeps m_216 over the call
and, short of registers, loads it twice (`mov cx,[+216h]; movzx ebx,cx` .. `mov ax,[+216h]`), as in the game.

## 0x00175360 CRoadSeg::Step

m60x: ClearAhead for UpdateCurrentSegment 0x176290 and UpdateTarget 0x175B10. The game reads the planner's and the driver's fields again behind these calls
although ClearAhead writes nothing. The compiler barrier says that and makes no code. MATCH-only form (the original's reason is not known): without it
0x176290 0 -> 526 and 0x175B10 42 -> 140. No effect on behaviour; other compilers get the plain call.

RoadRangeClear 0x173C40 for one node, as its callers expand it (h2a: AILaneAfter 73 -> 0). SegNodeClear keeps the
ClearAhead call, SegNodeClearInline expands that too. `slot` = segment id, 0xFF = none (not clear).

`return ClearAheadSeen(g_roadSegs[slot].m_track, node, 1);`
m60x

## 0x00175190 RoadStepFind

FUNCTION: 0x00175190 (MATCH m12s, 17 -> 0: id / next read in front of the loop and again at the latch, as in AILanePoint 0x175390; VC joins the
two copies late, so the loop head gets no pad. The dead asm must not name a variable: CONV_EXPOSE(next) or (link) 33.
Attempts before: i2a, about 10,000 forms in a micro harness: 17. h5a 17 unchanged, 21 more forms. h2a 17 unchanged: SegNodeClearInline as the whole test 85 (4 loop forms). h1a 17 unchanged: next = EDI / count = ESI (game the reverse); AILaneLength's recipe (id/next at the latch, dead asm in the body) 33-64, ClearAheadInline 85, `from` before `count` 21, `n = &nodes[next]` 17; the permuter's 9 only adds a dead second use of `next`, which shows its use count decides the register; w21b (twin 0x1750C0 FollowLink, MATCH): its `while (seg)` outer loop with a pre-loop id check and the bottom reload of id/next through g_roadSegs[id].m_track->m_nodes[next] = 85 here (worse than the done-flag loop); a static inline recursive walk helper under `#pragma inline_recursion(on)` + inline_depth(2) (pragmas also around RoadStepFind) stays an out-of-line call = 214, so the recursion hypothesis cannot be tested with source-level inlining; the twin's inner ClearAhead loop is the same count/from form as ours; esc259: 91 -> 17 with ddc's body (n = &nodes[nd] row pointer, ClearAhead written out as a count/from loop with a CRoadSeg *c0 copy); left: next ESI vs count EDI swapped and a 3-byte loop-head pad before the unrotated walk (tried: from before count 21, int count 27, next loaded first 81, no n 60, do-while 17; esc291: goto top / for(;;) / goto in the if arm 74 (rotated); a tail-recursive static helper walk(n, nodes, nd, link, outSeg, outNode) stays out of line but gets the game's next=ESI/count=EDI and no outer pad: the game's outer loop may be a tail call turned jump; a __forceinline helper holding the loop did not build in tryfn --variants); earlier: original reloads g_roadSegs[id].m_track in the ClearAhead loop (keeps id*8 in EDX) and keeps next in ESI, ours keeps the track in EBP and spills id; tried: ClearAhead call, expanded ClearAhead, nodes cached vs reloaded, for(;;) vs while, CONV_STACK all params; r3b: no tn local (g_roadSegs[id].m_track-> at each use) and a CRoadSeg *s local: 66/67 diff lines vs 58 now; esc171: the outer walk as a done-flag loop is unrotated like the game, 123 -> 91 (esc164 do-while same 91; ClearAhead as a call 140; failure as done=true 91; tn local 93; no CONV_STACK 93-103); esc580: a recursive walk helper (forceinline or inline) 110, a goto loop 74, count/next declared at function scope 17, `unsigned count` 27, from before count 21, permuter 600 s 17)
Follows `link` from `node` of `seg` through successive segments while the node reached is
clear (CRoadTrack::ClearAhead(next, 1)); outSeg/outNode get the last clear segment and node
(0xFF / 0xFFFF when there is none).

`while (SegNodeClearInline(id, next)) {`
n1x: plain; the dead asm of m12s made this function a memory writer for its callers

## 0x001752A0 RoadFind

FUNCTION: 0x001752a0
From `node` of `seg`, follows link `link` road to road until the node reached is a stop (forwards: kind 4 or 5;
backwards: kind 5 with no further link); reports the segment id and node. No link: the start itself.
(f22a: seg=EAX, node=DX with the four others on the stack comes from the body, not from a pin: `node` is never
reassigned (the walk has its own cursor `next`, initialised from it and used for the first test) and the track's
node array is re-read at each use. With `node = next` in the loop the word param stayed on the stack and link
arrived in ESI (regs edx/esi, score 76-118); an `unsigned int n = node` cursor next to `next`: 96.)

`unsigned short *cursor = &next;`
h10a: as in ClearAhead: the callers (0x15F5E0) re-read memory after the call

## 0x00174A90 CRoadSeg::Span

FUNCTION: 0x00174a90
(esc89: the jns/jmp layout of the first node read comes from an inlined helper with an early `return 0.0f`
(RoadNodeEnd); the XMM numbering came from one result variable assigned in both arms, single return)

## 0x001787D0 CAIPlanner::UpdateDriftFlag

FUNCTION: 0x001787d0
(formerly not matching: the zero in EDX (xor edx,edx; cmp ecx,edx; mov [eax+0x212],dl) comes from four guard
clauses each with its own `= false` store: zero stores are counted before tail merging (esc50 rule))

## 0x00178250 __declspec

FUNCTION: 0x00178250
(formerly not matching: formerly not matching: 4-line schedule diff, original loads the last CVec4 dword (mov edx,[edx+0xc]) before push edi, ours after; tried: seg-first, node temp, float temp; permuter candidate)
esc519: `extern inline` (esc514/esc516): 0x1712E0 and 0x178100 spill XMM values across it (a COMDAT).

## 0x001785C0 RoadLaneCheck

FUNCTION: 0x001785c0
4 = no route; otherwise whether the lanes from..to on a slot's track are side by side.
j1a: the planner comes first (it is a planner member in all but name): the callers then work out the slot's node
address before they push the planner, as the game does at 0x177E28 (0x177B90 37 -> 25).

Both failures jump to one shared return block (esc23 'Block layout': goto keeps it a single
block placed after the last test; two `return 4;` get shrink-wrapped apart, `||` puts it last).

## 0x00174F70 RoadAdvanceNode

FUNCTION: 0x00174f70
Moves *node by delta along this segment (wrapping on a loop); off the end it steps to a
neighbouring segment (link 0, then 1) and returns it.
esc24: `n` declared after the early returns stays in CX until the &n store; the wrap re-reads
seg->m_track (the `mov ecx,edx` copy); the nested `if (!r) return 0;` keeps the second test.
esc256: node is declared before delta: the one game call site (0x1757CE) sets DL before EDI (R9).

## 0x00174EE0 CRoadSeg::AdvanceNode

FUNCTION: 0x00174ee0 ?AdvanceNode@CRoadSeg@@QAEPAU1@PAGC@Z
Moves *node by delta along this segment (wrapping on a loop); off the end of a non-looped
track it steps onto the first reachable neighbour (link 0, then 1). Returns the segment.
Same shape as RoadAdvanceNode 0x174F70 (esc24), with the link-0 step expanded.

## 0x00175020 CRoadSeg::StepLink

FUNCTION: 0x00175020 ?StepLink@CRoadSeg@@QAEPAU1@HPAG@Z
Steps along link 0/1 to the neighbouring segment if its first node ahead is not blocked.
esc24: re-reading m_track->m_nodes (no `nodes` local) gives this=ECX/link=EAX; the
RoadNextOnLink-shaped null result and one shared `return 0` give the entry pushes; the
ClearAhead(next, 1) expansion declares its count before its cursor (ESI=count, EDX=cursor).

## 0x00178520 RoadLaneState

FUNCTION: 0x00178520 ?RoadLaneState@@YGIPAUCAIPlanner@@PAUCRoadSeg@@G@Z
(esc295: declared pl first, unpinned __stdcall: LTCG still homes seg=ECX, pl=EDX, node on the stack, ret 4 (MATCH
kept), and the caller 0x178B80 now sets ECX (seg) before EDX (pl) as the game does (esc293: right to left in
declaration order); the explicit __fastcall (seg, pl) set EDX first.
esc247: seg=ECX, pl=EDX, node on the stack, ret 4 is plain __fastcall; as the member CRoadSeg::LaneState
`this` went to the stack and node to ECX, every body form tried kept that; airoad.h's member declaration is unused now.)
Lane state of node `node` on this segment for the planner: 4 = blocked, 1 = lane free, 4/1
from the planner's side flags otherwise.

p565: UpdateCurrentSegment is harness-visible again (the driver calls it). UpdateTarget below cost UpdateRoadDistance
0x178190 its match (this=EBX -> stack) until esc58 called 0x176AF0 through a forceinline wrapper (esc44).
The segment reached from node `n` of `s` along link `link` (0 / 1), or 0 at the end of the track.

Two equal arms: no instruction and no change of meaning, it only moves the EAX / ECX / EDX rotation at that place (m5s).

## 0x00176290 UpdateCurrentSegment

m60x (m54x's find): 0x173CB0 has a fifth parameter that it never reads (the planner's +0x290); with it four of the five equal arms are gone.
The last one, on road.m_seg in the bit-8 arm, is still needed for the MATCH (9 without it, 136-172 with the segment in `s`).
m9s 91 -> MATCH (about 95 builds more): m5s's five equal arms and `unsigned short dnode` (each still needed), HopAlongLink reads the slot
BEFORE the node index (plain C++, 13 -> 2), and slot1 gets an early dead assignment (2 -> 0). The notes below are older.
m5s: 16 reached (59 builds), not used because it needs equal-arm conditionals (`pl ? X : X`, no change of behaviour) and is
not 0. On top of the code below: `const CRoadNode &nd1 = (pl ? road.m_seg : road.m_seg)->m_track->m_nodes[0];` in the bit-4 arm;
`pl ? &road.m_290 : &road.m_290` as the third argument of the first two FindClosest calls (&carPos), of the bit-4 arm's last
one and of the bit-8 arm's last one; `unsigned short dnode` for `int dnode` (61 -> 24 on top of the arms, by itself worse).
Left at 16: the two bool stores at 0x176361 / 0x176365 exchanged (arms on either SegNodeClear call: no change), HopAlongLink's row address
(game `lea edx,[eax+ecx]` for link 0, [ecx+eax] for link 1; equal arms on the slot or the next read 17, both 44).
m7s (45 more builds): 13 with `unsigned char z = ..m_seg[link]; int slot = z ? z : z;` in HopAlongLink on top (link 0's row then gets its
own register, ESI for EDX). slot0 / slot1 read in the order 0, 1 fixes the two stores but turns the two reloads behind each call (18).
FUNCTION: 0x00176290 UpdateCurrentSegment (older notes: m5s 100 -> 91: the bit-8 arm's last position passed directly; k1a 117 -> 100 (~600 generated forms): one `next` variable for the links
of both end-of-track arms, the segment stored before the node in both, slot1 read before slot0. Left: `xor ecx,ecx; mov cx` for the
driver's node (an unsigned short dnode gives it, but moves the code after it by three bytes: 110), the hop row's pointer
(`lea edx,[eax+ecx]`), the end-of-track slots, a register rotation at the last two FindClosest calls; `pos` in the bit-4
arm through CCarEntity::GetPosition 564; FindClosest through a wrapper (4 forms) changes nothing; j1a 322 -> 117 from the branch targets: four arms on both flags, each end-of-track arm with its own flag; i4a 331 -> 322 (1,515 climbed forms): the track's
last-node compare reads the node member, `at` after it, the link-0 fields through the full path. i2a 370 -> 331 (176 climbed forms): the hop helper reads
next before slot, both through the full path, and the latch through a node reference; c.Dot(right). Older: h11a no change, 94 climbed forms; h10a 624 -> 370: ClearAhead 0x173C60 now counts as writing memory
(the game reads the driver's segment and node again after it), the planner through the SPlannerRoad view, FindClosest
called in each arm, the lane centre as by-value Vec4Add / Vec4Sub, the hop's slot an int read through a row pointer, the
end-of-track rows read again for link 1. Left: the game keeps pl in EBX through both hop loops with the slot as a dword in
[esp+0x10], ours has the slot in EBX and reads pl again from [ebp+8]; `c` and `right` have crossed slots; 385 further
forms of the hop loops (slot / next types, one shared hop tail, index from the byte or the dword) 384 at best. h2a 733 -> 624: the slot tests as the inlined RoadRangeClear (SegNodeClear, 682), the lane hop's `next` a dword read through the segment (624; 24 forms of the hop tried: next / slot as byte / word / dword, row reference, track local, test spelled out: 673-782). w32c 1145 -> 733 (mnemonic skeleton diff 328 -> 149): the driver's segment/node read fresh at each use (DriverRoadSeg/Node, no locals), the link slots kept as bytes (`slot != 0xFF && g_roadSegs[slot].m_track->ClearAhead(next, 1)`, the pointer only where stored), clear0 left unset like the game, ONE FindClosest call after the arms (`find` flag), the lane hop = HopAlongLink twice (`if (!Hop(0)) Hop(1)`), end-of-track arms as `if (node == last) {..} else node++` / `node == 0 ... else node--`; left: the game homes pl in EBX (ours EDI, `&node` ESI, dseg EBX), so ~80 regalloc rows and the [ebp+8] reloads; the hop walks' register use; earlier note: harness-visible draft from the disassembly (mvploop50, p556); ret 4, planner on the stack; not tuned; esc148 1227 -> 1169: the lane hop's node test is the whole ClearAheadInline(track, next, 1) loop, as the game expands it at 0x1765A0/0x176651)
CB3AITarget::UpdateCurrentSegment. Keeps the planner's segment/node (+0x1D4/+0x1D8) on the car:
- no node yet: the driver's segment/node if clear, else the clear neighbour along link 0/1 (both clear: the
  side of the lane centre the driver is on), else the nearest drivable segment (0x173CB0);
- when the lanes beside the node are not side by side (0x178310), hop to the first linked segment whose lane
  check (0x1785C0) fails, along link 0 then link 1;
- then KeyNodeFlags 0x174050 against the car position steps the node +1 (bit 4) or -1 (bit 8), wrapping on a
  looped track and handing over to the linked segment (or the nearest one) at the ends.
The end-of-track arms' flag [esp+0xf] ("the link-0 hop was taken") is only ever set to true: the original declares it
without a value, so when link 0 is not clear it reads stack garbage and may skip link 1. HOPPED_FLAG keeps that for the
matching build and starts it at false everywhere else (j1a: this flag and the four `clear0 && !clear1` arms, 322 -> 117).
Always returns true. __stdcall: the game pops the planner itself (ret 4; esc460, the caller 0x175B10 has no
add esp after the call).

`if (ClearAheadSeen(dseg->m_track, dnode, 1)) {`
m60x

`unsigned char slot1 = 0;`
m9s: assigned here only to number it first: the game stores slot0 first

`unsigned short next;`
k1a: one variable for every link's node (117 -> 100 with the two orders)

The returned position is passed directly, as in the game (m5s: a local `pos` 100, this 91).

esc58 (esc44 recipe): UpdateTarget's CVec4 locals make it a 16-class caller; calling 0x176AF0 directly from its
body re-homes UpdateRoadDistance 0x178190's EBX `this` (two levels down) on the stack. The game keeps EBX.

esc210: the same for CalculateSplineVectors 0x178E10 (this=EBX in the game): called straight from this
16-class body its EBX `this` went to the stack once AILaneLerp 0x178AD0 lost its CONV_STACKs.

The second try (link 1): the game reads the planner's node and segment again (0x175C1E). MATCH-only form (m65x): without the
compiler barrier the node stays in DX from the first walk (0 -> 162). It makes no code and has no effect on behaviour.

The same walk, given up at the first segment whose node reached is not clear ahead.
`next` is the caller's (m2s: 54 -> 42): one variable for both clear walks. With a local in each, its stack slot had
fewer references than dseg's and the two slots were exchanged. It must be 16 bits wide (int / unsigned: 79).

`const CRoadNode *nd = road.m_seg->Node(road.m_node);`
in front of `end` (m65x: 54 behind it, the index is scaled after the segment)

## 0x00175B10 CAIPlanner::UpdateTarget

FUNCTION: 0x00175b10 ?UpdateTarget@CAIPlanner@@QAEXXZ
MATCH m65x (42 -> 0 after ~7,000 forms by a dozen batches), without the two volatile reads. What it took:
1. The compare reads BOTH sides in place, `road.m_seg != drv->m_seg`, and dseg is read behind it: a compare of two memory operands loads the left one
   (0x175B51); the right one's load is shared with dseg's. With dseg in a local in front the compare folds to `cmp [ebx+1D4h],esi`.
2. The planner's position as members of one object (`road`), not through reference locals (`CRoadSeg *&seg`): both arms of 0x175BC4 then begin with
   the node, which VC moves in front of the jump, and every walk scales the index before it loads the segment.
3. Re-sync: the segment is stored before m_driver is read.
From before, still needed: `next` belongs to both clear walks, slot1 is read before n1, the range test is an inlined helper.
CB3AITarget::Update. Keeps the planner's target segment/node (+0x1D4/+0x1D8) in step with the driver's road
position (driver+0x18C4/+0x18C8/+0x18CA), advances the lane-change state m_1f8 (0 -> 1 -> 2 -> 4) when the car
passes the lane nodes m_214/m_216/m_218 (or is close to / level with its target point), and refreshes the
target offset (+0x280), distance (+0x1E0), brake distance, spline vectors and behaviour.
mvploop50: the round-16 draft replaced UpdateCurrentSegment 0x176290 with "first node only", so the node never
followed the car (rivals steered at a point behind them from GO). Both 0x176290 and the re-sync are drafted now.

## 0x00175390 AILanePoint

FUNCTION: 0x00175390 ?AILanePoint@@YGXPAUCAISegHolder@@GHPAUCVec4@@@Z (MATCH h1a, 73 -> 0)
h1a: id/next read in front of the loop and again at the latch (not once at the head), a segment walker with the
track read through it at each use (same recipe as AILaneLength 0x1742F0).
(Attempts before h1a, for the record: f43c 108 -> 73:the loop variable is the SEGMENT, the `lane` parameter reassigned after the ClearAhead test (`lane = &g_roadSegs[id]`) with the track read through it at every use (no `t` local): the game's three separate `[ecx+4]` loads at entry, the m_track reload after the ClearAhead loop and the one in each arm (`mov edx,[edx+0x60ea30]; mov ecx,[edx+8]`) all come out; the assignment before the ClearAhead call 118, after the arms (arms through g_roadSegs[id]) 127, a separate CRoadSeg local 118, a `nodes` pointer variable (before the loop + end of body / in each arm) 95-98 (the entry m_track loads are CSE'd), the same with no lane assignment 151. Left (73): the game's loop is unrotated with the latch (link reload, pt store, nodes load) duplicated into both arms, each ending `jmp` to the head BEHIND its nodes load; ours rotates (head test duplicated at the bottom, pt carried in EDI on the entry path, pt/next slots 0x14/0x18 swapped). Same code (73): continue in the first arm, do-while(true) / while(true), the link read duplicated (`while (id != 0xFF && Clear..) {..; id = ..; next = ..;}`), declaration orders of node/pt/link, CONV_EXPOSE / CONV_STACK on pt, a `pts` local before the side test, `node = next` in each arm; esc164's `do {..} while (id != 0xFF)` and the done-flag walk are unrotated with a jmp per arm but keep `&lane->m_track` as the loop pointer and next as a dword (107; with a nodes variable 110-140); next read before id 139, the lane assignment inside each arm 88; the walk through a forceinline copy of CRoadSeg::StepLink 0x175020's body (`s = Step(lane, link, &node); if (!s) break; lane = s;`, node or a copy passed by address, the ClearAhead part written out or through ClearAheadInline) 109-129: unrotated, but with a pointer null test and `lea` the game does not have; both exits as `*out = ..; return;` inside the loop 114 (still rotated). Older: (match_m12: harness score 189 -> 108) entry, link/pt slots and the expanded ClearAhead loop match; left: the game keeps `next` in a word stack slot ([esp+0x14]) and reloads g_roadSegs[id].m_track after the ClearAhead loop (EBX there), ours keeps next in EBX and the track in EDX, and rotates the loop (duplicated head); tried (m12): track/nodes/segment loop variable, next/id at function scope, writing next into seg/node directly, RoadNextOnLink(&n, s, link) call (worse), the ClearAhead member call (worse). Earlier: SLaneEdge helper, clear flag; esc171: done-flag walk (with the track or a nodes pointer, failure as break or done=true) and esc164's do-while are unrotated like the game but flip the parameter homes to lane=EAX/seg=ECX (game ECX/AX): 108 -> 111; kept the for(;;); esc506: the game's reloads of lane->m_track in each arm look like pt/link being aliased memory, but address-taking them in dead code changes nothing and volatile pointers to them give 128)
The road point at a node's left (side == 1) or right edge, after following the node's link
(side == 1: link 0, else link 1) through successive segments while the node reached is clear.
seg=EAX (node), lane=ECX (the segment), side and out on the stack; declared (lane, seg) as the call
sites set them up (mvploop75: this was also declared as AILanePointAt, which the MVP link left a trap).

`while (SegNodeClearInline(id, next)) {`
n1x: the helper in the test keeps the walk top-tested, as in the game; no dead asm

## 0x001754B0 AILaneOffset

The lane's three edge points (current, middle, far) on the side the lane step picked (1 = left, 2 = right).
k1a: the side and the first node are parameters: after the lane step the game tests its own copies (0x177075, 0x1770A6).

The planner's current road segment (m34x). TODO(header): CAIPlanner's +0x1D4 as a member.

## 0x00176AF0 CAIPlanner::CalculateNextTargetPosition

m49x 60 -> 6 (68 builds), all plain C++: IsBefore 0x174A50 is a read-only leaf again (the word load in the first test, the reload of
m_216, one `push 0`, one `mov eax,ebp`), each path ends with its own copy of ApplyLaneChoice + distance (they merge, but the copy
behind the first part comes earlier in the EAX / ECX / EDX rotation, tools/scratchorder.py), and the byte at +0x212 is addressed
through `this` (its stores no longer depend on the others). Left: `movzx eax,[+1D8h]` one row early in the first hop loop. Cause known
(tools/schedorder.py): RoadLaneCheck must not count as a memory writer either. With a plain ClearAhead 0x173C60 this function is at 0,
but UpdateCurrentSegment 0x176290 (0 -> 526) and UpdateTarget 0x175B10 (42 -> 140) are fitted to the writer. Without that change: the
CONV_STACKs of RoadLaneCheck / this dropped, or the node / track read through volatile, 6; the node's row through volatile 49.
m60x (6 -> MATCH): exactly that. RoadLaneCheck is a reader because ClearAhead is plain again, and its two direct callers keep their reads (ClearAheadSeen).
FUNCTION: 0x00176af0
(history: m34x 68 -> 60: the fields as members instead of reference locals (24 builds); m7s 74 -> 68; k2a 76 -> 74 (~200 forms of the first test, the first two exits, the half-way start and the
result block): m_node218 stored before m_216; exits through one inline setter that also applies the choice 76-79 (212-239 with
UpdateRoadDistanceInl); k1a 97 -> 76 (~1,570 generated forms): LaneEdgeSetup takes the side and the first node as parameters
(the game tests and passes its own copies after the lane step), m_214 stored after the three floats, the last lane choice and the
road step as inline setters. All six choices through ChooseLaneNode 130. h15a 134 -> 97: `n` first and the track read through the segment in the arms (134 -> 116: no track
local), the step results stored in AILaneStep's parameter order. Left: the +0x216 word load before its zero-extension in the
first test (no form of SegIsBefore's arguments or of a local moves it), `mov eax,ebp` places, the result block's schedule (a climb over
its order broke off early, so that search is not exhausted). h12a 283 -> 134 (~400 climbed forms): the lane step is two whole AILaneStep calls in an if / else
(VC hoists the ten shared pushes and tail-merges: the ternary that no other form put behind them), the last two exits expand
UpdateRoadDistance (UpdateRoadDistanceInl), LaneEdgeSetup stores the three sides as constants at the end of each arm, IsBefore
writes through a reference to its local (callers re-read memory), `road` / `first` locals for the three tests. Left: +0x216 is
loaded as a word before its zero-extension, `mov eax,ebp` in front of some store groups, i / j byte slots exchanged, startNode slot.
h8a 311 -> 277: BUG fixed: the lane step ahead is tested against its FIRST node
(`seg->IsBefore(ahead, a)`, 0x176F8F: ESI = [esp+0x20], later stored to +0x214), ours tested b (301); the +0x216 test is
IsBefore expanded (SegIsBefore, 294 -> 284); `side` set before the middle edge point (277). No change: declaration order
and names of the ten step results (the game has j in [esp+0x13] and i in [esp+0x38], ours the reverse), store order of the
result block (338 in the game's emitted order), two AILaneStep calls 328 / through a helper 274-415, the node ternary as an
address or a reference helper 275. Left: that ternary still in front of the ten pushes. Older: f42n 373 -> 311 (stmtsweep: `m_1fc = h` after `m_260[0] = -1`; a further sweep: m_214 = a after 13 positions 306, m_1f3 / m_node218 earlier 309 / 310, not landed: the game stores 0x214 second after 0x1f4); w49j 486 -> 373: (1) the three `-1` byte stores and three `-1` word stores of the slot reset alternate per index (m_260[0], m_264[0], m_260[1], ..): 473 -> 431 -> 404 (both copies); (2) startNode (`int startNode = (unsigned short)m_node`) and `int ahead = (unsigned short)n` are dword locals zero-extended once (the game spills `movzx eax,..; mov [esp+..],eax` and has `movzx esi,ax` at the join): 486 -> 473, 404 -> 400; (3) `unsigned short first = m_214` read once before IsBefore and stored to chosen (the game reuses SI): 400 -> 373; the header `unsigned short node` of AILaneStep is RIGHT (an int parameter gives 476 but 0x1771D0 MATCH -> 50: the caller then needs movzx instead of `xor ecx,ecx; mov cx,[..]`, and AILaneStep 105 -> 133; the callee reads it with `movzx edx, word ptr [ebp+0x10]`); tried w49j, no change: the node ternary as an `unsigned short` / `int` local before the call, a static __forceinline helper returning the ternary / if-return (ushort or `(unsigned short)` int: movzx instead of mov ax, same count), plain `m_216 : m_2a6`; `side` as a variable passed to the second CalculateNearEdgePosition 404 -> 409; left: the node ternary still evaluated BEFORE the nine pointer pushes (the game: after them, each arm `xor eax,eax; mov ax,..`), m_count loaded before the m_loops test (the game loads it per arm), the game's neg-arm layout; older w49e (no change, 486): the AILaneStep node argument `g_pickupState[6] > 0 ? (ushort)m_216 : (ushort)m_2a6` is evaluated AFTER the nine pointer pushes in the game (the compare is hoisted above them by the scheduler, the arms sit between `lea`/`push` pairs, each arm `xor eax,eax; mov ax,[..]`), ours evaluates it first and loads `mov ax,[..]` without the xor (the header's `unsigned short node` parameter lets VC drop the zero-extension: an int parameter in include/ai/aiplanner.h is the likely lever, not editable here); the loop-arm test as `if (diff < 0) { if (-half > diff) .. } else if (half > diff)` compiles to the identical 486 (VC canonicalises it; the game's `jl neg-arm; cmp; jge; jmp` layout with the neg block placed after the body is not reached by source order); older: w32c 770 -> 486 (skeleton diff 252 -> 105): the StepLanes arm FIRST (`if (m_1fc != 0 && m_1fc != 1)`, the lane-step state machine is its else) with both walks as `do { check; if (&4) goto ..; advance } while (!StepLanes())` (a `for (;;)` was loop-rotated: the check block duplicated), the order check as direct tests (no `bool check`: it made a setge), the two IsBefore arms each with their own ApplyLaneChoice/UpdateRoadDistance/return, `switch (state)` {1: break; 2: ..; default: return} (the game's dec/je/dec/jne); left: the ternary lane-node argument of AILaneStep is evaluated before the argument pushes (the game pushes the later args first and branches in the middle), zero-extend `xor eax,eax; mov ax,[..]` loads, regalloc. Earlier: first draft: structure follows the original (two link-walking loops, edge set-up for both sides, then the lane step and the order checks); not diffed in detail; AILaneStep's 16-bit out values are modelled as separate variables where the original reads them as dwords; tried: nothing beyond the first compile; esc284: `state = 2` before the m_210 word copy at apply_node218 (esc281 rule 1), 776 -> 770)
Moves the planner's target on to the next lane step and chooses between the node slots.

m34x: the segment, the state (m_1f8) and the chosen node (m_node210) are used as members, all three; reference locals
for any of them make the later stores depend on each other (68). m49x: the same for the byte at +0x212 (m_212).

`ChooseLaneNode(this, 2, m_node218);`
k1a: the node is loaded before the state is stored (97 -> 91)

`ApplyLaneChoice();`
m49x: every path has its own copy of the end

m7s: the order of the loads' registers in the game (DX, AX, ECX, EDX, AL, CL), not of its stores

## 0x001771D0 CAIPlanner::StepLanes

w49j: StepLanes MATCHes only with AILaneStep's `unsigned short node` (the pushed node is `xor ecx,ecx; mov cx,[this+0x1D8]`;
an int parameter makes it `movzx ecx,word ptr`: 0 -> 50), so the header type is the game's.
FUNCTION: 0x001771d0
Steps the planner's lane state: from its lane-following node (+0x210) or, when that is unset,
from the planner's node (+0x1D8). The two calls differ only in that argument.

Node `x` moved within the track: wrapped on a loop, else clamped to the range.
h3s: the track is read from the segment at each use (a track parameter: AILaneStep 21 -> 54).

Moves a node `delta` along the segment's track (wrapping on a loop, clamped otherwise).
h3s: two returns, not one reassigned node (AILaneStep 0x1772A0 84 -> 54: the game's xor + 16-bit load of the node).

## 0x001772A0 AILaneStep

FUNCTION: 0x001772a0 (h5a MATCH, 13 -> 0: `*i = 0` in the second loop's first arm and once after the nested st == 1
test (13 -> 1: the arms' stores are merged but each pointer load has taken a scratch register); a local copy of `seg`
for the two LaneStepNode calls (1 -> 0: `lea eax,[edx+esi]`). h3s 105 -> 13: no CONV_STACK(out) in CRoadSeg::Point 0x174740, so p0 / p1 do not escape
(84, slots as in the game); LaneStepNode with two returns (54); LaneWrapNode reads seg->m_track at each use (21); one
named `short step` for both calls (13). Left: `lea eax,[edx+esi]` operand order in the first wrap, and one scratch
register of rotation from the second loop's `*g = 2` arm on. No help: count + x / delta + node, a count or sum local,
`*i = 0` also in that loop's first arm (20) or in every arm (63), p1 before p0. History: h1a 105 unchanged: *a / *c through an exposed unsigned short local (h1c rule 9) 128-150, the step written in place 157-166; w22b 122 -> 105: ONE `CVec4 p0, p1` pair at function scope for both arms' angle tail
(the macro's block-scoped pair gave each arm other slots, so the compiler could not cross-jump the second Normalise;
declaration order p1,p0 same 105); left: the slot order (ours p0 > p1 > sqrt scratch, game scratch > p0 > p1: the
game's scratch float sits highest, the same as the block-scoped pair gave in arm 1), the 16-bit loads below;
esc543 135 -> 122: the node read as a `short` (LaneStepNode's param; same as
`short na = *a;`) gives the game's 16-bit `mov dx,[ebx]` and no movzx at the join (ushort: 139, int result: 135);
left: the xor before each 16-bit load, `test cx,cx` placement, the angle tail's cross-jump. esc413 177 -> 135: each node is stored ONCE after its `if (back)` (game: the
false arm jumps straight to `mov [ebx],dx`, 177 -> 146); `unsigned short total` gives the per-arm
`xor ecx,ecx; mov cx,ax` (139); na/nc as int zero-extended loads (135; the game still re-extends with movzx at the
add and loads with xor+mov16, ours movzx + an extra movzx at the join); tried esc413: base local + add after the
join (156), ternary stores (139, same as if), LaneWrapNode returning int (140). Left: the xor+mov16 loads of *a/*c,
regalloc, and the second Normalise is not cross-jumped into the shared tail (ours jumps 0x2A later).
Earlier: (esc247 252 -> 177: second loop's dist reads m_c (+4) not m_node, total = extra + base in each arm; left: the game zero-extends extra with `xor ecx,ecx; mov cx,ax` per arm and loads *a (`xor edx,edx; mov dx,[ebx]`) before the `if (back)` test, ours movzx and sinks the load; tried (esc247): int/unsigned extra with the add after the join (185), per-arm ushort extra local (177). Earlier: loops, Clamp/idiv wrap and the Point/Normalise/Dot tail match; the corner-distance block differs: original keeps (ushort)ftol in ECX via `xor ecx,ecx; mov cx,ax` in each arm with the base in EAX, a=EBX, seg=EDI, self=ESI and *a/*c loaded into DX/AX before the test, ours has self in EDI, total in ESI/EDI and extends after the join; tried: ushort extra, base+extra order, loading *a/*c into locals first, split mulss; permuter candidate)
Looks the segment up in the lane table, from the planner's node onward: the first entry ahead
gives the lane state; the nodes are then moved by the corner distance (more when drifting).

cross-jumps the shared Normalise code, 122 -> 105 (w22b); the slots
come out p0 > p1 > temp, the game has temp > p0 > p1)

`v = v * 0.00666666683f;`
1/150 (0x3BDA740E at 0x3B1B60; esc208: was 0.00666667f)

`const CRoadSeg *road = seg;`
a local, not the parameter: operand order of the wrap's sum (h5a: 1 -> 0)

`int dist = LANE_TABLE[k].m_c - node;`
esc247: +4 (`movzx eax,[esi-4]` at 0x1776B0), not m_node

`*i = 0;`
written in both arms of the outer test (h5a: 13 -> 1)

0x178B80 (defined below). f37d: a free function declared (at, v, node, unk, out): the three register
parameters arrive node=EAX, v=ECX, at=EDX (the last-declared takes EAX here) and the caller sets them up
right to left as the game does.

f37d: the call to 0x178B80 goes through an inline with no vector of its own. A direct call from a function
whose own frame is aligned leaves the callee two scratch-register parameters (R11); the edge that counts is the
pre-inlining caller, so the wrapper keeps all three.

The point `t` (a fraction of the flat link length) along link `node`; a degenerate link gives its end point.
The same sum as CAILaneView::PointAlong (0x1781C0) plus the degenerate arm. Defined under inline_depth(0): the
game calls CVec4::Normalise (0x11640) and SegLength out of line here, and the depth travels with the body
into AILaneLerp (esc548: the same body at the normal depth scored 35).

## 0x00178AD0 AILaneLerp

FUNCTION: 0x00178ad0 (f37d MATCH, 11 -> 0: the body is two inlines, LanePointAt and the LaneAfter wrapper, with ONE After call after the if/else, and 0x178B80 is the free AILaneAfter declared (at, v, node, unk, out). Root cause: R11 at this function's own aligned frame, lifted by the wrapper (the esc44 lever; esc574's "R11 counterexample" moved the vectors, not the call), then the register roles by declaration order. History: w21b: twin 0x1781C0 (PointAlong) shares only the then-arm (no else arm, no After call, `this` is a member), nothing to port; the remaining 11 is the After call set-up (game node=EAX this=ECX at=EDX, ours this pushed) = After's convention, see below; esc210 59 -> 11: declaration (unk, v, node, out, t) (register params after v, so node/out get EDI/ESI and v stays a stack arg; t last keeps the caller's lanes-first set-up), no CONV_STACKs, g_pickupState[4] re-read per use, 0x178B80 a CAILaneView member; left: the else-arm table load registers and the After call set-up, because our After 0x178B80 still takes this on the stack/node=ECX/at=EAX (game this=ECX, node=EAX, at=EDX); earlier tries: param order x2, CONV_STACK on the stack args, out stored/call in each arm; hk3_21: table local `tbl` for both arms 59->82 worse, pointer-form else arm 11, ushort/int index copy in else 11, else-only table local 11; suspect: After 0x178B80 convention in the driver (stand-in AILaneAfter, not a member with this=ECX/node=EAX/at=EDX), so the call set-up (extra push ebx, esi/edi swap) is not this function's body; esc574: the game's AILaneLerp is itself aligned (`and esp,-16`) yet After keeps three register params, so R11 is not what limits ours: moving every vector (a, d, m and both out stores) into depth-0 forceinline helpers left identical code (After still regs[eax ecx] + this on the stack); permuter 600 s mix 11; best score 11)
The point `t` (a fraction of the flat link length) along link `node` of a lane view, written to
*out; then handed on to 0x178B80.

esc548: the game calls CVec4::Normalise (0x11640) and SegLength out of line in Distance; only these forwarding
wrappers sit under inline_depth(0), so CVec4::Dot expands in the function body.

## 0x00175930 __declspec

FUNCTION: 0x00175930
esc657: MATCH with one result variable for both arms (`r = dot - f; r = r / (len - f * 2); else r = 0.5f;
return r;`): the value that crosses the if/else join is allocated before the parameter f, so it takes XMM3 and
f XMM4 (two `return` expressions gave f XMM3). History (esc565: re-measured 7, xmmclobber agrees for both callees, 600 s permuter 7; esc210 15 -> 7: g_pickupState[4] re-read per use (no pts local) gives the game's a=AX and late base load; left: f lives in XMM4/dot-f in XMM3, ours swapped (pure tie); tried (esc210): 2.0f*f, f+f, f-f, num/den/len/f2 locals, r /= den, f copy, -f + dot, a/b locals (22), l re-read (31); earlier: compare order, dot -= f, named rel CVec4, forceinline helpers; esc548: CVec4::Dot inlined (Normalise/SegLength wrappers, no function-wide depth 0): identical code, 7; best score 7)
How far `pos` is along link `node`'s flat direction, between `f` from either end, as a
fraction of the usable length (0.5 for a degenerate link). this=EDI is a lane view.
esc519: `extern inline` (esc514/esc516): 0x178E10 spills XMM values across both its calls (a COMDAT).

`float r;`
esc657: one result variable, built in two steps (r = dot - f; r = r / ..)

## 0x00175860 CRoadSeg::DistanceTo

FUNCTION: 0x00175860 (w61c: MinF is the maths.h inline; only Normalise goes through the DistNormalise depth-0 wrapper, still 0)
Fraction (capped at 1) of the way along link `node`'s span that `pos` projects to. this=EDI.

esc210: every distance read goes through m_track again (no dist/cur local): the game's
then-arm load/sub plus dead `lea ecx,[edx+esi*8]` and the else-arm's own load.

## 0x001750C0 CRoadSeg::FollowLink

FUNCTION: 0x001750c0 ?FollowLink@CRoadSeg@@QAEPAU1@PAGH@Z
Follows `link` from *node, hopping segment to segment while the node reached is blocked
(kind 5); returns the segment where it settled (0 if the link runs out) and updates *node.
esc24: same building blocks as StepLink 0x175020 (re-read m_track chain, count before cursor,
one shared `return 0`).

## 0x00178D20 CRoadTrack::GetSplineIndices

FUNCTION: 0x00178d20 ?GetSplineIndices@CRoadTrack@@QAE_NGPAH@Z
The six spline control indices around `node` (node-1, node, node+1 .. node+4), wrapped on a
looped track or with the index clamped to the track otherwise; false when the track has fewer
than six nodes. esc24: the looped arm uses the parameter itself; an `int p = node` copy moved
node to EDI and this to EDX (original this=EAX, node=DX).

## 0x00174960 KeyAcquire

FUNCTION: 0x00174960
esc190: the 4-byte bigger frame was the alignment pad (driver calls it from an ALIGN_PROVIDER helper, as the
game's realign16 callers do); the shared `return false` block sits after KeyFind because the zero-ctx test is
an early return; Score's XMM0 return needs core/maths.h Sqrt there (sqrtf left it on x87).
Keeps a car's key (handle *hp, index *idxp) up to date for the position ctx (its first three
floats): finds a key when there is none yet, re-looks it up, and optionally scores it into *out.
False when ctx is the zero vector or the key table is empty.

## 0x00175570 KeyLookup

FUNCTION: 0x00175570 ?KeyLookup@@YIPAUCKeyHandle@@GIPAGPAUCKeyCtx@@@Z
esc585 19 -> MATCH: node read from *idx first and cur copied from it (the game's xor ebp,ebp; mov bp,[idx]; mov
edi,ebp), which alone left `from` and cur in swapped EBX/EDI (22, a pure two-variable swap); the swap went with
the per-arm `next` locals: the 1/2 arms assign cur directly (`cur = nd->m_next[0]; .. node = cur;`), so cur has
no copy partner and takes EDI. History (esc301: 22 -> 19 with cur read from *idx first and node copied from it (from now EBX as in the game); left: the *idx load lands in EDI and ESI/EDI are pushed before it (game: xor ebp,ebp; mov bp,[eax], then push esi/edi, EDI the copy stored to cur); tried: from declared first/after count/last (27), from unsigned (22), node int (59), `node = cur = *idx` (19), `cur = node = *idx` (22), *idx read twice (39), seg declared after (45); esc293: 24 -> 22 with KeyNodeFlags a CRoadSeg member; esc259: 119 -> 24 with ddc's body (for loop re-calling KeyNodeFlags in the increment, cur an unsigned short, arms index the nodes by cur, from set before node); left only from EBX vs node EDI swapped (tried: declaration orders 24-29, unsigned from 24, seg declared last 56); earlier: ops, branches and arm order match; register homes differ: the game keeps node in EBP (xor ebp,ebp; mov bp,[idx]) and reloads ctx from its stack slot for every KeyNodeFlags call, with EDI a free temp for the next node, ours keeps ctx in EBP and the node in EDI and splits the loop-entry loads; tried: next-node ushort locals per arm, CONV_STACK(idx/ctx), volatile ctx (count then moves to EBP); permuter candidate)
Walks the road from `seg` (passed as `id`) and node *idx towards the node that `ctx` is nearest (at most 0x80
steps, never reversing the direction it came from), writes that node to *idx and returns its segment.

## 0x00175A10 CAIPlanner::Start175A10

CRoadSeg::DistanceAtNode as RoadSpanBetween expands it. The low distance and the result are one variable (esc89).
m54x: it reads the track through its own `s`, so each expansion loads s->m_track again, as the game does.

## 0x00174BE0 RoadSpanBetween

FUNCTION: 0x00174be0
Track distance travelled from node b to node a (fractional nodes); a looped track adds a full lap
when b is past a.
m54x: no volatile reads of seg->m_track any more: they made this function a memory writer for its callers (0x178E10).

## 0x00176150 CAIPlanner::UpdateBrakeDistance

FUNCTION: 0x00176150 ?UpdateBrakeDistance@CAIPlanner@@QAEXXZ
esc194: the inline_depth(0) region ends above this function (MinF expands); esc210: f re-reads the
speed field in each arm (a copy local stored once before the branch scored 18).
Sets the distance the planner brakes for (+0x1D0) from the speed at +0x298 (scaled 1.02 when the flag at
+0x213 is set), plus the tuning factor times how far the car is across the node's span when no lane
change is pending; otherwise the driver's own value (+0x2408). Never more than the driver's value. this=EDI.

esc210: each arm re-reads +0x298 (the game stores f in each arm)

## 0x00174AF0 CRoadSeg::LateralOffset

FUNCTION: 0x00174af0 (w61c: MinF is the maths.h inline; only Normalise goes through the DistNormalise depth-0 wrapper, still 0)
How far along link `node` the position `pos` is, measured on the link's flat right vector from the link's
start point, capped to the link's own length. Caller 0x176204 (0x176150).

esc210: the span length re-reads m_track->m_04 at every use (no dist/dp local), as DistanceTo
0x175860: the game's then-arm dead `lea ecx,[edx+eax*8]` and separate else-arm load.

## 0x001756E0 KeyLookupSeg

FUNCTION: 0x001756e0 ?KeyLookupSeg@@YIPAUCRoadSeg@@HPAU1@PAGPAUCKeyCtx@@@Z
(matched esc293: KeyNodeFlags 0x174050 is an unpinned CRoadSeg member (this=EDX set up last, after node's ECX), not
a free __fastcall(node, seg, ctx), which sets EDX first. History: esc267 score 2: the loop's KeyNodeFlags takes `node` (the game's EBP, `mov ebp,edi` = node = cur), not cur; esc256 8 -> 2: RoadAdvanceNode 0x174F70 declared (node, delta, seg) - the game sets DL (delta) before EDI (&cur), right to left in declaration order (R9); 0x174F70 MATCH kept; left: at the KeyNodeFlags call cur is in EDI, the game's in EBP (mov ecx,ebp before mov edx,esi); esc252 118 -> 8 (ddc's form): unsigned short node/cur, a forceinline RoadAdvanceNodeInl returning seg/0 for the forward step, each branch `s = step(&cur); if (!s) break; node = cur; seg = s;`, flags re-read with cur; left: RoadAdvanceNode's `or dl,0xff` before `lea edi` and cur in EDI where the game has EBP at the KeyNodeFlags call (ddc 8 too); before: branch/call structure and ops match except two things: the game does not know seg != 0 after the in-line forward step (one shared `test eax,eax` before `from = 4`, the first StepLink success jumps past it) where ours drops the test and duplicates `mov ebx,4`, and the register homes of the 0x175570 sibling (node in EBP via xor ebp,ebp/mov bp,[idx], ctx re-read from its slot, edi = next) differ in the prologue; tried: forceinline AdvanceNode(+1) helper (test appears but node moves to memory, worse), node/cur/next variable layouts, PIN_FUNC(KeyNodeFlags); esc228 declaration orders: __fastcall (unused, seg, idx, ctx) 118, plain (idx, ctx, seg) 121, (seg, idx, ctx) 121: seg's EDX is not the declaration (the game forwards it to KeyNodeFlags' EDX and loads idx into EAX first; ours copies seg EAX->ESI before the idx load): a body cause; permuter candidate)
Same walk as KeyLookup (0x175570) but with the forward step (AdvanceNode, +1) expanded in line and
the other steps (RoadAdvanceNode -1, StepLink 0/1) called: starts at node *idx of `seg` (EDX), follows
the key flags towards the node nearest ctx (at most 0x80 steps, never reversing), writes the node to *idx
and returns the segment reached.

## 0x00178630 RoadLinkReaches

m5s (12 forms, 14 holds): equal arms on the segment, the track, the node array and the index 14-110; a block border between
the index and the node load 44-49.
m8s (17 forms, 14 holds, 14-69).
m11s (47 forms, 14 holds): `CRoadNode *ns = &tr->m_nodes[i]` with the id still read through `tr->m_nodes[i]` (31) puts the index before the loads
and gives the link-1 start its game registers; then track / nodes are one step off (ECX / EAX, game EAX / ECX) and the folded read is lost.
m12s (21 forms, 14 holds): LOOP_UNROTATED in the walks changes nothing; the index and the node read through locals, by reference or
through a segment pointer 14-38.
m17s (12 forms, 14 holds): a node pointer formed before the loads puts the index sum in front as in the game (31, or 38 with a named * 5), then the
two loads come out in front of it and the next one takes EAX for EDX; second names (equal arms) on track or index 14 or 110-116.
FUNCTION: 0x00178630 (MATCH, m37x 14 -> 0, plain C++: the walker starts at `seg` in front of id and n. VC numbers a variable at its FIRST USE, and of two
equal operand trees it computes the one with the variable met first later: the walker met before n gives the game's index in front of the
track load. Both walks then step alike. Superseded notes: i2a 30 -> 14 (about 17,000 forms in a micro harness, build/agent_i2a/m178.py): the
link-0 start through a byte offset, the link-1 walk with its own node index and link 0's walker. Left: the order of
`movzx; lea` and the two loads in the link-0 step, one scratch register at the link-1 start. Older: h12a 30, 113 forms; h5a 30 unchanged, hill climb of 308 variants. h2a 30 unchanged: 19 more forms (the link reads as full paths or through a Node() accessor 49, the second walk carrying a node pointer 65, a byte offset 46, a start-node local or SegNodeClearInline in either walk 30). h1a 65 -> 30: link-1 id/n read in front of the loop and again at the latch (36), each latch through a named index taken before the node array (30); left: the game forms the index before it loads the track (`movzx; lea; mov eax,[ecx+4]; mov ecx,[eax+8]`), ours after, the link-1 start's seg/track/nodes temps EDX/EAX/EDX, `[edx+ecx+4]` operand order; tried ~60 forms: AILaneLength's recipe (CONV_EXPOSE(n) in the walk 85, no index local 49), node exposed 53, a Node() accessor 49, link-0 as for/while 85, a permuter 21 uses a sign-extended `char` index (wrong); f43g 120 -> 65: CONV_EXPOSE(count) instead of the dead CONV_STACK(count) pin: a really exposed variable's store in the loop (`--count`) kills every indirect load, so seg->m_track is no longer hoisted / shared: the game's re-reads through seg at the link-1 start and at the step, nodes in [esp+0x14], the node offset in [esp+0x10] and the split latch (`jbe exit; mov edx,[esp+0x14]; jmp head`) all come out (72); the link-0 step reads the id indexed through a `ns` nodes local before the pointer is formed (65). Left: the walker `&g_roadSegs[id]` is built in ESI in place (game: `lea ecx,[esi+..]`, a new register) in both walks, the link-1 walk keeps nd in EAX / id in BL / n spilled (game ECX / AL / BX), `[ecx+edx+4]` operand order at the link-0 start. Tried with count exposed: one walker variable for both walks set from seg (73), node exposed too (82), target exposed (65, same code), the walker assigned before the ClearAhead test in either walk (80-104), no `s` local (66), n read after the 0xFF test (82), `nodes + node`, declaration orders (65). Without any pin seg arrives in EAX (ret 0xc: wrong convention, 74). Older: right ops and result but different structure: the game is one loop over the nodes with the link-0 walk and the link-1 walk sharing the node-pointer state (ecx=nodes+node*10, al=[+4]/[+5], bx=[+6]/[+8]), ClearAhead(.,1) expanded in both walks (counter in DX), blocked link-0 falls into the link-1 start, blocked link-1 returns 0, success steps the node (wrap on loops) and decrements count; ours has the same logic as two nested walks with stack args pinned; tried: ClearAhead call vs forceinline copy, CONV_STACK on all four args; esc171: both walks as done-flag loops with &g_roadSegs[id] after the ClearAhead test, found = goto step: 193 -> 157, the link-0 walk now has the game's shape; the link-1 walk keeps its flag in a stack byte (a separate flag 157, esc164 do-while 302, id/n loaded at the latch 316); esc408 157 -> 125: the link-0 walk as a plain `while (id != 0xFF)` with break, the link-1 walk as for(;;) returning false on 0xFF/blocked, `nodes = seg->m_track->m_nodes` hoisted above the loop (the game's [esp+0x14], reloaded at the latch); left: ours loads nodes before the count test and CSEs link-1's seg->m_track->m_nodes into it (the game re-reads it through seg); tried esc408: if + do-while(--count) with nodes inside the if (149, differs 62 lines in variants.py), same without nodes (66 lines); esc541 125 -> 120: the link-0 walk as an esc164 do-while (`if (id == 0xFF) break;` first, `while (s0 != target)` decided by the goto: unrotated like the game), then the outer `if (count > 0) { nodes = ..; do { } while (--count > 0); }` (jbe tests; alone it was 149, with the unrotated walk 122/120); left: ours CSEs seg->m_track into a second slot and the link-1 start reuses `nodes` (the game re-reads seg->m_track->m_nodes there and at the step), and loads nodes at the loop head instead of before the back jump; `nd = &seg->m_track->m_nodes[node]` in the body instead of `nodes` 151; f13b: the game's latch (`jbe exit; mov edx,[esp+0x14]; jmp head`) is the rotated loop's back edge split for a reload of `nodes` (live in EDX at the head), not another loop form; the step through a __forceinline helper taking `&node` (to make node's stores kill the hoisted seg->m_track) changed nothing (120))
For each of `count` nodes starting at `node` (wrapping on a looped track), the lane has to reach `target`:
walk from the node along link 0 (stopping when the next node is of kind 5), else along link 1.

f43g: `count` is really exposed (CONV_EXPOSE, not the dead CONV_STACK pin): its store in the loop then
kills every indirect load, so seg->m_track is re-read at the link-1 start and at the step as in the game
and only this explicit local stays hoisted

`CRoadNode *nodes = seg->m_track->m_nodes;`
the game's [esp+0x14], reloaded at the latch (esc408)

`CRoadSeg *s0 = seg;`
m37x: the walker, in front of id and n (see the note above)

`unsigned off = node * sizeof(CRoadNode);`
i2a: the byte offset is the base (game: [edx+ecx+4])

`unsigned short n1;`
i2a: a node index of its own, the walker shared with link 0

## 0x00178B80 AILaneAfter

FUNCTION: 0x00178b80 (MATCH h2a 73 -> 0: the test `id == 0xFF || !ClearAhead` is the inlined RoadRangeClear 0x173C40 (SegNodeClear, call kept: 33; SegNodeClearInline in the loop: 0), with the `k = 4` arm first. Before: h1a 85 -> 73: the next segment id read once in front of the `k & 1` test; left: the game keeps id*8 in ESI over the ClearAhead call and reloads side from [esp+0x18], ours keeps side in ESI and spills id*8, n in slot 0x1c (ours 0x14); tried ~23 forms: a segment walker, a step helper, side exposed, do-while (73), walker pointer 84, first ClearAhead inlined 190, `k = 4` as initialiser 155, no CONV_EXPOSE(n) 113; f43k 119 -> 85: CONV_EXPOSE(n), the game keeps the node index in [esp+0x1c]; f37d 135 -> 119: a free __stdcall AILaneAfter(at, v, node, unk, out) called through AILaneLerp's LaneAfter wrapper: three register parameters and the game's entry (node=EAX, v=ECX, at=EDX copied to EDI/EBX/ESI); the member form gave at=EAX/node=ECX/this=EDX and (node, v, at) the mirror image, the last-declared takes EAX; include/ai/airoad.h still declares the old CAILaneView::After member, unused; left: the side/n stack slots and the first-step block layout; older: esc295 167 -> 135: RoadLaneState declared __stdcall (pl, seg, node), the game sets seg's ECX before pl's EDX (esc293 rule); esc247 185 -> 167 via RoadLaneState's __fastcall; ruled out for the stack `this`: aligned ancestors (all vectors stripped from AILaneLerp/AISplineEval and no CalculateSplineVectors: unchanged), extra driver call sites (now #if 0), CONV_STACK(unk/out) (dropped, no effect), *out = *at, a free __fastcall AILaneAfter(v, at, node, ..) (v still on the stack, and it was inlined into AILaneLerp); esc148 315 -> 192: the first step is peeled (out-of-line ClearAhead call, the loop's copy expanded), the k&1 arm re-reads the node through the saved n and the other arm through nd->m_next[side], and `*out = *at` (CVec4 copy) gives the game's `and esp,-16` frame; left: node arrives on the stack and at in EAX (game: node=EAX, view=ECX, at=EDX, copied to EDI/EBX/ESI), probably the AILaneLerp 0x178AD0 caller's shape (its own note); esc210: now a CAILaneView member (192 -> 185; ours this=stack, node=ECX, at=EAX). Knob test: with AILaneLerp's two calls removed it gets three register params (at=EAX, node=ECX, this=EDX: picked by the first use, the KeyNodeFlags fastcall set-up) = the R11 two-register limit comes in through the AILaneLerp edge (not from AILaneLerp's own CVec4s: removing them changed nothing; a forceinline wrapper on AISplineEval's call made everything worse); the game's node=EAX/this=ECX/at=EDX is plain declaration order (node, view, at), so the KeyNodeFlags call must not demand ECX/EDX first in the real source)
Walks the lane from `node` of the view (a road segment) along the side (link 0 or 1) that KeyNodeFlags(at)
selects, one node at a time while the next node is clear and its lane state (0x178520) has bit 4 clear; with
neither side selected the position is passed through unchanged (*out = *at).

`CONV_EXPOSE(n);`
f43k: the game keeps n in [esp+0x1c] (stored 0x178BD8 / 0x178C77, read as a word 0x178C42)

`unsigned char ahead = nd->m_seg[side];`
read once, in front of the test (h1a: 85 -> 73)

## 0x001788A0 CAIPlannerPath::Direction

FUNCTION: 0x001788a0
esc126: MATCH. The *80 step is two statements (`*out = *out * 80.0f; out->v = _mm_add_ps(out->v, d.v);`: the
game reloads *out, 27 -> 14) and the lane point is stored as `out->v = ...m_1c50.v` (the game reloads the racer
before the store; `*out = ...` through CVec4::operator= reused the condition's EDX, 14 -> 0).
The direction the planner steers along (written to out, normalised unless the lane-following
shortcut applies) and its distance term (XMM0): the shortcut returns the projection of the
next lane point onto the lane direction, scaled by speed and clamped to 0.1..0.5.

## 0x001792F0 AISplineEval

FUNCTION: 0x001792f0 ?AISplineEval@@YGXPAUCAISplineBlock@@PBHPAUCAILaneView@@PBMPAUCVec4@@444@Z (MATCH m5v 2 -> 0: the powers' products below. History: l1a 9 -> 2 (k2v's form): the powers of t through a CVec4's by-value reads. Left: the cube, `movaps xmm6,xmm5; mulss xmm6,xmm7` in the game (t2 copied), ours copies t and multiplies by t2; 23 more forms of it 2-3 (steps, helpers, a second vector, zero / one terms) or 58-115. k1a 9 unchanged, 248 generated forms; h5a 9 unchanged: 15 spellings of t2 / t3 (in place, Square / Cube inlines, declaration order), 9-10 or 58-62. esc210 146 -> 9: AILaneLerp 0x178AD0's convention fixed (node=EDI, out=ESI) and CONV_STACK(seg) (the game reloads seg from [ebp+0x10] per call); left: a few register/operand rows; permuter candidate; esc280: the 9 rows are the t/t2/t3 homes (game t=XMM7, t2 = `movaps xmm5,xmm7; mulss xmm5,xmm5`, t3 = t2*t in XMM6; ours t=XMM6, t3 in XMM7 from t*t2); tried t*t2, t*t*t (58), `t2 = t; t2 *= t2`, declaration orders, Sq()/Mul() local-struct helpers (106-156), macros (126): all others 9; esc657 (9 unless noted): a by-value / const-ref / plain-inline Sq(t) helper with t2*t, t*t2 or `t3 = t2; t3 *= t`, `t2 = t; t2 *= t` (10), a tt copy (10), `t * t * t` with `t * t` in either order or Sq/Cube helpers (58-60), a Weights(basis, t3, t2, t) inline helper in three parameter forms, t2/t3 inside that helper (147), a pw[3] array, t reassigned through ClampF, t3 first holding t*t (9; with t2 = t3 59), the three locals declared at the top in three orders, t3 finished under `if (p8 || !p8)`, t3 set in both arms of an if (41); the 0x175930 lever (a value assigned on both sides of a join is allocated first) found no form here; f4b (9 unless noted): the game's `movaps xmm5,xmm7; mulss xmm5,xmm5` reads t ONCE for t2 (ours `mulss xmm5,xmm6` twice), which looks like a by-value copy squared in place, but VC copy-propagates every source form of it: `t2 = t; t2 *= t2`, a __forceinline `Sq(float x) { x *= x; return x; }` (10), a Powers(t, t2&, t3&) helper, t3 = t * t2; t as memory (the clamp's asm writing t directly 21 with t3 = copy of t2 as in the game but t still XMM6, `const float &t` 10), `t = m_t; t = ClampF(t, ..)`; best score 9)
Evaluates the cubic spline through six lane points: each point is AILaneLerp'ed along its lane, then the
racer's clamped parameter gives the basis weights; `pos` (p8) is the point between the middle control
points, p5/p6/p7 the tangents through the first, middle and last four. Near the end of an open track the
missing tangents are copied from the neighbouring one. All arguments are on the stack (ret 0x20).

`CONV_STACK(seg);`
esc210: all eight on the stack (ret 0x20); seg is reloaded from [ebp+0x10] per AILaneLerp call

m5v: the late `* one` gives the clamped value a new number, the equal arms on the flag tested right behind raise its
register rank; both arms are the same product. Each part alone 8.

esc547: the game calls CVec4::Normalise (0x11640) out of line in CalculateNearEdgePosition but inlines
NearLaneCheck there: only this wrapper is under inline_depth(0), so the caller keeps its inline budget

## 0x001778C0 CAIPlanner::CalculateNearEdgePosition

FUNCTION: 0x001778c0 ?CalculateNearEdgePosition@CAIPlanner@@QAEXGHPAUCVec4@@PAEPAG@Z
esc547 170 -> MATCH: only the Normalise wrapper is under inline_depth(0), so NearLaneCheck inlines (170 -> 4 with
the m_seg re-read); rnode declared before rseg (spill order, -> 2); a `track` local in the loop head (-> 0).
esc436 had written NearLaneCheck out because the function-wide pragma blocked it.
Walks the lane (link `side`) from `node` along the following segments while the lanes ahead stay clear and
side by side, stores the segment and node reached, and the point `m_298 / cornerRadius` (clamped) of the way
along the edge there, from the start point of the first link, to *out.

esc210: the point pairs and the point table are re-read at each use (pp/ep/P locals: 351 -> 313)
esc547: the game re-reads this->m_seg in each arm and once more after: rseg is read after the if

`__m128 inv = _mm_div_ss(NormaliseOne(), len);`
q27x

## 0x00178E10 CAISplineBlock::CalculateSplineVectors

FUNCTION: 0x00178e10 ?CalculateSplineVectors@CAISplineBlock@@QAEXXZ (MATCH; m54x 34 -> 0: RoadSpanBetween without volatile reads no
longer counts as a memory writer, so the racer pointer lives across the loops' calls, finds no callee-saved register and is read again from its
field at each use; +0x140 written in the argument, not through a pointer local. t3x: the p110 copy. esc532: `c`, `int n2`. esc390: `track`.)
Builds the six control points through the car's current segment/node (the six nodes from GetSplineIndices)
and derives the edge directions m_e0/m_c0 (tangents at the ends of the middle span, normalised), their right
vectors m_f0/m_d0 (up x dir) and the extra position m_100. While a diversion is active (car mode 1 or 2) it
builds a second spline whose lane offsets blend from the distance to the car's diversion point to the
car's lane offset; the second set (m_130/m_140) is flagged in m_151, otherwise m_120/m_110 copy m_100/m_c0.

c0 read into a register copy first: the game loads it before g_vecUp for this cross (esc532).

`p110->v = p100[-4].v;`
t3x: +0xC0 counted from +0x100; through c0 its register live range is split and e0 is coloured first (44 -> 34)

## 0x00177B90

FUNCTION: 0x00177B90 ?CalculateEdgePosition@CAIPlanner@@QAEXGGHPAUCVec4@@PAEPAG@Z (MATCH k1a, also in the link: EdgeLaneCheck takes both
nodes as unsigned short and the loop's tail passes the next node by its full path, not through a local. History: j1a 37 -> 20:
RoadLaneCheck takes the planner first, EdgeLaneCheck; i5a 268 -> 37 (about 2,200 climbed forms): the tail is an inlined helper called once per side (268 -> 161: one statement after the if merges the copies), the
node step an inlined helper on a re-read m_seg, the walk's node an unsigned short assigned in each arm (no `next`
temporary), &g_roadSegs[ns] written at each use (no `hop`). Left: the first RoadLaneCheck's `this` in EAX and pushed after
the node address, and NearLaneCheck's `to - from` widening `to` first (the game `from`, through [esp+0x2c]); 60 helper and
argument forms of each change nothing. i4a 377 -> 268 (about 2,300 climbed
forms): the link walk is a plain `while (!(r & 4))` with one distance test behind it (no first-node arm), its slot a
byte, the `r & 1` arm first, the hop segment a local, and the track read through curSeg at each use; cur set before
the out stores. Left: the game has two full copies of the tail (Normalise to the return, 0x178033 and 0x178092), one
per side; ours merges them after the first loads in all 32 tail forms tried. i2a 426 -> 377 (191 climbed forms): curSeg set before the
three out stores in both walks, `if (cur > 0) cur--; else cur++;`. h11a 441 -> 426: the track read before `n`, `cur`
set before *outNode (78 climbed forms); h10a 658 -> 441 (~1700
climbed forms): node, link and count locals are dwords, the rows are indexed at each use (no row pointer), one segment
variable curSeg (no `seg`), the end point as Vec4Add. h2a 658 unchanged: both node tests now SegNodeClearInline, the inlined RoadRangeClear, same code. w48d 659 -> 658, insns 380 -> 387 of 420 (`cur` declared before `curSeg`; tried and worse: the `node216 + 8` end node as one `unsigned short top` shared by the two first lane tests (665: the game does `add ebx,8` in place and reloads node216 from [ebp+0xc] for the later uses, ours keeps ebx and does `lea eax,[ebx+8]` twice), lane/other computed before seg (677), `cur` declared after the lane if/else (669); the remaining gap is spill homes, not structure: the game keeps curSeg in [esp+0x14] and cur in [esp+0x1c] and frees EDI for the ClearAhead counter (`mov edi,1 .. add edi,0xffff`) because it reloads curSeg from [esp+0x14] on the blocked exit, ours keeps curSeg live in EDI through both walks so the counter spills to [esp+0x24]; game slots curSeg 0x14 / lane 0x18 / cur 0x1c / other 0x20, ours cur 0x14 / curSeg 0x18 / lane 0x1c / other 0x20; the third walk's region is 743 bytes in the game vs 635 in ours with the same shape (the NearLaneCheck expansion and its 0x173C60 call agree)); w45a 857 -> 659 (harness MATCHes of the TU unchanged); (1) EdgeNodeClear is `static __forceinline` and calls ClearAheadInline(track, node, 1): the game expands the whole ClearAhead loop (`mov edi,1 .. add edi,0xffff .. test di,di`) at both lane walks; as `static inline` it stayed an out-of-line call (insns 365 -> 420 = the game's count); (2) both lane walks are `do { .. if (ns == 0xFF || !EdgeNodeClear(ns, nn)) break; ..; curSeg = &g_roadSegs[ns]; } while (curSeg->LanesAreSideBySide(nn, this, nn + 8) != 0)` with the pre-test `if (LanesAreSideBySide(cur) != 0)` before it (the game jumps into the loop body from the pre-test and back-edges to a `mov esi,[esp+0x18]` lane reload): the first walk's body is now the game's instruction sequence (loop 1 +0xe2..+0x18b rows all agree up to registers), the for(;;)/break form was 858; (3) `cur` declared right after curSeg (the game initialises it before the side test); the `(unsigned short)(x + 8)` casts on the first two lane tests are neutral; left: our insn count is 380 (game 420: the second walk's and the final walk's expansions are still compressed: ours emits `xor eax,eax; mov ax,[..]` zero-extending loads of the next node where the game keeps `mov ax,..` and one more LanesAreSideBySide re-push; skeleton diff 254 -> 318 although the score fell 858 -> 659, so judge with both); register homes unchanged: game node216=EBX/seg=EDI/lane=ESI, cur/curSeg in [esp+0x1c]/[esp+0x14]; earlier: MVP draft promoted, RoadLaneCheck call for the first lane test + inlined NearLaneCheck in the walk loop)
CAIPlanner::CalculateEdgePosition (this on the stack, ret 0x1C), from the disassembly.
From node216 on the planner's segment: while the lanes there are blocked, step along link `lane` (then from the
start along the other link) to the first node whose lanes are free; from there walk link `lane` while the lanes
ahead stay clear (taking a step only when RoadLinkReaches says the lane reaches it from node214 within
min(node216 - node214, 20) nodes). *outSeg/*outNode get the last step taken (0xFF/0xFFFF if none). *out is the
edge point of the node reached, moved along the edge (towards the other point of its pair) by the owner's
+0x2444 (0 if the walk ended on a different segment), + that again if m_1f3, + "far away from true apex" if m_213.

## 0x00175A00 AIAcosf

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec4F g_splineBasis[8] = {`
0x00415BA0 (q33x: from core/vecdata.cpp)
