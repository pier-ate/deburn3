# Documentation

| Doc | What it covers |
|---|---|
| [DECOMP_WORKFLOW.md](DECOMP_WORKFLOW.md) | **How to decompile a function/TU**: layout (`src/`, `include/`, `harness/`), annotations, the harness loop, parallel-agent rules |
| [research/subagent-cache-rules.md](research/subagent-cache-rules.md) | Shareable, project-neutral write-up: keep Claude Code subagents' 5-minute prompt cache warm (no tool call over 4 min, bounded polls), with before/after numbers and `tools/cacheaudit.py` |
| [RULES.md](RULES.md) | **The one-page rules sheet agents read** (workflow commands, conventions R1-R7, stand-in recipes, top matching tricks); pairs with the per-batch context pack from `tools/ctxpack.py` (see [research/inference-cost.md](research/inference-cost.md)). Add one line here whenever a new rule lands in the research docs |
| [PLAN.md](PLAN.md) | The phased plan, from setup to the byte-identical XBE and then the PC port |
| [../PROGRESS.md](../PROGRESS.md) | Current status and dated session log |
| [research/ltcg-matching.md](research/ltcg-matching.md) | How to match MSVC 7.1 `/GL` + `/LTCG` code; harness usage; rules learned, with evidence |
| [research/ltcgfull-gap.md](research/ltcgfull-gap.md) | Why harness matches are lost in the whole-program link (`tools/ltcgfull.py`): causes with counts, tooling fixes, merge items, hot callees (esc12) |
| [research/final-link.md](research/final-link.md) | Phase 5 hybrid final link (`tools/finallink.py`, `tools/finaldiff.py`): src + per-function COMDAT blobs laid out by `/ORDER`, measured against the original; ranked blockers to byte identity (p5_link1) |
| [research/mvp-link.md](research/mvp-link.md) | First XBE built from `src/` (`tools/mvplink.py`): extracted RenderWare/EA/data blobs, aliases into original data, trap stubs, zero data, known runtime blockers; first xemu boot result |
| [research/emulator.md](research/emulator.md) | Running builds in Cxbx-Reloaded and xemu; `tools/xisopatch.py` + `tools/xemurun.py` (GDB-stub boot loop: traps, faults, backtraces, screenshots) |
| [research/data-definitions.md](research/data-definitions.md) | Typed data definitions for the whole-program link: `tools/datadefs.py` ownership by address, data stand-ins and the escape policy in ltcgfull (esc14) |
| [research/ltcg-data-layout.md](research/ltcg-data-layout.md) | Where LTCG puts data: `.rdata`/`.data`/`.bss` order, string and float literal pools, vtables, jump tables, `.CRT$XCU` initialisers; experiments in `research/phase1/dataorder2/` and checks against the XBE |
| [research/xbox-platform.md](research/xbox-platform.md) | XDVDFS, the XBE format and signing, XDK 5849 toolchain facts, library QFE records |
| [research/physics-structs.md](research/physics-structs.md) | Canonical layouts of the car physics records (car body, definition, part model, damage state, part-effects object, wheel) with offsets and evidence VAs; view-struct merge map (esc42) |
| [research/game-architecture.md](research/game-architecture.md) | Burnout 3's code layout, global objects, startup, save format, maths library |
| [research/phase1-xbe-container.md](research/phase1-xbe-container.md) | Where each XBE header field comes from and how to reproduce it |
| [research/phase3-relink.md](research/phase3-relink.md) | How the PE→XBE pipeline works and how the byte-identical blob relink is built and verified |
| [research/xcu-segmentation.md](research/xcu-segmentation.md) | Splitting the 13,959-entry `.CRT$XCU` table into about 527 source files in link order; the 7 shared header blocks (`config/xcu/`, scripts in `tools/research/xcu/`) |
| [research/subsystems.md](research/subsystems.md) | Subsystem map of game code (57 ranges), ValueDB tuning system (hash, registry, `vdb.xml`), asset loaders (`config/subsystems/`) |
| [research/text-regions.md](research/text-regions.md) | Byte-complete `.text` region table (`config/text_regions.csv`): game, RenderWare, XDK libs, EA online SDK, CRT, initialisers; island and QFE analysis |
| [research/classes.md](research/classes.md) | 298 vtables / C++ class families, constructors, virtual calls, 7 global containers (`config/vtables.csv`, `config/vtable_slots.csv`) |
| [research/flags-investigation.md](research/flags-investigation.md) | Compiler-flag matrix (21 sets) on 17 game functions; x87/inline-asm, `_ftol2`, NRVO and other matching rules |
| [research/file-split.md](research/file-split.md) | First split of game code into **561 source files** (`config/tu_split.csv`); anchoring method, proposed `src/` layout, problem areas |
| [research/frontend-widgets-questions.md](research/frontend-widgets-questions.md) | Question sheet for the user (who knows the game): 26 front-end widget classes identified (text bank `Data/Globalus.bin` decoded, PS2 prototype `CB3*Component` names), 206 field/enum questions with xemu checks |
| [research/pilot-core.md](research/pilot-core.md), [pilot-frontend](research/pilot-frontend.md), [pilot-render](research/pilot-render.md) | Phase 4 pilot reports: shared `include/core` maths API, matching rules found, workflow friction |
| [research/bss-order.md](research/bss-order.md) | **`.bss` order solved:** the front-end identifier hash (1,024 buckets) orders zero-initialised globals; `$S<n>` rule for dynamically initialised ones; `research/phase1/bsshash/predict.py` |
| [research/permuter.md](research/permuter.md) | `tools/permuter.py`: unattended source permuter for NONMATCHING functions; `harness.py --score`; mutation list; throughput (and its contention with agent rounds); validation results |
| [research/supervisor.md](research/supervisor.md) | `tools/supervisor.py`: short headless `claude -p` sessions run by plain code (soft stop, shared cached rules, 5-min TTL, self-check, landing); measured against long escalation agents |
| [research/decomp-wtf.md](research/decomp-wtf.md) | What we took from decomp.wtf (2026-10-15; archived, continued as decompdecomp) and why we didn't switch: `tools/lookalike.py` look-alikes in the context pack, the aligned and classified `harness.py --show` diff, the attempt log, leaner worker rules and prompts; "Route A" (this repo as its fork-mode project) assessed |
| [research/xbox-decompdecomp.md](research/xbox-decompdecomp.md) | **Route B plan:** original Xbox support in decompdecomp. Its Windows PC path (`scratch_pe.py`, `pc_template`) as the base; phase 1 non-LTCG (XBE reader, kernel thunks, bring-your-own XDK, ghidra-xbe, library set-aside, test fixture); phase 2 LTCG mode (dll2coff base objects, harness context, judge parity); phase 3 XBE export; which of our tools carry over; order of work. Spike results (2026-10-18) in [research/spikes/](research/spikes/): wibo + XDK (works with two shimmed APIs), community VC 7.1 = XDK compiler (hash-identical), objdiff vs harness (agree on real code, weaker as a gate) |
| [research/ltcg-conventions.md](research/ltcg-conventions.md) | **How LTCG picks custom calling conventions**, plus stand-in recipes, `tools/convprobe.py` and `harness/common/conv.h` |
| [research/consolidation-3.md](research/consolidation-3.md) | Post-wave-3 header consolidation: one CFileDevice, RegisterFloat order, state-machine inlines, front-end stand-in/screen merges; skipped items and new rules |
| [research/ps2-map.md](research/ps2-map.md) | The June 2004 **PS2 prototype link maps** (CodeWarrior; untracked in `build/`): text and binary map formats, `tools/ps2map.py`, `tools/ps2correlate.py` (real names proposed for Xbox functions and TUs, with confidence), accuracy estimate, how to apply the names |
| [research/equiv-levels.md](research/equiv-levels.md) | Equivalence levels of NONMATCHING functions (exact/regalloc/names/reorder/different), the LTCG boundary rule, port-ready counts (`tools/equiv.py`) |
| [../config/symbols.csv](../config/symbols.csv) | Identified addresses: name, kind, calling convention, confidence, source |

Conventions: give evidence for claims (addresses, harness case files), mark confidence, and keep
names marked "placeholder" until the subsystem is understood.
