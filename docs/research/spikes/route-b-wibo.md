# Spike: can wibo 1.2.0 run the XDK 5849 toolchain (CL 13.10.3077, Link 7.10.3077) on Linux?

Route B spike 1 of 3 (plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md), Phase 1 item 5). Date 2026-10-18.
Host: Windows 11, WSL2 Ubuntu (kernel 6.18.54.1-microsoft-standard-WSL2). wibo 1.2.0 x86_64, sha256
13f86a2d618f0dbe67179d349625345eabf9b46450295cb4c904e49f6aff85af (verified before first run).
Scratch (untracked): `~/spike_wibo` (Ubuntu: bin/, vc71/ copy of the XDK vc71 dir, out/) and `build/spike_wibo/`
(Windows: scripts, native and wibo outputs, the shims).

## Verdict: works with caveats

Compiles (with and without /GL) work under wibo unmodified. The linker does NOT run unmodified: wibo 1.2.0 lacks two
things Link.Exe needs. Both can be worked around WITHOUT patching wibo:

1. `kernel32!lstrcmpiA` is not implemented, so `Link.Exe` aborts at the first call, even for a plain non-LTCG link.
2. `/LTCG` links fail when Link.Exe delay-loads `OLEAUT32.dll` (wibo has no such module).

With a patched copy of Link.Exe plus two tiny shim DLLs (below), a `/GL` compile + `/LTCG` link of the project's
real harness case (aituning) produced a DLL whose `.text`, `.data` and `.reloc` are **byte-identical** to the native
Windows build. Only the build timestamps differ (Test 3). The .obj files differ only in embedded absolute paths.

## Test 0: smoke

- `wibo vc71/CL.Exe /?` prints the normal help.
- Paths: a Unix absolute path as a source argument (`/mnt/c/.../x.c`) is parsed by cl as an option (`D4002 :
  ignoring unknown option '/mnt/c/...'`, `D2003 : missing source filename`). Use `Z:/mnt/c/...` (wibo maps Z: to the
  Linux root) or relative paths. `/Fo...`, `/I...` and `/OUT:` accept Linux paths fine.
- INCLUDE and LIB must be Windows-style paths, e.g. `INCLUDE='Z:\mnt\c\...\XDK\xbox\include'`. Without it:
  `fatal error C1083: Cannot open include file: 'xmmintrin.h'`.

## Test 1: compile without /GL (`/c /O2 /G6 /GF /Gy /arch:SSE`), two tiny TUs

- wibo: rc=0, 0.6-0.9 s each; native `python tools/xdk.py cl`: rc=0.
- The .obj sizes differ (native 1124 vs wibo 1036). Every difference traces to embedded absolute paths: `.debug$S`
  holds the full `-Fo` output path, and the `.file` symbol holds the source path as given. Section layout and code
  are the same. The linked output below is the decisive check.

## Test 2: `/GL` compile, `/LTCG` link of a small DLL

- The `/GL` compile under wibo works: rc=0, 0.5-0.9 s. The obj carries `.cil$*` sections, plus `-compiler:<path>\c2.dll`
  and `-Fo<path>` in `.drectve`/`.cil$ex`. These paths are the only object-level difference. The linker finds c2.dll
  through the `-compiler:` path in the obj.
- Link (`/nologo /DLL /NOENTRY /NODEFAULTLIB /OPT:REF /LTCG /MAP /OUT`) with stock Link.Exe **fails** (Failures,
  below). With the workarounds: rc=0, `Generating code` / `Finished generating code` (c2.dll runs inside the linker
  under wibo).
- Compared to native (same flags), the 3072-byte DLLs have identical `.text`, `.data` and `.reloc`. 4 bytes differ in
  the whole file, all timestamps (PE header 0xc8/0xd8, debug-directory timestamp in `.rdata`).

## Test 3: real harness build (src/ai/aituning.cpp + harness/ai/aituning.drv.cpp + harness/ai/aituning.valuedb.cpp)

- Commands: reproduced from tools/harness.py (`compile_obj`, `build_support`, `link_dll`).
- Compile: flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`, plus `/D_XBOX /DNDEBUG /I<repo>/include /I<repo>/harness`.
- support.lib: the 16 CRT stub objects, compiled `/O1` and bound with Lib.Exe.
- Link: `link /nologo /DLL /NOENTRY /NODEFAULTLIB /OPT:REF /LTCG /MAP /OUT:case.dll case.obj case1.obj case2.obj
  support.lib`.
- All compiles, Lib.Exe and the /LTCG link succeed under wibo. Lib.Exe execs `Link.Exe /lib` from its own
  directory, so the patched Link.Exe must be installed under that name.
- DLL compare (86016 bytes each): `.text`, `.data` and `.reloc` are identical; 4 bytes differ in the whole file, all
  timestamps. Re-linking the same objs under wibo twice also differs at the same header offset: it's the link
  timestamp, not codegen.
- Not tested: running tools/harness.py itself against wibo (it would need an exe-path abstraction in tools/xdk.py),
  the HARNESS-LINK `/d2:` flags, and diffing the map file.

## Test 4: timing (host busy with other agents and Defender; native numbers are noisy)

| step | wibo (WSL2, sources on /mnt/c) | native Windows |
|---|---|---|
| tiny cl compile | 0.5-0.9 s | 1.4-5.1 s |
| aituning.cpp /GL compile, 5 runs | 1.69-2.09 s | 1.91-3.18 s (mostly 2.7-2.8) |
| aituning /LTCG link, 5 runs | 0.042-0.052 s | 0.24-0.25 s, but 2.6-2.9 s on 3 of 5 runs |
| support.lib (16 cl /O1 + lib) | 11.3-17.6 s | 88 s on the first native run (cold) |

wibo is not slower than native here. Process start-up on Windows (Defender scanning CL.exe/c1xx/c2) dominates.
Sources on Linux ext4 instead of /mnt/c (9p) would probably speed the compiles further.

## Failures, exact text

1. `wibo: call reached missing import lstrcmpiA from kernel32`, then `Aborted` (rc 134), on any Link.Exe run,
   including `/DLL /NOENTRY` of plain objs. Also hit through Lib.Exe (it execs Link.exe), which left an empty
   `support.lib`.
2. A `/LTCG` link with the lstrcmpiA workaround in place exits rc=126. `WIBO_DEBUG=1` shows `LoadLibraryA(OLEAUT32.dll)`
   -> `module not found on disk` -> `GetLastError() -> 126` -> `RaiseException(0xc06d007e, ...)` (delay-load failure).
   Link.Exe's delay-load table: imagehlp, mscoree, msdis140, ole32, **OLEAUT32.dll (ordinals 200, 2, 6)**, pogodb71,
   and more. Only OLEAUT32 was reached in the paths exercised (/LTCG).
3. A heuristic scan for imports absent from wibo flags more that haven't bitten yet (wibo aborts only at call time):
   - Link.Exe: `CopyFileA`, `ExpandEnvironmentStringsA`;
   - C1xx.Dll: `GetThreadLocale`, `LoadLibraryExA`, `CharNextA`, `OpenFileMappingA`, `FormatMessageW`;
   - CL.Exe: `OpenEventA`;
   - mspdb71.dll: `CopyFileA/W`, `DeviceIoControl`, `ExpandEnvironmentStringsA/W`;
   - mspdb60: `SearchPathA`.

   Expect trouble with `/Zi` PDBs (mspdb71) and with some error paths.

## Workarounds used (no wibo patch; files in build/spike_wibo/)

- `shim.c` -> `shim.dll`: a pure-code `lstrcmpiA` (ASCII case-insensitive; the real one is locale-aware).
  `patchlink.py` makes a copy of Link.Exe with a new import descriptor for `shim.dll!lstrcmpiA` in a new `.shim`
  section, and re-points the 38 `call/jmp [iat]` and `mov reg,[iat]` sites to the new IAT slot. Installed as
  `vc71/Link.Exe` so Lib.Exe finds it too.
  The patched Link.Exe is a modified Microsoft binary: never commit or distribute it; regenerate it from the user's
  own copy.
- `oleaut32shim.c` + `.def` -> `OLEAUT32.dll` in vc71/, exporting three ordinals:
  - 2 (SysAllocString, bump allocator);
  - 6 (SysFreeString, no-op);
  - 200 (a stub returning -1: the real function wasn't identified, and it was never called in these tests).

  Both shims were built with the XDK tools and are loaded by wibo as guest DLLs.

## What a proper fix needs (wibo side; a candidate upstream contribution)

- Implement `kernel32!lstrcmpiA` (and the lstrcmpA/lstrcmpiW family), `CopyFileA/W`, `ExpandEnvironmentStringsA/W`,
  `SearchPathA`, `OpenFileMappingA`, `OpenEventA`, `GetThreadLocale`, `LoadLibraryExA`, `CharNextA`, `FormatMessageW`.
- Either provide a minimal `OLEAUT32.dll` (SysAllocString, SysFreeString, ordinal 200) or make a missing delay-load of
  it non-fatal. Check which Link.Exe path calls them and for what first, since a stub might hide real work.
- With those, stock Link.Exe/Lib.Exe would run with only the Windows-style INCLUDE/LIB and `Z:` source path
  conventions.

## Remaining gaps before trusting it for matching

- Only one real TU (aituning, 3 objs) and one tiny DLL were compared. Run it across many TUs, including ones with
  `/d2:` link flags.
- Debug info (`/Zi`, PDB via mspdb71) is untested; the harness uses none.
- tools/harness.py is hard-wired to `xdk.run`. A wibo backend needs a wrapper that translates the source paths
  (`Z:` prefix), sets INCLUDE/LIB and installs the shims.
- The full XBE link (real XDK .lib files incl. d3d8ltcg.lib, large LTCG) is the real stress test; not attempted.
