# Route B Phase 3: the XBE export in decompdecomp (2026-10-18)

Fork github.com/pier-ate/decompdecomp, branch `xbox`, commit `c747e3b`, pushed. Plan:
[../xbox-decompdecomp.md](../xbox-decompdecomp.md). Local scripts (untracked): `build/ddc_export/`. Scratch projects: WSL
`~/scratch/ddc_export/`.

## Result

| Proof | Program | Functions from compiled code | SHA-1 | Verdict |
|---|---|---|---|---|
| all delinked | demo.xbe (non-LTCG test program) | 0 of 266 | `63b5ac0881495288906f440ac0e4addc3f851ceb` | byte-identical |
| matched C | same | 6 of 266 (Vec3Dot, Vec3Normalise, Clampf, ParticleStep, ParticleCountAlive, Circle::Name) | `63b5ac08…` | byte-identical |
| all delinked | demo_ltcg.xbe (LTCG test title) | 0 of 274 | `ab4d0110e002ca359875c5d9ab421cc9dc3a1f52` | byte-identical |
| matched LTCG | same | 3 of 274 from the unit's harness link (KindScore: arg in EAX plus a jump table; LeafWeight: ECX/EAX; ScanMax: ESI/EDI) | `ab4d0110…` | byte-identical |
| all delinked | **Burnout 3** `orig/default.xbe` | 0 of 21,238 | **`2b25b18c759f72386917b711291cf2fb79da5d5c`** | **byte-identical** |
| matched LTCG | **Burnout 3**, the 15 TUs of the Phase 2b proof | 149 of 21,238 from harness links (57 not matching kept original; 0 conflicts; 1,361 references paired) | **`2b25b18c…`** | **byte-identical** |

The demo exports take seconds. Burnout 3 takes a few minutes through wibo (25 objects, 33 MB of export output).

## Design

**`tools/export.py`** is in every PC/Xbox project; run it as `ninja export`, or with the project page's "Rebuild the
game and compare" button. It writes the program and an `export.json` listing which functions were compiled or kept
original, the conflicts, the paired references and any differences. It exits 0 only when the SHA-1 is the user's
copy's.

**Pieces.**
- Every section is cut into pieces in address order. Each piece is a 1-byte-aligned COFF section; there's one
  object per original section, split every 30,000 pieces because COFF section numbers are 16-bit.
- A function is its own piece, delinked with relocations as the template's delink.py does.
- Everything else (data, padding, uncovered code) is a raw piece, carrying the symbols functions refer to at their
  addresses.
- Symbol addresses come from the original's bytes at each relocation site, so functions.json needs no new fields.

**Matched units.**
- For each unit, its compiled object is read: CL output after names.py, or for an LTCG unit the dll2coff object from
  its harness DLL.
- A function is taken from it when its bytes outside relocation fields and its relocations (offsets and kinds) agree.
- Each reference to a name of the game (`func_`/`D_`/original symbols) must resolve to the original's target at that
  site. If one doesn't, the function stays original and a conflict is listed. That is stronger than objdiff, and it
  caught a planted wrong global in the tests.
- Compiler-made names (floats, strings, statics, stand-in names) are paired with the original's reference at the same
  offset, so data stays put.

**Xbox specifics.**
- The kernel thunk table is rebuilt by the linker from the user's XDK `xboxkrnl.lib`, in the original order.
- The library version table goes in as `.XBLD$V`; TLS and the entry point are defined at the original's.
- The link is XDK `Link.Exe /SUBSYSTEM:XBOX /NODEFAULTLIB /OPT:REF`, then `imagebld /NOMAP` with the original's
  certificate fields, plus `/INSERTFILE` for `.XTLID`.
- The sections are compared. Only when all agree do the original's headers go on top (certificate, RSA signature,
  keys, timestamps), as this repo's `tools/xbe_finalize.py` does. imagebld's own header differed in 1,002 bytes
  (demo) and 1,327 bytes (Burnout 3).

## What differed on the way

1. Symbols referred to before their definition stayed undefined (the COFF writer); fixed.
2. Kernel imports were unresolved: an absolute `/mnt/...` library path starting with `/` read as an option. Paths
   are relative now, and `__imp__X` names are renamed to the library's decorated symbols.
3. `LNK2016 absolute symbol used as REL32 target`: Ghidra-found "functions" jump to address 8, and code reads XBE
   header fields. References to an address in no section keep their bytes with no relocation (21 on Burnout 3).
4. **imagebld under wibo crashes on `FormatMessageA`** (missing in wibo-xbox) whenever it warns. Avoided with `/NOMAP`
   (an undocumented imagebld switch found in its strings) and the `.XBLD$V` records. **wibo-xbox should still get
   `FormatMessageA`.**
5. Burnout 3, first try: more than 32,767 pieces in one object, so objects are split.
6. Burnout 3, second try: 52 differing runs, all jump tables. functions.json listed a jump-table entry twice when two
   jumps go through one table. The export dedupes by offset, and `scratch_pe.analyse` no longer writes duplicates.
7. PC fixture: a PE section's raw size is file-aligned, so the last function swallowed the file padding. Pieces now
   end at vsize, with an uninitialised piece after.

## Matched LTCG units in a final link

- **They can't be `/LTCG`-linked with the delinked rest.**
  - `/LTCG` decides conventions and inlining from the callers it can see. Every caller in a delinked object is opaque
    machine code, so the linker would give any function it references a standard convention.
  - So the game's register conventions wouldn't come out. Reproducing the game by an LTCG link needs essentially all
    of it as source: this repo's ltcgfull/final-link work, which isn't byte-identical yet.
- **What the export does instead:** each matched LTCG unit contributes the machine code its harness link generated (the
  dll2coff object, already judged by objdiff plus the mapping and data checks), with references re-resolved.
- **The limit, honestly:** that code comes from a model context (driver and stand-ins), not the game's own link. It's
  proven identical to the original, which is what a matching build needs. A modified build (port, mod) must still
  re-link the whole game with `/LTCG` from source, so the final-link problem stays. The 1,361 paired references are
  trusted, not re-verified by the export.

## PC

The same tool exports PC programs: the [msvc] pack's link.exe, with `/SUBSYSTEM`, `/BASE`, `/ALIGN`, `/FILEALIGN`,
`/STACK`, `/HEAP` and `/FIXED` from the PE. Tested only on a homemade PE. Programs with a `.reloc` section,
resources, and real games are untested.

## Tests

`tests/test_pe_export.py`, 8 tests:
- unit tests: pieces cover every byte; a duplicated relocation is linked once; a compiled function is taken; a wrong
  data name, a wrong addend or different bytes keep the original (conflict listed); kernel import names; upgrading an
  older project;
- end to end on a homemade C program, PC and Xbox: all-delinked and with its own object as `src/`, both byte-identical
  with 4 of 4 functions compiled.

Full suite: 213 passed, 164 skipped; ruff clean.

## Left

- Data relocations for a movable, mod-ready build (this repo's relocs.py/delink.py idea).
- PC: `.reloc` programs, resources, a real game.
- XBE: kernel thunk tables not at the start of .rdata; other inserted `$$` sections.
- **wibo-xbox: add `FormatMessageA`.**
- Check paired references against dll2coff's data check results.
