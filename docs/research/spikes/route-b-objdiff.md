# Spike: objdiff as the judge instead of tools/harness.py

Route B spike 3 of 3 (plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md), Phase 2 "Judge parity"; also
[../decomp-wtf.md](../decomp-wtf.md) "Route A" item 4). Date 2026-10-18. Prototype scripts (untracked):
`build/spike_objdiff/` (common, run_harness, mkobj, compare, summarize, table, diag, mutations, synth/), full
per-function table `build/spike_objdiff/function_table.md`.

Question: if objdiff judged each function, as decompdecomp's fork mode does (objdiff 100% = match, options
`functionRelocDiffs: none`, `combineDataSections`, `combineTextSections`), would its verdicts agree with the harness?

## Verdict

**They agree, except on exactly the two things the harness adds on top of instruction masking.**

- **On 195 real functions (12 TUs: 140 harness MATCH, 55 differs), objdiff with decompdecomp's options agrees with
  every verdict:** 140 both match, 55 both differ, 0 disagreements, under all three relocation naming schemes tried.
  Under `functionRelocDiffs: none`, objdiff ignores relocation targets. None of the 55 is a near-miss that objdiff
  rounds to 100 (the lowest is 3.41%, for 0x18C940).
- **It is a weaker judge.** With `none`, objdiff passes at 100%:
  - an inconsistent address mapping, in a real harness build where the harness says `differs` ("instructions agree
    but addresses map inconsistently");
  - swapped globals or callees;
  - an operand 4 bytes off (the neighbouring member);
  - swapped float constants that tools/datacheck.py flags `DATA? WRONG`.

  It catches only a missing or extra relocation, where a raw number stands against a relocated operand. No current
  harness MATCH has such a defect (datacheck --all: 0 errors over 3010 MATCHes), so today the verdicts agree, but
  objdiff+`none` wouldn't stop one landing.
- **objdiff's defaults (`functionRelocDiffs: name_address`) can enforce the mapping**, but only if relocation targets
  on both sides are named by original address *from independent evidence*. The best scheme ("sym", below) names data
  through the map symbol and the address `src/` declares for it, as datacheck does. It caught both real-build
  synthetic defects. Cost: 19 of the 140 harness MATCHes read below 100% (99.67-99.998%). All 19 are naming gaps, not
  code differences.
- decompdecomp's own extra check, `forks/literals.py` (it compares the constants a 100% function loads), is ELF-only.
  On COFF it returns "no verdict", so for Xbox it adds nothing.

**Consequence for an LTCG mode:** objdiff+`none` is a sound progress metric (its 100% set equals the harness MATCH set
on real code) but not a sufficient landing gate. The gate needs the harness's `mapping_conflicts` plus datacheck, or
objdiff with `name_address`, an independent naming pass and a list of accepted naming gaps. This confirms the
"stricter judge as an option" plan.

## Sample

Fresh harness runs, flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. No source changed during any build: the sha1 of
src, driver and extras was checked before and after each one.

| TU | fns | harness MATCH | why picked |
|---|---|---|---|
| game/game_004 | 3 | 3 | all MATCH, small |
| camera/tracklookup | 6 | 6 | all MATCH; table loops (one-past-the-end pointer) |
| ai/ai_004 | 3 | 3 | all MATCH; base of the synthetic cases |
| race/replaycamerastate | 2 | 1 | mixed; jump table (0x168E50, MATCH) |
| ai/aiarbitrator | 7 | 6 | mixed |
| net/redteamcount | 2 | 2 | datacheck WRONG? findings (s_flaggedPlayers/s_players) |
| camera/placedcamera | 2 | 1 | mixed |
| assets/assets_007 | 3 | 3 | all MATCH, no relocations at all |
| vehicle/vehiclemodel | 34 | 23 | historical mapping-conflict function 0x18C940 (now differs on instructions) |
| vehicle/aicarphysics | 19 | 14 | WRONG? findings; jump table |
| score/score | 73 | 55 | historical mapping conflict 0x197040; 2 jump tables; a 7.9 KB function |
| race/crashcamera | 41 | 23 | WRONG? findings; 3 jump tables |
| synth/ai_004_control | 1 | 1 | StartFlash copy with a reduced driver (control) |
| synth/ai_004_split | 1 | 0 | planted: read one global, write another -> harness "addresses map inconsistently" |
| synth/ai_004_swap | 1 | 1 | planted: g_k3A2D50/g_k3A69BC swapped -> harness MATCH + 2x `DATA? WRONG` |

No current harness output has "addresses map inconsistently": the historical cases (0x197040, 0x18C940, esc151's
g_widgetMgrStorage overlap) were fixed, hence the synthetic copies built by the real harness.py.

## Agreement

Functions at 100% per TU under each set-up. ddc = decompdecomp's options; default = objdiff's defaults
(`name_address`, no section combining):

| TU | fns | harness | pair/ddc | sym/ddc | map/ddc | pair/default | sym/default | map/default |
|---|---|---|---|---|---|---|---|---|
| game/game_004 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 1 |
| camera/tracklookup | 6 | 6 | 6 | 6 | 6 | 4 | 5 | 0 |
| ai/ai_004 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 0 |
| race/replaycamerastate | 2 | 1 | 1 | 1 | 1 | 1 | 1 | 0 |
| ai/aiarbitrator | 7 | 6 | 6 | 6 | 6 | 6 | 6 | 1 |
| net/redteamcount | 2 | 2 | 2 | 2 | 2 | 2 | 0 | 0 |
| camera/placedcamera | 2 | 1 | 1 | 1 | 1 | 1 | 1 | 0 |
| assets/assets_007 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 2 |
| vehicle/vehiclemodel | 34 | 23 | 23 | 23 | 23 | 23 | 18 | 8 |
| vehicle/aicarphysics | 19 | 14 | 14 | 14 | 14 | 14 | 11 | 1 |
| score/score | 73 | 55 | 55 | 55 | 55 | 55 | 50 | 17 |
| race/crashcamera | 41 | 23 | 23 | 23 | 23 | 22 | 20 | 6 |
| synth/ai_004_control | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 |
| synth/ai_004_split | 1 | **0** | **1** | **1** | **1** | **1** | 0 | 0 |
| synth/ai_004_swap | 1 | 1 (+DATA? WRONG) | 1 | 1 | 1 | 1 | **0** | 0 |

Over the 195 real functions:

| judge | both match | both differ | harness-only match | objdiff-only match |
|---|---|---|---|---|
| objdiff ddc (any naming) | 140 | 55 | 0 | 0 |
| objdiff default, pair naming | 137 | 55 | 3 | 0 |
| objdiff default, sym naming | 121 | 55 | 19 | 0 |
| objdiff default, map naming | 34 | 55 | 106 | 0 |

## The disagreements and their causes

**ddc vs harness:** only the synthetic cases. ai_004_split: objdiff 100%, while the harness reports `orig 0x4a1e24 ->
new 0x10013664 and 0x10003018` (one original global became two of ours); `none` never compares relocation targets.
ai_004_swap: both MATCH, and only datacheck sees the swap.

**default vs harness (harness-only matches), all naming gaps:**
- **pair naming (3):**
  - A one-past-the-end pointer: IsSpecialEvent 0x158610 ends its loop with `cmp eax, 0x39e8d0`, the table's end.
    Ours lands where `g_trackVariants` starts, and the first pairing wins, so 0x158640 and 0x1586A0's real
    g_trackVariants references get the wrong name. The harness pairs per function and is right not to flag it.
  - Duplicated float-pool constants in race/crashcamera 0x1666A0: the game's LTCG pool holds one value at both 0x3B1770 and
    0x3B1E0C, and ours has one `__real@`.
- **sym naming (19):**
  - 11 functions use harness stand-in storage with no declared original address (`u_g_playerFlowsStorage`,
    `u_g_trackerStorage`, `u_g_netSessionStorage`, ...).
  - 6 use statics or consts that LTCG placed after a global, so ours resolves to "wrong symbol + offset". These are
    exactly datacheck's `WRONG?` (low-confidence) findings: net/redteamcount 0xFEE80/0xFEEA0, vehicle/aicarphysics 0x105AA0/0x105FC0,
    race/crashcamera 0x165140/0x164480.
  - 1 is the one-past-the-end pointer and 1 the duplicated pool constant.
- **map naming (106):** naming only (harness map names against the original's `a_<va>`).

## Planted defects (one per TU and kind, in harness MATCHes, applied to the base object)

| defect | objdiff ddc | objdiff default | harness (by its rules) |
|---|---|---|---|
| swap two external targets | 0/7 | 7/7 | misses if each is used once (pairs stay 1:1); datacheck catches named globals with known addresses |
| swap two callees defined in the same object | 0/1 | **0/1** | misses |
| 2nd reference to the same global retargeted ("split") | 0/5 | 5/5* | catches (mapping_conflicts) |
| DIR32 addend +4 (neighbouring member) | 0/7 | 7/7 | masks; datacheck catches only named globals with known addresses |
| relocation dropped, raw constant left | 7/7 | 7/7 | catches |

\* The mutation renames after naming. In a real build the pair scheme hides the split, because both of our
addresses pair with the same original address. Only the independent sym naming caught the real one.

The in-object callee swap passes even objdiff's defaults. Each `/Gy` function sits in its own section at offset 0,
and `name_address` apparently accepts relocations whose section-relative targets are equal. This is inferred, not
verified in objdiff's source. It matters for real MSVC objects too: a candidate objdiff issue.

## Relocation naming schemes

Function symbols on both sides are our mangled names, from the harness map, chosen by the FUNCTION annotation's
symbol substring as harness.py does. Relocation targets were named three ways:

- **pair:** target side `a_<orig va>`. Base side: TU functions by name, then the original address the harness's
  `compare()` pairs each of our addresses with over the whole TU (first pairing wins), else `b_<ours>`.
  - Under `name_address` this is a per-TU consistency check, stricter than the harness's per-function one, so it
    raises false alarms.
  - It is circular: the names come from the code being judged, so it can't catch the harness's main
    mapping-conflict case.
- **sym** (recommended if objdiff is to judge): base data addresses are resolved via the map (nearest public symbol
  outside .text, plus offset). That symbol goes to the original address `src/` declares for it
  (`datacheck.expected_addresses()`: symbols.csv, `// 0x...` comments), giving `a_<addr+off>`. Unknown named globals
  become `u_<name>`. Code targets, `__real@`, `??_C@` and vtables fall back to the pairing.
  - It is independent evidence for data.
  - 11 of its 19 false alarms go away once harness stand-in storage gets declared addresses. The other 8 need
    datacheck's heuristics: next object minus k, earlier object plus offset, past the end of an object.
  - Naming callees independently needs VA -> mangled-name data for stand-ins, which the repo doesn't have in
    machine-readable form.
- **map:** the naive dll2coff: useless with `name_address`, irrelevant with `none`.

With decompdecomp's `none`, naming doesn't matter at all. objdiff accepts any relocation target, any addend, and even
a relocation on one side only, as long as the operand forms line up.

## objdiff-cli usage that worked (v3.8.2, sha256 36d229ac... verified)

```sh
B=build/spike_objdiff/bin/objdiff-cli-windows-x86_64.exe
# one call per object and option set: the JSON's right.symbols[] has match_percent for every function of the object
$B --no-color diff -1 target.obj -2 base.obj -o - --format json \
   -c functionRelocDiffs=none -c combineDataSections=true -c combineTextSections=true '?Jolt@CInput@@QAEXHHMMMMI@Z'
# objdiff defaults: the same without -c (functionRelocDiffs defaults to name_address)
# progress report (what decompdecomp's sync reads): objdiff.json with units[{name,target_path,base_path}]
$B --no-color report generate -p build/spike_objdiff/report_proj -o report.json -f json-pretty
$B --no-color report generate -p ... -o report_default.json -c functionRelocDiffs=name_address
```

Each diff call takes well under a second. 90 calls (15 TUs x 3 naming schemes x 2 option sets) took under a minute.
objdiff reads hand-made i386 COFF without complaint:
- one `.text` section per function (flags 0x60500020);
- DIR32 (0x06) and REL32 (0x14) relocations with implicit addends;
- external symbols of class 2;
- jump tables as `.rdata` sections.

## What a production dll2coff + target delinker needs

- **Function extents:** both sides use harness.py `func_insns` (target: next start from `original_function_starts()`;
  base: next map symbol), so objdiff judges the harness's bytes. A production delinker must use the same vetted start
  set (config/function_starts_vtable_agent.csv), or the two judges compare different byte ranges.
- **`/Gy` padding:** the extent stops at the last instruction, so `int3`/`lea ecx,[ecx]` padding is never in a symbol.
  Alignment padding inside a function (before a loop head, e.g. 0x15864D) is code on both sides and compares fine.
- **Jump tables:** 8 functions had them (0x168E50, 0x18D0E0, 0x104E20, 0x199AB0, 0x1994D0, 0x164200, 0x1655A0,
  0x164DB0).
  - Each table is cut into its own `.rdata` section: the `jmp [reg*4+table]` displacement is a DIR32 against it, and
    each entry is a DIR32 against the function symbol + case offset.
  - The verdicts agreed on all 8. Neither judge compares table contents.
  - Tables are found only by the `jmp [reg*4+disp]` pattern. A table reached through a register loaded elsewhere
    would be missed.
- **Relocations, base side:** DIR32 sites from the DLL's `.reloc` table (a disassembly cross-check found no
  disagreement in 198 functions); REL32 from rel32 call/jmp/jcc leaving the function. Short (rel8) branches leaving a
  function can't carry a relocation; none occurred, but the delinker must flag them.
- **Relocations, target side:** the XBE has no reloc table, so they come from disassembly (in-image disp/imm ->
  DIR32), as tools/relocs.py does. A constant that happens to fall in the image range becomes a false relocation:
  objdiff+`none` would hide a wrong value there, while `name_address` would flag it.
- **Addresses inside the function** (jump-table base, `push offset label`) relocate against the function symbol plus
  offset, not an external name.
- **One-past-the-end pointers and `array - k` displacements:** a `.reloc` entry gives only an address, and the nearest
  symbol below it is the next object. Use datacheck's heuristics or the original's symbol sizes.
- **COMDAT/ICF folding:** the harness link's `/OPT:REF` also folds identical COMDATs in link 7.1. Two stand-ins folded
  into one address need per-original-address names to be seen. The game's own whole-program ICF (identical vtables
  merged) is the reverse case and must stay a note, not a failure.
- **Literals:** the game duplicates some pool constants, so naming literals by value or by first pairing gives false
  alarms. Compare the loaded values instead (datacheck FLOAT/STR, or a COFF port of decompdecomp's literals.py).
- **Data in .text:** apart from jump tables, none in the sample.
- **LTCG register conventions** aren't a delinking problem: they're in the bytes, and both judges compare
  instructions.
