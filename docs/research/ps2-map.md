# The PS2 prototype link maps: real names for Xbox functions

The user supplied four linker maps from an early **PS2** build of Burnout 3 (CodeWarrior for PS2,
June 2004, about three months before the Xbox build of 2004-07-29). They name every game function
of that build, with its source file. This document covers what the maps are, how
`tools/ps2map.py` reads them, how `tools/ps2correlate.py` transfers names to the Xbox functions,
how accurate the result is, and how the names should be applied.

**The maps are third-party copyrighted material.** They stay in `build/` (untracked) and must never
be committed, quoted at length or copied into the repo. Only derived names and structure (and our
own tools) are committed, and only after review (see "Applying the names").

## 1. The four maps

| File | Format | Date | What it is |
|---|---|---|---|
| `build/DNAT_200.MAP` | CodeWarrior text link map | link started `Thu Jun 03 19:51:01 2004` | the richest: call tree, all sections, unreferenced list |
| `build/B3INTERN.MAP` | binary, version 1 | file dated 2004-06-03 | `.text` only; "internal" config, closest to DNAT_200 |
| `build/B3DEBUG.MAP` | binary, version 1 | file dated 2004-06-09 | `.text` only; adds debug features (`B3ScreenGrabber*`, `CB3AIDebug::RenderOverlays`) |
| `build/B3O0PCH.MAP` | binary, version 1 | file dated 2004-06-09 | `.text` only; `-O0` with precompiled headers: no inlining, every inline emitted out of line |

The configuration names are read from the file names and the contents; the meaning of "DNAT_200"
is not known (possibly a network/NAT test build).

### 1.1 The text map (`DNAT_200.MAP`)

It is a standard Metrowerks "Link map of ENTRYPOINT" with four parts:

1. **Call tree** (lines 1-12,217): `N] symbol (kind,binding) found in file`. It is a depth-first
   *first-reference* tree: every symbol appears once, under the first symbol whose relocations
   reference it, so each function has exactly one recorded "parent" (its first caller or referencer),
   and children are listed in reference order within the parent. Names are **mangled** in the GCC 2.9x
   style CodeWarrior uses with `-abi gcc`: `Update__27CGtInputDevicePS2DualShock2Fv`,
   `Q29GtMathPs26CGtV3d` (qualified names), `__vt__8CB3AICar` (vtables), `@36386` (literal-pool
   objects), `__sinit_B3Game.cpp` (static initialisers). Section headers (`1] .vutext found in ...`)
   have no kind.
   - **Vtables are tree nodes too**: the children of `__vt__X` are the virtual functions first
     referenced by that vtable, **in reverse slot order** (`Construct`, `Destruct`, `Update`, ... come
     last). Inline virtuals defined in a header show up as `(func,multidef)`.
2. **`# Unreferenced symbols:`** (3,276 lines): dead-stripped functions and data, mangled, with file.
   These are code that existed in the source but was not linked; some may be live on the Xbox.
3. **Section listings** (`# .main`, data, `# Literal`, bss): `  ADDR SIZE .section  name<TAB>(object)`
   in link order, with **demangled** names that carry parameter types
   (`CB3AICar::CalcSeparationAcrossTrack(CB3RaceCar*)`). Sections: `.text` 9,332 records, `.vutext`
   2,278 (VU microcode), `.rodata` 3,313, `.data` 618, `.sdata` 600, `.bss` 595, `.sbss` 448,
   `.vtables` 312, `.ctor`/`.init` 139 each. `#>` lines are linker-command-file symbols.
   - `.vtables` entries are `Class::__vt` with a size; **slots = (size - 8) / 4** (8-byte header;
     `std::exception::__vt` is 0x10 for its 2 virtuals).
   - Library objects are `(LIB.A member.o/)`, VU code is `(name.dsm)`.
4. **Memory map and link times.**

Scale: 593 game object files with code (536 platform-neutral `.cpp`, 57 PS2-specific `...PS2.cpp`,
DirtySock, IOP, etc.), 4,658 game functions, 1.81 MB of platform-neutral game code (the Xbox game
`.text` is 1.79 MB). The `CGt*`/`Gt*` files are Criterion's toolkit, our `cg1/`.

**CodeWarrior emits a file's functions in reverse source order when optimising.** DNAT_200,
B3INTERN and B3DEBUG agree on the order (3,850 of 3,854 adjacent pairs); B3O0PCH (`-O0`) has the
opposite order in 3,668 of 3,797 pairs, and its order is the natural one (`Construct`, `Prepare`,
`Update`, `Release`, ...). So *source order = reversed DNAT_200 order*.

### 1.2 The binary maps (version 1)

```
u32 version (=1), u32 count
count x { u32 address; u32 size; char text[256]; }    // 264-byte records, unused bytes 0xCD
text = "name\t(object)"   for library/assembly records
       "demangled name"   for C++ functions (no object file!)
```

Only `.text` is present, names are demangled (trailing ` const` and some spaces dropped), and C++
functions carry **no file**: file attribution has to come from DNAT_200 by name. The three builds
compared to DNAT_200 (`build/ps2/builds_summary.txt`):

| Build | common functions | same size | only in this build | only in DNAT_200 |
|---|---|---|---|---|
| B3INTERN | 4,442 | 2,517 | 295 | 211 |
| B3DEBUG | 4,382 | 2,463 | 353 | 271 |
| B3O0PCH | 4,384 | 40 | 3,012 (out-of-line inlines) | 269 |

About 210 files are more than 20 % larger in INTERN/DEBUG than in DNAT_200 (DNAT_200 inlines more,
e.g. the `B3Network*Message` files are 8-10x smaller), so DNAT_200 is the most optimised build.
Functions present in the June 9 builds but not in DNAT_200 (`CB3AICar::ResetVarsFromProfile`,
`UpdateProfileVars`, `UpdateDead`, ...) are newer code. The binary maps were parsed but are not used
by the correlator yet; they would help mainly to fill in functions DNAT_200 lacks.

## 2. Tools

- **`tools/ps2map.py`** parses any CodeWarrior text map and the version-1 binary maps into
  `build/ps2/`: `symbols.csv` (every section record: demangled name split into class/method/params,
  file, section, address, size, link index, file kind), `files.csv` (per object: function count,
  code and data bytes, classes, vtables with slot counts, ordered function list), `vtables.csv`,
  `calltree.csv` (parent->child with the demangled child), `unreferenced.csv`, `binmap_*.csv`,
  `builds.csv` (per function: size and order in each build), `builds_summary.txt`.
  It includes a GCC 2.9x demangler (`--demangle SYM`) that reproduces the map's own demangled name
  for 4,522 of 4,797 call-tree functions (the rest are names the map truncates).
- **`tools/ps2correlate.py`** proposes names (section 3) into `build/ps2/func_names.csv`,
  `tu_names.csv`, `vtable_names.csv` and `correlate.log`. `--report` prints the spot-check list;
  `--decoy` runs the false-positive control. Both tools are platform-neutral apart from defaults: the
  named side is any CodeWarrior map, the unnamed side is a function table, a direct-call table, a
  reloc table and vtable slots.

Runtime (pure Python): `ps2map.py` a few seconds, `ps2correlate.py` about 4-5 minutes.

## 3. Method

The two builds are three months and two compilers apart: MSVC 7.1 LTCG inlines far more across
files than CodeWarrior, sizes of matched functions differ by a factor of 0.6-1.6 (log-ratio standard
deviation about 0.3), and code changed. No single feature identifies a function, so the correlator
combines weak features and only trusts what two independent ones agree on.

**Features.**
- *Size*: log-likelihood ratio of two sizes being the same function (true pairs: log-ratio
  ~ N(0, 0.3); random pairs ~ N(0, 1.3)), weighted so tiny functions count little.
- *Order*: functions keep **source order** inside a file on both platforms (Xbox `/Gy` LTCG output
  follows source order; PS2 source order is the reverse of DNAT_200's).
- *File order*: the Xbox link order follows the **PS2 link order in some regions** (AI files
  `0x169D70-0x17A6B0`; Score/RaceCar/GameData/RacePosition `0x18B150-0x197AD0`;
  World/TrafficVehicle/WrongWayWall `0x1A7600-0x1AC470`; the game-mode logic classes
  `0x20760-0x2DD80`) and is **alphabetical by file name in others** (HUD `B3HUD*` at
  `0x4B280-0x5AA60`; front-end `B3Online*Page` at `0x7F040-0xA4790`; sound `B3Sound*` at
  `0x130C80-0x1418A0`; `Gt*` toolkit). Probably the Xbox `.vcproj` lists some folders sorted and
  others in the order inherited from the PS2 project.
- *Calls*: a call-tree edge p->c on the PS2 side should be a direct call (or a function-address
  reference: callbacks, `DIR32` relocs) x_p->x_c on the Xbox. This is the strong evidence: a random
  function has a specific callee with probability degree/4,358.
- *Vtables*: slot counts ((size-8)/4 vs `config/vtables.csv`) and vtable membership.

**Stages.**
1. *Chains*: a Smith-Waterman local alignment of the whole named function sequence (files in link
   order, then alphabetical) against the Xbox function sequence, scored by size LLR with gap
   penalties 2-3. Each local alignment ("chain") is verified by counting the call-tree edges between
   its aligned functions that the Xbox call graph confirms, against a Poisson null whose mean is the
   local call density (neighbouring Xbox functions call each other often, so raw counts mislead).
   Strong chains: >= 5 confirmed edges and p < 1e-6; weak chains: >= 3 and p < 2e-3.
2. *Vtable seeds*: a PS2 class is paired with an Xbox vtable of the same slot count when aligning
   its file into the vtable's own slot functions puts its methods on those slots, for mutual-best
   pairs only (4 accepted; useful mainly for the online lobby).
3. *File seeds*: each file is aligned on its own (top-8 placements by size fit, plus placements
   forced through an Xbox function that a matched call-tree neighbour points at), verified the same
   way including edges to functions matched elsewhere.
4. *Propagation*: from matched pairs to unmatched call-tree children (among the Xbox callees),
   parents (among the callers) and file neighbours (in the address gap between two matched
   neighbours), with a call-site sandwich test (siblings in reference order bracket the candidate in
   call-site order).
5. *Grading* (`grade()`), recomputed synchronously until stable (the greatest self-consistent
   assignment; pairs that fall to 0 are dropped). Only level >= 2 pairs count as call partners and
   only level-3 pairs as order anchors, so a run of wrong pairs cannot vouch for itself through file
   order alone.
   - **high**: >= 2 confirmed call edges, or 1 + a tight order sandwich between high pairs of the
     same file, or 1 + adjacency inside a strongly verified chain.
   - **medium**: 1 call edge + adjacency or strong-chain membership (size LLR >= 0.5); or a call
     edge + call-site sandwich; or a tight order sandwich with a consistent gap and a good size; or
     strong-chain membership + adjacency + good size.
   - **low**: one supporting relation with a tight size match (within about 15 %), or strong-chain
     membership with a good size.
   - Functions from PS2-specific files (`...PS2.cpp`, DirtySock, IOP, VU) are capped at medium: the
     Xbox has a different implementation of the same interface.
6. *TUs*: per provisional Xbox TU, every PS2 file with >= 1 high or >= 2 medium functions is
   proposed, with its address span; several files mean the provisional TU should be split.

## 4. Results (2026-10-03)

| | high | medium | low | total |
|---|---|---|---|---|
| Xbox functions (`func_names.csv`) | 116 | 103 | 133 | 352 |
| Xbox TUs (`tu_names.csv`) | 14 | 11 | 52 | 77 |
| Xbox vtables (`vtable_names.csv`) | 1 | 1 | | 2 |

That is about 8 % of the 4,358 game functions; recall is limited by the evidence, not by compute.
Most PS2 call-tree edges point at small functions that LTCG inlined on the Xbox (for half of the
children of matched functions no Xbox callee of similar size exists).

Mapped areas (high/medium TUs): AI (`ai/aiarbitrator` = B3AIArbitrator, `ai/aiavoidance` = B3AIAvoidance,
`C_vt_003B1204` = B3AICar, `ai/aiplanner` = B3AIDriver + B3AILane + B3AITarget), scoring (`score.cpp` =
B3Score), world (`world/gamedatareset`/`pickups` = B3GameData, `entitymgr` = B3World), traffic
(`traffic/trafficvehicle..005` = B3TrafficVehicle, `trafficmodels` = B3TrafficSystem), effects
(`effectsmanager.cpp` = B3EffectsManager), HUD (`C_vt_003AB368` = B3HUDBoostBar, `hudsigns` =
B3HUDComponent, `hud/laptimer` = B3HUDLapTimer, `hud/timewidget/009` = B3HUDManager, `awards` = B3HUDTakedowns,
`hud/timer` = B3HUDTimer, `strikeout`/`hud/hudscore` = B3HUDScore...), front end (`C_vt_003ABF34` =
B3OnlineLobbyPage), network (`C_vt_003AC6E8` = B3NetworkPlayer, `C_vt_003AC6F8` = the lobby,
GtLobbyDirtySock on PS2). Several provisional TUs are flagged SPLIT (e.g. `ai/aiplanner` holds three
source files).

### 4.1 Accuracy estimate

- **Decoy control** (`--decoy`: every file kept in reverse source order, so true order-preserving
  placements vanish): 0 high, 0 medium, 10 low. Chain and seed false positives are therefore rare;
  errors come from local misalignment inside true placements (off-by-one inside a file, or a
  placement running past the end of its file).
- **Call-edge consistency**: 137 of 181 call-tree edges between matched functions (any confidence)
  are direct calls on the Xbox; the rest are mostly inlined or virtual calls.
- **Spot-check: 20 high-confidence proposals at addresses that already had a descriptive name** in
  `config/symbols.csv` (our names are themselves guesses of varying confidence):

| Xbox VA | existing name | proposed | verdict |
|---|---|---|---|
| 0x04BF10 | CBoostFlames::Reset | CB3HUDBoostBar::CBoostBarObjectData::Prepare | agree (same object, reset/prepare) |
| 0x04BFC0 | CBoostBarWidget::Init | CB3HUDBoostBar::Prepare | agree |
| 0x04D310 | CBoostBarWidget::UpdateGlow | CB3HUDBoostBar::MessagesUpdate | class agrees, method differs |
| 0x04E100 | CHudWidget::Init | CB3HUDComponent::Prepare | agree |
| 0x04E360 | CHudWidget::SetPoolLayers | CB3HUDComponent::AdjustScalingForSplitScreen | class agrees, method differs |
| 0x059D20 | CAwardsWidget::Init | CB3HUDTakedowns::Prepare | agree |
| 0x059F80 | CAwardsWidget::Update | CB3HUDTakedowns::Update | agree |
| 0x05A010 | CAwardsWidget::Refresh | CB3HUDTakedowns::PrepareTakedownsObjects | agree |
| 0x05A3F0 | CTimerWidget::Init | CB3HUDTimer::Prepare | agree |
| 0x05A5D0 | CTimerWidget::Update | CB3HUDTimer::Update | agree |
| 0x05A640 | CTimerWidget::Refresh | CB3HUDTimer::PrepareTimerObject | agree |
| 0x0A2640 | COnlineScreen3ABF34::SetRowLabel | CB3OnlineLobbyPage::SetPlayerName | agree |
| 0x0A2760 | COnlineScreen3ABF34::SetRowValue | CB3OnlineLobbyPage::SetPlayerHeadsetStatus | agree (row setter) |
| 0x0A2A20 | COnlineScreen3ABF34::SetRowIcon | CB3OnlineLobbyPage::SetPlayerCar | agree (car icon) |
| 0x0A3B30 | COnlineScreen3ABF34::VehicleClass | CB3OnlineLobbyPage::GetCarClass | agree |
| 0x0A4790 | OnlineIconSize | CB3OnlineLobbyPage::_GetImageSize | agree |
| 0x172780 | CompareSortEntries | CB3AIDriver::_CalcDifficultyIndexQSortCallback | agree |
| 0x173C60 | CRoadTrack::ClearAhead | CB3AILane::LaneIsDriveable | agree |
| 0x178AA0 | CAIPathState::GetDirection | CB3AITargetSpline::GetTargetPosition | class agrees, method differs |
| 0x18B150 | CWorldEnv::Reset | CB3GameData::Construct | agree (lifecycle; our class name was a guess) |

17 of 20 agree, 3 agree on the class but not on the method, none conflict. Outside the sample,
the one high-confidence conflict seen is `0x197750` (`CRaceProgress::SetResult`, a guess from a
harness driver, vs `CB3Score::HandleCrashStart(CB3CrashStartInfo*)`; both take one stack argument,
undecided). Earlier, looser versions of the grading put online-lobby callbacks at high with wrong
names; the current rules (PS2-specific files capped at medium) keep them out of high.

**Estimate: about 85 % of high names are right at method level and nearly all at class/file level;
medium about 60-70 % (looking at the 27 medium proposals with existing names, the online lobby
(PS2 DirtySock vs Xbox) is the weak spot); low is a hint only (30-50 %).**

## 5. Applying the names

This was an early prototype, so expect real changes before release: renamed or split methods,
new functions (the June 9 maps already add some), deleted ones, changed signatures, and
platform-specific files with different implementations. A PS2 name is evidence, not truth.

1. **Propose** (done): `build/ps2/*.csv`, never committed (they are derived from the maps but list
   them almost entirely; commit only reviewed names).
2. **Review**: a human or a later agent pass checks each proposal against the decompiled code before
   renaming. Start with high-confidence functions in TUs marked high, in the order of the TU table.
   Check that the call targets, the `this` class and the parameter count fit the proposed signature
   (the PS2 signature gives parameter types, which are useful for headers). Treat `CGtV3d`/`CGtV4d`
   parameters as our `CVec4`-family types, and PS2-specific types (`GtMathPs2::`, DirtySock) as
   interface hints only.
3. **Record**: accepted names go into `config/symbols.csv` with `source=ps2map` and confidence
   `ps2-high`/`ps2-medium`; real file names go into `config/tu_split.csv` notes (and SPLIT flags
   into a re-split of the provisional TU), then `src/` files and classes are renamed when their TU is
   next touched (keep placeholder names in harness case files until then).
4. **Feed back**: every accepted name is a new anchor; rerunning the correlator with reviewed names as
   fixed pairs (not yet implemented: load them as level-3 seeds) should extend coverage along call
   edges.

Ideas not tried yet: use the June 9 builds (B3O0PCH's source order and out-of-line inlines) to
model functions DNAT_200 dropped; use data symbols (`.bss`/`.data` names and sizes per file)
against the Xbox `.bss` layout (`bss-order.md`); assign virtual-slot names through vtable slot order
(reverse tree order of `__vt__` children) for classes whose slot counts match; match `Unreferenced`
symbols against Xbox functions with no PS2 counterpart.

## Applied (2026-10-18, esc233): class names in source

55 classes, 9 globals and the unique-identifier methods were renamed tree-wide to the prototype's class
names (for example `CRaceObj` -> `CB3Game`, `g_race` -> `g_game`, `CFeNode` -> `CGt2dFrame`,
`C_vt_003AB4E0` -> `CB3CarouselComponent`) with `tools/renameclasses.py` and `config/class_renames.csv`;
the full old -> new table is `classes.md` §11, the evidence per name `build/rename/class_map.csv`.
File names did not change. The `review` rows of the map (merges, splits, low confidence) are still open.

## Applied (2026-10-03): high-confidence names in symbols.csv

`python tools/ps2apply.py [--level high|medium]` writes proposals into `config/symbols.csv` as metadata only; it renames no source. Reruns are idempotent.
- Addresses with no row get a new row with confidence `ps2-high`, source `ps2map`, and `ps2sig=<full signature>`.
- Rows we had already named get a `ps2sig=` note (same method) or a `ps2name=` note (our name was invented).

First run: 116 high proposals gave 82 new rows, 3 matching names and 31 differing names. The differing ones are almost all classes we had invented. Examples:
- `CTimerWidget` is really `CB3HUDTimer`;
- `CWorldEnv` is really `CB3GameData`;
- `COnlineScreen3ABF34` is really `CB3OnlineLobbyPage`;
- `CRaceProgress::LinkRacer`/`SetResult` are really `CB3Score::RegisterNetworkGrinding`/`HandleCrashStart`.

Renaming those classes in `src/` is left to a consolidation pass, when no batch agents are editing.
