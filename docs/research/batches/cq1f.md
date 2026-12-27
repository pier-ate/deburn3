# cq1f: comments of src/render, src/fx, src/camera, src/hud

All files of the four folders are done, none left. commentcheck: 0 with other code. Nothing built. The only work notes still listed are
marker lines the tools read (`// ==== data this file owns ..`, `datadefs`). Four addresses left two files (0xFF270, 0x1C1930, 0x39E978, 0x39E9C8): the first three stand at their
declarations in include/, the fourth at the table in camera_001.cpp.

## Mistakes and oddities
Ours, for a later code step:
- water.cpp: `#if 0` with an older RenderEnvCube at the end is dead. hudsigns.cpp: empty `#ifdef B3_MVP / #endif`. fx_001.cpp: duplicate prototypes. hudwidget.h: leftover second font (`SMvpFont`, `SMvpGlyph`, `MvpLerp4`, `MVP_FONT`).
- camera/C_vt_003A93D0.h: unused overload of Solve in the old parameter order. sparkpool.h: CSparkPool::blocks is 100, the game's pool has 400.
- cameratuning.cpp KeyApply / KeyUpdate: `unsigned arg` is a CVec4 * result. C_vt_003A975C: `m_carId` is a pointer to the car's matrix.
- render_017.cpp is empty and can go; render_011 belongs to skids.cpp, render_013 to render_014.cpp, render_015 probably to graphicsmgr.cpp.

The original's: Construct 0x526C0 sets rectMin twice, rectMax never; 0x4150C multiplies tapX by 9 for the third y tap; TrackPose 0x15D7C0 reads `goal` unset; CKey::Hermite 0x163630 never sets w; CEnvChannel::Setup 0x17CE70 leaves its sizes unset outside kinds 0-3; 0x50F60 sets the bottom bar's position twice; streak DrawList has no vertex limit; unused distances in the Start / Resume of two cameras.

## Names (old -> new; evidence is the code unless given)
- Files: C_vt_003AB368 boostbar, water viewpasses, render_004 skydome, render_023 zoomblur, render_022 blursetup, render_016 glowsprites, render_020 sparkdraw, render_014 shapeparticles, render_026 splitbar, render_r059 viewsetup, radialblur carmodeldraw.
- hud: hud_012 hudscore, strikeout primarymessages, hud_009 hudmanager, hud_008 timewidget, hud_013 scorelist, hud_003 aftertouchicon, hud_002 crashtimer, hud_004 escapedistance, hud_005 messagewidget, hud_006 lapprompt, hud_007 lapcounter, hud_014 speedo, hud_016 timer, hud_r119 titletext, awards takedowns, C_vt_003AB374 letterbox.
- camera: 3A93D0 camerarig, 3A9C28 mountcamera, 3A9AB8 roadsidecamera, 3AA0C4 blendcamera, 3A94FC orbitcamera, 3A975C carviewcamera, 3A93BC pathcamera, 3A9384 placedcamera, 3AA118 camerashake; camera_007 to _011 are engine sound (audio/); camera_001/002 tracktables, 003 navscreenlayout, 004 regions, 005 cartables.
- fx: fx_001 crashrecorder, C_vt_003B122C crashcount, fx_002 crashtags, fx_r477 crashpickups, fx_r479 roadboxes.
- hud_003: HudDrawBoostIcon 0x4FCA0, kBoost*, g_boostTexture 0x4607C0 -> Aftertouch (texture is "Aftertouch", drawn from the steering).
- Boost bar (PS2 names): BoostFlameEdge 0x48C00 -> RenderShatter; BoostFlameFrame 0x488A0 track of a segment; Side0..3 0x496E0 / 0x49AD0 / 0x49FD0 / 0x4A470 body, tiles, tongues, glow; BoostFlameDrawA 0x4A740 particles; DrawBoostGlow, BoostGlowLayout, InitGlow = the message above the bar (parameter is SBoostMsg *).
- render: g_blurTab*, SBlurSet, SBlurPart, DrawBlurParts, SetBlurGeometry, SetupModelBlur -> car model mesh, piece, draw (BuildBlurMatrix = irradiance matrix); BuildEffectDome 0x32020, DrawEffectStrip 0x32580, g_effectVB / DrawArg -> SkyDome; CLightVolume, SLightTypeA/B (one record), LightVolumeDrawInstances -> track mesh and material; Func_2EE70 frees the view targets; Mvp_TrailHistory_38200 -> BeginTrailParticles; BindShadowTexture 0x43BF0 -> BindTexture; Begin/EndShapeParticles 0x43020 / 0x43280 -> Begin/EndGlowSprites (glow pools drawn between them); FeViewPassA/B, CFeViewRecord -> speed blur; RenderWater 0x3D9E0 starts a view.
- CStreakView: f9C half width, fA0..A8 acceleration, fB4 life, fB8 peak, fD4/D8/DC sizes; segment: +0x10 velocity, +0x1C spin, +0x20 colour scale, +0x24 cone, +0x28 size, +0x2C alpha.
- hud: CStrikePip -> award icon, g_strikePipLayers 0x4608F0 icon textures; ShowBarEntry, CBarEntry, CBarGauge -> score message; Func_58F80 refresh of the score list; HudDrawPopupBar 0x4E450 crash reason line; g_barWidget0 score, g_hudWidget3AB3C8 score list, g_crashBreaker0/1 crash style, g_popupBarWidget crash combo, g_buttonWidget lap, g_countdownWidget crash timer, g_strikeWidget0/1 primary message, g_awardsWidget0/1 takedowns.
- camera: CFlowTimer -> blend camera (i170/i174 from/to, f164 start, f168 duration, i180 curve); CamReseed is a smoothing step; Func_162440 PointInsideCar; ShotAllowed 0x163040 / ShotAllowed2 0x1629A0 ray filters; Emit 0x162EF0 basis from a direction; FlowShotSetup six, a, b, c, one1, one2 = kind, height, distance, pitch, key line, no ground; C_vt_003A9514 player's free camera; BlendWave -> shake wave.
- fx: Func_17BBC0 end of the crash summary, 17A8B0 reset, 17AF50 step, 17ACE0 cars in slot, Fx17B0A0 turns, Fx17B690 slide, UpdateBoost 0x17B8B0 jump time, CFxSlot::Expire 0x17BB60 landing; CEnvSlot, CModelFx1, SEnvPoint -> crash pickup, its image, its point (0 boost, 1-3 cash, 4 HBreak, 5/6 multi, 7 CBreak, 8 steal); CModelFx, SFxObj, CFxSlot, SFxTally are one object; CBreakerState, C_vt_003B122C, CRacerTags are one object.
