# rn6: the names that the readers of round 8 wished for in other folders

**Input:** the wishes at the end of the reports va1 to va5. Each was looked up in the code first.

**Members** (`renamemembers.py`, 12 rows, 38 files)

| Was | Is | Why |
|---|---|---|
| `CB3HUDManager::layoutMode` | `numViews` | counts the players' views, 1 or 2; `hudLayout` is the layout |
| `CFeTallyObj::m_dict`, `m_layerA`, `m_layerB` | `m_pool`, `m_textLayer`, `m_iconLayer` | what `Init` is given and what is taken from them |
| `CB3OnlineLobbyState::ApplyResult` | `ApplyOptionsResult` | the answer of the page with the game's options |
| `SCarPartFx::hitKind`, `wreckOnWall` | `damageCause`, `wreckOnWorld` | holds an `EDamageCause`; set for the ground too |
| `SFxContactRec::m_stamp`, `CB3ChildBody::m_contactStamp` | `m_impulse`, `m_contactImpulse` | the bits of a float, how hard the contact was |
| `CStaticWorld::data10`, `pad0E` | `movingInstances`, `numMovingInstances` | the list and count that `CTexAnimSet` reads there |
| `CCarObject::target` | `ownerCar` | the car that a loose part came off |

Parameters by hand: `racerPoolSlot` / `racerSlot` of `CrashTrafficBody` and `InitTrafficWreck` are `ownerSlot` / `crashSlot`; `hitKind` of `ImpactVehicleDeform` is `damageCause`.

**The background's style:** `numbernames.py` has the list `CB3BackgroundComponent::STYLE_`: `Open(N)`, `Start(N)`, `m_style` and `FeFaderBegin(.., N)`, only for `m_background` and for names declared as that class. 90 numbers in 77 files, with 5 texts and 3 phases in `port/frontend`; tests in `test_numbernames.py`.

**Enum values in place of numbers**
- New: `RACERKIND_GHOST`, `kMenuXAgain` / `kMenuYAgain` / `kMenuXAgain2` (repeat slots 20 to 22), `ONLINEERROR_CANNOT_JOIN`, `XLUSERERROR_NONE` / `_OTHER_STATE`, `SNAPSTATE_FILLED`, 26 `TEXT_PROMPT_` (all numbers of `prompts.cpp`; each text read with `gametext.py`).
- Moved to where all users see them: `EJoltType` to `game/input.h` (it was there twice), `ESkidKind` to `render/skids.h`, `EFrameTimerMode` to `cg1/frametimermode.h`, and `HTTPMODE_`, `BUDDYANSWER_`, `LOBBYSESSION_` to `eaonline/sharedvalues.h`: the game declares EA's functions with other types than EA's headers and cannot include those.
- Renamed: `DJMENU_MAP_1` / `_2` are `DJMENU_GLOBE` / `DJMENU_MAP`.
- Used in other areas: `TIMERMODE_`, `SPHERETEST_`, `SURFACE_`, `HORNCHANCE_HALF`, `CAMEVENT_TALLY`, `GARAGELISTS_`, `DAMAGECAUSE_VIEWER`, `PART_FLYING`.

**Left as it is**
- `COnlineStateMode::m_state`: the wish was `m_modelBuffer1`, but four modes keep their state there. Only the turn-based mode puts a block of memory in it; a comment says so.
- `CEnvHeader`'s `f18`, `v30` ..: only copied, no use shows a meaning.
- The two sets of names for one set of numbers (`BUDDYCONN_` / `BUDDYAPISTATE_`, `XLUSER_` / `XLUSERSTATE_`): the game's and the library's headers never meet; each names the other in a comment.
- `crashpickups.cpp`: only asks whether the sphere test is 0. `entitymgr.cpp`: `vis` comes from a box test (`FrustumTest`).
- `RwXbSetRenderState(0x7F, ..)` in the online crash modes: the name is in `<xtl.h>`, which these files don't have.
- `CarContactTell`'s `hitKind`: another thing, 1 a side swipe, 2 a shunt.
- `port/web` and the old names in the logs under `docs/`.

**Checks:** 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT; `datacheck.py --report` 665 WRONG, 6 ORDER; the PC version builds, `portdatacheck` 26 DIFFERS; `test_numbernames.py` passes. `rwmatch.py` not run: RenderWare includes none of the changed headers. No full link.

**To watch in the full link:** no global, constant or table has a new name. New includes, all behind the constants: `world/staticworld.h` in `viewrender.cpp`, `vehicle/surfacetypes.h` in `cameratuning.cpp` and `proximityaudio.cpp`.
