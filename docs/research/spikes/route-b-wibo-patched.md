# Patched wibo: the stock XDK 5849 CL / Link / Lib on Linux (2026-10-18)

Follow-up to [route-b-wibo.md](route-b-wibo.md). **Verdict:** with four small patches to wibo 1.2.0, the stock
`CL.Exe`, `Link.Exe` and `Lib.Exe` (no patched Link.Exe, no shim DLLs) build the harness TUs. For all 9 TUs tried,
the linked DLLs are byte-identical to the native Windows build in `.text`, `.data` and `.reloc`.

## Where things are

- wibo source: WSL Ubuntu `~/wibo-src`, branch `xbox` from tag `1.2.0` (c1a7d47), four commits.
- Our decompdecomp fork, local branch `xbox`, nothing pushed:
  - `28e3451`: `packaging/wibo/{build.sh,README.md,patches/0001-0004}`;
  - `d31b9ea`: `.gitattributes` marking the patches `-text`, because a CRLF checkout on Windows breaks `git am`.
- Scratch (untracked): Ubuntu `~/spike_wibo2` (stock `vc71/` copy, `bin/wibo-base` unpatched, `bin/wibo-xbox`
  patched); Windows `build/wibo_patched/` (`verify.py`, `extra_checks.py`, `ordscan.py`, `results.json`, outputs).
- `build.sh` end to end (clone 1.2.0, `git am` the 4 patches, `release64` preset): about 3 minutes, sha256
  `a3dd4f391d003ea29f18ad3a1eb45cf1d3cbf9f1725791f433d0ff8852ac8ce0` (GCC build; a clang build differs).

## Building wibo

wibo's CMake needs libclang (its trampoline generator) and a linker that knows `--image-base` (LLD). The machine had
GCC 13 and GNU ld only. Without sudo, the agent installed:
- `pip install libclang==17.0.6` into `~/wibo-venv`, used with `-DLIBCLANG_LIBRARY=...`;
- `pip install ziglang`, plus a two-line `~/wibo-tools/bin/ld.lld` wrapper running `zig ld.lld` (LLD 22.1.8), used
  with `-DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld`.

wibo's own fixture tests (`ctest`) need `i686-w64-mingw32-gcc`, which isn't installed, so they weren't run.

## What the patches add

| API | How / shortcuts |
|---|---|
| `lstrcmpA/W`, `lstrcmpiA/W` (0002) | Byte-wise unsigned compare. `lstrcmpiA` folds ASCII only, and `lstrcmpiW` uses wibo's `wcharToLower`: not the locale word sort (commented in the source). |
| `OLEAUT32.dll` (0001) | A new built-in module, ordinals resolved by number. `SysAllocString` (2) makes a real BSTR from the guest heap, and `SysFreeString` (6) frees it. Ordinal 200 is **`GetErrorInfo`**: Link.Exe calls it from 3 sites on error paths. It is stubbed to `*pperrinfo = NULL; return S_FALSE` and was never reached. |
| `CopyFileA/W` | open/read/write loop; `O_EXCL` for `bFailIfExists`; keeps the source's mode and times. |
| `ExpandEnvironmentStringsA/W` | wibo's env lookup; an undefined `%VAR%` is left as is. |
| `SearchPathA` | `lpPath`, else exe dir, cwd, `PATH`; appends `lpExtension`; sets `lpFilePart`. No `SearchPathW`. |
| `OpenEventA` | wibo's object namespace, else `ERROR_FILE_NOT_FOUND`. |
| `OpenFileMappingA` | Always `ERROR_FILE_NOT_FOUND`, since wibo doesn't register named mappings (a shortcut). |
| `GetThreadLocale`, `LoadLibraryExA`, `CharNextA` | `GetUserDefaultLCID()`; `LoadLibraryA` ignoring flags; single-byte code page. |
| `FormatMessageW` | `FROM_SYSTEM` only (generic "Win32 error N."); anything else `ERROR_CALL_NOT_IMPLEMENTED`. |
| Fixed-address `MapViewOfFileEx` (0003) | A real wibo bug, found by the `d3d8ltcg.lib` links (below). |
| `rpcrt4!UuidCreate` (0004) | A random v4 GUID; mspdb71 needs it for `/Zi`. |

**Patch 0003:**
- `Link.Exe` finds a free range with `VirtualAlloc` + `VirtualFree`, then maps each input library there with
  `MapViewOfFileEx(base)`.
- wibo kept the freed range as a PROT_NONE placeholder, so `MAP_FIXED_NOREPLACE` always failed and the view was
  never recorded. The next probe could then return an address inside the 22 MB `d3d8ltcg.lib` view, which failed as
  `LNK1104: cannot open file 'TEMPFILE'`.
- The fix: `heap::reserveViewRangeAt` claims the range in wibo's mapping table (refusing overlaps), then `MAP_FIXED`,
  and the view is tracked and released like any other.

`DeviceIoControl` (flagged for mspdb71) isn't implemented; nothing reached it.

## Verification

- Flags: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`, `/LTCG` link.
- Native: `harness.compile_obj/build_support/link_dll` through `xdk.run`.
- wibo: the same functions with `xdk.run` replaced by `wsl.exe --exec env INCLUDE/LIB wibo-xbox vc71/<Tool>.Exe`,
  drive paths rewritten to `Z:/mnt/c/...`, stock tools.
- Each side built its own `support.lib`, back to back from the same tree.

| TU | cases | note | .text/.data/.reloc | whole-file diff | map diff |
|---|---|---|---|---|---|
| ai/aituning | 3 | the spike's Test 3 | equal | 2 bytes | timestamp only |
| app/paddriving | 3 | small | equal | 2 bytes | timestamp only |
| render/createshape | 5 | HARNESS-LINK d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED /d2:"-inlT56 -inlfcsw20" | equal (.XBLD, D3D equal too) | 2 bytes | timestamp only |
| net/sessionresults | 3 | 24 KB source | equal | 2 bytes | timestamp only |
| render/graphicsmgr | 7 | HARNESS-LINK d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED | equal (.XBLD, D3D equal too) | 2 bytes | timestamp only |
| ai/b3aicar | 5 | HARNESS-LINK /d2:"-inlT56 -inlfcsw20" | equal | 2 bytes | timestamp only |
| cg1/online/netpeers | 4 | 66 KB | equal | 2 bytes | timestamp only |
| render/viewrender | 12 | HARNESS-LINK xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED | equal | 2 bytes | timestamp only |
| audio/trafficaudio | 14 | 152 KB, the largest | equal | 4 bytes | timestamp only |

- The differing bytes are the PE header link timestamp and the debug-directory timestamp; the sizes are the same on
  every pair.
- Lib.Exe: `support.lib` is built by stock Lib.Exe, which runs the stock Link.Exe `/lib` under wibo. Same members and
  layout as native. Member bytes differ only in embedded object paths, which doesn't matter for matching.
- Timings aren't a fair comparison: the wibo column includes a `wsl.exe` start per tool run (about 0.3 s, a dozen per
  TU), and the sources were read over 9p. Link times are comparable: about 1.2 s either way with the 22 MB
  d3d8ltcg.lib.

## `/Zi` (smoke test only)

- `cl /Zi` and `link /DEBUG /PDB` of a small TU run after patch 0004; the PDBs weren't compared with native.
- With absolute `Z:/mnt/c/...` paths, `cl /Zi` fails with C1033, because mspdb canonicalises the path to
  `z:\users\...` (dropping `mnt\c`). Relative paths work.

## Still untested

- The full XBE link (all game objects plus the real XDK libs, large LTCG): peak memory and time under wibo unknown.
- PDB contents; the absolute-path `/Zi` case; `DeviceIoControl`.
- wibo's own test suite (needs mingw).
- Patch 0004 was added after the 9-TU run; it was only smoke-tested with `/Zi`.

## Usage notes

- Pass sources as `Z:/...` or relative paths: `cl` parses a `/mnt/...` path as an option.
- Set INCLUDE and LIB as Windows-style `Z:\...` paths.
- A harness backend needs this translation; `build/wibo_patched/verify.py` has a working one in about 25 lines.

## Shipping the binary (open decision)

1. Build at install from the patch series (`build.sh`). Reproducible, nothing to host, but it needs cmake, ninja,
   libclang and LLD on the user's machine, and about 3 minutes.
2. A release asset on the fork, built by CI from the same series and pinned with a sha256 in `toolchains.toml` like
   the other tools. Simplest for users. wibo is MIT, and no Microsoft files are involved.
3. Hybrid: pin the release asset, and keep `build.sh` as the audited recipe and fallback.

Either way, the XDK itself stays user-supplied; only wibo is shipped.
