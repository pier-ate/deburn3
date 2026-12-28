# Decompilation workflow

**Every function of the game matches now** (4,254 of 4,254), so nobody starts one from nothing any more. This page is for reworking a function, or a whole
file, so that it still matches, and it explains what the folders and tools are for. If you are new here, read [CONTRIBUTING.md](CONTRIBUTING.md) first: it has
the set-up. The short loop for a function that exists:

1. Change it, then `python tools/tryfn.py 0x<va>`. It builds the file with its driver and stand-ins and prints MATCH or the rows that differ.
2. `python tools/tryfn.py 0x<va> --variants FILE` tries several versions at once without touching `src/`.
3. `python tools/progress.py --no-map <file>` checks the whole file.

The rest was written while the functions were being decompiled ("Phase 4"); the sections about picking a file and about agents are from that time.

How to turn game functions into matching source. The rules this workflow depends on, with their evidence, are in
`docs/research/ltcg-matching.md` and `docs/research/flags-investigation.md`: long notes to search when a function does not match,
not to read first.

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
bool CB3Game::IsTeamCrashTwoPlayer()

// FUNCTION: 0x00015790 ??0CB3Game@@
CB3Game::CB3Game()
```

## The loop

1. **Pick a TU** ("translation unit": one `.cpp` file with its headers) from `config/tu_split.csv`. Prefer high confidence and small size to start with.
2. **Read** its `build/decomp/…c`, the disassembly (`python tools/xbedis.py orig/default.xbe 0x<va> 80`),
   and the callers (`--callers 0x<va>`). Dump constants, tables and strings with `python tools/xbedata.py 0x<va> N --as float|ptr|str|…`. Check `config/symbols.csv`, `config/vtables.csv` and the
   research docs for names and types.
3. **Write the functions** in `src/…cpp`, with the types in `include/`. Aim for **plausible original
   source**: readable, typed, idiomatic 2004 C++ (no exceptions, no RTTI, no STL), shaped to match.
4. **Write the driver.** Its call sites should look like the real ones: what the caller has in
   registers, and how it uses the result. Define stand-ins for globals owned by other TUs here, not
   in `src/`.
5. **Run** `python tools/harness.py src/x/y.cpp harness/x/y.drv.cpp [extra stand-ins] --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show`
   and iterate until it reports `MATCH`. All `harness/x/y.*.cpp` files belong on that line, or the link fails with unresolved
   symbols; `tools/tryfn.py 0x<va>` finds them itself. Add `--dump <symbol-substring>` (repeatable) to see the code LTCG built for any
   function in the case, e.g. a stand-in or `HarnessEntry`, which shows the convention it chose.
   To try many shapes of one function at once: `python tools/variants.py <tu> 0x<va> variants.txt` (blocks separated by
   `=== name` lines); it reports MATCH or the diff size for each.
6. **Check progress** across the tree with `python tools/progress.py [filter]`. `python tools/ltcgfull.py` links *all*
   of `src/` together with LTCG and diffs every annotated function. Functions whose callers aren't decompiled
   yet are expected to differ there; the count rises with coverage.
   progress.py is incremental: it skips TUs whose inputs (src, harness files, transitive #includes, flags, harness
   tools) hash the same as in build/progress_cache.json, always merges into the ledger build/progress.json (also with
   `--json other`), and `--force` rebuilds everything.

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

**Read `docs/research/ltcg-conventions.md`.** In short:
- **A function's custom convention is the output of its *own* register allocation,** compiled bottom-up.
  Callers don't change it. Each parameter arrives where the function keeps it at entry.
- **A parameter goes on the stack** if its address is taken, it's named in inline asm, its first use is a
  memory operand or byte/word-width, it's first used late or only on one branch, or it's used once after a call.
  `double`, `__int64` and structs by value always go on the stack.
- **Scratch-register parameters** take EAX, ECX, EDX in declaration order, unless the first use demands one
  (a shift count gets ECX).
- **A parameter used twice or more after a call** gets ESI, EDI, EBX (last-declared parameter first). It arrives
  directly only if the callee never writes that register.
- **Callee-pop** comes only from the declared convention: member functions, `__stdcall`, `__fastcall`.
- **A stand-in's clobber set is part of its interface:** callers depend on exactly which registers it touches.

Tools:
- `python tools/convprobe.py xbe 0x<va> [--callers N]` shows the original's convention.
- `python tools/convprobe.py match <src> <drv> [stand-ins]` compares the conventions in your build with the original's.
- `include/core/conv.h` has `CONV_STACK(p)`, `CONV_STACK_THIS()` and `CONV_STACK_ASM(p)`, which pin a parameter
  to the stack *without emitting code*. Use them in **stand-ins**. In game source, prefer shaping the body naturally.

Stand-in recipe:
1. Pin every parameter the original takes on the stack.
2. Use scratch-register parameters first, before any call.
3. Use callee-saved ones twice after an opaque `g_fp()` call.
4. Always include an opaque call if the original makes any call.
5. Declare never-returning callees `__declspec(noreturn)`.
6. **Cross-file inlining.** If the game inlines a function that lives in *another* file (its body appears inside the
   caller), the original declared it `inline`. Under LTCG with `/Ob1`, an `inline` function defined in a `.cpp` is still
   inlined into other files' callers, while a plain one never is (`research/phase4/xtu_inline/`). Mark the stand-in
   `inline`, keep it emitted by taking its address in the stand-in file, and give the real definition `inline` too.
7. **Address-taken globals:** if the game takes a global's address anywhere, take it in the stand-ins/driver too.
   Otherwise LTCG assumes it can't alias pointer stores and won't reload it (fixed loadqueue Update and the tournament
   functions; wave2-game-assets.md).
8. Stubs for **non-LTCG library functions** (XAPI, CRT, the EA SDK) must let their pointer arguments escape (store them
   to a volatile global) and must write any out-buffers. Otherwise LTCG packs the caller's stack buffers into one slot
   (wave2-cg1-b.md: savedevice went from 4 to 8 matches).

Older notes:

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

After a reasonable number of attempts (about 15 variations), leave the best attempt in place.
For a near-miss, run `python tools/permuter.py <tu> 0x<va> --time 600`. It is an unattended random search over
source shapes (`docs/research/permuter.md`). Mark
the annotation `// FUNCTION: 0x<va>  (NONMATCHING: <what differs>)` (the harness still compiles and compares it) and move on. Record anything
learned in `docs/research/ltcg-matching.md`.

## Parallel work (subagents)

These are rules for the AI agents that wrote most of the code; a person can skip them.

- **Ownership:** one agent per set of TUs. Agents write only their own `src/`, `harness/` and
  *new* `include/` headers.
- **Shared headers:** shared types used across subsystems go in a new header named for the class.
  Report needed edits to existing shared headers instead of making them.
- **No git:** agents don't commit; the integrating session reviews and commits.
- **Scratch space:** agents keep throwaway scripts and builds in their own folder, `build/agent_<name>/`, never in a
  shared scratchpad (parallel agents overwrote each other's helpers in the pilot).
- **Ghidra:** agents never open the Ghidra project (it's single-process). They use `build/decomp`
  and the CSVs in `build/map` and `config/`.
