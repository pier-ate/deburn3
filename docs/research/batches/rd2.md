# rd2: a second first-day reader, the same 60 functions after the naming round (2026-12-29)
My grades were written down before I opened `rd1.md`. Mean: **rd1 3.25, rd2 3.60** (no 1, two 2, twenty-three 3, thirty-two 4, three 5). "Why" compares the text with `git show 1e592264c:src/<file>`: **T** the text got better, **t** a little better, the rest is the reader, **R** same text or nearly, the reader is another.

| File: function | old | new | why | main obstacle left | File: function | old | new | why | main obstacle left |
|---|---|---|---|---|---|---|---|---|---|
| aiavoidance GenerateTarget | 2 | 4 | T | 250 lines, search written twice, `m_48c` | crashcount BreakerScale | 3 | 4 | R | `a`, `b`, mode numbers |
| aiplanner RoadLinkReaches | 3 | 3 | | goto, byte offset, "side 0/1" | gameobj Prepare | 4 | 4 | | `numA`/`numB`, offsets 2 and 7 |
| onlinestage Prepare | 3 | 3 | | empty steps 2 to 23, `m_1c8`, `(EBuddyState)5` | onlinerace Update | 5 | 5 | | |
| vehiclelist IsOnCourse | 4 | 4 | | `start - first + course` | onlineturncrash GetResultsPageString | 3 | 4 | T | text buffer is `m_pad74` |
| audiogame UpdateStreamGroupMask | 3 | 4 | T | casts, `m_streamObj2` | onlineturncrash AllowRestartButton | 4 | 4 | | which "online" flag is which |
| playerengine Stop | 4 | 4 | | `flags &= 1` | crashcombo LayoutSlantedText | 4 | 4 | | `c[0..4]` without a picture |
| sfxplayer PlaySlam | 4 | 4 | | priority numbers | escapedistance Refresh | 5 | 4 | R | name hides that it finds the leader; 0x61 |
| trackaudio PlaySmallBodyPartHit | 4 | 4 | | "the same", "+0x660", "twin of" | stylisedtext2d PromptDrawB | 2 | 3 | t | `offA offB far2 o1..o5`, 160 lines |
| vehicleaudio UpdateBoostSound | 4 | 3 | R | two volume curves unexplained; `range` | menuinput MenuBack | 4 | 4 | | `rep[6]` though `kMenuBack` exists |
| mountcamera Update | 3 | 4 | T | mount rows used as settings | netsession TakeNewHost | 4 | 4 | | `grid`, `first` are player ids; no comment |
| orbitcamera Setup | 4 | 3 | R | loop that runs once, dead label, `inner` | uploadresults Update | 3 | 4 | T | leave block twice, goto |
| audioengine CVoicePool::StopAll | 3 | 3 | t | private struct, no comment | corona DoVehicleFire | 4 | 4 | | `kBurntOut` is a height |
| soundbanklist Unload | 3 | 3 | | matching diary, count is `pad3a8` | partdamage BlendPartSkin | 2 | 3 | T | wrong name, copies for the bytes, 145 lines |
| netpeers AcceptMessage | 2 | 2 | | `tmp2 tmp3 seq_0`, bits 1 and 3, no comment | partdamage UpdateWearLevel | 2 | 3 | T | box letters, false note on min/max |
| moviesprite DrawMovieSprite | 4 | 3 | R | wrong indenting, `mn`, equal arms | partdamage ImpactVehicleDeform | 2 | 3 | T | `block`, `hitKind == 2`, bare factors |
| vec4 operator= | 4 | 5 | R | | profile EvaluateChallengeUnlocking | 2 | 4 | T | same 90 lines twice, `result`, `played` |
| postevent FlowStepA | 3 | 4 | T | the function's name | profile IsGoalDone | 2 | 5 | T | |
| creategame UpdateScroll | 4 | 4 | | name; sound written out | profiles OnMessage (five) | 2 | 3 | T | `case` inside an `if`, SSaveBlock casts |
| lobbypage BuildGameOptionsText | 3 | 4 | T | `(p, 0x100, ..)`, `vclass + 2` | records ResetTrackRecords | 4 | 4 | | one loop four times |
| terms Update | 3 | 4 | T | error block twice | crashcamera UpdateCrash | 3 | 3 | t | `PLAYERFLOW_FLAG_400`, `0x80`, goto |
| textsprites FeTextDrawB | 3 | 3 | t | corner shuffling, `c0 c1` | carmodel DrawModelAtLod | 2 | 3 | t | `blk` `pl` macros, wrong parameter types |
| carselect Update | 4 | 4 | | leave and sound blocks | hudboostbar Animate | 3 | 3 | t | `flags[2]`, `_pad14[]`, 150 lines |
| playvideo Show | 4 | 4 | | | lensflare FlushFlareC | 2 | 2 | | about 30 render states as numbers |
| posteventpage Init | 3 | 3 | t | `m_0B`, `m_68`, layer modes 8 and 16 | score SetFinished | 4 | 4 | | `reason == 3` has no name |
| resulttally QueueSeriesRow | 3 | 4 | T | `Q/Kind/Arg(this)`; name | score DetectAndScoreNearMiss | 3 | 4 | R | gotos, `Mvp` names |
| crashtallysprites Update | 3 | 3 | t | `m_v[1][i]`, constant names | roaddebug DrawRoadDebug | 3 | 3 | | the same 60 lines twice |
| passcode Init | 5 | 4 | R | `m_0B`; no comment on it | carbody ResetPartRecord | 3 | 3 | | `a b at t t2`; returns 0 |
| postevent SetupResultRow | 3 | 4 | T | column numbers | carbody ConstructVehiclePhysics | 4 | 3 | R | borders, volatiles, radius 29 unexplained |
| recordlist UpdateFrame | 2 | 3 | T | borrowed constant names, float passed as int | cartags DrawRacePositions | 4 | 4 | | sort by hand |
| scrollvselect UpdateFrame | 3 | 4 | T | `drawData[3]` | trafficcars CalcFormationSpeedChange | 3 | 3 | | `m m2 lim2 d2 n2`, seven levels deep |

31 grades are equal. Of the 29 others 18 are T (+22 points), 2 are t (+2), 9 are R (+3 and -6). The reader alone moves the mean by -0.05, so the text gained about 0.4. Nearly all of it is in functions that had a 2.

**What the round really changed** (text search over the game code, old and new): `case <number>` 3,668 to 390; `strings[<number>]` 878 to 0; `m_state = <number>;` and the like 682 to 66. Unchanged: casts to another view 1,783 / 1,787, "must stay" lines 2,834 / 2,836, `goto` 263 / 263, render states as numbers 216 / 216, `Mvp` 132 / 132, the leave-the-screen block 221 / 216. The round touched numbers and locals, not structure, types or global names.

**Twelve checked against the code**; eight are true: the challenge flags; `GOALTYPE_`/`TDCOUNT_` against `CRaceStats::Record`; `BOOSTCUE_`; `CHASE_` with 90 and 35 degrees; "the inside of the corner" in GenerateTarget; the field of view and pull in mountcamera; `LOADSTEP_RELEASED` in onlinestage; the wait and rise in UpdateCrash. Four others are false, and I met more on the way:
- **GetBox:** partdamage.cpp:617, 2051 and 2655 say that `.min` holds the greater coordinates. The code ends with `min = lo; max = hi`, so the header (physicsdebug.h:32) is right and the three comments are wrong. By them the front shares would always be 0 in UpdateWearLevel; it is the rear ones, as the next comment there says. The error is older than this round.
- **`hitterType`:** gets `slotType`, the type of the car that is dented (entitytable.cpp:2592, 2614). rd1 said so; still there. I found no reader of the field.
- **`CSound3DParams::range`** gets a rate in Hz; `CSoundParams` has `m_frequency` at the same +0x24. Also from rd1, still there. **`QueueSeriesRow`** queues the row with a medal.
- Not in the twelve: `BlendPartSkin` "touches no skin" (its own comment); `kBurntOut` is 1.8 m; `krRoadEdgeC` is 12% of a speed or a gap; `m_lastRight` is `Cross(up, dir)`, which aiavoidance.cpp calls `SweepLeftVec`: one of the two is wrong. CalcFormationSpeedChange's comment leaves out that with cars on both sides the second result replaces the first and is then halved.

## Obstacles left, worst first (functions of the 60, my judgement)

| Obstacle | How many | Hurts | Changes the code? |
|---|---|---|---|
| 1. Names that are false or say nothing: functions, constants (`krRoadEdgeC`), fields, `pad` in use, `m_0B`, `grid` | 24 | much: a false name costs more than none | Members, locals, functions: hardly. Globals and constants can move data: full link |
| 2. The same block twice, or over 100 lines | 14 | much | A helper or a split: often. A comment "as above, but for ..": no |
| 3. Casts and views (`Kind(this)`, `blk`, `CPartDyn`/`CPartFx`/`CPhysicsDebug` for one object) | 14 | much in partdamage, profiles, carmodel | Member types: seldom, but check. Parameter types change the mangled name and the callers: sometimes |
| 4. Notes for the matcher between the lines | 20 | a little each, much in partdamage and stylisedtext2d | No |
| 5. Numbers left: render states, flag bits, priorities, layer modes, columns, tuning factors | 16 | much in lensflare, else little | No, as enumerators |
| 6. Short locals (`m2 lim2 d2`, `tmp3`, `offA`) | 10 | middling | No, except beside `__asm` |
| 7. goto and `case` inside an `if` | 6 | middling | Nearly always: leave them, add a line that says why |

**First:** correct the false names and comments above, then look for more of the kind: `kr` constants ending in a letter or used in another sense, `pad` members in use, `Mvp`. Members and comments are safe; do the constants in one batch with a full link. **Second:** names for render states (`RS_ZENABLE` ..), texture stage states, pad buttons (`rep[kMenuBack]`) and message flag bits, and words for the short locals in the functions that still have a 2 or 3. No code change expected. **Third:** one type for the damage solver and for the save block in place of the views, file by file, each checked; likely to change code in some functions, so go back where it does. Splitting long functions and removing gotos is not worth the risk.
