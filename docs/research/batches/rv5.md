# rv5: readability reviews of score, game, race, gamemodes, fx

23 files are recorded in `build/coord/reviews_rv5.json`. A harness run of the five folders after the edits: all match, tree 4254 of 4254, EA 433 of 433. No full link.

**Read and corrected, not recorded:**

| File | What it needs |
|---|---|
| score/ score.cpp, combo.cpp, combo.h, scorestate.h; game/racers.h | the renames of ERaceState, g_slamMessages, g_flashPatterns, CurrentEvent, ProgressPointsA / B |
| score/ boostfx.cpp, boostfx.h | g_boostFxA / B are the bloom of the track |
| score/ scoreshadow.cpp, scoreshadow.h; fx/roadboxes.cpp; gamemodes/crashturnsresult.cpp | file names (table) |
| game/ eventrecords.cpp, eventrequest.h, gameobj.h | names that say the wrong thing (table) |
| score/ scoregate.h, scoremessage.h, scoreprogress.h; game/ racesetup.h, b3game.h; gamemodes/ gamemode.h, stagelogic.h, modec.h | read, but not every member compared with its users |

Not read: fx/ crashcount.cpp, crashpickups.cpp, crashrecorder.cpp; game/locks.cpp; gamemodes/ onlinecrash.cpp, saveflow.cpp, savewait.cpp, memorytable.cpp; race/placementmatrix.cpp.

**Rename wishes**

| Address | Now | Wish | Reason |
|---|---|---|---|
| racers.h | RACESTATE_GRID, _ROLLING | _ROLLING_START, _STANDING_START | the wrong way round |
| 0x3A4B38 | g_slamMessages | g_aftertouchMessages | texts of the aftertouch takedowns |
| 0x3A2638, 0x4A1E24 | g_flashPatterns, g_nextFlashPattern | g_hornPatterns, g_nextHornPattern | they drive the horn |
| 0x19A030 | CScoreCombo::CurrentEvent | ComboVictim | returns the racer hit last |
| combo.h | ProgressPointsA, B | TotalPoints, EventPoints | what they are |
| 0x7397C0, 0x7397C4 | g_boostFxA, g_boostFxB | g_bloomThreshold, g_bloomIntensity | CB3StaticTrack's members |
| scoreshadow.* | CScoreShadowView, SetupScoreShadow, the file | carshadow names | nothing to do with score |
| fx/roadboxes.cpp | file | crashramps.cpp | CB3CrashRamp, CRampMarker |
| gamemodes/crashturnsresult.cpp | file | crashpartystart.cpp | OnCrashStart 0x27CC0 |
| eventrequest.h | SEventKey, SEventEntry m_event, m_track | swap the two | the first is the track |
| eventrecords.cpp | SCarPick car, prefix | carClass, carNumber | what they hold |
| gameobj.h CViewSlot | m_startTime, m_reset | m_lastInputTime, m_active | b3game.h slot0Time, slot0Active |
| b3game.h | idLo, idHi | randomA, randomB | the random generator's state |
| slot 46 | CanRestart | HasRollingStart | what all its readers ask |
| raceintro page | m_canRestart | m_closesItself | the screen goes after 3 s |

**False claims corrected** (most telling): rivals of a road rage get harder after a crash (they have difficulty type 2 from the start); the info screen of a race is closed at once (it stays 3 s over the rolling start); in the crash party the other racer's result is cleared (the crash counts for both); all hits damage a car in a road rage (only slams, shunts and crashes); the blur is the boost's (the speed's); the AI flashes its lights (sounds the horn); the crash camera scores every car's speed (the owner's only); eventrecords reads the lobby's list (Data/stagehed.bin); playerNames has no reader.

**Possible mistakes of the original game**

- 0x25850: Road Rage sets difficulty type 2 on rivals that already have it, so the rule "harder after a takedown with the locked boost bar" does nothing.
- 0x195CE0: a rival is shown TAKEDOWN DENIED with points, but both amounts go to the racer who escaped.
- 0x1994D0: the sixth quick takedown reads past its table (300 points, REVENGE!).
- 0x192EA0: reads a null segment when no road is near the lap gate.
- 0x1797F0: m_speedBlur is eased the wrong way round, so it jumps.
- 0x18510: Validate compares with slot 0's time stamp for every slot (no effect: callers only ask for damage).
- 0x5EC40: PickEventCar would divide by zero for a class without cars.
