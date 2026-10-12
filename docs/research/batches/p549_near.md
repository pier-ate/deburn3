p549_near report: 0 of 11 matched. The batch stopped early after a few runs per function.

function | result
0x1270D0 | still differs, 22 diff lines. Tried swapping the mulps operand order: 23 lines, reverted. Frame already equals the game's.
0x58AD0  | not touched. Diff is large (whole tail after the loop, not a register-only difference).
0x8A340  | not touched. Diff is large (spill/copy schedule in the tail).
0x1049A0 | still differs, 16 diff lines, integer registers only (zero in EDX / index in ECX in the game). Tried a const int zero local: no change, reverted.
0x122500 | still differs. Tried moving +0x1352 before the 0xCA0 loop, and +0x1164 before +0x1168 (the game's order): the XMM registers fall back (0.2 to XMM0). Reverted to the original source.
0x114F30 | still differs. Added harness/vehicle/surfaces.vec4.cpp, which includes src/core/vec4.cpp under inline_depth(0) as physics_003.partfx.cpp does. No effect: the operator- call is still this=ECX with the slot pushed. The file is now an empty stub; the coordinator can delete it.
0xCA3A0  | still differs. Making CFeSprite::SetText's pointer params volatile in the C_vt_003AB4C0 harness gives CA3A0 the game's frame (0x48), but regresses 0xCA700 (frame 0x14 -> 0x1C) and the TU 6/13 -> 5/13. Reverted. Other differences remain: the AddChild null arm.
0xE6320  | still differs (about 4500 diff lines, not closable). volatile on pos/pivot/colour of the CHudSprite::SetPromptText stand-in (C_vt_003AB500.prompt.cpp) is kept: no regression, but no gain either (4515 -> 4514 diff lines).
0x8C670, 0x16AAC0, 0x5A010 | not attempted (655, 244 and 242 diff lines).

TU counts before -> after (progress.py)
- C_vt_003AB4C0: 6/13 -> 6/13
- C_vt_003AB500: 25/61 -> 25/61
- traffic/C_vt_003B1188: 14/28 -> 14/28
- vehicle/surfaces: 15/36 -> 15/36
- physics_001: 2/3 -> 2/3
- hud_013: 2/4 -> 2/4
- C_vt_003ABF04: 14/21 -> 14/21
- vehicle_001: 8/19 -> 8/19
Whole tree: 2595 matched, unchanged.

New matching rule
- A CVec4/CVec2 pointer param of a stand-in can't be volatile for every caller. In C_vt_003AB4C0, CFeSprite::SetText volatile pointers fix 0xCA3A0's frame but break 0xCA700's. Check every caller in the TU before applying esc52.

Files changed
- harness/frontend/widgets/C_vt_003AB500.prompt.cpp (volatile pointer params on SetPromptText)
- harness/vehicle/surfaces.vec4.cpp (new, empty stub)
- Edits to src/physics/physics_001.cpp, src/vehicle/vehicle_001.cpp and src/traffic/C_vt_003B1188.cpp were all reverted to the original text.
- No functions were stood in or moved, and none of the "NONMATCHING" annotations changed.

Merge items: none. Proposed symbols.csv rows: none.
Context pack gaps: tools/tryfn.py prints neighbouring functions' diffs too, so the lines don't isolate the target. grep '^  0x' for the status lines.
