# Route B Phase 1a: XBE reader, kernel imports, disc images, fixture (2026-10-18)

Work in our decompdecomp fork (`C:/Users/user/Projects/decompdecomp`, local branch `xbox` from upstream
`c1c45c4`; nothing pushed). Commit `0f06053`. Plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md), Phase 1
items 1-3 and 11.

## What was built

| File | What it does |
|---|---|
| `src/decompnet/forks/scratch_xbe.py` | `is_xbe(head)`, `is_xbox(path)` (XBE or disc), `read_xbe(data) -> XBE`, `xdk_build()`, `guess_compiler()`, `program_bytes(path)` (an XBE, or `default.xbe` from a disc), `game_info(path)`, and `create()`/`tool_args()`, which refuse with `NOT_YET` for now. |
| `src/decompnet/forks/xboxkrnl.py` | The xboxkrnl.exe export table by ordinal (371 exports, ordinals 1-378), `name(ordinal)`, `import_symbol(ordinal)`. Source: nxdk `lib/xboxkrnl/xboxkrnl.exe.def` (CC0), transcribed with its decorations and `DATA` marks. Ordinals 367-373 are absent: no retail kernel exports them. |
| `src/decompnet/forks/xdvdfs.py` | XDVDFS: `layout()` ("xiso" / "redump" / None), `is_xbox_disc()`, `entries()`, `read_file()`. It reads only the sectors it needs. |
| `projects/demo-xbe/build.py` | Builds "Demo Xbox" byte by byte (an XBE, an XISO, and a Redump-layout image with `--redump`). No Microsoft code, no game bytes. |
| `tests/test_xbe.py` | 12 tests (below). |
| Hooks | `app/engine/importing.py` `_community_layout` recognises an XBE or an Xbox disc, including uploaded bytes. `app/forkengine.py` `create_scratch` picks `scratch_xbe`. `forks/project.py` `tool_args` maps `"xbox"`. `app/engine/common.py` sets `PLATFORM_STATUS["xbox"] = "beta"`. `forks/catalog.py` and `app/tools.py` already knew "xbox". |

The tests:
- telling an XBE from a PE;
- header, sections, entry point and kernel thunk decoded with the retail and with the debug keys;
- an entry point no key decodes is refused, with the field named;
- library versions and the XDK-to-compiler guess (5849 -> 7.1; an unknown XDK says so);
- kernel thunk slots named (`KeQueryPerformanceCounter`, `NtClose`);
- `scratch_pe.analyse()` on the fixture with a hand-made Ghidra list gives the right REL32 (call, tail jmp) and
  DIR32 relocations (a global as a displacement and as an immediate, kernel slots as `__imp__NtClose`);
- unlisted code becomes its own function;
- `default.xbe` and a nested file read out of an XISO and a Redump image;
- the importer reaches `scratch_xbe` and refuses cleanly, leaving no project folder behind.

Full suite (WSL Ubuntu): 163 passed, 166 skipped (tools not installed), 0 failed. Ruff is clean.

## Design choices

- **XBE onto scratch_pe's shape.** `XBE` subclasses `scratch_pe.PE`, so `analyse()`, `units()` and the template's
  `delink.py` take it unchanged.
  - `image_base` is the XBE base, and `image_size` comes from the header, so `contains()` covers the loaded image.
  - Sections come from the 56-byte XBE section headers (executable flag 0x4).
  - Extra fields: keys, kernel_thunk, title_id, title, region, libraries.
- **Key detection:** each key pair is tried. The pair under which the entry point lands in an executable section
  and the kernel thunk lands in a section wins. The prototype-kit key pair isn't included (no verified values).
- **Kernel naming:** `pe.imports[slot] = "NtClose"`, so scratch_pe's `__imp__{name}` gives `__imp__NtClose`, exactly
  like a Windows import. Unknown ordinals become `xboxkrnl_<n>`.
  - `import_symbol()` also gives the decorated forms XDK-built code references (`__imp__NtClose@4`,
    `__imp_@KfRaiseIrql@4`, `__imp__KeTickCount`), for when objdiff pairing needs them.
  - The thunk walk stops at the zero word, at a word without the ordinal bit, or after 1024 slots.
- **Compiler:** `xdk_build()` takes XAPILIB's build (every game links it). `XDK_COMPILERS = {5849: "7.1"}` only;
  unknown builds return None with a reason instead of a guess.
- **Discs:** only the two original-Xbox layouts (XISO at 0, Redump at 0x18300000); the XGD2/XGD3 offsets are Xbox
  360. The directory tree is walked whole (bounded) rather than name-searched, because some mastering tools break
  the order.

## Next (Phase 1b)

1. **XDK in Setup:** the `[msvc]` pack's 7.1 is the compiler (spike [route-b-vc71.md](route-b-vc71.md)); the user's
   XDK folder supplies `include/` and `lib/` through a "local, user-supplied" toolchain kind.
2. **Ghidra loading XBEs:** pin ghidra-xbe, or load each section as raw bytes at its VA through `forks/ghidra.py`'s
   import options and seed the entry point.
3. **Library set-aside:** exclude the named XDK sections outright; match CRT/XAPI in `.text` against the user's XDK
   `.lib` files.
4. **Project creation:**
   - `functions.json` with XBE offsets, the template, and a manifest with `platform: "xbox"`;
   - `read_data` dispatching on platform (`scratch_pe.read_data` calls `read_pe` directly);
   - the GUI's client-side file identification (`app/static/js/home.js`);
   - the guide and the ROADMAP column.
5. **Padding:** `analyse()` absorbs only 0x90 (VC6) into a function's extent. VC 7.1 pads with 0xCC, so each fixture
   function becomes its own unit. PC 7.1 games have the same issue.

## What got in the way

- `read_pe` is called directly by `scratch_pe.read_data` and `create`, so reusing them means dispatching on platform
  rather than relying on the subclass.
- Platform detection lives in three places (`_community_layout`, `create_scratch`, `project.tool_args`), plus the
  GUI's own detection, which wasn't touched.
- `_community_layout` reads only the first 4 KiB. XDVDFS needs the descriptor at 0x10000 (or 0x18310000), so it now
  also asks xdvdfs with the path or bytes.
- The Redump test writes a 388 MB sparse file. That's sparse on ext4/tmpfs but a real write on NTFS/drvfs.
- WSL: `wsl.exe -- bash -lc '...'` expands `$VAR`s on the Windows side, so uv has to be called by its full path
  (`~/.local/bin/uv`).
