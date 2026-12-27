# mn2: names for vehicle, physics, traffic, race, ai, world, track

List: `build/names/mn2.csv` (1241 rows, 828 `sure`, 413 `likely`; made by `build/names/mn2_gen.py`, checked by `mn2_check.py`; nothing built).
- Members: 1136 rows, for about 1150 of the 1932 members named by offset; 783 are left. The views of one object (car, wheel, damage, racer, AI planner, received controls) get the same name at the same offset.
- Methods 78, functions 26, global 1. The other address-named globals are in other folders' headers or have no reader I could explain.
- For applynames.py: `CFlowTimer::Start` and two helpers in crashcamera.cpp have parameters called `i170`, `i174`, `f168`, `i180`, like the members. `SetUpCollisionBools` and `UpdateOutOfRange` have a row for the base class only.
- CB3SingleChallenge, CB3ChampionshipChallenge and CB3TurnBasedCrashChallenge have rows of their own: they do not derive from `CTask` (gamemodes/task.h), whose slots must get the same names.

## Wrong names that exist (not in the list)
- `prevMatrix*` at car +0x70 (SCarBody, CCollisionBody, CCollisionPair, CHullPairBlock) is the inverse of the world matrix (Integrate 0x109560). `m_world` at car +0x10 is the inverse inertia in body space.
- SCarDamage +0x49C `heat` is the height above the ground (0x122830). SCarDefinition +0x54 is the speed; its comment says age.
- SCarWheel: +0x00 `contact` and +0x10 `pos` are swapped, +0x30 `prevContact` is the last position, +0x5C `speedRatio` is the spin rate.
- trafficcars.cpp SRacerView `active` and `m_muteAudio` in vehicleaudioai.cpp are racer +0x18FA, "crashing". CAIPlanner +0x1B4 `m_state` is the owning racer.
- CAIProfileEntry / CAITargetSpeedEntry `m_speed` is the length of the sector. CTrafficPath +0x47 has a wrong comment: it is the path's own index.

## Wrong types and overlaps
- CB3AIDriver +0x7C0 / +0x8C0 are float[8][8], +0xA1C is a racer pointer. CB3AIAvoidance +0x4AD / +0x4AE are channel numbers, not bool. CTrafficCar +0x38 is a CDistanceTable pointer.
- CGearbox +0x38 and SCarDamage +0x1010 are floats; CB3VehiclePhysics +0xCA0 / +0xCB0 are four floats each (attach height, damping, force, length of the springs), not pointers.
- SCarDamage `m_1030[4]` is four flags: airborne, boosting, powersliding, boost start. CWorldStream +0x1C4 / +0x1C8 are SStreamBlock pointers. CEnvSlot +0x0C (in padding) is a texture, +0x04 a float.
- CCarSnapshot (carview.h) is the tuning copy at car +0x1360 with mixed types; use CVehicleTuning's names from +0x130 on.

## Raw offsets that should become members (`*(float *)((char *)p + 0x..)`)
- Racer: +0x18FA bool crashing, +0x1970 CgsID, +0x19BC slot, +0x179C int drive stage, +0x1350 float start time, +0x16C8 int lives left (roadrage.cpp, eliminator.cpp), +0x10DC float time.
- Car: +0x1D0 / +0x1E0 CVec4 box, +0x1F0 float mass, +0x1360..+0x13F0 tuning copy, +0x1400..+0x1424 controls, +0x1520 float drive force, +0x152C float invulnerable time, +0x1350..+0x1354 contact flags.
- Damage: +0x49C, +0x101B, +0x1028..+0x1033. Planner: +0x1D4 segment, +0x1DC / +0x1E0 float distances, +0x298 float corner radius. Flow entry: +0x50 / +0x54 (`FLOWENT_F`).
- CB3TrafficSystem +0x363B2..+0x363BE (`TW_AT`), CB3PlayerCameraManager +0xC2C, +0xC38, +0xC45, CEnvironment +0x80, +0x140, +0x144, +0x148.

## Still unknown
Car +0x116B, +0x116C, +0x211, +0x1434, +0x2429; CB3TrafficVehicle +0xC9, +0x12C, +0x13C, +0x168, +0x16C, +0x171; most of CDebugDisplay, CCarStateBlock, CReplayTimers and CManifoldWork; SFxSteamKind / SFxSparkKind +0x08..+0x14 (the three readers use them differently).
