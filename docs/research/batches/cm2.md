# cm2: is the comment true? (render, world, track, fx, camera, race)

Comments only; `commentcheck.py`: 0 files with other code, 0 addresses gone. About 180 wrong or misleading comments corrected, about 40 descriptions added (counted by hand while working).

**Read, can be skipped:** every `.cpp` of the six folders under `src/`, except those the reports dr1 to dr5 cover (trafficmodels, vehiclefire, streaks, carmodel, roaddebug). Only skimmed: crashtags, crashpickups, the `.inc` tables. Headers: all of `include/race`, `fx`, `track`, `world` and `render`; of `include/camera` the comments only of cartables, emitterspec, enginedsp, trackdata, tracktables.

## Wrong names (evidence: what the code does)
- Views: `CGraphicsManager::RenderWater` begins a view; `CMeshRenderer::RenderWater(fov)` gets the water's height; `BeginReplayFrame` is both halves of split screen; `SetBlurPassStates`/`ResetBlurPassStates` are the water's; `SetWaterBlurPassStates` is the speed blur's; `CubeDrawEffectStrip`, `DrawEffectStripPass` draw the sky dome.
- `SetupModelBlur`, `ResetBlurDeviceState`: the states for drawing cars. `DrawLightChainA/B`, `m_near/farLightChainsOn`: mesh parts by material. `CGlowSprite::dir`: a colour. `SFxSparkDef::fadeHeight`: a distance.
- `SDebugWallBuffer`, `ClearDebugTriBuffer`, `AddDebugQuad`, `DrawDebugTriBuffer`: the wall that stops a player who drives back.
- eatrax.cpp: `krBarTime`, `krTextTime`, `krHoldTime`, `krBarDone` are each one step early (pause, bar, text, bar begins). shadow.cpp: `g_shadowFlag` is set while debug drawing runs.
- Traffic: `CLightLanes::stopParam`/`approachParam` crossed; `TrafficCarLaneOffset` is a change of speed; `BrakeForRacer` brings a crash about; `CSpawnTable::modulus` is the sum of weights; `CLinkEvent::param` a distance. World stream "light" blocks (`m_near[1]`, B) also hold geometry and collision; `CStreamPool::m_unread` is player 2's section.
- Cameras: `CanContinue` (is the own car drawn), `FlowOffTrack` (camera inside a vehicle), `g_camSlopeMin/Max/Blend` (field of view), `g_camLimit*`/`g_camStep*` (dead zones), `krShotAEyeDistance`, `krShotCDistance` (heights), `FlowShotSetup`'s `distance`/`height` crossed in crashcamera.cpp, `CFlowCamera::time` (number of keys), `CB3BehaviourEffect::m_from`/`m_to` (duration, strength), `CB3PlayerCameraStateReplay::PickNext` (new shot), `BeginStartView`, `MvpTakeView` (takedown views), `NotifyLeader` (end of a crash event). Files watchotherstate, replaycamerastate, returnstate: replay, intro, free camera.
- `SeriesAbort` restarts the race (state 7). `m_takedownResult` = hit a wall. `g_crashEventTracks`, `g_messageTextIds`, `g_goalTextIds`, `g_modeTextIdsOff2`: the 20 signature takedowns (texts 1687 on). `TEXT_UNIT_7C6` = "s".

## Likely mistakes of the original game
- 0x453F0: a scrape's width is multiplied by its texture strip's start, so one trail in four (variant 0) has no width.
- 0x44170: sparks fade by the world's z coordinate, not by the distance.
- 0x17B0A0: the test `> 50 && > 130` was probably "between", so "Head Spin" cannot appear; turn times count only positive turns.
- 0x17DD20: divides by zero when nobody has a share of a car (probably). 0x17CE70: a ramp of an unknown kind has undefined corners.
- 0x2D6C0: probably never ends if two local players tie in a series: each swap calls for the next.
- 0x164200: a chasing racer scores more the further behind he is. 0x1645A0: the inner loop reads stale rows. 0x15F0A0: the orbit camera's first picture ignores its angle. 0x15D7C0: damps towards an unset goal. 0x15F550: the angle is halved. 0x1629A0: the limit 10 of a share 0..1 is never reached. 0x167940: tests a flag that was just cleared (probably).
- 0x4150C: the third vertical tap uses tapX. 0x1AE629: the blur's skip test can never apply. 0x37C8D: the big pool's colour is divided again for each point.
- 0x19E6D0: a light without amber stays green for the red's time. 0x1A0B70: side lanes overwrite instead of adding. 0x1A5F90, 0x1A5E30: `<=` favours the first entry. 0x19B890: reads a car it has just cleared (probably).

## Unclear
krLensDim; `blurredList`'s meshes; `m_blur`; `CTrafficRoute` types 3 to 5; `CNodeLinks::m_pad0C`; why flow states 3 and 4 shift the sky's animation; `g_camMountPull` ("probably" in the text).
