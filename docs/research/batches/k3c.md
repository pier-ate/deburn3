k3c (Opus escalation, wave i): HUD, camera, game, 2D drawing
Result: 2 new MATCH, 4 improved, 0 lost. Of 42 assigned: 16 with builds, 18 only read, 8 not attempted.
Only one function above 100 was solved (0x57040); 0x58F80 and 0x1C59A0 got partial gains. The three full rewrites asked for were not all done.

va | size | status | attempts | note     (size = harness score before -> after)
0x57040  | 272 -> 0   | MATCH (harness and link) | 19 | StepBarWidget, 958 insns. RaceLength computed in each arm of the first loop (272 -> 2), `entry` before `fresh` (-> 0)
0x50A70  | 6 -> 0     | MATCH (harness and link) | 60 | CLetterboxWidget::Rebuild. Scopes of the colour variables; over the 40-build limit
0x58F80  | 496 -> 417 | NONMATCHING | 48  | racer exposed (471); distance to go in an inlined helper as in hud_004.cpp (417). Over the limit. Left: homes of w / slot / pos, frame 0xd4 against 0xe4
0x5DD40  | 40 -> 31   | NONMATCHING | ~95 | the axis is the turned direction (-d.y, d.x) scaled in place by 1/det. Over the limit. Left: game `mulss d.x, inv` in place
0x1C59A0 | 126 -> 122 | NONMATCHING | ~77 | second origin first + 16-aligned corners: the game's frame 0x74. Over the limit. Left: ratio.y * uvs[0].y is computed before the minimum in the game
0x5C380  | 124 | NONMATCHING | ~70 | over the limit. Lead, not applied: `sx = shear - s2.x` with CVec2(sx, s2.y) at the calls scores 145, but mask 4, mnem 0, frame 0x154 = the game's: only stack slot order is left there
0x55150  | 67  | NONMATCHING | 17 | nothing better
0x5F0A0  | 58  | NONMATCHING | ~62 | over the limit. The game compares the car first, then the colour (ours the reverse, same meaning); car first 78-119
0x54700  | 13  | NONMATCHING | 13 | only the slot rank of `row`
0x5CA10  | 136 | NONMATCHING | 28 | axis forms 136-328
0x1C8510 | 71  | NONMATCHING | 33 | clamp forms 71-123
0x4E450  | 35  | NONMATCHING | 39 | eager / deferred `add esp,8` is a context effect; the loop pads follow from it
0x15F5E0 | 22  | NONMATCHING | 22 | last BlendKeys 22-182 (`track` in a local 26, mnem 2), lim 22-62
0x1634A0 | 60  | NONMATCHING | 18 | forms of len in both loops 60-180 (`len` first, then subtract: 0x15F5E0 22 -> 399)
0x50F60  | 17  | NONMATCHING | 16 | 17-144; `k = t` copy gives mask 9 but score 20
0x1C2D90 | 9   | NONMATCHING | 17 | offset product per component as in 0x1C3020: no change
0x15F10  | 34  | NONMATCHING | 0  | read: still the merge item in its note (record 0x44CB20 and g_profile one object)
read only, no build: 0x161DE0, 0x5DFD0, 0x1B24A0, 0x5AC20, 0x15C130, 0x1C8870, 0x1C2790, 0x4FCA0, 0x1C1060, 0x1AF980, 0x1AFC90, 0x5A010, 0x4E960, 0x54D90, 0x56DB0, 0x56300, 0x159240 (earlier rounds record 300-20,000 forms on most)
not-attempted: 0x57FA0, 0x5B670, 0x1AF280, 0x1C1CB0, 0x5FD30, 0x19A10, 0x159E80, 0x1C6850

RULES
1. An expression written in both arms of an if is counted twice before the compiler joins the copies. Hoisting it by hand
   lowers the weight of the globals it reads and changes which value gets which register. 0x57040: with RaceLength hoisted, the
   zero took ESI (byte flags stored as immediates) and the two race globals EDI / EBX; written in each arm: ESI, EDI, zero EBX
   (`mov [..],bl`), 272 -> 2. When the first difference is "the zero / counter sits in the wrong register", look for a common
   start of two arms and write it twice.
2. A 16-byte local does not share a stack slot with a variable of an enclosing block, only with those of sibling blocks. If a
   diff has only slot rows and one variable sits in the wrong one of two slots, widen the block of the variable that must NOT
   share with it until it encloses it (0x50A70: `edge` encloses the prompt block). Evidence is this one function; the same idea
   gave nothing at 0x1C59A0.
3. A colour temporary returned by value (MakeColour) follows other slot choices than a named local filled through a reference
   (`const CVec4 &SetColour(CVec4 &c, ..)`), with the same instructions (0x50A70: 10 against 0).
4. The value of an inlined helper gets its own register and a movaps at the join (0x58F80 distance: 471 -> 417).

SPLIT CORRECTIONS: none.
MERGE ITEMS: hud_004.cpp and hud_013.cpp now both hold RacerLapDistance and DistanceToGo; a shared header copy is possible, not tried.
SYMBOLS: none.
BEHAVIOUR DIFFERENCES: none found. branchmap prints one TARGET row for 0x58F80 (0x592F8); read by hand: our build duplicates the
subtraction tail there, same result.
PORT: no uninitialised or dead form added. CONV_EXPOSE(r) is empty off x86; __declspec(align(16)) is used in src/ already.

FILES CHANGED: src/hud/hud_012.cpp, src/hud/hud_013.cpp, src/hud/C_vt_003AB374.cpp, src/game/game_010.cpp,
src/cg1/render2d/render2d_006.cpp. No header, no harness file.

CHECKS
progress + tuscore on the five TUs: 2 gained, 4 better, 0 lost.
37 TUs whose harness includes one of the five files, rebuilt: no score changed.
branchmap --slack 0: no rows for the four others. switchcheck hud/: only the known weak ARMS? row 0x57FA0. constset hud/: 0 rows. annbind: clean.
Link (relink.py on build/ltcgfull_i11, the finished newer snapshot, not i10):
  k3c_a (before 0x50A70 and before 0x58F80's helper): 3969 -> 3970, gained 0x57040, lost 0
  k3c_b (all five files in their final form): 3969 -> 3971, gained 0x50A70 and 0x57040, lost 0
