# rg2: raw offsets, fields named by offset, partial views (third pass; vehicle, physics, ai, traffic, world, track, race, score, gamemodes, game, profile, assets, audio, net, app, cg1, debug, input)

Flagged lines in these folders, counted by a script like tools/qualitymap.py without its false hits (`m_def`, `m_dead`, `m_fade..`, `m_face`):

| | before | after |
|---|---|---|
| fields named by offset | 1284 | 757 |
| raw offsets | 287 | 134 |
| files with either | 200 | 173 |

**Done**
- 236 members named by tools/renamemembers.py (three lists), about 10 by hand in the session.
- `CB3Game` (game/raceobj.h) names all its parts from 0x2CE68 to 0x2E070 (front end, car viewer, set-ups, the rules of each mode); `ResetGameState` calls them by name. Only the place is declared, as char arrays.
- `CB3TrafficVehicle`: `m_leader` and `m_next` are pointers, the first 0x60 bytes are its two axles. `SScriptedLane` is gone: it was the towing vehicle's second `CTrafficAxle`.
- partdamage.cpp: the byte steps through the part matrices name their field (`DAMAGE_AT` / `MODEL_AT`). `pairLength` is a float array.
- `CSfxPlayer::m_channelA / m_channelB` are sound banks: `m_gameBank / m_frontEndBank`. `CRacer::Damage()` for the damage at +0x90.

**Left, and why**
- entitymgr.cpp, b3world.cpp: about 250 `Field<T>(base, offset)` accesses. CB3World has no layout yet; relative or absolute addressing changes the bytes, so this is a job of its own.
- partdamage.cpp `WearByHit`, trackaudio.cpp's seed pair and the listener's position: written so on purpose (ONLY-MATCHING). engineemitter.cpp +0xB0: the car class there is another view.
- propphysics.cpp's pointers into their own block; `CStageBase::Setup()` and `VehicleId()` (a member would make the class 8-aligned).
- No reader or writer that tells the meaning: offline modes m_48/m_4d, CModeCStates m_72, CNetSession m_30DCx/m_30E0x/m_9A5x, CEventRequest m_*, game options m_32.., CTrackAudio m_594/m_718/m_7c4/m_8c5.., SSoundMgr +0x6B4D and up, CMenuFlow +0x6B1, CB3TrafficSystem m_363BA/m_374xx, the car viewer's m_248/m_290/m_294.
- Partial views of the car (localplayercar, playercarrumble, corona) are still there: only single accesses moved to the real classes.

**Wrong types still there**
- `CSfxPlayer::m_gameBank / m_frontEndBank` and the first parameter of `Play` are pointers declared int (about ten harness files define Play). Pointers as int: CRoadTrack m_04, SSaveBlock +0, CLaneEntry +0, CTrafficSection +0, CB3AIDriver::m_matchedCar, CKeyObj m_18C4, CTimeRacer m_7c.
- `CRacer *` that is a mode number: CAIDriverStartView::m_attackMode, the return of CSessionSlotObj::GetAIMode. Floats declared int: SCarWheel::lastRideHeight / rideHeight, time and bestLapTime of SPeerRec / SPeerMsg.

**Likely mistakes seen (names; the code matches)**
- SpawnDamageSteam (corona.cpp 0x180EE0) makes the exhaust's smoke. CModeCRun::m_state holds a model buffer. The local `speed` in laneend.cpp is a share of the exits. m_72 means different things in the two online crash modes.
- Fixed: StartCrashStream's "event" was the state of the outro camera; modellights' "laps to go" was numGatesPassed.
- tools/qualitymap.py counts `m_def`, `m_dead`, `m_fade`, `m_face`, `m_fadeA/B` as names by offset (hexadecimal letters).

**Check**: full `tools/progress.py --no-map`: 4254 of 4254 game and 433 of 433 EA functions match; data-operand check 83, as before.
