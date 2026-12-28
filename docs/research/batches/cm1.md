# cm1: comments of vehicle, physics, traffic and ai against the code

Comments only. About 110 were wrong and are corrected; about 15 new lines on what a function does. `commentcheck.py`: 0 files with other code, no address gone. Nothing was built.

- **Read**: every .cpp of src/ai, src/traffic, src/physics and src/vehicle that dr1 to dr5 do not cover, and the headers of the four folders.
- **Read less closely**: vehicle/entitytable.h, looseobjects.h, playercar.h (fields only); physics/partfx.h and carphyscallees.h (register notes not checked).
- **Not reached**: physics/corona.h (dr reports cover its .cpp).

## Wrong names, with evidence

1. AI: `m_cruiseDist`, `m_steerDist` are seconds; `krLapGapLead` is also used as seconds; `AILaneLength`, `SegLength` give widths; `kiRankSlack` goes by car category; `CheckTraffic` 0x16EA40 adds racers; `AddSpan`'s `risk` is a kind; `AIBehaviour_CanOvertake`: may steer for its aim point; `m_running`: may crash into walls and traffic; `krBoostSpeedShare` is for drift corners; `m_ramWall`/`m_ramWorld` and `m_ramSlowScale`/`m_ramLowSpeed` are twins.
2. `OnSetActive(bool restart)`: active. `CCarControls::shift` is the brake, `aux` the stick up and down, `value` the camera's rotation (same bytes as CCarFields +0x1404..+0x1410).
3. Crash: `CFlowMark`, `g_flowCars` are crashed traffic; `SpawnDebrisPieceInl` applies a hit's damage; `m_lastBoost` is the last explosion; `krBombTime50Hz` is the 17 s of the two-player team crash; `SetPartTarget` 0x10E610 sets the last damage state; `ICrashSlotOwner::ResetSlot` starts a crash; slot 8 `jolt` is the explosion.
4. `ResetPeerStates` 0x1176F0 tells the players of an explosion; `ResetNetState` 0x117730 sets up a local player's car; `CListCursor` is the gearbox.
5. `DrawSuspensionTick` marks the sides of the damage model; `CPhysicsDebug::DrawBoxes`' `part` is a point (partfx.h).

## Likely mistakes of the original

1. AI: GenerateTarget 0x16C4B0, the second loop (`i >= high+4`) never runs; GetChannelRisk 0x16FCD0 reads the kind at [j+channel]; CheckCrashingTraffic 0x16EC70 moves the end box twice; 0x170820 takes `m_minSpeedMps` for mph; CheckForDrift 0x171BE0 never starts a left drift by angle; IsLinedUp 0x169D70 has a bracket of AbsInt in the wrong place.
2. WaitTime 0x169540: the more aggressive a driver, the longer it waits, and the tuned minimum is not used. `m_hit` is set only for players (score.cpp), so AI state 6 is not reached.
3. ResetCarInSlice 0x1714F0: `node > count` lets node == count through; lastGoodSlice - 8 can be negative.
4. The boost jolt 0x117870 swaps time and amount; the last branch for `m_mayCrash` in 0x117F90 is not reached; `flags & 0x60` in DoCrashBreaker is never true.
5. UpdateTrailerPosition 0x1A8640 advances axle 1 twice, axle 0 never; InitaliseTrailerPosition 0x1A8220 does not check its lists are full.
6. PoolCarUpdate 0x120F30 works out the impulse between truck and trailer and does not use it. HitAllSides 0x127180 uses -1 where its fractions run from 0 to 1. Select 0x121B50: with one gear the engine speed becomes the wheel radius.
7. UpdateRacePosition 0x18E890: a local player in last place never becomes localSlot. PartProbeExtents 0x131780 and DrawHulls 0x1170B0 are marked (sic) in the code.

## Unclear

`CRoadNode::m_02`; `m_4AC0`, `m_4AC8`, `m_3A70`; the kinds in `g_collideKind`; what award 0xCF shows (award numbers are not text numbers); who reads `m_aheadOfPlayer`; part state 4 (0x115FC0 turns 3 into it).
