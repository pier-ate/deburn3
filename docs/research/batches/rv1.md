# rv1: readability review of vehicle, physics, traffic

73 files in the area. 29 reviewed (`build/coord/reviews_rv1.json`), about 20 more read, the rest not read. Code changed in two
files only (`trafficwreck.cpp`: parameter names, 13/13; `aicarphysics.cpp`: layout of a struct, 19/19); everything else is
comments. No full link was run.

## Read, not recorded

| File | What it needs |
|---|---|
| `netsnapshot.h/.cpp` | comments corrected; members `f60`..`f74`, `end`, `racerFlag` and the file name still mislead |
| `playercar.h`, `networkcarphysics.cpp` | comments corrected; the two update flags need other names |
| `aicarphysics.cpp` | members of `CNearResult` (now explained at the struct) need words |
| `vehiclephysics.cpp` | `CopyTuning` copies by raw dword numbers (`d[0x4D8] = s[0x4C]`) |
| `carstate.h` | members by offset; a second view of `SCarPartFx` / `SCarDamage` |
| `carfields.h`, `vehiclesim.h`, `carentity.h`, `trafficcar.h`, `vehiclebank.h`, `looseobjects.h`, `debugdisplay.h` | not every member compared with its readers |
| `carbody.cpp` | `m_68`, `m_BC`, `m_1170` are unexplained; one macro line of 284 characters |
| `wreckparts.cpp` | the friction curve in `UpdateCrashSteering` (`c2`, `c3`, `steep`, `mc`) is not explained |
| `vtcar.cpp`, `modelbase.cpp`, `networkcar.cpp` | the claims about other files not checked |

## Wishes for renames

| Where | Old | New | Why |
|---|---|---|---|
| `CPlayerInput` +0x1A23, `SNetRaceRec` | `m_shortUpdate` | `m_timedUpdate` | a full message that waited for its time (0x101120) |
| `CPlayerInput` +0x1A94, `SNetRaceRec` | `m_fullUpdate` | `m_predictUpdate` | used at once, run on by its age (0x1012B0) |
| `CSnapHeader` +0x58, `CRacer` +0x69 | `racerFlag`, `snapFlag` | `colours`, `colour` | gameobj.cpp 1385, onlinemode.cpp 889 |
| `CSnapshotBuffer` +0x60..+0x77 | `f60`, `base`, `end`, ... | one `CMemStream` | every user casts `&f60` to it |
| `CNearResult` (0x105FC0) | `a b x y z` | `nearShare resistShare fullPhysics mayHit mayCrash` | |
| `CCarView` +0x130 | `m_force[4]` | `m_pushOut` | as in `carfields.h` |
| `SCarTable` slot 5 | `idle` | `outsideStream` | what the function tests |
| 0x120EC0 | `CopySnapshot` | `CopyCarDefinition` | has nothing to do with `g_snapshot` |

## False claims corrected

- The "race snapshot exchanged by the consoles" is the recording of the player's controls for the replay; only online crash turns send it.
- The packed controls are not the network's; the race uses the rounded values so that the replay is exact.
- Slot 5 of the car tables does not decide the update; the crash analysis asks it.
- Network cars: the two kinds of update are both complete.
- Tags: `g_flowCarTags` holds traffic wrecks only; the Road Rage place leaves out pursuers.
- AI cars on the grid: the engine speed only rises. `carbody.cpp`: fields are no longer reached by offset.
- Outside the area, not changed: `stagelogic.h` 110 (slot 11 is the style of the tags, not a ranking), `racers.h` `snapFlag`, `snapshotin.h`.

## Possible mistakes of the original

0x1170B0 draws every triangle from the first three points; 0x131780 sets all four heights from the first; 0x127180 uses -1 for
a corner that is 0; 0x1156B0 compares an entry with itself; 0x107950 leaves the first corner out of the lowest/highest corner;
0x121B50 returns the wheel radius as the engine speed for one gear; 0x104E20 counts `g_slotValue` down, then overwrites it;
0x105FC0 first reads a distance that is never written; 0x18BF70 never draws the start markers.
