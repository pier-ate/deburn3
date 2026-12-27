# mt2: tools/renamemembers.py finished, and tried on the lists of mn1 and mn2

`tools/renamemembers.py` renames members, methods and virtual slots by what clang and VC 7.1 say each token means (mt1's tool). 27 tests, all pass. No source was changed.

**Proof** (scratch copies of wave-i)
- mt1's list (87 of 90 rows, 165 files) and then mn1 + mn2 + the fixes (1821 of 1821 rows, 14859 places, 696 files) were applied. Each time `progress.py` gave 4254/4254 functions and 433/433 of the EA SDK.
- A word-by-word comparison finds only old name -> new name. The one other change is the driver edited by hand (below). Not tried: the final link, and a build of port/ (clang parses it, cl does not).
- After that run the text step got one more rule (names with an address in comments and config, 71 more places in 8 files). It was dry-run on wave-i only; it does not touch code.

**How to apply the lists**
1. Copy `build/names/mt2_screenmgr.drv.cpp` over `harness/frontend/screenmgr.drv.cpp` (it adds the macros ENTRY0 to ENTRY3 for the debug-menu entries).
2. `python tools/renamemembers.py build/names/mn1.csv build/names/mn2.csv build/names/mt2_fix.csv --rest build/names/mt2_rest.csv` (dry run, 6 to 7 minutes, up to 25 when memory is short), then `python tools/renamemembers.py --apply-plan` (13 s).
3. `python tools/applynames.py --batch 1 --csv build/names/mt2_rest.csv`, then with `--apply`: the 44 functions and 36 globals of the two lists, no constants. Its dry run on the renamed copy has no error. Globals can move .bss, so commit them apart.
4. `progress.py`, then a full link.

**Rejected on wave-i as it is**: 10 of 1809 rows, all for one reason. `SLOT0`, `SLOT1`, `SLOT2` and `SLOT3A` in screenmgr.drv.cpp serve screens and debug-menu entries, which get different names: `CScreen`, `CScreenI12`, `CScreenItemI14` and `CScreenItemI15` Slot0; `CScreen`, `CScreenI12` and `CScreenItemI15` Slot1; `CScreenItemI15` Slot2; `CScreenItemI14` and `CScreenItemI15` Slot3. With step 1 they go in unchanged. `mt2_fix.csv` has them, and two new rows: `CB3CrashAftermathPage` Slot0 and Slot1 (no base class, same macros).

**Mistakes repaired in the tool**
- libclang answers for a header that an `#if` left out, with a cursor of something else: wrong classes and false rejections. Only files the unit reads count now.
- A new name that was hidden inside any `#if`, include guards too, was passed over. In port/, which cl does not check, that would have been silent.
- Members declared by a macro (`DECLARE_WIDGET_METHODS`) were not seen. `#line` marks inside macro arguments broke the scratch code. One error rejected every row with the same old name.
- Two classes with the same old and new name may share a macro or template. Two structs with one name in different files no longer clash.
- Writing is all or nothing (tested with a failing copy), and is refused if a file that matters changed since the dry run.

**Speed**: mt1's list took 1087 s; mn1 + mn2, 20 times as many rows, take 349 to 386 s. Six jobs, one while less than 1.5 GB is free (the same work then took 1500 s); a unit is compiled again only if its text changed; clang skips units that have nothing to add.

**Limits**
- Bare names in comments that could mean several classes stay (38, in report.tsv). 21 tokens are "left": parameters, macros that no unit uses, and `harness/world/trafficroute_real.h`, which no unit includes (it keeps the old names).
- Two classes with one name in different files are one class to the tool. Strings are not changed. docs/ is not touched.
