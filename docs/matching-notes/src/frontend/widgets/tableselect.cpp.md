# Matching notes: src/frontend/widgets/tableselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AB590: the game's source file of row 321 of config/xcu/header_profiles.csv. Part of textpanel.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x000ED960 C_vt_003AB590::Slot0

FUNCTION: 0x000ed960 ?Slot0@C_vt_003AB590@@ (esc561 MATCH 2 -> 0: the second sum's field offset through an int local `indexField = 0x18` (perm2 dp found `Raw<int>(var)`); history: esc285: 14 -> 2 with the real FeTextCharSize 0x1C34A0 body in textpanel.textpos.cpp (was an opaque g_tpSink stand-in); left: only the second index sum's loads, game edi=[+0x1c] early and edx=[+0x18] late, ours the other way; tried (all 2): operand order, unsigned/int index local, ((int *)this)[6]/[7] access, a local for either field, index+0x1C in the first call, `pos = ..; pos.x = pos.x - 2` (build/agent_esc285/v_ed960*.txt); earlier esc36: frame now right (harness: ALIGN_NEED in the 0x1C3380/0x1C34A0 stand-ins, called from a non-aligned HarnessEntry); left: the second index sum is loaded as edi=[+0x1c], edx=[+0x18] and the first result's x-2.0 is computed before the sprite/index loads; ours loads [+0x18] into edi; tried: shared/separate out temps, pivot reusing the first out buffer (fixes the frame), operand order, locals for index/sprite; sv51_07: `pos = *f()` vs init, y-first copy, pos.x -= 2 after the second call, Raw(0x18) for the first index, 200 s permuter: all 14 or worse; suspect: the opaque FeTextCharPos/FeTextCharSize stand-ins in textpanel.textpos.cpp (try the real render2d/sprites bodies); best score 14; esc300 (all 2): one index local reused for both sums, `ci = base; ci += ..`, a local struct view of +0x0C..+0x1C (int and unsigned, either operand order); worse: `int &` reference to either field 15/17, `index = Raw(0x18)` re-read 14; the add's operands are canonicalised, no source order reaches the game's; best score 2)
Per-frame update: while the screen is in phase 5 and the tracked character index changed,
re-places the highlight sprite under that character.

esc561: the offset through a local (folded only after the add's operands are ordered)
gives the game's operand order for the second sum; Raw<int>(0x18) directly swaps them.
