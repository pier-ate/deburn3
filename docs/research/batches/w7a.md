# w7a report: CMatrix::Rotation 0x11900, V04 0x15C130

va | size | status | attempts | note
0x11900 | 0x1E6 | NONMATCHING | ~40 | Rotation 96 -> 37 (harness). Frame, splat order and slot layout now the game's; XMM6 still used
0x15C130 | 3256 | NONMATCHING | ~4 | V04 unchanged at 228 (Rotation was not its blocker)

Full tree (progress.py --jobs 6) before/after: 3452 -> 3452 matched, `build/matchdiff.py` shows 0 lost, 0 gained
(build/w7a_before.json, build/w7a_after2.json). One interim run showed 61 "lost" in score/score.cpp: that was a
`LNK1141 failure during build of exports file` (concurrent builds), not a result; re-running `progress.py score/score`
gave 61/73 as before, and the final run is clean.

## What changed (include/core/matrix.h, CMatrix::Rotation; src/core/vec4.cpp annotation)

```
CVec4 diag = n * n;
diag = -diag + 1.0f;
diag *= t;
CVec4 cross; cross.x = n.z * n.y; cross.y = n.z * n.x; cross.z = n.x * n.y;
cross *= t;
CVec4 ns = n * s;            // was `n *= s` in place
... r.row[..] use ns.x/y/z instead of n.x/y/z
```

Block map (game 0x11900):
- +0x00-0x2c: prologue, degrees*pi/180 -> [esp+0x14], axis copied to n at [esp+0x40], call Normalise (0x11640, EAX).
- +0x31-0x41: fsin -> [0x1c], fcos -> [0x18] (x87).
- +0x45-0x6a: n*n (mulps) stored in the diag slot [0x20]; `this` of operator- spilled to [0x14] (esi reload).
- +0x6e-0x8c: operator- inline asm (sign 0x80000000 at [0x18]) into [0x30].
- +0x91-0xbe: t splat (local [0x18]) BEFORE the 1.0f splat (local [0x14]); `(neg + 1.0f) * t`; diag stored to [0x20].
- +0xb8-0x138: cross.x/y/z (y*z, z*x, x*y) to [0x30..0x38], `*= t`, n*s into [0x40] (n slot).
- +0x13e-0x1c0: the nine matrix entries, w zeroed, copied to the return slot by rep movsd.

Findings (rule candidates; evidence below):
1. **`n *= s` in place made n the highest-count local (lowest address, 0x20) and shifted the other two slots**: the
   game's frame is {n*n, diag} at 0x20, {neg, cross} at 0x30, n at 0x40. A separate `CVec4 ns = n * s` lowers n's
   count (its three late reads move to ns) and the frame becomes the game's (96 -> 38, stack-slot rows 10 -> 0).
   This is w6a rule 1/2 applied: when a local sits in the wrong slot rank, split an in-place `x *= s` into a new
   local rather than renaming.
2. **Disjoint-lifetime sharing follows first fit by priority**: writing `CVec4 diag = n * n; diag = -diag + 1.0f;
   diag *= t;` (one local, reused) puts diag in the n*n slot as the game does; `CVec4 diag = (-(n*n)+1.0f)` puts it
   in the negation's slot (96 -> 73).
3. **Splat order**: `diag *= t` / `diag = diag * t` after `diag = -diag + 1.0f` as separate statements gives the
   game's t-splat before the 1.0f splat (96 -> 75 together with 2); the one-expression `diag = (-diag + 1.0f) * t`
   is 60 (1.0f splat first). So the "game splats t before the 1.0f" item of the old note is solved by statement split.
4. Operand order inside `cross.x = a * b` and the order of the three cross statements are canonicalised by the
   compiler: 6 orders x 8 operand spellings = 37/38 only (the one `n.z * n.y` spelling is worth 1).

Still left (score 37): the game schedules `movss xmm0,[n.z]` BEFORE the `movaps [diag],xmm5` store, ours after it
(ours keeps y/z in XMM4/XMM5, game XMM4/XMM0). With z in XMM5 the n.x load lands in XMM0 and the x*z / x*y pair needs
a copy (`movaps xmm6,xmm0`): that is the XMM6 clobber `tools/xmmclobber.py` reports (game XMM0-5, ours 0-6). Tried
without effect: float locals for n.x/n.y/n.z (38), `ny, nz` loaded before `diag *= t` (38), cross.x before
`diag *= t` (91: cross takes another slot), `ns` before cross (92), a named `neg` local (37), `diag = diag * t` (37).
Not tried: the permuter (the function lives in a header, tools/permuter.py works on src bodies; it would need a
src-side copy of Rotation in a scratch TU); lead for it: only the diag store / z load position and the register of z.

xmmclobber on V04: Rotation `MORE` (ours also XMM6), Orthonormalise `MORE` (ours opaque `ALL`; a different item).

## V04 0x15C130

Rotation 96 -> 37 did not change V04 (228 before and after): the remaining rows are the EBX/EDI homes (game: out in
EBX, car in EDI, out+0x20 spilled to [esp+0x10]; ours: car in EBX, out+0x20 mutated in EDI) and the register
renames that follow, not XMM renames. The note's blame on Rotation is incorrect for the 228.
Retried the `switch (m_74) { case 2: m_74 = 1; break; default: m_74 = 2; }` toggle: the block is exact but the
m_89 arms then lay out differently (409; rows after +0x48d shifted), reverted. Remaining structural rows in the
228: the m_88 merge (`movaps xmm4,xmm2; movss [esp+0x68],xmm4; jmp` extra in the switch form), the `or ecx,0x3f800000`
register in UnitSignF, and `mov esi,[esp+0x10]` (game reloads the spilled quat pointer; ours reloads `out` into EBX).
Follow-up lead: the pointer priority: car (a load from g_slotCars[..]+0x204 used by 6 call arguments and the
rows copy) must outrank `out`; `out+0x20` needs to be a spilled CSE temporary rather than an induction-style add on
the register that holds out.

## Merge items / files changed
- include/core/matrix.h: Rotation body (above). Only file under include/ touched.
- src/core/vec4.cpp: annotation note of 0x11900 (96 -> 37, tried list).
- src/camera/players.cpp: unchanged (switch experiment reverted).
- docs: candidate RULES.md line: "a local that sits at the wrong frame rank because an in-place `x *= s` re-reads it:
  split into `y = x * s` (0x11900 Rotation 96 -> 38, matrix.h); a one-expression `(a + 1.0f) * t` splats 1.0f
  first, `v = a + 1.0f; v *= t` splats t first (0x11900)."
- Proposed config/symbols.csv rows: none.
- Scratch: build/agent_w7a/ (try.py sweep scripts, logs); safe to delete.
