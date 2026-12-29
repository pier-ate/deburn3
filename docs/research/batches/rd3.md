# rd3: a third first-day reader, 60 other functions (2026-12-29)
Seed 20261230, one function per folder, then weighted by lines. Grades and the count of false claims were written down before rd1 and rd2 were opened. **Mean 3.67** (rd1 3.25, rd2 3.60 on another sample): no 1, two 2, twenty-four 3, twenty-six 4, eight 5. The gain on rd2 is within the noise of reader and sample. Three functions were in rd1/rd2's sample too: carselect Update (4, 4, 4), EvaluateChallengeUnlocking (2, 4, 4), DrawRoadDebug (3, 3, 3).

| File: function | | obstacle | File: function | | obstacle |
|---|---|---|---|---|---|
| aiplanner CalculateSplineVectors | 4 | copies of member addresses; second half twice | trafficaudio CAmbientSlot::UpdateSlot | 3 | horn logic 5 deep, bare thresholds, `SND_MOD` lines |
| feloadtask LoadMovie | 4 | two equal branches, casts | accountdetails EaDobShow | 3 | rows 0..8 as numbers, `SetItem` block 7 times |
| skin Skin | 4 | rows written out | playerlist UpdateKeyboard | 4 | Black and White handled differently, no why |
| trafficaudio CrashedTraffic::Init | 4 | one bank under two names, odd result | sfxplayer StartSpeakerTest | 5 | |
| cameratuning AcquireSlot | 4 | class is called `CReplaySlot` | eventdata Shutdown | 3 | `g_trackDataTables[0..9]`; load step in `m_mode` |
| audiostream Play | 4 | falls through 8 states, 0x2800, 0x7ff | paddriving StartButton | 5 | |
| vec4 Max | 5 | (macro, explained at the top) | cgsid CgsIDToString | 5 | |
| carselect Update | 4 | leave and sound blocks | pointsbreakdown PrepareEventPointsPage | 4 | `HEADING_ICON_3` |
| crashrecorder CalculateCrashDescription | 4 | `char *fx` parameter | crashprops StartRaceCarCrashing | **2** | 230 lines, `Mvp` views, kinds 1..12, `f2C i30 S2` |
| gameobj CB3Game::Update | 3 | `p + 0x7040`, `RaceField(0x2E1CC)`, case inside an else | twoplayernames Update | 4 | length |
| memorytable GetBlockSize | 5 | | awards FlowStepB | 4 | name; last argument 6 or 8 |
| stylisedtext2d StrikeSpriteDraw | 3 | shadow vectors, wrong constant names | aibehaviour AimAtTarget | 3 | sign taken by bit masks, not explained |
| padassignment Poll | 4 | two pad types, `p a d dp` | afterrace AddRaceTimes | 3 | row is `int[]` with pointers cast in |
| networkplayer SendSnapshotStep | 5 | | table FitToText | 3 | `k * 38`, `k * 19`, `inv ix kx` |
| submitranking SubmitRanking | 4 | 0x428 thirty times | raceslots OnTakedown | 4 | `Add` written out |
| vehicletuning SetDefaults | 4 | three nameless fields | networkcarphysics SetInput | 4 | casts of `this`, no comment |
| profile EvaluateChallengeUnlocking | 4 | 90 lines twice | creategame UpdateMenu | 4 | leave and sound blocks, `m_word1c` |
| rollingstartcamerastate OnMessage | 3 | blend start written out 3 times | entitymgr RenderGroup | 4 | batch cast to a vertex buffer |
| zoomblur DrawScreenBlur2 | **2** | `p[4..8]`, shader not described, `gm+0x8A8` | carviewcamerastop Destruct | 4 | the comment is wrong |
| score CB3Score::Prepare | 3 | 150 lines, `m3D4 m4FC m5E7`, `sp[0..3]` | lobbyclient NotifyPlayersChanged | 5 | |
| roaddebug DrawRoadDebug | 3 | 60 lines twice | lapboard AddRow | 3 | 4 near-equal loops, equal arms, int parameter |
| trafficwreck CGearbox::Step | 3 | `w up dn r`, bare factors, macro `rng` | trafficcars FindLink | 3 | `l w p idx`; the case at the lane's end is not explained |
| vehiclemodel CopyWorldStreamIndex | 3 | name says neither prop nor table; double releases | primarymessage Init | 3 | `Init(2, player, 3, 0, ..)`, widget as int, no comment |
| roadnode NextTable | 4 | name | crashrecorder FxTrackAir | 4 | `char *fx` |
| playerlist BuildMenu | 4 | one item by three helpers | vehiclemodel CB3RaceCar::Prepare | 3 | 193 lines, car ids as two hex halves, `m8DC..m8EE` |
| score ScoreUpdate | 3 | 254 lines, pointer walk for the bytes | joingame LayoutTable | 3 | `i * 5 + j`, row gaps named after columns |
| trafficaudio AmbientSlotUpdate | 3 | nameless types, float passed as int | score FillCrashScore | 3 | gotos, comment on the swap wrong |
| collection Update | 4 | leaves "back" by the forward phase, no word on it | carousel LayoutVisibleEntries | 3 | `lock[-4]`, `it->tex[0x69]`, `g_feFade[0x11]` |
| playercarphysics GetDrivingControls | 3 | 250 lines, tuning factors | onscreenkeyboard FeKeyCellDraw | 3 | four casts to other types |
| gamefilter Prepare | 4 | list written out | savegame StartPreSaveCheck | 5 | |
## False claims: 5 of 60 (8%); 2 of 30 names, 3 of 30 comments
rd2 found 4 of 12 false. I drew the functions by lot (the even numbers) but chose the two claims in each myself, before checking them. With 60, the true share may lie anywhere between about 3% and 18%. Where a function has no comment of its own (CgsIDToString, CB3HUDPrimaryMessage::Init), I took one from its header.
1. `krStrikeSlideGrowthPixels` (stylisedtext2d.cpp:52): no pixels and no growth. It is the factor of `fade` in `slide`, which is then multiplied by `spr->size.y` (217-219). Its partner `krStrikeSlideStart` is the factor of `fade * fade`, not a start.
2. and 3. `m_replaySlot` (cameratuning.h:47, mountcamera.h:29), with `CReplaySlot`, `CReplayCam`, `CFlowReplayShot`: nothing of a replay. The slot holds a car's Bumper, Look Back and Follow offsets from `Camera/<car>.cfg` (InitSlot); only the race cameras take one (playerflow.cpp:255, 280, 283). AcquireSlot's own comment says "camera tuning slot". The comment at carviewcamerastop.cpp:63 (and mountcamera.cpp:230) has the same error.
4. awards.cpp:511, FlowStepB is "as FlowStepA, without the race series, the signature takedowns and the takedown targets": it also lacks the cars for an opened race, the takedown breakdown and the cars for takedowns (menuflow.h:249-276). Incomplete rather than wrong.
5. score.cpp:1592, FillCrashScore fills the other racer's score "then swaps the two": never both. The other's is filled only if `IsCooperative()`; SwapStolenScores returns at once unless `IsCrashBattle()` (score.cpp:1507), and no mode is both. In a crash battle only the racer's own part is filled, and the swap needs a stealer. Not in the 60, met on the way: joingame.cpp:1076, 1080 use `krFirstColumnLeft` and `krColumnGap` as gaps between **rows**. `CB3GameData::m_mode` holds a LOADSTEP_ value.
## Obstacles (functions of the 60, my judgement)
| Obstacle | How many | Hurts | Changes the code? |
|---|---|---|---|
| 1. Casts to a second view, `int`/`char *` parameters, raw offsets | 22 | much (crashprops, gameobj, zoomblur, carousel) | view to real class with the same layout: seldom; parameter types: sometimes, with callers and mangled names |
| 2. Numbers without a word: tuning factors, indices, layout sums | 18 | middling | no, as enumerators or comments; a new constant object: yes |
| 3. A block written out again (leave-the-screen, SetItem, blend start) | 16 | little each | a helper: often; a line "as above, but .." no |
| 4. Over 130 lines, many jobs | 10 | much | splitting: yes; headings: no |
| 5. Notes and odd forms for the matcher | 33 | little, except ScoreUpdate's walk and AimAtTarget's bits | notes: no; forms: yes |
| 6. Terse locals (`w l k b t dn`); nameless members (`m8DC`, `f2C`, `m_x1b8`) | 8; 6 | middling | no, but most of the members have no known meaning |
| 7. Names that mislead | 5 | much where they occur | members no; globals and constants: full link |

**Against rd1 and rd2:** the same list in another order. Bare states and texts (rd1's first) are gone; false names (rd2's first, 24 of 60) are now last. Casts have moved to the front because no round has touched them. Length, repeated blocks and matcher notes are where they were.
## What I would do
1. The five false claims, the `CReplay*` family and joingame's two constants, then a full link for the constants.
2. Types instead of views in the worst files only: crashprops.cpp (`IMvpCrashCar`, `IMvpCrashFlow`, `SMvpCrashRec`: name its `kind` 1..12 too), gameobj.cpp (`RaceField`, `p + 0x7040`), carousel.cpp, and a struct for the block that DrawScreenBlur2 gets. Each function checked, back where it differs.
3. One explaining line at each trick or factor in CGearbox::Step, FindLink, FitToText, AimAtTarget, UpdateSlot. Comments only.
4. Leave alone: splitting long functions, gotos, helpers for the leave-the-screen block, the repeated halves, nameless members without a reader, the "must stay" notes.
5. **Is another round worth it?** Not of this kind. A further sweep of all names and comments would no longer pay: what is left are single errors, spread out, best corrected when met. Nor would another graded sample: the mean will stay near 3.7 while casts, length and matcher forms remain. Only item 2 can move it, in perhaps ten files.
