esc72_rank report (2026-10-13)

Summary: fresh cause table built (by first-diff kind and by the callee at the first diff). Largest fixable cause after
the WStrFormat hub was CVec4::Normalise 0x11640 (10 matched callers differed at their call): it was address-taken by a
member-pointer call in surfaces.cpp, so its out-of-line copy kept thiscall (this=ECX) for every caller. Fixed: 13
functions differs -> masked-equal, +1 harness MATCH (0x114F30). The WStrFormat 0x1B2FF0 hub (12 callers at the call)
is NOT resolved: five culprit sets removed in rounds (online_002, C_vt_003ABF9C, C_vt_003AB490, C_vt_003AB538,
C_vt_003AB570, C_vt_003AB32C), the next set {C_vt_003AB538, hud_012} loses EBX only jointly (each alone keeps it).
Item 4 of esc71 (0x557A54.. globals) not attempted. About 115 tool calls.

LINK STATES (finallink.py --data-at-orig --data-redirect --blob-libs; finaldiff; finalclass)
run                          identical  masked-equal  differs  not-emitted  harness-MATCH x differs   A    B (B0)
build/finallink_esc72 start  922        1364          1929     31           329 (104320 B)            14   315 (6)
build/finallink_esc72b end   921        1378          1916     31           317 (100496 B)            13   304 (6)
Per function (build/agent_esc68/fdcmp.py esc72 -> esc72b): 13 better, 1 worse.
  Better (differs -> masked-equal, all harness MATCH): 0x11640 Normalise, 0x11A720 LookAt, 0x125790 EnvChannelApply,
  0x15B540 V04, 0x15E060 Fill, 0x162F60 Emit, 0x1716D0 CarGapOther, 0x1717B0 CarGapAhead, 0x171A10 CB3AIDriver::Update,
  0x1754B0 AILaneOffset, 0x1781C0 CAIPlanner::PointAlong, 0x1B0FE0 TriangleNormal, 0x1B2A90 ClipPolyToPlanes.
  Worse: 0x24DF0 ResetForRace identical -> masked-equal (a call-target address only; the same flip p589 saw with no
  edit near it: layout, not codegen).
Harness (build/agent_esc70/cmp.py build/esc72_before.json build/progress.json): LOST 0, GAINED 1 (0x114F30
CSlotContact::Func_114F30, surfaces.cpp 16/37 -> 17/37); whole tree 2617 -> 2618. Every touched TU rebuilt with
progress.py --force (surfaces, online_002, C_vt_003ABF9C, C_vt_003AB490, C_vt_003AB538, C_vt_003AB570, C_vt_003AB32C).

CAUSE TABLE (build/agent_esc72_rank/rank.py: for each finalclass B row, the original's next call within 10
instructions of the first differing instruction = "at-call X"; diff at instruction 0-2 = entry; else body)
start (finallink_esc72)                         fns   orig bytes
  B at-call (the diff is a call's setup)         180   49,888
  B body                                          82   28,176
  B entry (own convention)                        49   21,184
  B operands only                                  4      416
  A not-emitted 6 / init-blob 6 / blob 1 / nofunc 1   14    4,656
by callee at the first diff (start):
  0x1B2FF0 WStrFormat (EBX arg4 lost)  12 fns  1408 B  0x72290 0x62B00 0x2C080 0x17C0A0 0x589E0 0x7E900 0x97FF0 0xC5AC0 0x58A40 0x7CC90 0xD2B90 0xD2A90
  0x11640 CVec4::Normalise (EAX->ECX) 10 fns  3392 B  -> FIXED
  0x1B2EF0 IntToWStr (own body, dst EAX lost)  4 fns 1136 B  0x63F50 0xA5250 0xA2760 0x4F630
  0x197750 3 / 0xFF160 AngleBetween 3 (own body) / 0x977D0 Activate 3 (own draft: CONV_STACK_THIS; game this=EAX
  copied to EBX) / 0x278B0, 0x18D790, 0x21B40, 0x141010, 0xCA090, 0x17310, 0x3D4A0, 0x2DDF0, 0x157210, 0xE4A30,
  0x1C7710, 0x34F8F0, 0x1E050, 0xECB60, 0xE2880, 0x172BC0, 0x1CA270, 0xC9240, 0x1C9E50, 0x86F70 2 each.
end (finallink_esc72b): at-call 171 (47,008 B), body 80, entry 49, A 13; Normalise gone from the list.
finalclass nm= suspects (end): 0xD4700 13, LoadStep 0x15F10 10, 0xC9240 10, 0x1AE340 9, 0xB9620 9, 0xCCC90 9,
  0x1C6850 8, 0x125100 7, IntToWStr 0x1B2EF0 7, 0x1C99D0 7, 0xF68E0 7 (suspects, not causes: esc70).
Register-param view (ebxhunt conv --differs, start): 96 functions; lost ECX 15, lost '-' 10, lost EBX 7, ESI 6.

FIXES
va        | size  | result (link)                      | attempts | note
0x11640   | 0x60  | differs -> masked-equal (+12 callers) | 1 | surfaces.cpp: `(dir.*(&CVec4::Normalise))()` and `(dir.*(&CVec4::operator-))()` -> static __forceinline SlotNormalise/SlotNegate (inlined at depth 1 under the function's inline_depth(1), so the calls inside stay out of line). Normalise and operator- 0x11570 now this=EAX in the sublink, as in the game.
0x114F30  | -     | harness differs -> MATCH            | (same) | the member-pointer address-taking also cost its harness
0x111CD0  | 0x494 | draft: this EAX -> EDI in sublink   | (same) | NONMATCHING draft (its only caller 0x110AF0 is a draft too); recorded, not tuned
0x1B2FF0  | 0x142 | still differs (EBX lost)            | 6 rounds | culprit sets removed: (1) online_002 OpenOnlineScreen98E80: request reloaded at each use (macro over the volatile param; a cached copy lived in EBX across the WStrFormat call) + the CVec2 `offset` local -> two scalar stores; (2) C_vt_003ABF9C Func_B1EA0 -> FormatRankField: esc44 wrapper FormatRankFieldW (p589's edit had not landed); (3) C_vt_003AB490: FeTitleApplyStyle's slot search as the game's inlined FindSlot (early return; the slot lands in EAX), CVec2f pivot/pos (the game's FeTitleApplyStyle holds no 8-aligned object), esc44 wrapper FeTitleApplyStyleW on its 4 call sites in Func_C8A60 / FeTitleSetStyle (pair link {string_001, AB490} keeps EBX only with the wrappers); (4) C_vt_003AB538 Func_D2020 -> FormatThreeNumbers/FormatTwoNumbers wrappers; (5) C_vt_003AB570 Func_D6320 -> BuildMilestoneTexts wrapper; (6) C_vt_003AB32C HudDrawPopupBar -> FormatScoreLine wrapper. Next set {C_vt_003AB538, hud_012}: each alone keeps EBX in a pair link, together they lose it; removing all 18 direct-caller objects except flow_001 does not restore EBX (build/agent_esc72_rank/rmbisect.py), so the rest is reached through FormatArgs 0x641C0 (flow_001) ancestors. Left for the next round.
0x977D0   | 0x317 | not changed                         | 1 | removing CONV_STACK_THIS gave this=EBX direct (game: EAX copied to EBX, because the game reuses EBX after 0x9787C); reverted
0xFF160, 0x1B2EF0 | | not attempted                      | 0 | own-body NONMATCHING (notes list the tried forms)

NEW RULES
- (esc72) A member-pointer call `(obj.*(&C::F))()` takes F's address: under LTCG an address-taken function keeps its
  declared convention (thiscall, this=ECX) for EVERY caller in the program, while the game's copy takes this in a
  register (CVec4::Normalise 0x11640, operator- 0x11570: this=EAX). Keep a header inline out of line with a
  `static __forceinline` wrapper under `#pragma inline_depth(1)` instead (the call inside the wrapper is at depth 2 and
  is not inlined). 0x11640 + 12 callers differs -> masked-equal; 0x114F30 harness MATCH (surfaces.cpp).
- (esc72) ebxhunt's hunt finds a minimal SUFFICIENT culprit set by positive bisection (own object + subset loses the
  register). For a hub with many callers, sets can be joint ({AB538, hud_012}: each alone keeps WStrFormat's EBX, the
  two together lose it), and a set can be a false lead when the subset contains no caller at all. Check a candidate
  with a pair link (build/agent_esc72_rank/pair.py) and the opposite question, "which removal restores it", with
  build/agent_esc72_rank/rmbisect.py (all minus S). For WStrFormat no removal of direct-caller objects restores EBX.
- (p589 confirmed) A NONMATCHING caller that keeps a value in EBX across the call of an EBX-param callee is one
  culprit (OpenOnlineScreen98E80 cached `request` in EBX): reload the value from its volatile parameter at each use.
  build/agent_esc72_rank/ebxlive.py lists callers of a symbol whose EBX is read after the call (still live in the
  end sublink: COnlineScreen3ABE34::Func_B3E70, COnlineScreen3ABE74::ShowJoinProgress, COnlineScreen3ABF34::Open,
  C_vt_003ABEBC::Start; OpenOnlineScreen98E80 keeps the game's zero in EBX).

SPLIT CORRECTIONS
none.

MERGE ITEMS (for header owners / next agents)
1. WStrFormat hub, next round: start from {C_vt_003AB538, hud_012} (StepBarWidget 0x57040 draft calls WStrFormat
   directly; CBarWidget::Update 0x58380 realigns in the game (oA) but not in ours; Func_D0890 0xD0890 likewise), then
   FormatArgs 0x641C0's ancestors (flow_001). Snapshot: build/ebxhunt/snap holds all esc72 edits.
2. Other EBX-live callers of WStrFormat (ebxlive.py list above) are candidates when the hunt names their objects.
3. esc71 item 4 (0x557A54..0x557A70 globals, g_feLobby -> m_w61C0, Raw<T>(offset) field names): still open.
4. IntToWStr 0x1B2EF0 (7 suspects, 4 at-call): own body keeps dst on the stack; game dst=EAX copied to EBX.

PROPOSED symbols.csv ROWS
none (no new addresses).

TOOLS / SCRATCH (build/agent_esc72_rank/)
rank.py (cause table by first-diff kind and callee), sdis.py (disassemble a sublink function), pair.py (link a
subset of the snapshot, or all minus objects with a leading '-'), rmbisect.py (removal bisection), callers.py
(callers of a symbol in the sublink), ebxlive.py (callers with EBX live across the call). Logs: link1/link2,
fd1/fd2, fc1/fc2.tsv, rank1/rank2.txt, hunt1/hunt2.log, rm1.log.

FILES CHANGED
src/vehicle/surfaces.cpp
src/frontend/online/online_002.cpp
src/frontend/online/C_vt_003ABF9C.cpp
src/frontend/widgets/C_vt_003AB490.cpp
src/frontend/widgets/C_vt_003AB538.cpp
src/frontend/widgets/C_vt_003AB570.cpp
src/hud/C_vt_003AB32C.cpp
docs/research/final-link.md
docs/RULES.md
(src/frontend/online/C_vt_003ABE04.cpp edited and restored to its original text.)
