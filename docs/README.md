# Documentation

Most of these pages were written while the game was being decompiled, many by AI agents, and tags such as `esc12`, `p2x` or `rf3` in them are the names of
work rounds. A page marked *diary* describes the day it was written; statements in it such as "not yet matching" are history: all functions match now.

Words that all pages use:

| Word | Meaning |
|---|---|
| match | a function of ours compiles to the same instructions as the game's |
| harness | the test build of one source file with its driver and stand-ins from `harness/` (`tools/harness.py`, `tools/tryfn.py`) |
| TU | translation unit: one `.cpp` file with its headers |
| stand-in | a small replacement for a function or object of another file, only for the test build |
| LTCG, `/GL` | link-time code generation: the linker compiles the whole program at once, so a function's code depends on its callers and callees |
| convention | which registers a function gets its arguments in; under LTCG the compiler chooses that per function |
| VA | virtual address in the game's memory; `0x000d6d20` in a `// FUNCTION:` line is one |
| XBE | the Xbox's executable file; `default.xbe` is the game's |
| blob | bytes copied from the original file |

## Read first

These two are enough to begin:

| Doc | What it covers |
|---|---|
| [SOURCE_QUALITY.md](SOURCE_QUALITY.md) | The quality map: what its colours mean, what a readability review takes and how it is recorded ([quality_reviews.json](quality_reviews.json)) |
| [CONTRIBUTING.md](CONTRIBUTING.md) | **Reading and changing the source** (start here): setting up, where things are, what the odd-looking parts mean, style, comments, names, what to check before a commit |
| [research/game-architecture.md](research/game-architecture.md) | How the game is built: code layout, the global objects, start-up and frame, save format, maths library |

When you need them:

| Doc | What it covers |
|---|---|
| [research/original-bugs.md](research/original-bugs.md) | Likely mistakes of the original game, found by reading its code; `src/` keeps them, the PC version may correct them |
| [DECOMP_WORKFLOW.md](DECOMP_WORKFLOW.md) | How to rework a function so that it still matches: layout, annotations, the loop, stand-ins |
| [../PROGRESS.md](../PROGRESS.md) | Current status and the latest work |
| [PLAN.md](PLAN.md) | The original plan in phases, with what became of it |

## The game

| Doc | What it covers |
|---|---|
| [../config/symbols.csv](../config/symbols.csv) | **Every identified address**: name, kind, calling convention, confidence, source |
| [research/subsystems.md](research/subsystems.md) | Which part of the game each address range belongs to; the tuning values (ValueDB, `vdb.xml`); the loaders of the asset files |
| [research/classes.md](research/classes.md) | The C++ classes as their vtables show them: 298 vtables, constructors, virtual calls, the big container objects (`config/vtables.csv`, `config/vtable_slots.csv`) |
| [research/physics-structs.md](research/physics-structs.md) | Layouts of the car physics records: body, definition, damage, wheels |
| [research/ps2-map.md](research/ps2-map.md) | The link maps of a PS2 prototype of June 2004, where many real names come from (`tools/ps2map.py`, `tools/ps2correlate.py`) |
| [research/file-split.md](research/file-split.md), [xcu-segmentation.md](research/xcu-segmentation.md) | How the code was divided into the original's source files (`config/tu_split.csv`, `config/xcu/`) |
| [research/takedawn.md](research/takedawn.md) | takedawn, a static recompilation of the same file by others: what it tells us |

## Matching

| Doc | What it covers |
|---|---|
| [RULES.md](RULES.md) | The matching rules by topic, one line each. Dense, written for agents; a place to search, not to read |
| [research/ltcg-conventions.md](research/ltcg-conventions.md) | **How LTCG picks calling conventions**, stand-in recipes, `tools/convprobe.py` and `include/core/conv.h` |
| [research/ltcg-matching.md](research/ltcg-matching.md) | *Diary.* How to match VC 7.1 `/GL` + `/LTCG` code, with the evidence: the sections since 2026-11-17; the 544 older ones are in the archive tag (below). After adding a section at its end run `python tools/docsplit.py` |
| [research/flags-investigation.md](research/flags-investigation.md) | How the compiler flags were found; floating point, inline assembler and other rules |
| [research/renderware-matching.md](research/renderware-matching.md) | RenderWare 3.6 in `src/renderware/` (plain C without `/GL`): files, flags, the loop (`tools/rwmatch.py`), differences from 3.7 |
| [research/permuter.md](research/permuter.md) | `tools/permuter.py`, which searches for a matching form by itself |

## Building the game's file

| Doc | What it covers |
|---|---|
| [research/final-link.md](research/final-link.md) | **The link that gives the original's SHA-1**: the recipe at the top, then a *diary* of how it got there |
| [research/ltcgfull-gap.md](research/ltcgfull-gap.md) | *Diary.* Why a function that matches alone can differ when the whole program is linked (`tools/ltcgfull.py`) |
| [research/header-constants.md](research/header-constants.md) | The constants every game file gets from its headers (`include/core/consts/`), and why their order matters |
| [research/data-definitions.md](research/data-definitions.md), [ltcg-data-layout.md](research/ltcg-data-layout.md), [bss-order.md](research/bss-order.md) | Where the linker puts data, and how that shapes our definitions (`tools/datadefs.py`, `tools/bsspredict.py`) |
| [research/text-regions.md](research/text-regions.md) | What lies where in the code section: game, RenderWare, Xbox libraries, EA's library |
| [research/xbox-platform.md](research/xbox-platform.md) | The disc and XBE formats, signing, the XDK 5849 and how to unpack it, library versions |
| [research/phase1-xbe-container.md](research/phase1-xbe-container.md), [phase3-relink.md](research/phase3-relink.md) | Every field of the XBE header; from the linker's output to an XBE |

## Running it, and the PC version

| Doc | What it covers |
|---|---|
| [../port/README.md](../port/README.md) | What the PC version adds, fixes and keeps |
| [research/pc-port.md](research/pc-port.md) | How the PC version works: graphics, sound, files, platform layer |
| [research/pc-port-online.md](research/pc-port-online.md) | Online play: the game's protocol, our lobby server, NAT traversal |
| [research/pc-port-web.md](research/pc-port-web.md), [pc-port-web-assets.md](research/pc-port-web-assets.md) | The version for a web browser, and its game data |
| [research/pc-port-gaps.md](research/pc-port-gaps.md), [pc-port-future.md](research/pc-port-future.md) | What is missing, what is planned |
| [research/port-testing.md](research/port-testing.md) | `tools/porttest.py`: comparing the PC version with the original |
| [PLAYING.md](PLAYING.md), [research/emulator.md](research/emulator.md) | Running an Xbox build in the emulator xemu, by hand and from scripts |

## What was removed, and how to read it

The working papers of the decompilation are no longer in the tree (taken out on 2026-12-28 and 2026-12-30). The git tag `decomp-archive-2` has them, and pages
and comments still name some. A report named without a folder (`rvc.md`, `pa3.md`) was in `docs/research/batches/`. The older tag `decomp-archive` has four more
reports (`hk2_07`, `mvploop82`, `sv15_04`, `w26c`) and the owner's answers about the menus (`docs/research/frontend-widgets-questions.md`).

| Was | What it was |
|---|---|
| `docs/research/batches/` | one report per work round (`esc676.md`, `gm1.md` ..) |
| `docs/research/wave*.md`, `pilot-*.md`, `*consolidation*.md`, `r1-cg1.md` | the first rounds, and how doubled types were merged |
| `docs/research/ltcg-matching-1.md` .. `-4.md` | the matching diary before 2026-11-17: 544 sections, which rules and comments cite as `ltcg-matching.md "<section>"` |
| `docs/research/final-link.md` before "f41d" | the first 54 sections of the final link's diary (`p5_link1`, `esc53` .. `f41c`) |
| `docs/RULES.md` "More findings", "Promoting MVP drafts" | about 900 rules in the order they were found, not by topic: search them when a function stops matching and the sheet has no answer |
| `docs/research/mvp-link.md`, `equiv-levels.md` | the first playable build; how near a function that did not match was (`tools/equiv.py`) |
| `docs/matching-notes/` | the matching diary that once stood in the source comments, one file per source file |
| `docs/progress-history/*.svg` | dated copies of the progress map (`history.json` with the numbers is still here) |
| `docs/research/` `inference-cost.md`, `supervisor.md`, `decomp-wtf.md`, `spikes/` .. | running AI agents on this; comparison with other projects and tools |
| `research/` | compiler experiments; `bsshash/predict.py` is now `tools/bsspredict.py` |
| `skills/` | general write-ups of methods, for other projects |
| `tools/` | about 155 scripts that looked for reasons why a function did not match yet, and those that ran the rounds |

```sh
git show decomp-archive-2:docs/research/batches/esc676.md     # read one
git grep -n 0x185360 decomp-archive-2 -- docs/                # search them all, by address or by a cited section ("esc631")
git checkout decomp-archive-2 -- tools/slotmap.py             # bring one back
```

When you write here: give evidence (addresses, file names), say how sure you are, and mark a guess as one.
