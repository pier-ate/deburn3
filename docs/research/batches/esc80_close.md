esc80_close report

Result: 0 MATCH of 25 assigned (13 attempted with source edits or variants, the rest diff-read only). No TU lost a
match: every touched TU was rebuilt with `progress.py --force` and compared with the start (build/agent_esc80/before.json).

va | size | status | score before -> after | attempts | cause / note
0x18E860 | 38 | NONMATCHING | 6 -> 6 | 2 | The comparator loads b before a (game `mov eax,[esp+8]; mov edx,[esp+4]`); ours loads a first whatever the source. Tried: an inline CompareProgress(a, b) calling Ahead(b, a). All three callers of RaceProgressAhead 0x194200 (0x106370, 0x18E860, 0x18EA50) are NONMATCHING on its two args, which hints at a shared cause in the callee's declaration (pinned __fastcall (b, a)). Not tested: callee declared without __fastcall so LTCG assigns ECX/EDX; that changes the matched score.cpp and the vehicle_001/012 drivers. Annotation extended.
0x179D0 | 148 | NONMATCHING | 6 -> 6 | 1 (analysed) | Hoisted constant order (dead zone vs zero), R8b class. The constants are in the shared header inline PressValue (include/game/input.h); not changed.
0x70B40 | 171 | NONMATCHING | 6 -> 6 | 2 | Tried `g_feCurrentScreen = this` first (the order of the matching sibling 0x818F0): the 4 stores then match the game, but the Setup `this` push stays above them and the score went 6 -> 8; reverted. The game pushes Setup's stack `this` after the stores and its 6 args before them; cause unknown.
0xC12A0 | 169 | NONMATCHING | 6 -> 6 | 3 | Commutative addss operand order. Cause: CONV_STACK(dt) makes dt an address-taken local, which is always the loaded operand; the game's dt is a plain stack-home operand. Tried `t = m_flashTime; t += dt;` (same), an int-bits param like Func_C1350 (unpinned: registerised into XMM2, ret without 4; pinned: same). No non-escaping way to keep a float on the stack is known. Reverted; annotation extended.
0x18440 | 204 | NONMATCHING | 6 -> 6 | 1 (4 variants) | `mov ecx,0x127` vs `add esi,0xe390` before the profile rep movsd (scheduling). Tried: SSaveSlot& local, a const SProfileRecord *src local, direct `m_slots[slot].profile`, g_goalSet re-read: none better.
0xD6250 | - | NONMATCHING | 6 -> 6 | 2 | Text id vs `g_textBank->strings` load order. Tried: inline TextString(id) helper (same); calling ModeTextOn(10 + i, 0) (whose case 0 has the game's order) is not inlined. Reverted; annotation extended.
0xE4270 | - | NONMATCHING | 6 -> 6 | 1 (4 variants) | Hoisted constant order (zero vs 0.5), R8b class. Tried: int literal 0, `x + 20`, member-by-member stores (worse).
0xF2010 | - | NONMATCHING | 6 -> 6 | 0 (analysed) | `xor ecx,ecx` vs `push esi` order in the prologue (scheduling).
0x1B4CF0 | - | NONMATCHING | 6 -> 6 | 0 (analysed) | `wait` in EDX (game ECX), the switch value the other way round. Tied to WaitIO 0x1B4F00's CONV_STACK(wait) (its own annotation): the same pin problem as 0xC12A0.
0x1B5E70 | - | NONMATCHING | 6 -> 6 | 0 (analysed) | `push eax` vs a member store order (scheduling).
0x1BED80 | - | NONMATCHING | 6 -> 6 | 2 (6 variants) | memset set-up `lea edi` before `mov ecx,15`. Tried: memset(&m_8128), pointer local, inline and __forceinline clear helpers (same), a 15-store loop (worse). The pattern scan (build/agent_esc80/pat.py) finds both orders in MATCHED functions (lea-first: 0x167220, 0x1C1D0, 0x110280; ecx-first: 0x122710, 0x1AB5F0), so it is not a fixed memset expansion order. Reverted; annotation extended.
0x17F6E0, 0x1177B0, 0x1653A0, 0x8DA30, 0x9EE60 | - | NONMATCHING | 6 -> 6 | 0 (analysed) | one instruction scheduled one slot away (movzx/store/load/mov ebx/cmp vs movss); no source lever identified.
0x186D50, 0x17450 | - | NONMATCHING | 6 -> 6 | 0 (analysed) | two independent loads/adds in swapped order.
0x7E660, 0x92E70 | - | NONMATCHING | 6 -> 6 | 1 (3 variants on 0x92E70) | Register args (this, bool) set up before the last push in the game, after it in ours. Tried: inline SetMusicPanel(show, arg) helper, panel pointer local (same), if-form (worse). The original's other call sites of 0xCDDD0 use both orders (convprobe), so this is per-call-site scheduling, not the callee's declaration or the shared stand-in.
0x11B10 | - | NONMATCHING | 6 -> 6 | 1 | GetQuat case 1 `m00 + m22` operand order. Changing case 1's m00 to `row[0].x` (shared include/core/matrix.h) left case 1 and flipped case 2: operand order follows value numbering. Reverted.
0xA7FF0, 0x5A640, 0xC3620, 0x1C9DE0, 0x1E5F0, 0x2D5B0 | - | not attempted | - | - | out of budget.

New rules (docs/RULES.md esc80 line; docs/research/ltcg-matching.md "esc80: score-6 near-misses, negative results"):
- Keep a change only if the weighted score drops. A visible fix can raise the score (0x70B40, 6 -> 8).
- A CONV_STACK-pinned float parameter is always the loaded operand of a commutative SSE op; the game's stack param
  is the memory operand (0xC12A0). This blocks a class of near-misses until a non-escaping pin is found.
- Float sum operand order follows value numbering: changing one access form flips OTHER sums (GetQuat 0x11B10).

Note for the coordinator: `python build/scoreall.py --only <tu>` rewrote build/reports/scores.tsv with one row.
A full `build/scoreall.py --jobs 4` was started at the end to regenerate it (log build/agent_esc80/scoreall.log;
the result is noted below). Result: regenerated, exit 0, 1585 NONMATCHING scored, no failures; all four spot-checked
rows (0x18E860, 0x70B40, 0xC12A0, 0x11B10) are back at score 6. The other agents' concurrent edits are in the new
file as well.

TU counts (before -> after, all rebuilt with --force):
frontend/screens/screens_001 0/1 -> 0/1; vehicle/vehicle_011 1/3 -> 1/3; frontend/widgets/carstats 10/18 -> 10/18;
frontend/widgets/C_vt_003AB570 3/5 -> 3/5; cg1/online/online_009 7/11 -> 7/11; frontend/online/C_vt_003ABF94 20/31 -> 20/31;
core/vec4 16/19 -> 16/19. Other TUs were not edited.

Split corrections: none.
Merge items: none (include/core/matrix.h, include/frontend/C_vt_003AB4E8.h and harness/frontend/widgets/carstats.drv.cpp
were edited for experiments and restored exactly).
Proposed symbols.csv rows: none.

Files changed (annotation-only source changes):
src/vehicle/vehicle_011.cpp
src/frontend/widgets/carstats.cpp
src/frontend/widgets/C_vt_003AB570.cpp
src/cg1/online/online_009.cpp
src/frontend/online/C_vt_003ABF94.cpp
docs/RULES.md
docs/research/ltcg-matching.md
(git status also shows other src/ files modified by concurrent agents (esc81/esc83 reports exist); none of those are mine)
