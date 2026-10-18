# Porting this repo into a decompdecomp project: study and full-tree trial (2026-10-18)

Run against the fork worktree `C:/Users/user/Projects/decompdecomp-ltcg` at `7a723ac` (read only). Prototype
scripts and outputs (untracked): `build/ddc_port/` (`create.sh`, `run_all.sh`, `adapt_all.py`, `judge_all.py`,
`compare.py`, `classify.py`, `oracle.py`, `report.py`, `facts.py`, `dep_check*.sh`). Scratch projects: WSL
`~/scratch/ddc_port/` (`rm -rf` when done). Plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md).

## Short answer

- **The whole tree ports mechanically:**
  - all 522 src TUs, with their drivers and stand-ins (4,250 annotated functions, 2,972 files);
  - no hand edits, 0 build failures;
  - about 6 minutes end to end.
- **Agreement with the harness (build/progress.json): 4,124 / 4,250 (97.0%).**
  - Harness MATCH: 3,017 unique functions. decompdecomp match: 2,891.
  - **decompdecomp never matched a function the harness rejects.**
- **Of the 126 disagreements, 117 are decompdecomp judge artifacts.** Our bytes equal the original's, confirmed by
  a byte-level oracle. The other 9 split three ways:
  - **7 are real differences our harness misses** (below: they are false MATCHes in progress.json today);
  - 1 is a harness exemption decompdecomp lacks (a vtable folded by ICF);
  - 1 is a dll2coff extent bug.
- **Recommendation:** don't move day-to-day work yet. Keep this repo as the source of truth, fix about 6 small or
  medium things in the fork, then pilot one subsystem.

## False MATCHes in this repo found by the trial

| Class | Functions | What the harness misses |
|---|---|---|
| C: the tables really differ | **0x68620** (frontend/flow/C_vt_003AC1C0: ours 845 bytes vs 853, table index 0x13 vs 0x14; the esc229 final link also had 848 vs 864), **0x1B43C0** (cg1/fs/savedevice: byte +0xD3 06 vs 05), **0x6C920**, **0x66310**, **0x68980** | The original's jump table has one more (duplicate) target, or two byte-index entries are swapped. **harness.py never compares anything after the first jump table.** |
| D: swapped callees | **0x6E4C0** (frontend/flow/C_vt_003AC170: calls `func_6E410` where the original calls 0x6E370; also "differs" in the esc229 final link), **0x1B6BF0** (cg1/online/online_001) | The address mapping is one to one, so `mapping_conflicts` accepts it; decompdecomp's data check knows the original addresses |

**Follow-up for this repo:** make harness.py compare jump and byte-index tables after the code, and add a
callee-identity check (an original call target paired with ours by address, via symbols.csv or the stand-ins'
annotations). Then re-judge these 7.

## 1. Inventory: how this repo maps onto a decompdecomp project

| This repo | Size | In a decompdecomp project |
|---|---|---|
| `src/**/*.cpp` | 522 TUs, 4,249 `// FUNCTION:` (1,245 NONMATCHING) | One unit per TU, `src/auto/b3_<tu>.cpp`. dll2coff reads `// FUNCTION: 0x<va> [symbol]` with harness.py's grammar. |
| NONMATCHING notes | 1,245 | Carried in the source. An importer should also file them in decompdecomp's notes table, which the brief shows. |
| `include/` | 2.2 MB | As is. |
| `harness/<tu>.drv.cpp` and `.<x>.cpp`, `.nogl.`, `// HARNESS-LINK:` | 521 drivers, 1,198 .cpp, 95 `.nogl.`, 101 HARNESS-LINK | Renamed to `harness/b3_<tu>...`; behave identically. |
| Drivers without `HarnessEntry` | 17 | Need a marker: decompdecomp switches a unit to harness mode only from the driver's HarnessEntry. |
| `#include "../../src/<tu>.cpp"` in drivers and stand-ins | 336 direct, 653 with shared stand-ins | Rewritten to the live unit source. But ninja doesn't track them (section 5). |
| Shared stand-ins under harness/ subfolders (`render/rw.standins.cpp` etc.) | | Copied at their own paths. Missing them caused the first run's 25 build failures. |
| `harness/common/*.h`, `.inc` | 385 | As is (`/Iharness`), but not tracked as build dependencies. |
| `config/tu_split.csv` | 561 rows | Not needed for judging (the annotations define the units); it is needed for link order (Phase 3). |
| `config/symbols.csv` | 5,887 rows | Not consumed today. It should feed names, a globals map for the data check, and conventions for the brief. |
| `config/function_starts_vtable_agent.csv` | 19,562 starts | Used by the importer for functions Ghidra lacks. Ghidra had all 4,250 here, so the Phase 1 polish holds. |
| `config/vtables.csv` | 298 vtables | Needed for the vtable-ICF exemption. |
| `build/progress.json` | 3,017 MATCH | Reference only; decompdecomp recomputes status. |
| `build/permuter/` | 1,594 runs, 2.6 GB | Not portable as is: the scores differ. `best.cpp` could seed `best_source`. |
| `docs/RULES.md`, research docs | | As project instructions (`AGENTS.md`), but they need editing: they name tools a decompdecomp agent can't run. |
| MVP track (`B3_MVP`) | 34 blocks | Carried in the source, inert. |
| ltcgfull / finallink knowledge | | Applies only once Phase 3 exists. |

## 2. Units and names

- **Units:**
  - Use the src TUs as the units. `functions.json` units are just named lists, so this works today.
  - 504 of 521 TUs are contiguous in the original; 17 interleave with a neighbour.
  - Unit names can't keep the tree layout yet: the template's configure.py skip test and `source_of` assume
    `src/auto/`. That's a small template fix, and it would make the trees path-identical.
- **Names: judging doesn't depend on them.** Functions pair through the `// FUNCTION:` annotations, and data
  through original addresses.
- **Names: the agent path does.**
  - forkengine finds a function's definition by name, and only 706 of 4,249 definitions are spelled
    `func_<addr>`. The other **3,543** (`CAIBehaviour::Update`, ...) can't be found.
  - Small fix: fall back to the definition after `// FUNCTION: 0x<vram>`.
  - symbols.csv should give functions.json the mangled names, and the data check a globals map (there are 0
    `// GLOBAL:` annotations in this tree).

## 3. The full trial

- Project creation (Ghidra) 152 s, once. Then adapt 19 s, configure 1 s, ninja `-j 12` on 521 units **4 min 21 s**
  (median 6.1 CPU-s per unit, max 37.6), judge 30 s.
- Disk: 480 MB for the built project (398 MB of LTCG unit build dirs), all on the WSL disk.

| subsystem | fns | harness MATCH | ddc match | agree |
|---|---|---|---|---|
| frontend | 1264 | 840 | 802 | 1226 |
| cg1 | 588 | 491 | 481 | 578 |
| audio | 293 | 231 | 229 | 291 |
| vehicle | 253 | 157 | 149 | 245 |
| gamemodes | 204 | 176 | 175 | 203 |
| render | 187 | 113 | 108 | 182 |
| ai | 157 | 101 | 101 | 157 |
| world | 144 | 93 | 81 | 132 |
| net | 137 | 101 | 83 | 119 |
| game | 125 | 103 | 93 | 115 |
| physics | 125 | 54 | 48 | 119 |
| other (hud, camera, score, app, profile, race, traffic, fx, debug, assets, track, core, input/online) | 773 | 557 | 541 | 757 |
| **total** | **4,250** | **3,017** | **2,891** | **4,124 (97.0%)** |

### Disagreement classes (all are "harness MATCH, decompdecomp not"; none go the other way)

| # | Class | Fns | At fault | Example |
|---|---|---|---|---|
| A1 | The target delinker treats an in-image constant as a data address: struct offsets like 0xE6C80, or masks. Xbox loads at 0x10000, so they look like addresses. Phase 2a's fix covered only immediates pointing into code. | 80 | ddc target | app/worldtime 0x1A8F0: `cmp eax, [ecx+_D_000E6C80]` vs `[ecx+0xe6c80]` |
| A2 | Two relocations in one instruction (a memory operand plus an immediate address). objdiff relates one relocation per instruction. | 34 | ddc objdiff/dll2coff | render2d_001 0x1BF760 |
| B | A byte index table after a jump table, decoded as code | 3 | ddc `scratch_pe._tables` | audio/C_vt_003AD188 0x1407B0 |
| C | **The tables really differ** | 5 | **our harness** | above |
| D | **Swapped callees** | 2 | **our harness** | above |
| E | A vtable folded by whole-program ICF: the harness exempts it, decompdecomp doesn't | 1 | ddc (missing rule) | frontend/screenmgr 0x63B80 |
| F | dll2coff's extent runs over a static callback that has no map symbol | 1 | ddc dll2coff | frontend/online/C_vt_003ABE74 0xA99F0 |

With fixes for A1, A2, B, E and F, agreement would be about **4,248 / 4,250**. Only C and D would remain, and there
decompdecomp is the stricter judge and right.

### Build dependencies

- A src file #included by another unit's driver, or a `harness/common` header: only configure re-runs, and **the
  dependent unit stays stale**.
- Any `include/` header: **every unit rebuilds** (about 4.5 min), which makes edit_file's "undone if it breaks any
  match" check slow.

## 4. What the fork needs for "continue an existing decomp"

| # | Change | Size |
|---|---|---|
| 1 | An importer for an existing src/ + include/ + harness/ tree (adapt_all.py's logic), as `decomp import --existing` / a GUI row | medium |
| 2 | Units keep their tree paths; `src/` without `auto/` (configure skip test, `source_of`, `harness_files`) | small |
| 3 | Harness mode decided per unit, not only by the driver regex | small |
| 4 | Header dependencies: `/showIncludes` + ninja `deps = msvc` | small-medium |
| 5 | Judge class A1: emit the same relocation on our side where our raw field equals the original's, or teach the target delinker which in-image values are constants | small-medium |
| 6 | Judge class A2: dll2coff writes our relocations in the original's terms where the data check resolves them | medium |
| 7 | Class B: byte index tables after jump tables | small |
| 8 | Class F: dll2coff extents from the original's layout | small |
| 9 | Class E: the vtable-ICF exemption (vtables.csv into the project config) | small |
| 10 | Find a function's source by its `// FUNCTION:` address | small |
| 11 | A symbols.csv importer: names, a globals map, conventions | small-medium |
| 12 | NONMATCHING notes into the notes table; permuter `best.cpp` as `best_source` | small-medium |
| 13 | A progress denominator for the game's own code (set aside RenderWare, EA SDK and CRT). Today the report counts 21,238 functions (2,891 = 13.6%); this repo counts 4,254 game functions (71%). | small-medium |
| 14 | AGENTS.md written from RULES.md, keeping only tools that exist there | small (manual) |
| 15 | Phase 3: the XBE export / whole-program link (ltcgfull, finallink, mvplink equivalents) | large |
| 16 | Agent-tool parity for LTCG near-misses | large in total |

## What would be lost if work moved there today

- **Diffs:** harness.py `--show` becomes objdiff rows, with A1/A2 noise.
- **Context:** ctxpack maps only partly onto `find_similar`. tryfn has only compile_and_diff.
- **Conventions:** convprobe maps partly onto the convention brief.
- **Audits:** standinaudit, mixconv, callsiteaudit, retslot, fieldcheck, loopcmp, equiv, floatlits and alignscan have
  no equivalent. They read harness DLLs, and decompdecomp builds DLLs and maps of the same shape, so they could be
  ported.
- **Final link and play:** ltcgfull, finallink/finaldiff, linkctx, mvplink, smoketest, play and memwatch have no
  equivalent.
- **Process:** gate, integrate and landbatch become per-match commits with "undo if it breaks a match" (different,
  not worse; there's no never-paths gate). The progress map has no equivalent.
- **Already equal:** HARNESS-LINK, `.nogl.`, support.lib, the mapping check, the data check. The data check is
  stricter than datacheck.py (class D).

## Recommendation

1. **Now: keep this repo as the source of truth.**
   - Keep `build/ddc_port/run_all.sh` as a second-judge check of the whole tree (about 6 minutes).
   - Fold its two real findings into the harness: compare tables, and check callee identity.
2. **Then the fork fixes:** #5-#9 (judge to about 4,248/4,250), #10, #4, #2, #3. Re-run the trial.
3. **Then pilot:** one subsystem worked by decompdecomp's agents in a project made by the importer.
   - Changed files come back here as a patch, through gate/integrate. That stays one way, because progress.json,
     the final link and the MVP build live here.
   - Compare matches per token with the supervisor rounds.
   - Move more only if it wins, and only after Phase 3 gives decompdecomp a byte-identity proof of its own.

**Risks:**
- Two sources of truth drift, unless the sync is path-identical and one way at a time.
- Judge artifacts (114 functions) hide progress until #5-#9 land.
- Escalation-grade work depends on tools decompdecomp lacks.
- The fork, and upstream's rewrite, keep moving.
- Header edits rebuild everything.
- A project holds extracted game code, so it must stay local.
