# rvt: second reading of rv12, the rename wishes for world and render, first review of the rest

## Part 1: the 26 files of rv12 (`build/coord/second_rvt.json`)

| Verdict | Files |
|---|---|
| HOLDS (22) | all but the four below |
| FIXED (4) | render/`trailend.cpp`, `boostparticles.h`; world/`vehiclefire.cpp`, `trafficaxle.h` |

- `trailend.cpp:1`: LengthSq 0x38BC0 and TransformPointsSSE 0x38C00 serve the collisions and the sound player (callers 0x10A110, 0x12134E, 0x1CD999, 0x10AF09), not "vehicle and world code". `:10`: 0x38200 sets states, DrawLightTrails 0x367C0 draws.
- `boostparticles.h:1`: the sparks are drawn before the flame (hudboostbar.cpp, DrawBoostFlames) and fly off its end.
- `vehiclefire.cpp:217`: `v` has y = 0 (FxUpdatePoints). `trafficaxle.h:3, :27`: a trailer uses only its rear axle; all lanes share one table of points.
- Same false claim elsewhere, not mine to edit: `hud/hudwidget.h`, CHudSprite::u "texture scale/offset used by the bar": it is the width of the bar's left end.

Possible mistakes of rv12 (disassembly):

| Address | Verdict | Proof; can it happen? |
|---|---|---|
| 0x4150C speed blur | CONFIRMED | 0x414A4 on: 9 * tapX goes to [esp+0x20] (third step across) and also to [esp+0x3C] (third step down), read at 0x41716.. and 0x41951..; it should be 3 * [esp+0x34], which has the factor height/width. In every race view with one player on the screen (0x1AE6B9), while no zoom blur runs and he is not crashing. The step is width/height times too long (4/3 at 4:3); how it looks was not tried |
| second pass, mask at row 0.5 | WRONG | Nothing to do with two views (they have no speed blur). Two quads are the normal case: `oneQuad` is set only on ground with flag 0x200 or 0x2000 (boostfx.cpp:177) and in the menus. That the upper half then has one row of the mask is true and may be intended; nothing in the code tells |
| 0x40B90 | CONFIRMED | `mov ecx, 0x2000; rep stosd` = 0x8000 of 0x10000 bytes. Always; the colour is not cleared later either (0x3FA20, 0x3FEE0), but the scene and the sky are drawn over it, so probably never seen |
| 0x1AE4E5 | CONFIRMED | the counter in eax and the value in edx are overwritten behind it (from 0x1AE510 on) unread. Online, each frame; no effect |
| 0x1AE629 | CONFIRMED | needs [0x4D5370] == 0x4D4798 and == 0x4D4290. No effect |
| 0x37C8D | CONFIRMED | the quotient is stored to [esp+0x20] and not read again. No effect |

## Rename wishes for world and render, judged

| Address | Old | New | Reason | Verdict |
|---|---|---|---|---|
| 0x1AE2A0 | CB3World::BeginFrame | RenderOnePlayer | draws the whole frame | AGREE |
| kind 4, gm +0x418/+0x41C, 0x3875BC, 0x3EA700 | TRACKMATERIAL_ADDITIVE, m_trackAdditive*, g_vsDeclTrackAdditive, g_psTrackAdditiveDef (and g_vsTrackAdditiveCode) | ..LINES, ..Line.. | nothing is added | AGREE |
| 0x7592A0 | g_glowViewBlock, SGlowViewBlock | g_rwCurrentCamera, RwCamera | nearPlane is at +0x80 of RwCamera | AGREE |
| gm +0x460/+0x464 | m_blurVS/PS (and g_vsBlurCode, g_psBlurDef) | m_mirroredSkyVS/PS | read only by the water's first pass | AGREE |
| gm +0x62 | m_feViewPasses | not m_speedBlurOn: **m_screenBlurOn** | entitymgr.cpp:1400 also asks it for the zoom blur | better name |
| 0x42AD0, 0x41480, 0x41EC0 | FeViewDrawPasses, FeViewPassA/B | DrawSpeedBlur, SpeedBlurPassA/B | | AGREE |
| 0x41270 | SetPlainTexturedPassStates | not EndSpeedBlurStates: **EndScreenBlurStates** | zoomblur.cpp:218 calls it too; pair of SetScreenBlurStates | better name |
| 0x33130, 0x33F20, 0x33740, 0x32DC0 | FlushFlareA/B/C, SetupFlareA | TestSunSeen, DrawSunForReflections, DrawSunFlare, SetupSunFlare | also CEnvironment::SpawnFlareA/B, which call them | AGREE |
| trails.h | CStreak, CStreakSegment, CStreakList, CStreakDef | CParticleType, CParticle, CParticleRing, CParticleDef | | AGREE |
| trails.h | CTrail, CTrailPoint, CTrailGroup | not CSparkType, CSpark: **CTrailSparkType, CTrailSpark, CTrailSparkGroup** | CSpark is taken (sparkpool.h) | better name |
| vehiclefire.cpp, hudbar.h | SFxFireSlot, CHudElement | SSparkParticle (with `dead` at +0x24), CHudSprite | second definitions | AGREE, merge |
| 0x739B64, CWorldStream +0x19 | m_open, m_busy | m_moved | set when a block of the ring is replaced or the start load is not done, cleared by the start load | AGREE |
| CWorldStream +0x4C | m_lightSection | m_lightSlot | index into m_blocksB | AGREE |
| CEventMarkers +0x558 | m_crashEvent | m_eventId | any event | AGREE |
| CEventMarkers +0x57C | m_kind | not m_rivalClass: **m_rivalSet** | chooses the set of rivals; the class it comes from is the player's, in another order (0x18BED0) | better name |
| texanim.h | TEXANIM_TIMED; CTexAnim, CTexAnimSet | TEXANIM_SCROLLS; CStaticInstance, CStaticWorld | entitymgr.cpp:841 reads the same bit | AGREE, merge |
| roadnet.h | CJunction | CTrafficPath | same 0x4C bytes | AGREE, merge |
| 0x43DF0, 0x43EF0, 0x43920 | DrawDebugTriStrip, DrawDebugLines, BeginDebugDraw | DrawTriStrip, DrawLines, BeginSimpleDraw | pickups, ramps, markers | AGREE |
| 0x45BC10, 0x45D11C, 0x45D118 | g_sunTexA, B, C (and CEnvironment's) | not g_skyTexA..C: **g_skyBackdropTex, g_skyViewTex, g_skyCubeTex** | skydome.cpp:221-244: backdrop; view and mirror; cube map | better name |
| radialblur.cpp | g_blurSlot*, g_blurStageTex | g_blurSlot*: not g_carMesh* but **g_stageState***; g_blurStageTex: g_carMeshTex | batch2d.cpp uses the queue for the HUD | better name |
| entitytypes.h, entitylayout.h | SEntTypeEBody, CEntTypeE | CVehicleBank | the same block, two definitions | AGREE, merge |
| 0x1A9C40 | SVehicleFlags::EmptyConstructor | a function of its own | nothing of the flags | AGREE |
| files | laneend; sparks; radialblur; radialblur2d | **laneexit**; scrapes; carmeshdraw; feendview | laneend chooses the way off a lane; the others by contents | AGREE but for laneend |

## Part 2: first review (`build/coord/reviews_rvt.json`)

**Recorded (3):** world/`trafficdraw.cpp`, render/`hudboostbar.cpp`, `boostwidget.h`. **Read whole, comments corrected, not recorded, they wait for names (4):**

| File | Needs |
|---|---|
| world/`trafficmodels.cpp`, `trafficnet.h` | files -> `trafficsystem.cpp/.h`; AdvanceRouteCursor 0x1A3A10 -> TakeFreeRoute, m_routeCursor -> m_freeRoutes; g_trackVariantLanes 0x39EE90 -> g_trackTrailerLoads; CLoadSection, CTrafficSection -> CTrafficSettings, CTrafficStretch |
| world/`trafficcars.cpp` | CTrafficRoute and CTrafficCar are one record; Unlink 0x1A06F0 -> LeaveLightQueues, Clear 0x1A0600 -> LeaveLane, Attach 0x1A09F0 -> PassRoadNode |
| world/`roadnode.cpp` | StepLink 0x1A5910 -> StartDueCars, StepLinks 0x1A5FE0 -> FillLinks, RunLink 0x1A6070 -> FillLink, FlushLink 0x1A6A30 -> StartWholeSchedule, AdvanceLink 0x1A5C70 -> StartScheduled, PickSlot 0x1A6590 -> PickKind, GetTypeInfo 0x1A5F40 -> SpecialVehicleId |

Smaller wish: DrawBoostSprite 0x49E40 -> DrawBoostHalo. Corrected: the flame "while boosting"; `trafficcars.cpp` Advance shifts only lanePos, Place turns modes above 2 into "stopping"; `trafficnet.h` lane cells hold the car there *or the next ahead*; `trafficmodels.cpp` where emptying a lane ends; `roadnode.cpp` a stale line about 0x4D2408.
Only comments were changed: `commentcheck.py` shows no code row from me (those of hudbar, flareghost, trafficaxle and vehiclefire are rv12's). Nothing was rebuilt.

## New possible mistakes of the original

- 0x1A62FD (RunLink): a new car is moved at random by 30 % of its whole path parameter, not of the space between cars, so far along a path many end at the edges of the span. CONFIRMED in the code; whenever a stretch is filled. How it looks was not tried.
- 0x1A0404 (Place) with 0x19F4C6 and 0x19F538 (SettleOnLane): a car in mode 3 to 7 that is put into its lane's list again becomes mode 2, stopping, without a light that would release it. Needs two cars in the wrong order on a lane: UNCLEAR how often.
- 0x1A41F0 (QueueRemoved, online only): the ring of waiting times has 32 places and is not checked; a 33rd vehicle removed within 120 frames overwrites one. UNCLEAR whether so many go at once.
- Boost messages never grow: lastTimeLeft is never less than timeLeft when they are compared (hudboostbar.cpp, UpdateBoostMessage). Read in the code; always.
