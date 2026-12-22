h5h: HUD, game modes and race set-up, third pass

No new harness MATCH in the tree; 7 functions better, 0 lost. Three more functions reach score 0 in scratch builds through
two shared-header parameter orders (merge items A and B).

Table: va name (file) | size | status, old -> new score | variants built | note
(size as game instruction count where I had the diff open)

0x521F0 UpdateRaceTimeView (hud/hud_008)          | -        | NONMATCHING 144 -> 14 | ~60   | 0 with merge item A (scratch)
0x51230 (hud/hud_006)                             | -        | NONMATCHING 24        | sweep | 0 with merge item A (scratch); annotation only
0x50790 CMessageWidget::Update (hud/hud_005)      | -        | NONMATCHING 22        | sweep | 0 with merge item B (scratch); annotation only
0x29DF0 CModeCOnline::V23 (gamemodes_013)         | 68 insn  | NONMATCHING 21 -> 2   | ~85   | left: operand order of the m_minFill product; permuter 90 s: 2
0x15F10 CB3Game::LoadStep (game/gameobj)          | 373 insn | NONMATCHING 114 -> 53 | ~55   | left: frame 8 against 4, g_profile stored as an immediate, loop pads
0x50F60 CLetterboxWidget::UpdateTransition        | 150 insn | NONMATCHING 132 -> 82 | ~450  | hud/C_vt_003AB374; left: slots, the top bar's two subtractions
0x5A010 CB3HUDTakedowns::Refresh (hud/awards)     | -        | NONMATCHING 64 -> 40  | ~105  | left: scheduling only
0x4FCA0 HudDrawBoostIcon (hud/hud_003)            | 293 insn | NONMATCHING 130 -> 122| ~130  | left: pulse spilled next to fade[], CVec4 slots
0x56DB0 CB3HUDScore::Prepare (hud/strikeout)      | -        | NONMATCHING 20 -> 18  | 20    | left: m_poolId load, fresh zero in EDX
0x4E450 HudDrawPopupBar (hud/C_vt_003AB32C)       | 288 insn | NONMATCHING 187       | 55    | 178 with merge item C
0x57FA0 ShowBarEntry (hud/hud_012)                | 239 insn | NONMATCHING 161       | ~230  | see "Harness finding"
0x5F0A0 SetupSingleRace (game/eventrecords)       | 257 insn | NONMATCHING 77        | 84    | nothing below 77
0x5F7B0 (game/eventrecords)                       | -        | NONMATCHING 32        | 6     | 32-103
0x5DD40 DrawFadeQuads (game/game_010)             | 149 insn | NONMATCHING 99        | 89+   | own and callee parameter orders only
0x2AF10 SyncSnapshotToSession (gamemodes_013)     | -        | NONMATCHING 90        | 42    | loop bound s->numLocal 89, not kept
0x2A180 (gamemodes_013)                           | 183 insn | NONMATCHING 129       | 28    | g_netClock escaped: 163+ and 3 MATCHes lost
0x2A720 (gamemodes_013)                           | 315 insn | NONMATCHING 40        | ~270  | nothing below 40
0x23DE0 UpdateCarParts (gamemodes_003)            | -        | NONMATCHING 42        | ~175  | scratch registers one step off, 0x23F8B-0x240B8
0x25CC0 (gamemodes_007)                           | 178 insn | NONMATCHING 31        | 40    | nothing below 31; annotation not changed
0x59D20 (hud/awards)                              | -        | NONMATCHING 18        | sweep | SetText / SetupFontText orders: no change

Callee parameter-order sweep only, nothing better, no source work: 0x50A70, 0x526C0, 0x55150, 0x54D90, 0x56570, 0x56300,
0x4EF50, 0x29140, 0x2B690, 0x24400, 0x26C20, 0x5FD30, 0x5C380, 0x19A10, 0x58AD0. (In 0x56300 / 0x56570 / 0x56DB0 nine of the
25 orders of the callee Init did not build.) 0x19A10 already has a header fix recorded in batches/f4b.md.
The build/permuter result of 55 for 0x55150 was not used.

BEHAVIOUR DIFFERENCES: none found.

HARNESS FINDING
0x57FA0's 161 is flattered. h3s removed the pins on pos / pivot / colour from SetPromptText's stand-in in
harness/hud/hud_012.show.cpp, whose body never reads them, so LTCG drops the arguments and with them the caller's pushes and
stores in cases 9-12 (0x58138-0x5816D). A stand-in that reads them scores 173. File left as it is. The h3s note "168 -> 161"
is therefore not a real gain, and other TUs whose SetPromptText stand-in ignores the three pointers may have the same fault.

NEW RULES
1. Where a callee's register parameters stand in its DECLARATION decides when the caller loads them relative to its stores.
   The stack parameters' relative order is fixed by the pushes; the EAX / ECX parameters can stand anywhere, and only trying
   every place shows it. 0x51230 24 -> 0, 0x50790 22 -> 0, 0x521F0 14 -> 0, and in other TUs 0xB8BC0 382 -> 346,
   0xC4690 99 -> 78, 0xCD350 68 -> 45 (all scratch builds). Tool: build/agent_h5h/go.py.
2. Two spellings of one object. When the game copies a register where ours shares it (`mov edx,eax; mov eax,[edx*4+A]`) or tests a
   value it has just stored (`mov al,bl; cmp al,bl`), write through one expression and read back through another: a pointer
   for the stores, the full member path for the loads. One pointer for both lets VC fold them.
   0x29DF0 21 -> 2 (stores through `bar`, m_30 re-read through the racer); 0x15F10: the clock's address written at both inlines
   87 -> 60, the file header reached twice 114 -> 87 (it also keeps the constant 7 in EDI and moves the queue to ESI).
   It did not help 0x25CC0, and gave only 2 in 0x56DB0.
3. mm:ss.cc split: an int `mins` local, then the seconds rebuilt in steps in one variable (`lap = mins; lap *= 60; lap += secs;
   lap += cs * 0.01`). 0x521F0 144 -> 53; it also ended a scratch-register rotation through three later calls.
4. The declaration order of by-address CVec2 locals in an arm decides whether a constant used by both arms is hoisted
   (0x521F0: uv0 right after uv1, 53 -> 16).
5. A position built from several terms is one vector updated in place (`pos = anchor; pos += move; pos -= size`), not a
   constructor with two long expressions (0x50F60: most of 132 -> 82).

MERGE ITEMS (scratch builds only; nothing applied outside src/hud, src/gamemodes, src/game)
Script: python build/agent_h5h/apply_order.py FUNC NARGS ORDER [--skip SUBSTR,..] [--apply]. Without --apply it lists the files. It was
only run dry; the reorder code is the one the sweeps used. It does not touch mangled names in annotations.

A. CFeSprite::SetText 0xF68E0 (and CHudSprite's view of it)
   now (pos, colour, colour2, height, scale, flags, maxWidth, pivot, text)
   to  (pos, pivot, colour, colour2, height, scale, text, flags, maxWidth)
   apply_order.py SetText 9 071234856 --apply   (39 files: build/agent_h5h/order_A.txt)
   Gives 0x51230 -> 0 and 0x521F0 -> 0. 0 lost over hud_001, 004, 006-010, 012-014, 016, awards, C_vt_003AB32C, hudsigns,
   render_004 and the frontend/widgets callers. harness/frontend/screens/C_vt_003AC03C.drv.cpp is in the list and was NOT in that
   check. The list includes src/hud/hud_001.cpp (2 calls), which I was told to leave alone.
   Keep text after scale: (pos, pivot, colour, colour2, height, text, scale, ..) costs 0xDC3E0 +8.
B. CHudSprite::SetPromptText 0x5AA60
   now (font, text, pos, pivot, colour, a, b, c, height, d, maxWidth)
   to  (font, pos, pivot, colour, a, b, c, height, text, d, maxWidth)
   apply_order.py SetPromptText 11 0234567819a --apply   (44 files: build/agent_h5h/order_B.txt)
   Gives 0x50790 -> 0, plus 0xB8BC0, 0xC4690 and 0xCD350 as in rule 1. 0 lost over the callers' TUs, with one gap: SetPromptText's own
   MATCH in src/game/game_010.cpp could not be checked, because its FUNCTION annotation holds the mangled name. Update that
   name with the change and re-run game/game_010 first. A and B were tested separately, never together.
C. FormatScoreLine 0x4ED40, include/hud/hud3ab32cwidget.h
   now (index, buf, size, msg), to (buf, size, index, msg): 0x4E450 187 -> 178, no other function of the TU changes.
   apply_order.py FormatScoreLine 4 1203 --apply (3 files; the forceinline wrapper FormatScoreLineW keeps its own order).
D. Lead only: Draw2DTexturedStrip with order 02134 gave 0x4FCA0 -5 (before this batch's edit); not checked in its other callers.

Split corrections: none. symbols.csv rows: none. New XDK functions called: none.

CHECKS
progress.py --force --no-map and tuscore.py --cmp against the baselines from the start of the batch, for all 14 changed TUs: 0 lost, no
DRIFT or ERROR line. No full-tree or whole-program run was made.

FILES CHANGED
code:            src/hud/awards.cpp, src/hud/hud_008.cpp, src/hud/C_vt_003AB374.cpp, src/hud/hud_003.cpp, src/hud/strikeout.cpp,
                 src/gamemodes/gamemodes_013.cpp, src/game/gameobj.cpp
annotation only: src/hud/hud_005.cpp, src/hud/hud_006.cpp, src/hud/hud_012.cpp, src/hud/C_vt_003AB32C.cpp,
                 src/gamemodes/gamemodes_003.cpp, src/game/eventrecords.cpp, src/game/game_010.cpp
No harness or include file changed. No background job left running.
The new annotations cite docs/research/batches/h5h, so file this report there.
