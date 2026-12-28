# wn8: the wrong names of tv7 to tv12, renamed

**Input:** `build/names2/tv7.csv` .. `tv12.csv`, merged by `build/wn8/merge.py`; what the reports passed on to other folders.

**Applied**

| Kind | Names | Places |
|---|---|---|
| members and methods | 249 | about 2,250 |
| functions, classes, enum constants, macros | 90 | 1,014 |
| .bss globals | 21 | 208 |
| constants and initialised globals | 129, and 41 in one file each | 627 |
| files (sources and headers) | 9 renames | |

Files: `frontend/screens/carviewer` -> `rewardscarpage`, `assets/vehicledb.h` -> `progressiondata.h`, `render/carvertexformat` -> `debugvertexformat`, `assets/skeldebug` -> `hulldebug`, `net/votecount` -> `redteamcount`, `frontend/render/metersprite` -> `medalpilesprite`, `online/statkeys` -> `lobbyerrorbox`.

**By hand:** `FreeExtra` / `NumRows` of CB3PassCodeComponent are CB3PageTextComponent's `RemoveBar` / `NumTextLines`; `CSkeleton` is `CHull` (`DrawDebug`); the grid types of sprites.cpp are those of `fegrid.h`; slots of `CLobbyIface`; the parameters of `CSprite::SetAngles`; comments that explained a wrong name.

**Conflicts, settled by the code:** `ArePlayersFinal`, `PlaysSameGame`, `kRoomBox*` (tv10) over the other list's names; `DrawBodyHulls`, because `DrawHulls` exists; `CSound3DParams::m_group` (wn7 had made it a priority). `CreateGame` / `ChangeGame`, `FirstLiveIn` / `Out` and the two distances of `SEmitterPlace` changed places in one pass.

**Skipped:** `g_blurSlot*` and `g_rsValueTab` are `g_rwXbStageState*` and `g_rwXbRenderState` (one address, two names): merging touches the driver's data. `SFeMeasureGrid` stays separate. `collisionhull.h` still declares `CHull` a second time.

**Mistakes of the original:** nine rows added to `original-bugs.md`: 0x14F690, 0x136610, 0x145F60, 0x137E20, 0x142690 / 0x1462B0, 0x146530, 0x149B30, 0x40B90, 0x1B36E0. DCD left out: nothing in the source reads it.

**Tools:** `tuscore.py` says which file did not build and ends with an error (`test_failed_build`); `harness.py` removes the old map then, so no old score is read.

**Pitfall:** `renamefiles.py` also changed mentions of `app/carviewer`, another file of the same name; put back by `identrename.py` and by hand. After a file rename, look for other files with the old base name.

**Constants and initialised globals:** list `build/wn8/order.csv`. Way back (dry run only, never applied): `applynames.py --batch 1 --csv build/wn8/order_back.csv --apply`, then `identrename.py build/wn8/order_back.map src include harness --apply`.

**Checks:** the whole tree: 4254 of 4254, EA 433 of 433, no ERROR or DRIFT. `datacheck.py --report`: 1,132 rows as before, the same functions and addresses; 68 rows name another neighbour or a new name. `datalayout.py --no-link`: no object changed its block. `gentables.py --check`, `test_findtargets`, `test_tuscore`, `test_renamefiles`, `test_applynames`, `test_renamemembers` pass. The PC port was renamed with the rest and not built. No full link.

**To watch in the full link**
- The 21 .bss globals: `g_2d*` (batch2d), `g_flare*`, `g_sunBlobTexture`, `s_trailCrashing` (lensflare), `g_carShine`, `g_debugDrawOn`, `g_modelDrawState`, `g_reflectionTune`, `g_carStatPos`. The layout tool leaves them to `placerun.py`.
- `krTakePitchTurnTime` (0x5A8558), a calculated constant; `hdrconsts.py` finds audiogame.cpp's order unchanged.
- `datalayout.py` calls `g_unread406250` / `406258` (lobbyerrorbox) OWNER only because it reads the file order of link i74, which has the old file names; the next link's order must have them again as `ok`.
- `FeDrawAnchoredRect`, `FeGridLinePos` (types of `fegrid.h`), `CHull::DrawDebug`, the two methods of CB3PageTextComponent, `CSprite::SetAngles`.
