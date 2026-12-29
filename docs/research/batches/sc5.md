# sc5: second reading of sb5 (render, vehicle, fx), first reading of the damage and network files

Evidence: `build/coord/second_sc5.json` (15 files), `build/coord/reviews_sc5.json` (4 files). Only comments changed; `commentcheck.py` shows no CODE row for these files. No full link, no run of the game.

## Second reading: HOLDS 14, FIXED 1, OPEN 0

FIXED: `src/vehicle/debugdisplay.cpp:266`. The comment let modes 2 and 3 leave out the attribute bit 0x1000 too; only mode 1 tests it (:279, against :282). HOLDS: the other 14 files of sb5.

## The two possible mistakes: both CONFIRMED, rows for original-bugs.md

| Address | Part | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0x3E520 | Drawing | The bloom's threshold is always the constant 0.75 (0x3A55F8, at 0x3E529); the track's own "Threshold" (`TrackBloom/<track>.cfg`) is copied to the view and never read | On five tracks (V1) the bloom is not as set: less glows on EU_C1 (0.685), EU_C2 (0.725) and EU_C4 (0.65), more on AS_C1 (0.875) and EU_C3 (0.77); not looked at in the game | 2 |
| 0x3AAD0 (replaces the row) | Drawing | The sun's direction is multiplied with the turned axes component by component, so it is not turned (DrawMeshInstancesLit, 0x3AF14 to 0x3AF32) | Things beside the road that are lit (material type 9) and stand turned get light from a wrong side; the data has such things on 13 of 18 tracks; not looked at in the game | 2 |

Lit things / of them turned: AS_C1 336/276, AS_C2 146/92, AS_C3 15/11, AS_M1 328/267, EU_C2 23/23, EU_C3 204/199, EU_C4 139/131, EU_M1 21/21, EU_M2 380/361, EU_P1 145/139, EU_P2 205/200, US_M1 10/4, US_P2 4/4. None turned on EU_C1, US_C1, US_C2, US_C3, US_P1.

## sb5's rename wishes: AGREE to all

- **CCarFields::m_boost (+0x1530) -> m_crashTime: proven.** 0x1530 stands at eight places in the game: set to 0 at 0x11AB3A (a crash starts) and 0x11FD23 (reset), counted up by dt while m_crashed at 0x11BE87/0x11BE9C, read at 0x512C3, 0x118486, 0x1189AE, 0x118BF5 (time limits in a crash). For its comment: only a local player's car clears it at each crash; the others add up since the reset.
- Compared with writers and readers: NetClockSinceBaseInline -> PhysicsMonitorId; CHitResult -> CSlotContact; IsCar -> IsBody, IsPlainCar -> IsCar; pad2D[0] -> hitKind; DRIVESTAGE_OUT; CDebugVertex nx, ny, nz -> pad0C, u, v; crashdirector.cpp:164 CPlayerInput -> CNetPlayer; CrashStartPart -> ExplodeTrafficCall; m_trafficLodFar/Near exchanged (trafficdraw.cpp:364); m_ai and CRaceProgress::ai -> m_player / netPlayer, CRacerAI -> CNetPlayer (0x4D8C is m_dropped); m_hornFlash -> m_hornOn; SetViewTransforms -> EndReflectView; CDebugShape -> CHull (same +4, +8).
- By the comments only: CPlayerInput -> CNetCarState, m_blurTextures -> m_targetTextures.

## First reading

Recorded: texanim.cpp, eventhandlers.cpp (two stale comments), netmsgsnapshot.cpp, netmsgpeers.cpp. Not read: networkplayer.cpp and most of the rest of world and net. Not recorded:

| File | Corrected | Needs |
|---|---|---|
| partdamage.cpp, cardamage.h, partfx.h | g_boneMirror's partner is at the other end for bones 0, 3, 6, 7 (table {3,2,1,0,5,4,7,6}); the box's scale can move a point outwards; writers of carId; pairAngle; partRest[8..19]; HIT_WEIGHT_3 | "part" for a point -> point (PartMatrix, PartPos, MovePartClamped, SetPartMatrix, nearestPartA/B); part2Pos/part3Pos -> sidePlusRest/sideMinusRest; g_partAngleAxis0/2 by axis; PartBox6 -> RoofBox; SPartMesh, SPartMeshVerts, SPartRefitHull, SHullBlock, SPointArray are views of CHull |
| entitytable.cpp | LinkSlot: only the x list is sorted | the wishes above; CHullPairBlock is a view of CCollisionPair |
| carphyscallees.h | | dissolve: a list of registers and three declarations for crashdirector.h |
| sessionresults.cpp | | LobbyErrorTextId -> FriendsErrorTextId (its own comment says it is not the lobby's); m_9A54, m_48, m_30DCC |
| netsession.h, dirtysock_min.h | | m_state0, m_phase, m_30DCC; the file name "_min" |
| staticworld.h/.cpp | | CMaterial, CTexSlot, listsA-D, materialsA/B, tablesA/B |
| snapshothandlers.cpp (read in part) | | its second copies of CNetMsgNATData (-> CNetMsgPeers) and CNetMsgData into a header |

## Possible original mistakes (list only)

- 0x12ACEC BendRear3: gives the hit's strength, not the loudness, to the sound; a part across the rear may sound too loud or too soft. New, Readers 1.
- 0x130C80 GetHullPoints: tests the upper point of the -x side once with the direction of the +x edge (partdamage.cpp, commented there). Effect not known. New, Readers 1.
- 0x114910 (listed, Readers 1): read again, the search for a free place can reach 64 unchecked; may become 2.

Tool: `tools/vdbnames.py` works its CRC out with a logical shift, the game (0x1AF274) with an arithmetic one, so its "265 of 7,525 names" are chance hits; `game-architecture.md` (about line 260) repeats the number. `tools/research/subsys/vdbcheck.py` does it right.
