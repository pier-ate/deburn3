# wn3: the list of better names (wn2) applied

`wn2.md` gives the evidence of each name. Before and after: 4254 of 4254 functions match, EA 433 of 433. No final link and no build of
the PC version were made; the port's uses were renamed without compiling them.

## Merged instead of renamed (all matched at the first form)
- `g_trafficFrozenFlag` -> `g_crashSceneActive`, `g_trafficFrozen2` -> `g_onlineStage`. `g_trafficFrozenView` is another variable and stays.
- `CScreenFade`, `SModeTimer`, `SFxTimer` -> `CScreenFlash` (new `include/fx/screenflash.h`): all three uses are a flash over the screen.
  The struct `CScreenFade` in `harness/frontend/flow/training.drv.cpp` is an unrelated stand-in and stays.
- `CShaderLighting` -> `CFrustumPlanes`; `CLightRig` -> `CCameraPlanes` with `GetFrustumPlanes`; `SColour4` -> `SPlane`.
- `CReloc*` -> `CB3ProgressionDataStruct`, `CChallengeSet`, `CChallengeGroup` of `assets/vehicledb.h`; `include/camera/relocdata.h` is gone.
- `CRacerTags` -> `CB3CrashScore`; `SRoadPtPair`, `CRoadEdgePoints`, `SSweepPtPair` -> `CAILaneLink`.
- `CListState`, `CListState6`, `CListItem`, `CListFooter`, `CListRow` -> `CFeGrid`, `CFeGridMetric`, `CFeGridCell` in the statistics page.
- `EngineListenerResponse` takes a `CVehicleSoundBank *`; the road node's tables hold `CLaneLimits`, which got its `count`.

## Renamed
- 32 classes, functions, globals and constants (applynames.py), 37 members and methods (renamemembers.py), 13 rows of files = 38 files
  (renamefiles.py; the rows are in `config/file_renames.csv`), `fwd` and `up` of `LookAt` and `MakeMatrix` exchanged by hand.
- Also four helper names that held an old name (`PortInstancedMeshSetupXbox`, two `CheckSize_`, one harness caller).

## Skipped
- Nothing for a wrong name. 37 rows of the list were replaced by the merges above or done with them by hand.
- `krLightVolumeScale` and its neighbour in trackmesh.cpp keep their names: names of constants decide their order.

## To watch in the full link
- .bss and .data order: `g_instancedMesh` 0x549E50, `s_genderTexts`, `g_joinGameCarClassTexts` 0x3938C4.
- Files whose types changed: online/playerstats, audio/engineslew, cg1/movie/viewfrustum, game/gameobj, ai/aiplanner, ai/ailane,
  world/trafficmodels. FUNCTION symbols changed: 0x17E2F0, 0x18E890, 0x393C0, 0x3A3C0, 0x1014F0.
- datacheck: the same 1132 rows; one (LOW, 0x38D10) names another neighbour of ours, `g_blurPassResource` for `g_lightVolume`.
