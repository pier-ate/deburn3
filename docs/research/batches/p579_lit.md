p579_lit: literal-vs-const-object operands

RESULT
datacheck --all: LIT 289 -> 265; FLOAT/STR/WRONG 0 -> 0; WRONG? 8 (unchanged advisory).
Whole tree: 2609 matched / 4245 attempted before and after (full run). Per-TU MATCH counts for all 521 TUs identical
(sorted diff of before/after list: SAME).

KEY FINDING (answers the p577 question: why 0x160840, 0x162EF0, 0x104D30, 0x19FEC0 still listed g_k3A69C4)
Our g_kXXXX harness definitions hold the same value as the float-pool literal (__real@...). The linker folds the identical
constants into one symbol, so the map shows the pool name (__real@3dcccccd) for the object, and datacheck still reports LIT
as long as ANY literal of that value remains in the harness DLL (same TU or another TU in the case).
So: convert every literal site of that value in the TU that the original also reads from the object, then LIT clears.
- 0x160840/0x162EF0 (cameratuning): the remaining literals were f[8] = 0.1f (0x160B90) and SubjectPos 0.1f > m_timer. Converted: both gone.
- 0x104D30 (vehicle_001): three more 0.1f sites (0.1f > m_BC, d > 0.1f, m_1534 = 0.1f). Converted: gone.
- 0x19FEC0 (trafficmodels): NOT resolved. The other literal 0.1f sites (line 600 world->m_363A0, line 1774 weights[k]) are
  probably pool reads in the original; converting would risk a regress, and 0x19FEC0 also lists 3a5a44/3a5a08 (0.12f/-0.15f,
  many literal uses in the TU). Left as is.
- Rule of thumb that worked: replace_all of the literal in one function family, rebuild, look at datacheck --verbose <tu>.

OBJECTS REFERENCED
g_k3A69C4 (0.1f), g_k3A2808 (500.0f), g_k3A69B4 (0.2f), g_k3A7ED8 (0.01f), g_k38994C, g_k3A7950 (20.0f), g_k3A7964 (30.0f),
plus new: g_k3A69BC (0.05f), g_k3A69B8 (0.95f), g_k39B2B0 (0.35f), g_k387C04 (0.06f), g_k3B03EC (1.8f).

OPERANDS CONVERTED
vehicle_001.cpp: 3 x 0.1f (0x104D30). LIT -1 fn.
cameratuning.cpp: InitSlot 0x160840 (0.95f, 0.35f, 0.06f, 1.8f via new objects; 0.1f), f[8] in 0x160B90, SubjectPos 0.1f (0x162EF0). LIT -5.
audio_014.cpp: 500.0f x7 (m_maxDistance x5, SLOT 0x5c, 0x88), 0.2f x3, 0.05f x4, 0.01f x3, speed 2.2369363f. LIT 15 -> 3 in this file
  (cleared: 0x147DF0, 0x146DD0 3A2808, 0x147EA0, 0x147F90, 0x148400, 0x1486D0, 0x148820 x2, 0x142690 x2, 0x1432A0 3A7ED8).
score.cpp: g_k38994C x9 (+MvpMph), 30.0f (Func_197F90), 20.0f (one site). LIT -5 (0x196940 x1 was 3A7950, 0x196BE0, 0x196E10,
  0x197EA0, 0x197F90 3A7964, 0x196940).
Total: 24 LIT cleared.

KEPT LITERALS / NOT DONE
- trafficmodels 0x19FEC0 (see above); audio_014 0x1432A0 (39c514 1360.0f), 0x142B00 (39cc00), 0x146DD0 (39b2b0) - no object declared yet.
- pad.cpp 0x1B5000, fx_001 0x17ABB0, ProgressPercent 0x167E10, gamemodes_005 0x241E0: p576 pitfalls, not retried.
- Files with uncommitted edits by others (esc64) skipped: ai_014, C_vt_003AB4C0/500/518/538, hud_009, render_020, etc.
- Remaining big groups (build/agent_esc62/lit_groups.txt): 3A2928 (100.0f, 19), 3A69B4 (0.2f), 3A7F34 (10.0f), 3A7950 (20.0f),
  3A7964, 3A55F8 ... Most sites are in files not edited here; the ICF rule above applies to every one.

NEW RULES
- Object value == pool literal: linker folds them (identical COMDAT data), datacheck shows the __real@ name; LIT clears only when
  no literal of that value is left in the harness DLL. Convert all sites of that value in the TU (check match counts stay).
- Harness drv for a TU that uses the object must define it (done in audio_014.drv, cameratuning.drv, score.drv).

SPLIT CORRECTIONS: none. SYMBOLS: none. PACK GAPS: none.
MERGE ITEMS: include/core/rdataconst.h gained extern declarations (add only): g_k3A69BC, g_k3A69B8, g_k39B2B0, g_k387C04, g_k3B03EC.
Note: g_k3A69B8/g_k39B2B0/g_k387C04/g_k3B03EC are declared only in the header; defined in harness/camera/cameratuning.drv.cpp.
Any other TU that includes cameratuning.cpp as a source and uses InitSlot would need them (full progress run shows none broken).

FILES CHANGED
include/core/rdataconst.h
src/vehicle/vehicle_001.cpp
src/camera/cameratuning.cpp
src/audio/audio_014.cpp
src/score/score.cpp
harness/camera/cameratuning.drv.cpp
harness/audio/audio_014.drv.cpp
harness/score/score.drv.cpp
