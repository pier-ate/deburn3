# tb6: second reading of ta6, and the 18 files that wait

Comments only. `commentcheck.py`: 0 files with other code. `rwmatch.py rwaconvert.c`: 28 of 28. Evidence: `build/coord/second_tb6.json`.

| File | Verdict | Correction and proof |
|---|---|---|
| `rwaconvert.c` | FIXED | added: the second part of `ConvertDepthAndRate` never runs (no table row with it has `rwaCONVERTERFLAGRESAMPLES`) |
| `rwauuid.h` | FIXED | the list of headers left out `rwaxboxwave.h` (`rwaUUIDXboxWaveClass`) |
| `include/rw/rwcore.h` | FIXED | users of the raster functions (`viewsetup.cpp:191`, `:382`); `RwXbFlushRenderStates` sends texture stage states too (`xbcache.c:30-72`); the value of the `RwCameraSetFrame` macro means nothing (`batypehf.c`, 0x1E0900 is `void`) |
| `rwaconvert.h`, `rwavoiceid.h`, `rwaxboxwave.h` | HOLDS | |

Possible mistakes of the original, read in the code only: `ConvertDepthAndRate` would resample unconverted data if only the sign and the rate changed (never reached); `ConvertGameCube` keeps the first two samples of the last channel only; `_rwaConvertGetSizeAndOffset` returns unset data when there is no way between two formats; Int16 to UInt8 scales by 127/32768, so silence becomes 127.

## The 18 files that wait

I built the merges in a copy of the tree (now deleted) with `progress.py --no-map`; each file named "built" matched in full there. **That is evidence, not proof:** no full link, no whole-tree run, and `datacheck` was not compared with the state before. New symbol names can move data, so each needs both. `config/symbols.csv` needs the new names.

| View (files) | What frees it |
|---|---|
| CGearboxGears (`vehiclesim.h`) | **Merge, built** (playercarphysics 37/37). `CGearbox` is whole; `m_index` = `m_gear`, the rest has the same names. `Next`/`Prev` become `CGearbox::ShiftUp`/`ShiftDown`, still `extern inline`; calls `c->m_gearbox.ShiftUp()`; driver argument `CGearbox *`; line 2 of `gearbox.h` goes. |
| SSortRecord (`posteventpage.h`) | **Merge, built** (lapboard 5/5, posteventpage 19/19). `CompareSortRecords(const SOnlineBoardRow *, ..)`; `m_valid` = `m_used`, `m_key` = `m_time`; forward declaration in the header. |
| SFilmMenu (`filmmenu.cpp`) | **Merge, built** (filmmenu 2/2, films 1/1, yesno 1/1). `CB3MyBurnoutExtrasPage` is whole; its `Item` becomes `CMenuItem` (`locked` = `disabled`), `m_start` = `(unsigned short)m_result`. New name in the FUNCTION line of 0x7B970, two drivers. |
| CBuddyList (`networkheadset.h`, `friendslist.cpp`) | **Merge, built** (buddypresence 2/2, friendslist 32/32, networkheadset 8/8, networkplayer 59/59, buddyclient 23/23). `CBuddyClient` is whole (`m_buddyApi` = `m_ref`, +0x118). Move both methods and the declarations of `BuddyGetPresence`, `BuddyRosterIsSameProduct` (with `BuddyRosterT *`) to `buddyclient.h`; `buddypresence.cpp` includes that; `BUDDY_ERR_NOT_FOUND` = `ONLINEERROR_NOT_FOUND`; delete both copies of the class. |
| CHull twice (`entitytable.cpp`) | **Merge, built** (36/36). `CHullPairBlock` = `CCollisionPair`: `hasDrift` = `touching`, `normal` = `contactNormal`, `point` = `contactPoint`. Include `collisionhull.h` in its place; the two calls go straight to `GenerateContacts`. |
| CHull twice (`entitytable.h`) | Comment at `CDebugShape`: "The start of a CHull (vehicle/collisionhull.h): its planes and corners. Not only for the debug drawing: GetShape gives it to the collision test. It stays a type of its own because assets/hull.h and vehicle/collisionhull.h both define a CHull and debugdisplay.cpp includes the first." |
| effects (`effectsmanager.h`, `.cpp`) | **Merge, built** (effectsmanager 54/54, trackaudio 48/48). `SFxHitSrc` and `SFxHitSrcB` = `CCollidingPair` with two new members, `m_hit` +0x2C and `m_racerContact` +0x2D; `dist` = `m_impulse`, `kindA`/`kindB` = `m_a->m_type`/`m_b->m_type`; two FUNCTION lines. `SFxHitEnt` is named as a `CEntitySlot` already and can stay. |
| effects (`partfx.h`, `partdamage.cpp`) | **Merge, built** (partdamage 56/56, partfit 2/2). `SPartMesh` gets `CVec4 *verts` at +0x08 and `normals` without `const`; `SPartMeshVerts` and `SPartRefitHull` go (`planes` = `normals`, `numVerts` = `vertCount`, `numTris` = `triCount`); FUNCTION line 0x1314D0. Comment at `SPartMesh`: "The car's CHull (vehicle/collisionhull.h) with its triangles and bones." |
| effects (`fxtypes.h`) | Comment at `SFxCar`: "The car (CVehicle, vehicle/vehiclesim.h; for traffic CB3TrafficVehicle) with only the members that the crash effects read, at the same offsets. Which of them exist depends on the kind of car." No merge tried: one view covers two classes. |
| RwCameraSetup (`discerror.cpp`) | A wrong name for RenderWare's `RwCameraShowRaster`. **Rename, built** in `src` (discerror 3/3, gameobj 53/53), but `port/rw/names.cpp:106` and `port/src/game/gameobj.cpp:24` hang on the old name (the PC's in-between frames), so the port must change with it. Until then, comment: "RenderWare's RwCameraShowRaster: shows the finished picture. This name and these types stay because the PC version replaces the function under them (port/rw/names.cpp)." |
| CRacerSlot (`gamemode.h`) | Comment: "A slot of a racer's car: the same table as g_playerSlots (vehicle/carentity.h) and g_slotCars (audio/sound3d.h). Here the car is only an object with its four virtual functions, because the game modes call StopCrashing through the table." A merge into `CRacerSlotRec` with a cast looks possible; not built. |
| CPlayerCarView (`onlinemodeglobals.h`) | Comment: "A car (CPlayerCar, vehicle/playercar.h) of which the network code reads three members. Both globals have this type, but a network car takes 0x1AB0 bytes, not 0x4AD0: do not index g_firstNetworkCar." (Its one use has index 0: `onlinecrash.cpp:205`.) |
| CFeTallyObj (`fetally.h`) | Comment: "The whole object; CFeTally (frontend/crashtally.h) is the same place as bytes. Its last 12 bytes are already CB3AftermathComponent::m_root and m_rowNodes, so the component cannot hold it as a member without giving up those two." |
| CTexAnim (`texanim.h`) | Ready as it is: the comment names `CStaticInstance` and maps the members. Add the way back at `CStaticInstance`: "CTexAnim (world/texanim.h) is the same record for a material whose texture changes." |
| CSnapshotBuffer (`snapshotbuffer.h`) | Rename `f60`, `f70`, `f74` to `m_error`, `m_size`, `m_align` (`cg1/memstream.h`) with `renamemembers.py`. The comments say it already, so nobody is misled: ready without it. |

One comment is false whatever is done: `entitycontacts.h`, `CSlotContact::pad2D`, says "no reader found". `FxHitCars` (0x183EF0) reads +0x2D: 1 makes smoke instead of debris, 2 more debris. It should say "read by FxHitCars (fx/effectsmanager.cpp)".
