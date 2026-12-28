# Splitting the game code into source files (TUs)

This is the first split of Criterion's game code (`.text` `0x11000`–`0x1CF05E`, 4,349 functions) into
translation units. It combines the `.CRT$XCU` segmentation (`xcu-segmentation.md`), the
`.bss`/`.data` layout, vtables (`classes.md`), the subsystem map (`subsystems.md`) and the call and
data-reference graphs.

- **Output:** `config/tu_split.csv`, one row per TU, in link order. Columns: `tu_index`,
  `provisional_path`, `start_va`, `end_va` (exclusive, includes trailing `int3` padding), `n_funcs`,
  `code_bytes` (without padding), `xcu_segment`, `vtables`, `subsystem`, `confidence`, `evidence`.
- **Scripts (untracked scratch):** `build/agent_split/`, run with `bash build/agent_split/run.sh`.
  `features.py` → `evidence.py` (segment anchors, DP) → `affinity.py` (boundary scores) → `split.py`
  (cuts and zones) → `emit.py` (CSV). `check.py` prints the monotonicity report and the class-per-file
  test, and `profile.py <lo> <hi>` prints the boundary profile of a range (the most useful tool when
  refining by hand). The method below is enough to rebuild them.
- **Inputs:** `config/function_starts_vtable_agent.csv` (function starts), `build/map/relocs.csv`
  (all references), `build/agent_xcu/entries2.pkl` + `final_segs.pkl` (per-entry destinations of the
  XCU segmentation; `config/xcu/xcu_segments.csv` is their summary), `config/vtables.csv`,
  `config/vtable_slots.csv`, `config/subsystems/subsystem_ranges.csv`, `build/map/strings.csv`.

## Headline results

| | Count |
|---|---|
| TUs in the CSV | **561** |
| …with code | 526 (4,349 functions, 1.79 MB) |
| …anchored to an XCU segment by data evidence | 143 |
| …given an XCU segment by interpolation between anchors | 349 |
| …inferred TUs with no XCU segment | 34 |
| XCU segments with no separable code ("unplaced", `n_funcs = 0`) | 35 |
| Confidence (code TUs) | 88 high, 86 medium, 352 low |
| Start-boundary confidence | 224 high, 183 medium, 118 low |

So the evidence supports **about 526–560 game `.cpp` files**: 492 XCU segments with code, 35 XCU
segments whose code (if any) could not be separated, and at least 34 TUs that include none of the
H1–H7 headers. The last number is a floor; see "Problem areas".

Size distribution of code TUs (bytes without padding / functions):

| Quantile | 0 | 10 % | 25 % | 50 % | 75 % | 90 % | 99 % | max |
|---|---|---|---|---|---|---|---|---|
| bytes | 8 | 171 | 424 | 1,052 | 3,316 | 8,610 | 32,262 | 47,716 |
| functions | 1 | 1 | 1 | 3 | 8 | 21 | 68 | 97 |

The largest TUs are `0x0D6600`–`0x0E21D0` (frontend widget, seg 301, 47 functions), `0x127340`–
`0x1319C0` (physics, seg 365), `0x17E490`–`0x188750` (seg 463, probably more than one TU),
`0x190220`–`0x199D60` (scoring, seg 476) and `0x117240`–`0x120800` (player car, seg 360).

## 1. New facts this split relies on

### 1.1 The XCU destination blocks tile `.bss` exactly

`.data` is initialised up to `0x41A7AC` (raw size `0x6844C`); `.bss` runs `0x41A7AC`–`0x76B93C`.
Inside `.bss`, the **destination hulls of the XCU segments tile `0x4A71A0`–`0x754798` with no
gaps**: 515 of 525 consecutive hull pairs touch exactly, and every other gap is ≤ `0xE8` except
`0x1800` between seg 517 and 518. Seg 0's object `g_game` is `0x4A71A0`–`0x4D53C0` and seg 1's
first destination is exactly `0x4D53C0`.

So this `.bss` region holds the *dynamically initialised* globals of each TU in link order: header
constant copies, TU-local float expressions **and** constructed objects. The containers sit inside
their TU's hull: `0x54FF30` (seg 109, between dest clusters `0x54FEE0`–`0x54FF30` and
`0x557590`–`0x5575EC`), `0x559390` (113), `0x567170` (115), `0x572980` (337), `0x60EA00` (498).
**Any address in `0x4A71A0`–`0x754798` therefore maps to exactly one XCU segment.** Plain
zero-initialised globals live elsewhere (`0x41A7AC`–`0x4A71A0`, `0x754798`–`0x76B93C`).

### 1.2 Other data streams are also in TU order

Plotting data address against the address of the referencing function shows several independent
streams, each rising with link order (`build/agent_split/showruns.py <lo> <hi>`):

| Stream | Rises over functions |
|---|---|
| `.data` `0x3E7B98`–`0x3ED0F8` | `0x2EF90` → `0x155720` |
| `.data` `0x3F7104`–`0x3F7700` | `0x159A80` → `0x1AF250` (tuning globals: Score `0x3F73A0`…) |
| `.data` `0x3FB770`–`0x40B0B0` | `0x303D0` → `0x131780` (HUD/frontend tables, multi-store XCU destinations) |
| `.data` `0x4130C0`–`0x41A7A4` | `0x156510` → `0x1BB1E0` |
| `.bss` `0x4A1C70`–`0x4A1F70` | `0x12790` → `0x1CC910` (one or two scalars per TU) |
| `.bss` `0x4A2570`–`0x4A4240` | `0x50BB0` → `0x1C1A60` |

Within a stream a TU's block is contiguous, but the order inside the block is permuted, as for the XCU
destinations. These streams are not yet used as anchors (see §6). They are the best next signal.

### 1.3 Header constant copies leak across TUs through inlined COMDATs

A header `const float` has internal linkage, so each TU gets its own copy and its own initialiser.
Even so, seg 84's copy of H1 (`1/2³²`, destination `0x54F46C`) is read by **50 functions** across
`0x48760`–`0x1A6590` (`fmul [0x54F46C]` at `0x4878E`). The likely mechanism is a header `inline`
random-number helper. LTCG keeps one COMDAT body, the one from seg 84's TU, which references
*that* TU's copy, and then inlines that body everywhere. Seg 61's H2 copy `0x549E30` (`0x38D10` and
`0x17F110`) and seg 96's H5 copies (`0x1A000`, `0x1A930`, `0x53700`) show the same thing.

Consequences:
- A reference to a header copy is strong evidence only when the copy's users are close together.
- For matching, the TU that "owns" each inline helper's COMDAT decides which copy is referenced, and
  that is fixed by link order. This is a cross-TU dependency of the byte image.

## 2. Method

### 2.1 Functions

Function starts are `config/function_starts_vtable_agent.csv` restricted to the game range (4,349).
A function's extent is `[start, next start)`, and its code size excludes trailing `int3` padding.
References come from `build/map/relocs.csv`, attributing each relocation site to its containing
function:
- `REL32` to a function start is a call edge (10,887 edges between distinct functions);
- `DIR32` to a function start is a function-pointer reference;
- anything in `.rdata`, `.data` or `.bss` is a data reference.

### 2.2 Segment evidence (anchors)

Each function *i* gets a weight `E[i][k]` for segment *k* from every data address it references
inside segment *k*'s ownership intervals:
- the `.bss` hull (§1.1);
- the clusters of its `.data` destinations (multi-store entries);
- `g_game` `0x4A71A0`–`0x4D53C0` for seg 0.

Per address *a* with user set *U*: `w = base × locality / |U|`, where:
- `base` is 4 for a header-block copy (tiled H1–H7 entries) and 1 for TU-local destinations;
- `locality` is 1 if the users span ≤ `0x6000` bytes of `.text`, 0.3 if ≤ `0x20000`, otherwise 0.05;
- addresses in a hull but away from the dest clusters (object interiors) get a further 1 / 0.3 / 0.03
  depending on how widely the object's users are spread;
- the seven container objects (`0x4A71A0`, `0x54FF30`, `0x559390`, `0x567170`, `0x572980`,
  `0x60EA00`, `0x40E120`) give no evidence, because their users are the whole program.

`E[i][k]` is capped at 3. The constructor called from each segment's initialiser adds 3 (`0x15790`→0,
`0x4D990`→93, `0x603A0`→109, `0x63B80`→113, `0x64230`→115, `0xFC3D0`→337, `0x134F80`→370,
`0x1A9930`→498).

**Monotone alignment.** A dynamic programme assigns each function, in `.text` order, a
non-decreasing segment label that maximises `Σ E[i][label(i)]`. This is the "segment order = `.text`
order" fact turned into a constraint, and it throws away evidence that contradicts the order (§4).
The **core** of segment *k* is the set of functions labelled *k* with `E > 0`; its span is fixed as one
TU.

- 143 segments get a core. By strongest evidence: 61 header copies, 66 TU-local destinations, 9 object
  interiors, 7 constructors.
- Core sizes: 71 single functions, 27 with 2, 12 with 3, 11 with 4, 22 with 5 or more.

### 2.3 Boundary score (affinity)

For nearby function pairs (≤ 80 functions apart) an affinity is accumulated, multiplied by `0.93^(d−1)`
for index distance *d*:

| Signal | Weight | Why |
|---|---|---|
| direct call | 1.5 if the callee has ≤ 2 callers, 1.0 if ≤ 4, else 3/n | static helpers are called only from their own file |
| function-pointer reference | 1.0 | callbacks and handler tables |
| shared data address with 2–8 users | 1/(\|U\|−1); ×0.5 for pooled `.rdata` literals; ×0.2 for members of global objects | file-statics and string pools |
| non-trivial vtable slot used **only by this vtable** | 1.0 between each pair | a class's own overrides live in its `.cpp` |
| installer ↔ trivial (≤ `0x20` bytes) slot function within 30 functions | 2.0 | inline virtuals are emitted next to the inlined constructor |

"Members of global objects" handles an LTCG effect: `g_obj.field` compiles to an absolute address, so
methods of one global singleton in different files look like they share statics. Referenced
`.data`/`.bss` addresses are grouped into runs (gap ≤ `0x20`). Runs at least `0x80` wide, with at least
4 referenced addresses and users spread over more than `0x3000` bytes, are treated as objects (2,485
addresses).

Vtable slots shared between several vtables (inherited base methods and ICF stubs such as `0x23C10`
and `0x20CD0`) are *not* used. Using them glued all 16 game-mode classes into one 40 KB TU.

`cross(g)` is the total affinity of pairs that straddle the gap before function *g*. Calibration:
- inside cores (known same-TU), `cross ≤ 0.3` occurs at 2 of 643 gaps;
- between consecutive anchored segments, 55 % of the true boundaries have a gap with `cross ≤ 0.3`.

So `cross ≤ 0.3` is a high-precision boundary test.

### 2.4 Cuts, zones and assignment

1. **Mandatory cut** between consecutive cores: at the lowest-`cross` gap between them. A gap that
   starts a subsystem range in `subsystem_ranges.csv` gets its `cross` multiplied by 0.6.
2. **Affinity cuts:** every gap outside a core with `cross ≤ 0.3`.
3. **Zones.** Between two anchored segments *A* < *B* there are `m = B − A − 1` segments to place.
   - If the zone has fewer pieces than *m*, local minima of `cross` up to 3.0 are added, lowest first.
   - If it has more pieces than *m*, pieces under `0x200` bytes are merged into the neighbour across
     the higher-`cross` gap (parsimony). Larger surplus pieces are kept as **TUs without an XCU
     segment**.
4. **Assignment.**
   - If pieces ≤ *m*: segments go to pieces one to one in order. Leftover segments become
     **unplaced** rows (`n_funcs = 0`, `start_va = end_va` = the end of the zone's last piece).
   - If pieces > *m*: segments are spread proportionally over the pieces and the rest are marked
     "no XCU segment". *Which* piece gets which segment is not determined in that case.

### 2.5 Confidence

- **TU:**
  - high = anchored with weight ≥ 2 and neither boundary low;
  - medium = other anchored TUs, or interpolated in a zone with ≤ 2 segments and no low boundary;
  - low = everything else.
  - Anchored TUs over `0x6000` bytes that cross a medium- or high-confidence subsystem boundary are
    capped at medium and flagged "may hold several TUs".
- **Boundary** (in `evidence`, e.g. `start high (cross 0.01)`):
  - high = `cross ≤ 0.05`, or a mandatory cut with `cross ≤ 0.3`;
  - medium = `cross ≤ 0.3`, or a mandatory cut with `cross ≤ 2`;
  - low = otherwise, which includes all loose cuts.

### 2.6 Names and directories

- **Directory:** from the subsystem range holding most of the TU's bytes (table in §3).
- **File stem**, in priority order:
  1. a known function inside the TU (from the research docs: `0x15790` → `gameobj`, `0x18510` →
     `savegame`, `0x1AEDB0` → `valuedb`, `0x1B5180` → `pad`, `0x135F40` → `vehicleaudio`, …; the
     table is `NAMES` in `emit.py`);
  2. a data-file or cfg name among the strings the TU references (`B3XboxFx.bin` → `b3xboxfx`);
  3. the class placeholder when the TU holds the methods of exactly one vtable class
     (`flow/savesearch.cpp`);
  4. otherwise `<dir>_<nnn>.cpp`.
- The **`vtables`** column lists `i:<vt>` for vtables installed in the TU and `m:<vt>` for classes
  whose non-trivial methods are mostly in the TU.

## 3. Proposed `src/` layout

| Directory | TUs | Funcs | Code bytes | Range | Confidence |
|---|---|---|---|---|---|
| `core/` | 2 | 15 | 1,563 | `0x11000`-`0x116A0` | 2 low |
| `app/` | 11 | 98 | 23,280 | `0x116A0`-`0x21920` | 11 low |
| `game/` | 14 | 128 | 40,000 | `0x15510`-`0x5FFD0` | 2 high, 11 low, 1 medium |
| `profile/` | 4 | 79 | 21,052 | `0x1AF30`-`0x22520` | 4 low |
| `input/` | 2 | 5 | 4,424 | `0x1F7C0`-`0x20930` | 2 low |
| `gamemodes/` | 18 | 204 | 38,336 | `0x22520`-`0x2C140` | 17 low, 1 medium |
| `track/` | 8 | 27 | 7,201 | `0x2C140`-`0x2DE40` | 8 low |
| `render/` | 34 | 194 | 128,751 | `0x2DE40`-`0x4DA90` | 5 high, 22 low, 7 medium |
| `hud/` | 22 | 117 | 52,346 | `0x4DA90`-`0x5AA60` | 7 high, 5 low, 10 medium |
| `frontend/` | 6 | 48 | 15,926 | `0x5FFD0`-`0x63F50` | 1 high, 3 low, 2 medium |
| `frontend/flow/` | 53 | 138 | 47,567 | `0x63F50`-`0x6FCF0` | 1 high, 50 low, 2 medium |
| `frontend/screens/` | 71 | 302 | 120,479 | `0x6FCF0`-`0x8DC60` | 13 high, 45 low, 13 medium |
| `frontend/online/` | 30 | 318 | 155,866 | `0x8DC60`-`0xB4650` | 18 high, 4 low, 8 medium |
| `online/` | 5 | 6 | 2,616 | `0xB4650`-`0xB50C0` | 1 high, 3 low, 1 medium |
| `frontend/widgets/` | 53 | 464 | 246,227 | `0xB50C0`-`0xF2010` | 31 high, 7 low, 15 medium |
| `frontend/render/` | 11 | 34 | 33,707 | `0xF2010`-`0xFA4E0` | 2 high, 3 low, 6 medium |
| `net/` | 24 | 139 | 40,526 | `0xFA4E0`-`0x104770` | 19 low, 5 medium |
| `vehicle/` | 19 | 257 | 130,084 | `0x104770`-`0x190220` | 2 high, 13 low, 4 medium |
| `traffic/` | 6 | 61 | 37,962 | `0x120800`-`0x1A98C0` | 4 low, 2 medium |
| `physics/` | 7 | 129 | 97,656 | `0x127080`-`0x188750` | 1 high, 5 low, 1 medium |
| `audio/` | 29 | 298 | 134,070 | `0x134ED0`-`0x156400` | 1 high, 25 low, 3 medium |
| `assets/` | 12 | 38 | 8,351 | `0x156400`-`0x1585A0` | 12 low |
| `camera/` | 18 | 110 | 46,315 | `0x1585A0`-`0x163DF0` | 18 low |
| `race/` | 3 | 63 | 17,130 | `0x163DF0`-`0x1682A0` | 2 low, 1 medium |
| `ai/` | 24 | 159 | 72,110 | `0x1682A0`-`0x17A0F0` | 22 low, 2 medium |
| `score/` | 10 | 93 | 44,414 | `0x17A0F0`-`0x19AAC0` | 9 low, 1 medium |
| `fx/` | 3 | 43 | 15,015 | `0x17A8B0`-`0x17E490` | 3 low |
| `world/` | 18 | 148 | 62,524 | `0x188750`-`0x1A6B40` | 1 high, 16 low, 1 medium |
| `debug/` | 1 | 41 | 20,625 | `0x1A98C0`-`0x1AEAA0` | 1 high |
| `cg1/valuedb/` | 2 | 15 | 1,912 | `0x1AEAA0`-`0x1AF280` | 2 low |
| `cg1/math/` | 2 | 28 | 14,382 | `0x1AF280`-`0x1B2B90` | 2 low |
| `cg1/string/` | 2 | 10 | 1,380 | `0x1B2B90`-`0x1B3150` | 2 low |
| `cg1/fs/` | 4 | 65 | 7,287 | `0x1B3150`-`0x1B5000` | 4 low |
| `cg1/input/` | 1 | 9 | 1,858 | `0x1B5000`-`0x1B57A0` | 1 low |
| `cg1/timer/` | 2 | 10 | 1,449 | `0x1B57A0`-`0x1B5D90` | 2 low |
| `cg1/online/` | 12 | 229 | 37,299 | `0x1B5D90`-`0x1BF590` | 12 low |
| `cg1/render2d/` | 9 | 110 | 37,672 | `0x1BF590`-`0x1C8C10` | 1 high, 8 low |
| `cg1/movie/` | 7 | 11 | 2,209 | `0x1C8C10`-`0x1C9500` | 7 low |
| `cg1/audio/` | 2 | 106 | 22,641 | `0x1C9500`-`0x1CF05E` | 2 low |

Ranges are hulls: a directory's TUs need not be contiguous (`game/` also holds `eventrecords.cpp` at
`0x5E8C0`), and a directory can share an address range with another (`vehicle/`, `physics/` and
`traffic/` interleave in `0x104770`–`0x190220`).

- **`cg1/`** holds the engine-service modules at the end of the game block. They are probably shared
  `CG1Code` modules (the project path is `C:\work\B3\CG1Code\…`): ValueDB, file system, `CPad`, timer,
  online client, 2D library, movie and audio. They come after the last fully game-side TU
  (`entitymgr.cpp`, seg 498, `0x1A98C0`). In this region XCU segments are scarce (16 for 130 KB of
  code), consistent with modules that don't include the game's H3–H6 headers.
- **`frontend/`** is split the way `classes.md` §8 predicted: one widget or screen class per file.
  Of the 183 one- and two-slot classes whose methods lie in `0x60000`–`0x105000`, 182 have all their
  methods in one TU, and 137 TUs hold exactly one such class. The 57 menu-flow states of `0x64230`
  give the dense `frontend/flow/` run (53 TUs in 48 KB).
- **`gamemodes/`**: the range `0x22520`–`0x2C140` (the game-mode code plus the static F03/I01 state
  objects before it) splits into 18 TUs once shared base slots are excluded from the affinity. This fits `classes.md`'s "one file per intermediate base, followed by
  its derived modes", but the boundaries are low confidence.
- Named examples: `game/gameobj.cpp` `0x15510`–`0x17750` (seg 0, the `g_game` constructor
  `0x15790`, its inline virtuals `0x15590`–`0x15740` and the `CB3Game` methods `0x172D0`–`0x17390`);
  `game/savegame.cpp` `0x182E0`–`0x18B30`; `frontend/widgetmgr.cpp` `0x603A0`;
  `frontend/screenmgr.cpp` `0x63B80`; `frontend/flow/menuflow.cpp` `0x64230`;
  `net/netsession.cpp` `0xFC300`; `audio/vehicleaudiomgr.cpp` `0x134ED0`;
  `audio/vehicleaudio.cpp` `0x135F40`; `world/entitymgr.cpp` `0x1A98C0` (seg 498, ctor `0x1A9930`);
  `cg1/input/pad.cpp` `0x1B5000`; `cg1/valuedb/valuedb.cpp` `0x1AED70`.

## 4. Monotonicity check (segment order vs `.text` order)

By construction no TU is out of order (0 inversions among the 526 code TUs). The DP *rejected* the
evidence below: functions that reference a segment's globals with weight ≥ 0.5 but sit in another TU.
That covers 20 segments and 44 functions (`check.py`). They fall into four kinds.

1. **Shared global objects defined in one TU and used everywhere.** These are not misassignments.
   - Seg 52: the graphics manager `0x4D6170` lies in seg 52's hull, but its `Construct` is `0x3C8A0`,
     and it is read from `0x171A0`, `0x1A1E0`, `0x1A590`, `0x393C0`, `0xF8B90`, …
   - Seg 111: the frontend managers `0x5576B0`–`0x5577E8` are read from `0x837F0`, `0xA1C90`,
     `0xA4220`, `0xEE710`.
   - Seg 112: `0x557880`–`0x557A64`, read from `0xD6670`, `0xD6980`, `0xE33B0`.
   - Seg 228: `0x56D818`–`0x56D864`, read from `0x89330`, `0x8BD20`, `0x96BA0`, `0x96FE0`.
   - Seg 303: `0x5718AC`…, read from `0x90FC0`, `0x95510`.
   - Seg 464: `0x60E040`–`0x60E18C`, read from `0x1A9C50`, `0x1AABD0`, `0x1AE340`.

   Take these into account when deciding where a global's *definition* goes. It belongs to the
   segment, not to the TU of its main users.
2. **Inline-COMDAT copies** (§1.3): seg 61 `0x549E30` at `0x17F110`, seg 96 at `0x1A000`/`0x1A930`,
   and seg 84's `0x54F46C` (50 users).
3. **Class constructors that aren't in the global's TU.** Seg 93's initialiser calls `0x4D990`,
   which sits inside seg 84's span (`0x48680`–`0x4DA90`). `0x4D990` takes stack arguments and
   installs no vtable: it is an ordinary out-of-line constructor in its class's file, while the global
   `0x54F800` is defined in seg 93's TU (`0x511C0`). The container constructors (`0x15790`, `0x603A0`,
   `0x63B80`, `0x64230`, `0xFC3D0`, `0x134F80`, `0x1A9930`) agree with the data evidence, so in this
   game a container's constructor and its global instance share a file.
4. **Genuine conflicts that point to errors or multi-TU spans:**
   - **Seg 463 vs 465.** Seg 463 has a header copy at `0x5A99F4` used by `0x17E600`/`0x17E6E0`, and
     destinations `0x60DFC0`–`0x60E010` used by `0x183140`–`0x186BB0`. Seg 465's objects `0x60E200`
     and `0x60E2F0` are used by `0x17F110`–`0x184BE0`, interleaved with 463's users. The DP gives 463
     the whole of `0x17E490`–`0x188750` (56 functions) and pushes 465 after it (`0x189D50`).
     More likely, 463 is the corona/visual-effects TU around `0x17E600`, 465 starts near `0x17EE00`
     (as `xcu-segmentation.md`'s cluster said), and `0x60DFxx` are 463 tuning globals read by the
     collision code.
   - **Seg 85** (`0x54F520`… at `0x4B280`) vs seg 84's span. Seg 84 is a tuning-table TU whose
     54 local destinations are read across the HUD.
   - **Seg 270** at `0xD8530` (TU of seg 301), **seg 402** at `0xDB4E0`/`0xE1CA0` (seg 301), **seg 410**
     at `0x115130` (seg 356), **seg 291** at `0x7A030` (seg 195): `.data` multi-store tables read from
     other files.
   - **Segs 514–520** (the bare-H1 tail): all are read by `0x1C7710`/`0x1C7960`/`0x1C7EC0`. One TU
     owns several same-valued globals, or the tail really is 20 TUs whose arrays are used by one 2D
     module. Only 514 is anchored (`0x1C57C0`–`0x1C8690`).

## 5. Problem areas

- **Zones with surplus pieces.** Segment order within the zone is a guess, and so is which pieces get
  segments; the other pieces are labelled "no XCU segment".
  - `498`→`514` (`0x1A9930`–`0x1C7710`, 15 segments, 30 pieces): CG1 engine services.
  - `-1`→`0` (`0x11000`–`0x15510`, 6 non-XCU TUs): `vecctor_iter`, `vec4`, `boottask`, `feloadtask`, …
  - `301`→`303` (3).
  - Single extras in `0x5C380`–`0x603A0`, `0x765E0`, `0x782F0`–`0x7ADF0`, `0x80290`, `0x967D0`,
    `0x98E80`, `0xA6140`, `0xABE10` and `0xEDFE0`.
- **Zones with deficits** (unplaced segments): 35 segments have no code of their own. They are listed
  with `n_funcs = 0`. They may be data-only files, or their code may be merged into a neighbour.
  - `429`→`450` AI (`0x164DB0`–`0x16D420`, 8 unplaced);
  - `115`→`148` frontend flow (5);
  - `52`→`56` (3), `148`→`155` (3);
  - `109`→`112` (2), `225`→`228` (2), `329`→`337` (2);
  - singletons elsewhere.

  The H1 H2-only segments (49 of them, e.g. 10, 11, 13–15, 17–19) are the most likely to be tiny or
  code-less.
- **Large anchored TUs that may be several files:**
  - seg 463 `0x17E490`–`0x188750` (see §4);
  - seg 0 `0x15510`–`0x17750`, which spans 3 subsystem-range starts;
  - seg 84 `0x48680`–`0x4DA90`;
  - seg 498 `0x1A98C0`–`0x1AEAA0`, which holds the entity factory and the debug overlays;
  - seg 112 `0x60570`–`0x63B80` (44 functions).

  Interior boundaries can't be cut while one segment's evidence spans them.
- **Highly connected subsystems** have few low-`cross` gaps, so boundaries there are mostly
  loose/low: audio (`0x134F80`–`0x156400`, the sound manager `0x40B310` and its members are global
  objects), camera, AI and world streaming.
- **Single-function TUs** are common (25 % of TUs). Some are real: frontend states, small XCU-only
  files. Some are probably the leaf helpers of a neighbour that call nothing local (for example the
  `0x34`-byte family `0x17750`–`0x17950`).
- **ICF** removes evidence: trivial bodies (`0x23C10`, `0x20CD0`, `0x249B0`, …) are kept at the
  first copy, so the TU that defines them can't be told from the binary.

**Non-game TUs met in or next to the game range:**
- `0x11000` is the compiler's `` `vector constructor iterator' `` (`??_H`). It is a COMDAT kept from
  the first object in link order (game) and called by `xvoice` too. It isn't game source; it is listed
  as `core/vecctor_iter.cpp` only so the range is covered.
- `0x1CF05E` (`xgmath.obj`, `xgraphicsltcg.lib`) is right after the last game TU (`0x1CE050`
  `cg1/audio/audiostream.cpp`).
- The game calls the DirectSound layer at `0x209FF0`–`0x20D0AB` inside the RenderWare block, and two
  ICF-folded game virtuals live in RenderWare (`0x1E8760`, `0x1F30D0`). See `text-regions.md`.

## 6. How to refine the split

1. **Use the data streams of §1.2 as anchors.** For each stream, find the contiguous block of every
   anchored TU (the addresses only its functions reference). Every address between two blocks then
   belongs to a TU between them. This should anchor many of the 349 interpolated TUs, because
   almost every TU has a scalar in `0x4A1C70`–`0x4A1F70` or a table in `0x3FB770`–`0x40B0B0`.
2. **Strings.** The game string block `0x3A83F8`–`0x3B1660` is in code order (`subsystems.md`).
   Treat it like a data stream: a jump backwards in string address between consecutive functions is
   evidence of a boundary.
3. **Matching feedback.** A file is confirmed when its functions match together in one harness case
   with `/GL`. Inlining decisions depend on which functions are in the same TU for `static` helpers,
   so a mismatch in an inlined static helper often means a wrong boundary. Record confirmed TUs by
   setting their `confidence` to `confirmed` and adding the case file to `evidence`.
4. **`.bss` layout check.** Inside a confirmed TU, the permutation of its XCU destinations must come
   out the same as in the original (`xcu-segmentation.md`). TUs with an identical include profile get
   identical permutations, which tests the header-constant names.
5. **Re-run the pipeline** after editing inputs (`bash build/agent_split/run.sh`). Hand decisions should
   go in as evidence, not as CSV edits:
   - add a named function to `NAMES` in `emit.py`;
   - add a forced anchor (segment → function) to `ctor_seg` in `features.py`, which then works through
     the DP;
   - force or forbid a cut in `split.py`.
6. **Problem-area checklist:**
   - re-anchor 463/465 with the §1.2 streams;
   - split seg 498 (`entitymgr` vs debug overlays `0x1AABD0`–`0x1AE200`);
   - decide whether the tail H1 segments 514–526 are one TU;
   - look for code of the 35 unplaced segments in the zones listed above;
   - check whether the 34 non-XCU TUs (mostly CG1) include any of the H headers.

## 7. Split audit decisions (consolidation4, 2026-10-05)

integrate.py's range check flagged six annotated functions outside their file's tu_split range and two
files that are not TUs. Each was decided from function ownership, the `.CRT$XCU` segments and the
neighbours:

| Item | Decision | Evidence |
|---|---|---|
| pad.cpp 0x1B57A0 (CInput::SetRumbleEnabled), 0x1B57E0 (CInput::PollDevices) | **split was wrong**: pad.cpp now ends at 0x1B5880, timer.cpp starts there | both are CInput code; timer.cpp's first function is 0x1B5880; the row's own note (wave1-cg1) already said "ends at 0x1B5880" |
| C_vt_003AB528 0xEF060 (CB3VOptionsSelectComponent::Init) | **file was wrong**: moved to voptionsselect.cpp (tu 331, already starts at 0xEF060) | "Init heads its widget's TU" (0xE2D30, 0xEF060); its virtuals follow at 0xEFF90/0xF0910 |
| widgets_006 0xE2880 (C_vt_003AB5D8::Init), 0xE2A60 (SetupArrow) | **file was wrong**: moved to scrollbar.cpp (tu 320, already 0xE2880-0xE2D30) | same pattern; header-consolidation-2 / wave3-frontend-1.md had settled the row |
| score/combo 0x199350 (CScoreCombo::Post) | **neither**: a `HEADER_INLINE` marker (out-of-line COMDAT copy of a header inline, in score.cpp's range) | not a definition; the check now skips HEADER_INLINE markers |
| src/core/vec4.cpp | **not a TU, by design**: HEADER_INLINE markers for the maths inlines' COMDAT copies at the head of boottask (0x114E0-0x11FA8) | file comment; the check skips HEADER_INLINE markers |
| src/core/random.cpp (CRandom::Float 0x48760) | **file was wrong**: moved into src/render/hudboostbar.cpp (tu 90) | 0x48760 reads seg 84's own H1 copy (`fmul [0x54F46C]` at 0x4878E, §1.3); seg 84 is tu 90's segment, so Float was compiled there |
| profile/profile 0x1AF30 (CB3OnlineStage::GetLapCount, slot 6) | **split was wrong**: oneplayerstage.cpp now ends at 0x1AF40, profile/profile starts there | it is the last of CB3OnlineStage's methods (0x1A910-0x1AF30, all in oneplayerstage.cpp); p142 had filed it on a view class at profile/profile's head |
