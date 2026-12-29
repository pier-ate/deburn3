# Car physics records: canonical layouts (esc42)

Physics and vehicle batches kept returning 0 matches because the remaining functions (physics/partdamage, corona,
surfaces, playercarrumble) need records that were known only through about 30 per-function "view"
structs. `include/physics/cardamage.h` lays them out once. `partfx.h` and `effectsmanager.h` include it, so every
physics TU sees it. Offsets come from three sources:

- the existing views;
- a register-tag scanner over the original's disassembly. It tracks `this`+0x10/0x14/0x18 and
  car+0xCC0/0xCC4 chains through registers and stack spills (`build/agent_esc42/fieldscan.py`, presets
  `partfx` and `car`);
- the pseudo-C of the reset function 0x12FEE0, which writes almost every field.

## The object graph

The key evidence is in two callers of 0x12FEE0:

- At 0x125C37..0x125C4A the code loads car+0xCC4 (damage) and car+0xCC0 (definition), pushes both, and
  calls 0x12FEE0 with EAX = damage + 0x300.
- 0x18DDB6 does the same with a stack-built car: damage at frame+0x90 and the effects object at frame+0x390.

So the part-effects object is embedded in the damage block, and its +0x14 points back at that block.

| struct | where | size | evidence (VAs) |
|---|---|---|---|
| `CVehicle` (vehicle/vehiclesim.h) | the car (also CPlayerCar, CCarEntity, CCollisionBody) | >= 0x1584 (only physics fields) | car-chain scan over all decomp; 0x10A9D0 (+0x70/+0x204/+0x208), 0x1066A0 (VelocityAt), corona views |
| `SCarDefinition` | car+0xCC0, SCarPartFx+0x10 | >= 0x60 | 0x181610, 0x181780, 0x186D50 (matrix rows), 0x11C720 (+0x54) |
| `SCarPartModel` | definition+0x40, SCarPartFx+0x18 | >= 0x16B8 | 0x12FEE0 (copies +0xB80..+0xD00 and +0xD00..+0xE80 into damage +0x000 and +0x180), 0x128C30/0x12AD60 (anchors, scales), 0x12B280 (+0xAC4), 0x12B590/0x126D40 (+0xADC bytes, +0xAFC floats), 0x130B40 (+0xE80/+0xE90), 0x181610/0x181780 (+0x168C/+0x1690, +0x16B6/+0x16B7) |
| `SCarDamage` | car+0xCC4, SCarPartFx+0x14 | >= 0x1034 | 0x12FEE0 (reset loops: 6 wheels at +0x4AC/+0x4B8/+0xF78, parts at +0x4B2/+0xF90, matrices at +0x500/+0x700/+0x900/+0xC00, random fills +0xFA8/+0xFC0/+0xFD8), 0x122830 (+0x490..+0x1024), 0x11C720 (+0x1028..+0x1033), 0x10E610 (+0x1000..+0x1016) |
| `SCarPartFx` | damage+0x300 | 0x190 (checked) | 0x12FEE0 writes +0x00..+0x18C; damage's next field is at +0x490; hits at +0x80 (0x12F9B0) |
| `CWheelRec` (vehicle/carfields.h) | car+0x820, stride 0xC0, 6 | 0xC0 | 0x1807C0 (`lea ebx,[ecx+eax+0x820]`, the fx record), car-scan `lea` at +0x820; loops at +0x870 point at `&radius` |
| `CSlotContact` (vehicle/entitycontacts.h) | contact between two entity slots | >= 0x30 | 0x1135E0 (point/normal/depth/hit through the same pointer), 0x113890 (+0x24/+0x28) |

### Notes and open questions

- **Part counts.** `partType` (+0xAC4) has 6 ints: +0xADC is a byte array, indexed per part by 0x12B590 and
  0x126D40, and 0x12FEE0's reset loops run 6 times. Several views still size arrays at 7
  (`PARTFX_NUM_PARTS`, `partFlags[7]` at +0x101C).
- **Model +0x250..+0x570 is unresolved.** 0x12FEE0 copies rows from model +0x270 + k*0x40 into damage
  +0xC00. That overlaps `anchors[7]`, which ends at +0x290.
- **Box corners of 0x130C80.** `SPartBoxCorners` +0x720..+0x870 are rows of `SCarDamage::partInput[0..5]`.
  For example, +0x7F0 is `partInput[3]` row 3, the part's position. `SPartBoxState` is `SCarPartModel`:
  +0xA4/+0x164/+0x224/+0x264 are `anchors[0/3/6/7].b.y`, and +0xA70/+0xA7C are `partScale[0]` and `[3]`.
- **Wheel base.** `CPlayerWheel` / `CWheelState` / `CWheelFlags` (playercar.h, vehiclesim.h, carview.h)
  start at +0x870, so their +N is `SCarWheel` +0x50+N:
  - `m_0C` is `speedRatio`, `m_28` is `mode`, `m_60` is `surface`, `m_63` is `onGround`;
  - `CTrafficWheel` at +0x894 is `audioParam` (+0x74).
- **CCollisionPair duplicate.** The two "CCollisionPair" structs were different objects:
  - `collisionhull.h`'s is the 0x210-byte hull-pair work block that SetupPair 0x10A9D0 fills. It keeps
    its name, which also keeps the `/alternatename` in entitytable.cpp valid.
  - `entitycontacts.h`'s is the slot contact record. esc42 renamed it `CSlotContact` and laid it out (the
    `CHitResult` fields plus a/b).
  - The two headers now coexist in one TU. playercarphysics.cpp's `#define CCollisionPair` workaround is
    removed.

## View merge map

Done for the rows of physics/partfx.h, gamemodes/carparts.h and fx/effectsmanager.h: only the right-hand classes are left there.
`SCarBody` in the table is now `CVehicle` (its members at +0x290..+0x2BB were those of a loose part, `CLooseBodyPart`), and
`SCarWheel` is `CWheelRec`.

| view | header | canonical |
|---|---|---|
| CPartFx, CPartDyn, CPartFxEnd, CPartBoxProbe, CPartProbe, CPartHull(+4) | physics/partfx.h | SCarPartFx (methods should move to one class) |
| CPartEffects | gamemodes/carparts.h | SCarPartFx |
| SPartPose, SPartPoseDyn, SPartPoseFx, SPartBoxCorners | physics/partfx.h | SCarDamage |
| SPartModel, SPartModelDyn, SPartModelFx, SPartBoxState, SPartSrc, SPartAnchors, SPartMeshVerts? | physics/partfx.h | SCarPartModel (SPartMeshVerts is the mesh, not the model) |
| SPartOwner, SPartAnchorOwner | physics/partfx.h | SCarDefinition |
| CCarDef, CPartLayout, CCarDamage | gamemodes/carparts.h | SCarDefinition, SCarPartModel, SCarDamage |
| CCarDamageView, CWheelFlags | traffic/carview.h | SCarDamage, SCarWheel(+0x50) |
| SFxDamage, SFxFireDmg, SFxSteamDmg, SFxFlashDmg, SFxImpDmg | fx/effectsmanager.h | SCarDamage |
| SFxGlowDef, SFxSteamPts, SFxFirePts | fx/effectsmanager.h | SCarPartModel (`pointLists[12]`, `pointCounts[12]`) |
| SFxMatCar, SFxSteamDef, SFxFireDef, SFxFlashDef, SFxImpDef, SFxTrailOwner | fx/effectsmanager.h | SCarDefinition |
| SFxCar, SFxHitCar, SFxCrashCar, SFxCrashCarEx, SFxPlaceCar, SFxImpCar, SFxFlashCar, SFxTrailCar, SFxUpdCar, SFxRumbleCar | fx/effectsmanager.h | SCarBody |
| SFxWheelRec | src/fx/effectsmanager.cpp | SCarWheel |
| CPlayerWheel, CCarFields (partly), CWheelState, CVehicle (partly), CCollisionBody, CTrafficAudioCar | vehicle/playercar.h, vehiclesim.h, collisionhull.h, audio/vehicleaudiomgr.h | SCarWheel(+0x50), SCarBody |

Converting a view is safe only if the TU's matches stay the same. Changing struct types does not change
codegen by itself, but a mangled name in a `FUNCTION:` annotation changes when a signature type is
renamed (e.g. `?FxWheelEffect@@YGXPAUCB3EffectsManager@@PAUSFxCrashCar@@...`). Re-run `progress.py` on the TU
and fix those annotations.

## Tooling

`build/agent_esc42/fieldscan.py <decomp glob> partfx|car` prints, per tag, every offset accessed, with
size, mnemonic and function VAs. The tags are ROOT/DEF/DMG/MODEL for `partfx`, and CAR/DEF/DMG/MODEL for
`car`. Roots are found heuristically, so check unexpected entries in the disassembly. For example,
0x1314D0's ROOT +0x18/+0x19 is a `SPartMesh`, not the effects object. It would be worth promoting to
`tools/`.
