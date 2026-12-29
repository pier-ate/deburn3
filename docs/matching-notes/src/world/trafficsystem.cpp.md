# Matching notes: src/world/trafficsystem.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001A38F0 CB3TrafficSystem::PopPending

FUNCTION: 0x001a38f0
esc82: `if (!d) return 0;` puts the null exit's `ret` before the pushes (game: test/jne/ret); a
wrapping `if (d) {..} return d;` jumps to the shared epilogue.

## 0x001A4150 __declspec

FUNCTION: 0x001a4150 ?TestEdgeBit@CB3TrafficSystem@@QAE_NHG@Z
f38m 19 -> MATCH: the side bit is a byte variable set by an if/else (`sete dl` right after the byte load, before
the `% 4`), and the shift is a byte variable built in two statements (`shl cl,1; add cl,dl`). A `side == 0`
expression (bool local, ternary, inside the sum: 30) is scheduled after the modulo; an int sum gives dword ops
(19). With the if/else the plain byte read is loaded first (f10a's one-member struct copy is not needed) and
both parameters stay on the stack without CONV_STACK. The result must stay if/return true/return false (`!= 0`: 18).
k3x: the inline copy (`extern inline`, as CRandom::Float): RunLink 0x1A6070 reaches it through CanUse, and only a callee that LTCG does not
see through makes its two latch reloads come in the game's order (whole-program link 2 -> 0, also with 5, 20, 41 symbols in front).

## 0x001A3A80 CB3TrafficSystem::FreeRoute

FUNCTION: 0x001a3a80
(esc217: the 2026-10-04 drift note is stale; the harness scores it MATCH again.)

## 0x001A3AE0 StepSectionLoad

FUNCTION: 0x001a3ae0
The two things that fixed the registers (l1w, 44 -> 0): case 1 steps the stage in both arms of its section test (the
compiler joins the two stores but counts their uses first, which decides section DL / stage CL), and cases 4 and 5
share one `i` (the base / index order of case 5's table read; one `i` for all cases scores 2).

## 0x001A2860 CB3TrafficSystem::SetLaneByKey

`#if 1`
p569: harness-visible. (old note) p293_worl NONMATCHING attempt: enabling it regresses ReleaseCar 0x1A3970 and AdvanceLink 0x1A5C70 (p557: re-measured 31/66 -> 29/66, the second caller of ReleaseCar re-homes its this/car; the three callee stand-ins it needs, Setup 0x1A7210 / CRandomGen::Next / AddCrashedCar, are saved in build/agent_p557_trafficmodels.spawn.cpp.txt); on in the MVP link (mvp_loop25: traffic spawning)

p569 (esc58 group 2): ReleaseCar 0x1A3970 is a register-param callee (this=ESI, car=EBX); the draft's calls go through a
no-aligned-object wrapper so the callee keeps its convention.

## 0x001A2B20 CB3TrafficSystem::SpawnOnLink

h16c (29, 25 forms): the model searches as an inline helper 73 (second) / 339 (first), nine orders of the m_0C sum 29-67.
FUNCTION: 0x001a2b20
(history: m7s 6 -> MATCH: the first AddCrashedCar is one call behind `||`, and the m_route store in two equal arms gives the vehicle its
second-most uses instead; a condition on type / mask / a0 in its place leaves a load or a compare (4 / 12). l1w 27 -> 6: both model
searches written alike, and the first AddCrashedCar call once per arm. Older notes: j1v 29 -> 27:the trailer's m_0C sum with m_138 as the outer term; only the first model
search is left. h13c 29 holds, 44 forms. The first search's shape is the second one's: with its count
read through g_trafficSystem instead of `this` everything but that address and the last m_0C sum is equal (4; not kept,
the game reads [esi+0x34450]). So only the number of `this` uses is wrong: read through `this`, ESI goes to another value
(297; 145 with the Setup / Place failure tails shared by a goto). h12c 355 -> 29: early returns instead of nested blocks and the whole-matrix copy of the
second vehicle give the game's shared failure tails, D and ROUTE registers. Left: the first model search (the game walks
`add ecx,8` and reloads the count, as the second search does; written like the second one: 296, `this` leaves ESI) and the
two addends of the last m_0C sum (a second climb and 19 hand forms from here: 29). h11c 375 -> 355:the random byte as `Next() & 0xFF`, the lift vector named. Its three failure
exits share one tail in the game (`push flag; jmp`), ours keeps copies. h9c 454 -> 375: the model table through one pointer local (fewer `this` uses: `this` is
ESI as in the game, 422) and the side offset in a named float before the m_00 store (375). Left: d EBX / route EDI are
swapped in ours, and the game does the side offset on the x87 with float constants. Older notes: w59c 454, unchanged: the game's `this` is ESI (ReleaseCar's this, no copy at its 7 sites) and route EDI (Place's this needs `mov esi,edi`, then `this` is reloaded from [ebp+8] after the call), push edi shrink-wrapped after the entry checks; ours the swap; tried: SpawnRelease as a macro (`w->ReleaseCar` direct: 545, this still EDI), d declared before route (454, same); w22a 516 -> 454: `a2` is passed to Setup as the game does, a raw dword push, which VC emits only when the callee's parameter is also unsigned char (probe build/agent_w22a/t1.cpp: `g(int, unsigned char)` pushes the dword, `g(int, int)` movzx's), so Setup 0x1A7210 is now `Setup(int type, unsigned char flags)` (include/traffic/trafficcar.h, trafficvehicle.cpp, still MATCH; decorated name ...QAE_NHE@Z); w22a leads: the game re-reads the key-loop bound `movsx edx,[esi+0x34450]` at the loop bottom (ours keeps it in a register; a volatile read gives 445 but is not plausible), `this` in ESI (ReleaseCar's this=ESI) and route in EDI where ours has them swapped (a `CTrafficRoute *placed` alias for Place folded: same 454); the game's three failure tails (`Release(d, flag); FreeRoute(route); return 0`) are tail-merged only where the registers agree, which follows from the this/route swap; older: structure/branches/callee order identical but `this` is homed in EDI and route in ESI (game: this reloaded from [ebp+8], route EDI, cur/t ESI), which also makes ReleaseCar 0x1A3970 take this=EDI/car=ESI instead of this=ESI/car=EAX and regresses it; kept under #if 0 so ReleaseCar keeps matching, the harness uses a stand-in; tried: BindLaneBody forceinline helper (not inlined under inline_depth(0)), open-coded loops, operand order of the pending checks, CONV_STACK_THIS/CONV_STACK pins (no change), this copy local (folded), volatile seed pointer (worse))

matching: the equal arms emit no instruction (the compare of two registers is dropped) but count one more use of `d`,
which decides who gets EBX (m7s). The two objects are never the same.

esc553: TestEdgeBit 0x1A4150's body as StepLink expands it (the game materialises the bool: setne; test al,al).

`unsigned char bits = g_edgeBits[index >> 2];`
f38m: TestEdgeBit's matching body (StepLink 124 -> 106)

f38m, Streak 0x1A55D0 (25 holds): CONV_STACK on origin / vel / racer in all 7 combinations, each with both add
orders: 25-35 (only vel alone keeps 25). The origin load is hoisted in front of the t store with or without the
pin. FxGlowStreak's parameter order (include/fx/effectsmanager.h) is the untested lead for the call set-up, after
the StepLaneSpan / NextTable result (docs/research/batches/f38m.md).
f38o: that lead is closed. The call set-up already has the game's instruction order (size, vel, &pos, owner
pushed, then b in ECX and a in EAX = the declaration right to left); only the scratch registers differ (game vel
ECX / size EAX / &pos EDX), which follows from the first half: the game loads `racer` into EDX before the multiply
while pt is still live in EAX. Also 25-55: pos-first add 29, origin / racer->pos pointer locals 29, the vector
locals declared first 29, the size expression in the argument list 32, pos computed before up 55.

## 0x001A2770 CB3TrafficSystem::SetLanesFromData

FUNCTION: 0x001a2770
esc90: an `entries` local per iteration drops the dead `add eax,ebx`; `numFixed > 0` gives the game's `jbe`.
esc185: SetLaneByKey takes the key BY VALUE (SLaneKey {lo,hi}, g_laneKeys' real type): the by-value copy gives the
game's SIB order [entries+offset] (int pair arguments gave [offset+entries] in every form tried, best score 2).

0x1A3470: span in EAX, four stack arguments (ret 0x10). f38m: `span` is declared after `world`: every call site
finishes the span address (`lea eax,..`) before it pushes `world`, which is right-to-left evaluation of
(world, span, a, b, racer); with span declared first `push world` came one row early at all three sites.

## 0x001A28B0 UpdateTrafficSections

h1d 113 -> MATCH: a plain indexed racer loop (VC makes the pointer walks); m_section[r] re-read in every arm of the
neighbour choice (a `cur` local lets `cur - 1` fold to 0 in the == 1 arm); j exposed (its own slot in the game); and a
copy of r inside the span loop, which keeps m_spansLeft[racerIndex] as [r + world + 0x363A9] with r in EDI. f13a: the
section search stores list[0] inside the loop and the three sections are walked by index.
FUNCTION: 0x001a28b0

f38m: TestEdgeBit's matching statements (36 -> 6); the result as one expression here (if/return: 22).

## 0x001A3470 StepLaneSpan

FUNCTION: 0x001a3470 (MATCH; m63x 52 -> 0, plain C++, the four CONV_STACK pins and CONV_EXPOSE(path) gone. Two causes: RunLink is a member of the
node (its `this` is set up last: `point` then leaves EBX to the point index, node gets EDI), and `end = hi` stands in the else arm.
h1d: `start` is its own variable, assigned before the next FindLinkAfter; the two finds write two position locals.)
Steps one lane span [a, b] of a path (CLaneSpan: lane-edge positions, path, kind). Depending on the kind and the world's
mode flag it either marks the span's edge-bit pairs and runs the junction links inside it (RunLink), or clears the pairs
and releases the traffic cars standing in it. `racer` selects the bit of each pair; `a`/`b` pass through to RunLink.

`int end;`
m63x: set in each arm, so hi is read three times and stays in ESI over the loop's head

## 0x001A3110 UpdateRacerSection

FUNCTION: 0x001a3110 ?UpdateRacerSection@@YGXHPAUCTrafficWorldView@@MH@Z
0x1A1... caller: CB3TrafficSystem::Update (0x1A26EC), per local racer idx: key = the racer's section key (ECX), t on the stack.
Steps the racer's section when StepLaneChoice says it moved, otherwise works through the current section's lane spans.
History of the match: UpdateLinks's / StepLink's key is an `unsigned short` (esc537), the span's path is a
`const CTrafficPath *` local before the kind test (f10a), the inlined edge test uses TestEdgeBit's statements
(f38m, 36 -> 6) and StepLaneSpan declares `span` after `world` (f38m, 6 -> 0: the game finishes `lea eax,span`
before `push world`).

## 0x001A4260 CB3TrafficSystem::UpdateModelLoad

The body keeps aligned locals (and esp), which would re-home the register parameters of the same-TU callees
ReleaseCar/StepLinks...; the callees are therefore called through wrappers that hold no aligned object (esc43).

esc65: the same for CVehicleStats::Register 0x134AC0: called directly from this aligned body it took EBX away
from CValueRegistry::Register 0x1AEDB0 (two levels down) and EDX from RegisterFloat 0x1AEE20 in the final link.

## 0x001A13F0 CB3TrafficSystem::UpdateLoad

m8s (9 forms of the node clear loop, 5 holds): walked node, block borders, counted down, do-while 5; the +0x110 array through a pointer 34-71.
FUNCTION: 0x001a13f0 (matched, m9s 5 -> 0, 61 builds: the springs stored length, force, damping, height with a literal 5000.0f (5 -> 1; any
read of g_k3A3408, also a dead one or in one half only, 6), and the node clear walks a pointer over m_110 with m_30 reached from it
(1 -> 0). The literal no longer moves AwardTotal 0x17DBE0: relink m9s_a, that function 0 rows, 0 lost, 0x1A13F0 and 0x1A6A30 gained.
Older: h16c: 5 after 55 forms; the m_110 clear as a pointer, a do loop or an inline 5-34.
h12c: 5 holds over a climb of SetDefaults' store orders and the callers' forms; h11c 716 -> 5: ids as whole CgsIDs, m_data read at every use, ClearAxle / ResetCarFields
/ TrackIndexOf inlined, the unsigned 0xFF bytes of the junctions (one EBX constant), memset for the light queue, the lock
taken in both arms. Left: the spring block's base register is the length field in the game (edi-0x98), the damping
field here: with the length first and a literal 5000.0f instead of g_k3A3408 it is 1 row, but that literal
breaks CBreakerState::AwardTotal 0x17DBE0 in the link (f39d); and `[eax+edx]` / `[edx+eax]` in the m_110 clear.)
esc45: the same-TU callees go through forceinline wrappers, which keeps ReleaseCar 0x1A3970 and StepLinks 0x1A5FE0.
esc468: the frame's fifth row is one zero-vector store; with four float stores the car loop is unrolled by 2.

`s->m_springs.frontSpringDamping = 5000.0f;`
m9s: the literal, not g_k3A3408 (6 rows with the object)

m9s: the walk goes over m_110 itself, m_30 behind it by 0xE0 (a CRoadNode pointer gives [edx+eax] or 67 rows)

## 0x001A1E10 TrafficReset_1A1E10

esc452: each draw list keeps its count right after its array (game frame: list +0x180 / count +0x480, VIPs
+0x484 / +0x544, flow +0x548 / +0x948), so the count is re-read after every store through the array.

---------------------------------------------------------------------------------------------
mvp_loop25: the traffic per-frame update. Harness-visible since esc43 (p485_mix had kept it as an MVP draft).

`virtual int Progress();`
+0x18 (k3x: a 32-bit result, 0x1A20F0's store order)

esc43: Update holds 16-aligned objects (the CTrafficRacer view[], the CVec4 velocity temporary) and an `and esp`
frame, as in the game. A direct call from such a body puts the callee's subtree in alignment mode and re-homes
the EBX parameters below it (ReleaseCar's car, AdvanceLink's link, StepLinks/UpdateLinks' loop counters: four
MATCHes lost, p485_mix). The re-home is decided by the pre-inlining direct caller (ltcg-matching.md esc43/esc44
rule 4), so the TU callees are called through these forceinline wrappers, which hold no aligned object.

esc568: Update aligns (and esp); its direct call to CTrafficJunction::Update took EBX away from UpdateLane 0x19C3B0
below it in ltcgfull (esc57/esc65). A call written in a forceinline helper carries no aligned context (esc500).

## 0x001A20F0 TrafficUpdate_1A20F0

0x1A20F0 CB3TrafficSystem::Update (traffic=EBX): drains the removed-driver ring into the pending queue, reads the
racers' progress, decides when the section load starts (+0x363BD), builds the racers' view of themselves
(CTrafficRacer x count), then updates the lane cars (speed, advance, settle), the drivers, junctions, lights and
the racers' sections or the road nodes' links.
h3d 0x1A20F0, 159 -> 148: progress[0] stored before leadLap, +0x363A0 read at both uses, the inactive racer's flags
stored after its position. About 270 forms: `pos` as a CVec4 local or a pointer 193-268 (it is an __m128), the
lane-car loop with its own count local, for loops or a bitmap pointer (all 148-160).
m13s (60 builds, scratch 29 with volatile reads and one equal arm, build/agent_m13s/h9.py `y1`): in the game nothing keeps EDI over the
racer loop. Our counter, then the entity cursor, then the racer count each took it as soon as the one before was in memory. All three
read back through volatile, a second counter `j` for view[] / the cursor, and the latch's cursor held in `ent`: the loop is right but
for the latch's cursor (game EDI, ours ECX) and the last arm's vtable load. Else left: leadProgress shares its slot with the cursor
(game: with the counter) and progress[0] is stored before it. A border behind leadProgress moves the whole frame (182).
t8x (34 -> 22, 22 forms): the active arm in the game's order, `ent` kept live by equal arms on the position's store; both arms of the racer
loop are now the game's. The same arms on m_60 / m_64 / active or with `ent` as the condition fold early (143). Left: leadProgress in the
slot of `cursor` (game: the slot of `i`), its store after progress[0]'s, and the vtable load for Velocity below the last matrix row's store.
FUNCTION: 0x001a20f0 (k3x: 22 -> MATCH: Progress() returns 32 bits (the store of the full EAX then does not wait six cycles); 0x1A6B40's stand-in
only reads `view`, so the vtable load does not wait for the stores into it; leadProgress's slot, see the equal arms. Older notes: m1w 49 -> 34:CTrafficCar::Advance takes a bool, not an int (`xor edx,edx; mov dl`). Left: with m_69
stored first and x read before z the active arm is the game's exactly, but the entity pointer then stays in EDX (game EDI) and `i`
takes EDI (143; about 25 forms that keep the pointer live or read it per arm: 143-274); the vtable load for Velocity one store
late; leadProgress / progress[0] store order. i5v 61 -> 49: the inactive arm reads the physics pointer before the position;
h19c 72 -> 61: `word++` in the lane-car loop's increment (after base) and the
entity pointer read once before the arms, which puts i in [esp+0x14] and the cursor in [esp+0x18] as in the game.
Left there: the game reads the entity pointer after +0x1920 and into EDI, and arm 1 stores m_69 before it reads the
body pointer; 250 forms of the head, the arm's reads and its stores: 61. h17c 95 -> 72 (link 217 -> 192): the entity position read in each arm of the racer
loop;
the forms that give arm 1 exactly put the slot pointer in EDI and split the matrix / velocity tail (118-241); about 40
hand forms, 269 climbed. h15c 140 -> 95 (link 239 -> 217): the bitmap word counters are unsigned short and
the first loop declares b, nb, bits in that order; about 350 more climbed forms of the racer view and progress parts.
The link's extra rows come from UpdateSpeed 0x19F560 (this in EAX, game EDI). h12c 148 -> 140: two declaration orders in the bitmap loops, 223 climbed forms;h2d 192 -> 159: the racer views are a typed array (CRacerViewRec view[]), the two fields copied from the physics object are both loaded before they are stored, and the lane-car bitmap loop has its own n / word / pointer names. Left: slots [esp+0x14] / [esp+0x18] still swapped, n in EDI and bits in memory in the lane-car loop (ours the reverse), the one-racer branch's store order. The permuter (480 s) reached 146; its 151 needed a dummy local and an int bit counter, not used (the 146 variant was not read); w51l 257 -> 192, insns 467 -> 465: the car's physics pointer is one local per arm of the racer view loop (`char *phys = *(char **)(car + 0x50)`, then +0xE80 / +0xE88 read through it: the game reads [car+0x50] once, ours reloaded it between the two field copies because the stores to r may alias car); declared AFTER the byte store in arm 1 it is 268 (463 insns), so it stays first in both arms; left: the pair [esp+0x14]/[esp+0x18] is swapped everywhere (game: leadProgress/i at +0x14, the slot pointer at +0x18; ours the other way round; swapping the n/w declarations, a function-scope `i`, the slot/r declaration order: no change), the game schedules the pos store after the two field loads and takes phys in EAX (ours EDI, hoisted above the byte store), the lead stores before progress[0] in the one-racer branch; w49h 366 -> 257: traffic=EBX now matches; the racer count and cars are read through g_raceState (numRacers / racers[i]: the game indexes the global array `[i*4+0x73A1A8]`, no induction pointer: 366 -> 331) and g_hudCarCount is read into a local before the UpdateSpeed loop (the game hoists it and spills it: 331 -> 257). Left: the racer-view loop keeps i and the slot pointer in memory in the game ([esp+0x14]/[esp+0x18]; ESI=r, EDI=slot temp) where ours keeps i in ESI; the lane-car bitmap loop keeps n in EDI and `bits` in memory `test [esp+0x30],eax` (ours the other way: bits in EDI, n in memory; hoisting `bits` to function scope 288 worse); n/w slots swapped ([esp+0x14]/[esp+0x18]); ours has 0x10 bytes less frame between the small slots and the view array; earlier: harness-visible since esc43 with its TU callees called through the forceinline wrappers above)
Callee stand-ins: harness/world/trafficsystem.update.cpp (Advance/driver Update this=EAX, UpdateTrailerPosition
and Junction::Update EDI, Light::Update ESI, CQuatPos::ToMatrix).

`unsigned short leadProgress;`
esc635: unset when no racer's +0x1358 is > 0; the game has no initialiser either

k3x: three equal arms, no code: one more counted reference puts leadProgress in the stack slot of `i`, as in
the game (two arms fold too early to count).

t8x: equal arms, no code: they keep `ent` live into this arm, so it takes EDI and `i` its stack slot, as in the game.

`const char *phys = *(char **)(car + 0x50);`
i5v: read before pos in this arm (61 -> 49)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_loadMarks3F7630[5] = { -1, -1, -1, -1, -1 };`
0x003F7630 (q27x: nothing reads them, nor those behind the next)
