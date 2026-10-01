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
with the byte-identical link attempted at the end.

**Rules:**
- Scope is Criterion's game code only.
- XDK libraries come from the real XDK 5849 `.lib` files.
- RenderWare 3.6 is kept as code extracted from the XBE.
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

## Phase 5: The final link

- Compile all game source with `/GL`, link it with `d3d8ltcg.lib`, the XDK libraries and the
  extracted RenderWare objects using `/LTCG`, then run `imagebld` and copy the signature in.
- Fix whatever differs: link order, function order, inlining, data order.
- Repeat until the SHA1 matches.

## Phase 6: PC port (after matching)

- Build the same source for Windows with a modern compiler, behind a platform layer that replaces
  XAPI, the kernel calls, DirectSound and XInput/XPP.
- Rendering: a new D3D12 backend (and maybe Vulkan) under RenderWare. That needs RenderWare's
  core as source, either decompiled from this XBE or replaced with librw. The Xbox RenderWare
  driver (`rwsdk/driver/xbox`) is replaced either way.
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
