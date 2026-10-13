esc73_hub report (2026-10-13)

Summary: the WStrFormat 0x1B2FF0 hub is NOT resolved in the whole program, but its mechanism is now clear. Joint
culprit sets are one call path split over two objects: hud_012 holds FormatInt 0x589E0 (a WStrFormat caller) and the
other object holds a realigning ancestor that reaches FormatInt. Three rounds fixed (AB538, screens_021, AB4B8),
two more located (C_vt_003AB4D0; FormatArgs' ECX via screens_030). Item 4 (0x557A54.. globals) not attempted
(budget). About 120 tool calls.

LINK (finallink.py --data-at-orig --data-redirect --blob-libs; finaldiff; finalclass)
run                         identical  masked-equal  differs  not-emitted  harness-MATCH x differs   B
build/finallink_esc72b      921        1378          1916     31           317 (100496 B)            304
build/finallink_esc73       921        1378          1916     31           317 (100320 B)            304
Per function (build/agent_esc68/fdcmp.py): 1 better, 1 worse.
  Better: 0x819A0 C_vt_003ABEB4::Slot0 differs -> masked-equal (the SetArrows helpers).
  Worse: 0x1B64E0 CXNetLink::UpdateUsers masked-equal -> differs (two independent loads swapped; no file of it
  touched: inlining/scheduling noise from module size, esc59).
WStrFormat in the ebxhunt sublink: still loses EBX (ebxhunt show 0x1B2FF0: orig=ebx all=-).

HARNESS (progress.py per TU, before -> after): C_vt_003AB538 5/13 -> 5/13; screens_021 5/10 -> 5/10;
C_vt_003AB4B8 2/6 -> 2/6; screens_026 17/24 -> 17/24; hud_012 5/8 -> 5/8 (experiment reverted). No match lost.
(An intermediate screens_021 form lost RefreshGoalTexts 0x82290: empty CONV_ALIGN16_OBJ helper, and then an esc44
wrapper on FormatGoalText; both replaced, see below.)

TABLE
va        | size | result                                   | attempts | note
0x1B2FF0  | 0x142| still differs (EBX lost)                 | 3 rounds | rounds 1-3 fixed below; round 4 culprit C_vt_003AB4D0 Slot0 0xD9730 -> Func_E1F10 (+hud_012); more FormatInt A-callers remain
0xD0890   | -    | draft; call to D19F0 wrapped             | 1 | MsgBoxFillItems (esc44). Pair {string_001,hud_012,AB538}: [] -> [ebx]
0x819A0   | -    | harness MATCH kept; link differs -> masked-equal | 1 | CVec4 on/dim -> __forceinline GoalArrowsLast/First (SetArrows(1)/(2) inlined in the game)
0x82290   | -    | harness MATCH kept                       | 3 | dead CVec4 -> GoalRowClear helper with real work (*desc=0; *name=0) + CONV_ALIGN16_OBJ; empty helper lost and esp; esc44 wrapper on FormatGoalText changed its convention (lost MATCH)
0x81BB0   | -    | draft; CONV_STACK(out)                   | 1 | game: goal=ECX, mode=EDX, out on stack (was produced by RefreshGoalTexts' own-body CVec4 via R11)
0x82010   | -    | draft; RefreshGoalTextsW wrapper         | 1 | Pair {string_001,hud_012,screens_021}: [] -> [ebx]
0xC2FC0   | -    | draft; EntryFormatInt wrapper            | 1 | round 3 culprit (AB4B8 + hud_012)
0x641C0   | -    | still differs (ECX lost, c on stack)     | 2 | screens_026 Slot2 0x88CF0 -> FormatTime wrapped (BoardFormatTime); next culprit screens_030 BoardShow 0x8BD20 -> BoardApply 0x8BFF0 -> FormatTime
item 4    | -    | not attempted                            | 0 | see merge item 3

NEW RULES (docs/RULES.md line "(esc73)", final-link.md "esc73")
- A joint ebxhunt culprit set {A, B} is one path split over two objects (B holds the intermediate function, A the
  realigning ancestor). Check with build/agent_esc73/lk.py (named sublinks, `cmp` between links, `anc`, `am`) and
  variant objects (ccx.py with -D knobs) instead of editing the tree.
- The game realigns the same ancestors (D0890, Slot0, Func_82010, RefreshGoalTexts all `and esp`) and keeps EBX:
  its aligned objects are in inlined helpers. Move own-body CVec4/CVec2 into __forceinline helpers; a dead
  CONV_ALIGN16_OBJ needs a helper with real work (an empty one loses the realignment); if the own-body object gave
  R11 on the direct callee (third param on the stack), pin that param with CONV_STACK in the callee.
- An esc44 wrapper changes the wrapped callee's own convention when the aligned caller was R11-limiting it (the
  game's convention): it cost RefreshGoalTexts its MATCH (FormatGoalText `out` EAX instead of stack). Check the
  wrapped callee with `ebxhunt show` before keeping a wrapper.

SPLIT CORRECTIONS
none.

MERGE ITEMS
1. WStrFormat next rounds: C_vt_003AB4D0 Slot0 0xD9730 -> Func_E1F10 (hunt3.log); then the A callers of FormatInt in
   `python build/agent_esc73/lk.py am all "?FormatInt@@YAXPBHPAGPBG@Z"`: Activate 0x85F70 (C_vt_003ABEEC),
   Func_E6320 (AB500), LayoutResultCells 0x759F0 (screens_008), CMovieScreen::Play 0x782F0 (C_vt_003ABFEC),
   C_vt_003AB480::Show. Prefer moving own-body vector objects into inline helpers (the game's shape) over wrappers.
2. FormatArgs 0x641C0 ECX: screens_030 BoardApply 0x8BFF0 -> FormatTime (WRAP edge in build/agent_esc73/hunt3.log).
3. esc71 item 4 (0x557A54..0x557A70) still open. Lead: include/frontend/screenmgr.h says 0x557880 (g_feFade) is one
   larger front-end object with +0x1D8 = g_feWidgets, +0x1E4 = g_feScreenPhase, +0x1F0 = g_feCurrentScreen, and
   g_feTexDict 0x557A20 is +0x1A0 of it: test membership of the 0x557880 object (not of CFeTexDict) by converting
   one esc70-shaped caller in a variant object (ccx.py) and comparing it in a sublink before fieldify.
4. UpdateUsers 0x1B64E0 masked-equal -> differs in this link: not from these edits; check it in the next link.

PROPOSED symbols.csv ROWS
none (no new addresses).

TOOLS / SCRATCH (build/agent_esc73/)
lk.py, ccx.py, oam.py, origcallers.py (original call sites of a VA with their functions); hunt1-3.log; link.log,
fd.log, fc.log; obj/ (variant objects). The ebxhunt snapshot (build/ebxhunt/snap) holds all esc73 edits.

FILES CHANGED
src/frontend/widgets/C_vt_003AB538.cpp
src/frontend/screens/screens_021.cpp
src/frontend/widgets/C_vt_003AB4B8.cpp
src/frontend/screens/screens_026.cpp
src/hud/hud_012.cpp (experiment added and removed; text identical to before)
docs/research/final-link.md
docs/RULES.md
