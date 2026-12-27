# Matching notes: src/vehicle/aicarphysics.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00104840 HEADER_INLINE

FUNCTION: 0x00104840
A header inline (include/vehicle/playercar.h), out of line in every caller: a COMDAT, so the callers
assume it clobbers EAX/ECX/EDX (esc227).

## 0x001049A0 CVehicle::Func_1049A0

`((CCarSlot9Base *)this)->CCarSlot9Base::Func_11A8F0((CPlayerInput *)racer);`
0x11A8F0: the base's slot 6 (esc681)

## 0x00104A90 CAICarSlots::Update

FUNCTION: 0x00104a90 (g_worldTime escapes in the driver (esc274): the game loads it right after the 0x1204C0 call)
Virtual slot 0 of the shared car interface (this=ECX, one stack argument): per-frame update of the slot-bound car:
follow-racer state, the reset flags, then either the idle blend or the velocity nudge along the car.

esc679: the CVehicle members directly here and at SetVelocityRatios below: under inline_depth(0)
playercar.h's forwarders are not expanded, and the whole-program link called out-of-line copies.

`((CCarSlot9Base *)this)->CCarSlot9Base::Func_11BE50(arg);`
0x11BE50: the base's slot 0 (esc680)

## 0x00104D30 CAICarSlots::Controls

q30x: the AI car's virtual functions, written out (vehicle/cartables.h).

## 0x00104E20 CPlayerCar::Func_104E20

l1v 6 -> MATCH: case 3 has its own store order (m_on before m_dur); the other four keep StartSlotEase's.
FUNCTION: 0x00104e20
(matched; earlier notes: 6; h3e no change, 14 forms of StartSlotEase: m_dur through a pointer puts case 3 in the
game's order but moves the reload in the other four (38), m_on before m_dur 44-48, m_cur from m_dur 58-81; h2e 167 -> 6: SetSlotLevel for both store triples (value read before the first store, 163), SlotIsIdle on &rec[slot] (156), the five cases through StartSlotEase instead of ca / cc locals and a shared tail (61: car lands in ESI, the slot in EBX, the early return keeps its own stores), m_dur before m_b in it (36), `1.5f *` in front (23), m_timer through a named pointer (6). Left: case 3 stores m_dur before m_on. The notes below are superseded: f42k:stmtsweep scores 150 with the tail's `car->m_1404 = 0.0f` after the m_1400 store, NOT kept: the game's tail stores are in this source order (0x1404, 0x1400, 0x1414, the value through XMM0; ours copies it through EDX / EAX) and the moved form emits them in another, so the gain is a side effect elsewhere; a float local for cur->m_out (first, or between the stores), a chained assignment, cur->m_out read twice: 154-167. w57b 242 -> 167: ROOT CAUSE of the key reloads was the single CSlotTables struct: a store to value[slot] (variable index) may alias keyLo/keyHi of the same object, so every CRandom step stored b and reloaded; the game has SEPARATE globals (value[7] 0x478934, rec[6] 0x478950, flagA 0x4789F8, the generator 0x478A10, flagB 0x478A18), now g_slotValue/g_slotRec/g_slotFlagA/g_slotRand/g_slotFlagB: b stays in ESI across the three steps. Left: car is EBX in ours / ESI in the game and the slot EDX in ours / EBX in the game (the game puts the slot in a callee-saved register because eax/ecx/edx are busy with the key chain, rec pointer and a temp; ours puts the hi-word temp in a callee-saved one), so the m_2412 early return still merges its stores into the tail (ours pushes EBX at entry); tried w57b: rec tested through g_slotRec[slot].m_04/.m_18 (198), CONV_STACK removed + the function address in the driver's escape array (same code). Earlier: structure and constants match, schedule does not: the game keeps `this` in ESI, the slot in EBX, the key halves live in registers across the three steps (lo stored each step and re-read for the high half, hi stored only after the last: the key is not aliased by the float tables, ours stores hi every step and reloads), and the rec pointer is formed after the m_04/m_18 tests; a separate key object (g_slotRand) removed some reloads but not the rest; tried: five full case bodies, shared tail via ca/cc locals, CRandom through the table, separate CRandom object; esc432 287 -> 280: `int slot` (game movsx ebx + `test bl,1`), `0.0f >= rec->m_cur` (comiss 0,[m_cur]; jb), m_1404 stored after the cur reload. Left, the main cause: the game returns from the m_2412 block BEFORE `push ebx` (shrink-wrapped; its 1404/1400/1414 stores are an identical copy of the tail's, not merged), ours pushes EBX at entry, keeps the byte constant 1 in BL (`mov bl,1` for the 1446/1528 stores and `test bl,dl` for slot & 1) and tail-merges the early stores into the end; reading m_cur into a local first 306; esc635 280 -> 242: behaviour fix, the flagB switch's default skips the ease-record stores (goto past them), as the game's ja 0x105071 does)

esc635: the game's out-of-range flagB (ja 0x105071) starts no ease and goes straight to the flagA update

## 0x00105340 CPlayerCar::Func_105340

FUNCTION: 0x00105340 (h1e 120 -> MATCH: (1) the near-racer tests are two inlined CRaceProgress
members (TimeSinceMarkA 0x198190's body and a last-met getter) that reach the racer through the progress back
pointer +0xC8: the two arms' opponent loads are then different trees and VC no longer hoists them above the mode
test (92); (2) the pedal arms written out per arm, no shared labels: VC lays the arms out and merges the tails as
the game does (71); (3) `else ramp = 1.0f` instead of an initialiser (65); (4) the sign union MATCH_VOLATILE (58);
(5) the spelling of the two arms' last-met tests (13); (6) matching: the five redundant parentheses in the body
(`revving`, the 5 mph test, `ramp`, the g_5A3A10 test, the 13.4112f test) decide which operand of the two
`+0x5F0 + window` sums is loaded first; without them 13, with other subsets 0 / 2 / 13 / 55 / 60.
esc441: the ClampedDotR stand-in must be opaque: the game re-loads 0/1/-1 after that call)
Steering and throttle/brake for the AI-driven car (this=EDI; called from Func_104D30 when the racer's mode is 1): a
reverse/recover countdown (+0x157C), a standstill detector (+0x1578), the steering from the driver's angle
(drift lock when drifting) and the pedals from the speed difference to the target, with the ramp timer at +0x1574.

`static float g_41A4AC = 0.5f;`
0x0041A4AC (.data; q34x: a function static)

## 0x00105AA0 CPlayerCar::Func_105AA0

Picks the local racer nearest to the followed car (and its section), then derives the follow/blend flags and the
0x1534 ramp from 0x105FC0's result.
The nearest local racer (squared distance into m_1560 per racer) that is inside a world stream.
esc437: best and nearest are the caller's locals, updated through the pointers (the game keeps both in
their stack slots, initialised at entry: [esp+4] = FLT_MAX, [esp+0x10] = 0).

## 0x00105BD0 CPlayerCar::Func_105BD0

n4x 51 -> 0: `out` used in place behind the join (no a / b / x / z locals: copies of its members exchange the registers of z and the zero),
the two "off" tests in one `||`, and `s->m_1568->m_2198 = out.a != 1.0f`. The three belong together: with the locals that store costs
104-111. Kept from earlier rounds: one counter for both loops, the same block in both arms, `CRacer *r` in the loop
(docs/research/batches/n4x.md).
FUNCTION: 0x00105bd0

## 0x00106150 CPlayerCar::Func_106150

FUNCTION: 0x00106150
sv80_08: ZeroForcesV, an `int slot` copy of m_218 and an __m128 zero with .v stores. esc138: the flags
read-modify-write goes through a pointer local, which keeps the second `m_212 = 0` after it (as a
member store it was hoisted above the `or`).

## 0x00106290 CPlayerCar::Func_106290

FUNCTION: 0x00106290
esc136: the forces are zeroed through CPlayerCar::ZeroForcesV (stores through the derived `this`); with
the base-class CCarFields::ZeroForces the 0x11F890 pushes were interleaved with the movaps (14).

`CB3AICar::Func_1709F0((CB3AICar *)s->m_racer, *((bool *)&g_raceState + 0x16));`
esc199: byte at 0x73A19A (CRaceState +0x16)

## 0x00106370 CPlayerCar::Func_106370

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
