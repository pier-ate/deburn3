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
python tools/permuter.py world/trafficmodels 0x1A5880 --weights ternary_if=20,commute=0
```

- `<tu>` can be `src/world/trafficmodels.cpp`, `world/trafficmodels` or just `trafficmodels` if that name is unique.
- `--jobs` defaults to `os.cpu_count()`. `--restart N` (default 40) sets how many non-improving steps a worker
  takes before it restarts from the best pool. `--report-every S` sets the interval between progress lines.
- The run stops at `--time`, at `--iters`, or at score 0.
- Outputs go in `build/permuter/<tu>__<va>/`:

  | File | Contents |
  |---|---|
  | `best.cpp` | The whole TU with the best variant (written as soon as a new best is found) |
  | `match.cpp` | The same, when the score reached 0 |
  | `best.diff.txt` | The harness side-by-side for the best variant |
  | `history.csv` | Time, iteration and best score |
  | `log.txt`, `result.json` | The run log, and the start and best scores, counts and cycle timings |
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

## How it works

**Layout.** The core in `tools/permuter_core/` knows C/C++ source text, and nothing about this project, MSVC
or the XBE:

| Module | What it does |
|---|---|
| `cparse.py` | Lexer, light statement tree, renderer, expression helpers (operand spans by precedence, negation, postfix chains) |
| `mutate.py` | The weighted mutators (`MUTATORS`), plus a type database grepped from headers for typing new temporaries |
| `source.py` | Finds a function definition after an anchor, parses its signature |
| `search.py` | The `Adapter` interface and the hill-climbing `Search` |

`tools/permuter.py` is the Burnout 3 adapter (`B3Adapter`) and the CLI. An adapter supplies:
- `source()`: the source text;
- `anchor()`: where the function is;
- `type_sources()`: files to grep for types (optional);
- `fixed_statements`: regexes for statements that must never move. Here that's `CONV_*`, the convention pins;
- `setup()`: work shared by all workers;
- `evaluate(text, workdir, show)`: returns `(score, timings, diff)` or raises `BuildFailed`;
- `apply()` (optional).

Porting the tool to another compiler or project means writing a new adapter.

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
2. Render the tree and skip duplicates (a SHA-1 cache of every variant tried).
3. Compile, link and score.

A variant that fails to compile or link is discarded and counted. A worker accepts a variant whose score is
**equal or better** than its current one, so the search can drift across neutral changes. A strictly better
score becomes the global best. Variants that tie the global best join a best pool of up to 16. After `--restart`
non-improving steps, or at random 1% of the time, a worker restarts from a random member of the best pool. A
variant that grows past 1.6× the original token count is dropped. Every new best is printed and written to
`best.cpp`, and the history is kept.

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
| `access_form` | 2 | `&X[i]` → `X + i`, `X[i]` → `*(X + i)`, `p->f` → `(*p).f` |
| `access_simplify` | 2 | The reverse: `(*p).f` → `p->f`, `*(X + i)` → `X[i]`, `(X + 0)` → `X` |
| `drop_unused` | 1 | Delete a local that is never read (when its initialiser has no call) |

New temporaries are typed from parameters and locals, then from a database of field, global and
function-return types grepped from `include/**/*.h` and the TU. When a name has several candidate types, the
choice is random, weighted by frequency. Wrong guesses usually fail to compile and are discarded.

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

## Speed

Measured on 0x1BC310 in `cg1/online/C_vt_003AC6F8` (an 80-function TU with a big driver), 45 s per row,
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
- About 15–25% of variants fail to compile, mostly from badly typed temporaries. Small functions saturate
  quickly: on 0x2AEA0, 1493 of 4057 proposals were duplicates.

## Validation (2026-10-03, seed 1, 24 workers)

Scores are `harness.score` values.

| VA | TU | Annotated problem | Start | Best | Matched | Run |
|---|---|---|---|---|---|---|
| 0x1A5880 | `world/trafficmodels` | `push esi` placement around the frozen-flag test | 9 | **0** | **yes**, in 2 s (33 variants) | 60 s budget |
| 0x1A4420 | `world/trafficmodels` | Row-0 store before the `dst` lea | 9 | **0** | **yes**, in 30 s (578 variants); 19 s on re-run | 180 s budget |
| 0x14FC30 | `audio/audio_015` | Block layout of a compare chain | 22 | 11 | no | 180 s, 2991 variants |
| 0x1BC310 | `cg1/online/C_vt_003AC6F8` | `ev->m_error` reload vs EBX | 26 | 22 | no | 180 s, 2888 variants |
| 0x1BC250 | `cg1/online/C_vt_003AC6F8` | EDX/EAX swap for `g_lobbyRecord` / `m_lobby` | 7 | 7 | no | 300 s, 3735 variants |
| 0x2AEA0 | `gamemodes/gamemodes_013` | memcpy src/dst load order | 2 | 2 | no | 180 s, 2564 variants |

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
`build/permuter/world__trafficmodels__0x1a4420/match.cpp`.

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
