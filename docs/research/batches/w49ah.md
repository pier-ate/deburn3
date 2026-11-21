# w49ah (Opus escalation tier): structural repair of six NONMATCHING drafts

Scores from `tools/tuscore.py` before / after (harness builds via `progress.py --force <tu>`); every TU: 0 MATCH lost.

| va | function | before | after | note |
|----|----------|--------|-------|------|
| 0x17F360 | CB3EffectsManager::Func_17F360 | 181 | 172 | store order z, x, y in FxWobble (x computed before the vector copy) |
| 0x1868A0 | FxHitSparks1868A0 | 178 | 170 | `v = r * K; v += K * 0.5f;` in two statements (VC factored the one-line form) |
| 0x183140 | FxGlassSpray183140 | 172 | 170 | `_mm_add_ps(RandPointInRange(..).v, (q * s).v)` |
| 0x163A90 | SmoothTangents | 179 | 179 | no change (while form, same) |
| 0x161DE0 | KfsLoadStep | 171 | 171 | CONV_EXPOSE(buf) 193, reverted |
| 0x1742F0 | AILaneLength | 178 | 178 | b-before-a 184, reverted |

## Levers / findings

1. **VC factors `r * K + K * 0.5f` into `(r + 0.5f) * K`** when K is a global read twice with no store between (x87
   path: `fadd [0.5]; fmul [K]`). The game has two loads of K (`fmul [K]; fld [K]; fmul [0.5]; faddp`). Writing the
   expression as two statements (`float v = r * K; v += K * 0.5f;`) blocks the factoring: 0x1868A0 178 -> 170, and the
   x87 block now matches row for row. Candidates elsewhere: any NONMATCHING function with `a * G + G * c` over one
   global where the game has two loads of G (`fld [G]` twice).
2. **Call operand first in a commutative `_mm_add_ps`**: `_mm_add_ps(RandPointInRange(..).v, (q * s).v)` is 2 points
   closer than the call as the second operand (ours still multiplies before the call; the game's `call; movss xmm0,[s];
   shufps; mulps; addps` multiplies after it, and keeps q in its own frame slot across the call = the 0x10 frame gap).
3. **Induction anchor of an unrolled slot loop follows the statement order, not the field** (0x17F360): with the
   `time` store first the pointer anchors on slot1.def, with it last on slot1.v, the game's is slot0.v.z (+0x78).
   `unsigned i`, `i != 24` (no unroll: 385), and a nested 3x8 with `s += 8` change nothing; the `jmp head; pad` before the
   loop (a jmp over the head pad; the game's head is unpadded at +0x35) is the same artifact as in SmoothTangents.
4. Negative results (do not repeat): FxGlassSpray named `jitter` temp 194, `w = Rand..; w.v = add(q*s, w.v)` 176,
   `q = Vec4Add(v0, diff * r)` 182; FxHitSparks pose-first declaration 188; KfsLoadStep `CONV_EXPOSE(buf)` 193;
   AILaneLength `b` declared before `a` 184; SmoothTangents `while` instead of `for` 179.

## Proposed RULES.md line

- (w49ah) `r * K + K * 0.5f` over ONE global K compiles to `(r + 0.5) * K` (`fadd; fmul K`, VC factors the shared load); the game's two `fld [K]` loads = two statements `float v = r * K; v += K * 0.5f;` (0x1868A0 178 -> 170, the x87 block matches). A call operand written FIRST in `_mm_add_ps(Call(..).v, (q * s).v)` is closer than second (0x183140 172 -> 170). The induction anchor of an unrolled 24-slot loop follows the first-referenced field of the body (0x17F360: z, x, y store order 181 -> 172; the game's anchor v.z at +0x78 not reproduced).

## Files changed

- src/physics/corona.cpp (FxWobble store order, FxGlassSpray183140 add operand order, FxHitSparks1868A0 two-statement v; FUNCTION notes)
- src/camera/cameratuning.cpp (FUNCTION notes only)
- src/ai/ai_016.cpp (FUNCTION note only)
