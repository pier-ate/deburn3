# Route B Phase 2a: an LTCG mode for Xbox games in decompdecomp (2026-10-18)

Fork github.com/pier-ate/decompdecomp, branch `xbox-ltcg` (from `xbox` at `d71e38a`), commit `376c1a7`, pushed.
Plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md) Phase 2. Proof scripts (untracked): `build/ddc_ltcg/`.

## Verdict

**The pipeline reproduces the harness exactly.** We copied 15 of this repo's matched TUs (207 functions, 149
harness MATCH) into a scratch LTCG project made from `orig/default.xbe`. They include 9 jump tables, 3 HARNESS-LINK
units and 9 functions Ghidra lacked. decompdecomp's verdict (objdiff with its judge options, plus the new mapping
check) agrees with fresh `tools/harness.py` runs on **207/207: 149 match on both sides, 58 differ on both**.

The new address-mapping check catches the objdiff spike's planted split global with the harness's exact message.
Like the harness, it passes the swapped-globals case, which only datacheck catches.

## Design

| File | What |
|---|---|
| `forks/ltcg.py` (new) | The LTCG CL flags (`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /W3 /D_XBOX /DNDEBUG`; `/GL` is added per harness unit), the driver skeleton, and `prepare()`, which turns LTCG on in the template and writes `harness/<unit>.drv.cpp` for every game unit. Its docstring lists ideas for detecting LTCG. |
| `pc_template/tools/ltcg.py` (new) | Ninja rules; `support.lib` (the CRT stubs of harness.py's `build_support`); `HarnessEntry` detection; `// HARNESS-LINK:` parsing. |
| `pc_template/tools/dll2coff.py` (new) | Cuts the unit's functions out of the DLL into COFF and writes the mapping check `<obj>.ltcg.json`. |
| `pc_template/tools/configure.py` | An `LTCG = False` setting and one delimited block: harness units get ltcg rules instead of the plain `cl` rule. |
| `scratch_pe.py` | `write_project(prepare=, manifest=)` hooks, and three delinker fixes in `analyse` (below). |
| `scratch_xbe.py` | `create(ltcg=None)` (or `DECOMP_XBOX_LTCG=1`); the manifest gets `"ltcg": true`. |
| `objdiff.py` | `mapping_conflicts()`. Conflicts join `FunctionDiff.literals`, the existing "100% but not a match" list, so attempts, scores and notes in forkengine follow them unchanged. |

**Build graph, per unit.** A unit is in harness mode when its driver defines `extern "C" ... HarnessEntry(`. The
skeleton leaves it commented out, so units start plain.

```
src/auto/U.cpp + harness/U.drv.cpp + harness/U.*.cpp  --cl /GL (*.nogl.* without)-->  objs
objs + support.lib  --XDK Link.Exe /DLL /NOENTRY /NODEFAULTLIB /OPT:REF /LTCG /MAP + HARNESS-LINK-->  U.dll, U.map
U.dll + U.map + functions.json  --dll2coff-->  build/V/src/auto/U.obj (objdiff's base) + U.ltcg.json
```

- The XDK's own Link.Exe and Lib.Exe run through wibo-xbox on Linux; the msvc pack's cl.exe compiles.
- configure.py re-runs when anything under harness/ changes.

**dll2coff:**
- It finds the unit's functions in the map through `// FUNCTION: 0x<va> [symbol]`, with the harness's symbol_hint,
  or through `// TARGET` lines.
- Extent: from the symbol to the next map symbol, less trailing 0xCC.
- Relocations:
  - DIR32 from the DLL's `.reloc`; a value inside the function becomes a `$L<orig va>` label, as on the target side;
  - REL32 for every rel32 call, jmp or jcc leaving the function.
- Disassembly stops at the first jump table, as `scratch_pe._tables` does.
- It is written by the template's own `delink.coff()`, so both sides share one writer: a section per function, with
  jump tables inside.
- Function symbols get the original's names; other references get map names (or `func_`/`D_` names via `names.py`'s
  scheme). With `functionRelocDiffs: none`, reference names don't affect verdicts.

**Three target-side delinker bugs the proof found** (fixed in `analyse`; they benefit plain projects too, and
importing Burnout 3 now gives 908 source files instead of 981):
1. **An in-image immediate inside code is a constant, not a relocation, unless it's a function start or one of the
   function's own labels.** Xbox images load at 0x10000, so masks like `and edx, 0x70000` / `cmp edx, 0x20000`
   (render2d/packedtexture 0x1C8E20, graphicsmgr 0x3D500/0x3D620) became target-only DIR32s: objdiff read 99.5% where the harness
   said MATCH.
2. **A body cut inside its last instruction is extended to that instruction's end.** Ghidra ended vehicle/aicarphysics
   0x104D30 one byte before the end of its tail-call `jmp`.
3. **A body that runs over int3 padding into a function Ghidra missed stops before the padding** (score 0x199080 /
   0x1991B0).

## Acceptance (run p7, Ghidra's extents; run v6 with the vetted starts is identical)

| TU | fns | harness MATCH | objdiff 100% | mapping conflicts at 100% | decompdecomp match | agree | why picked |
|---|---|---|---|---|---|---|---|
| game/game_004 | 3 | 3 | 3 | 0 | 3 | 3/3 | small, all MATCH |
| camera/tracklookup | 6 | 6 | 6 | 0 | 6 | 6/6 | one-past-the-end table pointer |
| race/replaycamerastate | 2 | 1 | 1 | 0 | 1 | 2/2 | jump table |
| cg1/render2d/packedtexture | 3 | 3 | 3 | 0 | 3 | 3/3 | HARNESS-LINK d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED |
| physics/vehicledamage | 3 | 2 | 2 | 0 | 2 | 3/3 | HARNESS-LINK |
| ai/ai_004 | 3 | 3 | 3 | 0 | 3 | 3/3 | base of the planted cases |
| ai/aiarbitrator | 7 | 6 | 6 | 0 | 6 | 7/7 | mixed |
| net/redteamcount | 2 | 2 | 2 | 0 | 2 | 2/2 | datacheck WRONG? findings |
| assets/assets_007 | 3 | 3 | 3 | 0 | 3 | 3/3 | no relocations |
| vehicle/aicarphysics | 19 | 14 | 14 | 0 | 14 | 19/19 | jump table, `.inc` stand-in |
| render/graphicsmgr | 6 | 4 | 4 | 0 | 4 | 6/6 | HARNESS-LINK |
| camera/placedcamera | 2 | 1 | 1 | 0 | 1 | 2/2 | mixed |
| vehicle/vehiclemodel | 34 | 23 | 23 | 0 | 23 | 34/34 | 8 functions Ghidra lacks |
| score/score | 73 | 55 | 55 | 0 | 55 | 73/73 | 2 jump tables, a 7.9 KB function |
| race/crashcamera | 41 | 23 | 23 | 0 | 23 | 41/41 | 3 jump tables |
| **total** | **207** | **149** | **149** | **0** | **149** | **207/207** | |

- Over the 206 functions cut: 2,657 target relocations and 1,683 address pairs checked.
- The 2 mapping conflicts found were in functions that differ anyway (misaligned instructions pair unrelated
  relocations).
- Earlier runs' disagreements were all caused by the three delinker bugs above, or by stand-in headers and `.inc`
  files the copy script missed.

Planted cases (the objdiff spike's `synth/`, real builds):
- control: matched;
- split global: objdiff 100%, mapping check `orig 0x4A1E24 -> yours 0x10013664 and 0x10003018`, so **not a match**
  (as the harness);
- swapped globals: matched on both sides; only datacheck catches it.

## How it gates

- **Now:** an LTCG function counts as matched only with objdiff 100% **and** no mapping conflict (in
  `FunctionDiff.matched`, so attempts, kept scores and commits follow it).
- **Not yet:**
  - objdiff's progress report (`report generate`) still counts objdiff's 100% alone; the sync should subtract
    conflicts read from the `.ltcg.json` sidecars;
  - there's no vtable-ICF exemption, unlike the harness's note;
  - `/FORCE:UNRESOLVED` addresses aren't wildcarded.

## Tests

`tests/test_ltcg.py`, 8 tests:
- dll2coff on a hand-made PE32 DLL;
- annotation parsing, HarnessEntry detection and HARNESS-LINK;
- `ltcg.prepare`;
- the three `analyse` fixes;
- an end-to-end test with the real XDK (it skips without it). A homemade two-file "game" is built `/GL` + `/LTCG`.
  `Accumulate` gets a register convention: compiled alone it reads below 100%. With the driver calling it like the
  game, it's **matched**. Retargeting one global read keeps objdiff at 100% but makes it not a match.

Full suite: 182 passed, 164 skipped, 0 failed.

## Phase 2b

- **Agent tools:**
  - convention evidence in the brief (original call sites with their eax/esi/edi/ebx/ecx loads and pushes, and the
    callee's registers read before written; `tools/convprobe.py` is the model);
  - a `dump` view of what the harness link made (harness.py `--dump`).
- **Stand-in authoring help:** generate stand-in declarations from the unit's external references, with the
  original's addresses; shared stand-in headers; mark the callees that need `.nogl.`.
- **LTCG detection at import,** plus a GUI/CLI switch (today `DECOMP_XBOX_LTCG=1` or `create(ltcg=True)`).
- **Data-operand check** (datacheck or a COFF port of `literals.py`). decompdecomp's `D_<addr>` names already carry
  the original address.
- **Report integration** (subtract mapping conflicts), and forkengine's "loaded constants differ" wording for
  mapping findings.
- **Function finding:** Ghidra lacked 9 of the 207 starts (Phase 1 follow-up).
- **Untested:** a first build with hundreds of drivers; the permuter, twins and rooms on LTCG units; Windows-native
  configure.
