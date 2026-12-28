# rd1: a first-day reader's view of 60 functions (2026-12-29)

**How picked.** All 4,257 `// FUNCTION:` entries of `src/` without eaonline and renderware (152,045 lines), `random.Random(20261229)`: one per folder (24), then draws without repeats to 60, weighted by lines (`build/agent_rd1/pick.py`, not in git). This favours long functions (73 lines on average, 36 over the whole tree). Counts below are text searches over the game code, so approximate; "sample" counts are my own judgement.

**Grades** (1 cannot follow, 5 like hand-written source): no 1, twelve 2, twenty-four 3, twenty-one 4, three 5; mean 3.3. The comment above the function often carried it: without that, most of the 3s would be 2s.

| File: function, grade, obstacle | | | |
|---|---|---|---|
| ai/aiavoidance GenerateTarget **2** 238 lines, `t1 d hi8 k m q4`, one block twice | ai/aiplanner RoadLinkReaches **3** goto, byte-offset cast | app/onlinestage Prepare **3** bare step numbers, comment wrong (below) | assets/vehiclelist IsOnCourse **4** numbers 6, 8, 4 |
| audio/audiogame UpdateStreamGroupMask **3** mask bits as numbers, `numA/numB` | audio/playerengine Stop **4** voice cast | audio/sfxplayer PlaySlam **4** `kind != 0` | audio/trackaudio PlaySmallBodyPartHit **4** `+0x660` in the comment |
| audio/vehicleaudio UpdateBoostSound **4** curve numbers, `range` is a frequency | camera/mountcamera Update **3** `a b r r1 r2 r3`, matrix rows used as settings | camera/orbitcamera Setup **4** loop that runs once, unused label | cg1/audioengine StopAll **3** private struct, states 4/5, no comment |
| cg1/soundbanklist Unload **3** reference count is `pad3a8`, matching diary | cg1/netpeers AcceptMessage **2** `tmp2 tmp3 seq_0`, name misleads | cg1/moviesprite DrawMovieSprite **4** odd indenting | core/vec4 operator= **4** body hidden in a macro |
| flow/postevent FlowStepA **3** name, text numbers | online/creategame UpdateScroll **4** sound written out | online/lobbypage BuildGameOptionsText **3** `strings[0xE9C / 4]`, mode numbers | online/terms Update **3** states 0, 7 to 13, block twice |
| render/textsprites FeTextDrawB **3** flag bits, `tail->zero` is the glow | screens/carselect Update **4** leave and sound blocks | screens/playvideo Show **4** sentinel 0xF90 | screens/posteventpage Init **3** many unrelated steps, `lo`/`hi` |
| screens/resulttally QueueSeriesRow **3** `Q/Kind/Arg(this)`, 0x11, 0xB | widgets/crashtallysprites Update **3** `m_v[1][i]`, macros, constant names | widgets/passcode Init **5** | widgets/postevent SetupResultRow **3** text and column numbers |
| widgets/recordlist UpdateFrame **2** `f v w r d`, deep nesting, float passed as int | widgets/scrollvselect UpdateFrame **3** phases as numbers, `ctx[3]` | fx/crashcount BreakerScale **3** `a`, `b`, mode -2, no comment | game/gameobj Prepare **4** `numA/numB` |
| gamemodes/onlinerace Update **5** (its states have names) | gamemodes/onlineturncrash GetResultsPageString **3** text = offset / 4, `m_pad74` | gamemodes/onlineturncrash AllowRestartButton **4** states 12, 13 | hud/crashcombo LayoutSlantedText **4** `c`, `n` |
| hud/escapedistance Refresh **5** | hud/stylisedtext2d PromptDrawB **2** 157 lines, `offA offB far2 c g k` | input/menuinput MenuBack **4** `rep[6]` = `kMenuBack` | net/netsession TakeNewHost **4** `grid` is a list of ids |
| online/uploadresults Update **3** leave block twice, goto | physics/corona DoVehicleFire **4** `f` is the model | physics/partdamage BlendPartSkin **2** `ab.a`, part types 2, 3, 6 | physics/partdamage UpdateWearLevel **2** `f1..f5 n1..n5`, box letters |
| physics/partdamage ImpactVehicleDeform **2** parameters `c one two one2 block` | profile/profile EvaluateChallengeUnlocking **2** 200 lines, same rules twice, flag numbers | profile/profile IsGoalDone **2** 15 bare numbers to 15 counters | profile/profiles OnMessage **2** `case 1:` inside an `if` of `case 3:` |
| profile/records ResetTrackRecords **4** one loop four times | race/crashcamera UpdateCrash **3** shot states 5, 6 | render/carmodel DrawModelAtLod **2** 190 lines, macros `blk` `pl`, wrong parameter types | render/hudboostbar Animate **3** `flags[2]`, `_pad14[]` in use |
| render/lensflare FlushFlareC **2** render states as numbers, names A/B/C | score/score SetFinished **4** `reason == 2` beside `FINISH_FINISHED` | score/score DetectAndScoreNearMiss **3** gotos, inlined helpers, `Mvp` names | track/roaddebug DrawRoadDebug **3** 170 lines, one block twice |
| traffic/carbody ResetPartRecord **3** `a b at t t2` | traffic/carbody ConstructVehiclePhysics **4** borders and volatiles | vehicle/cartags DrawRacePositions **4** sort by hand | world/trafficcars CalcFormationSpeedChange **3** `m m2 lim2 d2`, `krRoadEdgeC` |

**Ten checked against callers, declarations or disassembly.** Five agree with my reading: BreakerScale, DetectAndScoreNearMiss (5 s, 30 mph), chase camera Setup (callers pass 0, 1, 2), IsOnCourse, MenuBack. In the other five the text misleads or leaves out what matters:
- `CB3OnlineStage::Prepare`: the comment says "1..6, anything else finishes", but `case 24` (0x18, set at line 249) starts again at 1. `ImpactVehicleDeform`: callers pass the type of the car **being dented** as `two`; it lands in `hitterType`, which is probably misnamed.
- `AcceptMessage` sends back a receipt (type copied, `reliable = 2`); only the header says so. `IsGoalDone`: `CRaceStats::Record` (profile.cpp:258) shows what most counters are (5 wall, 6 aftertouch, 7 psyche-out, 13 spree of five, 14 revenge), but they have no names.
- `UpdateBoostSound` puts a sample rate into `CSound3DParams::range` (+0x24); `CgsSoundParams` has `m_frequency` in Hz at that offset. Probably the same field.

## Obstacles, worst first

| Obstacle (sample) | Whole tree | Examples | Changes the code? |
|---|---|---|---|
| 1. Bare numbers for states, phases, modes, flags, texts, sounds (28) | `case <number>` 4,012 against 612 with a name; `m_state` 538 in 72 files; `g_feFade.m_phase` 371 in 104 files although `EPhase` exists (3 files use names); texts 876 in 103 files (483 different; 237 written `0x../4`), 18 with a name; `g_sfx.Play(.. 0x..ui64)` 203 in 41 files | `m_phase != 5`; `strings[0xE9C / 4]` | No for enum constants of the same value. Enum-*typed* members might |
| 2. Short, numbered or reused locals and parameters (18) | 350 functions with 5 or more (143 with 8 or more) in 130 files; about 500 with a nameless parameter | UpdateWearLevel; `one, two, one2` | Names never (but not next to `__asm`: a local called `cl`); splitting a reused variable may |
| 3. Over 90 lines without named steps (13) | 257 functions over 100 lines | EvaluateChallengeUnlocking, BlendPartSkin | Splitting: yes. A one-line heading per step: no |
| 4. Names that say the wrong thing or nothing (12) | `krXxxValue20`, `krPartJitterF90` 157 uses in 30 files; `Mvp*` 139 in 11 files; 73 functions ending in A to F | `krRoadEdgeC` = 12% of a speed; `krNextRowTimeB` = when a text turns dull | Usually not, but names of globals and derived constants set the data order: full link |
| 5. "Must stay" notes in the way (12) | 2,849 lines; in 1,326 functions of 390 files | "must be the same variable again" in GenerateTarget | No. Needed, but could stand below the comment about the game |
| 6. Casts to a second view of a type (10) | 4,663 pointer casts in 408 files; 734 `*(T *)&member`; `pad` members in use 110 times in 42 files | `b->pad3a8 = refs - 1`; DrawModelAtLod's `CMatrix *placement` is an SCarDefinition | Naming a pad: no. Parameter types: may, and need the callers |
| 7. The same block written out (9) | leave-the-screen block 201 times in 72 files (`FeStartScreenForward/Back`: 14 uses); sound if/else 96 in 34 files | uploadresults, carselect | Inline helper: often the same, sometimes not. One at a time |
| 8. goto and fall-through (7) | 124 functions in 85 files; 9 labels nobody jumps to | profiles OnMessage, RoadLinkReaches | Yes, nearly always. Unused labels: no |
| 9. Top of the file | median 47 lines before the first function, over 100 in 65 of 574 files; about 1,240 prototypes in 229 `.cpp` files, 114 names in two or more | partdamage; `ImpactVehicleDeform` declared in 3 files | Moving declarations should not; includes and constants do |

## What I would do

1. **Name the numbers that already have a meaning:** `EPhase`, `kMenu*`, `MEDAL_`/`FINISH_`/`RACERKIND_`, game modes, a `TEXT_` list made from the text bank (tools/gametext.py) and a list of sound ids. About 150 files; no code change expected. Then `m_state` per class (72 files), beginning with the state lists that stand in comments.
2. **Rename locals and parameters, and head the steps,** in the 143 worst functions first (at most 130 files): partdamage.cpp, aiavoidance.cpp, profile.cpp. No byte risk apart from `__asm` and macro arguments.
3. **Correct names that mislead:** `numA/numB` (11 files), `krXxxValue*` (30), `Mvp*` (11), `pad` members in use (42), `hitterType`, `range`, `AcceptMessage`. About 90 files, full link afterwards. Gotos and splitting last: poor return, high risk.

## The documents

- README: Quick start tells people to build; only "Status", 60 lines later, says that it may not compile from the newest source. Its quality table (79% clean) reads better than the code: none of the five checks sees obstacles 1, 2, 3, 5, 7 or 8. Add one for `case <number>` and `strings[<number>]`.
- CONTRIBUTING does not list the enums and helpers that exist (`EPhase`, `kMenu*`, `PlayBack`, `FeStartScreenForward`), how to look up a sound id, or what `numA/numB` and the prefixes `Cgs`, `Fe` and `Mvp` mean. "Before you commit" leaves out the totals to expect and that a file that fails to compile just disappears from them (only CLAUDE.md says so).
- "The types, in the same folders" is only roughly true: `src/frontend/widgets/x.cpp` has `include/frontend/x.h`, `src/profile` uses `include/game/savegame.h`, and `netsession_min.h` holds the full class.
- docs/README: "Read first" lists six documents; mark two as enough. PROGRESS.md (2,929 lines) is for searching, not reading. DECOMP_WORKFLOW sends the reader to two long research notes "first".
