# MVP link census (2026-10-06)

Goal: the first XBE built from `src/` (not byte-identical; a base to iterate on). This records what the
whole-program link of `src/` is missing, measured with `python tools/ltcgfull.py --no-data-standins` and
`build/ltcgfull/link.log`.

## State

- Every `src/**/*.cpp` compiles under the game flags (0 compile failures, 494 files).
- The link completes only with `/FORCE:UNRESOLVED`. One hard error was fixed on the way: two different
  functions were both named `SetBlurPassStates` (0x39D60 in render/trackmesh, 0x40F90 in water); the water one is
  now `SetWaterBlurPassStates` (duplicate COMDAT, LNK1179).
- Whole-program matches: 1,787 / 3,774 annotated (harness: 2,416).

## Unresolved symbols: 2,258 unique

| Kind | Count | What closes it |
|---|---|---|
| Data (globals, tables, strings, vtables-as-data) | 1,692 | Generated definitions from the XBE's `.data`/`.rdata` bytes at each symbol's VA and size (`tools/datadefs.py` places definitions in owner TUs; ltcgfull's data stand-ins already generate storage, but zero-filled). Scriptable. |
| Functions | 566 | (a) ~186 known game functions with no body yet (unattempted or `#if 0`); (b) ~360 names with no `config/symbols.csv` entry, mostly the same function declared under two names (placeholder `Func_xxx`/`Slotn` vs a real name, different class or parameter types: "one function, two names" in ltcgfull-gap.md), stand-in-only names and virtual slots whose bodies aren't written. |

Each unresolved function is referenced from only one or two places (the top of the list is 1 reference
each), so the gap is broad, not a few hubs.

Lists: `build/census_funcs.txt`, `build/census_data.txt` (regenerate with the commands above).

## Still to do for an MVP XBE

1. Functions: reconcile the two-name cases by address (script: map every referenced name to a VA through
   annotations/stand-in comments, alias or rename), then draft the remaining bodies (draft-only agents, no
   matching retries).
2. Data: generate initialised definitions from the original bytes.
3. Link as an executable instead of the ltcgfull DLL: add the RenderWare objects and the XDK/CRT libraries
   from the Phase 3 relink, the entry point and `.CRT$XC*` static initialisers (LNK4210 shows the `.CRT`
   section is present but unhandled), then `imagebld` and the signature copy (`tools/xbe_finalize.py`).
4. Iterate: boot it (emulator), fix, and keep tightening towards the byte-identical link.
