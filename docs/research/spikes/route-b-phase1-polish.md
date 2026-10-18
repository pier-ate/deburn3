# Route B Phase 1 polish: function finding, a real-XDK validation program, library matching (2026-10-18)

Fork github.com/pier-ate/decompdecomp, branch `xbox`, pushed. Plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md);
previous step [route-b-phase1b.md](route-b-phase1b.md). Local scripts (untracked): `build/ddc_polish/`.

| Commit | What users get |
|---|---|
| `a8b6de7` | Function finding: vtable and tail-jump seeds, extents that follow the code's flow, one function per flow in gaps, byte tables bounded by their jump table, doubtful starts dropped |
| `5aea8cd` | Twins read COFF objects (PC and Xbox). They were ELF-only, so PC twins never worked, although the ROADMAP said ✓ |
| `aa4d3c8` | Library set-aside: exact library extents (merged functions split, Ghidra starts inside them dropped), assembly objects matched function by function, small helpers matched by whole bytes next to library code, kernel-import `jmp [slot]` stubs |
| `c96446d` | Setup asks for the XDK folder in a form inside the page; native-Windows path translation; Ghidra's unknown purge (2147483647) kept out of symbols; the ROADMAP updated honestly |

Full suite: 185 passed, 164 skipped, 0 failed; ruff clean. 12 new tests, all on hand-assembled fixtures.

## 1. Function finding on Burnout 3 (vs this repo's vetted list, game range 0x11000-0x1CF05E)

| | Before | After |
|---|---|---|
| Vetted starts found | 3,990 of 4,246 (94.0%) | **4,246 (100%)** |
| Missing | 256, all merged into a neighbour | 0 |
| Starts not in the vetted list (possible false starts) | 55 | **13** (0.3%) |

The vetted list has 4,246 starts in the range today; older docs say 4,269. The causes, each fixed generically:
- runs of small vtable-only methods became one function per gap;
- a switch's byte table "ran to the next function" and swallowed the methods after it;
- functions reached only by a tail `jmp` weren't found;
- Ghidra cut functions at a mid-function `ret` and made functions of switch cases, which became false starts.

The ideas come from `tools/falsestarts.py` and harness.py `func_insns`.

**Caveat:** in .text past the game range, Ghidra now returns about 16,000 more functions. The new vtable and
tail-jump seeds land in RenderWare and data-like regions, with no ground truth to measure them against. The game
range isn't affected.

## 2. A validation program built with the real XDK, without /GL (local only, never committed)

About 300 lines in `build/ddc_polish/xbox_demo/`: structs, SSE floats, a jump-table switch, virtual classes,
`new`/`delete`, memcpy/sprintf, and XAPI and kernel calls. Built with `/O2 /G6 /GF /Gy /arch:SSE /D_XBOX /MT`, linked
against xapilib, libcmt and xboxkrnl, made into an XBE by imagebld. The link map is exact ground truth:

| Measure vs the link map | Final |
|---|---|
| Functions found | 263 of 265; 2 merged (`__except_handler3`, `__seh_longjmp_unwind`); 3 extra |
| Exact extents | 258/263 |
| Game functions found | 24/24 |
| Set aside: precision | 239/242 (3 are library fragments); **no game code set aside** |
| Set aside: recall | **239/241 (99.2%)**, up from 205 |

**16 of the program's own functions, written in C and judged through objdiff, all MATCH:**
- Vec3Dot, Vec3Normalise (sqrtf), Clampf, ParticleStep (an SSE loop), ParticleCountAlive;
- KindScore (jump table), PackColour, FormatReport (sprintf, an inlined switch);
- Checksum, CopyParticles (memcpy);
- Circle::Area and Circle::Scale (thiscall), Rect::Name;
- MakeShape (new, inlined constructors, vtable stores), TotalArea (virtual call), ScoreA.

This confirms the compiler choice, flags, XDK headers, delink, names.py with C++ mangling, data references, jump
tables and virtual calls.

## 3. Library matching on Burnout 3's .text past 0x1CF05E

1,130 functions set aside (1,027 large and 103 small matches), up from 956. None in the game range. No kernel stubs:
Burnout 3 calls `[slot]` directly.

## 4. Feature parity on Xbox

- **Ghidra drafts:** ✓.
- **Twins:** fixed (COFF fingerprints), but no free match has been seen end to end, because of the bug below.
- **Permuter:** untested (the bug below hides matches).
- **Rooms:** untested.

## 5. GUI

No browser tools were available, so a script drove the HTTP routes the GUI calls: XDK setup from a Windows path,
an XBE upload, and the project listed as Xbox with its map. The new form passed `node --check` only. The
native-Windows paths are covered by a unit test only.

## Open

- **Bug:** after a later attempt in the same unit, `_apply_scores` turns most free-function matches back to `open`.
  The unit-wide objdiff scores list them as "not in your build", although the per-function judge says 100%. Methods
  keep their match; only 3 of 16 stayed matched in the database. Look at `objdiff.diff`'s `built` against objdiff's
  right-side symbols. This blocks twins and the permuter from showing results on PC and Xbox.
- Measure or limit the extra functions the new seeds create outside the game range (e.g. accept a seed only when it
  decodes cleanly to a ret).
- Name set-aside library functions by their library symbol (`_memcpy`).
- Render the setup form in a real browser; run the permuter and rooms on an Xbox project.
