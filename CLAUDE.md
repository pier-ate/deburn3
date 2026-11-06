# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A **byte-identical (matching) decompilation** of Burnout 3: Takedown for the original Xbox (USA retail, title ID `0x4541005B`). It is *not* a static recompilation, despite the folder name. Success means our build reproduces `orig/default.xbe` exactly: SHA1 `2b25b18c759f72386917b711291cf2fb79da5d5c`.

- `docs/PLAN.md` is the phased plan.
- `PROGRESS.md` is the running log of status and session milestones. **Update it as work lands**, not only at the end of a session.
- `docs/README.md` indexes the research docs. **Write everything you learn there**, for future decompilers:
  - matching and compiler behaviour → `docs/research/ltcg-matching.md`;
  - XBE, XDK and Xbox facts → `docs/research/xbox-platform.md`;
  - game structure → `docs/research/game-architecture.md`;
  - every identified address → `config/symbols.csv`.
  Cite evidence (addresses, harness cases).

The eventual goal is a modified **Windows build with D3D12** (maybe Vulkan), built from the matched source. Write decompiled code to be readable, properly typed and portable within what matching allows, and keep Xbox-specific code identifiable.

Scope is Criterion's game code only. The XDK libraries are linked from the real XDK 5849 `.lib` files. RenderWare 3.6 (an internal `RW36Active` build, with no matching SDK) stays as code extracted from the XBE.

## Decompiling

Follow `docs/DECOMP_WORKFLOW.md`. Game source goes in `src/` (annotated `// FUNCTION: 0x<va>`), shared types in `include/`, harness drivers in `harness/`. Check progress with `python tools/progress.py` (per-file harness matches) and `python tools/ltcgfull.py` (all of `src/` linked together with LTCG: the early-warning view of the final link; a function matching in its harness but not here has a cross-file problem). Ghidra pseudo-C for every game function is in `build/decomp/` (regenerate with `python tools/ghidra_decompile.py`).

## The constraint that shapes everything

**The game code was compiled with `/GL` and linked with `/LTCG`.** You can see it in the binary, for example `mov eax, 0x4D6170 / call 0x3C8A0`, where `this` is passed in EAX instead of ECX. Expect two consequences:
- Functions use custom register calling conventions: arguments and `this` arrive in EAX, ESI, EDI or EBX.
- Functions are inlined across source files.

So a function's bytes depend on the whole program. A source file compiled on its own without `/GL` won't match, and decompiled C can't be linked next to leftover assembly in the LTCG part without changing conventions. Per-function matching goes through a harness that compiles with `/GL` alongside stand-in callers and callees. `sdk/xdk5849/XDK/xbox/lib/d3d8ltcg.lib` is also LTCG intermediate code and is part of the final link.

## Layout and untracked inputs

None of these are in git (see `.gitignore`). Never commit them, or any game data, XDK files or RenderWare files.
- `*.iso`: the user's disc image, in the repo root.
- `sdk/xdk5849/`: the XDK 5849 unpacked from its installer CAB, not installed.
  - Compiler and linker: `XDK/xbox/bin/vc71/{CL.Exe,Link.Exe}` (13.10.3077 / 7.10.3077).
  - XBE builder: `XDK/xbox/bin/imagebld.exe` (1.00.5849.1).
  - Headers and libraries: `XDK/xbox/include`, `XDK/xbox/lib`.
- `sdk/rw36_031126/`: RenderWare exporter and tools only. It has no rwsdk headers and no Xbox libraries, so it isn't useful for matching.
- `orig/default.xbe`: the match target, extracted from the ISO.

## Commands

The environment is Windows, using Git Bash or PowerShell, with Python 3.12 and `capstone` 5.

```sh
python tools/xdvdfs.py list                        # list files in the ISO's XDVDFS game partition
MSYS_NO_PATHCONV=1 python tools/xdvdfs.py extract /default.xbe orig/default.xbe
python tools/xbeinfo.py orig/default.xbe           # header, sections, cert, XDK library versions
python tools/xbedis.py orig/default.xbe 0x3c8a0 40 # disassemble 40 instructions at a virtual address
python tools/xbedis.py orig/default.xbe --callers 0x3c8a0   # direct call/jmp sites targeting an address
python tools/convprobe.py xbe 0x146E0 --callers 3        # the original's calling convention for a function, plus call sites
python tools/xbedata.py 0x3B191C 4 --as float     # dump data at a VA (dword|ptr|float|double|word|byte|str|wstr); also --xcu N, --find-float V
python tools/xbe.py dump orig/default.xbe          # every header/cert/section/library field
python tools/xbe.py diff orig/default.xbe other.xbe
python tools/xdk.py {cl|link|lib|imagebld} ...     # run an XDK tool with INCLUDE/LIB/PATH set
python tools/blobrelink.py && python tools/xbe_finalize.py build/phase3/blob/default.xbe build/phase3/blob/default.final.xbe  # byte-identical relink from blobs (prints target SHA-1)
python tools/relocs.py && python tools/delink.py   # delinked relink: every reloc recomputed by the linker; must stay byte-identical
python tools/libmatch.py orig/default.xbe sdk/xdk5849/XDK/xbox/lib/dsound.lib --data --symbols build/hits.csv  # locate library code/data in the XBE
python tools/harness.py research/phase1/harness/case01_raceobj.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show
python tools/progress.py [--jobs 6] [--force] [filter]   # incremental (build/progress_cache.json: per-TU hash of src+harness+transitive headers); always merges into build/progress.json
python tools/permuter.py world/trafficmodels 0x1A5880 --time 600   # unattended source permuter for a NONMATCHING function (--apply, --all-nonmatching; default 12 workers at below-normal priority; --restart-orig 0.5 / --sideways 0.02: restart from the original half the time, accept a worse variant 2%; --gen own|dp|mix (default mix): our mutators alternating with decomp-permuter's randomizer via tools/permuter_gen.py in its own venv ($B3_DECOMP_PERMUTER, else decompdecomp's toolchain folder; falls back to own); docs/research/permuter.md)
python tools/permuter.py --near 0.06 --turn 60 --max-turns 4 [--jobs 4]   # (perm2) near misses only (score <= 0.06 x n_insns x 2, <= --max-insns 400, scores from build/reports/scores.tsv + earlier runs), closest first, rotated in 60 s turns that continue from each function's best.cpp; state in build/permuter/turns.csv
python tools/supervisor.py --round sv4 --scores 17-45 --count 8 [--slots 2] [--model opus] --land   # short headless sessions on near-misses, no coordinating model; --report sv4 for the price-weighted cost; live view: claude --plugin-dir tools/claude-mods/supervisor-pane, then /supervisor (docs/research/supervisor.md)
python tools/lookalike.py 0x11d90 [--source] | --all   # functions with the same instruction shapes, MATCHing ones' source (ctxpack adds them per function; docs/research/decomp-wtf.md)
python tools/tsweep.py <tu-substr|0x<va>> [--t 56,57,58,60,64] [--fcsw 20] [--keep]   # driver -inlT sweep: compiles the TU once, links per threshold (plus the driver's own `drv`) in build/tsweep/ (build/harness/ untouched), scores every function: matched count, MATCHes LOST/gained, NONMATCHING better/worse per setting + a table of the functions that change; ~1 link per T (ltcg-matching.md "esc419": keep T56 unless a higher T loses nothing)
python tools/escprune.py <tu-substr|0x<va> ..> | --all-gameplay [--exclude S] [--jobs 8] [--timeout 900] [--keep]   # (esc567) re-test stale escape decisions: every entry of the TU's driver escape arrays (`void *volatile X[] = {..}`, any name) dropped alone in a scratch copy under build/escprune/ (harness/ untouched; other objects compiled once, one driver recompile + relink per entry), every function scored; GAIN/BETTER/LOSS/MIXED/WORSE per entry + a combo row for the helpful ones -> build/reports/escprune.tsv; ~2 s per entry at --jobs 8; keep a removal only with no MATCH lost (ltcg-matching.md "esc567")
python tools/inlcmp.py [tu-substr] [--threshold-only]   # inline-vs-call leads: NONMATCHING functions whose last harness build calls a header inline out of line that the game's copy does not call, with the driver's -inlT -> build/reports/inlcmp.tsv; no compile; feed the drv_inlT rows to tsweep.py (esc419)
python tools/callset.py [--tu S] [--va 0x..] [--out F]   # (esc484/esc490) direct call sets per NONMATCHING function, game vs our last harness build: C = ours calls a game function the game expands inline (TU-local __forceinline copy: 0x1B1780 459 -> MATCH), R = the game calls what our draft expands (call it) -> build/reports/callset.tsv; ~6 s, no compile; verify each row (name collisions, fn-pointer targets, D3D forms are false positives)
python tools/spillscan.py [--min 3] [VA ..]   # (esc516) plain game functions their callers treat as clobber-all (COMDAT / out-of-line inline copy): callers spill XMM to the stack across the call while none keeps a value in a free register -> build/reports/spillscan.tsv; act on a row with `extern inline` in the owning module (esc514) and re-score its callers; "0 of N keep a value" alone is not enough
python tools/scratchfiles.py [--remove]            # list/delete stale src/**/_variant_<pid>_*.cpp left by killed variants runs (variants.py now writes under build/variants/ and does this at startup; gate/progress/ltcgfull/stagebatch skip _variant_* files)
python tools/shadowscan.py [tu-substr ..] [--va 0x..] [--all]   # (esc569/esc571) shadowed real bodies: a src FUNCTION defined under one name while its TU (src or harness) reaches the same VA under another: STANDIN (a harness body takes the callers: 0x111850 8 -> MATCH) / ALIAS (used, defined nowhere: opaque) / DUP (--all: harness body with the src name); `#if 0`/`#ifdef` drafts marked disabled -> build/reports/shadowscan.tsv; ~3 s, no compile; 0 rows on 2026-11-07 after esc571 (tests: tools/test_shadowscan.py)
python tools/twins.py [--shape] [--try [--limit 20] [--timeout 180]]   # not-yet-matching functions whose instructions equal a MATCH's (addresses masked; also groups of NONMATCHING twins), with the matched source location; --try builds the twin with the matched body in a copy under build/twins/ (never src/) -> build/reports/twins.tsv (2026-11-03: no MATCH twins left, 3 NONMATCHING pairs)
python tools/harness.py <case.cpp ...> --show [--no-conv]   # --show ends with `conv` lines: game vs our convention per differing target and each paired direct callee (UNRES-REGS = opaque call to a register-arg game function), then "conv verdict: conventions differ: fix the driver/stand-in first (...)" or "conventions agree: work on the code" (tools/convverdict.py, 1.5 s budget; --only VA for the rest)
python tools/libmatch.py orig/default.xbe <libs...> --small   # also place small library functions (< --min bytes or no 6-byte fixed run) next to library code already found, up to 16 rounds; lists hits in .text and the LTCG regions with their symbols.csv names
python tools/loopcmp.py [--tu substr] | --va 0xBBB90 | --padrule   # loop shapes game vs our last harness build: ROT = the game has unrotated loops ours rotates (use the esc164 do-while), PAD/NOPAD = loop-head padding differs (follows the code size in front of the loop) -> build/reports/loopcmp.tsv
python tools/retslot.py [--va 0x..] [--callee 0x..] [--tu <substr>] [--game-only]   # how callers read a by-value struct result after the call (eax = through the returned pointer, late = [eax] 4+ instructions later, slot = the stack slot): game vs our harness DLLs per site of every NONMATCHING function, paired by callee and order -> build/reports/retslot.tsv + top disagreeing callees; ~46 s cold (game side cached in build/retslot_game.json) (ltcg-matching.md "retslot.py (return-slot reads)")
python tools/progressmap.py                        # .text memory map by status -> docs/images/progress.svg (tracked) + build/progress/progress_map.html (hover map, per-subsystem table) + a timestamped copy in docs/progress-history/ whenever the map changes (README.md there is the timeline); progress.py runs it automatically (--no-map skips)
python tools/progressanim.py [--seconds 30]          # animate docs/progress-history/*.svg -> build/progress/progress_history.gif + .mp4 (frame time proportional to the real gap between maps, clamped; needs `pip install resvg-py imageio-ffmpeg`, no browser). The history already covers the whole project: the live maps from 2026-10-09 22:31, plus 548 backfilled maps from the first commit (2026-10-01) up to then. To refresh the animation, run progress.py as usual (it adds a live map whenever the map changes) and then this; never re-run the backfill for it
python tools/integrate.py <batch>                  # file a worker's report, merge symbols, re-run progress; runs the gate first and fails on any function claimed matching at HEAD that no longer matches (--force-gate only after reading the problems)
python tools/landbatch.py <batch> -m "msg" [--force-gate] [extra paths]   # integrate + stagebatch + commit, committing nothing unless integrate exits 0 (use this, not a hand-chained integrate; ... && git commit)
python tools/gate.py <batch> | --all-src           # static merge gate: path fence, never-paths (build/ orig/ sdk/ binaries), forbidden added source forms, diff --check (tests: tools/test_gate.py)
python tools/equiv.py --all --jobs 4               # equivalence level of every NONMATCHING function (regalloc/names/reorder/different, LTCG boundary rule) -> build/progress/equiv.json; per TU: python tools/equiv.py <tu-substring> --show (docs/research/equiv-levels.md)
python tools/datacheck.py --report   # (esc578) which global/literal each function reads vs the game (the `DATA?` lines harness.py prints on a MATCH), MATCH + NONMATCHING, from the last harness builds (~35 s, no compile) -> build/reports/datawrong.tsv classed ORDER (same globals, other operand order: VC loads a long sum's last two operands in source order, then the rest right to left) / WRONG / ORDER? / ALIGN (diff paired the wrong rows) / LOW / INFO / STATIC (function-local statics the map doesn't list); a masked MATCH can still read globals in the wrong order
python tools/fieldcheck.py [--va VA ..] [--tu SUBSTR ..] [-v] [--swaps]   # likely WRONG-FIELD bugs in NONMATCHING functions from the last harness builds (~35 s, no compile): aligned same-mnemonic pairs whose memory displacement, integer immediate or float-pool literal differs (FIELD/FIELDR/IMM/FLOAT; stack slots and data addresses skipped), sorted so functions with no other non-register difference come first -> build/reports/fieldcheck.tsv (ltcg-matching.md "fieldcheck.py")
python tools/fieldcheck.py --abs [--all] [--tu S] [--va 0x..] [-v]   # (esc389) wrong globals/fields behind MASKED absolute addresses: each `[abs]` / `push abs` operand of a NONMATCHING function as our `symbol + offset` (harness map + symbols.csv / `// 0x` comments) vs the game's address: ABSFIELD (same object, other offset: g_frontEndRequest.m_1c for +0x24) / ABSSYM (another object), detail tag [new] = neither object occurs on the other side (the strongest); hidden classes swap/static/ea-same with --all; ~40 s, no compile; also part of the default run (--no-abs skips) (ltcg-matching.md "esc389"); --absset [--loose]: each object's [abs] offsets compared as sets regardless of alignment (esc391)
python tools/fieldcheck.py --args [--tu S] [--va 0x..]   # (esc393) constant call arguments, game vs our harness build, call sites paired by callee and order (pushes + register immediates pooled, swapped positions caught: esc382's (1,false) vs (0,true)) -> build/reports/argcheck.tsv; ~1 min tree-wide, no compile
python tools/fieldcheck.py --codeargs [--tu S] [--va 0x..] [--matches]   # (esc406) CODE addresses used as data (callbacks pushed, stored into fields `spr->draw = F`, loaded from const tables like g_2dTextDraw[1]), game vs our harness build, resolved to game functions by name: DIFF / DIFF/T (another function; /T = a table load on one side) / NULL (ours has constant 0 there: a zero harness table, esc404) / TABLE / UNNAMED (driver stub with no address) / UNDEF (harness never defines it: read the source) / MISSING / EXTRA; count differences and inline-vs-call (the callee the other side calls uses it) hidden -> build/reports/codeargs.tsv; ~1 min tree-wide, no compile; --matches checks MATCH functions (expect only UNNAMED)
python tools/mixconv.py [--tu S] [--va 0x..] [--untried]   # src targets whose original convention mixes register and stack params and differs from our last harness build (class, score, game vs our registers, declaration, esc224 suggested order, tried flag) -> build/reports/mixconv.tsv; ~30 s, reads progress.py's builds (docs/research/ltcg-matching.md "esc224")
python tools/alignconv.py [--tu S] [--va 0x..] [--any]   # NONMATCHING targets with a game register param ours lacks, plus the aligned (`and esp`) functions above them in our harness DLL and the game callers' frame kinds: cand=yes = the esc422 aligned-driver lever (prove it with one driver build: in esc423 it moved nothing else), ebx(fwd) = forwarded only -> build/reports/alignconv.tsv; ~50 s, no compile (ltcg-matching.md "esc423")
python tools/standinaudit.py --conv [--tu <substr>] [--jobs 4]   # every stand-in with a known VA: our latest harness build's convention vs the original's (SAME/DIFF + NONMATCHING callers) -> build/reports/standinaudit.tsv; reads progress.py's builds, ~40 s tree-wide (--asm/--esc: the esc35 audits); --leaf: static (~10 s, no builds) stand-in call shape vs the game function, LEAF-OPAQUE (game leaf, stand-in calls g_fp(): esc184) / CALLS-PLAIN (game calls, call-free C stand-in: esc172) with NONMATCHING callers and their best score -> build/reports/standinaudit_leaf.tsv
python tools/foldaudit.py [--tu S ..] [--va 0x.. ..] [--min-conf hi] [-v]   # harness callees/globals FOLDED (two game addresses -> one of ours: unres = undefined under /FORCE:UNRESOLVED, icf = identical stand-in bodies merged) or SPLIT (one -> two) in NONMATCHING functions, from the last harness builds (~80 s, no compile) -> build/reports/foldaudit.tsv; unfold with a distinct sink global, not different arithmetic (ltcg-matching.md "foldaudit.py")
python tools/unresaudit.py [tu-substr ..] [--live] [--va 0x..] [--jobs 6]   # unresolved symbols in each TU's harness link (/FORCE:UNRESOLVED makes them opaque cdecl calls to 0x10000000): relinks the last harness objects (no recompile), attributes every reference to its function, class MANGLE (same name, other decoration: class/struct, const, callconv) / MANGLE-X / MISSING (hint: TUs that define it), CODE/DATA, live, game_conv -> build/reports/unresaudit.tsv; ~1 min tree-wide; defining a callee helps only when the game's takes register args or is a leaf (ltcg-matching.md "unresaudit.py")
python tools/xmmclobber.py [--tu S] [--va 0x..] [--callee 0x..] [--gp] [--lib]   # callee clobber sets, game vs our harness build (XMM0-7 + EAX/ECX/EDX, transitive) per NONMATCHING caller's callee pair, plus the registers each side keeps live across the call (XMM1-7; --gp adds ECX/EDX): FEWER (stand-in writes fewer: CLOB_XMMn()/LEAF_CLOBBER) / MORE (opaque stand-in for a known leaf) / `!` live-across differs -> build/reports/xmmclobber.tsv; ~8 s, no compile; act only on `!` rows whose live register lies in the extra/missing set (esc416: rows without one were neutral in 10 TUs), never swap an opaque call for register-only clobbers when the game callee writes memory (ltcg-matching.md "esc346", "esc416")
python tools/rocallee.py [--tu S ..] [--va 0x.. ..] [--callee 0x.. ..] [--all]   # read-only callee audit (esc372): per NONMATCHING caller, game callee vs our stand-in, transitive memory-write verdict (READONLY-WRITES = game read-only, ours writes: the esc370 lever; WRITES-READONLY = the reverse) + kept-load reload counts game/ours (`!` = the esc370 signature) -> build/reports/rocallee.tsv; ~10 s, no compile; change a stand-in only where the caller shows the reload signature (ltcg-matching.md "esc372")
python tools/constset.py [VA ..] [--tu S] [--vas-from F.json] [--signpairs]   # float values each NONMATCHING function reads from absolute addresses, game .rdata vs our last harness build, as value multisets regardless of alignment (game_only/ours_only/count_diff) -> build/reports/constset.tsv; ~1 s, no compile; a lead list (inlined helpers, c/128 vs *0.0078125), re-run before chasing a constant (ltcg-matching.md "constset.py"); --signpairs: exact-value fold pairs (neg = `x + a*-K` / `0 - a*K` folded, neg~/ulp = folded literal, recip, prod = `a*K1*K2` folded, sum) -> build/reports/constset_signpairs.tsv (ltcg-matching.md "esc435")
python tools/constdiff.py <rev> [..] | --revs-file F [--va 0x..] [--changed-only]   # float literals, g_k<addr> pool values and integer literals of every FUNCTION body a commit changed, before vs after (git history only): a dropped constant after an import or rewrite
python tools/deadscan.py [tu-substr ..] [--va 0x..] [--kinds all]   # text heuristics over src/: DEAD-COPY (struct local only stored into: the 0x2F380 behaviour bug), TAIL-STORE, BOOLIDX (`[(bool)3]`), UNUSED with --kinds all; most rows are fine, read each
python tools/driftnotes.py [--min 5] [--scores F] [--all] [-v]   # NONMATCHING functions worse in build/reports/scores.tsv than the latest score their own note records (drift leads); skips TUs edited after the scores file (--all: STALE) and MATCHes; run build/scoreall.py first (ltcg-matching.md "driftnotes.py")
python tools/callsiteaudit.py [--tu <substr>] [--va 0x..] [--all] [--pushlate | --pushlate-any | --alignfix | --padshape] [--dll-dir D] [--override REL=FILE]   # (--padshape = esc187's alignment-pad shape: the game's local area is exactly 4 bigger than ours, every [esp+k] 4 higher, alignscan mode ALIGNED: column alignpad caller/callee/both/present + padnote name the half to add (ALIGN_NEED in the named callee stand-in / ALIGN_PROVIDER helper in the driver), build/reports/callsiteaudit_padshape.tsv, ~10 s; --alignfix = esc160's late-push alignment rule: column alignfix caller/callee/both names which half is missing in our harness DLL (ALIGN_PROVIDER helper / ALIGN_NEED in the named game callee's stand-in), build/reports/callsiteaudit_alignfix.tsv, ~10 s; pushlate = ours saves ESI/EDI/EBX after the first jcc, the game at entry: the single-site lever's signature) NONMATCHING functions the game calls from >= 2 sites but our harness build (src TU + its drivers, from the built case.dll) calls from <= 1: LTCG specialises single-site callees (esc154, 0xCB470) -> build/reports/callsiteaudit.tsv, ~3 s (ltcg-matching.md "callsiteaudit.py")
python tools/fullgap.py [--va 0x..] [--depth 6] | --cmp A.json B.json   # (esc570) the final-link gap on ltcgfull output: per harness-MATCH function that differs in ltcgfull, entry convention game vs ours (lost EBX/EDI/ESI), linkctx kinds, and for register losers the aligned (`and esp`) src ancestors with the call to wrap in a `static __forceinline` helper (esc568); a candidate list: confirm the culprit with `tools/ebxhunt.py --ltcgfull`; --cmp diffs two runs (final-link.md "esc570")
python tools/ebxhunt.py sub --ltcgfull vehicle/surfaces world/trafficmodels [--cc build/x/copy.cpp=frontend/online/online_004] --va 0x111680 [--aligned]   # (esc577) 1-5 s sublink of a few ltcgfull snapshot objects (TU names or .obj), optionally with a fresh compile of a source/scratch copy in place of one object: register params original vs sublink per VA; --ltcgfull sublinks carry ltcgfull's /EXPORTs (hunt verdicts on paths through virtuals from before esc577 lacked them: re-check); hunt --with OBJ,... for losers that lose with their own object alone
python tools/linkctx.py [--dir build/finallink_esc229] [--va 0x..]   # harness-MATCH functions that differ in a final link: unfaithful harness contexts by kind (1 COMDAT callee, 2 link-only escape, 3 inline-vs-call, 4 pinned member, 5 callee swap/trap) -> build/reports/linkctx.tsv (final-link.md "esc229")
python tools/vdbnames.py                           # name the keys of the disc's /Data/vdb.xml tuning image (key = ValueDBMakeKey CRC) by brute force over XBE string literals -> build/reports/vdbnames.tsv + coverage; ~50 s (game-architecture.md "Tuning data")
python tools/symstarts.py [--all]                  # every `func` row of config/symbols.csv must be a function start: MISALIGNED (mid-instruction) / MID (boundary inside a known function) / FALLIN (Ghidra-only start the previous function falls into) are printed, exit 1; MERGED/GAP-PAD/GAP-RET (real starts Ghidra missed) with --all -> build/reports/symstarts.tsv; ~3 s (tests: tools/test_symstarts.py; ltcg-matching.md "esc408")
python tools/docrefs.py                            # check every address the docs cite: function start, instruction boundary, name agrees with symbols.csv (allowlist config/docrefs_ignore.txt; report build/reports/docrefs.txt)
python tools/floatlits.py [--degrad] [--ulps N] [path-substr..]   # float literals in src/ + include/ whose exact f32 is not in the XBE .rdata/.data but a pool neighbour is (ROUNDED: print 9 digits / the rational; FOLDED: write 1.0f - 1.3f) -> build/reports/floatlits.tsv; --degrad lists positive pi/180 multiplies (the game reads .rdata 0x3A1248 = g_k3A1248) with the game's operand per function and which TUs already use it; `// floatlits-ok` suppresses a line (docs/research/ltcg-matching.md "esc208")
python tools/claimcheck.py claims.txt              # OK/NO per claim line: call A B | const A 0x.. | ins A "mov eax, ..." | float/dword/str VA value
python tools/smoketest.py --profile boot|race|loop [--link build/mvp_NN] [--original]   # agentless xemu regression check: milestones from run.log, faults/traps/new-trap check, golden screenshot WARNs; build/smoke/<ts>_<profile>/report.json; exit 0 PASS / 1 FAIL / 2 infra (docs/research/emulator.md "Smoke test"; --record-golden refreshes goldens; golden PNGs are local only)
python tools/play.py [--original] [--keyboard] [--link build/mvp_NN]   # play the MVP build by hand in xemu (docs/PLAYING.md; port 1250, own disc image and save)
python tools/play.py --original --watch 0x54FFA0+0x8E4:byte:state [--sheet 1] [--base ADDR] [--watch-hz 4]   # live memory watch while playing: table window (tools/memwatch.py view) + change log build/memwatch/<ts>_p1250.log; xemurun --mem-watch* samples in one guest stop (~2.6 ms at 4 Hz); memwatch.py check|sheet N to test specs
python tools/progressbackfill.py [--jobs 12] [--dry]   # ONE-OFF, ALREADY DONE (2026-10-15, maps committed): only re-run if the pre-2026-10-09 maps must be regenerated (e.g. the map's look changes). It rebuilds docs/progress-history/ maps for commits before the live history (current harness on each old commit's sources, read from git blobs: no checkout; per-TU bisection over versions; results cached in build/backfill/results.json; reruns replace only the backfilled entries)
python tools/driftbisect.py [TU-substring]         # first bad commit per DRIFT TU, in junction-free scratch worktrees; --clean removes them
```

Worktrees never get junctions or symlinks to `orig/`, `sdk/` or `build/map/`: `git worktree remove --force` follows a junction and deletes the real files. Tools find those inputs through `tools/repo_paths.py` (`$B3_INPUT_ROOT`, else the main checkout); `$B3_SRC_ROOT` points the current tools at another tree's sources.

A PreToolUse hook (`.claude/hooks/shell_guard.py`, tests beside it) blocks heredocs, `python -`, `sed -i` and redirects, `tee` or `Set-Content` into the repo outside `build/`, for the main session and every subagent. Write files with the Write and Edit tools; program output and logs may go to `build/`.

`harness.py` is the per-function matching loop. A case file lists `// TARGET 0x<va> <map-symbol-substring>` lines and defines an exported `extern "C" HarnessEntry` that calls the targets **the way the original call sites do**; under LTCG, call sites affect the callee's code. It compiles with `/GL`, links a DLL with `/LTCG`, and diffs instructions while masking addresses. The exit code is 0 only if every target matches. `--show` prints an aligned diff: a count per mismatch kind, then the mismatching rows (`!r` regalloc, `!s` stack slot, `!i` operand, `!x` different, `!<`/`!>` missing/extra, `!o` moved) with context; `--full` prints every row. Read `docs/research/ltcg-matching.md` before writing cases.

- `xdvdfs.py` finds the ISO automatically, or reads it from `$B3_ISO`. The XDVDFS partition starts at offset `0x18300000` (Redump layout).
- In Git Bash, set `MSYS_NO_PATHCONV=1` whenever an argument starts with `/`. That includes in-ISO paths and MSVC flags like `/O2`. Without it, MSYS rewrites them as Windows paths.
- Python tools must not share a name with a stdlib module. A `tools/dis.py` broke `capstone`'s import.

## Ghidra

Installed outside the repo:
- Ghidra 12.0.3 at `C:\Tools\ghidra\ghidra_12.0.3_PUBLIC`, with the XboxDev **ghidra-xbe** extension (XBE loader + XbSymbolDatabase) in `Ghidra/Extensions`;
- Temurin JDK 21 at `C:\Program Files\Eclipse Adoptium\jdk-21.0.12.101-hotspot`;
- PyGhidra 3.0.2, installed with pip from Ghidra's bundled wheels.

The project is `build/ghidra/b3.gpr`, which is not tracked. `python tools/ghidra_env.py import` creates and auto-analyses it. Tools open it with `ghidra_env.open_program()`. Override paths with `GHIDRA_INSTALL_DIR` and `JAVA_HOME`.

Only one process can open the project at a time: headless analysis and PyGhidra scripts lock it.

## XBE facts worth knowing

- Base address `0x10000`; entry point `0x1D2807` (retail XOR key `0xA8FC57AB`).
- `.text` runs `0x11000`–`0x2CC200` and holds the game, RenderWare and the C runtime. The XDK libraries sit in their own sections after it: XMV, DSOUND, WMADEC, XONLINE, XNET, D3D, XGRPH, XPP, DOLBY.
- The header carries Microsoft's RSA signature, which can't be regenerated. The rebuild copies the signature and certificate fields from the original.

## External references

- `github.com/sp00nznet/burnout3` is a static recomp of the same XBE.
  - Useful: asset-format notes, runtime-found function entry points, some known addresses.
  - Unreliable: its RenderWare notes.
- `github.com/reburndev/reburn3` (MattKC) is a reimplementation, not a decomp. Treat its names and claims with caution.
