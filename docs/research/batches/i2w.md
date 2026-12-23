i2w: front-end widgets (the i1w files), the pass after i1w

before = build/agent_i2w/<4C8 etc>.base.json (tools/tuscore.py)

== Results (harness scores)
va | size | status | builds | note
0xEF600 | C_vt_003AB4C8 SetItem | NONMATCHING 333 -> 44 | ~4000 (climbs) | per-call vector blocks, full Items() paths; frame still 0x48 for 0x40
0xEFF90 | 602 insns | NONMATCHING 78 -> 58 | ~500 | behaviour bug fixed (0xF0372)
0xC6720 | C_vt_003AB530 Slot0 | NONMATCHING 748 -> 505 | ~330 | FloorF stand-in is a COMDAT; one pitch / yaw pair; states 0 and 5/6 each store the strip
0xDF960 | 482 insns | NONMATCHING 8 (unchanged; link 131, fixed only by the merge item) | ~70 | cause of the link's 131 found
0xC4AC0 | - | NONMATCHING 119 | 64 | int i per loop, all 64 subsets: none better
0xDF6E0 | 212 insns | NONMATCHING 16 | 40 | LayoutBase forms: `short` base 12 (not kept: no other evidence)
0xD8530, 0xDB4E0 | - | not improved (713, 783) | few | only diagnosed: the h20 link scores 573 / 749, so a stand-in in their harness is at fault; not identified
0xE0250 0xDAED0 0xD3060 0xC5670 0xC9460 0xD6980 | - | not improved | 0 | diffs read, no variant built
0xDC3E0 0xE12D0 0xDA0B0 0xC7FF0 0xDDCF0 0xB5AE0 | - | not attempted | 0 | out of budget

No new MATCH, no match lost in either changed TU.

== Behaviour
- 0xEFF90 case 5: the block that dims the old entry (m_lists[2][sel] / m_lists[3][sel], shade 0) ran only in the else branch. The game
  reaches it after the `sel < 0` loop too (0xF0372 `jmp 0xf0382`). Now it follows the if / else.
- 0xC6720: no behaviour change intended; the state 0 and 5/6 strip store was one shared block and is now two copies.

== Rules (evidence)
1. An out-of-line copy of a header inline is a COMDAT, and the caller keeps no XMM register over it. The stand-in needs `extern inline`
   (or explicit clobbers of XMM1-7, same score). Signature: ours keeps a constant (1.0f) in XMM2 over the call, the game reloads it.
   0xC6720's FloorF (0x1AF40): the state 2 rows then agree except for stack slots. By itself it did not lower the total score
   (661 -> 683 with the state 2 rewrite), it only made the later steps work.
2. One SetImage / SetupText call = one block of vectors, written in reverse parameter order (uv1, uv0, size, pivot, pos): 0xEF600 333 -> 266.
3. `Items()[item].member` written out at each use, the `it` pointer declared only after the style test: 0xEF600 281 -> 149.
4. Sums of a member (`m_layer + 4`, `+ 3`, `+ 2`) instead of a `layer` local: 142 -> 128.
5. `float u = (float)value * K;` in front of `if (style == 1) style = 0x11;`: 142 -> 118.
6. A text variable reassigned from the item's buffer (re-read through the item) instead of a `buf` local puts `text` in ESI.
7. An expression passed at the helper call instead of a local (`(1.0f - t) * 320.0f`): 0xEFF90 76 -> 64.
8. A value the game keeps in one stack slot in every arm of a switch is one function-scope variable, passed by reference to the inlined
   helpers: pitch / yaw in 0xC6720, 640 -> 582.
9. `white.x = 1.0f; white.y = 1.0f; white.z = 1.0f;` stores upwards, `x = y = z = 1.0f` downwards: 0xC6720 535 -> 519 over five places.

== Merge items
- src/camera/camera_001.cpp IsSpecialEvent 0x158610 (owner: camera). Its body only reads memory, so LTCG treats the call as pure and its one
  caller (0xDF960) keeps registers over it; the game's caller does not. Stepping the loop index through a reference to it
  (`int i; int &n = i; n = 0; for (; i < NUM_SPECIAL_EVENTS; i++)`) keeps IsSpecialEvent a MATCH and takes 0xDF960 from 99 to 8 with the
  real body in the harness (rule h10a). Specs: build/agent_i2w/df9.py, cam.py. Not tested in a relink.
- src/profile/profile_001.cpp FloorF 0x1AF40 (owner: profile): `extern inline` there would give 0xC6720 the same COMDAT in the link as in
  the harness (rule 1). Not tested in a relink.
- SatNavEventLocked into tracktables.h's IsEventLocked: not looked at.

== Next for 0xC6720
States 0 and 5/6 share the tail from 0xC79C6 in the game (state 0 jumps in after loading tint.x, tint.w and white); text [esp+0x30] sits
above scale [esp+0x28] in TurnDoneStrip (ours the other way round); position.x is loaded before the pitch / yaw index is scaled.
Specs: build/agent_i2w/c67c.py .. c67f.py.

== Files changed
src/frontend/widgets/C_vt_003AB4C8.cpp
src/frontend/widgets/C_vt_003AB530.cpp
harness/frontend/widgets/C_vt_003AB530.slot0.cpp

== Checks
progress.py --force --no-map: C_vt_003AB4C8 9/12, C_vt_003AB530 3/5, no DRIFT line. tuscore --cmp: 0 lost in both.
switchcheck and constset: no rows for the changed functions. annbind: no output. websubst_check: 16 replacements, 0 bad.
argroles: no crossed arguments in 0xC6720, 0xEF600, 0xEFF90 (25 to 47 paired sites were found in two of them, 12 in the third).
annbind: exit 0.

== Relink (build/relink/i2w, one run, snapshot ltcgfull_h20, only the two changed TUs replaced)
gained 0, lost 2 reported: 0xCF0D0 (C_vt_003AB5A8) and 0xFF650 (net/C_vt_003AC6E8). Neither file was replaced. The annotations in the
worktree now name other decorated symbols (Func_CF0D0's new parameter; MatrixAxisAngle's signature) than the snapshot's objects hold, and
tuscore finds 0 symbols for both in the untouched snapshot too, so the scorer could not look them up. They are not counted as losses here,
but this run does not show that those two match.
Link scores: 0xC6720 752 -> 578 (harness 505), 0xEFF90 78 -> 58 (as the harness), 0xEF600 52 (harness 44; the snapshot was not scored:
two symbols carry the name, a second SetItem(int, bool, float) sits in frontend__online__eatos.obj, also in the snapshot).
