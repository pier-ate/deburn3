Batch h6a (Opus), wave h: audio, AI, camera, physics and score leftovers

RESULT: 0 new harness MATCHes, 0 lost; 7 functions improved; 1 whole-program loser fixed (sublink evidence only), 1 diagnosed.

WHOLE-PROGRAM LOSERS
0x13B270  12 -> 0 in a sublink of all 849 snapshot objects with only cg1/audio/audioengine.cpp recompiled (not a full ltcgfull run).
          Cause: 0x13B270 reads the named const g_k384208 (2^-16); audioengine.cpp's CListenerRef::Update 0x1C9F10 wrote the same
          value as a literal. LTCG merges a named const with an equal literal it has already compiled, and 0x13B270 then compiles as
          with a literal (writing the literal in 0x13B270 gives the same 12 in the harness). Fix: g_k384208 in the literal's place
          (the game reads 0x384208 in both). Harness MATCH kept.
0x159750  6 in the link = g_camScanSpeedMid (0x3F7108) escapes there. Escaping it in the harness driver gives exactly the same
          two rows. The game never takes its address. The fix is a config row (merge item 1); NOT tested in a full link.

va        | insns | status                 | attempts (see below) | note
0x16AAC0  | 219   | NONMATCHING 221 -> 22  | ~3000 climbed | same instruction count; x/y in swapped XMM registers and two loads left
0x1935F0  | 663   | NONMATCHING 226 -> 101 | ~1500 climbed | needs two driver escapes (g_worldTime, g_scoreRacerCount73A188); left: -1 in EBX
0x171E30  | 388   | NONMATCHING 134 -> 96  | ~1500 climbed | mode test is a switch; left: register homes, order of the velocity copy
0x136610  | 312   | NONMATCHING 99 -> 68   | ~70 climbed   | wheel kind and curve evaluation as inline helpers; ~10 s per build, so barely explored: worth another pass
0x161DE0  | 211   | NONMATCHING 171 -> 148 | ~700 climbed  | left: buf kept in EBP for the whole function
0x174740  | -     | NONMATCHING 62 -> 50   | ~480 climbed  | first arm through an entry pointer
0x1987A0  | -     | NONMATCHING 31 -> 26   | ~125          | rb/combo before points, bonus as a ternary assignment
0x1959A0  | -     | NONMATCHING 25         | ~100 climbed  | no change
0x178E10  | -     | NONMATCHING 44         | ~480 climbed  | no change
0x16A3E0  | -     | NONMATCHING 73         | 10            | no change; re-read forms lose 0x16A4E0 / 0x16A7D0
0x14A710  | 667   | NONMATCHING 96         | 2             | no change
0x155FD0  | 180   | NONMATCHING 34         | read only     | the double store to seg[1] is in the game (0x1560BB, 0x1560EC)
0x128D40 0x130C80 0x13FE10 0x149B30 0x145F60 0x169E80 0x146530 0x192EA0 | NONMATCHING, unchanged | diff and notes read only, no form built
0x13EF40 0x154A70 0x1CC910 0x1CC130 0x1CA9A0 0x178630 0x16EC70 0x15D7C0 | not attempted

About the attempt counts: they are estimates from build throughput. The climber's own counter also counts attempts that failed at
once (three long runs printed 5,700 to 24,000 "built", far more than could have been compiled), so those runs searched less than their
time suggests, and "no better form found" is a search result, not evidence that none exists. The applied forms were simplified by hand
and re-scored; for 0x1935F0 each change was also reverted alone and the ones with no effect dropped.

CANDIDATE RULES (each rests on the one function named; not validated on 3 cases)
1. (0x13B270) A named const whose definition LTCG can see is merged with an equal float literal used by an earlier function; a match
   that depends on the named form then fails only in the whole-program link. Look for a literal of the same value in the TUs that link
   before it.
2. (0x16AAC0) VC threads a repeated `if (flag)` through its predecessors when the statement before it is itself split on the flag:
   `y = flag ? y - m : y - m;` then one shared `if (!flag) .. else ..` gives the game's per-side jumps into a shared tail
   (205 with a plain `y -= m`, 22 split). The arm order of the shared test decides which copy keeps the tail (flag first 168-175,
   `!flag` first 80, other text equal).
3. (0x16AAC0) A call that gets its own out-parameter locals changes the slot order of the shared ones (31 -> 22).
4. (0x171E30) `mov eax,[m]; dec eax; je` for a test against 1 came from a switch; `!= 1` gives cmp [m],1.
5. (0x1935F0) The harness score with g_worldTime escaped (210) equalled the whole-program score: check the driver's escapes first when
   the two scores differ.
6. (0x16AAC0) An unused local helper struct method containing a CVec4 local changed the score 80 -> 189: keep generated variants free of
   dead helpers.

BEHAVIOUR DIFFERENCES: none found. Note: in 0x161DE0 `i == count` as the miss test scores 143 but takes the hit path for a negative
count, which the game does not; `i >= count` (148) is in src/.

CHANGED FILES
src/ai/ai_005.cpp src/ai/ai_016.cpp src/ai/ai_014.cpp src/ai/ai_003.cpp (annotation) src/ai/C_vt_003A964C.cpp
src/score/score.cpp src/camera/cameratuning.cpp src/camera/C_vt_003A93D0.cpp src/physics/physics_002.cpp
src/audio/vehicleaudio.cpp src/audio/audio_015.cpp (annotation) src/cg1/audio/audioengine.cpp
harness/score/score.drv.cpp (escapes) harness/cg1/audio/audioengine.drv.cpp harness/ai/ai_014.drv.cpp harness/ai/C_vt_003A964C.drv.cpp
harness/camera/C_vt_003A93D0.drv.cpp harness/physics/physics_002.drv.cpp (definition of g_k384208)

MERGE ITEMS
1. config/data_noescape.csv: 0x003F7108,g_camScanSpeedMid,h6a: escaping it costs 0x159750 in ltcgfull (6); not address-taken in the game
2. Optional, not needed for 0x13B270: other files that still write 2^-16 as a literal where the game reads 0x384208:
   src/game/game_010.cpp:600, src/vehicle/playercarrumble.cpp:2917, src/vehicle/surfaces.cpp:169 and 1679, include/core/maths.h:275.
3. Confirm 0x13B270 and 0x159750 in the next full ltcgfull run.

SPLIT CORRECTIONS: none.   SYMBOLS ROWS: none.

CHECKS: progress.py --force --no-map + tuscore.py --cmp against the scores saved before this batch, 0 lost and no DRIFT in all of:
audioengine 76/80, ai_014 16/20, C_vt_003A964C 2/2, C_vt_003A93D0 14/15, physics_002 47/58, vehicleaudio 22/25 (re-run after 0x136610),
ai_005 6/7, ai_016 72/83, score 65/73, cameratuning 39/43, ai_003 7/11, audio_015 45/48, and vehiclemodel 30/34 (its harness includes
ai_016.cpp; 0 changed). annbind.py: no rows. No whole-program link was run on the final sources. No background job left running.
