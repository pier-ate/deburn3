# decomp.wtf: what we borrowed (2026-10-15)

[decomp.wtf](https://github.com/i12bp8/decomp.wtf) (MIT, v0.10.0 read on 2026-10-15) is an app that hands an MCP
agent a game one function at a time, compiles each attempt with the period compiler and judges it byte for byte.
It targets N64, PS1/PS2, GameCube/Wii, GBA and DS; "Xbox" is listed as coming, and its only x86 support is a short
generic MSVC guide (`src/decompnet/app/guide/x86.md`). We read it for ideas, not to switch to it.

**Update 2026-10-18:** decomp.wtf is archived (0.10.6). It continues as
[decompdecomp](https://github.com/n-delic/decompdecomp), which has since added Windows PC from scratch (Ghidra,
delinked COFF, objdiff). The plan to add original Xbox support to it ("Route B") is
[xbox-decompdecomp.md](xbox-decompdecomp.md); "Route A" (this repo as a fork-mode project) is at the end of this
file.

## Why not switch

- Its judge compiles one function alone and links it at its address. Under `/GL` + `/LTCG` a function's bytes
  depend on its callers and callees (CLAUDE.md), which is why we have the harness, `ltcgfull.py` and the final link.
- No XBE loader, no MSVC 7.1 / XDK toolchain; its compilers run in Linux (WSL 2 on Windows).
- Its agents get only MCP tools, no shell; ours need `harness.py`, `convprobe.py`, `ctxpack.py` and the rest.
- Most of what it has we already had: score-0 judge (`harness.py --score`), regression-gated shared header edits
  (`gate.py`, `integrate.py`), claims and retry budgets (`workqueue.py`, worker prompt), a permuter
  (`permuter.py`, far richer: 29 parsed mutators against its 7 regex rewrites, adaptive weights, static checks).

## Borrowed

| Idea (their file) | Ours |
|---|---|
| `find_similar` look-alikes (`similarity.py`, after coddog) | `tools/lookalike.py`: instruction-shape sequences (mnemonic + operand kinds), length window + cosine pre-filter, difflib ratio. ctxpack adds a "look-alikes" line per function and the source of a MATCHing one at >= 85%. |
| Aligned, classified diff (`scoring.py` `diff`/`render_rows`) | `harness.py --show`: listings aligned on mnemonics (one extra instruction is one `>` row, not a shifted tail), each mismatch marked `!r` regalloc, `!s` stack-slot, `!i` operand, `!e` encoding, `!x` different, `!<` missing, `!>` extra, `!o` moved; a count per kind first; only mismatches with 2 rows of context; long runs shortened; 80-row cap (`--full` for all). |
| Diff-reading priorities (`guide/workflow.md`) | worker prompt: structure (missing/extra/different/moved) first, operands next, stack slots and registers last. |
| "Be brief: work, don't narrate" (`app/tools.py` prompts) | worker and escalation prompts. |
| The loop (`guide/workflow.md`): change one thing, watch the score, keep what lowers it; the next agent starts from the best attempt; release with what was tried and what is suspected | `harness.py --show` prints the score on the `diff:` line; `tryfn.py` logs every attempt in `build/attempts/0x<va>/` (score, body by hash, context hash), keeps `best.cpp`, flags a WORSE attempt; `--best` prints it; ctxpack shows "best earlier attempt". RULES.md "The loop", the diff-kind legend, and the annotation's new `suspect:` and `best score` fields. |
| `guide/structs.md`, `cpp.md`, `naming.md`, `similarity.md`, `x86.md` | RULES.md: layout recipe in our style (`// +0xNN`, `char p1C[n]`, `m_1C`, CheckSize), constructor member order and inlined base vtable store, cautious naming, look-alike tiers (90%+ start from it, 70-90% reuse the skeleton, note what made one match on its unmatched look-alikes), and no EH in game code (0 SEH prologues, checked). The rest of x86.md (conventions, x87 compares, `_ftol`, switch tables, rep movsd) was already covered. |
| Lean context | the pack's copy of RULES.md drops the MVP-promotion section and the MVP-loop/final-link one-liners (`mkbatch.worker_rules`): 114 KB to 60 KB, about 13k tokens less in every worker context, re-read on every call. |

### Borrowed later from decomp-permuter and decompdecomp (tools1103, 2026-11-03)

| Idea (their file) | Ours |
|---|---|
| decomp-permuter's `perm_*` rewrites (`src/randomizer.py`): pad_var_decl, remove_var, refer_to_var, expand_expr, struct_ref, split/duplicate/self assignment, float_literal, factor_mult/factor_shift | `permuter_core/mutate_ported.py` (low weights, adaptive) and the struct forms in `access_form`/`access_simplify`; the IDO/GCC no-op tricks and perm_inline skipped. permuter.md "Ported from decomp-permuter" |
| decompdecomp's permute (`app/permute.py`, `_permute`): restart base alternates best vs start | `--restart-orig 0.5` in `Search.restart_base()`, plus 2% sideways acceptance (`--sideways`). permuter.md "Restart base and sideways acceptance" |
| decompdecomp's `consoles/xbox/xdklib.py` `match_small`: small library functions placed only next to library code already found, 16 rounds | `libmatch.py --small` (2026-11-03: 207 new small library functions, 74 in `.text`, none in progress.py's game range) |
| look-alike index reused for exact twins | `tools/twins.py` (masked-instruction twins of MATCHes; `--try` builds the twin with the matched body) |
| convention check before code work (standinaudit/convprobe, ours) | `harness.py --show` `conv` lines and verdict (`tools/convverdict.py`) |

## Not borrowed, and why

- **Autopilot** (compile every function's machine draft unchanged, keep what matches): it pays on MIPS, where m2c
  drafts of small IDO/GCC functions often match as is. Ghidra's x86 pseudo-C of LTCG code doesn't compile as is,
  and only about 20 game functions are still unattempted.
- **Their permuter's speed.** Their attempt is one single-function compile (milliseconds); ours is a `/GL` compile
  plus a `/LTCG` link, where code generation happens (about 0.3 s alone). The larger loss was contention: the
  unattended runs averaged 2.6 variants/s against 16/s on an idle machine. Fixed with a lower default `--jobs` and
  below-normal priority, and the failure log showed two parser bugs (19% of variants failing to build, now 5%).
  See permuter.md "Contention with agent rounds" and "Parser fixes from the failure log".
- **Collaboration rooms, GUI, decomp.dev catalog, installers:** not needed for a private, single-machine project.

## Look-alike coverage (2026-10-15)

2621 of 4269 game functions match. Of the 1621 NONMATCHING ones, 12 have a matching look-alike at >= 0.9, 41 at
>= 0.8 and 210 at >= 0.6 (`python tools/lookalike.py --all --floor 0.6`). The duplicates were matched long ago;
the tool helps most when new code (or a newly split TU) arrives, and as a "what should this look like" hint for
escalations.

## Route A: this repository as a fork-mode project (assessed 2026-10-15, not pursued)

Fork mode drives an existing decomp through a `.decomp.wtf.json` manifest (game file, SHA-1, setup commands) and an
`objdiff.json`. Each attempt goes into the source file, the project's build runs, and objdiff judges the unit. It
never compiles anything itself, so LTCG would be our build's problem. What it would take:

1. **Base objects:** a `/GL` object is IL, so cut each TU's harness DLL (TU + driver + stand-ins, `/LTCG`) back
   into a COFF object with symbols and relocations ("dll2coff": map file, `.reloc`, a disassembly pass).
2. **Target objects:** per-TU objects delinked from the XBE (`tools/delink.py`), renamed to our mangled symbols
   from the `// FUNCTION:` annotations.
3. **Glue:** a `configure.py` writing `build.ninja` (one target per TU: harness, then dll2coff) and `objdiff.json`,
   plus the manifest.
4. **Judge parity:** objdiff doesn't check the 1:1 address mapping or data operands as the harness does; measure
   its verdicts against our MATCHes first. Landings would still go through `integrate.py`'s gate.
5. **Platform:** its installer runs in WSL; our toolchain is native Windows. Fork mode has Windows paths, so
   running from source on Windows may work.

The catch: its agents get only its MCP tools (no shell), so they'd lose `ctxpack`, `convprobe`, `tryfn` and
`standinaudit`, and its brief knows nothing about LTCG conventions. Those are what our remaining NONMATCHING
functions need most. Estimated 1-2 days of tooling. Worth it only for what it adds: the live view, rooms, and its
loop for cheap or local models. Route B (xbox-decompdecomp.md) reuses items 1 and 4 as its LTCG mode.
