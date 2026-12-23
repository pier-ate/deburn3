i2d (Opus): menu screens, HUD, in-game text, 2D library: 1 new MATCH (0x88CF0), 4 improved, 0 lost

va       | status (old -> new)      | attempts | note
0x88CF0  | 26 -> MATCH              | ~90      | screens_026: equal stores in both arms of `if (r.m_34)`; see REVIEW below
0x1C3020 | NONMATCHING 57 -> 43     | ~135     | render2d_005: font, size, scale2, tex in the order of the matched sibling 0x1C2BC0
0x5AC20  | NONMATCHING 132 -> 113   | ~50      | game_010: edge factors in a vector; left: XMM3/XMM4 of the rotation, pos's slot
0x5C380  | NONMATCHING 137 -> 124   | ~30      | game_010: same; left are 82 stack-slot rows (frame 0x164, game 0x154), 8 jump/order rows, 2 pads
0x5CA10  | NONMATCHING 139 -> 136   | 21       | game_010: axis stored member by member; dot product in 10 forms: no gain
0x73CE0  | NONMATCHING 127          | 33       | immediate `add esp,0xc` after sprintf; `shl ecx,4` without the +4; XMM4/XMM5 in the bar tail
0x1C59A0 | NONMATCHING 147          | 45+climb | 1.0f goes to two slots from one register; a dead 16-byte local gives 139, not used
0x759F0  | NONMATCHING 43           | 19       | (41 in the whole-program snapshot)
0x55150  | NONMATCHING 67           | 20       | 83 at best
0x4E450  | NONMATCHING 42           | 18       | every for / while form is unrolled by four (471-974)
0x5F0A0  | NONMATCHING 69           | 208      | 68 at best; the CONV_EXPOSE(colour) there makes no difference
0x5DD40  | NONMATCHING 40           | 36       | 52 at best
0x59D20  | NONMATCHING 18           | 16       | none below 18
0x8BFF0  | NONMATCHING 33           | 60       | not on the list (tried for the lead below): store order after FormatTime / Min, 36 at best
0x1C8870, 0x54700, 0x7F1E0, 0x50A70, 0x5DFD0, 0x1C2790 | unchanged | 0 | diff and notes read, no form built
0x57040  | not-attempted            |          |

RULES
1. (0x88CF0) VC takes a loop pointer's base from the member with most references, counted before branches are folded. A member
   that is the condition of two arms with IDENTICAL stores counts once more and leaves no code of its own. Plain duplicate
   statements, dead reads and `|| true` do not count.
2. (0x5AC20 132 -> 113, 0x5C380 137 -> 124) A constant the game loads into a high XMM register first and uses for both
   components: build the factors as a vector (`CVec2 edge(scale * k, k)`) and multiply member by member. Using operator* on the
   vector is worse (179 / 260), and 0x5B670 PromptDrawB, which has the same line, gets worse (437 -> 450; left as it was).
3. (0x1C3020) text box drawers: font, size, scale2, tex.

REVIEW
0x88CF0: that the original tests m_34 a second time there is an inference from the code VC generates; nothing else in the game
shows it. Both arms store the same colour, so behaviour is unchanged. A tautology form also scores 0 and was rejected.

LEADS
- Early stack pop after a cdecl call: in 0x73CE0 (sprintf), 0x4E450 (FormatScoreLine) and 0x57040. The game both defers and pops
  at once in aligned functions, also in MATCHes; not explained by the bytes pushed or esp mod 16. Cause open.
- 0x54700: the kind 4/3 arm stands after the layout arm in the game.

CHECKS
progress.py --force of the three TUs: no ERROR / DRIFT; tuscore against base_i: 1 gained, 4 better, 0 lost. switchcheck, constset,
argroles for the five changed functions: no rows. annbind 0; websubst_check 16 replacements, 0 bad.
Comment-only edits (annotations) after those runs: render2d_005, render2d_006, screens_030, C_vt_003AB32C, strikeout, C_vt_003ABEBC, screens_008.
RELINK (ltcgfull_h20 snapshot, the three code TUs replaced): 3799 -> 3800, gained 0x88CF0, lost 0.

Behaviour bugs: none found. Merge items: none. New symbols: none. New XDK functions: none. Harness / header files changed: none.
Files changed: src/cg1/render2d/render2d_005.cpp, src/frontend/screens/screens_026.cpp, src/game/game_010.cpp (code);
src/cg1/render2d/render2d_006.cpp, src/frontend/screens/screens_030.cpp, src/hud/C_vt_003AB32C.cpp, src/hud/strikeout.cpp,
src/frontend/screens/C_vt_003ABEBC.cpp, src/frontend/screens/screens_008.cpp (annotations only).
