# ty3: types in five render / audio / AI files, rd3's false claims, the CReplay* names (2026-12-29)
**Views gone**
- zoomblur: `float *p` of DrawScreenBlur / DrawScreenBlur2 is `const SBlurParams *` (render/blurview.h); a comment tells what the two pixel shaders do.
- carmodel: macros `blk`, `pl`, `anyPartOff`; `SPartOwner`, `SPartPoolEntry`, `SPartPoolMgr` (now `CVehicleBank`, moved unchanged from entitytable.cpp to the new header `vehicle/vehiclebank.h`); radialblur.h's `SBlurGeometry`, `SBlurGeometrySrc`, `SModelBlurLights`.
- hudboostbar: `SMvpFont`, `SMvpGlyph`, `MVP_FONT` (`CFont`), `SBoostMsgSrc` (`CThresholdTracker`), `CSpriteLink`, `CSpritePoolList` (`CFeBlock`, `CFeHeapLayer`), unused `MvpLerp4`.
- cameratuning: `CReplayCam` was the same block as playerflow.cpp's `CRaceCamData`; one definition, in camera/cameratuning.h.

**Parameter types corrected** (callers, harness, port with them): DrawModelAtLod, ResetModelDrawState, DrawPart, DrawMeshParts, DrawMeshPartsSkinned, SetMeshLightAndStreams, BeginVehicleRendering, PrepareTrafficView, AmbientSlotUpdate (its FUNCTION line too; `boostLevel` was a float passed as int), UpdateVoice, DrawBoostFlameParticles, CBoostSprite::InitMessage, CB3HUDBoostBar::UpdateBoostMessage (FUNCTION line too).

**Members**: `CBoostFlameParticle::posVel[4]`, `spinScaleAlpha[3]` are `place`, `speed`, `spin`, `scale`, `alpha`; `SBoostMsg::text` is a pointer; `EBoostMessage` and seven `TEXT_BOOST_*` are new.

**rd3's false claims**: all checked in the code, all right, all corrected. FlowStepC's "as FlowStepB, with .." was wrong too (it lacks B's race, series and special event cars and the postcards). Nothing in the CReplay* family is about replays; no file name had to change.

| Address | Old | New | |
|---|---|---|---|
| 0x54FE10 | `krStrikeSlideGrowthPixels` | `krStrikeShiftFadePart` | bucket 546 -> 543 (tools/datalayout.py) |
| 0x54FE0C | `krStrikeSlideStart` | `krStrikeShiftByFadeSquaredPart` | bucket 809 -> 811 |
| literal | joingame `krFirstColumnLeft`, `krColumnGap` | `krFirstRowGap`, `krRowGap` | no address known |
| literal | gamebrowser `krFirstColumnLeft`, `krColumnGap` | `krPivotTop`, `krRowGap` | same error, a text's pivot and a row gap |

Classes and members: `CReplaySlot` -> `CCarCameraTuning`, `CFlowReplayShot` -> `CFlowCarView`, `m_replaySlot` -> `m_tuningCar`, `m_replay0 / 1 / 5 / 6 / 7` -> `m_bumperView`, `m_rearView`, `m_startShot1..3`, `CEventMarkers::m_mode` (CB3GameData) -> `m_loadStep`.

**Stay**
- carmodel: `(SLoadedModel *)car->model`: one object, two classes that each know a part of it.
- hudboostbar: `g_signStyle` read as eight floats, the ctx casts, the last MoveSprite cast (`pools` as `CFeHeapLayer`): CHudView and CFeTexDict are the same object; one class for it would touch all of the HUD.
- trafficaudio: `FxSoundSub(char *snd, ..)` really takes `CAmbientSlots *`; its caller is corona.cpp (ty1's), not changed.
- AimAtTarget: the bit masks, with a line on what they do.

**Forms that failed**: none. **Original bug found**: 0x146FA0, a horn in bursts stays silent after a longer pause (original-bugs.md, Sound).

**Checks**: whole tree while ty1 and ty2 were still editing: every file that compiled matches (4,155 functions; the missing 99 are in files that call `CB3TableComponent` and `CB3HUDPrimaryMessage::Init`, not ours). datacheck: no new row in our files (stylisedtext2d's three at 0x3FFA60 were there with the old names too). Run both again when the tree is quiet.

**Watch in the full link**: the two constants at 0x54FE0C / 0x54FE10 (their order goes by name; the buckets were kept close, so it should stay), 0x303D0 DrawModelAtLod (known tie in config/ties.csv), entitytable.cpp and carmodel.cpp because of the moved class.
