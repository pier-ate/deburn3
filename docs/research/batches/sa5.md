# sa5: second reading of app, assets, audio, camera, cg1, core, game, input, eaonline

50 files recorded (`build/coord/reviews_sa5.json`), five of them files whose earlier review had to be renewed. Code changes are only names of locals
and parameters, one cast less (memorymanager.cpp) and one declaration of a function that does not exist (gameobj.h).

## Read, not recorded

| File | What it needs |
|---|---|
| include/game/b3game.h | the three renames of its stages below; the rest of the file is right |

## Rename wishes

| Address | Old | New | Reason |
|---|---|---|---|
| 0x4D45D0 | CB3Game::crashSetup1P | onePlayerStage | it is the CB3OnePlayerStage, not a set-up of a crash event |
| 0x4D4798, 0x4D4968 | CB3Game::crashSetup2P, onlineSetup | splitScreenStage, onlineStage | the same; twoplayerwins.h uses the first |
| 0x158770 | GetTrackValue | GetStartFlagAngle | the angle of the flag on the map |
| 0x1586F0 | GetTrackInfo, CTrackInfo | GetTrackMapMarks, CTrackMapMarks | the marks on a track's map |
| - | krListenerLevel | krDopplerFactor | what it is; a constant's name may decide its place |
| - | CEventRequest::m_worldEnv, WorldEnvValue | m_trafficSet | which set of traffic is loaded, no environment |
| - | g_gameDataKind, g_gameDataValue | g_rivalSet, g_trafficSet | as CB3GameData::Configure uses them |
| - | CDspImageDesc's members | those of RwaDeviceParams | it is that structure (renderware/audio/rwavoice.h) |
| - | SDspParam::mode, id | effect, offset | index of the effect, byte offset in its memory |
| 0x152800 | SDspFilterSlot::Create's id, idArg | outputBin, inputBin | a parameter, any reader may do it |
| - | trackscene.h p2C, recsA .. | the names of CTrafficData | the same block, now named in comments |
| - | g_carClass, g_carRank | names for kind and argument of an unlock | they hold no class and no rank |
| - | NetConnRefT::aUnk07A7[0], [1] | bMessageShown, bMeasure | `-msg` reported; QoS probe still to be made |
| - | LobbyApiT::iPort2 | iRedirPort | the redirector's port, as its comment says |

## False claims corrected

- audioengine.h: mix bins 0x11 and 0x12 are the inputs of the two engine filters, not of the reverb; +0x64 of the listener is the rolloff factor.
- dspfilter: the parameters sent are 0, ANGLE and DAMPING, not the first five; the extra output is the bin for low frequencies.
- pad.cpp, input.h, gameobj.cpp: SetRumblePaused(true) stops the motors; the comments said the opposite.
- listener: the camera's height rises until 500 m, not by up to 500 m; the "level" is the Doppler factor.
- memorymanager.h: m_soundBanks is the sound engine's memory, not the cars' banks. eventrequest.h, memoryblock.h, appstate.h, b3game.h: old names and files.
- eventrecords.cpp: CB3SingleChallenge does not own the Crash Party. trackscene.h, cartables.cpp: what FindNextCar returns.

## Wrong elsewhere

- src/gamemodes/normaliselength.cpp:25 calls 0x386194 "this file's own kVec4One"; it is track/roaddebug.cpp's (core/normaliseone.h).
- src/cg1/audio/audioengine.cpp:552 and 623 say "one-shot channel"; they are the looped channels (CPlayerChannel). Not on my list, left.

## Possible mistakes of the original, not in original-bugs.md

- 0x149270 (engine shake off the road): the share of the speed is clamp(speed, lo, hi) / (hi - lo); (clamped - lo) / (hi - lo) was probably meant.
  With the game's tuning it runs from 0.6 to 1.6 instead of 0 to 1, so the shake is too strong at every speed. Only heard. Read in the code; fairly sure.
- 0x13F840 (volumes of the stream groups): the search for the loudest scene starts with scene 0 even if that one is not exclusive. Effect not proven.
