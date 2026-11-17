# w5c: physics/corona.cpp (FxCarEffects185360 0x185360, backup FxSpawnGlass 0x1824C0)

Harness: `src/physics/corona.cpp` + `harness/physics/corona.drv.cpp` + the other `harness/physics/corona.*.cpp`
(run through `tools/harness.py`, 6 s per build; scratch scripts under build/agent_w5c/, not part of the result).
tools/tuscore before/after: 23/54 score 0, 0 changed, 0 gained, 0 lost.

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x185360 FxCarEffects185360 | 3267 | NONMATCHING | 662 -> 662 | no source change kept; layout map below |
| 0x1824C0 FxSpawnGlass | 1119 | NONMATCHING | 51 -> 51 | no source change kept; layout map below |

No score moved. Both functions are already structurally right (760/739 and 285/285 instructions); what is left is
the order of the frame slots. This report records what does not move it and the two slot maps.

## 0x185360: what the diff is

`orig 760 insns, ours 739`; 164 stack-slot, 85 operand (mostly jump displacements and slot operands), 48 regalloc,
38 moved, 31 missing, 14 extra. The code flow, calls and constants are the game's. Differences, in order of weight:

1. Frame size 0xa8 (game) vs 0xb8: ours has a separate return slot for `vel = VelocityAt(&A)` (0x28); the game
   passes the vel slot itself (`lea eax,[esp+0xa4]` = vel at G 0x98), then copies `movaps xmm0,[eax]` into the same
   slot. `CVec4 vel = ((const CPlayerCar *)car)->VelocityAt(&A);` removes our temp and the frame becomes 0xa8
   (game), but the copy goes too and the score is 668. A temp declared as `CVec4 tmp = ..; vel = tmp;` (block or
   function scope), `vel.v = tmp.v`, `vel.v = VelocityAt().v`, vel in a block holding the rest of the body: all
   keep the 0xb8 frame (665-662). Not kept.
2. Slot order (below): this is the 164 rows.
3. Prologue: the game computes the surface table pointer through EDX (`xor edx,edx; mov dl,[ebx+0x190]; and
   edx,0xff; shl edx,4; add edx,table; mov esi,edx`, ESI/EDI pushed after the first stores), ours `movzx esi,..`
   with `push esi` first. Five index forms (`(unsigned char)`, `(unsigned)`, `(unsigned short)`, `& 0xFF`,
   `<< 4`) compile to identical code: register allocation, not source.
4. Harness conv line: callee 0x183140 FxGlassSpray183140 game regs[eax ecx] vs ours [ecx edx] (the game passes the
   first pointer in EAX and `mov ecx,3`; ours the pointer in EDX). Five earlier agents tried this in
   0x183140's own note (esc224/esc179); not touched.

### Frame maps (G = offset from esp right after `sub esp`, `push` depth removed; 16-byte objects sit at G = 8 mod 16)

Game, bottom to top: 4 asm float temps (MinF/ClampF a, b, r, +1) G 0x00/0x04/0x08/0x0c, sv 0x10, flag 0x14,
**U 0x18** (16), surf 0x30, h 0x34, **slot S38** 0x38 (16: Length() temp, off, upY, Q1, N, W), count 0x54,
**slot S58** 0x58 (P, V0, V1), **Q2 0x68**, t 0x7c, pts 0x80 (8), **A 0x88**, **vel 0x98** (also the return slot).
Holes at 0x28 (8 bytes), 0x48 (12), 0x78 (4): unreferenced dead locals.

Ours (frame 0xb8, `vel =` form), bottom to top: temps 0x0c-0x18, pts 0x1c, sv 0x24, **S28** (return temp, Length
temp, Q1...), **S38** (P/V0), **S48** (Q2), flag 0x64, **A 0x68**, **U 0x78**, **vel 0x98**, surf, h, count, t at
0x90-0xb4.

The sharing groups are the same on both sides (Length temp = off/upY/Q1/N/W; P = V0 = V1; Q2 alone). What differs
is only the order: the game has U at the bottom below the block slots, A/pts/vel on top; ours has A, U, vel
in a row above the block slots, and the long-lived scalars (surf, h, count, t) on top where the game interleaves
them into the 16-byte padding rows.

### What does not move the slots (all 662 unless noted)

- Names: U -> u / Z / a (with A -> U), A -> a / pos, pts -> zpts (esc669/670's name-ordered class does not apply:
  `tools/namesearch.py ... --slot 16 --solve-only` found 0 candidate assignments, round 1: 11 slots differ).
- Declaration order and scope of vel (first, last, own block with the rest of the body inside, assignment in an
  own block); U's initialisation moved after `rnd` (score 678: code moves, slots do not).
- The surface index forms of item 3.

## 0x1824C0: what the diff is (51)

`orig 285 insns, ours 285`: 22 stack-slot, 4 moved, 2 regalloc, 1 extra/missing/operand. Frame 0xf4 (game) vs
0xe4. Game, bottom to top (X = body esp offset, three pushes in): asm temps 0x0c/0x10/0x14(n1)/0x18/0x1c(n0),
v 0x20, e/f 0x30/0x40 (negate temp shares e), a 0x50 (spread lands in a's 0x54), w 0x60 (no references),
hv 0x70, rdir 0x80/0x90, rlife 0xa0/0xb0, RandPointInRange return 0xc0, RandVec4InRange return 0xd0, **0xe0
unreferenced 16 bytes**, **rest 0xf0 (top)**. Ours: ... rest 0x70, hv 0x80, rdir 0x90/0xa0, rlife 0xb0/0xc0, ret2
0xd0, ret1 0xe0. So the game has `rest` above both return temps and one more 16-byte object (the whole 0x10 frame
difference); the first call's return temp is the LOWER one in the game and the higher one in ours.

Tried now (all 51 unless noted; build/agent_w5c/batch4-6.py): `rest` declared and assigned after lo/before e,f
(98), or just before v (105); hv/rest as `Vec4Sub(w, hv)` (51); a named product (`CVec4 sc = rest * rf2`),
a named `p = Vec4Add(hv, rest * rf2)` at loop or function scope (51 each, the temp is copy-propagated away); r
declared at function scope, first, or after v (51); `v = RandPointInRange(..)` in a block (51); `CVec4 r =
RandVec4InRange` (72); the loop-invariant product left in the loop, `Vec4Add(hv, Vec4Sub(w, hv) * rf2)` (127, the
hoisted temp lands at 0x80, not on top). Together with esc668's list the source forms that exist are exhausted;
what is missing is a 16-byte object that the game keeps and ours does not have.

## Conclusions for whoever continues

- Both remaining diffs are slot ORDER, and in 20+ variants per function the order did not follow declaration,
  scope, names or named temporaries (named temporaries are copy-propagated away and change nothing). It looks
  fixed by the optimiser's own order; the only things that moved slots were changes that also moved code.
- The data one can still use: the two maps above. Candidate lever for 0x1824C0: a real second CVec4 consumer in the
  game that is dead after optimisation (the 0xe0 slot) which our source does not have; for 0x185360 the holes at
  0x28/0x48/0x78 are the same kind of dead local (three of them), so the original source declared locals that
  the optimiser deleted but whose slots it kept.
- Nothing to merge into headers. No rule is added to RULES.md (negative results only).

## Behaviour fixes

None.

## Merge items

None (src/physics/corona.cpp: only the 0x185360 note line was extended).

## Files changed

- src/physics/corona.cpp (the 0x185360 FUNCTION note only; code unchanged)
