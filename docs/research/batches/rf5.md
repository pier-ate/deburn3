# rf5: raw offsets of render, fx, camera, audio, net, cg1, debug and core

Flagged lines of `qualitymap.py --show`, before -> after:

| folder | all | raw offsets | nameless members |
|---|---|---|---|
| render | 437 -> 238 | 161 -> 13 | 157 -> 128 |
| fx | 99 -> 48 | 49 -> 2 | 21 -> 17 |
| camera | 492 -> 289 | 21 -> 0 | 412 -> 230 |
| audio | 775 -> 430 | 107 -> 10 | 521 -> 272 |
| net | 410 -> 291 | 142 -> 4 | 235 -> 254 (declared for the first time, meaning unknown) |
| cg1 | 496 -> 431 | 78 -> 7 | 343 -> 350 (the same) |
| debug | 72 -> 56 | 17 -> 0 | 21 -> 22 |
| core | 216 -> 88 | 0 | 2 -> 2 |

Accessor macros replaced too: `LB_*`, `NET_FIELD`, `RawAt`, `CTrackAudio::At`. 15 members renamed with `renamemembers.py` (`CCamOut`, `CCamLens`, `CB3BehaviourRotate`, `CCueCar`, `m_shadowMatrix` -> `m_viewProjMatrix`).

**Views merged**: in netpeers.cpp 8 views of the session, its peers and the message header, now `CNetSession`, `SPeerSlot`, `SPeerLink` and `CNetMsgHeader`; `SNetMsgSlot`, `SNetOutEntry` and `SNetSeen` are laid out in full.

**Files outside my folders** (a line or a few each): include/world/{staticworld,worldstream,worldenv}.h, include/rw/rwcore.h, include/race/{playerflow,flowrecord}.h, include/vehicle/crashprops.h and include/app/racetask.h (`CLapSource`; rf3 and rf4 edit these two as well), src/world/worldstream, src/app/{discerror,boottask}, src/game/gameobj, src/assets/main, src/vehicle/{localplayercar,crashprops}, src/physics/{partdamage,corona}, src/track/roaddebug, src/frontend/{screens/resulttally,widgets/satnav}, and harness drivers.

**Left raw**
- Fields of the racer and the car (+0x1138, +0x1150, +0x1348, +0x1754, +0x248C, +0x3A74, car +0xB0, +0x2B0): they need rf3's and rf4's headers.
- `g_environment` +0x60 and +0x134, the glow lists of `CB3EffectsManager`, `g_game` +0x28BF0, `CFeSpriteDef` +0x30/+0x34 (a union in feicons.h), and streaks.cpp (ONLY-MATCHING). `CB3World` stays an array of char.

**Views left, one object each**: `CNetPlayer` = `CB3NetworkPlayer`, `SNetPlayerSnapView`, `SJoinPlayerView`; `CStreamVoice` = `CFeStreamVoice`, `SPoolElem`, `CChannelLevels`; `CVoice` = `CSfxVoice`, `CSound3D`, `CPoolVoice`; `CVoiceSlotPool` = `CSoundPlayer`, `CSoundPlayerVoices`; `CListenerRef` = `CB3SoundListener`; `CB3CrashScore` = `CBreakerState`; `CModelFx2` = `CEnvChannel`; `CCamOut` = `CFlowPoseObj`, `CCamPath`; `CCamRig` = `CB3ClusterRig`; `CMusicPreset` = `CSoundtrackInfo`; `CRacer` = `CTrackCarRacer`, `SNetRaceRec`; and about ten views of the car (`CSlotCar`, `CCueCar`, `SFxCar`, `CRigCar`, `CChaseCar`, ..).

**Offsets that other folders can name now**: `g_soundMgr` +0x6B4D `CAudioGame::m_quiet`, +0x68D4 `m_musicMode`, +0x6905 `m_songChosen`; `g_sfx` +0x70 `m_lastPlayers`, +0x74 `m_timeMark`, +0x7C `m_channelB`; net player +0x5D5 `m_loading`; the graphics manager's offsets in app, hud/hudmanager, frontend/flow/pause and world.

**Likely mistakes in names**
- `CLobbyClient::m_userId` is the id of the game we are in (`GetUserId`, `SetGameID` follow it). `GetPlayerPing` returns +0x24 of the user record, which EA's code calls the room.
- `g_eaTraxDisplay.m_artist` and `m_album` are exchanged (0x1530D0). `CListenerRef::SetUp` sets the look direction, `SetFront` the up vector.
- `CWorldStream::m_flush` means that the rings run. `SetTrailPassStates` is the water pass. `g_voiceJitter*` is the engine's shake after an upshift.
- Original quirk: the traffic van's horn uses `m_carVolume`; `m_carHornVolume` is never read.

**Check**: `progress.py` at the end: 4252 of 4254 matched and 433 of 433 of EA's. The other two (0x1CC700, 0x1E3D0) are "symbol ambiguous" in this worktree and in rf4's unchanged base tree; `tuscore.py` gives both score 0 (65/65, 47/47). `datacheck.py`: 66 rows in my folders (77 in wave-i's report of 12-27), those marked WRONG are constants and file statics that I did not touch.
