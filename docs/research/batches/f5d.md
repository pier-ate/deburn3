# f5d: four offline-frontend near misses (0xDE220, 0xBEC10, 0x66C40, 0xEA220)

Result: 0 MATCH, 0 lost; 0xEA220 32 -> 23. tools/tuscore.py --cmp per TU: C_vt_003AB4D0 25/45 (0 changed),
C_vt_003AB578 5/7 (0 changed), flow_004 1/2 (0 changed), widgets_007 6/17 (1 better, 0 lost). Harness-only evidence,
no full-link claim. About 110 tool calls, ~30 builds (3-7 s each). No permuter, no ltcgfull, no full progress.py.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0xDE220 | 5249 | 33 -> 33 | NONMATCHING | 4 builds | fifth pass; three new forms, none moved the two leftovers (below) |
| 0xBEC10 | 2211 | 33 -> 33 | NONMATCHING | 1 build | operand-order ties; written order of CVec2 `*` does not reach the code |
| 0x66C40 | 1553 | 34 -> 34 | NONMATCHING | read only | 12 scratch-register rows at three sites, not one rotation |
| 0xEA220 | 1024 | 32 -> 23 | NONMATCHING | 16 builds | pi/180 as its own statement; `old` + re-read form of the time step |

## What worked (0xEA220, C_vt_003AB520::Slot0)

1. **A masked data-order bug.** The three angle expressions were `x * g * 720.0f * g_k3A1248` in one expression. VC
   moves the `extern const float` object in front of the other factors: ours multiplied `x * k * g * 720` (intro),
   `g * k * t * 180` (outro) and `r * g * k * 720`, the game `x * g * 720 * k` everywhere. harness.py masks the
   addresses, so the two in-place chains scored as equal rows; only `tools/dlldis.py` plus the map showed it
   (build/reports/datawrong.tsv lists the same thing as ORDER? rows). The fix is a statement of its own:
   `float angle = x * g * 720.0f; angle *= g_k3A1248;`. A `static __forceinline DegToRad()` helper does NOT help
   (the reordering runs after inlining), nor does a non-const object under another name. 32 -> 28.
2. **Which variable is the copy.** `float old = Raw(0x100); ... float t = Raw(0x100) + dt;` (the member read twice):
   `old` then has two references (definition, the `hi >= old` test) and is allocated after `hi`, which gives the
   game's XMM4 (old) / XMM3 (hi) and the load into XMM4 copied to XMM0. Measured: `t = old + dt` 28 (old XMM3,
   hi XMM4), `t = Raw; old = t; t += dt` 25 (registers right but the load lands in XMM0), `Raw = old + dt; t = Raw`
   31. 28 -> 23.

Left (23): the outro's first multiply (game `mulss xmm0,[g]` in place; ours `movss xmm1,[g]; mulss xmm1,xmm0`) and
the `al` / `edi` load order before FindGoalSlot. Tried without gain: `g * t`, `t *= g`, a re-read of +0x100, one
`angle` variable for both arms (35), `v` as the working variable (same code), `hi` re-read from the global, a
`plain` local for the bool argument.

## What did not move

- **0xDE220**: ZoomUV as a macro 346 (the zoom factor expression is evaluated per use); a named
  `CVec2 half = centre * s` inside ZoomUV compiles to the same code (so T1 is indistinguishable from a named local);
  `uv1 = centre * s; uv0 = centre - uv1; uv1 = centre * s + centre` 180 (centre and uv0 swap homes). Observation for
  the next reader: the game's top block and case 0 show the SAME pattern (operator* result `r` at 0x10 copied to the
  named object at 0x18), and both leftovers are about that pattern: the top copy's order and case 0's `r` slot.
  w11a / f1b's model stands; the cause is still open.
- **0xBEC10**: `*pivot * *size` in CursorSetImage compiles to exactly the code of `*size * *pivot`. The first text's
  x add and SetImage's size.x * pivot.x are one tie in opposite directions (which of two memory operands is loaded
  into the register when one of them is a stack slot that was just copied through an integer register).
- **0x66C40**: the three sites disagree in direction (id2's halves game ECX,EDX / ours EAX,ECX; online arm game
  ECX,EAX / ours EDX,ECX; the +0x1C compare game EDX,EAX / ours EAX,ECX), so there is no single live-EAX cause.

## New rule (proposed RULES.md line)

- (f5d) `x * g * 720.0f * g_k3A1248` in ONE expression: VC moves the `extern const float` object ahead of the other
  factors (ours `x*k*g*720`, the game `x*g*720*k`), and the address mask hides it in in-place chains. Write the
  degree-to-radian multiply as its own statement (`angle *= g_k3A1248;`); an inline DegToRad helper does not
  separate it. 0xEA220 32 -> 28. Check with `tools/datacheck.py --report` (ORDER? rows naming g_k3A1248) or
  `tools/dlldis.py` + case.map. Same lead, not applied (other TUs): 0xC6720 (C_vt_003AB530, two sites), 0xE3B70 and
  0xE8BC0 (C_vt_003AB500); 0xB9180 (C_vt_003AB478) is written `* g_k3A1248 * 360.0f` and esc599 found the split
  form there costs other rows.
- (f5d) A value kept from before an update: `old = member; t = member + dt` (member read twice) gives `old` two
  references instead of three; with `t = old + dt` it ties with a later three-reference float and takes the lower
  XMM register (0xEA220 28 -> 23).

## Helper calls added or removed

None. A TU-local `static __forceinline DegToRad` / `CosWave` existed only in scratch builds and was removed; no call
to an out-of-line helper was added or removed in any of the four TUs.

## Behaviour

0xEA220: the multiplication order of the three angles changed (float rounding only, now the game's order). No other
behaviour change.

## Merge items

None for shared headers.

## Files changed

- src/frontend/widgets/widgets_007.cpp: Slot0 body (three angle statements, `old` / `t`), its FUNCTION note.
- src/frontend/widgets/C_vt_003AB4D0.cpp, src/frontend/widgets/C_vt_003AB578.cpp, src/frontend/flow/flow_004.cpp:
  FUNCTION notes only (same code).
- No harness or header changes (harness/frontend/widgets/widgets_007.rdata.nogl.cpp was edited for one scratch build
  and restored).

## Follow-ups

- Apply the split-statement rule to 0xC6720, 0xE3B70, 0xE8BC0 (cheap batch work; score each with tuscore --cmp).
- 0xEA220: the outro product takes XMM1 where the game multiplies XMM0 in place; XMM1 holds g_fe_571ADC, dead in
  that arm. If the game's limit were still live there (a use the optimiser later removes) the product could not take
  XMM1: a lead, not tested.

## proposed config/symbols.csv rows

None.
