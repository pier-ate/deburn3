# xa4: round 10 in audio, render, hud, camera, gamemodes, score

Of 184 flagged lines in 62 files 36 are closed, 7 would go with three proposed member names, 141 stay open. "Nothing reads it" below means: no
instruction of the whole `.text` reads the offset through the object, and none uses its absolute address where the object is a global.

## Closed

| Where | What | Proof |
|---|---|---|
| `audio/sfxplayer.cpp` PlayTakedownHit, PlayTakedown (10 lines) | `ETakedownLevel` in `audio/sfxplayer.h` | PlayAward passes award - `AWARD_AFTERTOUCH_TAKEDOWN`; those five messages are aftertouch, double, triple, 4-way, total |
| `audio/sfxplayer.cpp` case 0x88 | `AWARD_RACER_ELIMINATED`, "probably" | texts and awards run in the same order: 0x892 RAGEBREAKER AVAILABLE is award 0x87, 0x894 is 0x89, and 0x893 between them is "RACER ELIMINATED!", which nothing shows |
| `score/score.cpp` ScaleInline, `gamemodes/onlinemode.cpp` GmBreakerScale (4) | `ECrashMultiplier` of `fx/fxtypes.h` (made in the same round for crashcount.cpp) | the factors in the branches |
| `render/trackmesh.cpp` kinds 6, 7, 8, 10 (6) | `ETrackMaterial` | the pixel shaders decoded: 6 takes its alpha from the texture, 7 adds the light like 1 but with one alpha, 10 adds the light times the texture's alpha, 8 has vertices without a colour and multiplies by constant 2, the instance's colour |
| `camera/cameratuning.cpp` PlaceAt (3) | the four corners, a local enum | the signs of x and y; row 0 of a camera points to the left |
| `render/streaks.cpp` 0x620, 0x500 (2) | `offsetof(CGraphicsManager, ..)` | still matches; the plain member does not |
| `audio/trackaudio.cpp` listener matrix | a `CQuatPos` in place of a `CQuat` and the vector behind it | still matches |
| `audio/dspfilter.cpp` `phase` | `sinceSend`: it is a count of calls | the code |
| `gamemodes/onlineturncrash.cpp` | the base's field holds an address here, not a state; tested as one, with a comment | AcquireForOwner's result |
| `audio/b3xboxfx.cpp` | comment reworded: it named two fields of the description in a way that reads like a note | |
| `render/trails.h` +0x0C, `render/sparkpool.h` +0x34, `audio/trafficaudio.h` +0x00, `audio/musicplayerdata.h` +0x4E4, +0x4EC, +0x539 (6) | `pad` | nothing touches them. sparkpool's has data (1, 1, 1, 0.01 in all four rows), which the comment says. musicplayerdata's are the other members of `m_soundtrack`, which the same union names |

## Proposed member names

3 rows in `build/coord/xa4_members.csv`; the dry run takes all three (7 places in 5 files).

- `CTrackAudio::m_93e` is `m_musicOn`: the byte that `audio/musicplayer.h` calls `g_musicOn`.
- `CB3MCMasterBootCheckState::m_1c` is `m_slotsDone`, as in its sister state.
- `CBoostFlames::m_52c` is probably `m_backIndex`, the partner of `m_frontIndex`.

## Open: members

Nothing reads any of these. Lines are those of the declaration.

| Member | What is known |
|---|---|
| `CTrackAudio` (`audio/trackaudio.h`) `m_594` 145; `m_7c4`, `m_7c8` 172; `m_898` 209; `m_8d7` 241; `m_8e3` 253 | set to 500.0, 0, 0, false, false when the object is made or reset |
| `CSoundMgr` (`audio/soundmgr.h`) `m_6b5c` 205, `m_6b60` 206, `m_6b65` 208 | 0 and 1 in 0x135040, false in 0x135240 |
| `CSfxPlayer::m_01` (`audio/sfxplayer.h` 93), `CAudioGame::m_3D38` (`audio/audiogame.h` 98), `CVehicleSound::m_bc` (`audio/vehicleaudiomgr.h` 221) | only cleared |
| `CVehicleSoundSet::m_44` (`audio/vehicleaudiomgr.h` 63), `CWaveBank::m_3c` (`audio/trafficaudio.h` 25) | only cleared, the first beside `m_revClock` and `m_offroadTime`; the second stands where the other view of the bank has `m_pad3C` |
| `CDspFilter::m_4C` (`audio/dspfilter.h` 48) | 0x100 |
| `CGraphicsManager` (`render/graphicsmgr.h`) `m_48` 86, `m_4c` 89, `m_5c` 100, `m_60`, `m_61` 104, `m_7c` 112, `m_3b8` 120 | `m_5c` (0), `m_60` and `m_61` (1) are three more switches of parts of the picture; which parts could only be told by a reader. The others are only cleared |
| `CB3HUDBoostBar::m_564` to `m_569` (`render/boostwidget.h` 113) | six flags, cleared by Init |
| `CGlowSprite::m_2C` (`render/glowpool.h` 19) | 0 when added. It stands where a fourth component of the colour would be, but nothing shows that it is one |
| `CParticleRing::m_10` (`render/trails.h` 57) | 1.0 |
| `CB3HUDScore` (`hud/hudscore.h`) `m_c0` 26; `m_138`, `m_13c` 47; `m_13f`, `m_142` 51 | `m_c0` with `m_messagePool`, and `m_138` with `m_13c`, are pairs of an id and a pool, both only cleared. `m_13f` and `m_142` are the bits 1 and 8 of Prepare's mask, beside "final lap" (2) and "gaps" (4); the callers pass 0x1E or 0x10 |
| `CB3HUDPrimaryMessage::m_2c`, `m_30` (`hud/awardmessage.h` 185) | 0 and -1, never changed |
| `CBlankWidget::m_50` (`hud/takedownswidget.h` 46) | 0 |
| `CCamOut::m_14`, `m_44`, `m_48`, `m_4c`, `CCamRig::m_80` (`camera/camerarig.h` 17 to 57) | only copied, never set. The two other views of the pose (`CViewTarget`, `SFlowPose`) have nothing there either. `race/flowrecord.h` 98 has a second `m_80` |
| `CChaseState::m_74`, `CB3CameraEditor::m_04`, `m_34` (`camera/cameratuning.h` 257, 290, 293) | true; 1 after the set-up of player 0 (0x1673E0); cleared beside `m_pausedByKey` |
| `CModeSlots::m_48` (`gamemodes/offlinemodes.h` 124) | -1.0 at the start, the end, the results and the replay of an event, so probably a time that is not set; nothing ever sets it |
| `CB3OfflineRoadRageLogic::m_4d` (287) | true for one player, false for two |
| `SComboSlot::m_00`, `m_04`, `m_08` (`score/scorestate.h` 158) | six entries of -1.0, 0 and six times -1.0: probably a time, a count and a time per racer; only ever reset |
| `CBoostBar::m_2c`, `m_54` (`score/boostbar.h` 47, 61) | 0 and false in 0x17A3C0 |

## Open: numbers

| Line | What is known |
|---|---|
| `audio/sfxplayer.cpp` 470 (kind 2), 605 (level 99) | no message has kind 2; no caller passes 99 (they give 0 to 4) |
| `gamemodes/saveflow.cpp` 194, 306 (9), 206, 315 (0x11) | messages that nobody sends; 9 is answered like an unusable profile, 0x11 leads to event 0x39 |
| `hud/messagewidget.cpp` 72, 75, 78 | the place itself: 1, 2, 3. An enum would only repeat the numbers |
| `audio/audiogame.cpp` 681, `audio/musicplayer.cpp` 1328 (online type 1) | no online mode answers 1; it would be turned into the offline type 2 |
| `audio/trafficaudio.cpp` 1239, 1240 (6 and 10) | kinds of traffic between the trains, which `ETrafficType` has no name for either |
| `audio/dspfilter.cpp` 127 (parameter 0) | scaled by 1/8 like the drive and sent to 0x2C. Probably the input gain, but only the DSP's program could tell |
| `render/shadow.cpp` 191 (blend mode 1), `render/skydome.cpp` 222 (mode 2) | no caller passes them |

## Open: globals named by address

Nothing reads any of them, and no name is proposed, because none has a proof: `audio/trackaudio.cpp` 242, 244 (`g_audio3EC420` 1.0,
`g_audio3EC428` 1); `audio/trafficaudio.cpp` 1604 (`g_3EC2F8` 0.5, between the values of Sound/Esm but not registered with them);
`render/graphicsmgr.cpp` 100, 102 (`g_3EAD54` a colour, `g_3EAD5C` 0.3); `audio/enginecurves.cpp` 14, 15 and `camera/trackdata.cpp` 14, 15
(tables of small numbers); `audio/musicplayer.cpp` 1612 (`g_audio3EC96C` 2.0, behind the names of Sound/Radio);
`camera/carviewcamera.cpp` 128, 129 and `camera/followcamera.cpp` 246, 247 (the same direction and three points in both);
`camera/cartables.cpp` 77 (0 to 4); `render/skids.cpp` 307 (`g_3E7BC4` 60).

## Mistakes of the original

None that `original-bugs.md` does not have.

## Checks

`progress.py --no-map` on audio, score, hud, render, camera, gamemodes, race, `fx/effectsmanager`, `world/vehiclefire`, `world/b3world` and
`net/eventhandlers`: every function of these files matches. No full link was run.
