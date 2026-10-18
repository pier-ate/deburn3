# Route B Phase 2b: what agents need to work on LTCG Xbox games (2026-10-18)

Fork github.com/pier-ate/decompdecomp, branch `xbox`, pushed: `59c3ef6`, `000cfd9`, `7a723ac` (on top of the
demotion fix `24301e9`). Plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md); previous step
[route-b-phase2a.md](route-b-phase2a.md). Full suite: 205 passed, 164 skipped, 0 failed; ruff clean;
`tests/test_ltcg.py` went from 8 to 23 tests.

## 1. Convention evidence in the brief (`forks/convention.py`)

For LTCG projects, claim_function and get_function briefs get a "Calling convention in the original" section,
built from `functions.json` and the program:
- registers read before written (dataflow over the CFG, jump tables followed), with push/pop saves excluded;
- stack arguments and `ret N`;
- registers passed on to a direct callee count as read; after a call, only what the callee may change is
  clobbered;
- up to 3 call sites, each with what it sets in EAX/ECX/EDX/EBX/ESI/EDI and its pushes;
- address-taken uses (callbacks, tables).

It takes about 0.2 s cold on Burnout 3 (21k functions) and is cached per program. It agrees with all 5
hand-verified conventions in the test titles (e.g. demo_ltcg `Accum::Add`: eax, edx, esi; fog_ltcg's
`CXBApplication` ctor: edx). On Burnout 3's StartFlash 0x16A830 it agrees with `tools/convprobe.py`
(`regs[eax esi]`):

```
- reads before writing: eax, esi; ret (the caller pops); saves edi
- register parameters of LTCG's choosing: eax, esi (...)
- called from 2 places in 1 function:
  _func_001987A0+0x1B9 (text_00197BE0): lea esi, [edx + 0x1b70]; mov eax, 1 -> call
```

## 2. Stand-in authoring help (`forks/standins.py`; agent tool `standins_for(what)`)

Given a unit, its source file or a function, it drafts:
- `harness/<unit>.standins.cpp`:
  - `D_<addr>` data definitions typed from use (float or double, operand sizes, byte arrays for structs);
  - a stub for each callee, with its convention comment and a call site, parameters named after LTCG's registers
    and the argument count from `ret N`;
  - the kernel imports;
- a HarnessEntry with each function's outside call sites;
- an extern block for the source.

The agent writes them with edit_file.

## 3. LTCG detection at import, plus a switch

**How it detects:** it samples up to 1,500 called functions and counts those that read EAX/EBX/ESI/EDI before
writing them (unsaved) and have a caller that loads that register right before the call. ECX and EDX are left out:
they belong to __thiscall and __fastcall. The verdict is LTCG at ≥ 15 % with ≥ 4 confirmed. VC 7.1 gives file-static
functions custom conventions even without `/GL`, which is why there's a threshold.

**The switch:** a GUI import row, `decomp host --ltcg auto|on|off`, and `/api/import?ltcg=`; `DECOMP_XBOX_LTCG`
still overrides.

| Program | Verdict | Evidence |
|---|---|---|
| Burnout 3 | **LTCG** | 717/1500 (47.8 %) |
| demo_ltcg | **LTCG** | 17/25 (68 %) |
| fog_ltcg | **LTCG** | 29/48 (60 %) |
| lights_ltcg | **LTCG** | 4/15 (27 %) |
| demo.xbe (non-/GL) | **not LTCG** | 1/17 (5.9 %): one static function |
| fog_plain | **not LTCG** | 0/47 |
| lights_plain | **not LTCG** | 0/15 |

## 4. Data-operand check (in `dll2coff.py`; written as `data` in `.ltcg.json`)

- Each paired relocation's target in our DLL is turned into the original address it means: the unit function's own
  copy, a `D_<addr>`/`func_<addr>` name (+offset), or a global annotated `// GLOBAL: 0x<addr> [symbol]`
  (reccmp-style, for real names).
- That address must equal the original's target at the same site.
- `__real@` floats and doubles and `??_C@` strings are compared by value.
- Findings gate the match like the mapping check.
- To avoid false alarms, only a reference to a symbol's own address can fail:
  - past its start there may be unnamed data (const globals and statics);
  - `cmp` end bounds and the end of the previous symbol don't count;
  - scalar globals don't claim what follows them.

| Case | Result |
|---|---|
| Planted swapped globals (objdiff 100 %, mapping clean) | **caught, so not matched**: `+0x6C: yours refers to ?g_k3A69BC@@3MB (0x3A69BC) where the original refers to 0x3A2D50` |
| Planted split global | mapping conflict, as in Phase 2a |
| 15 real Burnout 3 TUs, 207 functions | **all 149 harness matches stay matched**, with 0 data findings over 991 references checked; 207/207 agreement with Phase 2a |
| Findings in non-matching functions | several real: `yours loads 1.0f where the original loads 0.5f`; `2.2369399f vs 2.2369363f` in a 99.8 % function |

An intermediate version without the "only a symbol's own address" rule flagged 17 of the 149 matches.

## 5. Report integration

- `objdiff.report()` subtracts functions with mapping or data conflicts from matched counts and percentages, so
  sync and progress stop counting them.
- The wording for those findings is now "every instruction matches, but it refers to other globals or callees than
  the original".

## 6. Speed

- The slowdown after the merge was only partly `referenced()` (0.11 s on Burnout 3, now cached per program).
- The real cost: with a sparse row list, `analyse` treated everything up to the section's end as missed code,
  function after function, copying the rest of the section each time (quadratic).
- Fixes: `analyse(..., sweep=False)` for re-analysing a few functions, a windowed flow end, and offset-based padding
  tests.
- Two functions on Burnout 3: **> 200 s before, 2 ms after**. Imports keep `sweep=True`, so their extents are
  unchanged.

## Left

- **Phase 3: the XBE export.**
- The data check end to end on a small test title (so far it's proven on Burnout 3's planted and real cases).
- Real-named globals reach the data check only through `// GLOBAL:` annotations, which nothing writes yet.
- Convention evidence: EBP-framed stack arguments, indirect calls, one call site per caller.
- Stand-ins: no shared headers, no `.nogl.` marking, guessed types.
- Still open from Phase 2a: the vtable-ICF exemption, `/FORCE:UNRESOLVED` wildcards, Ghidra misses, a first build
  with hundreds of drivers.
