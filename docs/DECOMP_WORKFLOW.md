# Decompilation workflow (Phase 4)

How to turn game functions into matching source. Read `docs/research/ltcg-matching.md` and
`docs/research/flags-investigation.md` first. They hold the matching rules this workflow depends on.

## Layout

| Path | What | Committed |
|---|---|---|
| `src/<subsystem>/<file>.cpp` | Game source, one file per original translation unit (paths from `config/tu_split.csv`) | yes |
| `include/<subsystem>/<name>.h` | Shared types and declarations | yes |
| `harness/<subsystem>/<file>.drv.cpp` | Harness driver: `extern "C" __declspec(dllexport) HarnessEntry()` with call sites shaped like the originals, plus stand-in definitions of globals owned by other TUs | yes |
| `harness/<subsystem>/<file>.<name>.cpp` | Optional extra stand-ins, e.g. callees from other TUs that must keep their real register usage | yes |
| `build/decomp/<subsystem>/<file>.c` | Ghidra pseudo-C for every function in the TU, with callers. Reference only. Regenerate with `python tools/ghidra_decompile.py` | no |

## Annotating source

Put the original address directly above each function, as `// FUNCTION: 0x<va>`. Comments may sit
between the annotation and the definition. The harness derives the map symbol from the definition.
Operators, constructors and destructors need it spelled out:

```cpp
// FUNCTION: 0x00017390
bool CRaceObj::Is390()

// FUNCTION: 0x00015790 ??0CRaceObj@@
CRaceObj::CRaceObj()
```

## The loop

1. **Pick a TU** from `config/tu_split.csv`. Prefer high confidence and small size to start with.
2. **Read** its `build/decomp/…c`, the disassembly (`python tools/xbedis.py orig/default.xbe 0x<va> 80`),
   and the callers (`--callers 0x<va>`). Dump constants, tables and strings with `python tools/xbedata.py 0x<va> N --as float|ptr|str|…`. Check `config/symbols.csv`, `config/vtables.csv` and the
   research docs for names and types.
3. **Write the functions** in `src/…cpp`, with the types in `include/`. Aim for **plausible original
   source**: readable, typed, idiomatic 2004 C++ (no exceptions, no RTTI, no STL), shaped to match.
4. **Write the driver.** Its call sites should look like the real ones: what the caller has in
   registers, and how it uses the result. Define stand-ins for globals owned by other TUs here, not
   in `src/`.
5. **Run** `python tools/harness.py src/x/y.cpp harness/x/y.drv.cpp [extra stand-ins] --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show`
   and iterate until it reports `MATCH`. Add `--dump <symbol-substring>` (repeatable) to see the code LTCG built for any
   function in the case, e.g. a stand-in or `HarnessEntry`, which shows the convention it chose.
6. **Check progress** across the tree with `python tools/progress.py [filter]`. `python tools/ltcgfull.py` links *all*
   of `src/` together with LTCG and diffs every annotated function. Functions whose callers aren't decompiled
   yet are expected to differ there; the count rises with coverage.

## Rules of thumb (short list; the research docs have the evidence)

- **The flags are fixed:** `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.
- **Under LTCG, callers shape the callee.** Register choice for `this` and arguments, bool returns,
  and what callee-saved registers callees clobber all depend on the callers.
- **Statement order shows in load order.** `if (a && b) return true; return false;` is not
  `return a && b;`.
- **Floats:** float abs, floor and atan are inline-asm helpers (x87), not CRT calls. Float→unsigned
  goes via `_ftol2`.
- **Copy a float parameter to a local** before taking its address. Otherwise it stays on the stack
  and loses the XMM0 convention.
- **Object model:** no virtual destructors, no heap-allocated polymorphic objects. Every object lives
  in a global container or is a constant-initialised global. Virtual calls pass `this` in ECX.
- **Header constants** (`const float` from other constants) are per-TU dynamic initialisers. The
  `.CRT$XCU` table depends on them, so define them the way the header blocks in
  `xcu-segmentation.md` show.

## Stand-ins and calling conventions (the hard part)

The pilots found that most effort goes into stand-in callees, because the callee's convention
shapes the caller's code.

- **Callee uses the standard convention** (`push` arguments; `this` in ECX or pushed): pin the
  stand-in by taking its address with `harness/common/pin.h` (`PIN_FUNC` / `PIN_METHOD`). LTCG keeps
  declared conventions for address-taken functions. Pinned stand-ins must also *clobber* EAX/ECX/EDX
  (e.g. via an indirect call inside them), or LTCG keeps caller values live across the call
  (`harness/net/voip_standins.h`).
- **Callee uses a custom register convention:** the stand-in must have the same *body shape*,
  i.e. the same registers read and clobbered (a copy of a callee came out byte-identical in the
  render pilot). Better still, decompile the callee first.
- **Work bottom-up.** Decompile callees before callers where you can. A matched callee is the
  perfect stand-in, and `harness/<path>.<name>.cpp` files can `#include` another TU's source.
- **Tail calls** (`jmp other_function` at the end) are handled by the harness.
- `_purecall`, `_ftol2`, `_chkstk`, `atexit`, `memset` and `memcpy` stubs are supplied automatically.

## When it won't match

After a reasonable number of attempts (about 15 variations), leave the best attempt in place. Mark
the annotation `// FUNCTION: 0x<va>  (NONMATCHING: <what differs>)` (the harness still compiles and compares it) and move on. Record anything
learned in `docs/research/ltcg-matching.md`.

## Parallel work (subagents)

- **Ownership:** one agent per set of TUs. Agents write only their own `src/`, `harness/` and
  *new* `include/` headers.
- **Shared headers:** shared types used across subsystems go in a new header named for the class.
  Report needed edits to existing shared headers instead of making them.
- **No git:** agents don't commit; the integrating session reviews and commits.
- **Scratch space:** agents keep throwaway scripts and builds in their own folder, `build/agent_<name>/`, never in a
  shared scratchpad (parallel agents overwrote each other's helpers in the pilot).
- **Ghidra:** agents never open the Ghidra project (it's single-process). They use `build/decomp`
  and the CSVs in `build/map` and `config/`.
