# tv4: is the name true? profile, gamemodes, game, hud, score, app, assets, input

**Read:** profile, gamemodes, game, hud, score and app, their headers, and the .cpp files of assets and input. Of the old, unchanged
code only the parts under "Not reached" were left out. The three online crash modes' `Update` have their step comments.

**Claims.** The counts are estimates kept while reading, not a list. About 800 checked; about 190 of them are new since `1e592264c`.

| Kind | False or misleading | Corrected here | Row in `build/names2/tv4.csv` |
|---|---|---|---|
| comment | about 57 (about 15 new) | all | |
| local, parameter | about 42 | all | |
| enum constant | 1 (`SAVESTATE_NOT_FOUND`, now `SAVESTATE_FORMATTING`) | 1 | |
| member | 31 | | 31 |
| function | 24 | | 24 |
| global, macro | 21 | | 21 |
| `kr`/`k` constant | 9 | 3 got a comment | 6 |

The new lists of enum constants otherwise hold: goals, films, HUD types, contacts and event titles were compared with the game's texts.

**The worst ones**
- `DetectCrashNearMiss` (score.cpp): front and back were exchanged for both cars; `min.z` is the back.
- `CB3FinishedScore::finished` never means finished: it is the pursuers' team of an online Road Rage.
- `CScoreShadowView::light` is the camera's place, `CScoreShadowCaster::up` the way the car faces.
- `SetupSingleRace` sets up the World Tour's events and `SetupMultiRace` the single ones; its `player` was the stage of the series.
- The memory manager's `m_crash..` blocks belong to the split screen, not to the crash mode.
- `CInput::rumbleEnabled` is the other way round: true stops the motors (comment; probably the original's meaning is "paused").
- `TimeSinceMarkA/B/C` return whether something happened within a time, not a time.
- `krLightDamageBoost` and `krHeavyDamageBoost` are limits of the car's health, and `kTextLeftEdge` is a lower right corner. Their
  names decide the data's order, so they have only a comment.

**Rows:** 82. The one for `krStartCountdown` is for onlinecrash.cpp only. Members that are common words are marked "By hand".

**Unclear:** `krStartCountdown` (30.0) in onlinecrashtour.cpp and onlineturncrash.cpp has no reader; probably the time limit too. The
constants called `krLap..` in buttonprompt.cpp and `krBoost..` in aftertouchicon.cpp belong to other things (IMPACT TIME, the
aftertouch arrows), and the order of the derived ones hangs on the names. `CVehicle::m_boost` counts seconds after a crash there.

**Not reached:** the tables of assets (`*.inc`), all of vehiclelist.cpp behind `GetRegion`, and the old parts of carviewer.cpp and
feloadtask.cpp.
