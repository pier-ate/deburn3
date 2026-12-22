h8d (Opus escalation): HUD, in-game text sprites, menu screens, 2D library

RESULT: 36 targets assigned. Source forms built for 16: 2 new MATCH (harness), 10 improved (0x5C380 only as a side effect of
0x5AC20), 5 without gain. 0 lost. 0x759F0: harness probe only. The other 18: 8 only re-read, 10 not touched.
"Attempts" = different source forms built, rounded from the climb logs. Sizes are build/map/functions.csv's (Ghidra), which can stop
short of a switch's cases.

va       | size | status                 | attempts | note
0x1C23E0 |  939 | MATCH (68 -> 0)        |   45 | DrawFeCaptionText: the whole black colour (a2 and black.w included) set before the outline product
0x5F7B0  |  851 | MATCH (32 -> 0)        |   22 | SetupTeamRace: the 64-bit track id copied word by word, low first in the arms, high first in the default arm
0x54700  |  604 | NONMATCHING 270 -> 171 |  550 | harness fault first (270 -> 246), then one vector for pivot / result / position
0x73490  | 1207 | NONMATCHING 312 -> 168 |  530 | player indices picked again in the split-screen arm (-> 245 alone); PickRow on bytes
0x4E960  |  980 | NONMATCHING 331 -> 140 | 1400 | SkewX(CVec2 &) helper (-> 279), slant in statements (-> 210), SetXY helper (-> 140)
0x5AC20  | 2606 | NONMATCHING 645 -> 505 |  730 | rotation axes as two named vectors (-> 533 alone)
0x1C1CB0 |  971 | NONMATCHING 409 -> 242 |  900 | twin of 0x4E960: SkewX (-> 390), SetXY (320 -> 259), glyph scale as one vector
0x1C28E0 |  728 | NONMATCHING 182 -> 81  |  300 | y read after the first glyph offset (-> 94), tl + ext; 65 with merge item 1
0x1C4A60 | 1145 | NONMATCHING 266 -> 158 |  330 | cells[r * cols + c] without running index or cell pointer
0x5F0A0  |  977 | NONMATCHING 77 -> 68   |  575 | car compare on whole 64-bit ids
0x50F60  |  603 | NONMATCHING 82 -> 79   |  570 | shift as two floats, colour one component at a time
0x5C380  | 1673 | NONMATCHING 193 -> 188 |    0 | side effect of 0x5AC20
0x81BB0  |  997 | MATCH in harness; 11 in the whole-program snapshot, not fixed | 9 | see below
0x56570  |  805 | NONMATCHING 23         |   35 | slot order of `size` and the constructor temporary; nothing below 23
0x59D20  |  608 | NONMATCHING 18         |   13 | player / view register swap; nothing below 18
0x5DD40  |  649 | NONMATCHING 99         |   50 | no single change helps
0x1C4FA0 |  509 | NONMATCHING 115        |  316 | no gain
0x759F0  |  949 | NONMATCHING 55 (41 in snapshot) | 0 | harness fault not found: 33 real objects swapped in one at a time, none helps
0x1C3020 |  653 | not-attempted (57)     |    0 | diff read only (465 earlier orders)
0x1C2D90 |  636 | not-attempted (9)      |    0 | read only
0x82010  |  636 | not-attempted (17)     |    0 | diff read only, heavily explored before
0x78DD0  | 1340 | not-attempted (17)     |    0 | diff read only, heavily explored before
0x774B0  |  502 | not-attempted (14)     |    0 | diff read only, heavily explored before
0x5A010  |  894 | not-attempted (40)     |    0 | diff read only: scheduling left
0x7F1E0  | 1816 | not-attempted (87)     |    0 | diff read only
0x5B670  | 1136 | not-attempted (642)    |    0 | fieldcheck / constset only: the one flagged row (1.5 at +0x10a) is a misaligned pair, our t15 uses 1.5 too.
         |      |                        |      | Next: the 0x5AC20 forms
0x1C2790 |      | not-attempted (19)     |    0 | only watched during the FeWrapLine sweep: unchanged
0x1C1060, 0x1C59A0, 0x1C8510, 0x1C8870, 0x4FCA0, 0x4E450, 0x50A70, 0x57FA0, 0x58F80: not attempted
(0x1C1060 = FeWrapLine itself: 15, unchanged by the sweep).

0x81BB0 IN THE WHOLE PROGRAM (item 3)
In ours one car-name load goes to EAX and is copied to ECX (`mov eax,[edx+eax*4]; test eax,eax; .. mov ecx,eax`); the game loads ECX
directly. The other rows are that load's twin and jump targets moved by the extra instruction. Relinked one at a time against
build/ltcgfull_h6, all still 11: g_carTextIds defined with its real values, a block-local name in the case arms, the name lookup as one
helper, a bank local, a non-const name, `text` declared before `value`.
Swapping the real cg1/string object into the harness gives 201, so that is not the context either. Cause not found. 0x755E0 (2 in the
snapshot) was not looked at.

BEHAVIOUR DIFFERENCES
None found in game logic. One data fault in the whole-program link: g_carTextIds (0x39FFB8, 67 ints) is declared in four src files and
defined in none, so it is an unresolved symbol there (merge item 2).

NEW RULES
1. Text-quad corners mixed from two others: `SetXY(c[1], c[3].x, c[2].y)` (inlined, floats by value) loads x and y before either store,
   the game's `mov ebx,[x]; movss xmm3,[y]; mov [p],ebx; movss [p+4],xmm3`. Two assignments, or `= CVec2(x, y)`, do not
   (0x4E960 210 -> 140, 0x1C1CB0 320 -> 259).
2. The skew of a corner through an inlined helper taking `CVec2 &` frees a register: written out, ours shares one product between two
   corners (0x4E960 331 -> 279, 0x1C1CB0 409 -> 390).
3. A 64-bit id the game copies as load low / store low / load high / store high is copied word by word in the source
   (0x5F7B0 32 -> 22; high word first in the default arm: -> 0). An __int64 or struct copy loads both words first.
4. In TU eventrecords an extra inline function above 0x5F7B0 costs 0x5F4A0 its match (0 -> 2): use a macro there.
5. Rotation axes used several times: named CVec2 locals, not `CVec2(a, c)` at each use (0x5AC20 645 -> 533).
6. A stand-in that keeps a pointer two calls down makes the caller's vector escape (0x54700 270 -> 246).
7. An index pair can be picked twice in the game's source: check for a second flag test before the second use (0x73490 312 -> 245).
8. Finish one local aggregate (all four components) before the next product (0x1C23E0 68 -> 0).

MERGE ITEMS
1. FeWrapLine 0x1C1060: parameter order (text, cursor, font, scale, next, flag): python tools/reorderargs.py FeWrapLine 6 102345.
   In a scratch copy 0x1C28E0 gains 16, 0x1C1060 / 0x1C2790 unchanged, 0 lost in render2d_005. Not applied: it is also declared and
   called in src/frontend/widgets/C_vt_003AB540.cpp and defined in its driver, whose callers (0xC1ED0, 0xC21F0) I did not score.
2. tools/gentables.py row ("g_carTextIds", 0x39FFB8, 67, "i32", "src/camera/cartextids.inc") plus its definition in camera_005.cpp.
   It does not change 0x81BB0's score.
3. include/hud/strikeout.h: CB3HUDPrimaryMessageHandler::IsDone() 0x54610 should return bool (its caller 0x54700 tests AL). Optional:
   the 171 above is reached without it.

SPLIT CORRECTIONS: none.   SYMBOL ROWS: none.   NEWLY CALLED XDK FUNCTIONS: none.

CHECKS
progress.py --force --no-map on every changed TU: no error, no DRIFT. tuscore --cmp against the start of the batch: 0 lost, nothing worse.
16 other TUs that link the changed 2D / game_010 bodies were rebuilt: no score changed. Their "before" is the last harness build found on
disk, not one I made at the start. annbind.py: no row. No whole-program link of the new sources was made.

CHANGED FILES
src/cg1/render2d/render2d_005.cpp
src/frontend/screens/C_vt_003AC0A4.cpp
src/game/eventrecords.cpp
src/game/game_010.cpp
src/hud/C_vt_003AB32C.cpp
src/hud/C_vt_003AB374.cpp
src/hud/strikeout.cpp
harness/hud/strikeout.drv.cpp
harness/hud/strikeout.settext.cpp (new)
