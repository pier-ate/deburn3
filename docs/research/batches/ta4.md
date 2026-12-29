# ta4: review of the vehicle, world, render, physics and HUD files that waited for the renames

40 files read whole and recorded (`build/coord/reviews_ta4.json`); `src/track/roaddebugconst.cpp` by a FIRST reader, the others by a second.
Only comments changed, and one local (`carmodel.cpp`: `blurFile`, a level of detail, is now `lod`; 5/5 match).

## Not recorded

The files that `build/rn4/ready.py` lists as waiting: `fx/effectsmanager.*`, `fxtypes.h`, `partfx.h`, `entitytable.*`, `snapshotbuffer.h`,
`vehiclesim.h`, `texanim.h`, `partdamage.cpp`. They were read only where a recorded file depends on them.

## False or stale comments corrected

- `environment.cpp`: the sky is shifted while the player looks back (`CAMVIEW_LOOK_BACK`) or in camera state 3, not "in states 3 and 4 of the flow".
- `envlight.h`: the sun keys are azimuth and elevation, no ambient light; `UpdateSunByPlace` turns the sun and picks no tint.
- `entitymgr.cpp`: `WorldSectionAt` searches round the racer's block, not the camera's.
- `staticworld.h`: `CSceneryMesh` is a mesh, no texture slot; `CStaticWorld` and `SStreamIndex` are one block seen twice.
- `trafficnode.h`: `UpdateLaneLink` decides whether a turn is taken; only nine of `CBlockOutlines::ids` are ids.
- `trafficdraw.cpp`: near and far of the level-of-detail distances were the wrong way round.
- `hudscore.cpp`: the boost hint belongs to the events for beginners, not to bonus events.
- `vehiclephysics.cpp`: what the bare indices of `CopyTuning` are.
- Remarks about names that have since been changed: `graphicsmgr.h`, `worldstream.h`, `physicsdebug.h`, `trackmesh.cpp`, `trails.h`, `lensflare.cpp`,
  `playercar.h`, `entitytypes.h`.

## Wrong outside these files (not changed)

- `src/world/vehiclefire.cpp` 2 and 17: `g_effectsManager.streaks` is now `particleTypes`.
- `src/game/gameobj.cpp` 1421: the comment has the order of `m_trafficLodNear` and `m_trafficLodFar` wrong.
- `include/hud/hudscore.h` 41 and `src/hud/buttonprompt.cpp` 1: "bonus event" is an event for beginners (`IsBeginnerEvent`).

## Names wished

- `CB3HUDScore::m_bonus` and `m_bonusEvent` of the IMPACT TIME prompt: `m_beginnerEvent`.
- `CStaticWorld` `data44`, `data48`, `tablesA`, `tablesB`, `numTables`, `data58`: as in `SStreamIndex` (`m_propKinds`, `m_propMatrices`, `m_propCounts`,
  `m_propLists`, `m_numSections`, `m_sections`).
- `CEnvHeader` `v00` .. `v70`: as in `CEnvironment`.
- `g_vsDeclFlareA`/`B`, `g_vsFlareACode`/`BCode`: the sun's test and the sun. These are data; a rename needs the final link.
- `CEventMarkers`: `CPickupMarker::Update` and `CRampMarker::Update` draw.

## Possible mistakes of the game

None that `original-bugs.md` does not have already.

## Checks

`commentcheck.py`: no other code in these files but the local in `carmodel.cpp`, no address gone. No full link, nothing committed.
