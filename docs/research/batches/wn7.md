# wn7: the wrong names of tv1 to tv6, renamed

**Input:** the 471 rows of `build/names2/tv1.csv` .. `tv6.csv` and 15 of my own (row 0 points left, the pursuers, the crashbreaker pickup).

**Applied**

| kind | names | places |
|---|---|---|
| members, methods | 212 | about 1,500 |
| functions | 63 | 468 |
| .bss globals | 17 | 121 |
| constants, initialised globals | 184, and 8 in one file only | 720 |
| files (`carnameids.inc` -> `carearnedtextids.inc`, `cardescids.inc` -> `carearnedtitleids.inc`) | 2 | 4 |
| by hand: enum values, locals, parameters, `CB3StaticTrack::m_relocated` | about 25 | about 100 |

**Conflicts, settled by the code**
- 0x198210 `TimeSinceMarkC`: tv4's `ResetWithin`, not tv1's `WithinTimeOfReset`.
- Exchanged in one step: `m_onlineCrashRecordsMenu` / `m_onlineTrackRecordsMenu`; TEXT_LETTERS_PASSWORD -> _NAME with _MAIL -> _PASSWORD; CSound3DParams `priority` -> `startSample` with `b44` -> `priority`.
- `CFlowCamera::target` is `keyTable`: a local `keys` in playerflow.cpp was in the way of tv2's name.
- `krMedalSize`, `krLinesFadeTime`, `krStartCountdown` and `UpdateRight` also exist in other files with another meaning: renamed in the one file only.

**Skipped:** `krStartCountdown` in onlinecrashtour and onlineturncrash (not proved); `krLightDamageBoost`, `krHeavyDamageBoost`, `kTextLeftEdge` (tv4: the name fixes the order; comments only); `CLobbyClient::m_error`, `CVoiceNode::m_kind`, `FindBoxSide`'s `quadrant` (no better name proved or optional). `CNetRaceState` +0x16D8 is a finish state, not `isPursuer`: left.

**Row 0 points left:** looked at about 1,640 lines with "right" or "left" in src and include. Corrected: `Left()`, `m_left`, `QuatLeft`, `GetLeft`, `UpdateLeft`, `g_roadNoiseStepSide`, 14 locals (`leftOn` / `rightOn` in playercarphysics and the two sides in vehicleaudio were crossed; the lens flare's "up" is down) and about 20 comments. Right as they were: RenderWare's own `right`, aiavoidance's sides, `AILaneRight`, `kRightVector`, `FlareRight`.

**Findings of the reports:** bare `RAM_` and `CARBUTTON_` numbers named; PART_GONE3 / 4 are PART_FLYING / PART_GONE; TAGSTYLE_FINISHED is TAGSTYLE_PURSUER; about 40 remarks "in spite of the name" removed; the parameters of `CStreak::AddSegment` say what they are.

**Constants and initialised globals:** `build/wn7/order.csv` (209 rows with the .bss; `order_risk` says which depend on the name). To take them back: `applynames.py --batch 1 --csv build/wn7/order_back.csv --apply`, then `identrename.py build/wn7/order_back.map src include harness --apply`. The way back is a dry run only, never applied.

**Checks:** the whole tree: 4254 of 4254, EA 433 of 433, no ERROR or DRIFT; after it only names in cartags.cpp and crashtags.cpp changed, both built again. `datacheck.py --report`: 1,132 rows as before; 10 differ in the harness offset behind `g_hudMaxTexts`, one has the table's new name. `test_findtargets`, `test_gentables`, `test_numbernames` pass; `gentables.py --check` says DIFF for `shaderdata.inc`, a file I did not touch. The PC port was renamed with the rest (2 files) and not built.

**To watch in the full link**
- The start-up .bss order. Four calculated constants moved with their first new names in `hdrconsts.py`; with other true names they stand as in the game: `krReachRayOverLengthSq` (flowrecord.cpp), `krBrakeAboveSpeed`, `krDriftOverSpeed`, `krBehindSimplePhysicsSq` (aicarphysics.cpp).
- The 17 .bss globals: six `s_glow..Colour`, `g_aftertouchTexture`, the trail and flare globals.
- hud/crashcombo, hudsigns, timer, timewidget: the shifted offsets above.
- `CStreak::AddSegment`, `CEngineLayers::Update`, `CVehicleAudio::UpdateRoadNoise`: renamed locals and parameters.
