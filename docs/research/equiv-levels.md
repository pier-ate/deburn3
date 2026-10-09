# Equivalence levels for NONMATCHING functions (`tools/equiv.py`)

The harness count (`tools/progress.py`) says MATCH or differs. For the MVP build and the future PC port it
also matters whether a function that differs is still *the same program*. `tools/equiv.py` sorts every
harness-differing function into an equivalence level. **This measures behaviour. It does not prove a match.**
Only the final full-link SHA-1 proves byte identity, and a harness MATCH is evidence only.

```sh
python tools/equiv.py ai/ cg1/math --show     # per-function level lines (+ first mismatch / renaming)
python tools/equiv.py --all --jobs 4          # every TU with non-matching functions -> build/progress/equiv.json
python tools/test_equiv.py                    # classifier unit tests on synthetic machine code
```

`build/progress/equiv.json` is `{tu: [{va, size, level, reason, unverified, detail}]}`.

## Levels

| level | meaning |
|---|---|
| exact | harness MATCH: the DLL was rebuilt after `build/progress.json` was last written. |
| regalloc | Same instructions in the same order. Registers differ only by one consistent, global, bijective renaming, and the LTCG boundary is kept (see below). Encodings may differ. |
| names | Same as regalloc or reorder, except the harness's 1:1 address mapping breaks: one original address maps to two of ours, or the reverse. Each conflicting pair is resolved to an original VA through our symbols. If the VAs are the same, the pair is proved. If not, it is listed in `unverified`. |
| reorder | Same instructions, in a different order within basic blocks, accepted by a dataflow check (below). |
| different | Anything else. The reason is one of `count`, `convention`, `operand`, `other`, `branch`, `constant`, `call`. |
| missing | The harness map has no symbol for the function, or more than one. |

**Port-ready** = exact + regalloc + names (proved, no unverified pairs) + reorder.

## Method

- **Code.** Each TU is built exactly as `progress.py` builds it: `harness.build()` on the src file, its `.drv.cpp` and stand-ins, with `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL` and `/LTCG`. A build goes into `build/equiv/build/<tu>/` with a stamp of `progress.Hasher`'s TU hash. A fresh `build/harness/<tu>/case.dll` is reused if it is newer than every input file. Function extents come from `harness.func_insns`, with the same windows as `harness.py`.
- **Normalisation.** Each capstone instruction becomes a mnemonic plus operands: register; immediate; memory as segment, base, index, scale, displacement and size. In-function branch targets become instruction indices. Jump tables are followed, and their targets are compared by index. A number that is an image address on both sides becomes an address pair. Other numbers must be equal. A difference in an immediate is reason `constant`; a difference in a displacement is reason `operand`.
- **Renaming.** One partial bijection σ over register parents: EAX..EDI within the GPRs, XMM0-7 within the XMMs.
  - Sub-registers rename with their parent and must keep their kind (AL↔CL needs EAX→ECX).
  - ESP, EBP, x87 `st(i)` and segment registers are fixed.
  - Registers used only implicitly (`cdq`'s EDX, the ESI/EDI/ECX of `rep movsd`, `mul`'s EDX:EAX) are fixed by the opcode, so they must map to themselves.
  - The full capstone read and write sets of each instruction pair must correspond under σ.
- **Reorder (dataflow, not a multiset).**
  - Both sides must have the same basic-block boundaries, and every branch must go to the same block index.
  - Within a block, each instruction's inputs (registers, `flags`, `mem`, `fpu`) carry their producer: an earlier instruction in the block, or block entry.
  - A backtracking search (capped at 200k steps) looks for a permutation and a σ under which every input comes from the corresponding producer, and every resource has the corresponding last writer at block exit.
  - Memory is one resource. Stores read and write it, so stores stay in order. Loads read it, so a load can't cross a store or a call. Calls and tail jumps read every register and memory, and write the scratch set, flags, fpu and memory. All x87 instructions read and write `fpu`, so they keep their order.
  - Partial flag writers (`inc`, `dec`, rotates, `bt*`, shifts by CL) also read the flags.
  - Result: `sub eax,ecx` vs `sub ecx,eax`, a wrong branch target, a load moved across a store, and a write moved above a reader (anti-dependence) all come out `different`. Unit tests cover each of these.
- **Names.** The new-side address is resolved to an original VA from, in order:
  1. src `// FUNCTION:` annotations;
  2. harness stand-in comments (`// 0x167CE0: ...` above a column-0 definition, or a global with a trailing `// 0x00752D80`);
  3. addresses embedded in names (`Func_167CE0`, `g_752D80`, `C_vt_003A9C3C`);
  4. unique names in `config/symbols.csv`.

  The offset into the symbol is kept, up to 0x400 bytes. A call whose new target resolves to a *different* original function is `different (call)`, even when the harness mapping is consistent. This is the bug class `tools/mvpcallcheck.py` was written for.

## The LTCG caveat: renaming across the function boundary

Under `/LTCG` a register at the function boundary is part of the calling convention, and a change there changes the callers. σ is therefore rejected (reason `convention`) unless all of the following hold:

1. **Entry registers fixed.** σ fixes every register the original reads on entry. That is the union of a must-defined analysis over the CFG (pushes of EBX/ESI/EDI/EBP are saves, not reads) and `convprobe.analyse()`'s reg-in and xmm-in, which also follows registers forwarded to a direct callee. Nothing may be renamed *onto* such a register either.
2. **Return registers fixed.** The original's direct call sites are found by a linear sweep of `.text`, cached in `build/equiv/callers.json`. Straight-line code after each call site is scanned.
   - EAX is return-live unless every caller provably writes it before reading it. No direct callers counts as unknown, so EAX is live.
   - EDX and XMM0 are return-live when some caller reads them first.
3. **Callee arguments fixed.** For every direct call, `convprobe.analyse()` of the *original* callee gives the registers it reads, and σ must fix them. Unknown and indirect callees fix ECX and EDX (declared thiscall/fastcall).
4. **Clobbers preserved.** A renaming r→c is rejected if the callee clobbers c but preserves r.
5. **Clobber set preserved.** The function's own unsaved writes, renamed, plus its callees' clobbers must equal the original's set, because callers rely on the rest surviving (RULES R6).
6. **Conventions agree.** `convprobe.same_conv()` of original vs ours (reg-in, xmm-in, stack slots, `ret N`) must be equal. When the instructions differ and the conventions also differ, the reason is reported as `convention` rather than `count` or `operand`.

Example: `mov eax,[ecx+4]` vs `mov eax,[esi+4]` (`this` in ECX vs ESI) is a perfectly consistent renaming, and it is still `different (convention)`.

## Results (2026-10-09, 2421 harness MATCH; 1442 non-matching functions in 327 TUs)

| level | functions | bytes |
|---|---:|---:|
| exact | 0 | 0 |
| regalloc | 1 | 331 |
| names (proved) | 0 | 0 |
| names (unverified) | 1 | 449 |
| reorder | 8 | 1,851 |
| different | 1,367 | 732,137 |
| missing | 65 | 58,207 |
| **port-ready** | **9** | **2,182** |

The port-ready functions are:
- regalloc: `SegmentHitsSphere` 0x1B0500 (XMM3↔XMM4);
- reorder: `SphereTest` 0x1B0820, `InitFeGlyphUvs` 0xF2010, 0xB95B0, 0xD7F00, `AddHit` 0x12F9B0, 0x104840, `FindClosestPlane` 0x10C000, `ResetModelState` 0x18D020.

The one names-unverified function is 0x197260: two original globals, 0x60EA1C and 0x3F75CC, map onto one harness global. The missing functions are 64 "symbol not found" and 1 ambiguous.

`different` by reason:

| reason | functions | bytes | what it is |
|---|---:|---:|---|
| count | 690 | 420,097 | Instruction counts differ. The difference is 1 instruction in 196 functions, 2-3 in 181, 4-10 in 190 and more than 10 in 123. Typically an extra or missing spill, reload or move, or an inlining difference. |
| convention | 249 | 146,196 | 246 have different `convprobe` conventions (usually the harness stand-in context or the TU's own register choice moved an argument). 3 are renamings that would move a boundary register. |
| operand | 200 | 83,222 | 125 are *local* renamings, where the same register is assigned differently in different regions (`ecx vs edx (already ecx->ecx)`). One global bijection can't express these. 37 are stack-displacement differences (frame layout). |
| other | 171 | 60,131 | Different mnemonics at the same position: GPR vs XMM moves, `movss` vs `mov` of a float constant, `xorps` zeroing placed elsewhere, `addss` vs `subss` operand order, prologue `sub esp,8` vs `push ecx`. |
| branch | 38 | 12,199 | Different block structure or branch targets (branch inversion, block order). |
| constant | 16 | 8,649 | An immediate differs. Usually a real decompilation error (wrong constant or field size): look at these first. |
| call | 3 | 1,643 | A call where the original has inline code (0x14FC80, 0x14FE60), or the reverse. |

### What this says

Nearly all of the remaining NONMATCHING functions differ structurally, not just in register allocation. Under a strict global-bijection and LTCG-boundary rule, only 9 of 1442 are provably the same program.

Two clusters are cheap to attack with tools rather than decompilation:
- the 125 *local renamings*: a live-range (web) renaming level would show whether they are behaviour-equal;
- the 196 count±1 functions: often one extra spill or reload.

The 16 `constant` functions are the likeliest real bugs for the MVP build.

## Caveats

- **Behaviour, not bytes.** These levels are a behaviour measure only. Even `regalloc` and `reorder` functions are different bytes in the final link, and other functions' bytes depend on them through LTCG.
- **Strictness.** The renaming is one global bijection, so a correct but live-range-based register assignment counts as `different (operand)`. The reorder check stays inside basic blocks, never moves a load across a store or call, and keeps all x87 ops in order. Both rules can only under-count.
- **Harness context.** Conventions are read from the harness DLL, so they reflect the harness context (stand-ins, `HarnessEntry`), not the final link. Callee conventions come from the original image through `convprobe`, which has its own limits (`maybe[ecx]`, stack reads after indirect calls).
- **Return liveness.** Callers are scanned only in straight-line code after the call: a branch, call or `ret` before EAX is decided leaves EAX live. Virtual or function-pointer-only functions get EAX live. EDX and XMM0 count as live only on positive evidence. A 64-bit result passed straight through by a caller's `ret` would be missed.
- **Name resolution is heuristic.** The unverified pairs are listed so that a person can check them. A wrongly parsed hint can only turn a proved pair into an unverified one, or flag a call as wrong.
- **Function extents.** Extents come from `harness.func_insns` with the vetted start list, so the same truncation caveats apply.
- **convprobe cache.** `convprobe` caches by `id(image)`. `equiv.py` keeps every DLL image alive so a freed id is never reused. Without that, conventions leaked between TUs (fixed during development).
