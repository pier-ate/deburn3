# ud2: round 7, the entity table and what goes with it

Comments only; `commentcheck.py`: 0 files with other code. Nothing was built. Evidence: `build/coord/second_ud2.json` (14 files, and `cardamage.h`).

| File | Verdict | Correction and proof |
|---|---|---|
| `src/vehicle/entitytable.cpp` | FIXED, **FIRST whole reading** | wrecks are damaged by any touch with the world, not only a wall: `BodyContactStep` ends with `m_contactKind = 1` for both (playercarphysics.cpp:254); the impulse of 0x10A490 is for carA (:1010); a hit on traffic is also a bounce when no crash is allowed or the car is safe from traffic; the narrow blast is the crashbreaker pickup's (crashpickups.cpp:206); value 4, not "bit 2", of `m_collisionOff`; `SlotIsCar` is `IsBody`; two dead arms in `CrashTrafficBody` |
| `entitytable.h` | FIXED | `index` also for racers' cars; `target` is `CLooseBodyPart::m_ownerCar` (+0x2B0) |
| `vehiclesim.h` | FIXED | `WorldSectionAt` gives a place in the stream's ring, not a section number (entitymgr.cpp, 0x1AD4A0) |
| `snapshotbuffer.h` | FIXED | what `sessionId` holds |
| `gamemode.h` | FIXED | the parameters of `UpdateLaunch` |
| `onlinemodeglobals.h` | FIXED | `g_firstPlayerCar` and `g_firstNetworkCar` are the entity table's cars, not `SEntityLayout`'s racers; a network car takes 0x1560 bytes, not 0x1AB0 (that is the racer; the mistake came from tb6.md); `CPlayerKey` begins with the name |
| `intersection.h`, `.cpp` | FIXED | comments with the old names `box->a`, `box->b` in `SphereBoxClass` |
| `hudscore.cpp` | FIXED | a line of 150 characters |
| `gearbox.h`, `playercarphysics.cpp`, `rigidbody.cpp`, `discerror.cpp`, `gameobj.cpp` | HOLDS | |
| `include/physics/cardamage.h` (not on my list) | FIXED | `wreckOnWall` repeated the claim about the wall; its record needs the new fingerprint |

Of the files recorded before (gearbox, playercarphysics, rigidbody, gameobj, intersection, hudscore) I read the changes and the code round them, not the whole file again.

## Wishes, for later

- `SlotIsCar`, `SlotIsPlain` -> `SlotIsBody`, `SlotIsCar`; `CrashedPairCall`, `CrashedPairHulls`, `CrashedHullTest` are about a car and a prop; `CCarObject::target` -> `ownerCar`; `wreckOnWall` -> `wreckOnWorld`; `UpdateLaunch(a, b)` -> `waitForAccept`, `showInfo`.
- `CBodyFields::m_streamSection` (carfields.h) is the same ring place as the result of `WorldSectionAt`; its comment says "section".

## Possible mistakes of the original, read in the code only

- `UpdateEntityPhysics` 0x110AF0: `active[256]` has no limit, while the table has 1224 slots; more than 256 boxes open along x at once would write past it. Not shown to happen.
- `ResetEntityTable` 0x110420 clears 6 of the 16 bytes of each near list. Harmless: the counts are cleared.
