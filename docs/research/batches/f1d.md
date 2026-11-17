# f1d: sweep of the w14d lever (callee as a COMDAT: `extern inline`)

0 MATCH, 0 lost; whole tree 3454 matched unchanged (progress.py per TU, tools/tuscore.py --save/--cmp on every TU
whose harness or source was touched). Five NONMATCHING functions got closer, one 2 worse (kept on purpose, see below).

## Method

`tools/xmmclobber.py` has exactly one `FEWER!` row (0x166790 -> Apply) and `tools/spillscan.py` rows are all callees
that are already HEADER_INLINE or `extern inline` (esc514/516/519/225), so the scanners are exhausted. New scanner
`tools/xmmkeep.py` (written this batch, no compile, ~3.5 min tree-wide, -> build/reports/xmmkeep.tsv): per NONMATCHING
function and per call, the XMM registers written before and read after the call with no write between (linear scan,
game vs our last harness build), plus the callee names and registers on our side. KEEP = ours keeps a register live
across more calls / a register the game does not; LOSE = the reverse. 62 KEEP rows tree-wide (non-lowprio); the useful
ones are the rows where the game keeps NOTHING (game_calls 0) or ours keeps a register above the game's highest.
False positives: register renumbering (game xmm4/5 vs ours xmm5/6: same count, no lever); a mis-named row when the
annotation's following definition is a helper (0xCF2E0 is listed as DropOneShotShift).

## Functions

| va | size | status | before -> after | change |
|---|---|---|---|---|
| 0x166790 | 1182 | NONMATCHING | 195 -> 187 | harness/race/race_001.standins.cpp: `CFlowSnapshot::Apply` stand-in `extern inline __declspec(noinline)` (the xmmclobber FEWER! lead; game body clobbers XMM0, ours kept XMM1 across 6 sites) |
| 0x165FA0 | 759 | NONMATCHING | 32 -> 30 | same change |
| 0x1AF980 | CCollMesh::Query | NONMATCHING | 304 -> 302 | src/cg1/math/math_001.cpp: `SlabClip` (0x1B0330, MATCH, `__stdcall`, writes XMM0-3) defined `extern inline __declspec(noinline)`: ours kept the 0.0 constant in XMM6 across the three clip calls, the game re-xors XMM1 |
| 0x1AFC90 | CShotTree::Cast | NONMATCHING | 284 -> 274 | same change (xmm6 across SlabClip x4 gone) |
| 0x19F560 | CTrafficCar::UpdateSpeed | NONMATCHING | 510 -> 505 | src/world/trafficmodels.cpp: `TrafficCarGap` (0x1A0F50, MATCH) `extern inline __declspec(noinline)`: three constants hoisted into XMM4-6 after the Func_111750 call (`subss xmm0,xmm4`) go back to memory operands as in the game |
| 0x125E20 | Func_125E20 | NONMATCHING | 334 -> 336 | harness/traffic/C_vt_003B1188.wheels.cpp (and traffic_001.tow.cpp, 0 change there): the `CCarEntity::TorqueAt` stand-in `extern inline __declspec(noinline)` like the real body in src/vehicle/vehicle_002.cpp. The kept xmm4/xmm6 are gone and the instruction count is closer (359 vs game 358, was 357), but the score is +2 and the frame still 0x208 vs 0x1e8; kept as the faithful form |

## No effect (reverted, nothing left in the tree)

- `CPartFx::PartMatrix` 0x128860 (physics_002) `extern inline`: 0 of 58 functions changed.
- `TrafficCarJitter` 0x19FEC0 `extern inline` next to TrafficCarGap: no further change.
- `CCarEntity::ApplyImpulseCapped` stand-in (harness/vehicle/surfaces.traffic.cpp, the src copy in playercarrumble.cpp is
  already `extern inline`) and `Func_10F8D0` (the two-body twin of 0x106720) `extern inline`: 0 changed in surfaces (23/37).
- Looked at, not the lever (ours' register numbers differ, same count kept): 0xCD350, 0x50F60, 0xE2D80, 0x171E30,
  0x1A4710, 0xF1410, 0x12B390, 0xEFF90 (the game keeps the same number of registers one index lower: a
  register-allocation order issue, not a clobber set).
- Game keeps nothing / ours keeps something, but no cheap callee fix: 0x2DF00 DrawEATrax (game zero in xmm7 from entry:
  allocation), 0x18A170 (805, other diffs dominate), 0x7C210 (IntToWStr is already COMDAT; the xmm1 is the constant
  `[0x3b1f8c]` the game reloads after each FormatTextArgs), 0x177B90 EdgeNodeClear (RoadLinkReaches / ClearAhead /
  LanesAreSideBySide@xmm0: ai_016 callees, not tried), 0xCE2B0 (Find@xmm1), 0xF2570 / 0xB6F90 (Flush2D / SetPalette).

## New rule (one line for docs/RULES.md)

(f1d) Where `tools/xmmkeep.py` shows ours keeping an XMM register across a call the game does not (KEEP, esp. the game
keeping none, or ours hoisting constants into XMM4-6 after a call): the callee is a COMDAT in the game. Cases that
moved: SlabClip 0x1B0330 (0x1AFC90 284 -> 274, 0x1AF980 304 -> 302), TrafficCarGap 0x1A0F50 (0x19F560 510 -> 505),
CFlowSnapshot::Apply stand-in 0x15B170 (0x166790 195 -> 187). It is a cheap try (one definition, one TU re-score) but
the gain is small when the caller has other differences; 4 of 9 tries moved nothing (PartMatrix, Jitter,
ApplyImpulseCapped stand-in, Func_10F8D0).

## Merge items

- docs/RULES.md: the (f1d) line above; the w14d line's "Lead ... 0x166790 -> 0x15B170" is now done (195 -> 187).
- CLAUDE.md command list: `python tools/xmmkeep.py [tu-substr ..] [--all] [--lowprio]` (KEEP/LOSE rows of XMM registers
  kept live across calls, game vs ours, with the callee names; -> build/reports/xmmkeep.tsv; ~3.5 min tree-wide).
- include/cg1/math_001.h declares SlabClip plain: the `extern inline` is on the definition only, which compiles; a
  header-side `extern inline` was not needed.
- The 0x7C210 / 0xCF2E0 annotation mis-attribution: tools/callsiteaudit.annotated() names the function by the next
  definition after the `// FUNCTION:` comment, so a `static __forceinline` helper defined between the comment and the
  function (DropOneShotShift before Func_CF2E0 0xCF2E0 in C_vt_003AB5A8.cpp) takes the name; tuscore/xmmkeep then
  cannot find the symbol (`dllcmp: 0 symbols match`).

## Files changed

- harness/race/race_001.standins.cpp (Apply stand-in)
- harness/traffic/C_vt_003B1188.wheels.cpp, harness/traffic/traffic_001.tow.cpp (TorqueAt stand-ins)
- src/cg1/math/math_001.cpp (SlabClip), src/world/trafficmodels.cpp (TrafficCarGap)
- tools/xmmkeep.py (new)

## Follow-ups

- The other forbidden-TU rows (C_vt_003AB4D0 DA910 / DA0B0 / D8530 / db4e0, render2d_005 Draw2DTextBoxOutlineA 0x1C3020,
  audio_014) were not touched; xmmkeep lists them (`python tools/xmmkeep.py frontend/widgets/C_vt_003AB4D0`).
- 0x177B90 EdgeNodeClear: try `extern inline` on RoadLinkReaches / ClearAhead / LanesAreSideBySide (ai_016).
- 0x125E20 now 359 insns vs 358: the frame (0x208 vs 0x1e8, 0x20 more) is the next lead (a 0x20-byte local pair).
