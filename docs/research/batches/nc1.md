# nc1: the list of renames and the tool that applies them

`config/name_renames.csv`: 873 rows (1: 269 classes, 2: 128 wrong names, 3: 455 functions, globals and constants, 4: 21 for the hand).
31 are "likely", the others "sure". `tools/applynames.py` (tests: `tools/test_applynames.py`, 23) applies a batch.

## Applying
    python tools/applynames.py --batch 1            # dry run; then --apply; then 2, then 3, each ONCE (some names are exchanged)
Order matters. `--safe` leaves out the .bss names below, `--docs` also rewrites the docs. Paths and `#include`s stay: files are
renamed by `tools/renamefiles.py`, before or after. `--apply` of batch 1 adds its `C_vt_` classes to `config/class_renames.csv`
(mvplink finds the vtables there); `vtables.csv` keeps its `placeholder_name`. The columns of trailing comments are not realigned.

## Proof (scratch copy, deleted)
- Batch 1 on five files: 60, 47, 11, 21 and 15 functions, all matched before and after. Then the whole tree: 4253 of 4253.
- Batches 2 and 3 on top: 4253 of 4253, EA 433 of 433. The missing one (0x15B170) had its annotation above a struct in the copied
  source; with the file as it is now it matches: 4254 of 4254.
- Not built: a whole-program link, the port. Do both after applying; the harness does not see the order of data.

## Order risk (column `order_risk`)
- `.bss` sorts by a hash of the plain name: g_boostTexture, g_debugVertCountB, kBoostUV (batch 2), g_score4A1E2C (batch 3) move to
  another bucket. Leave them out with `--safe` unless a link shows the order holds.
- "file has a do not rename block": the constant is in such a file; look whether it is in the block itself.

## Where the names come from
State and sound ids are 12-letter strings in base 40: 0x94413FC035B0F871 = MFS_MAINMENU, 0x93CB4D00AA95607F = MCMASTIDLE__. So
`g_saveFlow` is the memory card MASTER and `g_saveFlowMaster` the SLAVE. Our functions stand in the order of the PS2 prototype's
source, which names whole blocks (CB3StageLogic = our CB3GameMode). Score tunables have the game's own labels (0x190430).
## By hand
- Batch 4 (`--batch 4` prints it): names that unrelated classes share, e.g. `CTrafficCar::behind` / `ahead` (exchanged),
  `CMenuItem::enabled` (true = locked), `progress.boost` (the car's condition), `RenderWater`, `CRoadSeg::Point`.
- `DoRelease` (0xE3980, 0xED140, 0xCCC90) is the body of the virtual `Release` under a second name; joining them is a code change.
- `ExtrasList().Close()` opens the page. 0xB95B0 `C_vt_003AB478::Init` belongs to CB3BackgroundComponent. Parameters: EF170 centreX
  is centreY; C3370 startInState3 means "skip the preface"; `fromMain` goes with `m_fromPause`.
## Not renamed (guesses or not settled)
C_vt_003ABE94 (waits for a button, never opened), C_vt_003ABFFC (empty), C_vt_003A9AEC (part of the car statistics); g_laneValues
(crash values of the traffic vehicles?), g_aiRiskScale, GetCoverValue (a distance?), GetFreeSpace (a time?).
