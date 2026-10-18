# Route B: original Xbox support in decompdecomp (plan, 2026-10-18)

Goal: make [decompdecomp](https://github.com/n-delic/decompdecomp) able to start an original Xbox game from scratch
(an XBE or a disc image) and drive agents on it, judged byte for byte. First for games built without LTCG (the
common case, and a direct extension of its Windows PC support), then with an LTCG mode that makes it useful for
Burnout 3. "Route A" (plugging this repo into its fork mode as a project) and the comparison of the two are in
[decomp-wtf.md](decomp-wtf.md).

## Where the work happens (decided 2026-10-18)

Nothing is upstreamed for now: not to decompdecomp, wibo or objdiff. Work happens in our own fork,
**github.com/pier-ate/decompdecomp** (local clone `C:/Users/user/Projects/decompdecomp`, branch `xbox`,
remote `upstream` = n-delic/decompdecomp; it forked at `c1c45c4`). Commits stay local until pushing is agreed.
- The wibo fixes become a patch series on wibo 1.2.0, carried in the fork under `packaging/wibo/` and built from
  source. How the binary is shipped is still open.
- The upstream-oriented steps below (opening an issue, contribution rules, pull requests) apply only if that
  changes. The fork still follows decompdecomp's conventions, so it stays easy to merge from upstream.
- Development runs in WSL Ubuntu: uv, the venv on the Linux side, and a throwaway `DECOMP_HOME`. The user's own
  `decomp-wtf` distribution and `~/Decomp` are never touched.

## Status

| Step | State | Where |
|---|---|---|
| Spikes (wibo, VC 7.1, objdiff) | done 2026-10-18 | [spikes/route-b-*.md](spikes/) |
| Phase 1a: XBE reader, kernel imports, disc images, fixture, platform registered (import refused "not finished yet") | done 2026-10-18, fork `0f06053` | [spikes/route-b-phase1a.md](spikes/route-b-phase1a.md) |
| Patched wibo: stock XDK CL/Link/Lib on Linux, byte-identical on 9 TUs | done 2026-10-18, fork `28e3451`, `d31b9ea` | [spikes/route-b-wibo-patched.md](spikes/route-b-wibo-patched.md) |
| Phase 1b: 0xCC padding, XDK in Setup, Ghidra XBE loading, library set-aside, project creation, read_data, GUI, guide | done 2026-10-18, fork `d367d5e`..`d71e38a`, pushed. On Burnout 3: 6,803 functions, 4,045 of the vetted 4,269 in the game range, 9 XDK sections plus 882 .text functions set aside, build + objdiff OK, trivial leaves MATCH | [spikes/route-b-phase1b.md](spikes/route-b-phase1b.md) |
| Phase 1 polish: function finding (4,246/4,246 vetted starts, 13 extras), a real-XDK validation program (16/16 of its functions MATCH, set-aside recall 99.2%), library matching, twins on COFF, the XDK form, Windows paths | done 2026-10-18, fork `a8b6de7`..`c96446d`; merged with Phase 2a as `34ebb5c` (193 passed); function finding re-checked after the merge (unchanged) | [spikes/route-b-phase1-polish.md](spikes/route-b-phase1-polish.md) |
| Bug: matched free functions dropped back to "open" after a later attempt in the same unit (blocked twins and permuter results on PC and Xbox) | fixed 2026-10-18, fork `24301e9`. The template's delink.py wrote an undefined copy of a same-unit callee's name, and the unit-wide score dict let that copy replace the 100%. Now 16/16 stay matched on the XDK test program, a twin matched for free, and the permuter matched a near miss | local report build/reports/ddc_fix_demotion.md |
| Small test titles for the dev loop, local only (they contain XDK code): `build/xdk_test_titles/` (README there). `demo_ltcg` (64 KB, 273 functions, 33 own, verified register conventions: Accum::Add 0x115A0 this=ESI p=EDX k=EAX), `fog_plain`/`fog_ltcg` (XDK Graphics/Fog sample plus the Common framework, ~190 KB, ~44 own functions; fog_ltcg's CXBApplication ctor takes this in EDX), `lights_plain`/`lights_ltcg` (6 own functions). Burnout 3 stays as the final acceptance test | built 2026-10-18 | |
| Phase 2b: convention evidence in briefs, `standins_for`, LTCG detection + GUI/CLI switch, data-operand check, report integration, `analyse(sweep=False)` speed fix | done 2026-10-18, fork `59c3ef6`, `000cfd9`, `7a723ac`, pushed (205 passed). Detection right on all 7 programs; the planted swap is caught; 149/149 real matches kept | [spikes/route-b-phase2b.md](spikes/route-b-phase2b.md) |
| Final Burnout 3 acceptance proof on `7a723ac` (15 TUs, 207 functions, vs our harness; includes the demotion fix, the data check and the speed fix) | passed 2026-10-18: **207/207 agree**, 149 match on both sides, 0 mapping conflicts; about 1 minute end to end (the copy step took > 25 min before `sweep=False`) | `build/ddc_ltcg/judge_f1.json`, `ddc_proof_steps.sh f1` |
| Phase 3: the XBE export | done 2026-10-18, fork `c747e3b`, pushed (213 passed). `ninja export` rebuilds **Burnout 3 byte-identical (SHA-1 2b25b18c…)** all-delinked and with 149 matched LTCG functions from harness links; demo and demo_ltcg too. Matched LTCG units contribute their harness-link code; a whole-game `/LTCG` relink still needs all the source | [spikes/route-b-phase3.md](spikes/route-b-phase3.md) |
| Next: the fork fixes from the port study (judge classes A1/A2/B/E/F, source by annotation, header dependencies, path-identical units); wibo-xbox `FormatMessageA`; this repo's harness table and callee checks (PROGRESS 6a) | open | |
| Port study: the whole of this repo's src/ (522 TUs, 4,250 functions) as a decompdecomp LTCG project | done 2026-10-18: ports mechanically in about 6 minutes; **4,124/4,250 agree** with the harness. 117 of the disagreements are decompdecomp judge artifacts; 7 are false MATCHes in this repo (PROGRESS item 6a). The recommendation is to keep this repo as the source of truth, use the trial as a second judge, land about 6 fork fixes, then pilot one subsystem | [spikes/route-b-port-study.md](spikes/route-b-port-study.md) |
| Phase 1 follow-ups: about 16,000 unverified extra functions in non-game .text from the new seeds; library symbol names for set-aside code; browser test of the GUI; permuter and rooms on Xbox | open | |
| How the patched wibo ships | decided and done 2026-10-18: the patches are commits on github.com/pier-ate/wibo branch `xbox`. That fork's own CI (made to publish rather than draft) released `1.2.0-xbox.2`, static, after wibo's tests, with a macOS build fix. decompdecomp's `[wibo-xbox]` toolchain entry pins its `wibo-x86_64`/`wibo-macos` by sha256 (fork `14b324d`), and `packaging/wibo/build.sh` + `wibo.ref` build the same commit locally | fork README `packaging/wibo/README.md` |
| Phase 2a: LTCG mode (harness-mode units, dll2coff, mapping check) | done 2026-10-18, fork branch `xbox-ltcg` `376c1a7`, pushed, to merge into `xbox`. Reproduces this repo's harness verdicts on 207/207 functions in 15 TUs (149 MATCH) | [spikes/route-b-phase2a.md](spikes/route-b-phase2a.md) |
| Phase 3 (export) | later | |

## Spike results (2026-10-18)

The three spikes from "Order of work" step 2 have run. Full reports are in [spikes/](spikes/).

| Spike | Verdict | What it changes in the plan |
|---|---|---|
| [wibo with XDK CL/LINK](spikes/route-b-wibo.md) | **Works with caveats.** Compiles run unmodified. Link.Exe needs `kernel32!lstrcmpiA` and a delay-loaded `OLEAUT32.dll`, both missing from wibo 1.2.0. With a patched Link.Exe copy plus two shim DLLs, a real `/GL` + `/LTCG` harness TU linked to a DLL with byte-identical `.text`/`.data`/`.reloc`; only timestamps differ. Not slower than native. | Item 5: Linux is viable. Upstream the missing APIs to wibo (a list is in the report) rather than shipping a patched Microsoft binary. Paths: sources as `Z:/...` or relative, INCLUDE/LIB Windows-style. Still untested: `/Zi` PDBs and the full XBE link. |
| [community VC 7.1 vs XDK](spikes/route-b-vc71.md) | **Identical.** CL, c1, c1xx, c2, link, lib, mspdb71 and msobj71 have the same SHA-256 in decompdecomp's `[msvc]` 7.1 archive and XDK 5849's vc71. Objects and harness DLLs are byte-identical, with the same MATCH counts on 9 TUs. | Item 4: no compiler download or bring-your-own compiler. The existing `[msvc]` pack builds Xbox code; the user's XDK supplies only `include/` and `lib/`. |
| [objdiff vs harness](spikes/route-b-objdiff.md) | **Agree on real code, weaker as a gate.** 195 functions in 12 TUs: 140 both match, 55 both differ, 0 disagreements. Planted defects show the gaps: with decompdecomp's `functionRelocDiffs: none`, objdiff passes swapped globals/callees, a split mapping, a +4 operand and swapped floats. objdiff's default `name_address` catches most, but only with independent relocation naming, and then raises 19 naming false alarms in 140. | Phase 2 judge parity: objdiff 100% works as the progress metric. Landing needs a stricter check (the harness `mapping_conflicts` + datacheck, or `name_address` with an independent naming pass). decompdecomp's `literals.py` is ELF-only. The prototype dll2coff + target delinker in `build/spike_objdiff/` is the starting point for Phase 2. |

## The project and its state

- decomp.wtf (Sam Wolfs, i12bp8/decomp.wtf, MIT) is archived at 0.10.6. It continues as **decompdecomp**
  (n-delic/decompdecomp, MIT). The internal names stay as decomp.wtf left them: the `decompnet` package, the `decomp`
  command, `.decomp.wtf.json` manifests, `~/Decomp`.
- On 2026-10-18 its README carried a **"major app rewrite in progress"** banner (latest 1.0.2-alpha). The engine
  had just been split into a package (`app/engine/`, one module per topic) and the routes into `app/routes/`. Plan
  against the seams below, but expect file names to move. Check the rewrite's state before writing code.
- Contribution rules (CONTRIBUTING.md, AGENTS.md): open an issue first for a roadmap-sized change. One change per
  pull request, with a test for every behaviour change. Tests that need a real game or a proprietary compiler must
  skip without it. `uv run ruff check src tests projects` must pass. Proprietary compilers are installed only after
  the user accepts in Setup, never from PATH. **No game data in the repository**: no XBE, no extracted code, no
  matched C from a commercial game. Never weaken the judge (byte-identical after linking, or objdiff 100%).
- Xbox appears in its README and GUIDE.md only as "Planned / community decomps only". Its ROADMAP feature table has a
  **Windows PC** column, which is the base for this.

## What decompdecomp already has that Xbox reuses: the Windows PC path

Read on 2026-10-18 (decompdecomp `c1c45c4`):

- **`forks/scratch_pe.py`**: starts a PC project from a 32-bit PE.
  - It reads the sections and the import directory.
  - It guesses Visual C++ 6.0 / 7.0 / 7.1 from the Rich header's build numbers (`RICH_BUILDS`, including 3077 →
    7.1).
  - Ghidra headless finds the functions (`forks/ghidra.py`).
  - `analyse()` sets each function's extent: its code plus the jump tables and byte index tables MSVC puts after
    it, with trailing 0x90/0xCC padding. Code nobody calls directly that Ghidra missed becomes a function of its own.
  - It turns every call/jump rel32 into a REL32 relocation, and every image address in a displacement or immediate
    into a DIR32 relocation. Functions get decorated C names (`_func_00401000`, `_func_…@8` stdcall,
    `@func_…@8` fastcall/thiscall), data `_D_<addr>`, imports `__imp__Name`.
  - It groups functions into source units of about 4 KiB (`src/auto/text_<addr>.cpp`), writes
    `config/<version>/functions.json`, and copies the template.
- **`forks/pc_template/tools/`**: what the generated project builds with.
  - `configure.py` writes `build.ninja` and `objdiff.json`; MSVC runs through wibo on Linux and natively on
    Windows.
  - `delink.py` cuts each unit's functions out of the user's .exe into a COFF object at build time: one `.text`
    section per function as `/Gy` makes them, relocations as above, `$L` labels for jump-table entries.
  - `names.py` renames what `src/` compiles to (C++-mangled `?func_0041B470@Town@@…`) to the original's symbol
    names, so objdiff pairs them.
- **Judge**: objdiff on COFF, as for any fork-mode project. **Toolchain**: `[msvc]` in `toolchains.toml`, a
  proprietary pack of Visual C++ 6.0, 7.0 and 7.1 (community archives, as decomp.me uses them), behind the Setup
  licence prompt.
- **Already working for PC** (ROADMAP table): twins (free matches from identical code), the permuter, Ghidra drafts,
  rooms. **Missing for PC**: autopilot (Ghidra's C doesn't compile as is), the rebuildable export ("needs a linker
  story"), class recovery (`get_class` reads MIPS only; the roadmap plans MSVC `this`-in-ECX readers).
- Places that name a platform (to extend for `"xbox"`):
  - `app/engine/importing.py` (`is_pe(head)` detection);
  - `app/forkengine.py`: the scratch maker choice (`scratch_dsd … scratch_pe … scratch_dtk`), and `read_data` for
    `platform == "win32"`;
  - `forks/project.py`: the `tool_args()` map by manifest platform;
  - `app/engine/common.py`: the platform status (`"win32": "beta"`);
  - `app/tools.py`: `PLATFORM_GUIDES` (`"xbox": ["x86", "cpp"]` already exists);
  - `app/agents.py`: the guides for a platform;
  - `forks/catalog.py`: platform names;
  - ROADMAP.md (the table), GUIDE.md and README (the platform tables).

So for a game built **without** LTCG, Xbox is "the PC path with an XBE front end and the XDK as its compiler".

## Phase 1: non-LTCG Xbox games through the PC path

| # | Work | Where in decompdecomp | What we already have (this repo) |
|---|---|---|---|
| 1 | **Input.** Detect an XBE (magic `XBEH`). Read it into the same `PE` dataclass `scratch_pe` uses: base 0x10000, XBE section headers, raw offsets, and the entry point and kernel thunk address de-XORed with the retail/debug keys. Accept a disc image: XDVDFS, with the Redump layout's partition at 0x18300000 (also XISO). | new `forks/scratch_xbe.py` (or an XBE branch of `read_pe`); `importing.py`; a disc reader next to the other disc formats | `tools/xbe.py`, `tools/xbeinfo.py`, `tools/xdvdfs.py`; xbox-platform.md "Disc image", "XBE header" |
| 2 | **Kernel imports.** The XBE has no PE import directory. Kernel calls go through the thunk table (ordinals into xboxkrnl.exe). Map each slot to `__imp__<Name>` from the xboxkrnl ordinal list, so `call [thunk]` becomes a DIR32 to a named import, as PE imports are. | `scratch_xbe.py`, the analogue of `_imports()` | `tools/blobrelink.py` regenerates the kernel import table; xbox-platform.md |
| 3 | **Compiler identification.** There is no Rich header. The XBE's library version table names the XDK build of every linked library (XAPILIB, D3D8, …). Map the XDK build to its CL version. Known: XDK 5849 ships CL 13.10.3077 (VC 7.1) and LINK 7.10.3077. Build the rest of the table from XDK installers. Default flags from the game's habits; Burnout 3 is `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. | `scratch_xbe.game_info`; `configure.py` `MSVC_VERSION`/`CL_FLAGS` | `tools/xbeinfo.py` (library versions); toolchain-layout notes; flags research in ltcg-matching.md |
| 4 | **The XDK as toolchain, bring your own.** The XDK is proprietary and not in the community archives the `[msvc]` pack uses. Setup asks for the user's unpacked XDK folder: `XDK/xbox/bin/vc71/{CL.Exe,Link.Exe}`, `XDK/xbox/include` (xtl.h, Xbox d3d8.h), `XDK/xbox/lib`. To verify: whether the `[msvc]` pack's VC 7.1 (also build 3077) compiles Xbox code identically given the XDK headers, which would make the XDK needed only for headers and libraries. | `toolchains.toml` (a "local, user-supplied" kind, nothing downloaded); Setup; `tool_args()` | `tools/xdk.py` (runs XDK tools with INCLUDE/LIB/PATH set); `sdk/xdk5849/` layout in CLAUDE.md |
| 5 | **wibo with XDK tools on Linux.** decompdecomp runs in Linux (WSL on Windows). Check that wibo runs XDK 5849's `CL.Exe` and `Link.Exe`, including `/LTCG` (code generation inside the linker). If it doesn't, run natively on Windows: `configure.py` already uses `cmd /c` there, and fork mode has Windows paths. | the template's `WRAP`; possibly wibo issues | we run them natively today |
| 6 | **Finding functions.** Stock Ghidra has no XBE loader: pin the XboxDev **ghidra-xbe** extension (XBE loader plus XbSymbolDatabase), or hand Ghidra the sections as a raw binary at their addresses. Ghidra misses functions reached only through vtables and makes false starts. `analyse()` already adds unreached code as functions; a false-start check like ours avoids extents cut short. | `forks/ghidra.py` (the import options), `toolchains.toml` | ghidra-xbe in use (`tools/ghidra_env.py`); `config/function_starts_vtable_agent.csv`, `tools/falsestarts.py`, `tools/ghidra_fixstarts.py`; harness.py's function-extent rules |
| 7 | **Library code set aside.** Much of an XBE is XDK library code. The named sections (XMV, DSOUND, WMADEC, XONLINE, XNET, D3D, XGRPH, XPP, DOLBY) are libraries outright. The CRT and XAPI in `.text` are matched against the XDK `.lib` files (wildcard patterns over relocated fields). Mark them done or excluded, like the ROADMAP's "kernel and BIOS stubs set aside" for PlayStation. LTCG libraries (`d3d8ltcg.lib`) hold IL and can't be pattern-matched. | `analyse()` / the unit list; ROADMAP column | `tools/libmatch.py`, `tools/cilmatch.py`; xbox-platform.md "Library sections" and "Which XDK library code can be relinked" |
| 8 | **Delink and judge.** `pc_template/tools/delink.py` reads functions by file offset and writes COFF: it works unchanged once `functions.json` holds XBE offsets. `names.py` and objdiff work as for PC. | template; `functions.json` | `tools/delink.py`, `tools/relocs.py`, `tools/coff.py` (we delink the whole XBE byte-identically) |
| 9 | **read_data** for agents: `scratch_pe.read_data` over the XBE reader. | `forkengine.py` platform branch | `tools/xbedata.py` |
| 10 | **Agent know-how.** A `guide/xbox.md`: the XDK, kernel calls, `__declspec(align)` and `/arch:SSE` idioms of VC 7.1, D3D push-buffer inlines, what library code looks like. Extend `x86.md` for VC 7.1 with `/O2 /G6 /arch:SSE`. Add `"xbox": ["x86", "xbox", "cpp"]` to PLATFORM_GUIDES. | `app/guide/` | RULES.md (the non-LTCG parts: structs, floats, switch, alignment frames, data identity), ltcg-matching.md |
| 11 | **Tests without game data.** A homemade XBE fixture built by a script from hand-written bytes: header, one code section, a kernel thunk. No XDK code, because anything linked with XDK libraries is proprietary. Detection, reader, kernel imports, delink and units get tested on it. Toolchain tests skip without a user XDK. | `projects/demo-xbe/` + `tests/test_xbe.py` | our XBE writer logic in `tools/xbe.py` / `tools/xbe_finalize.py` |

Effort guess: one to two weeks, most of it items 1-2, 4-7 and 11. Item 8 is nearly free.

## Phase 2: an LTCG mode (what Burnout 3 needs)

With `/GL` + `/LTCG`, a function's bytes depend on the whole program: custom register conventions (`this` and
arguments in EAX/ESI/EDI/EBX) and inlining across files (CLAUDE.md, ltcg-conventions.md R1-R7). Two consequences
for decompdecomp's design:

- **A `/GL` object holds compiler IL, not machine code**, so objdiff can't read `src/`'s objects. The base objects
  must come out of an `/LTCG` link and be cut back into per-function COFF ("dll2coff"). The link output's map file
  names each function. The `.reloc` table plus a disassembly pass gives the DIR32 and REL32 sites, which become
  relocations against the original's symbol names, as `names.py` does.
- **The link needs context:** callers that call the target the way the original call sites do, and callees that
  behave like the real ones. Two ways to provide it:
  1. **Harness mode** (what we do): per unit, link the unit plus a driver and stand-ins (`harness/<tu>.drv.cpp`,
     `harness/<tu>.*.cpp`) into a DLL, then dll2coff. One attempt costs about 0.3 s alone (permuter.md "Speed").
     Driver and stand-ins are C++ sources, so `EDITABLE` already lets agents write them. Agents need the
     convention tools to do it well (below).
  2. **Whole-program mode**: link all of `src/` with `/LTCG /FORCE:UNRESOLVED` and cut every function (our
     `tools/ltcgfull.py`). No hand-written context, but each attempt is a full-program link, and functions
     whose neighbours are undecompiled come out with the wrong conventions (ltcgfull-gap.md: 85% of the gap is
     missing neighbours).
- **Detecting LTCG** at import, so the importer offers this mode. Signs: call sites that load EAX/ESI/EDI/EBX
  immediately before a call into code that reads them without saving them, and callees with no standard prologue
  for their argument count. `tools/convprobe.py` does this per function. A rate over the whole game separates LTCG
  from non-LTCG builds.
- **Agent tools beyond fork mode's set.** Our matches on hard functions depend on per-function convention evidence
  (`convprobe`), call-site set-ups and stand-in audits (`standinaudit`). decompdecomp's agents get only its MCP
  tools. Add read-only tools ("project tools": a project declares commands that are exposed over MCP), or build
  the evidence into the claim brief, as our `ctxpack.py` does.
- **Judge parity.** objdiff's masking (`functionRelocDiffs: none`) doesn't check that addresses map one to one
  (swapped globals or callees pass) and doesn't check data operands. Our harness does both (harness.py
  `mapping_conflicts`, `datacheck.py`). Measure first: run objdiff over our 2,621 harness MATCHes and compare
  verdicts. If they disagree, the LTCG mode needs our stricter check, offered as an option. That is a stricter
  judge, not a weaker one, so it fits their rule.

Effort guess: two to four weeks, mostly dll2coff, the harness/driver conventions and the agent tools. It is the
part that has to be designed with the maintainer.

## Phase 3: rebuild the XBE (the export)

decompdecomp has no linker story for PC yet (ROADMAP: "the project is delinked COFF objects"). We have one for
Xbox:
- `tools/blobrelink.py` (byte-identical relink from blobs, kernel import table regenerated);
- `tools/delink.py` (every relocation recomputed by the linker, still byte-identical);
- `tools/xbe_finalize.py` (imagebld, with the certificate and RSA signature fields copied from the original, since
  the signature can't be regenerated);
- final-link.md (data order, `/ORDER`).

A generic version is a contribution that would also give PC its export: link matched C objects plus delinked
objects for the rest, then compare with the original's SHA-1.

## What we would contribute, and what stays here

- **Generic and ours to give** (tools written in this repository): the XBE reader/writer, XDVDFS, kernel thunk
  handling, library matching, delink/relink, dll2coff, convention probing, the LTCG harness design and the R1-R7
  findings (as an agent guide). Written fresh against decompdecomp's conventions (plain-English docstrings, tests,
  ruff), not copied with Burnout 3 specifics.
- **Never**: anything from the game (addresses with names, matched source, the XBE, screenshots), and nothing from
  the XDK (headers, libraries, binaries). Tests use homemade fixtures only.

## Order of work

1. Open an issue on n-delic/decompdecomp: Xbox from scratch, phase 1 scope, the LTCG question. Ask about the
   rewrite and where a new from-scratch platform should live in it (AGENTS.md says fork mode, `forks/scratch_*.py`).
2. Spikes, done 2026-10-18 (results at the top):
   - wibo with XDK CL/LINK: works with two missing APIs;
   - VC 7.1 vs the XDK: identical;
   - objdiff vs harness: agree on real code, objdiff is weaker as a gate.

   Follow-ups:
   - the missing APIs upstreamed to wibo;
   - a wibo run across many TUs and the full XBE link;
   - the in-object callee swap that passes objdiff's `name_address`, which is a candidate objdiff issue.
3. Phase 1 as a series of small pull requests: XBE reader and detection with the fixture, kernel imports, XDK
   toolchain in Setup, Ghidra XBE loading, library set-aside, the guide, the ROADMAP column.
4. Validate Phase 1 on a non-LTCG Xbox game the user owns (which one is the user's call). Burnout 3's own CRT and
   library code are a smoke test only, because its game code is LTCG.
5. Phase 2 (LTCG mode) designed with the maintainer. Phase 3 (export) whenever it fits, since it helps PC too.
