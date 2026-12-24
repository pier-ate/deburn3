m8r (Opus escalation): rendering and scoring
============================================
1 new MATCH (0x198E60, also in the whole-program link), 0x195DD0 306 -> 246, 0 lost.

va       | before -> after | builds | note
0x198E60 | 9 -> MATCH      | ~100   | const-reference read, one volatile read, equal-arm ternary with the loop counter (see rules 1-3). OVER THE LIMIT of 60: the score was
                                      falling (9, 8, 3, 2, 0) and I went on.
0x195DD0 | 306 -> 246      | ~55    | extent vector of its own per car 296; C, D, thalf through const references 263; `if (..) return true; return false;` 246 (branchmap's three
                                      PLACE rows showed it: the game shares the early exits' block). Left: PlaceNear's products, centre's slot
0xF2010  | 6 unchanged     | ~75    | FALSE MATCH withdrawn, see below. Over the limit of 60
0x194A80 | 8 unchanged     | ~58    | BLOCK_BORDER after the +0x56C copy 5, order of the 0x57C load and store then wrong; not applied
0x1935F0 | 3 unchanged     | ~30    | equal arms 7-306
0x2C640  | 4 unchanged     | ~20    | all 4
0x21790  | 11 unchanged    | 16     | borders 11-16, equal arms 11
0x4D310  | 16 unchanged    | 35     | equal arms on the message stores 16; on low / base / rate / volume 80-155; base before low 18
0x33130  | 19 unchanged    | ~59    | volatile second bind + red + green 29; + blue 46 (only ECX/EDX exchanged)
0x2EF90  | 22 unchanged    | ~33    | f18 after f10 24, borders 30
0x15F5E0 | 22 unchanged    | 43     | 16 with volatile g_camAimLimit (not a match, not applied); the last BlendKeys' registers did not follow 40 forms
0xF59B0  | 31 unchanged    | ~56    | two volatile z reads, y pair first 45 (third strip then nearly right)
0x34130  | 42 unchanged    | 7      |
0x365D0  | 68 unchanged    | 12     |
0x2F650  | 74 unchanged    | ~32    | the rule helper: the game copies scale.y before the product
0xF9CE0  | 198 unchanged   | ~50    | the 0x20 arm's four products kept apart with equal arms, but 288-294
0x48C00  | 326 unchanged   | 0      | NOT ATTEMPTED (Task 1; no turns left)
0x4A740 329, 0x4B4D0 161, 0x4A470 106, 0x488A0 62, 0x461C0 59, 0x32020 95, 0x33740 128, 0xF31E0 1287: NOT ATTEMPTED

Withdrawn: 0xF2010
  `CVec2 unused(0.0f, 0.0f);` behind `i` gives a harness MATCH, but the first relink shows 49 (6 before). CVec2 is 8-aligned; the harness driver's own
  frame is aligned (CVec2 locals), so no `and esp` appears there. The game's only caller 0x63050 has a plain frame, so the real link needs `and esp,-8`,
  which the game's 0xF2010 does not have. Unaligned versions (12 forms) stay at 6. Source reverted, the warning is in the note.
  The driver could be made faithful (call from a function without aligned locals) so the false match cannot come back; not done.

New rules
1. An equal-arm ternary inside a loop with the loop counter as its condition (`hits >= (i ? *lp : *lp)`) moves the counter to the front of the register
   order and re-ranks the others (0x198E60: i / hits / tmp / lp = EAX / ECX / EDX / EBP). With `hits` as the condition: 12.
2. `const int &time = field; int now = time;` keeps the load in front of a following volatile read of another field; a plain local sinks behind it (0x198E60).
3. One volatile read of the counter field fixes the order of a load / store group (0x198E60).
4. A match that rests on an aligned local (CVec2, CVec4, declspec(align)) while the game's function has no `and esp` is only the driver's alignment:
   check the real caller's frame, or relink, before claiming it (0xF2010).
5. `return a > b;` at the end of a function with earlier `return false;` gives a second false block (`mov eax,1 / xor eax,eax`); `if (a > b) return true;
   return false;` shares the early exits' block. branchmap --slack 0 shows it as PLACE rows on the early exits (0x195DD0, 263 -> 246).

Merge items: none (no shared header, no harness file changed).

Behaviour: no difference from the game found. 0x198E60 and 0x195DD0 compute the same values as before.
Forms: 0x198E60 has one MATCH_VOLATILE read and one equal-arm ternary (at score 0, as allowed). No form needs a compiler guard.

Checks: tuscore 0 lost in the 11 TUs touched. The baselines of score, render_006, render_010, fe3d and C_vt_003AB368 came from older harness builds, so --cmp also
prints gains that are NOT mine (0x1987A0, 0x192EA0, 0x367C0, 0x48C00, 0xF9CE0, 0xF31E0: earlier batches). branchmap --slack 0, fieldcheck, argroles, constset,
switchcheck: no rows for the two changed functions.
Relinks (snapshot build/ltcgfull_i16): two. The final state gives 4048 -> 4049. Gained: 0x198E60 (mine) and 0x1824C0 (listed as gained, but it also scores 0
in the snapshot, so not a real change of mine). Listed as lost: 0x12AD60, the known rename-only row. In the link 0x195DD0 is 246 and 0xF2010 is 6.
gate.py: 0 errors, 0 warnings.

Files changed
  code:  src/score/score.cpp (0x198E60, 0x195DD0)
  notes: src/score/score.cpp, src/frontend/render/render_001.cpp, render_010.cpp, fe3d.cpp, src/app/discerror.cpp, src/camera/cameratuning.cpp,
         src/render/C_vt_003AB368.cpp, radialblur.cpp, render_006.cpp, render_007.cpp, src/track/track_002.cpp

symbols.csv rows: none
