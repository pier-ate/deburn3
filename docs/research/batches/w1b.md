# Batch w1b: physics/corona, physics/physics_002 (wave w1)

Result: 1 new harness MATCH (0x12D460), no MATCH lost. Everything else in the two TUs was already
at a deep local minimum (each carries 3-8 earlier escalation notes), so most of the time went into
negative results that are recorded below.

## Functions

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0x12D460 CPartFxEnd::EdgeAnchor | 443 | 26 -> 0 | MATCH | named row pointer used for ONE read, see "What worked" |
| 0x127CC0 PartBoxFromVerts | 1013 | 32 -> 32 | NONMATCHING | permuter 900 s (6 workers, ~9000 iters): no gain; FitBoxX written out directly: 145 |
| 0x183BD0 FxHitContact | 726 | 12 -> 12 | NONMATCHING | push-late of `push 0` at the two Func_150480 calls; see "Negative results" |
| 0x17E490 PlacementDirection | 184 | 22 -> 22 | NONMATCHING | permuter 400 s (--gen mix): no gain (earlier 540 s also nothing) |
| 0x129D00 CPartFx::Func_129D00 | 749 | 20 -> 20 | NONMATCHING | permuter 500 s (--gen mix, 12 workers): no gain; the two row-store `add ecx,edi` positions are the remaining rows |
| 0x181780 DoVehicleFire | 370 | 54 -> 54 | NONMATCHING | `unsigned char bit` / for / uchar n: 76 / 74 / 72 (all worse than `int bit`) |
| 0x12FEE0 Func_12FEE0 | 2077 | 22 -> 22 | NONMATCHING | looked at the tail diff only: game's hit[0] dirTime stores (+0x90..+0x9c) come first, ours sinks them past the epilogue pops; register homes (EBX/ESI) are the real cause, not attempted |
| 0x186D50 FxCrashSparks | 274 | 6 -> 6 | NONMATCHING | not touched (load-fill tie, 600 s permuter + 2 escalations already) |

## What worked (0x12D460)

The game keeps `m_pose` in EAX from early on and copies it to EDI only just before the last read
(`mov edi,eax` between the mulss and the addss). Ours homed it in EDI from the start. Declaring a named
row pointer

    CVec4 *tmp0 = m_pose->mats[0x1F].row;
    d.x = ((d.x - tmp0[3].x) * m_pose->mats[0x1F].row[0].Length()) + m_pose->mats[0x1F].row[3].x;

and using it for the FIRST origin read only (the later reads still go through `m_pose->...`) reproduces
that. Using it for the last read instead: 10; for the Length() call or for both reads: 34; a
`CMatrix *` or `CVec4 *o = &row[3]` in place of the row pointer: 10. Together with `unsigned int a`
(the permuter found this) and `wide`/`b` stored in the order `a, wide, b` in case 0, and returning through
`diff` instead of a separate `r`, the function is a MATCH (26 -> 10 with the permuter's finds, 10 -> 0 by hand).

How it was found: `tools/permuter.py physics/physics_002 0x12D460 --time 500` went 26 -> 10 in 32 s
(float_literal + swap_adjacent + swap_adjacent; the useful part was the `tmp0` row pointer, `unsigned a`
and the case-0 order; its `if (1 != 0U)`, `tmp1 = edge`, `0.5` double were junk and were not kept). The
rest was variants (tools/tryfn.py --variants): the pointer's use site decided it.

Generalisation (a rule worth a line in ltcg-matching.md, "ptrcopy lever, use-site form"): when the game
copies a live pointer to a second register LATE (`mov edi,eax` after a use through EAX), declare a named
pointer for the base and use it for exactly the early group of accesses; keep the later accesses as
re-reads through the member. Which use gets the pointer decides whether the copy is early or late
(esc672 found the copy form; this is the use-site refinement). tools/ptrcopy.py rows left in my TUs:
0x130C80 (MISSING, +0x32A `mov edx,ecx`), 0x184BE0 (MISSING, +0x6B0 `mov ecx,ebx`), 0x12A210 (REG, +0x8A).

## Negative results (so the next agent skips them)

- 0x183BD0 (12, only `push 0` placed before `add edx,0x30` at both Func_150480 calls; the game after):
  rebuilt the harness stand-in (harness/physics/corona.p407.cpp, CTrackAudio::Func_150480) three ways.
  (1) A stand-in shaped like the real body (early outs on +0x8DF/+0x680/+0x8D0, volume pick by the flag,
  `CgsSoundParams params` with the out-of-line ctor in its own harness file, `&params` escaping, an opaque
  call): conventions agree (this=EAX, pos=EDX, t=XMM0, flag on the stack, ret 4) but the score stays 12,
  push still early. Without the escaping call the 0x1CD180 constructor is inlined and pos moves to the
  stack (62). (2) The full real body (own Jitter/FindBankSound stand-ins): the target's own convention
  changes (cue/car homes move), 154. (3) `#include "../../src/audio/audio_015.cpp"` into the stand-in file:
  duplicate definitions with corona.drv.cpp/p570.cpp and ~30 unresolved externals, link fails (the corona
  link has no /FORCE:UNRESOLVED). The harness stand-in was restored to its original text; the push-late is
  therefore not an effect of the callee's body shape that a stand-in can reach cheaply. The real body in
  audio_015 does give the push-late at 0x14E960 (0x14EA3D), so the cause is something in 0x150480's real
  clobber/read set; lead: try a stand-in that also reads/writes the memory the real body touches
  (the sound manager globals) rather than only its own fields.
- 0x127CC0 (32, the four divisions load the denominator before the numerator): the numerator/denominator
  forms were exhausted by earlier agents; two more: FitBoxX replaced by the expression written out
  directly with the pointer args gone (145, much worse), and `t` as a shared outer local (145).
- 0x181780 (54): `unsigned char bit` (76), `for` with `unsigned char bit` (74), counter as unsigned char
  with decrement in the body (72): all worse than the committed `int bit` do-while (54).
- Permuter, one at a time in the background: 0x127CC0 900 s no gain; 0x17E490 400 s no gain; 0x12D460
  26 -> 10 (see above).

## Merge items

- ltcg-matching.md / RULES.md (one line): "Late pointer copy (game: use via EAX, then `mov edi,eax`, then a
  last use via EDI): a named pointer to the base, used for the FIRST group of accesses only, the later reads
  through the member again (0x12D460 26 -> 0 with `CVec4 *tmp0 = m_pose->mats[0x1F].row; d.x = (d.x - tmp0[3].x) * row[0].Length() + m_pose->mats[0x1F].row[3].x`; the pointer on the last read: 10, on every read: 34). Plus `unsigned int a` for an array index set in a switch."
- No header, symbols.csv, or shared-harness changes were needed.

## Files changed

- src/physics/physics_002.cpp: CPartFxEnd::EdgeAnchor (0x12D460), annotation and comment.
- harness/physics/corona.p407.cpp: edited during the 0x183BD0 experiments and restored to its original
  content (a byte-for-byte rewrite from the saved copy); harness/physics/corona.cgsparams.cpp was created
  for an experiment and deleted.

Behaviour changes: none (0x12D460 computes the same value; the pointer only changes which register is used).

## Follow-ups

- 0x183BD0: see the lead under negative results.
- 0x12D460 pattern is worth trying on the three ptrcopy.py rows above and on other `mov reg,reg` pointer
  copy mismatches in NONMATCHING functions (`python tools/ptrcopy.py --all`).
- The permuter's best.cpp for 0x12D460 shows the tool finds this class (named pointer + operand types) in
  seconds when the function is small; running it on every NONMATCHING function < 500 bytes with a score
  <= 30 is cheap.
