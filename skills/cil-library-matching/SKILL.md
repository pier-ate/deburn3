---
name: cil-library-matching
description: Name the functions a game binary got from an LTCG/CIL static library (MSVC /GL ".lib" files that hold compiler IR instead of machine code, e.g. the Xbox XDK's d3d8ltcg.lib and xgraphicsltcg.lib). Byte-signature tools can't see these libraries. This links the library into a DLL with /LTCG to make machine code, then fuzzy-matches it against the binary's code section, using call graphs and object-file order. Use it when a decompilation project has a large unnamed library section, or when matching game code needs to call the real library API.
---

# Naming code from CIL (LTCG) libraries

With MSVC `/GL`, a static library can ship as **CIL**: per-object compiler IR that only becomes code at link time (`/LTCG`). The original Xbox XDK does this with `d3d8ltcg.lib` and `xgraphicsltcg.lib`. Signature tools like FLIRT, XbSymbolDatabase byte patterns and object-file byte matchers have nothing to compare against, so these sections usually stay half-named.

The reference implementation is `tools/cilmatch.py` in burnout3recomp (Burnout 3, Xbox). It named **245 of 246** D3D function starts (235 at high confidence) and **32 of 32** XGRPH starts. It agreed with all 102 names XbSymbolDatabase already had except one, where XbSymbolDatabase was wrong.

## Method

1. **Make the code exist.** Link a throwaway DLL with `/LTCG` from the library. Force every public symbol in with `/INCLUDE:`, reading the names from the archive's first linker member, which lists C++ internals as well as public APIs. Ask for a `/MAP` to get function addresses, statics included.
   - Some members won't generate code: here, the HLSL compiler objects need a PCH that isn't shipped. Exclude them by member name.
   - A member may need a CRT import for an SEH prolog. Without libcmt, `swizzler.obj` made LINK die with LNK1000.
2. **Normalise both sides.** Disassemble each DLL function and each function start in the target section: Ghidra starts, plus every call/jmp target inside the section, plus starts after padding. Mask registers and absolute addresses, drop branch targets, keep small immediates and struct displacements.
3. **Score every pair:** `0.45·SequenceMatcher(tokens) + 0.25·SequenceMatcher(mnemonics) + 0.30·Jaccard(constants)`.
4. **Propagate through the call graph.** A pair whose callees map to already-matched pairs gains score; contradictory callees lose. Do a greedy one-to-one assignment, iterated about 3 times.
5. **Use object order. This was the key finding.** Each library object's functions sit **contiguously in the binary, in the same order as in the DLL you built**. Confident matches pin down whole runs, and the leftovers between two anchors fall out by position. That is how near-empty stubs get named: a `mov ecx,[esp+4]; call X; ret 4` wrapper is ambiguous on its own, but obvious from its place in the run.
6. **Rate confidence and override by hand.** High means score ≥0.80 with a 0.10 margin, or callees that agree; medium means ≥0.60. Keep a small hand-checked overrides CSV, with the evidence written out, for the cases decided by position.

## Why it's fuzzy, not exact

The LTCG context differs: the DLL forces every symbol in, while the game links only what it uses. That changes custom register conventions, inlining and register choice. Expect the same code shape with different registers.

## What it buys a matching decomp

Under LTCG, the library's IR takes part in whole-program optimisation, so game functions that call it get custom conventions from it (for example, the resource in ECX). Stand-ins can't reproduce that; **linking the real CIL library into the per-function harness can**. Once the library code is named, decompiled source can call the real API.

In Burnout 3, the internal `D3D::` helpers only reach game code through inlined public APIs (for example, `D3DDevice_Begin` inlines a call to `LazySetState`), so the name table should also record **which public API reaches each internal function**.

## Gotchas

- Inline-heavy APIs, such as the D3D push-buffer writers, appear in the binary only as inlined code inside game functions. They have no start of their own to name.
- Jump tables and data inside the section show up as "starts". Filter them out.
- File-static functions get placeholder names in the map. Keep them, marked as statics.
- Don't redistribute the SDK. Commit names, addresses and the tool, never library bytes.
