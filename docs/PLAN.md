# Burnout 3: Takedown (Xbox) decompilation plan

**Goal:** a byte-identical decompilation. Our build must produce a `default.xbe` with
SHA1 `2b25b18c759f72386917b711291cf2fb79da5d5c`, the USA retail release (title ID `0x4541005B`).

**Beyond matching:** the eventual goal is to use the matched source to build a modified
**Windows executable with D3D12** (and maybe Vulkan for other platforms). Decompiled code should
therefore be readable, properly typed and portable within what matching allows. Xbox-specific
code (D3D8 on the console's NV2A GPU, DirectSound, XAPI, Xbox Live) should stay identifiable,
because the port replaces it. See "Phase 6" below.

**Approach:** match functions one at a time in a harness that reproduces LTCG conditions
(option A). If Phase 1 rules that out, fall back to option B: fuzzy match scores along the way,
with the byte-identical link attempted at the end. **Phase 1 chose option A.**

**The remaining goal (the owner, 2026-12-30): a full match, and 100% means 100%.** The original compiler and linker alone build a `default.xbe` with that SHA-1:
nothing is moved after the link (`tools/placerun.py` is gone) and nothing is copied from the original but what cannot be source, above all Microsoft's signature.
Until then the project is not called fully matching. It is the overarching goal, not the next task, and it is not reached by another script. What is left:
- constants, texts and class tables at the original's addresses by themselves (`.rdata`), then the memory that starts empty (`.bss`): [research/final-link.md](research/final-link.md) "q26x", "pa3", "pb2", "pb3";
- the copied bytes: artwork, and parts of Microsoft's network and voice libraries in versions we do not have;
- `tools/finallink.py` cut down to the link itself, so that a person can read it.

**Status (2026-12-30):** Phases 0-4 are done. Phase 5, the final link, is **not**: the SHA-1 is right only after our scripts have moved and copied bytes. Phase 6, the PC port, is playable. Live figures are in the top-level `README.md`, the log is `PROGRESS.md`.
- **Phase 4:** all 4,254 game functions match, and so do RenderWare (1,376) and EA's online library (433), which were added to the scope later.
- **Phase 5:** open, see the goal above. How much is still copied or moved is in `README.md`.
- **Phase 6:** the port uses Vulkan, not D3D12 ([research/pc-port.md](research/pc-port.md)). It is behind the decompilation at the moment.
- What goes on now is readability: names, types, comments ([CONTRIBUTING.md](CONTRIBUTING.md)).
- The rest of this page is the plan as it was written at the start. Each phase ends with a short "Outcome" note on how the work actually went.

**Rules:**
- Scope was Criterion's game code only; EA's online library (2026-11-28) and RenderWare 3.6 (2026-12-27) were added.
- XDK libraries come from the real XDK 5849 `.lib` files.
- Ghidra is the disassembler.
- The repo is private.
- No game files, SDK files or RenderWare SDK files are ever committed.

## Key facts

- Compiler: VC 7.1 (`CL` 13.10.3077), `Link` 7.10.3077, `imagebld` 1.00.5849.1.
- All 11 XDK libraries in the XBE are version 5849.
- **The game code was built with `/GL` + `/LTCG`.** Functions use custom register calling
  conventions and are inlined across source files. Confirmed in the binary (the call at
  `0x15C47` passes `this` in EAX) and by test builds with the XDK compiler.
  - So a function's bytes depend on the whole program, and decompiled C can't be mixed with
    leftover assembly inside the LTCG part.
  - `d3d8ltcg.lib` is also LTCG intermediate code and has to be part of the final link.
- RenderWare is an internal Criterion build (`RW36Active`). There is no matching SDK for it.

## Phase 1: Prove the pipeline (go/no-go)

1. **Recreate the XBE wrapper.** Build a minimal app with `imagebld` and compare it field by
   field with the original: stack size, init flags, the `$$XTIMAGE` / `$$XSIMAGE` / `.XTLID`
   sections, and how the header is laid out.
   - The header carries Microsoft's RSA signature, which can't be regenerated. Copy the
     signature and certificate fields from the original. Every other byte must match.
2. **Find the compiler flags.** C vs C++, `/EH`, `/O2` vs `/Ox`, `/Oy`, `/G6` vs `/G7`, SSE.
   Work them out from code patterns, then confirm by compiling test cases.
3. **Check the XDK library code.** Confirm it comes out identical just by linking the real
   XDK 5849 `.lib` files.
4. **Test the LTCG harness** on 5–10 real game functions: leaf functions, ones with custom
   conventions, and ones with cross-file inlining.
5. **Work out how LTCG orders functions.** Find out whether functions from one source file
   stay together in the output.

**Exit gate:** a written verdict on A vs B, the confirmed flags, and the signature-copying method.

**Outcome (done):**
- Option A works: `tools/harness.py` compiles the target with `/GL`, alongside stand-in callers and callees that are called the way the original's call sites call them, and links a DLL with `/LTCG`.
- Flags are `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL` (docs/research/flags-investigation.md).
- The XBE container and signature copying are in docs/research/phase1-xbe-container.md.
- Caveat learned since: a harness MATCH is evidence only. Only the final-link SHA-1 proves byte identity.

## Phase 2: Map the binary

- Set up a Ghidra project with the ghidra-xbe loader and XbSymbolDatabase.
- Generate Ghidra Function ID databases from the XDK 5849 libraries so the C runtime, D3D,
  DSOUND, XONLINE and so on are named automatically.
- Mark the RenderWare range from its 67 version strings, its asserts and known entry points,
  such as the engine-open path at `0x3D690`. Use RenderWare 3.7 PC headers, adjusted for
  version 3.6, for struct definitions.
- What remains is game code:
  - list its functions;
  - recover source-file boundaries from layout, data grouping and string tables;
  - attribute `.data`, `.rdata` and `.bss` to files.
- Bring in the leads: sp00nznet's runtime-found entry points and asset-format notes, the tuning
  strings, and the vtables.

**Exit gate:** every byte of `.text` is labelled XDK, RenderWare, C runtime or game, game
functions are listed with sizes, and there is a first file split.

**Outcome (exit gate met; refinement continues):**
- The XDK libraries were located with `tools/libmatch.py`; the Ghidra Function ID databases were never built, and that item is still open.
- The file split is `config/tu_split.csv` (docs/research/file-split.md).
- Names come from config/symbols.csv (about 5,700 rows), which draws on vtables, tuning strings and the June 2004 PS2 prototype link maps (docs/research/ps2-map.md).
- Ghidra's function starts needed a cleanup pass: 89 of them are not functions (config/not_functions.txt). Most are starts placed after an instruction whose last byte is 0xCC, which Ghidra took for int3 padding.

## Phase 3: Rebuild the original from extracted pieces

1. **Build system:** Python plus ninja, calling the XDK's `CL`, `Link` and `imagebld` directly.
2. **Extraction tool:** turns ranges of the XBE back into COFF object files with relocations.
   RenderWare is extracted permanently.
3. **Baseline build:** extracted code plus the real XDK libraries, linked and run through
   `imagebld` with the copied signature, giving an identical XBE.
4. **Match tooling:** the per-function harness, an objdiff/reccmp-style diff view, and a
   progress report (functions and bytes matched).
5. **Build targets:**
   - `baseline` always produces the identical XBE.
   - `ltcg-full` compiles all game source written so far with `/GL` together with
     `d3d8ltcg.lib`, to measure how close the real link gets.

**Exit gate:** `baseline` builds identical to the original, and the tooling reports what is matched.

**Outcome (done, with a simpler build system than planned):**
- The build is plain Python tools, not ninja.
  - `tools/blobrelink.py` and `tools/xbe_finalize.py` relink from extracted blobs.
  - `tools/relocs.py` and `tools/delink.py` produce a delinked relink with every relocation recomputed by the linker.
  - Both give the identical XBE (docs/research/phase3-relink.md).
- Matching tooling:
  - `tools/progress.py` runs incremental per-TU harness builds and writes the progress map (`tools/progressmap.py`, docs/progress-history/).
  - `tools/ltcgfull.py` is the `ltcg-full` target (docs/research/ltcgfull-gap.md).
  - `tools/equiv.py` gives equivalence levels; `tools/permuter.py` is a source permuter.

## Phase 4: Decompile everything

- **Order:**
  1. leaf utilities (maths, containers, strings, memory);
  2. game code that calls RenderWare;
  3. subsystems by dependency: file and stream loading, asset loaders, vehicles and physics,
     AI and traffic, crashes and takedowns, frontend, audio and online.
- **Per function:** Ghidra output, cleaned up into plausible source, harness, match, commit.
- **Shared work:** types and headers, the file split, assigning data and strings to files,
  naming from tuning strings and asset formats.
- **Parallel work:** sub-agents per subsystem once the workflow is stable.
- **Regular check:** run `ltcg-full` regularly to catch cross-file differences early.

**How it is actually run (2026-10):**
- **Per-function workflow:** `docs/DECOMP_WORKFLOW.md`; the matching rules learned are in `docs/RULES.md` and docs/research/ltcg-matching.md.
- **Batches:** `tools/mkbatch.py` cuts a batch (TU-aware, never two agents in one TU) with a context pack. A `decomp-worker` agent (Sonnet) writes source, harness drivers and stand-ins under a fixed retry budget, and marks failures NONMATCHING with notes. Batches are landed with `tools/landbatch.py`: integrate, then gate, then stage, then commit. The gate refuses any lost match.
- **Escalations:** a `decomp-escalation` agent (Opus, one at a time) root-causes a cluster of NONMATCHING functions that share one compiler behaviour, using small lab experiments in research/. It writes the rule down, and a Sonnet batch then applies it to the rest of the cluster. This gives by far the most matches per token: a first pass at large functions rarely matches.
- **Background:** the permuter (`tools/permuter.py`) runs unattended on near-misses; exact matches are applied with `--apply-matches`.
- **Order:** this followed size and availability rather than dependency: small functions first, then mid-size, then the MVP's needs. Coverage now matters less than matching.

## Side track: the MVP playable build (2026-10-06 → maintenance 2026-10-11)

This wasn't in the original plan. `tools/mvplink.py` links everything in `src/` with the extracted RenderWare, EA and data blobs, aliases into the original data, and trap stubs for functions not written yet, into an XBE that boots in xemu (docs/research/mvp-link.md).
- **Test loop:** `tools/xemurun`, `tools/smoketest.py` (boot, race and loop profiles), seeded RNG, and user macros (docs/research/emulator.md, docs/PLAYING.md).
- **Rounds:** about 94 MVP rounds wrote the functions on the race path and fixed the bugs the user reported.
- **Result:** the build now plays a whole Single Event race and the post-race loop.
- **Where things stand:**
  - Code written only for the MVP sits under `#ifdef B3_MVP` when its harness version would cost an existing match. Matching rounds are promoting it (`tools/mvpdrafts.py`).
  - The track is in maintenance: only user-reported bugs are fixed (PROGRESS.md backlog).
  - It also previews Phase 6: the game runs from decompiled source.

## Phase 5: The final link

- Compile all game source with `/GL`, link it with `d3d8ltcg.lib`, the XDK libraries and the
  extracted RenderWare objects using `/LTCG`, then run `imagebld` and copy the signature in.
- Fix whatever differs: link order, function order, inlining, data order.
- Repeat until the SHA1 matches.

**Known work for this phase (from Phase 4 so far):**
- **Cross-file differences** (docs/research/ltcgfull-gap.md): some functions that match alone lose the match in the whole-program link, mostly because a callee or caller is not decompiled yet. Their number shrinks with coverage. `ltcgfull.py` measures it.
- **Data:** data definitions and `.bss` order, including the 28 TUs whose `.bss` order doesn't fit the hash model (docs/research/data-definitions.md, bss-order.md, ltcg-data-layout.md).
- **Code that must become real source:** B3_MVP-only drafts, and "plain twin" helpers (RULES R6e), which need a definition in the right TU.
- **Consolidation:** header and class merges, and PS2 names (PROGRESS.md backlog).

## Phase 6: PC port (started 2026-11-23, in parallel with matching)

Plan, decisions and census: `docs/research/pc-port.md` (Vulkan first behind a backend interface, HLSL shaders,
SDL3, Win32 x86 first, RenderWare graphics and audio decompiled as plain C for the port only).

- Build the same source for Windows with a modern compiler, behind a platform layer that replaces
  XAPI, the kernel calls, DirectSound and XInput/XPP.
- Rendering: an Xbox-D3D8-compatible layer on Vulkan (D3D12 later) that both the game code and
  RenderWare compile against. RenderWare's reached core is decompiled from this XBE (librw was
  considered and dropped: the game barely uses the scene graph); the Xbox RenderWare driver
  (`rwsdk/driver/xbox`) is replaced.
- Replace or stub Xbox Live (XONLINE/XNET).
- The matching build stays as the reference. Port changes are kept behind configuration, so the
  `baseline` target keeps producing the identical XBE.

## Risks

| Risk | Mitigation |
|---|---|
| The LTCG harness can't reproduce the original's conventions and inlining | Phase 1 test; option B fallback |
| LTCG reorders functions, hiding file boundaries | Phase 1 experiment; data grouping as a second signal |
| No SDK for the internal RenderWare build | Keep it extracted from the XBE; out of scope |
| Retail signature and certificate | Copy them from the original and document it |
| Scale (thousands of functions) | Leaf functions first, parallel agents, progress dashboard |
| A shared-header change silently shifts other files' LTCG codegen (e.g. new vtable classes in entitymgr.h cost an unrelated match, p534b) | The landbatch gate re-checks every claimed match; keep new types in private headers |
| A harness match doesn't survive the whole-program link | `ltcgfull.py` as an early warning; bottom-up coverage |
| Token cost of agent work | Cluster escalations over brute first passes; the free permuter; Sonnet for routine batches |
