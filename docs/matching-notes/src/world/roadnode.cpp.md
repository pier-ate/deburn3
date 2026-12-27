# Matching notes: src/world/roadnode.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

world/roadnode. Part of trafficmodels.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

esc553: TestEdgeBit 0x1A4150's body as StepLink expands it (the game materialises the bool: setne; test al,al).

`unsigned char bits = g_edgeBits[index >> 2];`
f38m: TestEdgeBit's matching body (StepLink 124 -> 106)

f38m: TestEdgeBit's matching statements (36 -> 6); the result as one expression here (if/return: 22).

## 0x001A5680 CRoadNode::Init

FUNCTION: 0x001a5680
Set up a traffic node for a link set: clear the per-group slot data, the per-link rings and cursors, then refresh the lane times.
(esc154: the game's branchy `test al,3; jne; xor eax,eax; jmp; mov eax,1` is an int-valued `(f & 1) || (f & 2)`
(LinksScripted); `(f & 3) != 0`, a switch or if/return forms all gave neg/sbb (34). Memset of m_pad94 gives the
lea+ECX zero pair, the m_ring fields the loop base +0x50.)

## 0x001A5790 CRoadNode::RefreshTimes

FUNCTION: 0x001a5790
(esc45: the cell pointer is a local of the onlyDue arm only; one `cell` for all three arms is a fifth value
live across RandomTime, which sent `this` to the stack (ret 0xC) and with it the conventions of
CRoadNode::Init 0x1A5680 and CB3TrafficSystem::UpdateLoad 0x1A13F0.)

## 0x001A5880 CRoadNode::UpdateLinks

`AdvanceLink(this, i, 45.0f);`
(q37x) a number: the game reads the pool's (0x003B1770), like every other 45

## 0x001A5910 __declspec

h1d 106 -> MATCH: the position / path / edge-bit block is CanUse expanded (`int point`, called with an `unsigned
short pos`: the sum stays in AX and the widened argument gets its own register), `weight = 0` stands once after the
type chain (the compiler copies it into every arm; written in the arms it is hoisted in front of the first test),
and the ring push is an inline that updates tail before count. b is `unsigned short` (esc537).
FUNCTION: 0x001a5910

`struct { int a, b; } key;`
esc553: one 8-byte local (GetTypeInfo's unsigned __int64 lands in it)

`if (m_ring[link].count <= 0)`
esc553: another access path than ring-> (the game reloads count below)

`weight = 0;`
once, after the chain: the compiler copies it into each arm (h1d)

## 0x001A6070 CRoadNode::RunLink

FUNCTION: 0x001a6070 ?RunLink@CRoadNode@@QAEXHHHHHH_N@Z
m63x: a member (a call sets up the link's register in front of `this`, as the game does), for StepLaneSpan 0x1A3470 (52 with a free (link, node, ..) function; free (node, link, ..): m_cursor's address here is [node+link], 4).
k3x: 0 in the whole-program link since TestEdgeBit 0x1A4150 is the inline copy (k1, k2x: 2). LTCG saw that no callee writes g_breakerRandScale, held it
over the loop as one more split variable, and the latch reloads of flo / fhi popped their live-range numbers the other way round.
f39f 17 -> MATCH, two steps: (1) 17 -> 2: the car behind is looked up with GetTrafficCar in EACH arm of the
lane-car if/else (`sc = GetTrafficCar(path->firstCar)` / `sc = GetTrafficCar(car's +0x45)`) and null-tested after
the join: the test block then has two predecessors, so the game's explicit `test ecx,ecx` after
`add ecx,g_trafficCars` survives, and the two expansions are tail-merged; one lookup after the join (c assigned
per arm) branched on the add's flags in every form. (2) 2 -> 0: (float)lo / (float)hi as loop-body locals
declared lo first (`float flo = (float)lo; float fhi = (float)hi;`): the latch reloads XMM3 (lo) before XMM4
(hi); the casts written at each use reload hi first, the locals declared hi first 23, declared before the
loop 241.
History (f39c 71 -> 17, two steps:(1) 71 -> 48: the travel time as its own local (`minutes = span / speed * K; n = minutes * sum`): as one expression VC reassociates it to sum / speed * span * K so it can start in sum's register, which also swapped the homes of sum and the zero (now XMM3 / XMM0 as the game); `n *= K; n *= sum` steps or `sum * (..)` give the same code; (2) 48 -> 17: harness/world/trafficmodels.standins.cpp links ParamAt 0x19E160's real body (a read-only leaf), so the random state stays in ESI across the call as in the game (the old stand-in stored to two sink globals); left: the game's explicit `test ecx,ecx` after `add ecx,g_trafficCars` (ours branches on the add's flags in every form: GetTrafficCar(c) alone 17, `c == 0xFF || !(sc = GetTrafficCar(c))` 25, `start = 0; if (c != 0xFF) ..` 34, an explicit 0xFF test around the pointer test 303), the 2-byte loop pad that follows from it, and the reload order of (float)lo / (float)hi at the `continue` join (game XMM3 then XMM4);w23c 198 -> 71:`*2.0f` kept as its own statement (`signedRand`) so the compiler does not fold it into the 0.3f / 0.15f (it turned `(r-0.5)*2*p*0.3 + p` into `(r*0.6+1)*p`: 198 -> 154), `mask = 11` before PickSpawnEntry(mask) with an if/else for 0 (the game keeps the 11 in a stack slot: 112), `r` as if/else, `count <= 0`, `start` as if (!sc) / else (71); left: the game re-tests the computed sc pointer (`test ecx,ecx`; ours drops it whatever the form: char-arithmetic base, `sc = &cars[c]; if (c == 0xFF) sc = 0` 127), sum/zero take xmm3/xmm0 in the game and xmm0/xmm3 in ours (so n = sum/speed*span*K reassociated), ours reloads the random state after ParamAt (the harness stand-in writes g_s2/g_sf2; a read-only stand-in loses AdvanceLink 0x1A5C70 and FlushLink 0x1A6A30); esc553 246 -> 198: the key pairs as `struct { int a, b; }` locals as in StepLink (216; key slots +0x40/+0x48 now the game's) and then lo/hi as one if/else (no longer moves pos to the stack once the zero key2 is a struct: StepLinks still MATCH); left: every slot below +0x30 4 higher than the game's, the game keeps `mask` in a stack slot (+0x34, shared with the fild temp) where ours propagates 11, the sc re-test; tried esc553: GetTrafficCar(c) for sc (same), `int start = 0; if (sc) ..` (258); esc427 256 -> 246: the next-car lookup through a `CTrafficCar *car` pointer (the game adds the table base once and reads +0x30/+0x45 from it) and `sc` as a ternary; left: the game re-tests the computed sc pointer (`test ecx,ecx`) where ours threads the c == 0xFF branch, lo/hi as one if/else, and the frame slots; convention right (StepLinks 0x1A5FE0 MATCHES against this body) and prologue/zero stores/path ternary identical; differs: the game stores lo/hi from one if/else (cmp; jge; two stores per arm) where the two ternaries give a store-then-jl shape, and the locals sit in other frame slots (key2/key3 +0x30/+0x34 vs +0x40/+0x44); tried (esc43): if/else lo/hi (pos goes to the stack: the zero constant takes ESI and StepLinks breaks), flo/fhi locals vs (float)lo in the loop, unrolled vs countdown rate sum)
esc43: the convention of this body is fragile. pos is a register param (EAX, copied to ESI) only while its uses
outrank the entry zero constant (key2/key3/weight2 = 0 and the null path): the ternary pair gives pos four uses;
the if/else form gives three and the zero takes ESI, pos goes to the stack and StepLinks stops matching. The two
in-loop CRandom steps are the inline Int() * scale (the game calls Float 0x48760 only for the route jitter), the
rate sum is a countdown pointer walk (not unrolled) and node->GetTypeInfo() supplies the keys when m_links->m_pad0C
has bit 2: without them link went to the stack (p471_mix).
link=EBX, node=EDI, pos=EAX, point=EDX, stack (side, racers, count, mode), ret 0x10. Spawns the traffic of
one node link over the point span [min(pos, point), max(pos, point)]: the number of cars is
span / (speed mph * 0.44704) / 60 * the sum of the link's six rates; each one is placed at a (randomly
spaced, +-30% jittered) parameter, checked with CanUse, typed with PickSlot / PickSpawnEntry and spawned
with SpawnOnLink; a car within 160 m of a racer is removed.

`CTrafficCar *sc;`
f39f: looked up in each arm; the two expansions are tail-merged

`float flo = (float)lo;`
f39f: loop-body locals, lo first (the latch reloads lo, then hi)

`struct { int a, b; } key;`
esc553: one 8-byte local, as StepLink 0x1A5910

## 0x001A6680 CRoadNode::PickOffset

h1d 131 -> MATCH: the random test is its own `else if` with a second `*pos = t` (one OR chain puts the store after the
loop), `!(s <= 0.0f)` as the game's `comiss 0,s; jae`, and the `k = 0` reset at the end keeps `this` in EDI.
FUNCTION: 0x001a6680
Picks how many points away from `point` a car moves: with the chance given by the node's times it
stays on the current point's time, otherwise it spreads the remainder over the neighbouring
points (below and above) and picks one, giving back its direction in *dir and the time left in *pos.

## 0x001A6A30 CRoadNode::FlushLink

FUNCTION: 0x001a6a30
Matches since m8s: the event's byte offset in a local, BLOCK_BORDER, then events + offset; mask before c0. The notes below are
from before. (6; h10c: 22 forms of the event reads as inlines or through sch->events[i]: 6 at best; f39c: the harness now links ParamAt 0x19E160's real read-only body (RunLink 0x1A6070 48 -> 17), and with it the old `((type != 4) - 1) & 0xB` mask expression is forwarded past the call (73: the game computes the mask before the pushes and keeps it in a slot), so the mask is an if/else on the second access path `sch->events[i].type` (6 again, the same events/off tie); with the real callee: ternary on ev->type 91, on c0 96, if/else on ev->type 97, on c0 40 (`cmp edi,4`, sch/i homes swapped), `mask = 0; if (..) mask = 11` 139, mask declared outside the loop 73; esc658 (all 6, identical code):`ev = sch->events; ev += i;`, `ev = ev + i`, the same through a `char *e` with `e += i * 32` / `i * sizeof(CLinkEvent)`, a `CLinkEvent *events = sch->events` local inside the loop, `sch->events - (-i)`, an `idx` copy of i: whichever way the sum is written the off IV is the add's destination (ESI) and events the EDX temp; the game keeps the off IV in EDX at both its reloads (here and at the loop bottom) and adds it into the events load. esc565 7 -> 6: a CRoadNode member with this on the stack (was a free (node, link) function) gives the m_110 store's `[eax+ecx+0x110]`; left only `mov edx,[off]; mov esi,[events]; add esi,edx` (ours loads events into EDX, off into ESI): `(char *)events + off` / `off + ..` / `i * 32` / `i << 5` / int-address forms, an explicit off IV, `CLinkEvent &`, unsigned i, `&& this` (31), a 600 s permuter: all 6, a canonical operand order no source form moves. Older: esc505 101 -> 7: the mask reads the type through a SECOND access path (`sch->events[i].type`, so VC does not CSE it with c0's load: the game's `cmp byte [esi+0x18],4` + `movzx edi,byte [esi+0x18]`), c0 = ev->type first, and the ParamAt stand-in clobbers EAX like the game's body; left: `events + off` operand order in the add (game edx=off, esi=events) and `[eax+ecx+0x110]` vs ours `[ecx+eax+0x110]`; tried esc505: `sch->events + i`, swapped access paths, mask statement first, for loop, a `done` pointer and a raw-address store for m_110 (all 7); esc515: `(link + node->m_110)[0]`, `link[node->m_110]`, an explicit byte-offset induction variable, a for loop, `i[sch->events]`: identical code, a compiler tie)
f3a (8 forms, none kept): the function is very sensitive to how the type is read. No c0 local (`ev->type` at
each use, mask as a ternary or the expression) 124, mask before c0 97, an `unsigned char` type local 92, a bool
local for the test 118, `ev = sch->events` indexed `ev[i]` 103, no ev local 120-136.

m8s: the byte offset is loaded in front of a block border, so it stays in EDX and is added to the events pointer in
ESI; the type is read a second time for the mask (volatile: a plain read shares c0's, 97), the mask comes first
