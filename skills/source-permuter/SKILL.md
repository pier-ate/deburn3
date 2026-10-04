---
name: source-permuter
description: Inference-free source permuter for matching decompilation. It mutates one NONMATCHING function's C/C++ source, rebuilds it with your project's real harness, scores the result against the original and hill-climbs. It is type-aware, runs in parallel worker processes, tidies matches and applies them with a regression check. Use it on near-misses (register allocation, scheduling, statement order) instead of spending model tokens on retries. It works with any compiler/platform through a small adapter.
---

# Source permuter

The idea comes from [decomp-permuter](https://github.com/simonlindholm/decomp-permuter); this version is built for agent pipelines. In this project's pipeline it is where near-misses go: model agents get a strict retry budget, and the permuter runs unattended overnight at zero token cost.

## Layout

- **`permuter_core/` (generic; it knows only C/C++ text):**
  - `cparse`: a statement tree;
  - `typeinfo`: declarations and the types of locals and parameters;
  - `mutate`: about 25 weighted mutators, such as reordering, temporaries, ternary↔if, commuting operands, loop forms, casts and `++`/`--` placement;
  - `check`: static pre-checks that reject variants that can't compile;
  - `search`: hill-climbing with restarts and adaptive mutator weights;
  - `tidy`: after a match, reverts cosmetic edits while the score stays 0.
- **An adapter (per project, about 150 lines):** it finds the function's source and anchor, builds a variant exactly as your progress tool does, and scores it against the original's instructions. A weighted instruction edit distance works well, with 0 meaning MATCH. The Xbox/MSVC adapter is `tools/permuter.py` in burnout3recomp.

## Lessons (measured)

- **Make mutations type-aware.** Untyped mutations failed to compile about 40% of the time; with type info and static pre-checks that dropped to about 0%.
- **Use worker processes, not threads.** Python threads stalled on the GIL at about 5 variants/s. Old 32-bit toolchains also slow down when many copies run at once, especially on hybrid P/E-core CPUs, so measure throughput as you add `--jobs`.
- **Restart from the best pool,** after about 40 non-improving steps.
- **Tidy every match.** Raw matches pick up noise such as redundant casts and swapped operands. Revert each edit while the score stays 0, and keep the raw version too.
- **Apply with a regression check.** Splice the body in, rebuild the whole TU, and restore the file if any function that matched before is lost. Pair it with a "skip TUs that agents are editing" option.
- **Batch mode:** go through every NONMATCHING function smallest first, with a fixed time each (300 s), and keep a resumable `summary.csv`. Report "already-matches" separately: those are functions someone fixed in the meantime.
- **Honour the build's real link flags.** If drivers carry per-TU linker options (here, a `/d2:-inlT<n>` inline-budget flag), the permuter has to pass them on, or it optimises against a different compiler behaviour. Check that the permuter's start score equals the harness score.

## Results (burnout3recomp, MSVC 7.1 /GL+/LTCG)

About 250 near-misses at 300 s each gave 44 harness matches, 24 of them applied and the rest already fixed by agents, with no model tokens spent.
