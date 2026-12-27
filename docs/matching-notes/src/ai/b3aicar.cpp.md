# Matching notes: src/ai/b3aicar.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001706A0 CB3AICar::Slot0

Cleared byte by byte (the compiler widens it to eight dword stores of a fresh zero: esc110/esc116).

## 0x001709F0 CB3AICar::Func_1709F0

FUNCTION: 0x001709f0 ?Func_1709F0@CB3AICar@@SGXPAV1@_N@Z
(matched esc293: FindFreeRoadNode 0x18E2F0 is an unpinned CRoadSeg member, so `this` (seg, EDX) is set up after
node's ECX, as at the game's three sites. History: esc291 17 -> 4: PIN_FUNC(FindFreeRoadNode) in the driver (unpinned, LTCG had re-homed the stand-in to node=EDX + seg as a fifth stack dword); left: the two call set-ups are `mov edx,edi; mov ecx,esi` (explicit __fastcall sets EDX first, R9b), the game `mov ecx,esi; mov edx,edi` at all three sites (0x170A9F, 0x170ADF, 0x18C9D6): 0x18E2F0 is probably not declared __fastcall in the game (merge item for vehiclemodel.h); implicit/u16 node arguments and a seg copy: still 4. Earlier: score 17, was 177: esc255 from ddc: `int side = toPoint != 0`, an int node, a `nodes` local re-read per step, `ok = Find(..) ? true : found` then `while (!ok) { ..; if (Find(..) || node == start) break; }`. Before: structure and ops match but the register allocation differs: the game keeps seg in EDI and node (zero-extended) in ESI through the walk with d turned into &d->m_node in EBP, ours keeps seg in ESI, node as BP/EAX words and nodes in EDI; tried: nodes local vs re-read, pnode/pseg pointers, unsigned node/next, v->m_seg inline; permuter candidate)
Puts the car back on the road after a restart: walks the road links (link 1 when `toPoint`, else link 0) to the
end of the road, then searches backwards from three nodes before it for the first free node (FindFreeRoadNode
stores it in the driver's +0x18C4/+0x18C8) and re-bases the model there (0x18E3E0).

`MATCH_VOLATILE bool found = false;`
MATCH_VOLATILE: only form found (plain: score 177 -> 188)

esc550: the game calls Normalise (0x11640), Rotation (0x11900) and TransformPoint (0x13CA0) out of line here;
only these forwarding wrappers sit under inline_depth(0), the other CVec4 helpers expand.

## 0x00170B30 CPlannedCar::Slot9

FUNCTION: 0x00170b30
h5a MATCH, 177 -> 0: Rotation called once per arm (the game pushes the return slot in each), `prev` a reference copied
after the point reads, AiIsZero inline (the tests go through one pointer), `want` and `c` named copies, seg->m_track
read again in the edge arms (-> 66); the lane points indexed by v->m_node read a second time, not by `node` (-> 25: the
scratch registers fall into place from the first load); `prev` declared after the points and `pos` a reference
(-> 13); the real KeyLookupSeg body in the harness, which drops its unused first argument (-> 0).
No gain on the way: Rotation of a ternary (173), the axis as a pointer local, the y sum and dot operand orders, the
copy before the point reads (116-149). History (before the match): w51l 237 -> 231: the lane's right vector is `dir` reused (Right0/Right1 write into it; the game has one 16-byte slot at B+0x20 for dir and right, frame unchanged at 0xb4 vs 0xa4); still left: the game's TransformPoint return slot IS that slot (ours keeps a second 16-byte slot at B+0x70 between rot and the Rotation temp: the 16 extra frame bytes); no change in the frame from: `c` as an expression (no named cross local), the two `diff` locals as expressions, dir as a `const CVec4 &` bound to Vec4Sub's temporary + const_cast (237), a forceinline AiRoadDirection() helper returning the vector by value (287, frame 0xc4); w49n 269 -> 237: CMatrix::Rotation and TransformPoint are called directly (the AiRotation / AiTransformPoint forwarding wrappers made the Rotation result read through its stack slot `movaps xmm0,[esp+0x44]` where the game reads [eax]; the wrappers are only needed for Normalise); tried: Rotation through an out-parameter wrapper (`out = Rotation()` passes &rot as the return slot: 314), TransformPoint through a CVec4 & out wrapper into a scratch vector shared with dir/right (frame 0xc4, 263-270), `dir` declared at function scope and assigned from TransformPoint then the road direction (identical code, still a separate temp slot: the game's TransformPoint temp IS dir's slot B+0x20, frame 0xa4 vs ours 0xb4); older: w22b 380 -> 266: `node` is an `unsigned short` (was `unsigned` read through a (unsigned short *) cast: the node then sat in a dword slot, the game keeps a word at [esp+0x10] and re-extends it per arm, which also keeps the two flag arms' dot products from being cross-jumped, 380 -> 269); a `CVec4 &right = dir` alias (one 16-byte local like the game) scored 266 but is a misleading reuse, so `right` is its own local: 269 (the game shares one slot for dir/right); named dot/k locals vs one expression: no change; TransformPoint result through a named `turned` local: no change; left: the game's frame 0xa4 vs 0xb4 (our TransformPoint return slot is not shared with dir), the opening loads (`xor eax,eax; mov ax,..` + p1 spilled), the first cross/dot schedule (game loads m_21b0 early into xmm3), ang/side register roles (game: ang XMM2, side XMM1), float temps at [esp+0xc]/[esp+0x18] per arm (ours 0x10); earlier: esc550 386 -> 380: out of the function-wide inline_depth(0); Normalise/Rotation/TransformPoint through forwarding wrappers, the V4_SUB/V4_CROSS/V4_DOT/V4_ADD_SCALED macros replaced by Vec4Sub/Vec4Cross/Dot/`+= v * s`; left: the frame (0xb4 vs 0xa4), node loaded `xor eax,eax; mov ax,[..]` by the game (ours movzx), the first cross/dot schedule; structure/ops follow the disassembly, this=ECX/EBX and the matrix pointer in ESI-or-EDI, esc31: CMatrix::Rotation (0x11900) now gets the game convention (axis=EAX, pushed slot) from the driver's /d2:"-inlT56 -inlfcsw20", but the frame stays 0xC4 vs the game's 0xA4 (body-level: the opening loads/order differ too); also p0/p1 homes (game: p0 in EDI, p1 spilled, matrix pointer ESI; ours ESI/EDI swapped) and the TransformPoint arg copies; tried: table local vs reloaded g_pickupState[4] (reload is right), unsigned vs ushort p0/p1/node, matrix reference hoisted to the top, rot = Rotation vs const-ref row copy, extra variable-axis Rotation caller in the harness; permuter candidate; esc182: the Rotation result read through a pointer to the temporary gives the game's [eax] read, 475 -> 454; esc525 397 -> 386: SideFlags 0x173E40 real body in the harness (this EAX, conv SAME), each arm stores m_19c0 itself (no `dir` local: the game re-reads m_19c0 after Normalise, 0x170CCA), p0 declared before p1 (p1 spilled, p0 in EDI). Left: frame 0xB4 vs 0xA4, node loaded `xor eax,eax; mov ax,..` and read back as a word in the flag arms, and ours cross-jumps the two flag arms' dot product (the game keeps both copies, 0x170F07/0x170FEC); tried: `CVec4 &prev = v->m_19d0` (426), `__m128 dir` (no change))
Slot 9 of the driver/model vtables (called through the vtable only): re-aims the model matrix along the road
(the previous direction turned towards the wanted one by at most the tuning angle), re-bases the position on
the road lane edges and writes the matrix to the car.

`CRoadTrack *track;`
h10a: kept over ClearAhead, which counts as writing memory

## 0x00171100 CB3AICar::Slot7

FUNCTION: 0x00171100 ?Slot7@CB3AICar@@UAE_NXZ
(esc244, ddc body: an unsigned i<5 index loop over a CVehicleAudioSet pointer with a goto to the shared
`found = 0` exit, and the voice / id read into locals before Init.)
Claims an AI engine voice (as the shared C_vt_003B11C8::Slot7 does) and starts it; nothing to do
until the race counters are set.

`if ((g_raceState.f10 | g_raceState.f0c) == 0)`
esc62: operand order = the game's load order reversed

## 0x001712E0 CB3AICar::Func_1712E0

FUNCTION: 0x001712e0
esc529 55 -> MATCH, four source facts: (1) m_1bd8 is `unsigned short` compared with 0xFFFF (the game's imm16
`66 81 /7 ffff`; `(unsigned short)x` on a short field and `!= -1` both give imm8); (2) `n = v->m_node` read
BEFORE the pts chain (seg ECX / node AX as the game; after it: EAX/CX); (3) a `p = &pts[n]` pointer with
p[0]/p[1] (the game's one `lea` base; pts[n]/pts[n+1] fold the index into every movzx), declared a, c, b, d
(c from the folded index first, then the base); (4) ya named before yb. Earlier: esc373 82 -> 55.
Checks how far the car has sunk below the road point it is following (the height of the point at the planner's
distance and the lane fraction minus the car's height, relative to the car's own offset +0x870): above the
threshold the progress is remembered (+0x245A), far below it for long enough the driver is put back (0x1714F0).
