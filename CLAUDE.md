# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A **byte-identical (matching) decompilation** of Burnout 3: Takedown for the original Xbox (USA retail, title ID `0x4541005B`). It is *not* a static recompilation, despite the folder name. Success means our build reproduces `orig/default.xbe` exactly: SHA1 `2b25b18c759f72386917b711291cf2fb79da5d5c`.

**Where it stands (since 2026-12-27): every function matches and the final link has that SHA-1.** Whenever you state this, say in the same place what it does not mean: about 258,000 bytes (6.0%) are still copied from the original file (143,040 of them artwork: the fonts and the title pictures; most of the rest parts of Microsoft's network and voice libraries of another version), and `tools/placerun.py`, not the linker, puts about 198,000 bytes of our data (constants, texts, class tables: `.rdata`) at their addresses. `docs/images/imagestatus.json` and the README have the current numbers. Only the SHA-1 of a full link proves byte identity; a match of single functions is evidence.

The work now is **readability**: names, types, comments, one definition per class, without losing a byte. Then the PC version.

What is built from what:
- **Criterion's game code** `src/` (C++ with `/GL`): all from source.
- **EA's online library** `src/eaonline/` (`0x210710`–`0x2276E9`, plain C without `/GL`, `/O2 /Ob1 /G6`) and **RenderWare 3.6** `src/renderware/` (plain C without `/GL`, `/O2 /G6 /arch:SSE`; loop: `python tools/rwmatch.py [file]`): from source, both in the final link. The Xbox files and RenderWare Audio are written from the disassembly.
- **XDK libraries**: linked from the real XDK 5849 `.lib` files. Parts with no matching `.lib` are copied from the original.
- **The PC version** `port/`: Windows, Vulkan, SDL3, built from the same source (`tools/portbuild.py`, `docs/research/pc-port.md`). Its code stays under `port/`, never as `#ifdef`s in `src/`; every improvement or fix of an original bug gets a row in `port/README.md`.

## Documents

- `docs/CONTRIBUTING.md`: **read first** before changing source: set-up, what the odd-looking parts mean, style, comments, names, what to check before a commit.
- `docs/README.md` indexes all documents and explains the project's words. `docs/DECOMP_WORKFLOW.md`: how to rework a function so that it still matches.
- `PROGRESS.md` is the status and the latest work. **Update it as work lands**, not only at the end of a session, and cut what is no longer news: git keeps it.
- **No report files per round** in the tree (`docs/research/batches/` and the like are gone): what is worth keeping goes into the page it belongs to, the rest into the commit message or `build/`. The old reports, matching notes, experiments and tools are in the git tag `decomp-archive-2`; `docs/README.md`, last section, says how to read them.
- **Write down what you learn**, with evidence (addresses, test cases):
  - matching and compiler behaviour → `docs/research/ltcg-matching.md` (append at its end, then run `python tools/docsplit.py` for the index; a cited `ltcg-matching.md "<section>"` that is not in it is in the archive tag: `git grep -n "<section>" decomp-archive-2 -- docs/research`);
  - XBE, XDK and Xbox facts → `docs/research/xbox-platform.md`;
  - game structure → `docs/research/game-architecture.md`;
  - every identified address → `config/symbols.csv`.

## The constraint that shapes everything

**The game code was compiled with `/GL` and linked with `/LTCG`.** You can see it in the binary, for example `mov eax, 0x4D6170 / call 0x3C8A0`, where `this` is passed in EAX instead of ECX. Expect two consequences:
- Functions use custom register calling conventions: arguments and `this` arrive in EAX, ESI, EDI or EBX.
- Functions are inlined across source files.

So a function's bytes depend on the whole program. A single file is checked in a **harness** that compiles it with `/GL` beside a driver and stand-in callers and callees from `harness/`. A match there can still be lost in the whole-program link.

Changes that look harmless and are not:
- Removing a function's local copy of a parameter (`char *f = (char *)fx;`): the harness doesn't show the difference, the whole link does (`ltcg-matching.md` "i56"). Type it and keep it.
- `// FUNCTION: 0x<va>` lines and the symbol after them, addresses in comments behind globals, the order of the `core/consts/` includes and of constant definitions: tools or the data layout depend on them. Helpers go above a FUNCTION line, never between it and its function.
- Names decide the order of some data: a renamed global needs the final link checked.
- `ONLY-MATCHING`, `CONV_STACK`, `CONV_EXPOSE`, `MATCH_VOLATILE`, `extern inline` / `__forceinline`: they are there for the bytes. `volatile` is allowed only as a documented last resort, `#pragma auto_inline(off)` not at all.

## Checks

| You changed | Run | It must say |
|---|---|---|
| only comments | `python tools/commentcheck.py [REV]` | 0 files with other code or annotations |
| code in a file | `python tools/progress.py --no-map <file>` | every function still matches |
| names, types, shared headers | `python tools/progress.py --no-map --jobs 4`, then `python tools/datacheck.py --report` | 4254 of 4254 *attempted* and matched, EA 433 of 433, no ` ERROR` or `DRIFT` line; the same WRONG and ORDER rows as before |
| several rounds of work, before calling them proven | the full link, below | `PROVEN`: the original's SHA-1 |

A file that fails to compile is only missing from progress.py's totals, so read the "attempted" number. `C1083 Permission denied` and `LNK1257` are passing tool errors: run it again.

```sh
# the full link: compile, link, compare the SHA-1; it looks into functions only when that differs. One at a time (some 2 GB of free memory);
# the sources must not change meanwhile. 8 minutes, or about 35 when a function differs. --inventory also counts what is copied, for the maps
python -X utf8 tools/fullbuild.py NAME
```

If a function or an alignment differs only there: `docs/research/final-link.md` (recipe at the top) and `docs/research/ltcgfull-gap.md`.

## Commands

Windows, Git Bash or PowerShell, Python 3.12 with `capstone` 5. Each tool explains itself at the top of its file.

```sh
# reading the game
python tools/tryfn.py 0x59850                      # build one function's file in the harness, show its diff
python tools/xbedis.py orig/default.xbe 0x3c8a0 40 # disassemble 40 instructions; --callers 0x3c8a0 lists the calls to it
python tools/convprobe.py xbe 0x146E0 --callers 3  # a function's calling convention in the game, with call sites
python tools/xbedata.py 0x3B191C 4 --as float      # data at an address (dword|ptr|float|double|word|byte|str|wstr)
python tools/gametext.py 0x97D                     # a text of the game by number; --find word
python tools/xdvdfs.py list                        # files on the disc image; extract /default.xbe orig/default.xbe

# readability
python tools/qualitymap.py                         # docs/images/quality.svg and the README's table; --show FILE lists the lines, --against REV
python tools/applynames.py --batch N               # rename functions, globals, classes everywhere (config/name_renames.csv); dry run without --apply
python tools/renamemembers.py names.csv            # rename members, checked by the compiler; dry run without --apply
python tools/renamefiles.py                        # rename source files with their drivers and references (config/file_renames.csv)
python tools/constalias.py --apply                 # readable names for constants named by address; run after a merge
python tools/tuscore.py <file.cpp> --save F.json   # scores of a file's functions; --cmp F.json after a change: LOST / GAIN rows

# wrong code that still "matches" (the harness masks addresses)
python tools/datacheck.py --report                 # which global or literal each function reads, against the game
python tools/switchcheck.py ; python tools/argroles.py   # wrong case labels, crossed arguments
python tools/aliasscan.py                          # one address declared under two names

# maps and documents
python tools/progressmap.py                        # docs/images/progress.svg and the README's numbers
python tools/docrefs.py                            # addresses and names that the documents cite
python tools/docsplit.py                           # index of ltcg-matching.md
```

**A function that no longer matches after a change:** go back to the last form that did and change less at a time. For the hard cases there are more tools (`permuter.py`, `lookalike.py`, `regswap.py`, `escprune.py`, `standinaudit.py`, `relink.py`, `ebxhunt.py`, `fullgap.py` ..), made while functions were still missing. Their list with one line each is in this file as it was before 2026-12-28: `git show b983958c1:CLAUDE.md`. Those that `tools/` no longer has come back with `git checkout decomp-archive-2 -- tools/<name>.py`.

`harness.py` is what the checks are built on: a driver in `harness/` lists `// TARGET 0x<va> <map-symbol-substring>` lines and calls the targets *the way the original call sites do*; under LTCG, call sites affect the callee's code. A label is a substring match, so an ambiguous name needs the full decorated name.

- In Git Bash, set `MSYS_NO_PATHCONV=1` whenever an argument starts with `/` (in-ISO paths, MSVC flags like `/O2`); otherwise MSYS rewrites it as a Windows path.
- Python tools must not share a name with a stdlib module. A `tools/dis.py` broke `capstone`'s import.
- New tools read `orig/`, `sdk/` and `build/map/` only through `tools/repo_paths.py`.

**Worktrees never get junctions or symlinks** to `orig/`, `sdk/` or `build/map/`: `git worktree remove --force` follows a junction and deletes the real files. Tools find those inputs through `tools/repo_paths.py` (`$B3_INPUT_ROOT`, else the main checkout); `$B3_SRC_ROOT` points the current tools at another tree's sources.

A PreToolUse hook (`.claude/hooks/shell_guard.py`, tests beside it) blocks heredocs, `python -`, `sed -i` and redirects, `tee` or `Set-Content` into the repo outside `build/`, for the main session and every subagent. Write files with the Write and Edit tools; program output and logs may go to `build/`.

## Layout and untracked inputs

None of these are in git (see `.gitignore`). Never commit them, or any game data, XDK files or original RenderWare files (our decompiled `src/renderware/` is fine).
- `*.iso`: the user's disc image, in the repo root (or `$B3_ISO`).
- `sdk/xdk5849/`: the XDK 5849 unpacked from its installer CAB, not installed.
  - Compiler and linker: `XDK/xbox/bin/vc71/{CL.Exe,Link.Exe}` (13.10.3077 / 7.10.3077).
  - XBE builder: `XDK/xbox/bin/imagebld.exe` (1.00.5849.1).
  - Headers and libraries: `XDK/xbox/include`, `XDK/xbox/lib`. `d3d8ltcg.lib` is LTCG intermediate code too, and part of the final link.
- `sdk/rw36_031126/`: RenderWare exporter and tools only. It has no rwsdk headers and no Xbox libraries, so it isn't useful for matching.
- `orig/default.xbe`: the match target, extracted from the ISO.

## Ghidra

Installed outside the repo:
- Ghidra 12.0.3 at `C:\Tools\ghidra\ghidra_12.0.3_PUBLIC`, with the XboxDev **ghidra-xbe** extension (XBE loader + XbSymbolDatabase) in `Ghidra/Extensions`;
- Temurin JDK 21 at `C:\Program Files\Eclipse Adoptium\jdk-21.0.12.101-hotspot`;
- PyGhidra 3.0.2, installed with pip from Ghidra's bundled wheels.

The project is `build/ghidra/b3.gpr`, which is not tracked. `python tools/ghidra_env.py import` creates and auto-analyses it; `python tools/ghidra_decompile.py` writes pseudo-C for every game function to `build/decomp/`. Tools open it with `ghidra_env.open_program()`. Override paths with `GHIDRA_INSTALL_DIR` and `JAVA_HOME`.

Only one process can open the project at a time: headless analysis and PyGhidra scripts lock it.

## XBE facts worth knowing

- Base address `0x10000`; entry point `0x1D2807` (retail XOR key `0xA8FC57AB`).
- `.text` runs `0x11000`–`0x2CC200` and holds the game, RenderWare and the C runtime. The XDK libraries sit in their own sections after it: XMV, DSOUND, WMADEC, XONLINE, XNET, D3D, XGRPH, XPP, DOLBY.
- The header carries Microsoft's RSA signature, which can't be regenerated. The rebuild copies the signature and certificate fields from the original.
- In a disc image the XDVDFS partition starts at offset `0x18300000` (Redump layout).

## External references

- `github.com/sp00nznet/burnout3` is a static recomp of the same XBE.
  - Useful: asset-format notes, runtime-found function entry points, some known addresses.
  - Unreliable: its RenderWare notes.
- `github.com/reburndev/reburn3` (MattKC) is a reimplementation, not a decomp. Treat its names and claims with caution.
