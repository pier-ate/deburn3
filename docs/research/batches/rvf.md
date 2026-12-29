# rvf: second reading of 23 files reviewed by rv3 (hud, track, camera, ai)

**9 HOLDS, 12 FIXED, 2 OPEN.** Only comments changed. Evidence for the 21 that hold: `build/coord/second_rvf.json`.

| Verdict | Files |
|---|---|
| HOLDS | src/hud/speedo.cpp, escapedistance.cpp; include/hud/timerwidget.h, scorelist.h; src/track/tournament.cpp, texdict.cpp; include/camera/placedcamera.h; src/ai/aigaps.cpp, aituning.cpp |
| FIXED | src/hud/laptimer.cpp, titletext.cpp, scorelist.cpp, crashstyle.cpp; include/hud/speedwidget.h, distancewidget.h, crashbreakerwidget.h, timewidget.h, signstyle.h; include/track/racetasks.h; src/track/neartrafficdebug.cpp; src/ai/aiarbitrator.cpp |
| OPEN | include/camera/flowblend.h, src/camera/camerashake.cpp |

## Corrections and their proof

- **scorelist.cpp** "since the lap's start mark": `lapStart` is set once, when the first lap begins (score.cpp:827, called only while it is -1 or at a rolling start); ScoreLapEvent leaves it.
  The same false statement stood in **include/game/racers.h:78** and above ProgressStartLap in **src/score/score.cpp:805**: corrected there too.
- **titletext.cpp** "needs a text of some 120 letters": the buffers have 32, 64, 80 or 128 places, and FeSplitTitleText gives twice the text's length (eventsummary.cpp:676).
  Three callers pass lastWord, not one (heading, messagewidget, strikeout).
- **laptimer.cpp**: the number shrinks during the tenth of a second, it does not stay large for it; and see the first possible mistake below.
- **aiarbitrator.cpp**: 8 is not the greatest for the sums of risks (aiavoidance.cpp:246); UpdateAheadOfPlayer compares whole races, laps included (LapDistance), not the place on the lap.
- **signstyle.h** "a text sprite keeps a pointer to its style": only the countdown does; the boost messages read entry 0 directly (hudboostbar.cpp:1148), and entry 2 has no known user.
- **neartrafficdebug.cpp** "on the ground": the lines are at the height of the car's origin and turn with its matrix.
- **timewidget.h** `m_target`: stays at the last target when none can be reached any more. **racetasks.h** `m_score`: of the player's last turn, not of this round; one sentence about a word no longer there.
- **crashbreakerwidget.h**: rvc's correction is right about the position; the size is a scale, as for every root node. **crashstyle.cpp**: the whole widget pulses, not the button.
- **speedwidget.h**: unexplained tag "V083", unit of `m_shownSpeed`. **distancewidget.h**: `m_active` was unexplained (no reader found).
- **camerashake.cpp**: rvc's corrections (four waves die away, only one wave for a picture) agree with the table at 0x3F7140. BlendWaveValue still said that the amplitude always decays to 0: corrected, as in flowblend.h.

## What the OPEN files need

**`SHAKE_SWAY` is a wrong name.** Its waves (g_blendWaves 3 to 5) are a quarter of a degree at 57 half-cycles a second and a centimetre at 23 and 7, each multiplied by another sine at 23 or 27:
a fine, fast tremble, not a sway. Rename the enumerator to `SHAKE_TREMBLE` in flowblend.h and camerashake.cpp (four uses; no other file has it), and the words "sways", "swaying" and
"the sway's" in the heads of both files and above the table. After that both hold. Nice to have: `Start(0, 1)` in race/crashmodestate.cpp:127 is `Start(SHAKE_CRASHBREAKER, SHAKECLOCK_REAL)`.

Smaller wish: the macro `g_strikePipTexture` (scorelist.cpp, groupboard.cpp, symbols.csv 0x4608F4) is the skull: `g_skullTexture`.

## Possible mistakes of the original game (from reading, not tried in the game)

- 0x51910: after the finish `lap` is above the lap shown (score.cpp:3274, laptimer.cpp:145), so every frame starts the pulse again and the number stays a quarter larger until the HUD goes.
- 0x521F0: in a later lap, with a medal won and the next one missed, the bar shows the missed target's time beside the picture of the medal already won (timewidget.cpp:197, 221, 278).
- 0xC5A20: twice the text's length is too little room when most words have two or three letters, so such a title loses its end (each capital and each following letter costs a code of two places).
