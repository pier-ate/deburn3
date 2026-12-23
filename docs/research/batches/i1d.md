i1d (Opus): menu screens, HUD, in-game text, 2D library   [done]

va       | status (old -> new)  | attempts | note
0x73490  | NONMATCHING 142      | ~290 | see LEADS
0x1C4A60 | NONMATCHING 141      | ~190 | see LEADS
0x80BD0  | NONMATCHING none -> 16 | ~40 | had no score: the body was behind #if B3_MVP / B3_FINAL_DRAFTS and the driver had no stand-ins; first build 159
0x8C920  | NONMATCHING 77       | 7    | exposed counter, SetCurrentScreen inline, first text after the call: 77-90

0x837F0  | NONMATCHING 389      | 14   | not applied, see LEADS
0x4F020 0x4F220 0x82010 0x759F0 0x55150 0x4E450 0x5F0A0 0x7F1E0 0x1C8870 | unchanged | 0 | diff, source and earlier notes read; no new idea
0x1C3020 0x73CE0 0x54700 0x5AC20 0x5C380 0x5CA10 0x1C59A0 0x57040 | not attempted | 0 | budget went to the three functions at the top

Matched 0, improved 1 (0x80BD0, first score), tried 5. No relink run: the real body of Show now also enters the whole-program link (it was a
guarded-out stub there), so the coordinator's next full link should be compared for 0x80BD0's callers (0x69340) and callees.

FILES CHANGED
src/frontend/screens/C_vt_003ABFB4.cpp, harness/frontend/screens/C_vt_003ABFB4.drv.cpp
(annotations of 0x73490 and 0x1C4A60 not updated: their leads are only below)

MERGE ITEMS
- include/frontend/screens/backgroundopen.h: the three `tint = *(const CVec4 *)g_feCameraTarget` should go through an inline_depth(0) copy helper
  (CopyTint in src/frontend/widgets/C_vt_003AB4F0.cpp): the game calls operator= 0x116A0 out of line. Tried: 0x774B0 stays MATCH, 0x80BD0 same
  score 16 through OpenBackground(.., 11). Not applied (existing body in a shared header; i1d briefly edited it and put it back).
- include/frontend/flowscreens.h: the comment that Show is a draft the whole-program link does not compile is out of date.

LEADS
0x837F0: SongGroup's seven vectors in one `CVec2 q[7]` written by component: 373, filled in reverse index order 361, but the frame is 0x68 (game 0x58).
  The game's (-1,-1) and (2,2) of the start share the group's LAST slot (esp+0x38); ours put them in a slot of their own at 0x10.  Named
  vectors, one-element arrays, unions and blocks: 389; a struct of seven: 373.
0x80BD0: left: the clears of 0x55927F and the phase store come before the widget's stores in the game, among them in ours. No effect: order of the
  stores, escapes, storage layout, object order, an extra object in front, raw offsets from g_feFade, the whole Open body.
0x73490: `a` (rows added so far) is an unsigned char in the game (xor al,al / inc al / movzx at each use): with it the body of the second loop has
  the game's instructions, but i takes EDI (game EDX) and the score rises to 197-230.  Everything after the loop already agrees.
0x1C4A60: the register differences from the function's start to 0x1C4CE1 have ONE cause: the game does not reuse the grid pointer after
  `if (cell.measure)` (0x1C4BE6 mov eax / test eax, then 0x1C4BF2 reads spr+0x30 again).  A probe with _ReadWriteBarrier() as the
  first statement of that if (or a volatile read of the grid there) gives 158 -> 68 with every row before +0x2E1 equal.  The same happens at
  0x1C4E14 (maxW read again through a copy of the pointer).  About 45 natural forms tried (inline tests, bool locals, goto, do/while(0),
  struct copies, other spellings of the +0x30 read, dead temporaries): none does it.
