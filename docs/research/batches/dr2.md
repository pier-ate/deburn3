# dr2: comments in the driving half of the game

Follows dr1 (docs/research/batches/dr1.md). Comments only, in vehicle, physics, ai, world, traffic, track, race, score,
gamemodes, game, camera, fx, render, assets, debug. `tools/commentcheck.py`: no code changed, no address gone.

## Read and fixed
- Classes with users and no comment: listed by a scan; those that needed one got a line on their role.
- Wrong before, corrected: the event database (vehicledb.h), the lap counter (it is the crash tournament on one console), the
  heads and the state lists of the online crash modes, Road Rage's states, which team is which in the online Road Rage, the
  half steps of the physics, CrashStep, the props that ResetEntityTable adds, the kind of a crash ramp, `behind` / `ahead`.
- ImpactVehicleDeform is one hit on a car's body (it was described as a flying piece of debris).
- Steps named in CB3Game::Init, the start of a crash, the gearbox, CB3TrafficVehicle::Update, the boost bar, the track's
  materials, AddSweptBox, the free camera, SpawnOnLink.
- Read and found good as they are: score.cpp's two long functions, PrepareWorld, RenderTraffic, RoadDebug, GatherWalls, the
  AI's attack states and steering, GetRacingDrivingControls, GetCrashingDrivingControls. All of one file only where it is short.

## Left
- Only sampled, not read from the top: physics/corona.cpp and partdamage.cpp, render/streaks.cpp and carmodel.cpp,
  vehicle/cartags.cpp and vehiclemodel.cpp, world/vehiclefire.cpp and trafficmodels.cpp, playercarrumble.cpp, surfaces.cpp,
  aiplanner.cpp. Their long functions all have a description, but some of it was not compared with the code, and two of
  the six I did compare were wrong (ImpactVehicleDeform, RaceCarRaceCarResponse): the rest deserve the same check.

## Hindering, and not in dr1
- Names the wrong way round: CTrafficCar::behind is the car in FRONT, `ahead` the one that follows.
- "Key" (CKeyHandle, CKeyObj, CKeyCtx, KeyLookup, BlendKeys): a road segment, a racer's place on the road, a line across it.
- "Rumble" in CRumbleSlot, m_rumble, g_rumblePoolA/B, ResetRumbleSlot: props knocked loose and loose car parts, not the pad.
- "Cue" in g_cueRecs and "Env" in CEnvSlot, CEnvChannel, g_envSlotValue: props, pickups, crash ramps, the kind of the nearest ramp.
- g_pickupState is the track's tables (roads, points). g_hudCarCount is the number of physics cars in g_flowCars.
- CRaceState::numRemote and CSnapHeader::numRemote count the AI drivers; the network players are numNet.
- CLapCounter / g_game.lapCounter is the crash tournament, IsOnLastLap its last turn. EventText(int cup) takes a crash event.
- CShotSubject::m_timer, m_cached and CShotLive::m_pos are a speed, a direction and a matrix row.
- `progress.finished` means "is a pursuer" in the online Road Rage. SOnlinePad::stick is the pause button.
- The MODE_STATE_* names and the CModeC... classes: LOBBY_IDLE waits for the start time, MUSIC_UP loads the track.
- StartRaceCarCrashing's parameters zeroA and zeroB are the crash and the contact pair, and are often not zero.
- CPeerView in surfaces.cpp is the game mode under other slot names: Active() is IsRoadRage().
- File names: playercarrumble.cpp is the player's car physics, trafficwreck.cpp has the gearbox, surfaces.cpp the entity table.
- Two unrelated classes are called CVehicle: a car (vehiclesim.h) and an event of the database (vehicledb.h).
- Likely mistakes of the original, kept: DoCrashBreakerBlast sorts its four nearest wrecks wrongly (commented there);
  CB3Score::Prepare reads through a null segment if no road is found at the lap gate.
