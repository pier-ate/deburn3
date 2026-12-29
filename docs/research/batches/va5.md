# va5: numbers and short names in cg1, audio, hud, net, gamemodes, game, app, score and profile

Round 8, 2026-12-30. 43 files; `core`, `assets` and `input` needed no change. No full link.

## Named, with proof

| Name | Value | Proof |
|---|---|---|
| `ESphereTest` (cg1/spheretree.h) | 0..2 | returned by all sphere tests of cg1/math/intersection.cpp, tested in spherequery.cpp and spheretree.cpp |
| `E2DScissorMode` (cg1/twod.h) | 0..2 | `Set2DScissor` sets them, the draw functions test for `NOTHING` |
| `BUDDYSTATE_AWAY`, `EXTENDED_AWAY`, `DO_NOT_DISTURB`, `IN_RACE` (cg1/buddyclient.h) | 2..5 | places in EA's table `s_apShow`; only onlinestage.cpp sets 5, when a race begins |
| `ONLINEERROR_UNKNOWN` | 17 | default of `BuddyTranslateError` |
| `EKickReason` (cg1/lobbyclient.h) | 0, 3 | the two callers in lobbypage.cpp, the test in `KickPlayer` |
| `TIMERMODE_NO_OVERRIDE` (cg1/frametimer.h) | 3 | the one test in gameobj.cpp |
| `SAVEERR_NOT_FORMATTED`, `SAVEFLOW_NOT_FORMATTED`, `SAVEFLOW_SAVE_NOT_FORMATTED`, `SAVEEVENT_NOT_FORMATTED` | 3, 2, 0xB, 0x32 | probable, and marked so: the pages answer with the question whether to format; nothing on the Xbox sets the error |
| `SAVEFLOW_NO_ROOM`, `ROOM`, `UNUSABLE_PROFILE`, `SAVEEVENT_UNUSABLE_PROFILE` | 7, 8, 0x12, 0x3A | what saveflow.cpp tells the menus, and the text they show |
| `EComboKind` (score/scorestate.h) | 0..4 | `ScoreComboStep` sets and tests all |
| `ESCAPEKIND_RACER` (game/racers.h) | 12 | set in score.cpp for a racer's wreck, tested in combo.cpp |
| `EBootStep` (game/b3game.h) | 2, 3 | cases of `InitPadsFilesAndSound` |
| `CB3OnlineStage::STEP_..` (app/racetask.h) | 2, 6, 7 | what the steps of `Prepare` do |
| `ERoadNoiseRow` (audio/vehicleaudiomgr.h) | 0..9 | groups of Sound/Surface.cfg that `CVehicleAudioSet::Init` asks for |
| `SBankOwner::READ_..` (audioengine.cpp) | 1 .. 0x100 | `rwaWAVEDICTREAD..` of renderware/audio/rwawave.h |
| enums of `AwardMessageDef` (awardmessage.cpp) | | `AwardMessageStart`, the only reader |

Existing names used in place of numbers: `ESurfaceType` (vehicle/surfacetypes.h, made in this round for the vehicle files) in three
audio files, `DSMIXBIN_..`, `CRASHPICKUP_..`, `CRASHFACTOR_..`, `NETMSGREL_RELIABLE`.

Locals: intersection.cpp (all tests), batch2d.cpp, viewcamera.cpp, netpeers.cpp, networkplayer.cpp, onlinemode.cpp, stylisedtext2d.cpp,
score.cpp, vehicleaudio.cpp.

## What stays a number, and why

- Meaning not known: the save flow's 3, 9, 0x11 and events 0x37, 0x39; save error 2; the friends' errors 1, 8 to 11, 15, 16, 18; the
  kinds of a login error; case 7 of `IsGameDataMsgType`; `m_testState` 6 and 7; types 6 and 10 in trafficaudio.cpp; 0x88 in
  sfxplayer.cpp; types 3 and 20 in memorymanager.cpp.
- The number is its own meaning: `layoutMode == 2` (views), ranks, rows and lanes, sizes in bytes, the factors 4, 2 and -2 of
  `crashMultiplier`, the empty steps 3 to 5 and 8 to 23 of the online stage.
- Short names left: beside `__asm` (`MaxF3`, `Vec4Cross`, `CBoxCorners::Build`), and the usual t, u, v of a segment against a triangle.
- Members `m_XX` without a reader keep their names.
- `g_frameTimerMode = 0..2` in eight files: the enum is in cg1/frametimer.h, which they do not include. Left.

## For the rename at the end

| Old | New | Proof |
|---|---|---|
| `CB3HUDManager::layoutMode` (hud/hudwidget.h) | `numViews` | hudmanager.cpp sets it to the number of player views (va3 asks for the same) |
| `COnlineStateMode::m_state` (gamemodes/gamemode.h) | `m_modelBuffer1` | onlineturncrash.cpp stores the address of car model block 1 in it; sister of `m_modelBuffer2` |

Wishes to other areas:

- lobbypage.cpp: `KickPlayer(.., 0)` and `(.., 3)` can say `KICKREASON_HOST` and `KICKREASON_NO_LINK`.
- The save pages and flows of the front end: `case 0x32` and `0x3A` are `SAVEEVENT_NOT_FORMATTED` and `SAVEEVENT_UNUSABLE_PROFILE`.
- fx/crashpickups.cpp, render/ and world/trafficdraw.cpp can use `SPHERETEST_..`.
- snapshotbuffer.h: the header state 1 is "filled".

## Possible mistakes of the original

- `RemapMixBin` (audioengine.cpp, inlined into 0x1CD200) has no default case, so an unknown mix bin gives an uninitialised value (0 in
  practice). The comment there says so; `original-bugs.md` does not list it.
