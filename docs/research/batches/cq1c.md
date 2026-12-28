# cq1c: comments for readers in include/

Done: every folder of include/ (400 files changed). `commentcheck.py include`: 0 with other code or annotations, 5 addresses gone (only from history: raceobj.h, teamcrashtally.h, modec.h, letterboxwidget.h). No builds. RenderWare headers were clean already. Left: a few small cg1 classes (memstream, spriteview, groupchild, childgroup, frametimer, lightconsts, rendertarget, viewcamera, raceclock, xmvmovie, packedtexture, parts of spheretree and uilist) have a line for the file but not for each class. Names below come from reading the code only; "?" = less sure.

## Conflict with cq1e
- C_vt_003A9170 is the **crash** mode, not the single race: the set-up (eventrecords.cpp, g_multiRules3) gives it a crash event and 0 opponents, and all its subclasses are crash modes. cq1e's top line of src/gamemodes/gamemodes_007.cpp, the comment on V02 (0x26050) and the name CModeSingleRace should change. The single race is C_vt_003A9770 (g_multiRules0).

## Mistakes in declarations
- Defined or declared twice: CSoundCurve with two layouts (audio014.h, enginesoundcfg.h); SOnlineRow; SNameEntryFlow (also in screens_019.cpp); Set2DTextureOutOfLine and Set2DTexelBias in twod.h.
- CB3OnScreenKeyboardComponent::Func_CF0D0 is declared, defined nowhere. CChoiceView::Show (0x89950) and CExtrasList::Close return true, flowscreens.h says void. CBreakerState's m_awards/m_4a8/m_numAwards are wrong (see breakerstate.h).
- Two types for one address: 0x4A4B90 (g_app / g_debugFont), 0x739C60 (CBreakerState / C_vt_003B122C / CRacerTags), 0x4D5270 (CLapCounter / CTournament).

## Same thing under several names (left = keep?)
- CB3Score = CRaceProgress; CCarEntity = CPlayerCar = CRacerSlotObject = CLocalSlot; g_racerSlots = g_playerSlots = g_slotCars; SCarDamage = CCarSimState = CPartState; CB3AICar = CAIDriver; CAIPlanner = CB3AIDriver; CB3AIAvoidance = CAILanePicker; CRoadSeg = CAISegHolder = CAILaneView; CRacer = CAIOwner = CAIRacerView = CAIAvoidRacer.
- CVehicleAudioMgr = CAudioGame; CMusicPlayer = CMusicPlayerImpl; CMusicPreset = CSoundtrackInfo; CVoice = CSound3D; CSoundParams = CSound3DParams; CBuddyClient = CBuddyList; CTrafficCar = CTrafficRoute; CNetPlayer = CB3NetworkPlayer; CFlowTimer = CFlowTimerCamera (0x3AA0C4); CChaseState = C_vt_003A94FC; CFlowPartState = CPlayerFlowPart; CFlowSnapshot = a camera shot; CRaceStage = CStageBase (the active task).

## Names that say the wrong thing
- CRumbleHead 0x5A3AA0 = contact list; CEngineLayers = tyre sounds (Skids.cfg); CEnvSlot 0x17C170 = crash pickup; CEnvChannel = box round a road object; g_envSlotValue = finish kind; CTrackBloom = loader of static.dat; SBlurSet/Part/File = car mesh, piece, model; CLightVolume = scenery mesh; SUiItem = curve; appstate.h `paused`/`showA` = run flags; ExtrasList Close 0x813B0 = Open; OnlineSettingsOpen 0xB0460 = leaderboards; "vehicle" in the crash menus = junction.
- Files: camera_001/002 -> tracktables, camera_003 -> screenlayout, camera_005 -> cartables, camera_006..010 -> engine sound; net_001..005 -> front-end sprites; cg1/online_010 -> pools and sphere tree; render2d/movieplayer.cpp -> camera; render/water.cpp -> view passes.

## Names that can be given (evidence: class line in the header, top of the .cpp)
- Modes: 3A9770 race, 3A9048 burning lap, 3A9D50 eliminator?, 3A99A8 road rage, 3A9170 crash, 3A9FB8 race 2P, 3A9B18 road rage 2P, 3A9C40/3AA130 crash 2P together, 3A9650/3A93E8 crash by turns with one/two pads. Online: 3A9528 race, 3AA240 road rage?, 3A9EA0/3A9280 crash together, 3A98A0 crash by turns.
- Cameras: 3A9384 placed, 3A93BC path, 3A93D0 rig, 3A94FC orbit, 3A975C fixed on car, 3A9AB8 roadside, 3A9C28 mounted, 3AA0C4 blend, 3AA118 shake, 3A9514 free. CPlayerFlow -> CCameraDirector; states 3A9044 play request, 3A9510 racing, 3A964C watch others, 3AA0DC watch own, 3A9D4C wait then go.
- Cars: 3B1188 base, 3B1138 network, 3B1160 local, 3B11EC traffic, 3B1240 AI. CB3GameMode slots: CB3StageLogic (racetask.h) has real names for V02..V56.
- Widgets: 3AB520 list, 3AB550 text panel, 3AB5A0 button bar, 3AB5D8 scroll bar, 3AB498 text box, 3AB568 selector, 3AB4D8 code entry, 3AB488 tally, 3AB4B8 pad badges; HUD 3AB3C8 CB3HUDScoreList, 3AB32C CB3HUDCrashCombo, 3AB380 CB3HUDScore (names from the game).
- Screens: 3ABF74 debug, 3AC034 language, 3AC044 car select, 3AC054 pause, 3AC0D0 controller, 3AC0D8 World Tour, 3AC0E8 memory card, 3ABED4 soundtrack, 3ABFD4 sound, 3ABE3C after event, 3AC0A4 results, 3ABECC online options, 3ABE74/3ABE7C game browser, 3ABE34 Live sign-in, 3ABE44 server connect, 3ABF9C leaderboards, 3ABE04 report player, 3ABF3C birth date, 3AC0F0 friends, 3ABFDC name entry.
- Flow states: 3AC138 extras, 3AC174 options, 3AC170 sign-in, 3AC154 EA account, 3AC1CC messages, 3AC180 game filter, 3AC1E0 legal, 3AC1EC/3AC200/3AC1C0 profile name/delete/screen, 3AC108 online car, 3AC130 lobby.
