# Batch w2c (wave 2, agent c)

TUs: cg1/render2d/render2d_005, cg1/math/math_001, camera/C_vt_003A93D0, fx/C_vt_003B122C.
Harness total 3445 -> 3449 (progress.py per TU: render2d_005 34 -> 35, C_vt_003A93D0 10 -> 11, C_vt_003B122C 17 -> 18; math_001 unchanged 20/27). tuscore --cmp on the three changed TUs: 0 lost.

## Functions

| va | name | size | before -> after | status |
|---|---|---|---|---|
| 0x159D60 | CCamRig::Start | 288 | 14 -> 0 | MATCH |
| 0x1C4320 | DrawFeIcon | 495 | 11 -> 0 | MATCH (permuter, 44 s) |
| 0x17DB20 | BreakerSlotShare | 178 | 25 -> 0 | MATCH (permuter, 7 s) |
| 0x159E80 | FlowShotSetup | 424 | 16 -> 2 | NONMATCHING (the byte m_d0 / dword m_c4 stores are swapped; source order d0,c4 gives 4) |
| 0x1C5500 | DrawFeCaptionTextB | 690 | 14 -> 7 | NONMATCHING |
| 0x1C2BC0 | Draw2DTextBoxA | 461 | 43 -> 16 | NONMATCHING |
| 0x1C1060 | FeWrapLine | 496 | 15 -> 15 | NONMATCHING (permuter 240 s, no gain) |
| 0x1C2790 | SetupTextBox | 331 | 19 -> 19 | NONMATCHING (permuter 240 s, no gain) |
| 0x17D1F0 | CModelFx2::Update | 1430 | 18 -> 18 | NONMATCHING (permuter 240 s, no gain) |
| 0x1B0C80 | ClipPolyPlane | 540 | 51 -> 48 (permuter only, not applied) | NONMATCHING |
| 0x17CBB0 CModelFx1::Update, other math_001/render2d >= 94 | | | not attempted | |

## What worked (candidate rules)

1. Start 0x159D60 (14 -> 0). Two sources of the diff, both fixed with CVec4's user operator= (include/core/vec4.h: operator= takes the temporary by reference and returns by value):
   - `m_a0 = *pos;` instead of `m_a0.v = pos->v;`. With `.v` the compiler CSEs &m_a0 (kept in EBX across Select for the later `TransformPoint(m_look, m_a0)`) and forms `lea ebx,[edi+0xA0]` in front of the store, storing through [ebx]. With operator= the store stays `movaps [edi+0xA0]` and the lea lands after it, as in the game.
   - `m_mat.row[3] = TransformPoint(m_look, m_a0);` (assigned: esc179's [eax] read) with `CVec4 *p = &m_mat.row[3];` declared after it, so `lea esi,[edi+0x70]` comes after the call. The old `const CVec4 &t = TransformPoint(..); p = ..; p->v = t.v` read the result slot ([esp+0x18]) and hoisted the lea; `*p = TransformPoint(..)` with p declared first still hoisted the lea (19).
2. Source-text transformations that the permuter found and that change scheduling without changing behaviour (pure code only):
   - `if ((g_k3A69C4 > times) == 0)` instead of `float k = g_k3A69C4; if (!(k > times))` (BreakerSlotShare): the slot==0 `sete` moves before the comiss. A permuter run found it in 7 s after four agents' hand variants (`k inline` with `!(..)` was tried before and gave 25).
   - A dead assignment plus the same product recomputed (`CVec2 off; ... off = *size * pivot; at = *pos + *size * pivot;`) in DrawFeIcon, as esc596 did for 0x1C4510: it fixes the operand order of the x product. `Vec4Min(out.colour * xf->tint, white)` with no named `tint` local.
   - FlowShotSetup: `CRigStartView *v = (CRigStartView *)((CCamRig *)out);` (cast from the parameter, not from `rig`) took 21 -> 2 when combined with the scoped blocks. Reading from the parameter gives the compiler a different pointer-copy structure: worth trying on other functions that hold two views of one `this`-like pointer. The same file's scoped blocks for `m` and `p` are esc667 rule 1 applied.
3. permuter notes: `tools/permuter.py` needs the function itself right after the `// FUNCTION:` annotation (comment lines are fine, `struct X;` forward declarations and struct definitions are not: "no function definition after the anchor"). I moved `struct CFlowEntry; struct CFlowShotCtl;` above the annotation in C_vt_003A93D0.cpp for FlowShotSetup; Start (struct definitions between annotation and function) still cannot be permuted. The permuter's result file best.cpp is a tidied copy and is not always the exact text that scored: for FlowShotSetup three of its changes reproduced only after the `v` cast was copied too (21 until `(CCamRig *)out` was written). Apply a best.cpp in full, textually, before judging it.
4. Hand variants that did not help (not worth repeating): DrawFeCaptionTextB size as `CVec2(ctx.x*spr.x, spr.y*ctx.y)` 103, y2 named before y1 62; BreakerSlotShare `sw` before `k` 25; FlowShotSetup `m_a0 = TransformPoint(...)` 16 -> 16, `m_d0` store before `m_c4` 4.

## Merge items

None for shared headers. Suggested rule line for docs/RULES.md / ltcg-matching.md: "a CVec4 store through the user operator= (`m_a0 = *pos`) keeps the field's own address; `.v =` stores through a CSE'd address register (0x159D60)" and "`(a > b) == 0` instead of `!(a > b)` can move a sete before the comiss (0x17DB20); try both spellings of a negated float compare".

## Files changed

- src/camera/C_vt_003A93D0.cpp (Start, FlowShotSetup, two forward struct declarations moved above FlowShotSetup's annotation)
- src/cg1/render2d/render2d_005.cpp (DrawFeIcon, DrawFeCaptionTextB, Draw2DTextBoxA)
- src/fx/C_vt_003B122C.cpp (BreakerSlotShare)
- docs/research/batches/w2c.md

No behaviour-changing fixes: every edit is a rewrite of pure code (operand order of a commutative float sum, a dead local, a recomputed pure product, local order).

## Follow-ups

- FlowShotSetup 0x159E80: score 2, only the m_d0 / m_c4 store order left. Try `bool`-typed m_d0 reads, or putting the m_c4 store in its own block like m_c8.
- DrawFeCaptionTextB 0x1C5500 (7) and Draw2DTextBoxA 0x1C2BC0 (16): a second permuter pass from the new base (in the repo, with the current source as start).
- math_001 0x1B0C80: the permuter reached only 48.

## Proposed config/symbols.csv rows

None.
