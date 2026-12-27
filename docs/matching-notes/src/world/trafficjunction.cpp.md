# Matching notes: src/world/trafficjunction.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0019B890 CTrafficJunction::Update

FUNCTION: 0x0019b890 (MATCH m3s 15 -> 0: case 0's first wait behind a ternary with equal arms; the same at the second wait alone 6. History, score 15; tried after f15b: JunctionAllClear as `extern inline __declspec(noinline)` (the COMDAT clobber-all form, RULES f1d) gives 87, not kept. f15b: DIAGNOSTIC, the best lead: with `__asm xorps xmm0, xmm0` at the top of JunctionAllClear 0x19C4A0 (so the call kills XMM0) case 0 becomes the game's (now XMM1, 0.1 XMM2, both differences in XMM0; score 2, the two rows left being al/cl at lane3go). So the game's allocator keeps XMM0 away from the values that live across the JunctionAllClear calls; its final body has no XMM instruction (as ours, a MATCH), and dt survives FirstCar 0x19C250 in XMM0 in cases 1/2 although FirstCar has the same `cvttss2si reg,[mem]`. No source form found that makes JunctionAllClear kill XMM0 and keeps its MATCH: a `float param` local in the loop, a function-scope float assigned per iteration, a TruncParam(float) inline helper (Update 15 each). Also 15: `(dt = now - m_xx) > K` in case 0; a WaitedOver(now, since, limit) helper that subtracts in its own parameter 67; `float speed = car->m_2C;` before the first 0.1 test 67. Earlier: f5b 29 -> 15: `dt` declared once at function scope for cases 1 and 2 (block-local dt: 67) lets the second car of case 0 be GetTrafficCar(m_16) through a `car` local, which gives the game's unfolded `add eax,base`. Left: xmm numbering only, case 0 keeps now/0.1 in xmm1/xmm2 with both `now - m_xx` temps in xmm0 (ours xmm0/xmm1, temps xmm2/xmm1); no change from dt also holding the case-0 differences, an Elapsed(now, since) helper; `if (m_19) {..} else {..}` 79. esc454 620 -> 29: lane helpers written as LaneClear/JunctionAllClear's own bodies (maxP before the car read, GetTrafficCar), taking the l local; `b` one && chain after FirstCar (not pre-set false); the dead `test flag` = an if/else on flag with identical arms; JunctionAllClear(j, lane) param order (the game sets EAX before ECX). Left: case 0 keeps now/0.1 in xmm1/xmm2 (ours xmm0/xmm1) and the m_16 car address unfolded (`add eax,base`; GetTrafficCar(m_16) or a null-tested pointer cost 67/74); tried: a cached g_laneCars local (worse), empty `if (flag) {}`, flag ?: (113))
f38h (15): a `float param` local in LaneCarPast (the copies inlined into JunctionAllClear's lane tests, not
only its loop) changes neither function.

m3s: equal arms, matching only (no code): `car` is dereferenced above, so it is never null here; the
extra use gives the difference XMM0 and moves now / 0.1f to XMM1 / XMM2

matching: identical arms; the game keeps the dead `test flag` this leaves (esc454)

## 0x0019C1F0 CTrafficJunction::LaneClear

FUNCTION: 0x0019c1f0
(formerly not matching:  lane arrives in EDX (game: ECX, first used by `cmp ecx,1`) and the game's maxParam load sits in EDX before the path lookup; ours loads the path first into ECX; tried: early-return + ternary (82 -> 61), nested if/else (69), maxP-first locals, path local, m_lanes direct, flag-first, int p local (66), !(c==NONE) ternary (76), lane!=1||m_1C shared-return (82), maxP-first shared r (71), local CJunctionLaneSet copy (66), c-before-maxP (61), explicit if for NONE (66), bool flag copy (61); suspect: lane register choice in the LTCG caller set-up; best score 61)

## 0x0019C250 CTrafficJunction::FirstCar

FUNCTION: 0x0019c250
esc323: the car is GetTrafficCar() of the ahead/first-car byte in each arm of an if/else (as 0x1A8EE0 writes
it), tested once after the join: the join keeps the game's `add eax,g_trafficCars` + separate `test eax,eax`
(one GetTrafficCar of a ?: byte fuses the test into the add; three repeated calls gave a `lea`).

## 0x0019C2D0 CTrafficJunction::NextCar

FUNCTION: 0x0019c2d0
esc666: the "not pending" block holds both exits to the next car: `if (lane != 3) goto next;` and a second
`if (!(car->m_flags & PENDING)) goto next;` after the link loop. That second test is reached only from the
loop, so it reuses the byte the loop loaded (mov al,[car+0x4B]; test bl,al twice). One joined test after an
`if (!pending && lane == 3)` block is reached from three paths and tests memory again (29). esc265: lo before
hi, `while (p <= hi) { if (p < lo) break; ..}`, the UpdateLaneLink stand-in reads through path.
