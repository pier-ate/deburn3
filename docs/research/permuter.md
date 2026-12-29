# Source permuter (`tools/permuter.py`)

An unattended, inference-free source permuter for NONMATCHING functions, in the spirit of
[decomp-permuter](https://github.com/simonlindholm/decomp-permuter). It mutates one function's source at
random, compiles each variant with the TU's harness exactly as `tools/progress.py` does, scores it against
the original and hill-climbs. It makes no model calls.

A permuter MATCH is **harness evidence for one function**, like any harness MATCH. It doesn't prove the build is
byte-identical. Read the winning source before keeping it: the search accepts any variant that compiles, and
a variant is only proven equivalent where its code is identical to the original's.

## Usage

```sh
python tools/permuter.py <tu> <va> [--time 600] [--iters N] [--jobs N] [--seed S] [--apply]
python tools/permuter.py --all-nonmatching [--max-size 0x200] [--time-per 300] [--jobs N] [--apply]
python tools/permuter.py --list-mutations
python tools/permuter.py world/trafficsystem 0x1A5880 --weights ternary_if=20,commute=0
python tools/permuter.py track/championshipchallenge 0x2d530 --out build/permuter_dev --no-adapt --no-precheck
python tools/permuter.py ai/aiavoidance 0x16F000 --gen own          # our mutators only (default --gen mix, see perm2)
python tools/permuter.py --near 0.06 --turn 60 --max-turns 4    # near misses, closest first, 60 s turns (perm2)
python tools/test_permuter_dp.py                                # perm2 helper tests
```

- `<tu>` can be `src/world/trafficsystem.cpp`, `world/trafficsystem` or just `trafficmodels` if that name is unique.
- `--jobs` defaults to `os.cpu_count()`. `--restart N` (default 40) sets how many non-improving steps a worker
  takes before it restarts. `--restart-orig P` (default 0.5) is the chance a restart starts from the original
  body instead of the best pool, and `--sideways P` (default 0.02) the chance a worker accepts a strictly worse
  variant (see [How it works](#how-it-works)). `--report-every S` sets the interval between progress lines.
- `--out DIR` writes somewhere other than `build/permuter/`, for example to experiment while a batch runs.
  `--no-precheck` builds every variant without the static checks, and `--no-adapt` keeps the mutator weights
  fixed. Both exist for comparisons; see [Build failures](#build-failures-type-aware-mutators-2026-10-03).
- The run stops at `--time`, at `--iters`, or at score 0.
- **Tidy pass** (on by default; `--no-tidy` turns it off): after an exact match, before `match.cpp` is written or
  applied, the match is cleaned toward the original text (see [Tidy pass](#tidy-pass)). The raw match is kept as
  `match.raw.cpp`. `--tidy FILE [--orig FILE|none]` runs only the pass on a stored `match.cpp`, prints the
  before/after diff, and writes `tidied.cpp` and `tidied.body.txt` under `--out`.
- Outputs go in `build/permuter/<tu>__<va>/`:

  | File | Contents |
  |---|---|
  | `best.cpp` | The whole TU with the best variant (written as soon as a new best is found) |
  | `match.cpp` | The same, when the score reached 0 |
  | `best.diff.txt` | The harness side-by-side for the best variant |
  | `history.csv` | Time, iteration and best score |
  | `log.txt`, `result.json` | The run log, and the start and best scores, counts and cycle timings |
  | `mutators.csv` | Per mutator: variants built, build failures, failure rate, variants the static checks refused, accepted, improved the best, final adaptive weight |
  | `failures.txt` | The most common build errors per mutator (error code and the offending source line) |
  | `w<N>/` | Each worker's private TU copy, objects and DLL |
  | `common/` | The driver and stand-in objects and `support.lib`, built once per run |

- **`--apply`** acts only on an exact match. It replaces the function body in `src/<tu>.cpp`, drops
  `(NONMATCHING…)` from the annotation, and re-runs the TU's harness through `progress.run_one`. It restores
  the file if the target doesn't match in the full run, or if any function that matched before no longer does.
  Comments inside the replaced body are lost, so re-add any that matter. Afterwards, run
  `python tools/progress.py <tu>` and `python tools/ltcgfull.py`.
- **Batch mode** walks every live `// FUNCTION: 0x… (NONMATCHING…` annotation under `src/` (skipping `#if 0`
  blocks), smallest first. Sizes come from `build/map/functions.csv`. It runs each function for `--time-per`
  seconds and rewrites `build/permuter/summary.csv` after each one, with these columns: va, tu, size, start
  score, best score, matched, iterations, compile failures, seconds and error. A function that already scores 0 in its harness is skipped and reported as `already-matches` in the error column. In those cases the NONMATCHING note describes a whole-program difference, as on 0x2D510.

## perm2: decomp-permuter's randomizer and near-miss turns (2026-11-06)

Two things borrowed from decompdecomp's permuter (`src/decompnet/app/permute.py`), which matched near misses ours
had stalled on.

**A second variant source, `--gen own|dp|mix` (default `mix`).** decomp-permuter's AST randomizer (37 weighted
mutations, `default_weights.toml`) has the "meaningless nudges" that shake register allocation and that our
mutators lack: `perm_temp_for_expr` (weight 100), `perm_xor_zero`, `perm_add_mask`, `perm_mult_zero`,
`perm_dummy_comma_expr`, `perm_condition`, `perm_reverse_cond`, `perm_ins_block`, `perm_empty_stmt`, randomised
parameter/return types, `perm_inline` and more.
- `tools/permuter_gen.py` is decompdecomp's generator (a standalone program; licence and origin in its docstring).
  It runs in decomp-permuter's own venv (`python -I permuter_gen.py <dp dir>`), reads JSON jobs `{header, source,
  function, family, seed, count}` on stdin and writes `{"variant": C}` lines, then `{"done": true}`. It turns
  MSVC's words and our C++ into C that pycparser reads (methods, `A::B`, references, constructors, templates,
  `__declspec`, `__int64`) and puts them back in each variant.
- `tools/permuter_dp.py` is our side. It finds decomp-permuter (`$B3_DECOMP_PERMUTER`, else
  `%LOCALAPPDATA%/decompnet/toolchains/decomp-permuter` with `venv/Scripts/python.exe`). It builds the header
  (the project headers the TU includes, followed recursively, then the TU with every function body cut to `;`,
  `#if 0` dropped). Then it trims that to the declarations the function names, directly or through other
  declarations, using a port of decompdecomp's `seeds.HeaderIndex`. It runs one generator process per worker and
  splices each variant's body back into the TU. A variant whose randomizer added a helper function beside it
  (`perm_inline`) is dropped. Signature changes are dropped silently, because only the body is taken.
- `Search` (permuter_core/search.py) probes once at the start (4 variants of the start body). If decomp-permuter
  is missing or can't read the function, the run logs one `dp:` line and uses our mutators only. Otherwise each
  worker interleaves dp variants one for one with our own mutations (`mix`), or builds dp variants only (`dp`).
  The worker fetches dp variants in batches of `--dp-batch` (16). As in decompdecomp, the batches alternate between
  the start body and a tree from the best pool. The first version alternated whole batches, as decompdecomp does.
  In the 30 s turns of the turn-mode run below, that left only dp variants (iterations = dp_built in turns.csv),
  because one batch takes a worker about 50 s to judge here. Each dp variant is parsed into our statement tree, so it joins the pool, dedupe, acceptance and
  restarts like any of our variants. It also goes through the static checks and is scored by the harness exactly
  as before. It appears as the pseudo-mutator `dp` in `mutators.csv`, and `result.json` gains `gen`, `dp`,
  `dp_stats`, `dp_built`, `dp_improved`.
- The batch is 16, not decompdecomp's 64. One of our variants takes about 3 s to judge, so a batch of 64 held a
  worker on one base for about 3 minutes.

**Read rate on our code.** Measured on 125 random NONMATCHING functions of at most 0x200 bytes (seed 7), plus the
six near misses below: decomp-permuter read **123/125 (98%)**. 945 of 977 sample variants (97%) spliced back. The
headers were 0.5-150 KB after trimming, and a job of 8 variants took 0.0-1.1 s. Fixed on the way:
- `func_name` took `__declspec(noinline)`'s parenthesis for the parameter list (ai/aiplanner 0x175930: "Function
  __declspec not found").
- `splice` took the last `Name(` in a variant, which was a base-class call in the body
  (`CB3HUDComponent::Init(` in hud/crashstyle 0x4F020, strikeout 0x54630: 0 of 8 spliced). It now takes the top-level
  definition.
- permuter_gen's `type_names` took a parameter `T (*q)[4]` for a call of a function named `T`, so `T` got no
  typedef (render/viewrender 0x41480, a syntax error).

Still unread:
- a `VT(...)` macro statement at file level (gameobj 0x15790);
- camera 0x159D60 ("at end of input");
- a template type with a value argument used as a type, `SCarSlot<0x27E0> *racers` (gameobj 0x17450).
  permuter_gen's `_TEMPLATE_ID` only rewrites a template name followed by `(` or `:`.
Build failures among dp variants run at 10-20%: mostly C2065, from a declaration the randomizer moved below a use,
and C2146, from `(unsigned long long)` inside a `CONV_STACK(...)` macro argument.

**A pre-existing bug the measurement found.** `B3Adapter.setup` compiled `*.nogl.cpp` stand-ins *with* `/GL`;
harness.py compiles them without. 138 stand-ins are `.nogl`. Cameratuning 0x160080 scored 54 in the permuter
against 4 in progress.py. The permuter now builds them as harness.py does. Any older permuter result for a TU with
a `.nogl` stand-in was measured against the wrong build.

**Near-miss candidates and turns.**
- `--near F` (implies `--all-nonmatching`) keeps the functions whose latest known score is at most
  `F x n_insns x 2` and that have at most `--max-insns` (400) instructions, closest first. The latest known score
  comes from `--scores` (build/reports/scores.tsv), overridden by this permuter's own summary.csv/turns.csv.
  `n_insns` is counted with capstone over the XBE. The factor 2 is `SCORE_UNIT`: decompdecomp's rule
  `score <= 6% of n_insns x 100` is in asm-differ-style units, about 100 per differing instruction. Ours costs
  1 per operand, 2 per address mapping, 3 per mnemonic and 4 per indel, so `0.06` still means "about 6% of the
  instructions differ". At 0.06, 103 NONMATCHING functions qualify; at 0.03, 51; at 0.02, 26.
- `--turn S --max-turns N` rotates instead of one `--time-per` slot per function. Every candidate gets S seconds,
  then the next. There are up to N rounds, and each turn starts from the function's best.cpp body, put into the
  current `src/<tu>.cpp`. Progress and resume are in `<out>/turns.csv`. Without `--turn`, `--near` only filters
  and orders the old batch.

**Measurement (2026-11-06).** Six near misses, 150 s each, `--jobs 2`, seed 11, `--cleanup 0 --no-tidy`, run one
after another while another agent was building, so the machine was busy. "mix" alternated batches of 16; "mix2"
is the final one-for-one interleave. Variants per second: own 0.56-0.75, mix 0.53-0.68, mix2 0.50-0.63. Generating
dp variants costs nothing measurable (a batch of 16 takes about 0.1 s against about 3.5 s to compile and link one
variant). The 0x160080 own/mix rows were re-run after the `.nogl` fix. Before it, they started from 54.

| VA | TU | start | own best | mix best | mix2 best | dp built / failed (mix2) |
|---|---|---|---|---|---|---|
| 0x16F000 | ai/aiavoidance | 1 | **0** (9 variants, 12 s, `param_to_local`) | **0** (2 variants, 3 s, dp) | **0** (2 variants, dp) | 2 / 0 |
| 0x18EF10 | vehicle/cartags | 6 | 6 | 6 | 6 | 43 / 8 |
| 0x160080 | camera/cameratuning | 4 | 4 | 4 | 4 | 48 / 12 |
| 0x1A6A30 | world/trafficsystem | 7 | 7 | 7 | 7 | 42 / 4 |
| 0x10CD10 | vehicle/crashdirector | 8 | 8 | 8 | 8 | 39 / 4 |
| 0x148520 | audio/trafficaudio | 6 | 6 | 6 | 6 | 37 / 5 |

- dp variants fail to build at 10-20%, against our mutators' 0-12%.
- The tidy pass cut the dp match of 0x16F000 down to parentheses around a cast dividend. That is a new matching
  rule: ltcg-matching.md "perm2".
- Turn mode, `--near 0.02 --turn 30 --max-turns 1 --gen mix --jobs 2`: 26 candidates, scores 1-15. None matched
  in one 30 s turn each. That run still alternated whole batches, so it built dp variants only. decomp-permuter read
  24 of 26 functions. online/lobbyroom 0xA76D0 failed because our own renderer breaks an `i64` literal, which is
  pre-existing ("re-rendered body fails to build"). gameobj 0x17450 failed on a template type.
- Three minutes per function is far too little to compare the two sources' match rates. Twelve dp batches per
  function moved none of the five others. The comparison worth running is a full `--near 0.06 --turn 60
  --max-turns 4` round at `--jobs 12` on an idle machine, own vs mix, counting matches.

## Safety: the semantic guard (esc587, 2026-11-07)

The harness score masks call targets and absolute addresses (it only asks that the mapping between the game's
addresses and ours stays consistent). So a variant can change what the function does and still score better, or
even 0. Agents caught four by hand: esc585's raw best for 0x154800 called Func_1543B0 before Func_154460; esc585's
0x89DC0 variant added a `g_feCurrentScreen` test; esc582's 0xE2780 variant dropped a 64-bit id's high word
(`& 0xFFFFFFFF`, 19 -> 6); and esc582's 0x11A810 variant read an uninitialised copy (18 -> 15). Hand-built checks
(build/agent_esc587/realcheck.py): the 0x154800 call swap scores **0** against the matched source and is now rejected.

`tools/permuter_core/semantics.py` reduces each built variant to what the score can't see, and compares it with the
build of the start body (`w_base`):

| verdict | kind | when |
|---|---|---|
| reject | `call-order` | two callees run in the opposite order. "Before" means reachable along the control flow, so calls in exclusive if/else arms are unordered and a branch layout flip is not a reorder |
| reject | `new-data` / `dropped-data` | a data symbol (global, string, `__real@` float literal) appears or disappears |
| reject | `data-offset` | another set of absolute offsets into one symbol, when neither build takes its address (`lea` / `push offset`) |
| reject | `data-store` | a store to symbol+offset added or dropped |
| reject | `data-read` | a read of symbol+offset that the base only stores (a new test of a global the function sets) |
| reject | `uninit` | more C4700/C4701 warnings inside the function than the base had. The TU is compiled with `/w14701`, which adds a warning and leaves the code unchanged (0x89DC0: 21 with and without). Under /GL both warnings come from the link step |
| reject | `mask` | a new `& 0xFF..` all-ones mask in the source (decomp-permuter's `add_mask`), checked before building. The binary check can't see the 0xE2780 case: the high word is read through a register (`[eax+4]`), which looks the same as a field read |
| reject | `width` | (esc614) a memory place accessed on both sides (register base + displacement with the register masked, or symbol+offset) gained or lost an access width: esc611's 0x26C20 `((char *)session)[0x1BC]` read a pointer member as a byte (`mov ecx,[edx+0x1bc]` -> `movsx ecx, byte [eax+0x1bc]`, 7 -> 6), a field replaced by a raw offset of another width, a `(char)`/`(short)` truncation added to or dropped from a stored or compared field. Stack slots (`[esp+k]`, `[ebp+k]` when `mov ebp, esp` sets a frame) and string ops are skipped. A width difference that one displacement shift explains both ways (a rebased pointer: fx/crashrecorder 0x17AAC0's MATCH read `c->e[1]` at +4 and its type byte at +8 where the start body read +0 / +4) passes |
| reject | `width-type` | (esc614) same place and width, the opposite number class: `movsx` vs `movzx` (signed vs unsigned narrow type), `fild`/`fist`/`cvtsi2ss` vs `fld`/`fst`/`movss` (int vs float). A plain `mov` is neutral (the compiler copies floats with integer moves) |
| flag | `width-ext` | (esc614) a new register-to-register `movsx` (from 8 or 16 bits) or `movzx` from 16 bits: `short t = lane;` on an int (dp's `randomize_type`). `movzx` from a byte register is left out: bool results produce it (moviectl 0x1C92C0's if/else form of `(flags & 2) ? 1 : 0`) |
| flag | `callee-set` | the set of callees changed (inline-vs-call flip, or a dropped call). With it the data and width rules only flag, because an inlined body brings its own data |
| flag | `data-offset` / `data-read` | offsets differ where an address-taking form exists, or a read dropped while the store stays (store-to-load forwarding) |

- A **rejected** variant is never scored. It goes into the shared dedupe table as -2, so no worker builds it again,
  and it is counted as `semantic-reject` on the progress lines and in the `done:` line. A summary of kinds with one
  example each ends the log. result.json has `semantic_rejects` and `semantic_kinds`.
- A **flagged** variant stays in the search. At the end, the best variant is checked again against the base (this
  also covers cleanup, tidy and dedupe races). If it is flagged, `result.json` `semantic` gives the reason and
  `matched` is false. A flagged score of 0 prints `MATCH-SUSPECT (...)` and is written to `match.suspect.cpp`, never
  to `match.cpp`. `summary.csv` and `turns.csv` have `semantic_rejects` and `semantic` columns.
- **`--apply` and `--apply-matches` refuse anything suspicious.** `B3Adapter.apply` builds the current TU and
  the TU with the match's body (in build/permuter/_applycheck/) and runs the same comparison and the mask check. On
  any reject or flag it refuses before it writes src/. `--apply-matches` also skips rows with a `semantic` value.
- The tidy pass treats a rejected tidy edit like a build failure.
- Cost: the signature comes from the instructions and map symbols that scoring already has. Its time sits inside the
  `score` phase, which still reads 0.01 s per cycle (compile ~2 s + link ~1.8 s). A comparison takes 0.01 ms.
  Throughput did not change: 1.0-1.2 variants/s with 4 workers.
- `--no-semantic` switches the search guard off. The apply check runs regardless.
- Limits: the guard compares against the START body, so anything that body gets wrong stays wrong. It can't see
  value changes through registers or locals: `var_cond_block` on a local, `remove_ast` of code with no call or
  global, or an `(unsigned char)` truncation that stays in a register (the width rules catch dp's
  `randomize_*_type` / `cast_simple` only when the narrowed value is loaded, stored or compared in memory, or
  sign-extended / zero-extended from 16 bits in a register). The width rules key register-relative accesses by
  displacement alone, so a retype that leaves no width difference at its displacement (another field of the same
  width already lives there, or a shift explains it by chance) still passes. Read a permuter body before landing it. The
  tools1104b float-constant check (`constdiff.py`) still applies to landings. A new `__real@` literal is now
  rejected in the search, but an existing literal moved to another use is not.
- First runs (120-150 s, 4 workers): 0x89DC0 had 143 variants, 2 rejected (`dropped-data` g_screenMgr) and 2
  flagged. The 0x154800 start body (score 7) had 165 variants and 22 rejected: call-order (Func_154460 /
  Func_1543B0, the esc585 swap), new-data `__real@00000000`, and uninit C4701. It reached best 2, as in esc585.

- esc614 validation of the width rules (build/agent_esc614/fpcheck.py: each finished run's `w_base` against
  `w_best` from the DLLs on disk, no compile): 111 runs whose best is a MATCH (107 under build/permuter*/, 4 under
  build/agent_*/), 0 new verdicts after the rebasing exception (fx/crashrecorder 0x17AAC0 was the one false positive before
  it). Over all 1,598 comparable runs, 97 bests get a new verdict (58 `width`, 1 `width-type`, 38 `width-ext`);
  every one of ~25 read by hand was a real type change: `short hullA = *(int *)..`, `char tmp4 = m_90`,
  `(short) m_mode`, `signed char w = *(int *)(self + 0)`, `unsigned char tmp1 = m_4e8`, and cameratuning
  0x15F270's `CMatrix tmp1 = Mat(); tmp1.row[3].v = ..` (a store moved to a dead copy: the 16-byte store at
  +0x40 vanished). Real builds: the esc611 0x26C20 byte read is rejected (`[reg+0x1bc]: [4] -> [1] bytes`), its
  harmless chained-store / nested-if rewrites pass, and the 0x2EBE0 alias-chain MATCH passes.

### `--gen mix` stall (esc585 0x154800, 8 builds in 600 s): cause and fix

The stall was not decomp-permuter failing. esc585's log shows 4 dp batches, 6 variants, all 6 built. The cause was
the worker's growth cap. decomp-permuter outputs preprocessed code, so `MP_RAW(int, 0x5F4)` becomes
`*((int *) (((char *) this) + 0x5F4))`, and 0x154800's dp trees were 675-694 tokens against a cap of 638 (380 x 1.6 +
30). A dp variant with an equal score is accepted as the worker's current tree. After that, every one of our
mutations of it was over the cap and was dropped with a bare `continue`, before the build and before the restart
check. `own_left` stayed at 1, so dp was never asked again either. The worker spun forever on mutate + static
check, and the "pre-rejected" counter climbed to 27,893.

Fixes in `_worker`:
- the cap now refuses only GROWTH: a mutation over the cap is allowed when it is no bigger than the current tree;
- 64 unbuilt candidates in a row restart the worker from `restart_base` (counted as `stuck restarts`);
- a build failure, duplicate or semantic reject now counts as a non-improving step towards the `--restart` limit;
- a worker whose dp batches build nothing for `--dp-fail-batches` (3) batches in a row stops using dp and logs
  `dp: N batches in a row with no variant built (last refusal: ...); our own mutators only from here`. The dp
  summary line shows dp variants refused by the static checks and how many workers fell back.

Tests: `python tools/test_permuter_semantics.py` covers a call swap, a branch-layout flip (accepted), a dropped
high word, a new global test, a new read of a stored global, an inline flip (flagged), uninit warnings, the mask
count, the search's dedupe of a reject, the dp fallback and the oversized-tree worker. It has no pytest dependency,
like the other test_permuter_* files.

## How it works

**Layout.** The core in `tools/permuter_core/` knows C/C++ source text, and nothing about this project, MSVC
or the XBE:

| Module | What it does |
|---|---|
| `cparse.py` | Lexer, light statement tree, renderer, expression helpers (operand spans by precedence, negation, postfix chains) |
| `typeinfo.py` | Type database grepped from headers (classes with fields, methods and bases; globals; function return types; typedefs) and the expression typer (`Ctx.guess`) |
| `mutate.py` | The weighted mutators (`MUTATORS`) |
| `check.py` | Static checks run on a mutated tree before it is built |
| `source.py` | Finds a function definition after an anchor, parses its signature |
| `search.py` | The `Adapter` interface and the hill-climbing `Search` |
| `tidy.py` | The tidy pass over an exact match (below) |

`tools/permuter.py` is the Burnout 3 adapter (`B3Adapter`) and the CLI. An adapter supplies:
- `source()`: the source text;
- `anchor()`: where the function is;
- `type_sources()`: files to grep for types (optional);
- `fixed_statements`: regexes for statements that must never move. Here that's `CONV_*`, the convention pins;
- `setup()`: work shared by all workers;
- `evaluate(text, workdir, show)`: returns `(score, timings, diff)` or raises `BuildFailed`;
- `apply()` (optional).

Porting the tool to another compiler or project means writing a new adapter. The tidy pass uses only
`evaluate` and the typer.

**Building.** Each worker writes its variant of the TU to its own `w<N>/` directory and compiles it with
`harness.compile_obj`. The TU's own directory is passed as an extra `/I` ahead of `include/` and `harness/`,
so its quoted `#include`s resolve as they do from `src/`. The worker then links with `harness.link_dll`
against the shared driver and stand-in objects, in the same link order `progress.py` uses (TU, driver, other
stand-ins). The flags are the fixed `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. `harness.build()` was split into
`compile_obj`, `build_support` and `link_dll` for this, with no change in behaviour. `src/` is never written,
except by `--apply`.

**Parsing.** The function body becomes a statement tree: block, if/else, while, do, for, switch, labels,
expression, declaration and return statements, plus pass-through `#pragma` and `__asm`. Expressions stay as
token lists. There's no full C++ parser: operand spans come from a precedence scan, and casts are recognised
from a type-name set grepped from `include/`. Every if/loop body is rendered in braces, and comments inside
the body are dropped. The round trip was checked on all 1478 annotated function bodies in `src/`: all parse,
and their token streams round-trip exactly, apart from added braces. Before searching, the tool scores both
the TU as it is and the re-rendered body. It reports both scores if they differ.

**Search.** Each worker repeats one step:
1. Take its current tree and apply 1–3 weighted random mutations.
2. Run the static checks (`check.py`). If they refuse the tree, throw it away and mutate again, up to 8 times,
   without building anything.
3. Render the tree and skip duplicates (a SHA-1 cache of every variant tried).
4. Compile, link and score.

Every 32 built variants, the mutator weights are recomputed from each mutator's record (adaptive weights; see
below).

A variant that fails to compile or link is discarded and counted. A worker accepts a variant whose score is
**equal or better** than its current one, so the search can drift across neutral changes. A strictly better
score becomes the global best. Variants that tie the global best join a best pool of up to 16. After `--restart`
non-improving steps, or at random 1% of the time, a worker restarts. A variant that grows past 1.6× the original
token count is dropped. Every new best is printed and written to `best.cpp`, and the history is kept.

**Restart base and sideways acceptance (tools1103, 2026-11-03).** A restart starts from the original body with
probability `--restart-orig` (default 0.5), otherwise from a random member of the best pool (`--restart-orig 0`
is the old behaviour). decompdecomp's permuter alternates its base the same way (best vs start); its notes say
climbing from the best alone left 9 near misses stuck at 45, and alternating matched all of them in 12 s. A
worker also accepts a strictly worse variant with probability `--sideways` (default 0.02; 0 = off), so it can
leave a plateau it has exhausted without a full restart. Both live in `search.py` (`accept()`,
`Search.restart_base()`; tests in `tools/test_permuter_mutators.py`).

## Scoring (`harness.py --score <va>`)

`harness.score()` uses the same address-masked instruction text as `compare()`. In-function branch targets
are relative, and numbers that are image addresses on both sides are treated as alike. The score is a
weighted Levenshtein distance over the instruction lines:

| Difference | Cost |
|---|---|
| Same mnemonic and length, different operands (registers, displacements, immediates) | 1 |
| Different mnemonic, or different encoded length | 3 |
| Inserted or deleted instruction | 4 |
| Each inconsistent address mapping (swapped globals or callees) on the aligned equal pairs | 2 |

The score is **0 exactly when `compare()` reports MATCH**. `python tools/harness.py <files…> --score 0x<va>`
prints only that number and exits 0 on a match and 1 otherwise. Without `--score`, the harness output and exit
codes are unchanged.

## Mutations

`python tools/permuter.py --list-mutations` lists them with their weights. Override weights with
`--weights name=w,…`, where 0 disables a mutation. Most come from shapes that fixed near-misses in
`ltcg-matching.md` and `batches/*.md`.

| Name | Weight | What it does |
|---|---|---|
| `swap_adjacent` | 10 | Swap two adjacent independent statements. Independence is a heuristic over identifiers read and written, calls and field writes, ignored 15% of the time |
| `move_stmt` | 5 | Move a statement 2–4 places past independent ones |
| `reorder_decls` | 4 | Move a local declaration: to the top of its block, just before its first use, or in between |
| `introduce_temp` | 8 | Pull a subexpression into a new local just before its statement. The subexpression can be a member read, call result, array element or binary operand |
| `inline_local` | 6 | Remove a local that is never written again and use its initialiser at each use (re-read instead of caching) |
| `cache_member` | 6 | Read a repeated member, global or array expression into a local once, and use the local afterwards |
| `flip_if` | 6 | `if (c) A else B` → `if (!c) B else A`, with a smart negation: inverted comparison, `!` removal, De Morgan |
| `bool_return` | 4 | `if (c) return true; return false;` ↔ `return c;` ↔ `return c ? true : false;` |
| `guard_wrap` | 5 | Guard clause ↔ wrapping if, and `if (c) {A} else return E;` → `if (!c) return E; A` |
| `cmp_rewrite` | 6 | Swap comparison operands (`a < b` → `b > a`); `>= 0` ↔ `> -1`, `> 0` ↔ `>= 1`, `< 0` ↔ `<= -1`, `== 0` → `!x`, `!= 0` → `x`, `!x` → `x == 0` |
| `retype_local` | 5 | Change a local's integer type: int, unsigned, char, signed or unsigned char, bool, short, long |
| `const_toggle` | 2 | Add or remove `const` on a local |
| `compound_assign` | 4 | `a op= b` ↔ `a = a op b`; `x++` ↔ `++x` ↔ `x += 1` |
| `chain_assign` | 4 | `a = b = c` ↔ `b = c; a = b` (or `a = c`). Merges two stores of one value into a chain |
| `split_decl` | 2 | `T x = E;` ↔ `T x; x = E;` |
| `loop_form` | 4 | for ↔ while; `while` → `if (c) do … while (c)` and back; an index loop over `X[i]` → a pointer walk (keeping or dropping `i`) |
| `cast_toggle` | 4 | Add a `(T)` cast to an arithmetic operand, or remove a cast to a simple type |
| `ternary_if` | 4 | Ternary → if/else, duplicating the whole statement per branch (works inside call arguments); simple if/else → ternary |
| `commute` | 6 | Swap the operands of `+ * & \| ^ == !=` (and rarely `&& \|\|`) |
| `param_to_local` | 2 | Copy a parameter into a local, at the top or before its first use, and use the copy (SendBytesChat, `r3_cg1`) |
| `and_split` | 3 | `if (a && b) S` ↔ `if (a) if (b) S`; `if (a \|\| b) S` → `if (a) S else if (b) S` |
| `swap_else_if` | 3 | Swap two adjacent arms of an else-if chain |
| `access_form` | 2 | `&X[i]` → `X + i`, `X[i]` → `*(X + i)`, `p->f` → `(*p).f` / `p[0].f`, `X[i].f` → `(X + i)->f` / `(&X[i])->f` (the last three after decomp-permuter's perm_struct_ref) |
| `access_simplify` | 2 | The reverse: `(*p).f` / `p[0].f` → `p->f`, `(X + i)->f` / `(&X[i])->f` → `X[i].f`, `*(X + i)` → `X[i]`, `(X + 0)` → `X` |
| `drop_unused` | 1 | Delete a local that is never read (when its initialiser has no call) |
| `merge_locals` | 3 | Use one local for two same-type locals with disjoint live ranges: the second declaration goes (its initialiser becomes an assignment), its uses take the first name. Also `for (T j = ...)` -> `for (a = ...)` (esc46: 0x79BF0, 0x79DB0) |
| `split_local` | 3 | The inverse: a later `x = E;` (or `__asm fstp x` / `mov x, reg`) whose old value is dead from there on starts a new local `T x_0 = E;`; `for (x = E; ...)` -> `for (T x_0 = E; ...)` when x is not read after the loop |
| `scope_local` | 3 | Narrow a local's scope: wrap its declaration and all its uses in a new `{ }` block, move the declaration into the inner block holding every use, or into the `for` header that is its only use (esc46 0x159C90; esc47 0x1868A0, 0xCD350) |
| `hoist_local` | 3 | The inverse: move a block-scoped or `for`-header local to the function's leading declarations (initialiser -> assignment; renamed when the name is used elsewhere) |

**Ported from decomp-permuter (tools1103, 2026-11-03; `permuter_core/mutate_ported.py`).** Low default
weights (1-2); the adaptive weights raise the ones that build and improve. Each follows the semantics of the
named `perm_*` function in decomp-permuter's `randomizer.py`, restricted to rewrites the mutator can show keep
the meaning (plain locals, no store to what an expression reads in between, no call between a memory read and
its new use, known equal types). None touches an `__asm` statement.

| Name | Weight | What it does |
|---|---|---|
| `pad_local` | 1 | Carry one int/float operand through a new array local: `T pad0[k]; pad0[0] = E;` and `pad0[0]` at the use (perm_pad_var_decl). A plain unused local is dropped by VC7.1 /O2: `int pad0;`, `int pad0 = 0;` and an unused 16-byte struct all compiled to the same code as none (build/agent_tools1103/pad), while a used struct copy kept a 16-byte frame slot |
| `remove_local` | 1 | Remove a local that only copies another variable of the same type (`T y = x;`, neither written afterwards) and use x (the copy form of perm_remove_var) |
| `refer_to_var` | 2 | `v = E; ... E ...` → `v = E; ... v ...`: reuse a variable that already holds E. (decomp-permuter's perm_refer_to_var adds a dead `if (v) {}` instead, which /O2 deletes; this is the inverse of expand_expr) |
| `expand_expr` | 2 | `v = E; ... v ...` → `... (E) ...` at one later read; the variable stays (perm_expand_expr) |
| `split_assignment` | 1 | `a = b op c;` → `a = b; a = a op c;` (or `a = c; a = b op a;` for a commutative op), also from `T a = b op c;` (perm_split_assignment) |
| `duplicate_assignment` | 1 | Repeat an idempotent `x = E;` right after itself (perm_duplicate_assignment) |
| `self_assignment` | 1 | `x = x;` or `x += 0;` after a store to local x (perm_add_self_assignment) |
| `float_literal` | 1 | `1.0f` ↔ `1.0` ↔ `1.f`, `0.5f` ↔ `.5f` (perm_float_literal; dropping the `f` makes a double, a real type change the score judges) |
| `factor_mult` | 1 | `a * b * c` ↔ `a * (b * c)`; `x * 12` → `x * 3 * 4` (perm_factor_mult) |
| `factor_shift` | 1 | `x << k` ↔ `x * 2^k` for integer x, never `>>` (signed division rounds differently) (perm_factor_shift's MSVC counterpart) |

Not ported: `perm_add_mask`, `xor_zero`, `mult_zero`, `sameline`, `empty_stmt`, `dummy_comma_expr` (no-ops
/O2 folds before register allocation; they matter for IDO/GCC) and `perm_inline` (changes the set of functions
LTCG sees). Applicability over 200 parsed vehicle/physics functions (10 tries each, no type database):
pad_local 51%, duplicate_assignment 57%, self_assignment 67%, float_literal 47%, expand_expr 12.5%,
split_assignment 12%, factor_mult 7%, factor_shift 3%, remove_local 2.5%, refer_to_var 0% (it fires after
expand_expr or introduce_temp leave a recomputed expression). Smoke run, 180 s, 3 workers, 0x119C00
(vehicle/playercarphysics, score 1, busy machine: 270 variants): split_assignment 5 built (4 accepted),
duplicate_assignment 6 (4), self_assignment 3 (3), float_literal 2 (2), no build failures; adapted weights
0.6-0.8; no improvement.

New temporaries get the expression's declared type when it can be worked out, and otherwise the mutation isn't
made. There is no fallback to `int`, and no `auto`, which VC 7.1 lacks. The typer (`Ctx.guess` in
`typeinfo.py`) works in this order:
1. It reuses the declaration text of a local initialised from the same expression.
2. It uses the type of a parameter or local, including arrays and multi-declarator declarations.
3. For a member, it looks the field up in the object's class and that class's bases. It follows typedef
   aliases, and the implicit `this` in member functions.
4. It uses the return type of a method or function.
5. It types casts, `&` and `*`, indexing, pointer arithmetic (a pointer minus a pointer is `int`), comparisons
   (`bool`), arithmetic and literals.
6. A bare-name lookup over all fields and globals is the last resort. It is used only when one type has at
   least 75% of the votes.

Fields of a const object come out const, so `&rb->progress` is typed `const CRaceProgress *`. Several mutators
use the typer as a guard:
- `cast_toggle` casts only arithmetic operands, and never to `float` next to a pointer. It removes only
  arithmetic casts, because pointer casts carry meaning.
- `chain_assign` merges two stores only when both targets have known, compatible types.
- `introduce_temp` changes the type at random only among arithmetic types.
- `const_toggle` adds `const` only to an initialised non-pointer local that is never written.

Expression mutators see only the initialiser of a declaration (`cparse.InitSlot`). Before this fix they also
"commuted" the `*` in `UTF16 *last` and cast the declaration head, as in `(char) UTF16 *last`.

**What it can't reach.** The permuter only changes the function body. It can't change:
- the signature, headers, stand-ins or driver;
- `inline` declarations;
- `#pragma`s;
- anything outside the function.

The R-RNG step order, the ICF folds and the parameter conventions set by stand-ins need those changes.

**Cleanup phase.** Accepting equal scores lets variants pile up junk: temporaries, copies of copies, casts,
`(*p).f`. So once the best has improved, a shrink phase runs. It uses simplifying mutators (`inline_local`,
`drop_unused`, `access_simplify`, cast removal, …; `CLEAN_WEIGHTS` in `search.py`) and keeps a variant only
if it has **the same or a better score and fewer tokens**. The phase takes 25% of `--time`, clamped to
20–120 s; set it with `--cleanup S`, where 0 turns it off. It also stops after 12 × jobs compiled misses in a
row.

### Local-variable structure (esc48, 2026-10-06)

VC7.1 colours stack slots by the variables' structure, not their names or declaration order (esc46/esc47 in
`ltcg-matching.md`): one local reused for two roles vs two locals; block-scoped vs function-scope
temporaries. `merge_locals`/`split_local` and `scope_local`/`hoist_local` are two inverse pairs that change
only that structure. They use a deliberately simple liveness model (statement indices within one block list)
and decline when they can't show that the rewrite keeps the meaning:
- either local has its address taken (`&x` in unary position), or the function has `goto` or user labels;
- split: a loop or `switch` lies between the declaration's block and the new region, the old local is read
  after the region, a `case` label follows the new declaration, or the old name would be left unused;
- merge: the two ranges overlap by index, or the second local's initialiser would run inside the first's
  range. The types must be token-identical;
- scope into an inner block inside a loop: only for an uninitialised local whose first use there is a pure
  write. Never at the top of a `switch` body. A wrap never encloses a `#if`, a label, a `CONV_` pin or a
  declaration used after the block;
- const, static, volatile, reference, array and aggregate-initialised locals are never touched.

Inline asm is allowed. The operands of an `__asm` statement are matched and renamed as words, and a one-line
`__asm fstp x` / `mov x, reg` counts as a pure write for `split_local`. A fuzz over all 3699 annotated bodies
in `src/` (6 seeds x 4 mutators) raised no exceptions, and every result re-parsed. No variant from the new
mutators failed to build in the test runs below.

Tests (dev copy, `--jobs 4`, run beside permuter batch 12; harness evidence only):
- **0x79BF0**, rebuilt in its pre-esc46 shape (a separate `int n = 0` pick counter, score 12): score 0 in
  55 s with only the four new mutators enabled (`merge_locals` + `hoist_local`). This rediscovered the esc46
  fix (`count = 0;` reuse).
- **0x159C90**, rebuilt in its pre-esc46 shape (one shared function-scope `float t` for both asm results,
  score 7): score 0 in 12 s (`split_local` x2 + `merge_locals`). The result is two function-scope temporaries
  `float t; ... float t_0;`. Moving `float t_0;` up next to `float t;` also gives a MATCH, so for this
  function the cause is two variables vs one, not block scope (see esc48 in `ltcg-matching.md`).
- **0x162440** (current source, score 83): no gain from the new mutators in 150 s on their own. A 420 s run
  with all mutators reached 68 through the older ones (`swap_adjacent`, `reorder_decls`, `introduce_temp`,
  `inline_local`, `cast_toggle`); it was not applied, because it is not a match.

## Tidy pass

A matching variant carries cosmetic noise that doesn't affect codegen: redundant casts
(`((CB3TrafficVehicle *) driver)->x`), `++x;` for `x++;`, yoda compares (`-1 == index`), extra parentheses
(`0 == (a[i])`), braces round single statements, and `(T *) p` spacing. `permuter_core/tidy.py` removes it with the
score as the oracle. It is greedy and one change at a time, so it costs about one build per candidate (4–8 builds,
6–11 s on the validation cases). The caller passes `score(body) -> int | None`; in the B3 adapter that is
`evaluate`. The result is built once more as a check, and the raw match is kept if that isn't 0.

1. **Guided reverts.** Statements of the match are paired with statements of the ORIGINAL body, aligned by kind
   and token similarity (ratio ≥ 0.4). For each pair that differs, the original's form of each expression
   (`toks`, `cond`, `init`, `inc`) is tried whole, then hunk by hunk with a token diff. A revert is kept when the
   score stays 0. Statements that end up equal to the original's are pinned.
2. **Generic normalisations**, on expressions not pinned. Each is kept only if the score stays 0:
   - drop a cast whose target type equals the operand's type (`Ctx.guess` from `typeinfo.py`);
   - drop parentheses round an atom or postfix chain, or round a whole operand
     (`= (x);`, `((x))`, `(a)->f`);
   - turn `const op x` into `x op' const`;
   - `++x;` → `x++;`.
3. **Text-only finishing**, with no builds. Arms that had no braces in the original lose them again, using
   `S.nb`, which the parser sets and `render_body(root, nb=True)` honours when the arm is one simple statement
   and no dangling `else` could bind to it. Cast spacing follows the original's majority style. The tool then
   builds the final text once.

The pass changes only what the score allows. It never touches temporaries, copies or other non-cosmetic search
residue (the cleanup phase does that), and it can't make a variant more natural than the original text.

**Validation (2026-10-03, `--jobs 2`).** Stored matches were copied to `build/permuter_tidy/`, and the pass was run
with `--tidy`. The function body is built inside the current `src/<tu>.cpp`. Both still score 0.

| Match | Reference | Result |
|---|---|---|
| 0x1A4420 `world/trafficsystem` | current src body | 4 edits, 5 builds: the 3 casts to `(CB3TrafficVehicle *) driver` and `++batch->count` → `batch->count++` revert to the original form |
| 0x1A4420 | none (generic only) | 7 edits, 8 builds: the typer drops each cast, then the parentheses, and `++x;` becomes `x++;` |
| 0xE2840 `frontend/widgets/widgets_006` | none (generic only) | 3 edits, 4 builds: `-1 == index` → `index == -1`, `0 == (g_eventUnlocked[index])` → `g_eventUnlocked[index] == 0` |

The match for 0xE2840 is already in `src/` untidied, so no original text exists to revert to. The pass leaves its
if/else-return shape alone, since that is a structural change and not a cosmetic one. The brace and cast-spacing
steps were checked offline with a stub score.

### Which permuter artefacts carry meaning (tidy1104, 2026-11-04)

The 15 permuter_near1103b matches (13 applied in commit a30f89ff, 0xE6F60 and 0x184AD0 applied by tidy1104) were
cleaned by hand, one harness build per step. Most artefacts that look like noise turned out to be the change that
made the match. VC7.1 allocates registers and stack slots per *variable*, so anything that adds a variable, a second
definition of one, or a store changes the code even when the C semantics are equal. Kept as necessary (removing it
lost the match in that function's harness):

| Artefact | Readable kept form | Evidence |
|---|---|---|
| `x = x = e;` chained self-store | kept, with a comment | 0x168BF0 (single store: 2, EDX for EAX), 0x1C9DE0 (single store: 4) |
| a variable given two unrelated definitions (`tmp = bank; ... tmp = b->m_39c;`, `view_0 = view; ... for (view_0 = 0; ..)`, `tmp1 = delay; ... tmp1 = g_worldTime`) | one named variable reused (`id`, the `view` parameter itself as the last loop counter, `now`) | 0x1C9DE0, 0x1AAF00, 0x169490 |
| `CONV_STACK` on a copy of the parameter (`T *tmp0 = p; CONV_STACK(tmp0);`) instead of on the parameter | `T *pPin = p; CONV_STACK(pPin);` | 0xC8CD0 (CONV_STACK(w) scored 8), 0x184AD0 (CONV_STACK(car2) scored 2-4: an extra 16-byte frame slot) |
| a scalar routed through a one-element array and a pointer (`unsigned pad0[1]; pad0[0] = x; p = pad0; dst = p[0];`) or a two-float array | kept, named (`racerSlot`, `nowSlot`) | 0x168D60 (plain local: differs), 0x169490 |
| a copy plus `t += 0` before a float add | kept | 0x169490 |
| a local declared at function top instead of at its use (`CVec2 p;`, `char st;`, `float d_0;`, `int i;`) | kept at the top with a comment | 0xC1630 (at use: 20), 0x12BEB0, 0x12C670, 0x163E70 |
| a reference/pointer local the permuter inlined away (`const CVec2 &pivot`, `char *req`) | write the expression at each use; a `#define req ((char *)&g_frontEndRequest)` keeps 0xE6F60's body readable | 0xC1630 (re-adding the reference: differs), 0xE6F60 (the `req` local: 1) |
| a pointer local for a member read passed to a call (`CBankHandle *tmp0 = m_slot->m_bank;`), a negated condition with the else-arm first | kept | 0x135F40 |
| two separate call sites instead of `a \|\| (b && c)` | kept | 0x53A10 |
| redundant nested tests (`if (x && g) if (g)`), nested `if (a) { if (b) }` where `&&` was written, an operand order flip `a * (1 - m)` | kept | 0x12BEB0 (removing them with the other changes: differs) |
| the permuter's local NAMES (`tmp0`, `tmp1`, `bw2_0`) | kept | 0x12BEB0: the text equal up to names, `(1.0f - m_178)` parens and one brace pair differed by 16 instructions (548 vs 564); restoring the names (and those parens/braces) matched. Not isolated further; VC7.1 may break allocation ties by symbol. Rebuild after every rename |

Always cosmetic (removed with no score change in this round): doubled casts `(T *)(T *)x`, `case X :` and
`(T *)& x` spacing, braces and nested empty blocks round straight-line code (0x168BF0, 0x53A10, 0x1AAF00, 0xC1630,
0x163E70), a dead copy that is never read (`CPlayerFlow *tmp0 = flow;`, `float tmp0 = wait / speed;`), `for` vs the
equivalent `while`, and the old NONMATCHING prose, which the apply drops. `tidy.py` now removes doubled casts and
`x = x = e` (both build-checked like every generic edit; the second is NOT always cosmetic, see the table) and
renders `case X:` and `(T *)&x` (text-only). Tidy a permuter match in this order: cosmetic first, then try each
variable-shape artefact in its own build, and keep the artefact with a `// matching:` comment when the build says so.

**tools1104b (2026-11-04): the permuter_tier2_1104 matches, and a changed constant.** The harness masks addresses,
so a float literal read from the .rdata pool is compared by shape only. 0xB3E70's permuter source had
`g_feTextBoxParams.size = -1` where the game stores 32.0 (movss from 0x3B17C8 at 0xB3F9E, to 0x571DA8 at 0xB3FC1);
`= 32.0f` matches the same. `python tools/constdiff.py 6ac3ac13 --changed-only` lists exactly this function (FLOAT
old-only [32.0]). Check every permuter landing with constdiff (or tools/constset.py on the TU) and restore the game's
constant. Kept artefacts, each tested on its own with tools/tryfn.py --variants: 0x3B430 a copy of the index for the
`last` read (`unsigned long lastIdx = j; points[lastIdx]`; `points[j]`: 1 regalloc); 0x12E450 the first mix's 0.25
term computed first into a local (inline: 4) and two separate early returns (`||`: 12); 0xC32A0 the texture id
read into a local before Alloc (the pre-permuter inline form: 12). Cosmetic in this round (removed, still MATCH):
`j = j = e` (0x3B430: here NOT load-bearing), `prev = prev`, a dead `tmp2 = pts`, `k = n; k -= 2`, an outer `{ }`
scope with function-top `p/j/d`, `model = 0 + model; model += 0`, `1 [m_150]`, `panel += 0`, `a = b = -1`,
`(&w)->Release()`, nested braces.

**tidy1105 (2026-11-05): the five permuter_tier3_1104 matches.** constdiff on 9a8a5764 and 93de0184: same constants
in all five. Each artefact tested on its own with tools/tryfn.py --variants; in every function exactly ONE artefact
carried the match, everything else went back to the pre-permuter source:

| Function | Load-bearing artefact (kept, `// matching:` comment) | Without it |
|---|---|---|
| 0x80730 OpenDetail | a field read through a by-value copy of a whole 0x1C8-byte widget (`C_vt_003AB520 pick = g_widgetMgr.m_w5B58; if (pick.m_active)`); the copy is optimised away, but it flips the screen/a home registers that esc400/esc403 could not move | direct read or a `bool` local: 11 |
| 0x17D790 Init | a local copy of `g_game.current->mode` for the first of three vcalls only | 12 (mode loads take EAX) |
| 0x16EF0 UpdatePreSimulation | NOT caching `g_paused` in a local (re-read at each test); the saver/request locals of the old source are fine | `bool app = g_paused`: 28 (the esc91/sv59 EBX/EBP split) |
| 0xE6B70 | a pointer local for `m_items[row].m_10[1]` (the old operand order, `row` read before the m_134 store and the `end` local all fine) | written out at each use: 33 |
| 0x104890 | the first `t` of the smoothstep recomputed from the fields: `(1 - cur/dur) * (3 - 2t) * t` | `t * (3 - 2t) * t`: 45 |

Cosmetic here (removed, still MATCH): an `a_0 = a; a_0 = a_0;` copy used as the switch value, a dead `tmp0 = a_0`,
a doubled `style = 15` store and `unsigned style`, a `w_0 = w` alias, unused `int k`, `while` for `for`, function-top
`signed char j` (int loop counter fine), chained `x = y = 0` stores (0x17D790, 0x16EF0: NOT load-bearing here),
`if (a) if (b) if (c)` nesting for `&&` (0x16EF0), outer `{ }` scopes.

## Speed

Measured on 0x1BC310 in `cg1/online/lobbyclient` (an 80-function TU with a big driver), 45 s per row,
cleanup off, 24-thread machine. Per-cycle times grow with `--jobs` because the workers contend for CPU and
disk:

| `--jobs` | Variants/s | Compile | Link | Score |
|---|---|---|---|---|
| 1 | 4.1 | 0.17 s | 0.09 s | 0.02 s |
| 6 | 12.1 | 0.37 s | 0.15 s | 0.02 s |
| 12 | 14.1 | 0.67 s | 0.24 s | 0.02 s |
| 24 | 14.0 | 1.28 s | 0.54 s | 0.03 s |

- **One cycle is about 0.25–0.3 s on an idle machine.** The old route, `harness.py` per variant, takes about
  2.2 s, because it rebuilds the 18 CRT stubs and every driver object each time.
- **Throughput saturates at about 14–18 variants/s** (about 50–60k an hour) from 12 workers up. Smaller TUs,
  such as `trafficmodels`, reach 18–28/s.
- Before 2026-10-03, 20–50% of variants failed to compile. With the type-aware mutators it is 0–4%; see
  below. Small functions saturate quickly: on 0x2AEA0, 1493 of 4057 proposals were duplicates, and on 0x2D530
  942 of 1387.
- **A `/Zs` (syntax-only) pre-compile doesn't pay.** On `vehicle/raceposition` under load, `/Zs` takes about 0.19–0.2 s
  against 0.45–0.7 s for the full `/c /GL` compile, and the link adds about 0.5 s on top. Under `/GL`, the
  compile step is mostly the front end anyway, and a failing variant never reaches the link. So `/Zs` would add
  about 0.2 s to every good variant to save about 0.3 s on each bad one. It only breaks even at a failure rate
  of about 40%, and the rate is now a few percent. The static checks in `check.py` cost microseconds instead.

### Contention with agent rounds (2026-10-15)

The idle-machine numbers above were not what the unattended runs got. Over the 506 runs in `build/permuter/` logged
with 24 workers, the average was **2.6 variants/s, with 3.8 s compile + 8.7 s link per cycle**: those runs shared
the machine with agent rounds (harness, `progress.py`, `ltcgfull.py`). Re-measured idle the same day (0xD0890,
`frontend/widgets/profilemessagebox`, 60 s each, seed 1): 3 workers 8.8/s, 6 12.1/s, 12 15.2/s, 24 16.2/s. Link time
doesn't follow TU size: the same TU logged 0.67 + 1.59 s in one run and 4.05 + 9.76 s in another.

- `--jobs` now defaults to min(12, cpu_count): 24 workers add about 7% alone and take CPUs from everything else.
- `--priority below` (the default) puts the permuter and, by inheritance, its workers and their `cl`/`link` at
  BELOW_NORMAL: it takes idle CPU without slowing an agent waiting on its harness run (agents pay for their wait in
  context re-reads), and runs at full speed when nothing else is.

### Parser fixes from the failure log (2026-10-15)

`failures.txt` of a 1200 s run on 0x9EE60 (`frontend/online/lobbypage`) had 873 build failures in 4687 variants
(19%), nearly all from two parser bugs, not from the mutations themselves:

- **Template-ids lexed as comparisons.** `At<SLobbyGameParams>(0x131C)` became `At < SLobbyGameParams > (0x131C)`,
  and `cmp_rewrite`, `commute`, `cast_toggle`, `flip_if` and others rewrote it into
  `(SLobbyGameParams > &At) > (0x131C)`. `cparse.merge_template_ids` now lexes `name<plain type args>` followed by
  `(` or `::` as one token, which `is_id` accepts.
- **Cast scope lost before a postfix operator.** `access_simplify` turned `*((char *)&g + 5)` into
  `(char *)&g[5]` (637 failures alone). `cparse.postfix_paren` parenthesises a base that starts with a cast or a
  prefix operator: `((char *)&g)[5]`.

After both fixes, the same function for 90 s with 12 workers: 38 build failures in 705 variants (5.4%), all of them
link errors. Tests: `tools/test_permuter_core.py` (it includes a lex/join round trip over every src file).

## Worker processes (2026-10-03)

The workers used to be threads of one Python process. The per-variant Python work (parse, mutate, typeinfo,
check, capstone scoring) holds the GIL, so throughput stopped growing at about 5 variants/s whatever `--jobs`
said, with the Python process at about 0.66 cores and only 2-3 CL/Link processes alive. The workers are now
processes (`multiprocessing`, `spawn` start method, `tools/permuter_core/search.py`):

- Each worker process unpickles `(adapter, options, source text)`, calls `Adapter.attach()` (B3Adapter rebuilds
  the capstone instructions of the original there; they don't pickle), and builds its own `Search` (parse, type
  database) and `w<N>/` directory. The parent's `setup()` builds the shared driver objects and CRT stubs once.
  Startup is 5 s on an idle machine, 15-25 s under load (a batch pays it once per function).
- The parent (`Search.run`) is a coordinator: it owns the best score, the pool of equal-score variants (16), the
  dedupe set, the mutator statistics and the adaptive weights. Workers report an improvement at once, and send
  statistics deltas, new hashes and equal-score variants every second (`SYNC_EVERY`). The parent replies with the
  current best, pool (only when it changed), weights and the hashes the others have seen. So the weights, dedupe
  set and iteration counters lag by about a second; `--iters` can overshoot by about that much.
- The hill climb is unchanged inside a worker: equal scores accepted, restarts from the pool, and the cleanup
  phase and the tidy pass run as before. The cleanup phase reuses the same processes (a new command), and the
  parent accepts a shrink only if it still beats the best (`clean` messages).
- Cleanup and `--all-nonmatching` resume from `summary.csv` are unchanged. A worker that dies is reported and
  the rest continue.

Scaling, `world/trafficsystem` 0x1A4150, `--time 90 --cleanup 0 --no-tidy --seed 1`. These ran while the
background batch permuter was using the machine (about 30% of its 24 threads), so the absolute numbers are well
below an idle machine's and only the comparison means anything:

| `--jobs` | Threads (before), variants/s | Processes (after), variants/s |
|---|---|---|
| 4 | 3.1 | 4.0 |
| 8 | 2.2 | 1.9 |
| 16 | 2.5 | 2.9 |

The remaining limit under that load was the toolchain itself, not Python. A bare loop of N threads calling
`B3Adapter.evaluate` (compile + link, no search work at all) reached 1.0 builds/s at N=1, 1.4 at 4, 2.0 at 8 and
3.2 at 16, and the compile time of one build rose from 0.58 s to 2.2 s: concurrent CL/Link processes slow each
other down on this machine. The process version matches that ceiling (2.9/s of 3.2/s at 16). Re-measure on an
idle machine for the real gain; run the bare-build loop first to see the ceiling.

## Validation (2026-10-03, seed 1, 24 workers)

Scores are `harness.score` values.

| VA | TU | Annotated problem | Start | Best | Matched | Run |
|---|---|---|---|---|---|---|
| 0x1A5880 | `world/trafficsystem` | `push esi` placement around the frozen-flag test | 9 | **0** | **yes**, in 2 s (33 variants) | 60 s budget |
| 0x1A4420 | `world/trafficsystem` | Row-0 store before the `dst` lea | 9 | **0** | **yes**, in 30 s (578 variants); 19 s on re-run | 180 s budget |
| 0x14FC30 | `audio/trackaudio` | Block layout of a compare chain | 22 | 11 | no | 180 s, 2991 variants |
| 0x1BC310 | `cg1/online/lobbyclient` | `ev->m_error` reload vs EBX | 26 | 22 | no | 180 s, 2888 variants |
| 0x1BC250 | `cg1/online/lobbyclient` | EDX/EAX swap for `g_lobbyRecord` / `m_lobby` | 7 | 7 | no | 300 s, 3735 variants |
| 0x2AEA0 | `gamemodes/onlinemode` | memcpy src/dst load order | 2 | 2 | no | 180 s, 2564 variants |

**0x1A5880 (applied with `--apply`).** The fix was to write the frozen-flag choice as an if/else that repeats
the whole `AdvanceLink(this, i, …)` call, instead of a ternary argument (`ternary_if`). This is the same
shape as the r3_cg1 rule "write an if/else that repeats a whole Send call per branch". The TU went from 14/25
to 15/25 in `progress.py`, with no regressions. The full `progress.py` run then reported 1122 matched / 1521
attempted.

**0x1A4420 (not applied, review first).** Both runs matched, but only through odd copies. The cleaned
variant is:

```cpp
dst->row[0].v = t.v = driver->m_matrix.row[0].v;
t.v = driver->m_matrix.row[1].v;
CVec4 *tmp1 = dst->row;
CVec4 *tmp0 = tmp1;
tmp0[1].v = t.v;
```

Two things here are load-bearing:
- the chained store for row 0;
- the pointer copy for row 1. A single `CVec4 *row = dst->row; row[1].v = t.v;` still differs by 3 lines,
  and so does the chained store alone (`build/permuter/scratch/v1a4420.txt` through `variants.py`).

A more natural source probably exists. The variant is kept in
`build/permuter/world__trafficsystem__0x1a4420/match.cpp`.

**Partial gains.**
- 0x14FC30 halved its score by reordering the if/else chain: the `type 0/1` case went to the else branch
  (`flip_if`, `swap_else_if`, `cmp_rewrite`).
- 0x1BC310 dropped by 4. Some of its improvements are semantic changes, for example `(char)ev->m_error == ok`.
  That is fine only if the result ends up matching.

**No gain.** 0x1BC250 and 0x2AEA0 are scheduling and register-assignment differences in a few loads, and no
body-level rewrite tried here moved them. They likely need a stand-in, declaration or header change, which
the permuter can't make.

The first 0x1BC250 run lost 3 of its 24 workers to `PermissionError` on the TU copy, because a scanner holds
freshly written files on Windows. The adapter now retries the write, and a worker that hits an unexpected
error restarts instead of dying.

## Build failures: type-aware mutators (2026-10-03)

Batch runs reported 30–50% compile failures, for example 1847 of 3834 variants on 0x1B2DF0 and 1692 of 4260 on
0x2D530. The new `mutators.csv` and `failures.txt` outputs showed where they came from:

| Cause | Example (`failures.txt`) | Fix |
|---|---|---|
| Expression mutators edited declaration heads | `last *UTF16 = dst + size - 1;` (C2065), `(char) UTF16 *last` | `InitSlot`: declarations expose only their initialiser |
| Temporaries typed `void`, or by a same-named function elsewhere | `void tmp0 = SeriesAbort();`, `char *tmp0 = LoadStage(0);` | Class-aware method lookup; `void` and unknown types refuse the mutation |
| The 8% random retype picked a pointer type | `int tmp0 = dst;`, `float tmp0 = last;` | Retype only among arithmetic types |
| `*` inside a cast taken as an operator | `*(const * CRacer *) a` (C2146) | `binary_flags` skips cast type tokens |
| Casts on pointers | `dst < (unsigned char) last` (C2446), `size + dst - (float) 1` | Typed `cast_toggle` |
| `const` on written or uninitialised locals | `*last = 0;` (C2166), `const int tmp0;` (C2734) | `const_toggle` guard, and a static check |
| A chained store across types | `LB_NEWARG(client) = LB_NEWCB(client) = 0;` (C2440) | `chain_assign` needs both types known and compatible |
| An inlined cast bound to the following `->` | `(CLobbyClient *) user->m_failed = true;` (C2227) | `inline_local` parenthesises a non-chain initialiser |
| A while→for loop moved a declaration into the for scope while it was still used after the loop | `*last = 0;` (C2065) | `loop_form` keeps it out |
| A broken signature (see below) left the parameters untyped | `int tmp0 = dst;` | `Func.signature` skips code before the definition; `__int64` returns are kept |

**Static checks** (`check.py`) refuse a tree, before it is built, for any of these:
- unbalanced brackets;
- a function-body local used outside its scope or before its declaration;
- a name declared twice in one scope;
- an initialised declaration jumped over by a `case` label or a forward `goto`;
- a const local that is written, or declared without an initialiser;
- `return` with or without a value against the return type;
- `break` or `continue` outside a loop.

Names that might be globals or fields aren't tracked, so they are never refused: that covers names from the
type database, the class and its bases, and identifiers in the TU before the function. Over all 1645 annotated
bodies in `src/`, the checks refuse none of the originals. If they refused the original body, the search would
turn them off for that run and log why.

On an offline sample (425 functions, 4 tries per mutator each, nothing compiled), the checks refused 2–4% of
`introduce_temp`, `cache_member`, `swap_adjacent`, `move_stmt` and `reorder_decls` results. Almost all of those
were declarations placed inside a `switch` before a later `case`, or uses moved above their declaration. In
the validation runs below they refused nothing, because the typed mutators had already stopped producing those
shapes. They are a safety net.

**Adaptive weights.** Every 32 built variants, each mutator's weight becomes

    base weight × max(0.1, Laplace-smoothed build-success rate) × min(3, 1 + 30 × improvements / (built + 10))

A variant that fails blames every mutator that produced it, and refused variants don't count. The weights at
the end of a run are in `mutators.csv`. With failures now rare, the improvement bonus does most of the work.
In the 0x14FC30 run, `introduce_temp` (3 improvements) ended at weight 13.9 against its base of 8.

### Validation

The runs used seed 1, 120 s, `--jobs 4` and `--cleanup 0`. "Before" was the previous core, with only the
statistics added. Both ran while a 24-worker batch was using the same machine, so their variants/s numbers
(1.4–4.1) are dominated by the load and can't be compared. The failure rates can.

| VA | TU | Before: failed / built | Best | After: failed / built | Best |
|---|---|---|---|---|---|
| 0x1B2DF0 | `cg1/string/wstring` | 230 / 554 (41.5%) | 8 → 8 | 0 / 175 (0%) | 8 → 8 |
| 0x2D530 | `track/championshipchallenge` | 122 / 259 (47.1%) | 4 → 4 | 0 / 182 (0%) | 4 → 4 |
| 0x18E860 | `vehicle/raceposition` | 60 / 214 (28.0%) | 6 → 6 | 0 / 321 (0%) | 6 → 6 |
| **total** | | **412 / 1027 (40.1%)** | | **0 / 678 (0%)** | |
| 0x1BC310 | `cg1/online/lobbyclient` | 70 / 357 (19.6%) | 26 → 26 | 16 / 435 (3.7%) ¹ | 26 → 23 |
| 0x14FC30 | `audio/trackaudio` | 97 / 495 (19.6%) | 22 → 13 | 0 / 417 (0%) | 22 → 11 |

¹ Measured before the `chain_assign` and `inline_local` fixes; all 16 failures came from those two shapes. A
60 s re-run after the fixes, with seed 2, built 166 variants with 0 failures and reached 26 → 22.

An earlier "after" round, before the cast-operator and `loop_form` fixes, gave 15/473 (3.2%), 0/445 and 13/250
(5.2%) on the first three rows.

None of the three required functions moved its best score in 120 s, before or after:
- 0x2D530 is a whole-program difference: "as 0x2D510", which already matches in its harness.
- 0x18E860 is a load-order difference that no body rewrite here reaches.
- 0x1B2DF0 never was a valid target; see the next paragraph.

On the two larger functions, the after runs did as well or better: 0x1BC310 went 26 → 23 where it had stayed at
26, and 0x14FC30 reached 11 against 13.

**A wrong-function bug (0x1B2DF0 and six others).** `// FUNCTION: 0x001b2df0 … HEADER_INLINE(void WStrCpy(…))`
has no body in the TU, so the permuter took the next body after the annotation, which is `WStrNCpy`, an already
matching function. It mutated that body while scoring `WStrCpy`'s code, so the score could never move. The
batch spent 300 s on it, and the same happened for 0x152B00, 0x340E0, 0x1587E0, 0x11D90, 0x13D10 and 0x11900,
7 of the 344 batch targets. The adapter now refuses an annotation that is followed by another `// FUNCTION:`
annotation before the next body. The batch reports these as errors. The validation row above for 0x1B2DF0
measures failure rates on `WStrNCpy`'s body, and is still a fair before/after comparison of the mutators.
