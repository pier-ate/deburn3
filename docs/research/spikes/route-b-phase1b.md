# Route B Phase 1b: Xbox games become decompdecomp projects (2026-10-18)

Work in our fork github.com/pier-ate/decompdecomp, branch `xbox`, pushed. Plan:
[../xbox-decompdecomp.md](../xbox-decompdecomp.md); previous step [route-b-phase1a.md](route-b-phase1a.md).

| Commit | What users get |
|---|---|
| `d367d5e` | VC 7.1 programs (Xbox and later PC games) group functions into source files: the linker's int3 padding is no longer a gap |
| `671e9af` | Setup takes your own XDK folder: checked, never downloaded or copied |
| `5dd70be` | Ghidra finds functions in programs it has no loader for (a memory image plus a layout pre-script) |
| `78eb897` | Xbox games become projects: functions found, XDK library code set aside, VC 7.1 against your XDK |
| `14b324d` | (coordinator) `[wibo-xbox]` pinned from pier-ate/wibo release 1.2.0-xbox.2 |
| `d71e38a` | The home page recognises XBEs and Xbox discs; agent guide `xbox.md`; Xbox column in README/GUIDE/ROADMAP |

Full suite (WSL, real toolchains): 174 passed, 164 skipped, 0 failed; `tests/test_xbe.py` has 21 tests. Ruff is
clean.

## Design, per item

1. **0xCC padding:**
   - `scratch_pe.Function.pad` holds the int3 run after a function, and `units()` counts `addr + size + pad` as
     contiguous.
   - The padding is not added to `size`, so it isn't in the delinked section. The 7.1 compiler doesn't emit it
     (COMDATs hold code only; the linker pads between them), and objdiff would otherwise see int3s the compiled
     object lacks. Real Burnout 3 matches confirm it.
   - VC6 is unchanged: 0x90 is still absorbed, and an int3 gap still marks an object boundary.
   - `linker_padding = compiler != "6.0"`, so PC 7.x games benefit too.
2. **XDK in Setup:**
   - A new toolchain kind, "local" (`[xdk]`: `kind = "local"`, `license = "proprietary"`,
     `local_files = ["include/xtl.h", "lib/xapilib.lib"]`, checked case-insensitively).
   - Accepting the licence records only the folder path; nothing is copied. The folder is re-validated on use.
   - A Windows path maps through `hostenv.local_path` when the app runs in WSL. Setup has "Choose your folder".
   - `tool_args()` gives `--msvc <pack> --xdk <folder> --wibo <bin>`.
   - wibo choice: `DECOMP_WIBO_XBOX`, then `[wibo-xbox]`, then the stock `[wibo]` with a "links need wibo-xbox" note.
3. **Ghidra without an XBE loader:**
   - `ghidra.functions_in_image()` imports the XBE's memory image with
     `-loader BinaryLoader -loader-baseAddr 0x10000 -processor x86:LE:32:default -cspec windows`.
   - The pre-script `DecompWtfLayout.java` splits it into the XBE's sections and adds entry points.
   - Ghidra is seeded with the entry point plus every `call rel32` target that follows padding or a ret. Set-aside
     library sections stay data.
   - **Found on the way:** the Xbox linker marks `.rdata`, `.data` and `.data1` executable (Burnout 3 flags
     0x6/0x7), and code sections writable. `read_xbe` now decides "code" by section name; before, about 1,500 junk
     functions were made in data.
4. **Library set-aside** (`forks/xdklib.py`, a rewrite of `tools/libmatch.py`):
   - It reads the ar archives of the libraries in the XBE's version table, plus libcmt/libcpmt/libc/libcp, never
     `*ltcg.lib` (IL).
   - Each code section becomes a regex with relocated fields wildcarded, anchored on its longest fixed run.
   - The named XDK sections are excluded outright. `.text` functions matched at their start go into `xdk_<addr>`
     units, listed in `config/<v>/set_aside.json` (symbol -> reason).
   - The project reads that file as "set aside", the same status as hand-written assembly, so agents never get those
     functions.
5. **Project creation:**
   - `scratch_pe.write_project()` is now shared by PC and Xbox, and `functions.json` holds XBE file offsets
     (`delink.py`/`names.py` unchanged).
   - Default flags: `/nologo /c /O2 /G6 /GF /Gy /arch:SSE /W3 /D_XBOX`. No `/GL`, and no LTCG detection yet.
   - `read_data` dispatches on the manifest platform.
   - The fixture's end-to-end test (it skips without the tools) imports from an XISO. An agent's C for a helper
     (`call [__imp__KeQueryPerformanceCounter]; add eax,[global]; ret`) **matches** through objdiff.
6. **GUI and docs:**
   - `home.js` identifies XBEs (magic, title, keys) and Xbox discs (descriptor at 0x10000 or 0x18310000).
   - The agent guide `xbox.md` covers the XDK, kernel thunk/`__imp__` names, VC 7.1 `/arch:SSE` idioms,
     set-aside, and signs of LTCG ("note and release").
   - `PLATFORM_GUIDES["xbox"] = ["x86", "xbox", "cpp"]`.
   - The ROADMAP has an Xbox column: start, objdiff judge and XDK set-aside ✓; drafts/twins/permuter/rooms "as PC
     (untested)"; autopilot, asm set-aside and export —; a new LTCG row —.
   - The GUI was checked with `node --check` only, not clicked through in a browser.

## End to end on Burnout 3 (local, throwaway DECOMP_HOME; nothing from the game in the fork)

| Measure | Result |
|---|---|
| Import time | 153 s (Ghidra about 100 s, then the first build of 981 units) |
| Library sections set aside outright | D3D, DOLBY, DSOUND, WMADEC, XGRPH, XMV, XNET, XONLINE, XPP |
| Functions in .text | 6,803 |
| Set aside by library match in .text | 882, all past 0x1CF05E (CRT/XAPI), in 168 `xdk_` units |
| Game range 0x11000-0x1CF05E | 4,045 functions (Ghidra alone 3,761; this repo's vetted list has 4,269, so 95%) |
| Rest of .text past 0x1CF05E, not set aside | 1,876: mostly RenderWare (Criterion middleware, not XDK), plus library code the matcher misses |
| Build | `ninja prepare` and `objdiff.json` (981 units) work, through the pinned `wibo-xbox` |
| Trivial leaves written in C and judged | `ret` as `void f(void){}`, `mov eax,[D]; ret` as `return D_x;`, `xor eax,eax; ret` as `return 0;`: all **MATCH** |

## Installed (WSL Ubuntu, user level)

- Temurin JDK 21.0.12.1 at `~/opt/jdk-21`, not on the login PATH.
- decompdecomp toolchains in `~/.local/share/decompnet/toolchains`: ghidra 12.1.4, objdiff-cli 3.8.2, wibo 1.2.0,
  wibo-xbox, the `msvc` pack (proprietary licence accepted in the install call), and `xdk` (a manifest pointing at
  this repo's `sdk/xdk5849/XDK/xbox`).

## What's left

- **Phase 2, the LTCG mode:** Burnout 3's game code won't match with plain compiles beyond trivial leaves.
- **Function finding:**
  - 224 vetted game functions are missing or merged into a neighbour;
  - there's no false-start check;
  - functions reached only through vtables rely on `analyse()`'s gap filling.

  This repo's vetted start list and `tools/falsestarts.py` are the model.
- **Library matching:** only a function whose start matches is marked. Merged extents aren't split, and tiny CRT
  helpers (anchor ≥6 fixed bytes, size ≥16) stay open. RenderWare isn't set aside, which would need a middleware
  signature mechanism.
- **GUI:** the folder prompt is a plain `prompt()`, Windows-native path translation is missing, and it hasn't been
  tried in a browser.
- **Untested on Xbox:** Ghidra drafts, twins, the permuter and rooms.
