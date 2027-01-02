# PC port: plan and census

Plan and work log of PLAN.md Phase 6: a native PC build from the matched source. Started 2026-11-23; the game is playable since then
([../../port/README.md](../../port/README.md)). The matching build stays the reference; port code lives in `port/` and never changes the XBE build.

Sections say on which day they were written. Notes like "NONMATCHING" or "a draft bug" are from before every function matched. A name that is not in the
source any more (`C_vt_003AC0C8`, `Func_61FC0`) can be looked up in `config/class_renames.csv` and `config/name_renames.csv`, or by its address in
`config/symbols.csv`.

## Decisions (2026-11-23)

| Question | Decision | Why |
|---|---|---|
| When to start | Now, in parallel with matching | The platform layer does not depend on match status. Switching the main effort waits for 100% decompiled coverage plus an all-C build that passes the xemu race smoke. |
| Graphics API | Cross-platform: an internal backend interface, **Vulkan** first, D3D12 later | Vulkan runs natively on Windows too; the work is the Xbox-D3D translation layer, which is the same for both backends |
| Shader language | **HLSL**, compiled with DXC to SPIR-V (Vulkan) and DXIL (D3D12) | One translator output for both backends |
| Platform layer | **SDL3** (window, input, audio output, files, threads) | Portable from day one |
| Pointer size | 32-bit x86 Windows first; **released as 64-bit since 2027-01-01** | Asset loaders read files in place and turn stored 32-bit offsets into pointers (`FixupInline` in `src/render/graphicsmgr.cpp`, the `.bgv` / `streamed.dat` tables). The 64-bit build keeps the game's pointers at 4 bytes and its memory in the low 4 GB (`port/x64/README.md`), so the types stay as they are. |
| CPU baseline (2026-11-24) | **`/arch:AVX`** for the whole port build (user accepted) | The matched code reads float[4] / colour data through aligned `CVec4` loads that VC 7.1's frames lined up and the port's do not; VEX encodings take unaligned memory operands, so compiler-generated SSE no longer faults. Needs an AVX CPU (2011+); hand-written legacy-SSE `__asm` in src/ stays emulated by port/platform/sseemu.cpp (Race section). |
| Resolution / widescreen (2026-11-25) | Render targets scaled **inside the backend** (default 2x when played, 1x scripted); widescreen = the Xbox's own anamorphic mode via XGetVideoFlags | The game and port/xd3d keep their native sizes, so no game code or Xbox-emulation code changes; the 2D squeezed to 4:3 (or the HUD at the 16:9 edges) on the CPU per draw since agent 18 ("HUD and menus at 4:3 in widescreen") |
| RenderWare | Decompile it as plain readable C, port build only | Not in the matching scope (the XBE build keeps the extracted code), so no matching constraints. librw would replace the scene graph the game does not use and has no audio. |

Prior art to study: UnleashedRecomp (Xbox 360 recompilation; console shaders translated to HLSL, D3D12 + Vulkan
through RT64's "plume" render interface; to verify), xemu's NV2A vertex-program and register-combiner
decoders (`hw/xbox/nv2a/`), SDL3's GPU API as a smaller alternative to a custom interface.

## Census (`tools/portcensus.py`, 2026-11-23)

From the Ghidra export in `build/map/` (no compile, ~2 s). Reports in `build/reports/portcensus_*.tsv`.
Roots: every game function (`0x11000`-`0x1CF05E`). The upper bound also follows address-taken functions and
function pointers in data objects the reached code reads; `--calls-only` gives the lower bound.

### RenderWare (`0x1D7030`-`0x20F9AE`, plus the `0x24D5A0` straggler)

| Part | Functions reached (calls only / with tables) of total | Bytes reached of total |
|---|---|---|
| Graphics core + Xbox driver, `0x1D7030`-`0x1F5000` | 85 / 470 of 590 | 8 KB / 84 KB of 115 KB |
| **RenderWare Audio**, `0x1F5000`-`0x20F9AE` | 173 / 763 of 773 | 19 KB / 101 KB of 102 KB |
| Straggler (plugin-stream registration) | 1 / 10 of 10 | 1.3 KB |

- **About half the RenderWare block is RenderWare Audio**, not graphics: `RwSound*`, `RwStream*`, `RwDsp*`,
  `RwVoice*`, the listener and 3D-sound code, and the DirectSound/XACT layer at `0x209FF0`-`0x20D0AB`. Almost all
  of it is reached. The `.RWS` files on the disc are its audio streams (crash sounds, music), `.awd`/`.hwd`/`.lwd`
  its wave dictionaries.
- **The game barely uses the graphics scene graph.** `src/` has no `RpWorld`, `RpClump`, `RpAtomic`, `RpGeometry`,
  skin or animation calls. It uses engine set-up (`RwEngineInit/Open/Start`), cameras, rasters (render targets),
  frames and matrices, the `RwXb*` render-state cache (`RwXbSetRenderState` ~310 call sites, `RwXbSetStageState`
  ~170, `RwXbSetPixelShader`, `RwXbSetVertexShader`, `RwXbDrawWithState`) and the two `.txd` texture dictionaries.
  The table-reached 470 functions are mostly what `RwEngineInit` attaches (plugins, pipelines, the driver's
  function table); the real port set is between 85 and 470.
- The linker already dropped unreferenced code (`/OPT:REF`), so "reachable" never shrinks the block much; a smaller
  port set comes from replacing whole modules the game reaches only through engine start-up.
- Source-file attribution failed: the 67 rcsid strings have no code references and the `.rdata`-neighbour heuristic
  placed only 95 of 1,373 functions. The Xbox pipeline files `world/pipe/p2/xbox/xbvtxfmt.c` / `xbpipe.c`,
  `driver/common/palquant.c` and `driver/xbox/xbrendst.c` were placed.

### Libraries called directly (game + reached RenderWare)

376 functions: D3D 60, DSOUND 47 (DirectSound streams and buffers, XACT engine listener calls, `DownloadEffectsImage`
for `dsstdfx.bin`), XNET 14, XPP 6, XMV 5, WMADEC 3, XGRPH 3, XONLINE 1, and 237 in `.text` (CRT, XAPI file /
thread / save-game calls, xgraphics maths, and the EA online SDK: `Lobby*`, `Buddy*`, `RankQuery*`, `Voip*`, `NetConn*`).

D3D called directly, top: `SetPalette` 54 callers, `SetVertexShaderConstant4/1` 44, `SetStreamSource` 19,
`SetPixelShaderConstant` 13, `SetRenderTarget` 12, `Resource_Release` 12, `Clear` 9, `SetScissors`, `SetTransform`,
`SetViewport`, shader creation, visibility tests, `SetTileNoWait`, `SetScreenSpaceOffset`, `SetRenderTargetFast`.
On top of those, the game expands d3d8 inlines (it is LTCG with `d3d8ltcg.lib`): 36 D3D data objects are read
directly (`g_pD3DDevice` 28 functions, `D3D__DirtyFlags` 11, push-buffer state), and `src/` writes raw NV2A methods
through `D3DDevice_BeginPush` (`sparkpool.cpp`), immediate-mode `SetVertexData*` / `Begin` / `End`.

### Assets

| Files | Count | What | Port work |
|---|---|---|---|
| `.bgv`, `.btv`, `streamed.dat`, `.bgd` | 67 + 40 + 36, one `streamed.dat` per track variant | Criterion's own vehicle, traffic, track-stream and game-data formats; GPU resources loaded in place and registered (`D3DResource_Register`) | Unswizzle textures, convert vertex formats at load; 32-bit pointer fix-ups |
| `.txd` | 2 (`Frontend.txd`, `Global.txd`) | RenderWare texture dictionaries (Xbox platform) | Xbox texture native reader |
| `.RWS`, `.awd`, `.hwd`, `.lwd` | 111 + 40 + 67 + 67 | RenderWare Audio streams and wave dictionaries | Xbox ADPCM decode |
| `.xwb` | 33 | XACT wave banks (DJ voice, EA Trax) | XACT bank reader |
| `.xmv` | 109 | XMV video | Decoder (WMV-family) or pre-converted video |
| `dsstdfx.bin` | 1 | Xbox audio DSP effects image | Reimplement the effects used (reverb) |

## Port build (`tools/portbuild.py`, 2026-11-23)

```sh
python tools/portbuild.py [--jobs 10] [--link] [filter ..]   # ~1 min compile, ~2 min with --link
```

- **Separate code path (user rule, 2026-11-23).** `src/` and `include/` compile exactly as they are; there is no port
  define for them to switch on. Port code lives under `port/`: shim headers in `port/include/` now, later
  `port/xd3d/`, `port/platform/`, `port/audio/`, `port/rw/`. A matched TU that cannot build for the PC unchanged gets
  a whole-file replacement at `port/src/<same path>`, which the tool compiles instead.
  **Name (2026-11-25):** the port is **deburn3**: build/port/deburn3.exe (+ .map), deburn3.ini, log prefix
  `deburn3:`, window title "deburn3" (tools/portrename.py did the bulk rename; numbered agent exes and older notes
  below still say b3port). An old b3port.ini is read once when deburn3.ini does not exist yet.
  **Partial overrides (2026-11-25):** an override whose text names `PORT_ORIGINAL_TU` gets the src/ TU (transformed
  as usual, as `build/port/xsrc/<tu>.orig.cpp`) through `#include PORT_ORIGINAL_TU`, so it can replace one function
  without copying the file: rename the original with a function-like macro around the include
  (`#define F(a, b) F_Xbox(a, b)`), declare the real name first with a parenthesised declarator (`void (F)(..);`, not
  a macro call) so address-takes like `draw = F` keep it, then define `void (F)(..)` after `#undef F`. Its first
  user (crashtallysprites.cpp, a larger text buffer) is gone since 2026-12-29: src/ has the game's `buf[10]` now, not a
  wrong `buf[4]`. An override must stand at the path of the src/ file that holds the function: when a function moves to
  another file, move the override too (portbuild says nothing about one whose src/ file is gone or no longer has it).
- **No-asm configuration (2026-11-26):** `--noasm` builds the port with every inline-asm site replaced by C
  (tools/portnoasm.py transforms; build/port/obj_noasm/), see "No-asm build (agent 40)" below.
- **Compiler:** Visual Studio 2022's x86 `cl.exe` (14.44) through vswhere; `/std:c++14 /permissive /Zc:forScope-
  /Zc:wchar_t- /arch:AVX /O1 /Oy-` (AVX since agent 6: unaligned VEX operands, see "Race"; /Oy- for the crash
  report's frame chain), linked /OPT:NOICF. `/Zc:wchar_t-` matters: VC 7.1 had `wchar_t` as `unsigned short` (`UTF16`).
- **Shims (`port/include/`):** our own declarations of the XDK names the game uses, with the Xbox values and
  layouts (game classes embed `XINPUT_STATE`, `DSMIXBINS`, `XNADDR`, `D3DTexture` at fixed offsets, and game tables
  hold raw render-state values). Never XDK headers; the XDK was read only to check values and layouts. Learned:
  the game's headers test the XDK guard `_D3D8_H_`; the XDK's D3D / XAPI / XG functions are `extern "C"`;
  `D3DPOOL` is a `DWORD`; winbase.h's `GetFreeSpace` macro collides with `CAvoidance::GetFreeSpace` (undefined in
  the xtl.h shim); the XDK's xtl.h reaches `<math.h>`.
- **Mechanical transform:** `extern inline` (esc514's game-COMDAT idiom, 31 TUs) becomes a plain definition in a
  copy under `build/port/xsrc/` (`#line` keeps diagnostics on the original). VS 2022's front end ICEs (C1001) on it in
  9 TUs, and plain `inline` would not emit the out-of-line copy other TUs call.
- **Result:** all 523 `src/` TUs compile. The link (`--link`, `build/reports/portlink.tsv`) has 3,111 unresolved
  symbols and no duplicate definitions:

  | Owner | Symbols | What |
  |---|---|---|
  | game + other data | ~2,520 | Globals the matching builds get from data stand-ins (`tools/datadefs.py`) |
  | game functions | ~170 | Not decompiled yet, or declared in a header and defined nowhere in `src/` |
  | Xbox API | ~112 | D3D, XAPI, DirectSound, XMV, XInput: `port/xd3d`, `port/platform`, `port/audio` |
  | EA online SDK | ~140 | Lobby / Buddy / Rank / Voip / Tag: stub offline |
  | RenderWare | ~90 | graphics and audio: `src/renderware/` as it is (section "RenderWare from the original source") |

  C symbols without `@N` cannot be told apart as functions or data from the name (column "c").

### Port data and the first executable (2026-11-23)

`python tools/portbuild.py --data` = compile, link, generate data, link again, generate traps, link a third time
-> `build/port/b3port.exe`.

- **Definitions** (`tools/portdata.py`): `datadefs.py`'s `standin()` (the ltcgfull data stand-ins) run on the port
  link's log without the LTCG escape exports: 2,265 definitions in 327 generated TUs under `build/port/data/`
  (never committed). A TU that fails on a type its header only forward-declares gets the defining header and is
  retried; 5 still fail (`CBoostEffectView`, `CMatrix`, `SBlurTune`, `MvpRacerId`, a template in trafficmodels).
- **Data at its Xbox addresses** (`port/platform/xbedata.cpp`, 2026-11-23). The matched code declares some objects
  under several names (the lock records 0x3FA604..0x3FA69C, RenderWare's caches as `g_rsCount` / `g_rsValue`), so
  per-name storage split them (the first run crashed in `CGraphicsManager::Construct` on a lock another name had
  initialised). Now the exe is linked at base 0x10000 with `/FIXED`, and a 7.5 MB uninitialised section `.xbox`,
  which the linker places right after `.text`, reserves the Xbox range 0x2CC000..0x76C000 (the XDK library
  sections' data, `.rdata`, `.data`, `.bss`) inside the image. A run-time `VirtualAlloc` there fails: WOW64, the
  loader, heaps and stacks already occupy low memory. Every generated global with a known address in the range is an
  absolute symbol (`build/port/data/portdata_abs.asm`, MASM `EQU`; 2,440 on the first build), so all its names share
  the object and data-to-data pointers are valid as they are. Requirement: the port's `.text` must stay below
  0x2CC000 (about 2.7 MB); start-up checks it.
- **Start-up** (`.CRT$XCB`, before every C++ dynamic initialiser): the user's `default.xbe` (`$B3_XBE`, else
  `default.xbe` / `orig/default.xbe` in the working directory) is copied into the range at its own addresses; the
  DIR32 pointer slots in data (22,250, `config/port_pointers.csv`, made by `tools/portpointers.py`) that point at code are cleared (mostly the game's own
  vtables, which the port's constructors replace: 18,954), pointers to objects with port-side storage are
  redirected; then port-side definitions with an entry (`PORT_XBE_DATA`, section `.b3pd$m` between `$a`/`$z`
  markers; entries need external linkage, the compiler drops an unreferenced `static const`) are filled.
- **Rule for port code:** a port-side global that has an Xbox address (RenderWare's globals in `port/rw`) splits
  from the game's names for it if the port defines it. Declare it `extern` with its address comment instead and let
  the generator make it absolute (`tools/portdata.py` to be extended to read `port/` declarations).
- **Audit (agent 16, 2026-11-25):** `tools/portdatacheck.py` lists every game global that still has port-side
  storage and compares it with the XBE (+ .CRT$XCU) bytes; portbuild `--data` prints its summary line. File-scope
  statics with an address become references to the Xbox storage, and `port/gamegaps/data_alias.cpp` can give an
  address to a src definition or static that has none. Details in "Port data audit (agent 16)" below.
- **Traps:** whatever the second link still lacks is mapped with `/alternatename` onto generated traps: a function
  prints `b3port: TRAP: <name> is not ported yet` and aborts, a data symbol gets its own zeroed 64 KB block. 660
  function and 373 data traps on the first build. Each run's first trap is the next thing to port.
- **XAPI** (`port/platform/xapi.cpp`): `XPhysicalAlloc/Free`, the console settings (English / NA / NTSC / stereo),
  disk sizes, and the path-taking Win32 calls. `CreateFile`, `FindFirstFile`, `GetDiskFreeSpaceEx`,
  `CreateDirectory`, `DeleteFile` are mapped by `xkernel.h` macros onto `Port*` versions that map the Xbox drives:
  `D:` / relative = the disc (`$B3_DVD`, default `disc`), `T: U: X: Y: Z:` = `$B3_HDD/<drive>` (default `hdd`).
  Without this a game path like `d:\data\..` would reach the PC's own `D:` drive.
- **First run** (working directory `build/port/run/`): start-up, data fill and every C++ dynamic initialiser
  complete; the game's start-up runs to `RwEngineInit`, the first RenderWare call.
- **port/rw, first agent (2026-11-23; all but its audio replaced by the original source on 2026-12-29, section "RenderWare from the
  original source"; the file names below port/rw in older sections are history):** about 110 RenderWare functions as plain C++ (engine init / open / start,
  memory and free lists, plugin registry, errors, strings, file system, vectors, matrices, frames, cameras, rasters,
  texture dictionaries, the Xbox device driver), PowerPipe / Im3D / RpWorld replaced by attach-nothing modules, the
  driver's unported standard functions as named traps; `port/xd3d/headless.cpp` (device, resources with memory
  behind `Data`, state, shaders, immediate mode, push buffers; all state in one `XD3DState`). With the identity data
  model the run reaches `RwCameraSetNearClipPlane`.
- **Facts from it:** the game's RenderWare names in `src/render/graphicsmgr.cpp` are partly wrong (its `RwEngineOpen`
  is 0x1DD490, the driver's default-video-mode fill; the real `RwEngineOpen` is 0x1DB150; 0x1DD310 =
  `RwFrameSetStaticPluginsSize`, 0x1ED200 = `RpWorldPluginAttach`, 0x1DADC0 = `RwEngineClose`, 0x1DAE20 =
  `RwEngineTerm`); the game calls `RwEngineInit(NULL, 1, 0x4000)` (flag 1: no free lists); RwGlobals is 0x158 bytes
  in a 0x4000-byte engine block at 0x7592A0; core plugin IDs 0x401-0x412. Open items: Xbox resource `Data` holds a
  physical address and game code ORs 0x80000000 into it (the backend needs a policy); the 31 `g_ps3E..`
  `D3DPIXELSHADERDEF` objects; whether `relocs.csv` marks shader microcode words as pointers (the start-up fill
  would clear them).

### Second agent (2026-11-23): shared addresses, memory map, the next blockers

- Every RenderWare global with an Xbox address under `port/` is a single-line `extern` with its address comment
  (engine block 0x7592A0, registries, the RwXb caches now shared with `g_rsCount` / `g_rsValue` / `g_rsQueued` /
  `g_2dBoundTexture` / `g_blurSlot*`, device globals 0x7591E0, `D3D__pDevice` 0x35FB48, the D3D device block
  `D3D__DeviceContext` 0x35D6A0). 2,572 absolute symbols, 418 function and 70 data traps.
- ~36 more RenderWare functions (camera clip planes / view window / show raster / destroy, raster destroy / sub-raster,
  frame removal, `RwMatrixUpdate`, the render-state flush and draws, texture rasters with palettes and mip chains).
- **Xbox memory map emulated** (`port/platform/contiguous.cpp`): the game does `XPhysicalAlloc(..) & 0x7FFFFFFF`
  into a resource's `Data`, then `Data | 0x80000000` (graphicsmgr.cpp), `pBits | 0xF0000000` (viewrender.cpp),
  `& 0x0FFFFFFF` (moviectl.cpp). One 128 MB pagefile-backed section is mapped at 0x80000000 (the cached alias) and
  0xF0000000 (write-combined); a physical address is the offset into it; `XPhysicalAlloc` returns 0x8xxxxxxx as on
  the Xbox, and D3D / RenderWare resources keep a physical `Data`. Needs `/LARGEADDRESSAWARE` (portbuild links with
  it). This settles the physical-address policy.
- **Blockers found** (handed to the third agent with the designs decided): (1) the 18,954 code pointers in data are
  cleared, but vtables and callbacks need them (5,011 outside the XCU table: 1,870 point at src functions, 2,236 at
  game code not in src, 511 at RenderWare, 394 at CRT / XDK; matched code stores 104 `vtbl_XXXXXX` arrays directly)
  -> a generated XBE-address-to-port-function table, per-address traps for the rest; (2) the port never runs the
  13,958 `.CRT$XCU` initialisers (13,950 constant float expressions in 72 instruction shapes, 8 constructors:
  `g_netSession` 0xFC3D0, `g_game` 0x15790, `CWidgetMgr` 0x603A0, `CScreenMgr` 0x63B80, `CMenuFlow` 0x64230,
  `CVehicleAudioMgr` 0x134F80, `g_world` 0x1A9930, a `MakeUVRect` at 0x266790) -> evaluated at build time from the
  user's XBE into `build/`, replayed in table order at start-up; (3) globals `src/` defines at a known address get
  port storage -> a mechanical build-copy transform makes them address-commented externs (absolute).
- RenderWare facts: the engine is static (code addresses `[0x7592A0 + offset]`, no `RwEngineInstance` variable);
  `RwRasterShowRaster` swaps the resource arena lists first (0x1E1CD0); standard-function indices 5 RASTERDESTROY,
  12 RASTERSUBRASTER, 20 RASTERSHOWRASTER; RenderWare's render-state copy at 0x41AA70 (slot 0xB the current texture
  raster, 6 / 7 the vertex-alpha / texture-alpha blend flags).

### Third agent (2026-11-23): the game's frame loop runs

- **Code pointers in data** (`tools/portcode.py`, run by portbuild before the first link): the high-confidence DIR32
  code targets in data (1,127 targets / 2,414 slots outside the XCU table) bound to port functions through src
  `// FUNCTION:` annotations (`callsiteaudit.annotated()`) and port `// RW 0x<va>` / `// PORT 0x<va>` comments, names
  resolved with `dumpbin /symbols` of the built objects -> `build/port/data/portcode.asm` (`g_portCodeTable`, plus a
  `push va; call _PortCodeTrap` thunk per target without a port function) and `portcode_alt.cpp` (`/alternatename`
  from each bound symbol to its thunk, so a name the compiler did not emit still links). 751 src targets (1,870
  slots); traps: 12 game, 267 RenderWare, 97 other. **relocs.csv's 2,401 low-confidence code-valued data slots are
  not pointers** (shader microcode words in the `g_ps3E8288..` definitions, values like 0xA000D): start-up leaves
  them alone now (the first version zeroed them).
- **Vtable conventions:** the 157 XBE vtables src uses as absolute `vtbl_XXXXXX` arrays hold thiscall members,
  ICF-folded no-argument bodies (0x20CD0 `ret`, 0x29800) and 1-argument fastcalls (ECX = this: compatible). Three
  3-argument fastcall slots are not thiscall-compatible (0x3B1160 `Mvp_PlayerCarUpdate_117870`, 0x3B1188
  `Mvp_CrashParts_123000`, 0x3B11EC `PoolCarUpdate`): they need port wrappers if port code calls through those slots.
- **`.CRT$XCU`** (`tools/portxcu.py`): a capstone interpreter over the XBE's data with a write overlay (later
  initialisers read earlier results; numpy float32; SSE scalar and packed ops, cvtsi2ss, integer moves, the aligned
  stack frames). 13,958 initialisers: 13,950 evaluated into 16,326 writes (200 of them data addresses, translated at
  replay; no code pointers), 8 constructor markers, 0 unknown -> `build/port/data/portdata_xcu.cpp`.
  `port/platform/xcu.cpp` replays them in table order at the end of the `.CRT$XCB` fill and runs the 8 constructors
  through the port's compiled code (`ConstructRaceObj`, `MakeUVRect` into 0x54F800, placement-new of `CWidgetMgr`,
  `CScreenMgr`, `CMenuFlow`, `CVehicleAudioMgr`, `SEntityLayout`, `CNetSession`). Checked values: 640-30,
  480*0.125, chained 480-420, 1/640, 1/0.4, (640-355)*0.5, 0x54F46C = 2^-32. Caveat: the constructors run before the
  port's own C++ initialisers, so a src `const float` with a dynamic initialiser is still 0 for them.
- **src-defined addressed globals** (`addressed_globals()` in portbuild's `transformed()`): a file-scope, non-static,
  non-const definition with an address becomes `extern <spec> <ident><dims>;` in the build copy (multi-line braced
  initialisers and direct-init handled, line numbers kept); the names go to `build/port/xsrc/<tu>.addressed`, which
  portdata reads. 216 transformed (g_game, g_widgetMgr, g_screenMgr, g_menuFlow, g_vehicleAudioMgr ...), 2 skipped.
  Their constructors run only through the XCU replay.
- portdata: a hex-suffix address fallback (`g_ps3E8288`, `g_vsDecl387558`), restricted to the identity range: 2,882
  absolute symbols, 1 data trap left. RenderWare's free-list parameters are read from .data as in the original.
- **Trap loop:** VC's vector-constructor iterator (`port/platform/crtgame.cpp`); XInput with one neutral pad
  (`port/platform/xinput.cpp`, `$B3_PADS`); offline voice stub (`port/online/offline.cpp`); Xbox DirectSound streams completing packets on time (`port/audio/dsstream.cpp`); save games in U: folders, no
  soundtracks, `XLaunchNewImageA` exits (`port/platform/xsave.cpp`); frame hierarchy sync, `_rwMatrixMultiply`,
  `RwMatrixInvert`, the driver's camera begin / end update / clear / raster show (`port/rw/driver/xbox/xbcamera.cpp`);
  `wsprintfW`. The camera frustum sync 0x1D9130 is still a once-only warning (culling sees stale planes).
- **State:** start-up completes and the game's frame loop runs headless (~275 Swaps a second, 70 vertices a frame)
  with no trap, after reading `D:\Data\Global.txd` then `D:\Data\GlobalUs.bin`. Which screen it sits on is not known
  yet (boot state g_game+0x2E1F8 / +0x2E1E8). 308 function traps, 1 data trap.
- **Matched-source issues it found** (for the matching project, not fixed in the port): two objects are both named
  `g_boostCfgPath` (include/audio/vehicleaudiomgr.h at 0x3EC080 = the Misc.cfg path, src/audio/trafficaudio.cpp at
  0x3EC284 = the Boost.cfg path); the vtable-0x3A9AEC class has two src names (`C_vt_003A9AEC` declares the virtuals,
  `CChildGroup` has the bodies; `port/gamegaps/childgroup_alias.cpp` forwards them).
- RenderWare facts: the driver keeps the projection matrix at 0x3C0A90 and the current camera at 0x759280; the
  clear-flag table is at 0x36C7D0; the presentation interval at 0x41AB40.

## Renderer design (2026-11-23)

Three layers, so the API backend can change without touching the Xbox emulation:

1. **`port/xd3d/` — the Xbox D3D8 semantics.** Everything the game and RenderWare call (`port/include/xbox/xd3d8.h`):
   resources with Xbox headers and physical `Data` (the contiguous-memory map), render / texture-stage state, vertex
   and pixel shader handles, immediate mode (`Begin` / `SetVertexData*` / `End`), `DrawVertices*`, push buffers, render
   targets, tiles, palettes, visibility tests. It owns `XD3DState` (what `headless.cpp` has now) and turns draws into
   backend calls: it decides when state changes need a new pipeline, uploads dirty resources, and decodes the Xbox
   formats (unswizzle, palettes, `D3DFMT_*` to backend formats; DXT stays compressed as BC1-3).
2. **`port/gfx/gfx.h` — a small backend interface** (no Xbox types): textures (create, upload a mip, render
   target), buffers (vertex / index / constant, with a per-frame ring for immediate-mode and `DrawVerticesUP` data),
   pipelines from a hashed key (shader pair, vertex layout, blend / depth / stencil / cull / fill state, render target
   formats), samplers, `BeginFrame` / `SetRenderTarget` / `Clear` / `Draw` / `DrawIndexed` / `Present`. The headless
   backend implements it as no-ops (CI and smoke runs keep working without a GPU).
3. **`port/gfx/vulkan/` — the first real backend** (Vulkan 1.3, dynamic rendering, one queue, frames in flight 2).
   D3D12 later implements the same interface.

**Shaders:** both Xbox shader kinds become HLSL, compiled with DXC (Vulkan SDK) to SPIR-V at run time and cached on
disk by a hash of the source (`$B3_CACHE`, default `cache/` in the working directory):
- vertex shaders: the Xbox vertex-program microcode the game creates (`D3DDevice_CreateVertexShader` with a function)
  -> HLSL, one instruction per statement over the 192 constants (`c[-96..95]`), with the declaration
  (`pDeclaration`) giving the input layout; fixed-function (an FVF handle) -> HLSL generated from the transform /
  lighting / texgen state;
- pixel shaders: `D3DPIXELSHADERDEF` register combiners (8 stages + final combiner) -> HLSL; fixed-function texture
  stage state (`D3DTSS_COLOROP` ..) -> HLSL generated from the stage state.
xemu's NV2A vertex-program and register-combiner decoders (`hw/xbox/nv2a/`) are the reference for the semantics.

**Window and input:** SDL3 (window, Vulkan surface, gamepads and keyboard into the XInput shim), fetched by a script
into `build/port/deps/` (never committed). The game renders at 640x480; the backend scales to the window. (Since
agent 13 the backend renders at a multiple of that and can show the Xbox's anamorphic widescreen: "Internal resolution
and widescreen".)

**First visible goal:** the front end. Its screens are 2D (textured quads through RenderWare's Im2D and the game's
2D batches), so a clear, textured-quad pipeline, fixed-function texture stages and alpha blending should show them.

### Renderer agent (2026-11-24): the front end renders

- **Running it:** `python tools/portbuild.py --jobs 10 --data` (fetches the pinned deps first), then in `build/port/run/`
  with `B3_XBE` pointing at `default.xbe` and the disc extracted into `build/port/run/disc/` (~300 MB so far: `Data/*`,
  `Graphics/`, `pveh/`, `sound/`, `Tracks/{tlist.bin,_femain.rws,E_DJGEN.xwb,E_DJUS.xwb,_EATrax0/1.xwb}`,
  `Tracks/US/C5_V1/`, `ovid/movie.xwb`): `..\b3port.exe`. Keys: arrows, Enter = Start, Esc = Back, Z X C V = A B X Y,
  Space / Left Shift = triggers, Q / W = White / Black; SDL3 gamepads map directly. The Xbox pads present follow
  the host (2026-11-24): port 0 always (the keyboard), plus one port per connected gamepad, plugged and unplugged
  at run time (XGetDeviceChanges reports both), so local multiplayer works with two controllers; `B3_PADS=n` fixes
  ports 0..n-1 instead (scripted multiplayer runs). (Since agent 17 the keys, fullscreen, VSync, frame limiter,
  resolution, widescreen, volume and rumble are settings: b3port.ini and Driver Details > Settings > PC Settings,
  "PC settings" below; the environment variables still override them.) F11 toggles borderless fullscreen;
  `B3_FULLSCREEN=1` starts in it. Rumble
  (XInputSetState) drives the host gamepad's motors through SDL3, re-sent while held (`B3_RUMBLE=0` off; tried
  with an Xbox One controller on Windows, 64-bit build, 2027-01-02).
- **Run aids:** `B3_GFX=vulkan|d3d11|headless`, `B3_RES_SCALE` / `B3_RES_HEIGHT` / `B3_WIDESCREEN` (agent 13, "Internal
  resolution and widescreen"), `B3_SCREENSHOT=n[,m]` (writes `shot_<n>.png` and exits after the last),
  `B3_FRAMES=n`, `B3_INPUT=frame:[pad/]button[:frames],..` (scripted pads, also headless; `900:1/a` = pad 1),
  `B3_TESTSCRIPT=<file>` / `B3_EVENTS=1|2` / `B3_FRAMETIME=<csv>` (agent 41: event-anchored scene scripts, game
  event lines, per-present times; port/platform/testscript.cpp, docs/research/port-testing.md),
  `B3_INPUTLOG=1`,
  `B3_DRAWLOG=<frames>`, `B3_WATCH=va,..`, `B3_VSYNC=0`, `B3_VK_VALIDATION=1`, `B3_CACHE`, `B3_DXC`.
- **Deps** (`tools/portdeps.py`, pinned with SHA-256 in `tools/portdeps.lock`, into `build/port/deps/`): Vulkan-Headers
  and volk `vulkan-sdk-1.4.363.0`, DXC `v1.9.2609` (x64 `dxc.exe` run out of process), SDL `3.4.20` (`lib/x86`, delay-
  loaded so headless runs never load it and it loads after the 0x80000000 / 0xF0000000 map). Vulkan comes from the
  system's 32-bit `vulkan-1.dll` through SDL's loader into volk: no SDK, no import library.
- **`port/gfx/gfx.h`** (no Xbox types): textures (BGRA8, BC1-3, D16, D24S8, D32F; sampled / render target / depth /
  cube), `CreateShader(stage, HLSL)`, `SetRenderTarget`, `Clear`, `Draw(DrawCall)` with a plain-bytes `PipelineState`
  (shaders, topology, blend / depth / stencil / cull, 16 streams and attributes), per-draw data copied at the call,
  `Present`, `ReadBackBuffer`. Clip space y-down, depth 0..1; HLSL `b0`/`b1` VS/PS constants, `t0-3`, `s0-3`; input
  location i = `TEXCOORDi`. Vulkan falls back to headless if it cannot start.
- **`port/gfx/vulkan/vk_backend.cpp`:** Vulkan 1.3 dynamic rendering (1.2 + KHR fallback), one queue, 2 frames in
  flight, a 48 MB per-frame upload ring, one descriptor set per draw, pipelines cached by state bytes, the game's
  640x480 back buffer blitted letterboxed into a FIFO swapchain. `port/gfx/shadercache.cpp`: DXC out of process
  (`-spirv -fspv-target-env=vulkan1.1 -fvk-use-dx-layout`), cache `<fnv64>.spv` with the `.hlsl` beside it.
- **`port/xd3d/`:** `device.cpp` (gfx init, render targets, Clear, Swap -> Present, the viewport constants
  c[-38]/c[-37]), `resources.cpp`, `state.cpp` (`SetVertexShaderConstantNotInlineFast` takes a hardware register and a
  count of DWORDS: the headless version dropped the 2D library's constants), `texcache.cpp` (Xbox textures hashed per
  frame on first use, unswizzled in Xbox bit order, ~30 formats to BGRA8, DXT1/3/5 as BC1-3, render targets sampled
  directly), `draw.cpp` (UP / stream / indexed / immediate draws, quads to triangles, render-state and sampler
  mapping), `shadergen.cpp` (vertex-program microcode -> HLSL: every MAC and ILU op, a0-relative constants, paired
  MAC+ILU, screen-space oPos back to clip space; fixed-function vertex path without lighting / texgen yet; texture
  stage ops 2-24; register combiners: compiles, not exercised yet). Push buffers and visibility tests are not executed.
- **Outside the renderer:** RenderWare Audio bank polling reports done (the load task hung in `g_sfx.LoadBanks`),
  silent WMA decoders, a placeholder XMV decoder (black 640x480, 30 fps; `_FEMain.xmv` loops), offline NetConn /
  XlUser / TagField stubs, `g_breakerState` (0x739C60) constructed after the entity layout, 70 screen virtuals whose
  XBE slot is the 0x20CD0 `ret` (`port/gamegaps/nullslots.cpp`), a few widget forwarders. portbuild compiles src/ with
  `/DB3_FINAL_DRAFTS /DB3_WHOLE_PROGRAM` (the final link's defines; draft bodies such as DrawFePanelEx linked to traps
  without them). `B3_MVP` is not defined: its 15 files' "make it run" bodies overlap the port's own start-up handling.
- **On screen:** disc-error screen (before the disc was extracted), loading screen, the title screen, profile dialogs,
  the on-screen keyboard, Yes / No prompts, the main menu, the World Tour Crash Nav map (scripted input). 201 function
  traps, 0 data. Wrong / missing: movies are black (the title and menu backgrounds); one untextured key cell on the
  keyboard screen; render-to-texture, combiner shaders, lighting, fog, push buffers untested; pixel-centre offset and
  XYZRHW z units unverified.
- **Facts:** g_feCamera (`include/frontend/fecommon.h`, 0x4D41D8) is g_frontEndMovie (a CXmvMovie; "m_fixed" +0x61 is
  `m_finished`) — an alias for the matching project; CXmvMovie flag 1 = XMV creation flag 2 (loop); boot movies
  englis30 -> cri_rw30 -> Titles30 -> title screen; the menu plays `D:\tracks\_FEMain.xmv` over track C5_V1's
  environment; g_frontEnd 0x4D4008, load step +0x238 = 0x17 when running; the 2D library's vertex shader
  (declaration 0x3A7C14, program 0x3F7B18: v0 float2 position, v1 float2 uv, v2 D3DCOLOR, stride 0x18, xy in screen
  space via c95); front-end device 640x480, back buffer LIN_A8R8G8B8, depth LIN_D24S8; the front end issues 10-60
  draws a frame, all through that shader with pixel shader 0, textures mostly DXT5 / DXT1.

## Audio (agent 5, 2026-11-24): front-end music and UI sounds

**What the front end plays** (found with `$B3_AUDIOLOG` traces and watches of g_musicPlayer 0x4115E8):
- Boot movies (englis30, cri_rw30, Titles30): their soundtracks are WMA entries of `ovid\movie.xwb`, played by a
  `CAudioStream` (the movie index -> sound id table g_feMovieIds 0x383808; 0x24 = none).
- Title screen (movie index 0x1A, `_FEMain.xmv`, music-player mode 0): sound id 0x22 = **`tracks\_femain.rws`**, a
  RenderWare Audio stream played by `CFeStreamVoice` (CB3FrontEnd::LoadMovie 0x14FB0). **Not playing yet**: the RW
  stream API is still a stub (`CFeStreamVoice::Open` waits for stream state 9 forever, harmlessly).
- Main menu and the other screens (mode 1): the **EA Trax** songs. `CMusicPlayerImpl::UpdateStream` (0x152F30)
  plays a random song of `tracks\_EATrax0/1.xwb` on a `CAudioStream` from start-up, paused, and resumes it once the
  menu step (Func_1544C0, g_musicPlayer+0x5FC = the screen's music state, set by the screens: 1/2 Crash Nav, 3 / 4
  other screens) calls Func_1532D0. The songs are **WMA v2 in ASF** (docs/research/xbox-platform.md "Audio
  formats on the disc"), decoded by the XDK WMA decoder into a DirectSound stream.
- UI sounds: `CSfxPlayer::Play` (0x141010) finds the cue in the loaded banks (`sound\fe.awd`, `sound\generic.awd`,
  RenderWare Audio wave dictionaries, 16-bit mono PCM) and starts it on one of the player's 16 channels
  (`StartChannel` 0x1CAE30: two RW voice handles per channel, the second at level 0) or on a pool voice
  (`StartVoice` 0x1CC910, an RW "sound" object the game writes directly). Cues heard in a scripted run: Select,
  Vertical, Back, GSweep, GlobeHigh, IconPulse, RoadShow, Resolve.

**Design:**
- `port/audio/mixer.cpp` (`port/include/port/audio.h`, namespace `paudio`): voices = queues of 16-bit PCM buffers
  (copied) with volume, left / right gains, pitch ratio and an optional loop; linear-interpolation resampling into
  48 kHz stereo float. Outputs: `$B3_AUDIO=sdl` (default; SDL3 audio device stream, WASAPI on Windows, SDL3 is
  delay-loaded) or `null` (a thread consumes the voices at the wall-clock rate, so streams keep their pace without a
  device; also the fallback when no device opens). `$B3_AUDIO_WAV=<path>` records the mix (16-bit 48 kHz WAV, header
  rewritten every second so a killed run leaves a valid file), `$B3_AUDIO_VOLUME` master gain, `$B3_AUDIOLOG=1`
  traces streams / decoders / dictionaries / sounds. Owners poll for finished buffers on their own thread: the mixer
  never calls game code. Also the Xbox ADPCM decoder (unused by the front end so far) and `$B3_HANGDUMP=<s>` (a
  watchdog printing the game thread's EIP and stack when the frame counter stops; map the addresses with
  build/port/b3port.map).
- `port/audio/dsstream.cpp`: Xbox DirectSound streams on mixer voices. Packets (PCM 8/16, or ADPCM 0x69) are queued
  as submitted and complete when the mixer has played them, on the game's thread at its next stream call (the game
  polls GetStatus every frame): `*pdwCompletedSize`, `*pdwStatus`, then the callback or event. GetStatus reports
  ACCEPT_INPUT below the packet limit and PLAYING (0x10000) / PAUSED (0x20000) while packets are queued (the game
  waits for PLAYING to clear after an async FlushEx). Volume and headroom in millibels; the front L / R mix bins
  become the gains (centre folded in at -3 dB, rear and LFE dropped).
- `port/audio/wma.cpp`: the WMA decoder media object. The port demultiplexes the ASF itself (header, file and stream
  properties, fixed-size packets, payloads reassembled into media objects, compressed payloads) and decodes the
  media objects with **FFmpeg's wmav2 decoder in `b3wma.dll`** (see "WMA decoder" below; the first version used
  Media Foundation's `CLSID_CWMADecMediaObject`, replaced 2026-11-24 so no platform decoder is left). Reading
  follows the XDK contract: the data callback (`StreamReadData`) consumes
  bytes at increasing offsets and returns 0 when they are not buffered yet; the port requests 1 KB blocks aligned
  to the song start so no request crosses the 0x40000 ring's end (the ring's wrap copy goes past the stream's
  buffer). GetStatus reports output only with a whole 8 KB packet decoded (or at the song's end): the game takes a
  short packet as the song's last.
- RenderWare Audio itself is the original source since rwp3 (section "RenderWare Audio from the original source"); what the sections
  below say about `port/rw/audio` describes a rewrite of ours that is gone.
- Also fixed on the way: `XMVDecoder_TerminateImmediately` now ends the placeholder movie (leaving Crash Nav with
  Back hung in CB3FrontEnd::Func_154A0's `while (!m_movieDone)` loop); the coordinator's 59.94 Hz frame pacing
  (`$B3_FPS`) makes scripted runs real time, which audio needs.

**Verified** (scripted run, 59.94 Hz paced, `B3_AUDIO=null B3_AUDIO_WAV=..`, inputs
`2400:start,2700:a,3000:a,3300:a,3600:a,3900:a,4500:down,4700:down,4900:up,5200:b,5600:down,5800:down,6000:up`):
boot-movie soundtrack audible at 0-8 s; UI cues as ~785 Hz-dominant bursts (peak 0.28) at each press from 38 s;
EA Trax music from ~52 s to the end of the run (125 s) at -19..-22 dB RMS per channel, peaks 0.3-0.48, broadband
(centroid 3-4 kHz, 10-15% of the energy below 250 Hz), stereo (L/R correlation 0.4-0.97), no dropouts (0 of 2,350
10-ms windows below -40 dB relative), no clicks (largest sample step 0.23), a clear beat (onset autocorrelation
peak 0.59 at 84 BPM). With the default output SDL3 opened WASAPI at 48 kHz. Clips: build/port/run/menu_music_clip.wav
(23.5 s of EA Trax), build/port/run/menu_sfx_clip.wav (14 s of UI cues). Tools: build/agent_port5/wavstat.py,
musiccheck.py.

### WMA decoder: FFmpeg wmav2 in b3wma.dll (agent 7, 2026-11-24)

**Choice.** FFmpeg's `libavcodec/wmadec.c` (the wmav1/wmav2 decoder), from the pinned source release
`ffmpeg-8.1.3.tar.xz` (ffmpeg.org, SHA-256 in tools/portdeps.lock). Weighed: a prebuilt FFmpeg (no trustworthy
32-bit Windows LGPL builds: BtbN and gyan.dev ship win64 only, gyan's are GPL), a full libavcodec build (configure
and make need MSYS2; the public API drags in ~50 files of codec registry, options, threads and bitstream filters
for one codec), Rockbox's fixed-point libwma (GPL v2+, so it would make the port GPL), writing a decoder (weeks).
The FFmpeg decoder is the reference open WMA v2 implementation, plain C, and builds anywhere.

**Build** (`tools/portdeps.py` `build_wma()`, called by portbuild before linking; under a minute, skipped while its stamp
holds): 19 FFmpeg files (wmadec, wma, wma_common, wma_freqs, aactab, sinewin, vlc; libavutil tx + tx_float /
tx_double / tx_int32, float_dsp, float_scalarproduct, mem, log2_tab, reverse, mathematics, rational, bprint)
compiled with VS 2022 x86 cl (`/std:c11 /experimental:c11atomics /O2 /MT`) against a hand-written configuration in
`port/audio/ffmpeg/` (`config.h`, `config_components.h`, `libavutil/avconfig.h`: no architecture paths, no
assembly, no threads; portable to any little-endian target), plus `port/audio/ffmpeg/b3wma.c`, which drives the
decoder through its `FFCodec` callbacks (init / decode / close) and stands in for the four libavcodec / libavutil
functions it calls (`ff_get_buffer`: the float output planes; `av_log` -> stderr with `$B3_AUDIOLOG`;
`avpriv_request_sample`; `av_get_cpu_flags` = 0). No configure, make, NASM or MSYS2. Output
`build/port/deps/b3wma/b3wma.dll` (450 KB) + `b3wma.lib`; the exe links it with `/DELAYLOAD:b3wma.dll` (loaded at the
first song, after the Xbox ranges are mapped, like SDL3) and portbuild copies the DLL next to `b3port.exe`. A
missing DLL leaves the music silent (`__HrLoadAllImportsForDll` check) instead of faulting.

**API** (`b3wma.h`): `b3wma_open(channels, rate, avg_bytes_per_sec, block_align, extra, extra_size)`,
`b3wma_decode(d, object, size, &pcm)` -> sample frames of interleaved 16-bit PCM (one ASF media object = whole
`block_align` blocks, padded copies for the bit reader; NULL at the end returns the delayed last frame),
`b3wma_close`, `b3wma_version`. Float to 16-bit: `lrintf(x * 32768)`, clamped. The decoder's start-up delay
(`avctx->delay` = 2 frames = 4096 samples here) is dropped, as the Windows decoder does: with it the output has the
same length and alignment.

**Licence obligations (LGPL 2.1 or later).** Every LGPL line (the FFmpeg files and b3wma.c, which is a work based
on them) is in `b3wma.dll`, dynamically linked through a four-function C API, so the port's own code is not
affected and a user can rebuild or replace the DLL. When the port is distributed: ship the LGPL text
(`COPYING.LGPLv2.1` from the tarball) and a notice that b3wma.dll contains FFmpeg 8.1.3 code under the LGPL, and
offer the corresponding source (the unmodified FFmpeg tarball + `port/audio/ffmpeg/` + `build_wma()`). FFmpeg is
not modified; only `CONFIG_GPL 0` code is compiled (no GPL or nonfree parts). Keep it in its own DLL: linking it
into the exe statically would oblige us to ship relinkable objects.

**libjuice (on6, MPL 2.0).** `juice.dll` (online NAT traversal, pc-port-online.md "NAT traversal (on6)") is libjuice
v1.7.5, compiled unmodified from the pinned tag archive by `tools/portdeps.py build_juice()`; the lobby server
deburn3-lobby compiles the same files in statically. MPL 2.0 is file-level copyleft, so our own code is not
affected either way. When the port or the server is distributed: ship the MPL text (build/port/deps/juice/
LICENSE.libjuice.txt, copied from the release) with a notice that juice.dll / deburn3-lobby contain libjuice
(Copyright (c) Paul-Louis Ageneau, MPL 2.0), and say where its source is (github.com/paullouisageneau/libjuice tag
v1.7.5, unmodified). The plan's "LGPL-2.1" for libjuice was wrong: it is MPL 2.0 since v1.0.

**Verified against the Windows decoder** (standalone, build/agent_port7: `wmacmp.exe` decodes one ASF entry with
both and writes two WAVs, `wavcmp.py` compares): `_EATrax0.xwb` entry 0 (207.35 s): 9,144,320 frames from both,
offset 0, max difference 1 LSB on 99.99% of frames, RMS difference 0.071 LSB (signal RMS 9,020 LSB: 102 dB SNR); the
only larger differences (max 23 LSB) sit in the drained final 2,048 frames. Entry 3 (180.37 s): same length, offset 0,
RMS 0.21 LSB, larger differences again only in the last 2,048 frames (max 41). `movie.xwb` entry 1 (16.8 s): max 3
LSB, RMS 0.08. FFmpeg's decode was 2-2.4x faster than the transform (0.25 s vs 0.60 s CPU for 180 s of music). All 34
movie.xwb entries and the EA Trax songs are the same format (stereo, 44.1 kHz, 20,002 B/s, block 7,431).

**In game** (the inputs above, `B3_AUDIO=null B3_AUDIO_WAV=..`, 140 s, `B3_GFX=vulkan`, the profile save copied into a
private `B3_HDD`): boot-movie soundtrack at 0-8 s, UI cues from 40 s, the main menu with the EA Trax banner, music from
~55 s to the end of the run at -19 dB RMS per channel (peaks 0.33-0.60, L/R correlation 0.74-0.78), 0 dropouts in
8,300 10-ms windows (56-139 s), largest sample step 0.38, 0.006% exact-zero samples. A/B against the Media Foundation
decoder on the same objects: same front-end flow and stream behaviour. Seen on the way (not audio): with
`B3_GFX=headless` the current tree (2026-11-24 evening, with the race agent's uncommitted changes) does not get past
the Driver Details screen (the A presses at frames 3000-3900 give no Select cue; the later Up / Down presses still
give Vertical cues), with either decoder, so no screen asks for music in a headless run; with Vulkan the same
inputs reach the main menu (shots in build/agent_port7/rundir).

**Untested:** user soundtracks (CMusicStream works through the file-mode decoder but none exist); the DJ banks.

### RenderWare Audio streams (agent 9, 2026-11-24)

**Format:** every `.rws` on the disc is 16-bit little-endian PCM in 0x10000-byte interleave blocks, one segment,
one or two layers (xbox-platform.md "RenderWare Audio streams" has the header layout): `tracks\_femain.rws` the
title music (44.1 kHz stereo, 44.2 s, looped), `tracks\crash1..20.rws` and the tracks' `CRASH1/2.RWS` (32 kHz, a
normal and a slow-motion layer of 30 s each, the crash-camera music), the tracks' `CRASH3.RWS` (one 137 s layer:
the Crash-mode music). No codec is needed.

**The original** has no worker thread here (an earlier version of this section said so): the game's thread runs the
graph of stream objects (0x200200..0x202610) once a frame, and each layer's voice loops over a ring in the wave memory.

**Verified with our first version of the reader:** title screen, `B3_AUDIO=null B3_AUDIO_WAV`, 70 s paced: the recording against the file decoded by
build/agent_port9/rwsinfo.py (streamcmp.py: alignment by cross-correlation, gain fit): gain 0.36 (-8.9 dB:
g_feMovieGain x the music volume), residual -76.5..-80 dB in every 2 s window (16-bit quantisation of the mix),
0 dropouts in 6,305 10-ms windows, the loop at 44.2 s seamless (residual unchanged across it), largest sample step
equal to the source's. Clip: build/port/run/title_music_clip.wav (20 s). In the coordinator's Single Event ->
Crash repro (Vulkan, unpaced) the Crash mode loads (it used to hang on the loading screen: CAudioGame's load stage
waits for the crash-mode stream's state 5) and `CRASH3.RWS` and `crash2.rws` open, prepare and play.
Also in the mixer: linear interpolation now runs across buffer joins (a stream split into buffers had a one-sample
hold at each join).

### 3D sound (agent 9, 2026-11-24)

**What a race plays** (`$B3_AUDIOLOG` / `$B3_AUDIO3DLOG`, the Silver Lake race script): the player's car on
CPlayerChannel voice handles (`eng_<id>` / `ex_<id>` pairs per engine layer, gains 0.05-0.66), **2D**: their
position is FLT_MIN (CSoundParams' "unset"); everything else on RwaSound virtual voices with a position, a
velocity and min / max distances, **3D**: the AI cars' engines and exhausts (`eng_6475`, `ex_6234`, ..., min 5 /
max 35 from CVehicleAudioAI), `crashescap` (looped per AI car), tyres (`tar`, `gvl`), scrapes (`carscraphi/lo`),
impacts (`impactworl*`, `barrierhit*`, `trafficone*`, `wood`), traffic horns (`traff_horn44`), `const01/02`;
plus HUD / menu cues on channels (2D) and the crash-camera `.rws` streams.

**The original** computes the 3D in RenderWare for every voice of this game (`rwaVOICEFLAGSOFTWARE3D`; `_rwaPhysListenerHear`
0x1F7BC0): rolloff `(max - d) / ((d - min) * factor + max - min)`, 1 inside min and 0 beyond max, with a square root of only
7 bits (0x1FFE00), so the level moves in small steps; Doppler with a sound
speed of 340 and a closing speed of at most 150, and a sine law between the two front speakers in stereo (0x20B8F0). An earlier
version of this section said that DirectSound's 3D voices did it. The listener is placed by C_vt_003AD188::Update (0x13FB30, behind the
player's car or at the flow camera) through CListenerRef (position +0x30, velocity +0x3C derived from the
position, front +0x48, up +0x54, right +0x60); the listener settings object at g_soundMgr+0x530 carries +0x64 =
0.01 (flag 0x10, CSoundMgr::InitEngine) and +0x68 = 1 in a race / 0 in replays (flag 0x20, 0x13FA60).

**Measured with our old rewrite** (paced headless race, frames 0-13000, build/agent_port9/stats3d.py on r3.err.log / r3.wav): the
listener follows the car (e.g. (5142, 151, 1983) -> (4200, 150, 1518) -> (5197, 146, 2675)); 3,422 3D source
samples: distances 2-1,216 (median 317; 28% within 50), 72% out of range, pan spanning -1..+1 (|pan| > 0.3 in
61%), doppler 0.74-1.37 (81% outside 0.98-1.02; the AI engines as they pass or are passed: e.g. `eng_6475`
d 6.7-1,216, pan -1..+1, pitch 0.74-1.37). A/B on the same script with `B3_AUDIO3D=0` (r4.wav), race part
(105-217 s): mix level -3.6 -> -10.8 dB median, clipped samples 20.8% -> 0.5%, L/R balance p5..p95 +-0.02 ->
+-0.32 dB, L/R correlation 0.998 -> 0.933 (the mix stays dominated by the 2D player engine, so the stereo
movement is modest in the total but large per source). Clip: build/port/run/race_3d_clip.wav (20 s of the race).

### Audio: the Xbox mix (agent 10, 2026-11-25): levels, mix bins, the DSP image, the engine filters, reverb

**What the original does** (evidence: XDK 5849 DSound.h + its help file, decompiled to build/agent_port10/chm; RW
Audio's device code in build/decomp_rw/unassigned.c; B3XboxFx.bin parsed by build/agent_port10/fximage.py; the
facts are in xbox-platform.md "DirectSound mix levels and the DSP effects image"):
- **Gain staging.** DirectSound: true volume = mix-bin volume + 3D volume + volume - voice headroom, then each mix
  bin's own 1-bit (-6 dB) headroom. RenderWare's device gives 2D voices 602 mB and 3D voices 0 mB (the game's
  descriptor floats 0.5 / 1.0, CSoundMgr::LoadEffects 0x14A4E0). The player-car channels (LoadChannelLayer 0x1CA820: flags 0x1400000, level 0.5) carry their own 602 mB.
  So the game's sound effects peak at -12 dBFS per voice, as the XDK intends. The EA Trax music (CAudioStream)
  sets headroom 0 and front 0 / rear -299 / centre off / LFE -1806 mB.
- **Routing in a stereo configuration** (the port's XGetAudioFlags): 2D voices pan linearly on FL / FR (both 0 dB in
  the centre; RW folds rear bins onto the front); the pool sounds (3D) are **not** routed through their effect-send
  path (CSoundPlayer::Init calls Rw1FB1A0 only in surround; confirmed: never called in a race); RenderWare's own pan
  puts them on the two front bins, no HRTF; the hardware's stereo downmix drops the LFE and folds the rear channels in.
- **The DSP image** (B3XboxFx.bin, 22 effects): 11 IIR2 "send" effects route effect-send bins 0xD-0x19 to the
  speakers at +6 dB (B0 = +-1.0 halved; the send for the LFE is an exact unity filter), effects 1 / 2 are
  Criterion's engine filters, 16 the I3DL2 reverb (reading FX send 0), 17 the crosstalk canceller, the rest rate
  converters / splitters for the headset voices.
- **The engine DSP filter voices** (CEngineDsp, src/audio/dspfilter.cpp; UpdateEngineDsp 0x159240 from the engine
  curves, kind 1): the player's 16 engine channel layers send to DS bins 0x11 / 0x12 (path bins RW 14 / 15, traced:
  `path voice .. 14->17` / `15->18`) at a level from the engine curves; effect 1 / 2 filters the send (in a race:
  fc >= 7.6 kHz (omega saturates), Q 1, gain A 0..0.08, gain B 1.0, input gain 4, drive ~2: a dry copy with a
  touch of distortion); an FX-in voice (flags 0x1420007: 2D, own headroom 602 mB, DSBCAPS_FXIN reading GP bin
  0x11 / 0x12) plays the result at the player car's gain m_mix into path bin RW 0x15 = FX send 13 -> IIR2 effect
  14 -> **the LFE**. So the engine filters are a subwoofer feed; on a stereo Xbox their output is dropped.
  **(Superseded, agent 21: wrong. The FX-in voices never use that path; they play on the speakers and carry the
  player car's only audible engine. See "The player's engine" below.)**
- **Reverb**: the game calls AudioSetI3DL2Listener every time its room level moves (C_vt_003AD188 0x13EF40):
  decay 10.05 s, HF ratio 0.23, reflections -602 mB at 20 ms, reverb +198 mB at 30 ms, diffusion / density 100,
  room -10000 in the front end, easing (300 mB per frame) to -5000 in a race and -2500 when a local car has flag
  +0x1161 & 2 (never set in the Silver Lake run). With room -5000 the late reverb sits ~48 dB under its send. In stereo the 2D voices
  and the engine's FX-in voices feed the send at full level (the voice log's bin 11; an earlier version of this
  section said that nothing did), the positioned sounds do not.
- **3D culling**: RenderWare's rolloff is 0 beyond the max distance.

**Port:**
- port/audio/mixer.cpp: voices mix into the 31 DS bins (up to 8 per voice, stereo channels alternating over the
  list as the XDK documents) through each bin's headroom (1 bit default, `SetBinHeadroom`), in 256-frame blocks;
  the GP runs; the six speakers are downmixed (L = FL + 0.707 C + 0.707 BL, LFE dropped unless `$B3_AUDIO_LFE=<gain>`),
  then the master gain and **a soft limiter above -1 dBFS as the last safety net** (it never engaged in the runs
  below; `$B3_AUDIO_LIMIT=0` turns it off). `$B3_AUDIO_STATS=1` prints each active bin's RMS / peak per second.
  FX-in voices (`VoiceCreateFxIn`) play a GP output bin one block later.
- port/audio/gpfx.cpp (new): the GP. Loads the image, recognises effects by code size (IIR2, splitter, rate
  converter, crosstalk, I3DL2 reverb, the B3 engine filter), takes routing and parameters from the state blocks the
  game edits with SetEffectData, and runs native versions: IIR2 as `y = 2 (B0 x + .. + A2 y2)`; the engine filter
  as B x dry + A x a state-variable low-pass of the driven input (an approximation: its DSP code is not readable);
  crosstalk as a copy (no HRTF to cancel); the reverb as the port's own feedback delay network (two diffusing
  all-passes, six early-reflection taps after the reflections delay, eight lines with per-line decay and HF damping
  from decay time / HF ratio / HF reference, room and room-HF on the send, the late level normalised by the
  lines' energy). `$B3_GPLOG=1` prints the live parameters every 2 s. Checked standalone (build/agent_port10/
  rvtest.cpp + rvbuild.py): a 10 ms burst into FX send 0 with decay 2.0 s, HF ratio 1 decays with T60 = 2.04 s;
  with the game's tunnel listener (room -2500, decay 10.05 s, HF ratio 0.23) T60 = 8.1 s broadband (the HF
  decays faster), 15 dB under room -1000.
- dsstream.cpp: real mix-bin assignment and volumes, the 600 mB 2D default, headroom as set.

**Measured** (paced headless Single Event race to frame 13000, `B3_AUDIO=null`, before = the same tree without
these changes, build/agent_port10/base.wav / new2.wav, analysed with build/agent_port10/wavan.py and rmsseries.py):
race part (160-217 s): median RMS -10.6 -> -17.6 dBFS, peaks 0.0 -> -4.8 dBFS, clipped samples 0.71% -> 0, limiter
idle; the bins (B3_AUDIO_STATS): FL / FR -20.5 dB, BL / BR -22.5 (the music's rear sends), engine sends 0x11 / 0x12
-24 dB, the LFE -31 dB (dropped in stereo). Title music (_femain.rws): -23.4 -> -29.4 dB RMS (the 6 dB bin
headroom). Clips in build/port/run: `mix_race_before.wav` / `mix_race_after.wav` (20 s from 192 s),
`mix_title_before.wav` / `mix_title_after.wav` (15 s), `mix_reverb_tunnel_test.wav` (the GP reverb on a noise
burst with the game's tunnel listener, +18 dB so the tail is audible).

**Approximate / open:** the engine filter's exact DSP code and so its tone; the reverb is the
port's algorithm, not reverb24k's; the crosstalk canceller (level only); a surround configuration (XGetAudioFlags is in
port/platform/xapi.cpp) would route the pool sounds through the IIR2 sends and the reverb and could be downmixed by this mixer.

**Crash fixed on the way** (coordinator's report: intermittent title-screen crash in CStreamVoice::Func_1CBA60):
reproduced in 1 of 3 paced Vulkan title runs (access violation reading the heap's end at frame ~300).
CSoundMgr::UpdateEngine's CStreamVoice::Func_1CB7E0 calls Func_1CBA60 as soon as the stream reports 5
(prepared); Func_1CBA60 loops over the layer count at voice+0x190, which only CFeStreamVoice::Open's case 5 sets.
The port reported 5 synchronously on the prepare request, so the engine update could see it first and loop over
an uninitialised count (heap garbage in the port's CRT malloc; zero on a freshly booted Xbox). rwastream.cpp now
reports 4 (buffering) until AudioEndFrame, after the engine update, has seen the voices filled, as the original's
worker does; RwStreamSetVoiceLevel also ignores layer indices out of range and says so once. 12 of 12 paced runs
pass. The crash streams (Func_150E80, FadeOutStream) read the same count without any Open; they are safe only while
the pool's memory happens to be zero: zero-filling RenderWare's malloc (done:
port/src/renderware/src/plcore/bamemory.c) makes every such read match the Xbox.

### Audio robustness (agent 12, 2026-11-25): silent voices play on; the pool crash

**The crash** (agent 11's Europe race, out_eu3: access violation reading 0x36 in CVoice::SetParams 0x1CC3E0 <-
CAmbientLoop::UpdateVoices 0x142B00 <- CAmbientLoop::Update 0x142690 <- CAudioGame1A90::Func_145F60). The ambient
loop (one per car: the `crashescap` scrape loop) starts its two pitched voices with two CSoundPlayer::Play 0x1CD8D0
calls (AmbientLoopStart 0x142990) and afterwards updates them whenever voiceA is set, without testing voiceB (the
game's own code, no null check). Play pops a voice off the one-shot player's free stack (140 CVoices at
g_soundMgr.m_player 0x40B844 + 4, the free count at +0x2884), which CSoundPlayer::Update 0x1CD620 refills every frame
with the voices CVoice::IsPlaying 0x1CCDD0 calls stopped, and returns 0 when the stack is empty. With exactly one
voice left, voiceA got it and voiceB 0: the next frame crashed. On the Xbox the pool never runs dry.

**Root cause: the mixer skipped silent voices.** `MixVoice` (port/audio/mixer.cpp) returned before rendering when a
voice's volume was 0, so a silent voice's position never advanced and its buffers never completed. Every 3D one-shot
beyond its max distance (rwa3d gain 0, the port's stand-in for DSBCAPS_MUTE3DATMAXDISTANCE) therefore stayed
"playing" (RwaSound +0x8A bit 1) for ever and kept its pool voice. Measured with the new `$B3_AUDIOPOOL=1` census
(rwasound.cpp: once a second the free count, voices held, looped ones and the most-held waves) on the Europe repro:
free 140 -> 90 at the race load, then one-shots piled up and never left (`trafficone23` x13, `impactworl22` x10,
`trafficone13` x9, `impactworl12` x9, constant for thousands of frames), free 18 at frame 15600, 3 at 16200. On the
Xbox a muted voice plays on: a voice at -100 dB, or a 3D voice muted at its max distance, still advances and ends
(and a channel's second handle at level 0 stays in step with the first). Fix: a silent voice is rendered (position,
loop, buffer completion) and only its mixing into the bins is skipped. FX-in voices are skipped as before.

**Also: the null output follows the game's clock.** In an unpaced run (`B3_FPS=0`, virtual clock) the game runs
3-5x real time while the null output consumed voices at the wall-clock rate, so every one-shot held its pool voice
3-5x as many game frames as on the Xbox. When the game clock is virtual (`$B3_VCLOCK`, default with `B3_FPS=0`) the
null output now mixes 48000 / 59.94 frames per Swap (`PortFrameNumber`); when the frame counter stands still for
100 ms (a loading loop polling a stream) it falls back to the wall clock so such waits end. `$B3_AUDIO_NULLCLOCK=wall`
/ `game` overrides. The log line says `voices consumed in game time`.

**Results** (unpaced Vulkan, `B3_AUDIO=null`, `B3_AUDIOPOOL=1`, build/agent_port12/run.ps1, out_<tag>/err.log):
before the fix, eu1 (Europe, 17,500 frames): free 18 at 15600, 3 at 16200 (the crash's window). After:

| run | track / mode | frames | lowest free | result |
| --- | --- | --- | --- | --- |
| eu2 | Europe, Single Event race | 20,000 | 63 | no crash; steady ~75 free |
| eu3wall | Europe, the silent-voice fix alone (`B3_AUDIO_NULLCLOCK=wall`) | 20,000 | 52 | no crash |
| fe1, fe2 | Far East race (rt held 14,000 / 16,000 frames) | 26,000 / 28,000 | 53 / 47 | no crash |
| us1 | USA race (rt held 18,000 frames) | 30,000 | 56 | no crash |
| crash1 | Single Event Crash | 24,000 | 106 | no crash (see below) |
| mp1 | split-screen Multiplayer race (`B3_PADS=2`, both pads driving) | 26,000 | 45 | no crash, results screen |

In a race 36 pool voices are reserved without a wave (CVoice +0x37 bit 0, `?t0/f01` in the census) and ~30 hold
looped sounds (engines `eng_` / `ex_` of the AI cars, `tar` / `gvl` tyres, the ten `crashescap` loops); one-shots
come and go. The census reads the game's memory at Xbox addresses, so it is valid only for this XBE.

**Limits compared with the Xbox.** The mixer has no limit of its own on DirectSound buffers and streams, where the Xbox APU has 256
voices. The pool sounds share RenderWare's 24 voices (rwasoundmgr.c), as on the Xbox; the other pools are the game's own.
(`$B3_AUDIOPOOL` went with our rewrite.)

### The player's engine (agent 21, 2026-11-25): the FX-in voices play on the speakers

**Bug** (user, playing): no engine sound from the player's own car, in Crash mode and in races (other cars' engines,
the tyres and the music audible). Since agent 10's mix (above) the port routed the two engine-filter FX-in voices
to their path bin (RW 0x15 = DS bin 0x18 = IIR2 effect 14 = the LFE, dropped in stereo), so nothing of the player's
engine reached the speakers: `B3_AUDIO_STATS` showed `vp18` (-32 dB) and the LFE, and no front output.

**How the original routes it** (build/decomp_rw/unassigned.c; `B3_AUDIOLOG` now prints each voice handle's
descriptor):
- The player car's engine layers (and the rest of its vehicle sound bank) play on CPlayerChannel voice handles
  (LoadChannelLayer 0x1CA820). Their descriptor's +4 is **the FX-in voice handle** (`desc[1] 0x12DE948` = the FX-in
  voice reading GP bin 0x11, `0x12DEAD8` = 0x12; 16 handles each). 0x20CA50 keeps it at +0x1B0 and sets flag
  0x10000, so when a wave is set the hardware voice gets `SetOutputBuffer(the FX-in's buffer)` (in RwSoundDetachHandle
  0x20BEB0): a source of a post-effects submix (XDK: DSBCAPS_FXIN "the destination of a post-effects submix").
  CVehicleSoundBank::Play 0x149510 zeroes the layers' speaker levels; the engine update then drives only the send
  level (the channel's extra path bin, RW 14 / 15 = VP bin 0x11 / 0x12).
  RW's update 0x20D130 applies a path's speaker levels to a 2D voice only when +0x1B0 is set: these get them (0).
- GP effect 1 / 2 (Criterion's engine filter) reads VP bin 0x11 / 0x12 and writes GP bin 0x11 / 0x12.
- The FX-in voice (SDspFilterSlot::Create 0x152800: flags 0x1420007, desc[2] = the GP bin, desc[3] = 0 = no bin
  list) is created with RW's default 2D list 0x3C36A8 (FL, FR, C, LFE, BL, BR (+ FX send 0 with I3DL2 on), 0 mB). Its
  path (RW bin 0x15) is **never applied**: 0x20D130's SetMixBins and path-level blocks run only for a voice with a
  wave (+0xA4), and an FX-in voice has none. The low flag bits (7) make it positional (+0x28 bit 0x20): RW computes
  the distance gain itself (0x1F7BC0: 1 inside min, `(max - d) / ((d - min) rolloff + max - min)` up to max, 0
  beyond; min / max 10 / 50 from Create; CEngineDsp::Func_152720 places it at the car every frame) and the speaker
  volumes (0x20B8F0; stereo = constant-power FL / FR pan, 0.707 each in the centre, C / LFE / rear 0). Volume =
  the car's m_mix (RwDspSetValue from the curves: ~0.2 idle, ~0.9 on throttle) x the distance gain x its own 602 mB
  headroom.

**Port** (now RenderWare's own code over port/audio/dsbuffer.cpp): FX-in buffers play on FL / FR with RW's distance gain and pan.
Debug aids: `$B3_AUDIO_FXIN=0` mutes them (A/B), `B3_AUDIO_STATS` has an `fxin` column (their front-left output),
`$B3_AUDIO_VOICELOG` lists them as `(effect)`. The GP's
engine-filter model is unchanged (B x dry + A x the driven low-pass): its "input gain" (param 0) switches between 0
and 4 with the throttle (`B3_GPLOG`), so it cannot scale the whole signal (a test with that model silenced the idling
engine). Brakes / skids of the player's car that come from the same vehicle sound bank go the same way; the tyre
squeal the user heard is a pool sound (3D), unaffected.

**Measured** (headless, unpaced, `B3_AUDIO=null`, the Single Event race and Crash scripts to frame 16000,
build/agent_port21/statsum.py over the race part, stats lines 165..; before = the same tree without the fix):

| run | FL (all) | player engine on FL (`fxin`) | LFE send `vp18` |
| --- | --- | --- | --- |
| race before (race0) | -21.3 dB | none | -31.9 dB (dropped) |
| race after (race4) | -20.8 dB | -34.1 median, -31.2 p90 (-33..-31 on throttle) | none |
| Crash before (crash0) | -30.6 dB | none | -46.9 dB (dropped) |
| Crash after (crash6) | -30.2 dB | -53 median, -38..-44 while driving | none |

Races were affected exactly like Crash mode (every player car's engine went to the LFE). Regression: both scripts
exit 0, no `TRAP` lines. **Open:** the absolute level of this path. On the stated gains the player's engine sits
~13 dB under the rest of the front mix in a race and lower in Crash mode (idle m_mix 0.2, the wreck after the
crash); the engine filter's DSP code is not readable, and an output gain inside it (the XDK's IIR2 doubles its
output, `y = 2 (..)`) would lift it 6 dB. If it still sounds too quiet in play, that is the next lever.

## Race (agent 6, 2026-11-24): from the front end into a race, through the finish

**State:** a scripted run goes title -> profile (autosave off) -> World Tour -> Crash Nav USA -> Silver Lake -> Race
-> car pick (the garage and the car render) -> loading screen -> the race (track `tracks\US\C3_V1`: `static.dat`,
`streamed.dat`, `Gamedata.bgd`, `enviro.dat`, `Intro.kfs`/`After.kfs`, the cars' `.bgv`, traffic `.btv`) -> 2 laps
driven with the accelerator held (the car crashes into a wall: the "Impact Time" crash camera with sparks plays) ->
the results screen ("Unlucky, you didn't win a medal", best lap 2:12.71). Vulkan and headless both run it; 0 traps
hit; 184 function traps left in the link (was 201). Paced (59.94 Hz, real clock) it keeps real time on the test
machine. Screenshots: `build/agent_port6/shots/` (final_run_sheet.png: Crash Nav, the garage car pick, the start
fly-by with the rivals on the grid, driving, the lake, a tunnel, the results; milestone3_full_race_sheet.png:
frames 9000-30000 of another run, with the Impact Time crash).

```
B3_INPUT=2400:start,2700:a,3000:a,3300:a,3600:up,3700:a,4100:a,4500:a,4800:a,5100:a,5400:a,5700:a,6000:a,6500:rt:24000
B3_FPS=0 (virtual clock) B3_HDD=<empty dir> B3_AUDIO=null B3_FRAMES=30000 B3_SCREENSHOT=9000,12000,..
```
(the race is on screen from about frame 6300; the run takes ~4 minutes unpaced with Vulkan.)

**What it took** (in the order the run hit them):
- **Deterministic unattended runs.** `B3_FPS=0` used to let the game's `CFrameTimer` (QueryPerformanceCounter) run on
  wall time while scripted input counts Swaps, so the same `B3_INPUT` landed on different screens run to run. Now
  the game's QPC goes through `PortQueryPerformanceCounter` (xkernel.h macro; port/xd3d/device.cpp): in an unpaced run
  the clock is virtual, Swap n = n / 59.94 s (+10 us per read inside a frame), so the game simulates exactly one 60 Hz
  step per Swap as fast as the host goes (`B3_VCLOCK=0/1` overrides). A scripted run also ignores the host's gamepads
  and keyboard (a connected controller changed runs; `B3_HOSTINPUT=1`), and `B3_INPUT` gained `sleft sright sup sdown`
  (left stick). Runs must use a fresh `B3_HDD` folder: a saved profile changes the flow (driver details screen).
- **Misaligned SSE.** The matched code reads float[4] / C2DColour data as `CVec4` (aligned) and the port's frames do
  not line it up as VC 7.1's did: compiler-generated `mulps xmm, [mem]` faulted (Pack2DColour from
  CEnvironment::PrepareView). portbuild now compiles with **/arch:AVX** (VEX encodings take unaligned operands);
  hand-written `__asm` SSE in src/ (CPhysicsDebug::GetBox's movaps/minps/maxps in a crash) is emulated by a vectored
  handler, port/platform/sseemu.cpp (packed-single moves, arithmetic, logic, min/max, shufps, cmpps, unpck;
  `B3_SSEEMU_LOG=n`). /arch:AVX needs an AVX CPU (2011+); mixing it with the legacy-SSE asm costs a transition
  penalty on pre-Skylake Intel only.
- **Entity layout vtables.** The XCU constructor replay built g_world's entity layout with entitymgr.h's
  placeholder types, so the AI drivers / front-end show cars (+0x130790) carried CEntTypeC's vtable (an empty V0)
  and the car view read an unloaded model (crash in CB3CarViewComponent::Func_C0230). port/platform/xcu.cpp now stores
  the XBE vtables (0x3B1160 player cars, 0x3B1240, 0x3B1138, 0x3B11EC pool cars, 0x3B1120, 0x3B1108, 0x3B11A0,
  0x3B1204 AI drivers, 0x3B11C8), whose slots start-up redirects to the port's functions, as the MVP link's
  SEntityMgrInit did. (The 3-argument fastcall slots 0x117870 / 0x123000 / PoolCarUpdate take an unused EDX and pop
  one stack dword: thiscall-compatible after all.)
- **ICF-folded leaves.** Slot 10 of the race mode's vtable (HudLayout) is 0x1E8760, `mov eax,1; ret`, which the
  linker folded with a RenderWare function, so no src annotation names it. tools/portcode.py now classifies every
  code target without a port function: a self-contained leaf (ends in ret within 96 bytes, no call, no outward or
  indirect jump, no operand naming a code address) is kind 6, "xbe-copy": start-up copies its bytes out of the user's
  XBE into executable memory and points the slots there (no game code in the exe or in build/). 139 targets / 191
  slots; the trap thunks remain the fallback. *(Superseded by agent 39, "XBE leaves in C": every one has a C version
  in port/xbeleaves; kind 6 now means "no C version" and start-up refuses to run.)*
- **Empty widget virtuals** (port/gamegaps/widgetnops.cpp): 11 `Slot0(int)` = CB3GameMode::NopArg 0x249B0 (`ret 4`)
  and C_vt_003ABFFC_2's two `ret` slots (the race-intro loading screen's hint panel hit one). Found with
  build/agent_port6/nopslots.py (trap table x XBE vtables). The remaining trapped `Slot0()` names of 0x3ABDEC..0x3AC0F0
  are online screens with real bodies under other names.
- **Helpers only the MVP link defined** (port/gamegaps/racegaps.cpp): Vec4LengthPlain, Vec4NegPlain (camera
  race/blendcamera, corona), Mvp_RenderStreamCube_1ADA40 (viewrender.cpp's name for RenderStreamCube), SetScreenSpaceOffsetCall.
- **RenderWare camera frustum sync** (port/rw/bacamera.cpp, RW 0x1D9130 with 0x1D88E0 / 0x1D7D90 perspective,
  0x1D8FA0 / 0x1D8A80 parallel, the bounding box 0x1E1370): view matrix, the 8 frustum corners, 6 planes with their
  closest-corner flags. The game copies the camera's planes into the SSE frustum at g_graphicsManager+0x680 that
  every world culling test reads (FrustumTest 0x1B23F0), so without it the main view culled the whole track.
- **D3D fastcall constant setters** (port/xd3d/state.cpp): d3d8ltcg's `SetVertexShaderConstant1/4` (0x34F840 /
  0x34F8F0) take the *hardware* register in ECX (the public inline adds 96 before calling them); the game calls them
  by name with 0x60..0x78 (the view-projection at 0x70). The port added 96 again and dropped every one.
- **Scissors reset on SetRenderTarget** (port/xd3d/device.cpp): the blur passes set a 160x120 scissor and never clear
  it; on the Xbox the next SetRenderTarget resets it. Without that the composite of the off-screen scene into the back
  buffer was cut to 160x120 and the race showed the loading picture.
- **Fog** (shadergen.cpp / draw.cpp): a vertex program's oFog.x is a fog *coordinate*; the NV2A applies the
  fixed-function fog equation (D3DRS_FOGTABLEMODE / FOGSTART / FOGEND / FOGDENSITY, FOGENABLE) to get the factor the
  combiners read as FOG.a. Using the coordinate as the factor turned the whole track into fog colour (black).
- **Visibility tests** return D3DERR_TESTINCOMPLETE (0x88760828): the sun flare's own fallback (full strength,
  depth tested). A result of 0 pixels hid it.

**How the race frame is drawn** (EntityMgr_Prepare 0x1AE340, for porting work): the sky-gradient effect target
(64x32), six 128x128 environment-cube faces from the player car (the world through 0x1ADA40, 0x83 clears), the water
reflection (128x128), then the main view into the off-screen 640x480 LIN_A8R8G8B8 target at g_graphicsManager+0x890
(Clear z|stencil only: the sky dome covers colour), the world (vs 0x11/0x15/0x19/0x1B/0xD with combiners), traffic,
cars, effects; the blur chain 640x480 -> 320x240 -> 160x120 (scissored); CompositeView 0x3DA90 into the back buffer
(immediate-mode QUADLIST, texel coordinates on the linear target, combiner ps = 2 * (t0 + t1 * c0.a)); the bloom
pass (vs 0x444); the HUD through the 2D library. 600-900 draws a frame.

**Debug aids added:** `B3_DRAWLOG` lines now carry the render target / depth addresses, texture addresses, gfx
shader handles, colour-write mask, stencil and scissor, plus `clear` (with the viewport) and `set target` lines;
`B3_WATCHFRAMES=a-b` (watches every frame in a range); `B3_SHOTRT=<data>,..` (also writes render targets as
rt_<data>_<frame>.png: gfx::ReadTexture); `B3_SHADERLOG=1` (gfxshader_<handle>_{vs,ps}.hlsl); `B3_SKIPVS=<h>,..`,
`B3_STOPAFTER=<h>` (drop draws by vertex shader / after one); `B3_DEBUGCLEAR=<argb>` (every depth clear also clears
colour); `B3_FILELOG=1` (every file the game opens); trap thunks print their call site; the crash report walks the
EBP chain (portbuild compiles with /Oy-) and lists only real return addresses; the link uses /OPT:NOICF so the map
names the right function; `B3_PORT_EXE=<name>` builds another exe name in build/port (another agent's run had the
default exe open).

**Wrong or missing vs the Xbox** (from the screenshots; agent 8's follow-up below fixed the water, point sprites,
fixed-function fog / texgen and visibility tests):
- ~~The water (lake at Silver Lake) shows as a flat blue band~~ (agent 8: a corrupted vertex program + bump mapping).
- The sky dome reads as a flat saturated blue in places, with a vertical boundary between a light and a blue half
  (still open, see below).
- ~~Point sprites are 1-pixel points; visibility tests not executed~~ (agent 8).
- Runs are reproducible only roughly: the same inputs reach the same screens, but the race itself diverges between
  runs (lap times 2:12.71 / 2:13.89); loads and audio run on host threads in real time.
- ~~Fixed-function fog not applied; fixed-function lighting / texgen missing~~ (agent 8: fog and texgen done; no race
  draw turns fixed-function lighting on).
- Audio in the race: engine and crash sounds go through RW Audio voices (not checked by ear); the `.rws` crash
  music and 3D positioning are still stubs (Audio section). (Both ported since agent 9: "Audio".)
- Movies (XMV) stay black. (Decoded since agent 9: "Movies".)
- Rivals: the player stays 6th; whether the AI cars drive and render was not checked from the screenshots (none was
  in view).

### Race rendering (agent 8, 2026-11-24): water, point sprites, fixed-function fog / texgen, visibility tests

**How the water is drawn** (CMeshRenderer::RenderStreamWater 0x1AD120, src/world/entitymgr.cpp; every lake / river
group of the stream, after the world's opaque groups):
1. Before the main view, EntityMgr_Prepare 0x1AE340 renders the **sky only** into the 128x128 reflection target
   (gm+0x870 / surface gm+0x880, Data 0x02201600 in our runs): PushRenderTarget(1), ReflectView(fov) 0x40500 (the
   view mirrored about y = 0 with XGMatrixReflect, view-projection re-uploaded at c[0x70]), then
   CEnvironment::DrawEffectsAndFlare 0x189040 (the sky dome = DrawEffectStrip(6), the sun flare, strip 5). That
   target holding only the mirrored sky is by design.
2. **Pass 1** (SetBlurPassStates 0x39D60; shaders gm+0x460 / 0x464 = program 0x3EA338, combiner 0x3EA3E0): the
   water mesh with z test, no z write, no blending; the vertex program projects the vertex to screen space and
   outputs `oT0 = (screen xy * 0.5 + 0.5) * w, w` (texmode project2d), so the combiner's `r0 = t0` paints the mirrored
   sky the water pixel covers.
3. **Mirrored geometry**: the stream's reflection groups (`refl`, trees / cliffs / the bridge) drawn straight into the
   main view with ReflectView again (cull mode flipped), then SetViewTransforms 0x405F0 restores the camera. The
   water pass wrote no depth, so they show through the water.
4. **Pass 2** (SetTrailPassStates 0x39F60; program 0x3EA4D0, combiner 0x3EA588): alpha blended over that,
   `colour = diffuse`, `alpha = 1 - t1.a`. Stage 0 is an animated V8U8 normal map (gm+0x4AC[g_texAnimPhase], scrolled
   by c[0x63]), D3DTSS_COLORSIGN = R|G|B signed; stage 1 (gm+0x4A8, 256x256 DXT5) is **BUMPENVMAP** (texture mode 6)
   with the 2x2 matrix 0.5 * I (D3DTSS_BUMPENVMAT00/11), looked up at `normalize(eye - pos).xz * 0.5 + 0.5`: a
   view-angle (Fresnel) table whose alpha decides how much of the reflection survives, rippled by the normal map.

**What was wrong:**
- **The water's pass-1 vertex program was corrupted at start-up.** build/map/relocs.csv (the delinker's DIR32 list)
  also lists dwords inside vertex microcode and pixel-shader definitions whose values merely look like code
  addresses: 0x3EA338+0x38 holds 0x002C8000 (`mov r12.z, c[100].x` encoding), a function start in tools/portcode.py's
  table, so port/platform/xbedata.cpp rewrote it into a port code pointer. The instruction became a garbage DST
  reading c[240]/c[104] (different per run: the value was a heap address), so the water's depth (r12.z) was random.
  Fix: xbedata.cpp records every code-pointer fix-up (site, XBE value); `PortXbeRestoreWords` (port/include/port/
  xbedata.h) puts the XBE's values back inside a blob, and D3DDevice_CreateVertexShader / CreatePixelShader
  (port/xd3d/state.cpp) call it on the microcode and the D3DPIXELSHADERDEF they receive (1 word restored in a race
  run: this one). 200 such sites sit in the 0x3E7D58-0x3EADE8 shader data alone; only values equal to a function
  start get rewritten. (The matching build is unaffected: the delinked relink is byte-identical either way.)
- **Bump-environment mapping was not emulated** (texture modes 6 / 7 fell back to a plain 2D lookup at the
  unperturbed coordinates) and **signed textures were read as unsigned** (texcache.cpp stores V8U8 as U+128, V+128).
  shadergen.cpp now converts signed texels after each lookup (V8U8 rg back to -1..1; other formats with
  D3DTSS_COLORSIGN bits as two's complement bytes, xemu's sign3), and mode 6 samples stage n at
  `tN.xy + M * t_in.rg` with M from D3DTSS_BUMPENVMAT00/01/10/11 of that stage (Xbox stored order 00, 01, 11, 10),
  mode 7 also scales by `t_in.b * BUMPENVLSCALE + LOFFSET`; the input texture is t0 for stage 1 and
  PSInputTexture's for stages 2 / 3. The constants ride in the pixel constant buffer (`bumpEnv[4]`, `bumpLum[4]`).
- Also: a vertex-program constant index above 191 now reads 0 instead of indexing past c[] into the port's own
  constants.

Result (build/agent_port8/crop_dl_12000.png before, crop_fix2_12000.png after; out_fix2/shot_12000.png): the lake
now shows the mirrored cliffs and the mirrored bridge with ripples instead of a flat light-blue band with streaks.
Not compared with the Xbox (no lake screenshot from xemu; the golden race thumbnails are 64x48).

**Point sprites** (D3DRS_POINTSPRITEENABLE; the crash sparks / debris, DrawSparkList 0x44170 through the push
buffer, FVF xyz | diffuse, two pools: size 0.021 and 0.0245 with POINTSCALE_B 0.8, max 64): Vulkan points are 1 pixel
without a PointSize output and cannot carry sprite coordinates, so draw.cpp's `ExpandPointSprites` turns
fixed-function point lists into two screen-space triangles each, on the CPU: position through world * view *
projection and the viewport, size `viewport height * POINTSIZE * sqrt(1 / (A + B d + C d^2))` (d = eye distance)
clamped to POINTSIZE_MIN..MAX, drawn as XYZRHW | DIFFUSE | TEX4 with the 0..1 sprite coordinates in all four sets.
BeginSparks 0x44470 sets up stage 3 only and leaves stages 1-2 at DISABLE (the Xbox feeds sprite coordinates to
stage 3 alone), so for sprites a DISABLE stage no longer ends the fixed-function cascade (`XFFPixelKey::skipDisabled`).
The sparks measure 4-5 px at the crash distance. The sparks draw with D3DCULL_CW set; the expanded quads wind
clockwise on screen, so they were culled until the expansion turned culling off (points are never culled).
Checked with `$B3_SPRITETEST=1` (a row of 16 px sprites at every Swap, with the sparks' CW cull mode:
out_spt2/shot_400.png, right place, size and colour); `$B3_SPRITESHOT=n` screenshots the first n frames with sprites,
`$B3_SPRITEDEBUG=1` draws them opaque magenta without depth test, and with `$B3_SHADERLOG` the first sprite draws are
logged in full.

**Fixed-function vertex path** (shadergen.cpp XFFVertexShader): fog coordinate (eye-space |z|, or the eye distance
with D3DRS_RANGEFOGENABLE) when D3DRS_FOGENABLE and a table mode are on; the fixed-function pixel shader applies the
fog colour with the table equation (FogFactor = 1 when fog is off); texture-coordinate generation (D3DTSS_TCI_*:
camera-space normal, position, reflection vector, sphere map) and texture transforms (D3DTSS_TEXTURETRANSFORMFLAGS
count + PROJECTED with D3DTS_TEXTURE0-3; 2-element sets are completed as (u, v, 1, 0) so the matrix's third row
translates, as D3D does). The vertex constant block grew to `xd[28]` (world * view rows at 7-10, texture matrices at
12-27). What the race uses (draw log): fixed-function draws are FVF 0x142 (xyz | diffuse | tex1) and 0x444 screen
quads with fog off, D3DRS_LIGHTING 0 and no texgen; the fogged world goes through vertex programs. Fixed-function
lighting is not implemented: no race draw enables it. RenderWare's world pipeline can (SetLight / SetMaterial keep their values);
such a draw is drawn unlit and reported once in the log. No test has met one.

**Visibility tests** run as Vulkan occlusion queries (gfx::BeginQuery / EndQuery / QueryResult; per-frame query pools
reset at the start of each frame's command buffer, `occlusionQueryPrecise` when the device has it): the query opens
with the first draw after BeginVisibilityTest (after that draw's uploads, which end rendering), closes at
EndVisibilityTest or when rendering ends, and its count is read back when the frame slot comes round again (2 frames
later). GetVisibilityTestResult returns D3DERR_TESTINCOMPLETE until then (the flare's own fallback) and on the
headless backend. In a race run the flare's tests come back with real counts (frames 7500-9200: 0, 11, 21, 22, 75,
155, 406 samples), so the flare fades with its visible fraction (lensflare.cpp, a 10-entry ring). *(Agent 43: the
counts are now divided by the internal resolution's scale, and the ring follows the presented frames with FRAME RATE;
"Sun flare flicker when boosting" at the end.)*

**White 0x100 panels** (coordinator report: the pause menu's Quit confirmation and the on-screen keyboard drew as
solid white rounded panels): the DrawFePanelEx draft 0xFAE00 (src/frontend/render/panelexsprite.cpp, built with B3_FINAL_DRAFTS) kept
the sprite colour as the fill for panel flag 0x100, and SetupPanelEx sets that colour to g_feWhite. The game
(0xFB107-0xFB126: `test ch,1; je 0xFB12B` falls through to the `fill = lo` store) fills 0x80 panels with
g_feListColour and 0x100 panels with `lo` = g_fePanelColourB (0x5579B0, (0.133, 0.165, 0.208, 1) at run time) times
the sprite colour, i.e. the dark prompt colour. The wide message box uses 0x11B (profilemessagebox.cpp), the keyboard
0x11F (onscreenkeyboard.cpp). Fixed in src/frontend/render/panelexsprite.cpp itself (the coordinator, 2026-11-24; harness score
unchanged; agent 8's whole-file port override was removed). Found with `$B3_SKIPTEX` (drop draws by stage-0 texture
Data), `$B3_TRACETEX` (caller chain of draws with a texture) and `$B3_DUMPTEX` (a texture's level 0 as stored,
tex_<data>.bin). Checked: out_quit7/shot_13500.png (dark box) vs out_quit/shot_13500.png (white), out_kb/shot_3000.png
(the keyboard panel dark).

**Debug aids added:** `$B3_SHOTRT=all` (every colour render target at each screenshot); vertex-program HLSL carries
each instruction's raw dwords and each input's stream / type / offset (`$B3_SHADERLOG`); the draw log prints texture
address modes, fog enable / table mode, and for fixed-function draws lighting, TEXCOORDINDEX and
TEXTURETRANSFORMFLAGS; `$B3_SPRITETEST`, `$B3_SPRITESHOT`, `$B3_SPRITEDEBUG` (above); a draw dropped for a missing
shader is reported.

**Still open:**
- ~~The sky's vertical boundary~~ (agent 11: a BuildEffectDome draft bug in src/render/skydome.cpp, below in
  "Visual survey").
- Scripted runs: with movies decoded at their real length the title came at about frame 4300 and agent 6's B3_INPUT
  sequence missed the race (and the first race plays the "Rules of the Road" tutorial movies, which A does not skip);
  xmv.cpp now caps movies at 90 frames when B3_INPUT is set (B3_XMV_FRAMES), so the old sequences work again.
- Intermittent: a few runs crashed at the title screen in CStreamVoice::Func_1CBA60 (audio streaming, reading past a
  buffer; CSoundMgr::UpdateEngine <- Service <- main); a rerun passes.
- The race only roughly repeats: crashes (and so sparks on screen) happen in some runs and not others.

### Visual survey (agent 11, 2026-11-25): the sky, sparks, every region and mode, frame rates

Runs: build/agent_port11/run.ps1 (`-exe -tag -shot -frames -drawlog -shotrt -extra "K=V;.." -inputs`), outputs in
build/agent_port11/out_<tag>/ (sheet.png contact sheets). Reference: the xemu smoke shots in
build/smoke/*/shots/*.jpg are full-size (1296x999), unlike the 64x48 goldens.

**The sky (fixed by a src/ draft fix, not by port code).** The plateaus were not a sampling problem: the dome's
vertex data was wrong. BuildEffectDome 0x32020 (src/render/skydome.cpp, NONMATCHING) writes pass 1's second
texture set through `pu[1]` / `pv[1]`, where `pu` / `pv` point at the vertex's `u` / `v` (offsets 0x10 / 0x14), so it
stores `u * 2` into `v` and `1 - yy * 1.1764705` into `u2`; `v2` stays 0. The game stores them at `[y + 0x14]` /
`[y + 0x18]` (0x32249 / 0x32255, eax = the y pointer) = offsets 0x18 / 0x1C = `u2` / `v2`, i.e. `pu[2]` / `pv[2]`.
With the draft, the gradient lookup's v followed the azimuth (v = 2u: the plateaus run along x, every sky row the
same colour) and the clouds sampled one texel row (v2 = 0). Measured: g_domeRings (0x4D7060) after the build has
u2 = 0.1176 where v2 belongs, and the main view's sky colour did not change with screen y. Also learned: the dome's v
spans g_domeHiA..g_domeHiB = 0.766..1.016 (0x4D7058 / 0x4D9154; 0x4D9154 is inside g_domeRings, the last vertex's v,
as in the game), i.e. the last band of the 64x32 gradient target (rows 24.5-32, PrepareView's tail band) wrapping into
row 0. Verified with a temporary port/src override (removed again; a copy is build/agent_port11/override/
skydome.fixed.cpp): clouds and a vertical gradient as in xemu's race shots (before out_base/shot_15500.png, after
out_skyfix/shot_15495.png and shot_11000.png; also Far East / Europe / split screen).

**Sparks in a real crash.** Seen in Single Event Crash (out_crashmode/shot_12000.png: spark streaks, point-sprite
sparks and dark debris around the car at the Crashbreaker crash) and in race wall crashes (out_crash9: the 200-sprite
dust pool, diffuse 0x232323 with alpha 0x20-0xD7, and 1-4 grass-coloured debris sprites). In the Impact Time camera
the debris sprites are often outside the view (`$B3_SHADERLOG` now also prints the first point's world position, the
eye position from D3DTS_VIEW and its position through c[0x70..0x73]: both transforms agree). The race's point sprites
are dust and debris; the bright streaks in the Crash-mode shot are probably DrawLightTrails' crash pool (pool 1 while
sparksOn; not separated by a skip test).

**Regions.** A fresh profile offers only Random / USA in Single Event (the REGION list holds the regions with an open
track: g_trackOpen 0x44D0CC, 36 bytes, per track variant). New `$B3_POKE=<frame>:<va>:<byte>:<count>` (hex va, byte,
count; device.cpp, after that Swap): `8300:44D0CC:1:24` opens every track before the set-up screen, then
`8900:right,8960:right` = Europe, three = Far East (Random, USA, Europe, Far East; replace the script's 9000:a by
9100:a). Europe (Riviera, out_eu3) and Far East (sunset city, out_fe3) render well: sky, sun, palms, water, tunnels.
The scripted US track (Random) passes a Silver Lake billboard.

**Modes.** Single Event Race / Time Attack / Road Rage / Crash (down 0-3 on the Single Event menu before 8400:a) and
the split-screen Multiplayer race (`B3_PADS=2`, the coordinator's mp3 script: build/coord/mp3.err.log) all render:
out_mode1 (Time Attack, tunnel), out_roadrage (Dueling, Damage Critical, car damage), out_crashmode (intro fly-by,
junction, crash, Crashbreaker, aftermath camera), out_mp1 (both views with clouds and the lake reflection). Impact
Time crash cameras with letterbox bars and tumbling cars: out_crash2, out_boost.

**Checked and correct:**
- Blob shadows (CCarShadowCaster::DrawShadow -> ShadowDrawSegments, vs 0x1F / ps 0x20: colour t0.rgb, alpha
  t0.a * c0.a with c0.a = 0.7 * strength, texture "blobbyshadow" black with an alpha blob): they draw and pass the
  depth test; only the part outside the car's outline shows (skipping the car's vs 0xD shows the whole blob,
  out_glow3). The draw log now prints a combiner draw's c0, alpha test and depth function.

**Wrong or unverified (open):**
- ~~**Huge orange glow discs**~~ (agent 13: not a port bug; the original draws them too. They are the road-works
  arrow boards: texture 0x00DCC680 is an atlas of an arrow of glowing lamps, 0x00DB7080 the red lane-closed X.
  xemu screenshots of the original show the same disc chains: "Internal resolution and widescreen" below.)
  Old note: next to road-works lamps and along some roads (out_glow1/shot_12500.png, out_fe3/
  shot_16000.png, out_roadrage/shot_17000.png): chains of 50-200 px discs, drawn over the trees. They are three
  world-stream draws at the end of the main view (vs 0x11 / ps 0x10, alpha blended, z write on, fog on, textures
  0x00DB7080 / 0x00DCC680 (256x256 / 128x128 DXT5, diffuse 0xFF606060), from EntityMgr_RenderStream ->
  CMeshRenderer::RenderList -> RenderGroup with g_lightVolume.SetType's type record); `B3_SKIPTEX=00DB7080,00DCC680`
  removes them (out_glow7). Not the light trails, the bloom, the coronas or the sparks (each skipped in turn). The
  texture read back as all black / alpha 0 at its first upload (frame 9963), so its content is written later (an
  animated or streamed texture). Needs an xemu screenshot of the same road-works stretch to decide whether these cards
  should fade or shrink near the camera; if the Xbox draws them small, look at the type record's vertex-program
  constants (a distance fade in vs 0x11's c[120] fog/min path) or the texture's later contents.
- Not compared with the Xbox: the road's sun sheen (xemu's race_boost.jpg shows a bright sun glare on the road that
  our Silver Lake runs do not; may be time of day), the boost exhaust flame (xemu: blue flames at the exhausts; our
  boost runs crashed before a shot).
- Crash (audio, for the audio agent): a Europe race crashed at about frame 15000 in CVoice::SetParams (cg1/audio/
  audioengine.cpp, reading 0x36 through a null voice) <- CAmbientLoop::UpdateVoices (audio/trafficaudio.cpp) <-
  CAmbientLoop::Update <- CAudioGame1A90::Func_145F60 (out_eu3/err.log); the Far East and US runs did not hit it.

**Frame rates** (unpaced, Vulkan, i7-13700K + RX 9060 XT; the "frame N" progress line now ends with the host fps since
the last report): US race (Silver Lake region) 130-336 fps, mostly 180-300; Far East race 197-287; split-screen race
128-189. The heaviest frames are the start grid and crowded split-screen stretches.

**Debug aids added:** `$B3_POKE` (above); `$B3_HILITEVS=<vs>[z|p]` (those draws without depth test / blending /
culling, `z` depth only, `p` unchanged; in `B3_DRAWLOG` frames the first 8 vertices through c[0x70..0x73] as clip
coordinates, `*p` for every vertex-program draw; build/agent_port11/clipz.py turns them into screen x, y and z/w);
`$B3_SPRITEDEBUG=2` also unbinds the textures; the draw log adds `c0 .. atest .. zf ..` for combiner draws and
`bop` for a blend op other than ADD; the fps figure on the progress line.

### Internal resolution and widescreen (agent 13, 2026-11-25); the glow discs are the game's

Runs: build/agent_port13/run.ps1 (agent 11's script with `-exe b3port13.exe`), outputs in build/agent_port13/out_<tag>/.

**The orange glow discs are not a port bug.** The draws agent 11 found (world stream, vs 0x11 / ps 0x10, SRCALPHA /
INVSRCALPHA, z write on, c0.a = the type record's factor 1.0) use two road-works textures, both DXT5 with real
content (dumped at the draw: `$B3_DUMPTEX` in a `$B3_DRAWLOG` frame now writes the whole texture as the draw sees it,
tex_<data>_<frame>.bin; build/agent_port13/dxt.py decodes DXT1/5 levels): 0x00DCC680 (128x128) is an arrow of lamps
with soft glow halos (the arrow boards; the scroll constant c[0x63] steps the lit lamps), 0x00DB7080 (256x256) a red X
(lane closed; agent 11 had dumped only this one, at its first upload). The geometry goes through the same
c[0x70..0x73] transform as every other world draw. A run of the **original in xemu** (xemurun on b3.xiso, port 1246,
own HDD copy, `tools/macros/race.keys` with `--shots race+60:3`; build/xemurun/runs/20261125_005641_b3_mvp/) shows the
same thing: 161.jpg has a chain of 50-200 px orange discs drawn over the trees next to the camera, 183.jpg / 192.jpg
the glowing `>>>>` / `<<<<` arrow boards (build/agent_port13/glow_verdict.png: three xemu shots, then ours). The
motion blur of the race smears the near ones into streaks on both. Nothing to fix.

**Internal resolution** (`$B3_RES_SCALE=<factor>`, 1-8, fractions allowed, or `$B3_RES_HEIGHT=<pixels>`; default **2**
when played, **1** in scripted runs, i.e. when `B3_INPUT`, `B3_SCREENSHOT` or `B3_FRAMES` is set, so unattended
screenshots and the tools that read them stay 640x480; headless always 1). Done entirely in the backend
(port/gfx/gfx.h `RenderScaleX/Y`, `ScaledW/H`): the Vulkan backend creates every render target and depth buffer (the
back buffer, the 640x480 scene target, the blur chain, the 128x128 reflection and cube faces, the 64x32 sky
gradient) at the scaled size and scales the rectangles it is given (Clear rects, the scissor: edges rounded
separately so neighbours stay adjacent). Nothing else changes, because everything else was already resolution
independent: vertex programs and pretransformed / 2D vertices are turned into clip space with the game's own target
size (xd[0] = 2 / native size in port/xd3d/draw.cpp), the Vulkan viewport is the whole image, point sprites are
expanded in native pixels and converted the same way (so they grow with the scale), linear render targets are
sampled with normalized coordinates (texScale = 1 / the native size). The game, port/xd3d included, keeps seeing
640x480 and its own target sizes. Screenshots and `$B3_SHOTRT` dumps are written at the image's real size.

Checked at 1x / 2x / 3x (sheets and crops in build/agent_port13): title, the on-screen keyboard and menus
(cmp_kb.png: same layout, smoother glyph edges), the race HUD (cmp_hud.png), a Single Event race (cmp_3d.png:
geometry, sparks streaks and the red X signs sharper), the Silver Lake lake reflection at 2x (out_lake2/
shot_12000.png; render targets out_lake2/rt_*: 128x128 -> 256x256 reflection, 64x32 -> 128x64 gradient, rt_sheet.png),
a Crash-mode crash with spark streaks, point-sprite sparks and debris at 2x (cmp_sparks.png), the split-screen
Multiplayer race at 2x (out_mp2/shot_16000.png: both views, their HUDs and the seam in place), and 4x for speed.
Nothing broke. Expected differences, not fixed: post passes keep their native texel offsets (the blur chain and bloom
sample at native-texel spacing in larger images: slightly less blur per tap, no visible artefact); line primitives
stay 1 pixel wide; texture detail does not increase (the textures are the game's).

**Frame rates** (unpaced, Vulkan, the Single Event script, mean of the progress lines from frame 10800 to 13500, one
run at a time; i7-13700K + RX 9060 XT): 1x 209 fps, 2x 213, 3x 217, 4x (2560x1920) 227, widescreen 2x (1707x960)
186. The differences are the races' own divergence: the renderer is CPU / submission bound and the internal
resolution costs nothing measurable up to 4x.

**Widescreen** (`$B3_WIDESCREEN=1`): the game has the Xbox's own anamorphic widescreen, driven by the dashboard
setting, not an in-game option (no "widescreen" text in the XBE or in the extracted disc data, ASCII or UTF-16):
CGraphicsManager::Construct 0x3C8A0 sets m_widescreen (gm+0x0D) from
`XGetVideoFlags() & XC_VIDEO_FLAGS_WIDESCREEN`, OpenRenderWare adds video-mode flag 0x10, and SetView 0x2F380 /
SetSplitViews 0x2F480 then give every view ratio 16:9 (split screen 32:9 / 8:9) and aspect 1.2 / 1.62 / ... instead of
4:3 and 1.0: the 3D is projected 16:9 into the same 640x480 buffer, which a 16:9 TV stretches. Nothing else in src/
reads the flag, so the HUD, menus and movies are drawn for 640x480 and come out 33 % wider, as on the console. The port
now returns the flag from XGetVideoFlags (port/platform/xapi.cpp) and the backend widens its images by 4/3 (square
pixels: 853x480 at 1x, 1707x960 at 2x) and shows them at 16:9 (window and fit). Checked: race (out_ws2/shot_12000.png:
correct 16:9 perspective, the car and the world not stretched, the HUD stretched), menus (out_ws2/shot_9000.png,
stretched like the console's).

**Widescreen field of view (measured 2026-11-25): partly wider, partly cropped.** The game's 16:9 view is not "same
vertical view, more at the sides": SetView 0x2F380 sets aspect 1.2 for 16:9 (1.0 for 4:3), where a pure horizontal
widening would be 4/3 = 1.33. Measured on the same Single Event race frame (build/coord/fov/ws0_shot_13000.png 4:3 vs
ws1_shot_13000.png 16:9, 1x): the player's car is ~25 % of the width at 4:3 vs ~20.5 % at 16:9 (about 1.2x more view
at the sides), and ~120 vs ~135 px tall of 480 (the picture zoomed ~1.11x = 1.33/1.2, so about 10 % less view at the top
and bottom). This is the console's own behaviour, left as is. A "Hor+" option (send 1.33 for 16:9, keeping the 4:3
vertical view) would be a port-side override of SetView's aspect (split screen: SetSplitViews 0x2F480's 1.62 / 0.55
pairs likewise); check what else reads SGmView::aspect (LOD, culling, effects) before changing
it. Not done for On, by choice (user, 2026-11-25); Widescreen Fill widens from On's view (Hor+ from 16:9) and
documents those readers: "Ultrawide: Widescreen Fill" below.

The 16:9 projection with the HUD and menus kept at 4:3 is done since agent 18: "HUD and menus at 4:3 in widescreen"
below.

### HUD and menus at 4:3 in widescreen (agent 18, 2026-11-25)

Runs: build/agent_port18/run.ps1 (agent 17's runner with its own folders, `-exe b3port18.exe`), outputs in
build/agent_port18/out_<tag>/, aspect-keeping contact sheets with build/agent_port18/sheet.py (`--w`, `--cols`),
build/agent_port18/imgdiff.py (same-named shots of two runs). **Parallel Vulkan runs that share one `B3_CACHE` folder
corrupt each other** (a widescreen race came out white, a 4:3 one smeared): run them one after another or give each
its own cache. (Fixed by agent 42: cache files are written per process and renamed, "Stutter between menus and 3D
scenes"; a shared folder is now safe and saves every run's shader compiles.)

**Setting:** PC SETTINGS row **HUD / MENUS** (`[video] hud_layout`, `$B3_HUD43` = 0 / 1 / 2): **Stretched (original)**
(the console's look), **4:3 centred** (default) and **Edges**. Live; it matters only with widescreen on (the row
says `(widescreen only)` otherwise, and the draws are untouched). Enum `PortHudLayout` in port/include/port/settings.h.

**4:3 centred** (port/xd3d/draw.cpp `Hud43`, called by Submit after the scissor is known). The 2D is squeezed on the CPU
by 3/4 about x = 320, i.e. the game's 640-wide layout becomes an unstretched 4:3 area in the middle of the 16:9
picture. Which draws (per draw, then per primitive):
- the target is the 640x480 back buffer, and the draw is screen space: the 2D library's vertex program (handle
  `g_2dVSHandle` 0x4A1B94, batch2d.cpp Present2D; screen x = v0.x + c[191].x, read from the vertex copy and the
  constant) or XYZRHW fixed-function vertices. Every other program fails this: CompositeView's scene quad (vs 0x33,
  the scene target on stage 0), the bloom pass (vs 0x444), the world;
- the vertices are copied and each **primitive** is placed on its own: quads by 4, triangle lists by 6 (a rectangle) or
  3, strips split at the 2D library's degenerate joins (`.. d d | e e ..`), indexed draws as a whole. A primitive
  whose x spans the whole screen (<= 1 .. >= 639) is a full-screen layer and keeps the width: the front-end movie
  background (640x352 texture, x 0..640), the menus' grid / header and prompt strips, the dim overlays, fades and the
  crash flash (two quads y 16..240 / 240..464), the Impact Time letterbox bars. The rest moves to x' = 0.75 x + 80;
- a scissor narrower than the screen (scrolling lists, header text clips: `sc 172,16 ..`) is squeezed the same way.
- 2D-library draws into the **640x480 scene target** are labels at projected 3D points (split screen's "P1 5th" over
  the other player's car: font quads with the depth test, before CompositeView). Their place is right; each label
  (primitives within 8 px across and 6 px up / down, merged transitively) is squeezed about its own centre.
`$B3_DRAWLOG` frames print each 2D draw's decision (`hud moved N full M`, `hud full N`, `hud labels N`) and its first
six primitives' boxes (`seg a..b x lo..hi y lo..hi`).

**Edges** (port/hud/hudlayout.cpp `PortHudLayoutFrame`, called by D3DDevice_Swap): the same squeeze, plus the race
HUD's view rectangles widened by 106.7 (= (853.3 - 640) / 2, the extra 16:9 width in squeezed 4:3 units) on their
screen-edge sides. Every HUD widget sits at an anchor of its player's rectangle (CB3HUD::GetAlignPos 0x53BE0:
rectMin + g_hudAnchors[anchor] * size, read by CB3HUDComponent::Init 0x4E100 and by every slide-in / slide-out
transition 0x4E1B0), which CB3HUDManager::SetViews 0x53700 sets to x = 30 .. g_hudSafeRight (610) for each view. So
the left / right anchored widgets (POS, LAP, speed, boost bar, the EA TRAX box) land at the 16:9 edges with their 30
px margins, centre-anchored ones (YOU ARE .. BEHIND) stay, and all keep their shapes. The hook widens only sides that
still hold SetViews' values (a race's SetViews writes them again) and puts them back for the other layouts; the
widgets created before a change keep their place until their next transition (the menu is only reachable from the
front end, so a race always starts with the setting in force). Split screen: both views' outer sides (the
side-by-side layout's inner sides, half +- 30, stay). No src/ change, no override.

**Checked** (Vulkan, 1x, `B3_SHOTOUTPUT=1` = the window, 1707x960):
- widescreen, 4:3 centred: title, the on-screen keyboard, autosave prompt, save message, SELECT OPTIONS, garage,
  loading (RACE TRAINING, the event intro), race HUD, pause menu: out_final_c/out_*.png (sheet final_c_sheet.png),
  out_c1 (race at 12500: correct shapes, HUD in the 4:3 area), out_fe1 / out_fe2 (menus with movie backgrounds, the
  RACE TRAINING loading screen: backgrounds full width); Crash mode (intro panel, the crash flash, CRASH RESULTS,
  LOADING): out_crash1, out_crash2; split screen (B3_PADS=2): out_mp1 (both views' HUDs, each in its half's 4:3
  area), out_mp2 (the "P1 5th" label squeezed in place: label_cmp.png), out_mpres (RACE RESULTS);
- widescreen, Edges: out_e1 (POS top-left, LAP top-right, speed bottom-right, boost bar and EA TRAX bottom-left at the
  16:9 edges), out_mpe (split screen);
- the PC SETTINGS screen: out_pc1 (4:3 centred -> Edges -> Stretched live; the KEYBOARD row, BUTTONS AND TRIGGERS,
  back);
- widescreen off: out_new_ws0 vs out_base_ws0 (the unchanged build, b3port18base.exe): the same layout (the runs are
  not pixel-identical even between two runs of one build: movies and race timing); the race script exits 0, no traps.

Left as is: the frame lines and corner pieces that the 4:3 design runs off the screen's edge (the menus' header
underline x 0..608 with its corner at 608..640, the title's "A Criterion Games Production" strip at x 76..640) now
end at the 4:3 area's edge while the full-width strips beside them keep the width; the front-end movie shows a
32-pixel seam at its right edge in the widescreen picture (the movie is 608 pixels of a 640 texture: not from this
change). Not handled: other screen-space programs into the back buffer (RenderWare's Im2D shaders) if a screen
uses them (none seen in the screens above).

**Debug aids added:** `$B3_DUMPTEX` + `$B3_DRAWLOG` (above); the start-up line names the internal resolution
(`graphics backend: vulkan, internal resolution 1280x960 (x2, x2), shown at 1.333:1`).

### Takedown trophies list and Crash Nav (agent 23, 2026-11-25): five src/ draft bugs, the 4:3 clip

Runs: build/agent_port23/run.ps1 (agent 22's runner plus `-hddFrom <dir>`), outputs out_<tag>/, sheets <tag>_sheet.png;
ground truth from the original in xemu (build/agent_port23/trophies.keys, nav.keys: crash.keys' boot steps, then
Driver Details -> Rewards -> Trophies / World Tour -> Crash Nav; runs build/xemurun/runs/20261125_222545_b3_mvp,
20261125_223156_b3_mvp). Scripted routes: Trophies = `-hddFrom build/agent_port15/hdd_save1` with
`2400:start,2700:a,3100:a,3500:a,3900:down,4000:down,4100:down,4200:down,4500:a,5000:down,5250:a,5950:a` (tabs: down
at 7000 / 7500 / 8000); it is the same list widget (C_vt_003AB520, mode 4 with the goal slot) as the "... TAKEDOWN
ACHIEVED" award screen. Crash Nav crash junctions (fresh HDD): `B3_POKE=3900-4400:44D01F:1:49` and
`2400:start,2700:a,3000:a,3300:a,3600:up,3700:a,4100:a,4500:a,4900:left,5300:a` (Silver Lake, Trailer Trash).

src/ fixes (all behaviour, from the disassembly; tuscore before/after, 0 lost):
- **C_vt_003AB520::Select 0xEAA10** (recordlist.cpp, 109 -> 103): SetupPanelEx 0xFAD30 takes anchor = ESI, pivot =
  EDX, size = ECX; the draft passed the list panel's size (308, 232 / the m_108 height) as its anchor, so the frame's
  top sat at y = 232 (the third row). Now anchor (selected bar's right end, 120.95), size as the game.
- **C_vt_003AB520::Setup 0xE9DA0** (263 -> 217): the tab labels are allocated on layer `m_layer + 1` (`inc eax` before
  each second Alloc, 0xE9F79 ..); the draft used `m_layer`, so the half-transparent tab bars were drawn over the labels:
  every tab text came out at half brightness (selected (107,117,129) instead of (228,240,255) in xemu).
- **CB3SatNavComponent::UpdateEntryView 0xDB4E0** (satnav.cpp, 872 -> 843): FeSetPulseRect 0xD7E00 (anchor = EDX,
  size = ECX) and CFeFlashSprite::Init 0xD7610 (anchor = EDI, pivot = ESI, size = ECX) had anchor and size crossed at
  all six call sites of the function (0xDB762, 0xDBDA0, 0xDBDF9, 0xDC0B9, 0xDC2FF, 0xDC3AB): the event markers on the
  Crash Nav map (the orange crash-junction sign, the start flag) were drawn map-point-sized (300-500 px) over the top
  left corner instead of ~25 px at their junctions. And the junction preview (the movie panel, g_fe4A1D58) ends its zoom
  at scale 1.0 (0x3B168C, 0xDBC2E), not (0, 0): it vanished the moment it reached full size.

Port (port/xd3d/draw.cpp `Hud43`, 4:3 centred only): the console's screen edge becomes the 4:3 area's edge. A draw
whose primitives are all moved gets its scissor clipped to x 80..560; in a draw that also holds a full-width layer, a
moved primitive wholly outside 0..640 is made degenerate. Crash Nav's map tiles (x 0..1231) and its zoom no longer show
in the side areas. Edges keeps the whole picture (its race HUD lives there), so the Crash Nav map still spills there.
Checked: Trophies (out_tro3 vs xemu 113.jpg), Crash Nav event lists (out_nav4, out_cr5: preview stays), widescreen
menus with movie backgrounds and the race HUD (out_race1), the race script exits 0 (out_race0, out_race1).

Lead for the matching project: the harness does not see crossed pointer arguments of one frame (stack-slot rows) nor a
wrong layer constant in a NONMATCHING function; SetupPanelEx has ~40 call sites, CFeTexDict::Alloc ~380 (`inc eax`
layer + 1 vs src `m_layer`) that were not audited here.

### Ultrawide: Widescreen Fill (agent 24, 2026-11-25)

Runs: build/agent_port24/run.ps1 (agent 23's runner, `-exe b3port24.exe`, own cache per tag), batch1-4.ps1 (parallel
scenarios), ini_*.ini (the settings each run uses through `-ini`), outputs out_<tag>/, sheets <tag>_sheet.png.

**Setting.** WIDESCREEN has a third value: **Off (4:3)** / **On (16:9)** / **Fill** (`[video] widescreen=0/1/2`,
`$B3_WIDESCREEN=2`; enum `PortWidescreen` in port/include/port/settings.h). Fill is the dashboard flag (m_widescreen,
as On) plus the output's real aspect, clamped to 16:9 .. 4:1: the chosen resolution's, else the window's / the
desktop's in fullscreen (port/gfx/gfx.cpp `FillAspect`). On a 16:9 output Fill is On exactly; a narrower output gets
the 16:9 picture letterboxed. The menu row reads `Fill (2.39:1)` with the shape in force. Live like the rest: the
backend re-sizes at once, the views and the 2D follow at the next frame. In Native it follows window resizes, and
also under a fixed factor (`$B3_RES_SCALE` / scripted runs: scale X = factor x aspect / (4/3)), so a scripted run can
test any shape with `B3_WIDESCREEN=2;B3_RESIZE=<frame>:<w>x<h>` (out_fixfill: 1707x960 -> 2580x1080 = 3440x1440's
2.389, `internal resolution 1147x480`). A fixed resolution in a window larger than the desktop is clamped by
PortWindowApplySize keeping its shape (3440x1440 on the 3440x1440 desktop became a 3211x1344 window, 2.389:1).

**Render targets.** Nothing new: the back buffer stays 640x480 for the game and holds the picture anamorphically
(like On, X widened by aspect / (4/3) in the backend), so every render target, the scene target, the blur chain and
every full-screen pass (CompositeView, bloom, fades, the crash flash, the Impact Time bars, the radial blur) already
covers the full width (out_crashb/out_12950.png: the crash flash over the whole 21:9 picture).

**3D (Hor+ from On).** The views' shape is written by SetView 0x2F380 / SetSplitViews 0x2F480 into each view slot
(g_graphicsManager + 0x90 + n x 0xA0, CViewCamera 0x4D6200 / 0x4D62A0): +0x74 the ratio (CViewCamera::m_aspect) and
+0x70 the view-window scale (m_windowScale). CViewCamera::Update 0x1C8A60 makes the RenderWare view window from them
every frame: x = tan(fov / 2) x scale, y = x / ratio. The game's pairs: 4:3 (4/3, 1.0); 16:9 (16/9, 1.2); split
top / bottom (8/3, 1.35) and (32/9, 1.62); side by side (2/3, 0.55) and (8/9, 0.75 = g_k3A55F8). (The SGmView names in
carmeshdraw.cpp, `aspect` at +0x70 and `ratio` at +0x74, are the scale and the ratio.) Fill multiplies both by k =
aspect / (16/9): y is unchanged (On's vertical view), x widens to the display (each split half too: top / bottom
halves become 2 x aspect wide). I chose Hor+ from On rather than from 4:3 so that Fill equals On on a 16:9 display and
nothing changes for 16:9 players; the difference from a 4:3-based vertical view is On's own 10 % crop (the "Widescreen
field of view" note). Done in port/render/wideviews.cpp: the real CGraphicsManager::SetView / SetSplitViews call the
originals (renamed `SetView_Xbox` / `SetSplitViews_Xbox` by function-like macros in the partial override
port/src/render/viewsetup.cpp; a member cannot be redefined after the class, so the members live in a second port
file and the override only exports two forwarders) and then apply Fill; a per-frame pass (PortWideViewsFrame, from
PortHudLayoutFrame in D3DDevice_Swap) re-applies it after a resize or a settings change and restores the game's pair
when Fill is left. Values are recognised by what they hold (one of the game's three 16:9 pairs, or what the pass
wrote), so InitBlurEffects' internal SetView(0) and any other writer are caught too. Log line (once per change):
`Widescreen Fill x1.3438: views 2.389/1.613 ... LOD x1.34375`.

What reads the views' shape, and how it fares:
- RenderWare's frustum (culling) comes from the view window (RwCameraSetViewWindow), so it widens with the picture;
  no pop-in seen at the 21:9 edges (signs, fences and buildings run to the edges in out_race3440, out_fe3440). The
  world stream's other frustum, g_graphicsManager+0x680 (FrustumTest 0x1B23F0, SphereInFrustum), is built by
  BuildFrustumPlanes 0x1AF280 only for the cube-map faces and the reflection (callers 0x3FC28, 0x400CC) and the replay
  camera's shot choice (0x166311 .. 0x166E53, ratio from its context +0x74): none is the main view.
- The level of detail does NOT follow the picture: the views' +0x90 (g_invViewWidth 0x4D6290 / g_invViewWidth2 0x4D6330
  = 1 / view-window x, written after each Update by oneplayerstage.cpp, app/carviewer.cpp, splitscreenstage.cpp, carview.cpp)
  multiplies g_lodSwitchDistances 0x4D61D8 (15 / 30 / 60 m, DrawModel 0x18DE00's car LOD) and 0x4D61E4 / E8 (20 / 80
  m, the traffic models). A wider window would drop cars to lower detail k times nearer although they cover the same
  pixels. Fill multiplies the five distances by k (they are written as constants by gameobj.cpp's race set-up and
  InitBlurEffects' SetBlurTimes; the per-frame pass recognises them). On's own 1 / 1.2 stays as the console has it.
- Projections through the view window: the sun flare, the speed streaks (render/streaks, cam->viewWindowX / Y), the
  front end's 3D (fe3d, g_currentView->m_viewWindow), the texture projection (TexProjection from m_invWindow, the
  reflections): consistent by construction.
- The boost blur (ComputeBoostFx 0x179C90) scales its x extent by 1 / scale and its y by ratio / scale x 0.75: in
  screen fractions, so the same blur in pixels; y is unchanged by Fill.
- The radial blur, the crash flash and fades are screen-space full-width passes: full width.

**2D.** Hud43 (port/xd3d/draw.cpp) is generalised to the picture's aspect: squeeze s = (4/3) / aspect about x = 320
(x' = s x + 320 (1 - s); 0.75 and +80 at 16:9, 0.5581 and +141.4 at 2.389:1), scissors likewise, and 4:3 centred's
console-edge clip at 320 (1 - s) .. 640 - that (80 .. 560 at 16:9). Edges (port/hud/hudlayout.cpp): the HUD
rectangles' outer sides widen by 320 x (aspect / (4/3) - 1) (106.7 at 16:9, 253.3 at 21.5:9); the hook now remembers
the widening it applied, so a change of aspect re-widens. Stretched stretches the 640-wide 2D over the whole picture
(as asked: the original's look, now 79 % wide at 21:9).

**Menu backgrounds: fill with crop.** The full-width layers keep the whole width (fades, dims and bars are flat, the
grid strips tile). A full-width primitive at least 300 game pixels tall from the 2D library (the front end's movie
background, 640x352; loading pictures) would come out k x more stretched than On's already 33 % stretched picture, so
Hud43 crops its texture's v range about its centre by k: the picture keeps On's proportions and loses ~13 % at the
top and at the bottom at 21:9 (the menu movies are blurred backdrops; nothing of the layout is cut). 16:9 with bars
was the other option: the menus would look like On pillarboxed, but the bars would also frame the fades and every
screen that mixes the movie with the front end's 3D, and the black sides look like a fault on an ultrawide display.
The 300-pixel limit keeps the crash flash's two halves (224 tall), strips and bars uncropped. Draw log: `hud full N
cropped M`.

**Checked** (Vulkan, `B3_SHOTOUTPUT=1`; Fill at 3440x1440's shape = the clamped 3211x1344 window, internal 3440x1440,
and at 2560x1080; out_<tag>/out_<frame>.png):
- race, 4:3 centred: out_race3440 / out_race2560, cmp_fill_on_12500.png (Fill above, On 1920x1080 below at the same
  frame: same vertical view, the car the same size, more at the sides; HUD in the central 4:3 area); Edges:
  out_edges2560 (POS / LAP / speed / boost at the 21:9 edges, the same margins as On's Edges);
- front end: fe3440_sheet.png (title, on-screen keyboard, autosave / save prompts, SELECT OPTION with the movie, Single
  Event options, race HUD, the radial blur full width);
- Crash mode (crashb_sheet.png: the event loading screen, intro, the crash flash full width, CRASH RESULTS);
- split screen (`B3_PADS=2`, mp3440_sheet.png): both halves at 4.78:1, correct shapes, each HUD in its half's 4:3
  area, the "P1 5th" label in place;
- PC SETTINGS (pc_sheet.png): On -> Fill (2.37:1) -> Off (4:3) -> On -> Fill, live; HUD / MENUS shows `(widescreen
  only)` with Off;
- 1920x1080 On unchanged: out_on2 vs agent 23's build b3port23.exe (out_onbase), on_base_vs_new_9000.png /
  _12500.png: same layout and projection (differences are movie frames and run-to-run race drift); the squeeze is
  exactly 0.75 / +80 in float at 16:9;
- regression: the Single Event race script exits 0 with default settings (out_regress: 640x480 as before) and in
  every Fill run; no traps.

Left as is: the frame lines that the 4:3 design runs to the console's edge end at the 4:3 area's edge (agent 18's
note) with a wider gap to the full-width strips at 21:9; Stretched at 21:9 is very wide (by definition). Not checked
in a run: real borderless fullscreen at 3440x1440 (the same path as a Native window of that shape), Impact Time's
letterbox bars (flat full-width quads, full width as in On), the side-by-side split layout.

### Game flow at the end of events (agent 14, 2026-11-25): the results screen's Continue, the 30 Hz mode

Runs: build/agent_port14/run.ps1 (agent 12's runner plus `-pads`), outputs and contact sheets in
build/agent_port14/out_<tag>/; watches with `B3_WATCH` (hex VAs every 300 frames).

**Single Event -> Crash froze after the totals: a src/ draft bug, not the port.** How an event ends (single-race
modes 0x3A9170 / 0x3A93E8 / 0x3A9650 / 0x3A9C40, slot 2 = C_vt_003A9170::V02 0x26050, state in mode+0x40): state 3
(racing) -> all local racers done -> state 4: CB3HUDManager::Setup, Func_72A30 makes the results screen
g_screenMgr.m_s0D90 (C_vt_003AC0A4, 0x55A120) current, NotifyLeader sends the player flows message 0xC (the after
clip, flow sub-state 13). The screen plays its tally rows (phase 0 -> 1 sends the flows 0x19 = sub-state 6, the live
"framing" camera that looked frozen), then phase 2 sets the fade result `g_fe_557A68 = 0x40` and screen phase 3
(0x72D92 / 0x72DAA). CFeFade::Update (0x636D0) ends the fade and hands the result to the menu flow's current
state: g_menuFlow.m_state030 (C_vt_003AC148, the in-race state) -> FlowOptionsResult 0x674A0 with code 0x40. In the
game, code 64 (0x40: byte table 0x67620, `add ecx,-6; cmp ecx,0x47`, index 3 -> 0x675CA) calls
C_vt_003A9170::Func_26C20 0x26C20 when the session's mode answers slot 36 (+0x90) with 6: m_51 = true, the owner
task's OnQuit, g_menuFlow -> 0x94413EA3518C496C (the Continue / Retry menu), g_752D80/81 cleared. **The src draft has
`case 65:`**, so the result fell into the default and the mode stayed in state 4 for ever (watched: mode
0x4D4C9C = g_multiRules3 (vtable 0x3A9170) +0x40 = 4, g_752D80/81 = 1, g_menuFlow current 0x5671A0, no screen). The
fix (one character): src/frontend/flow/inevent.cpp `case 65:` -> `case 64:`. The harness calls 0x674A0 a MATCH
because the switch's index table is data after the function, which the diff does not compare. Verified with a
temporary port/src override (removed again; copy in build/agent_port14/override/): Crash -> totals -> Continue /
Retry menu -> autosave -> Crash $ totals -> Single Event (out_cr5); Retry restarts the crash event (out_crretry).
Only the crash modes take this branch: the mode objects whose slot 36 returns 6 (CB3GameMode::Ret6 0x15600) are
vtables 0x3A9170, 0x3A93E8, 0x3A9650, 0x3A9C40 and 0x3AA130 (Single Event Crash uses g_multiRules3 0x4D4C9C, vtable
0x3A9170). Race, Road Rage and World Tour races leave their results another way and worked without the fix too
(controls with the old exe: out_race0, out_wt0); with it they still do: Single Event Race (out_race2: results,
Continue / Retry, Burnout points, takedown totals, Single Event), Road Rage (out_rr1), a World Tour race (out_wt1:
"you didn't win a medal", save prompt, points, back to Crash Nav, the next event). Time Attack has no end by design (laps continue until Quit from the pause menu,
out_ta1). It was not port-side: the audio streams, the screen manager and the flows all did what the game does.

**Split-screen total time 7:32 for ~12,600 frames is right (game time); the port's clocks are not.** The game has a
30 Hz mode: CB3Game::UpdatePreSimulation 0x16EF0 mirrors `saverRequest` (+0x2E1ED, set by the split-screen stage and
whenever the HUD is hidden: crash / Impact Time cameras, results screens) into `saverOn` (+0x2E1EE) and render state
0x7F = D3DRS_PRESENTATIONINTERVAL (0x80000002 TWO_OR_IMMEDIATE, else 0x80000001), and the frame loop then calls
CFrameTimer::Update(2, 8) instead of (1, 4) (gameobj.cpp, CB3Game::Update): two 1/60 s steps per Swap. Watched in a
split-screen run (out_mp1): 0x4D538C = 0x00010101, D3D__RenderState[0x7F] (0x35FD54) = 0x80000002, frameSteps
(0x4D53AC) = 2, frameDt (0x4D53B0) = 1/30 for the whole race. So 7:32 = 27,120 steps = 13,560 Swaps at 2 steps each, the
length of the race in agent 12's mp1 run (start ~12,000, results by 25,900); best laps (2:06) match a single-player race's (2:11-2:16). Single player: the
race clock is steps / 60 (Time Attack, car stopped: 8,000 frames = 2:13.33 exactly), 1 step per Swap except the
30 Hz moments (crashes, results). On the Xbox a 30 Hz Swap waits two vertical blanks; **the port counts every Swap as
one**: PaceFrame (device.cpp) paces Swaps at 59.94 Hz, so in a normal paced game split screen, crash cameras and the
results screens run at **2x speed**; the virtual clock (PortQueryPerformanceCounter) and the null audio output
(48000 / 59.94 per Swap, mixer.cpp) run at half the game's rate there (no effect on the simulation: the timer's minimum
of 2 steps decides). Fix (for the owners of device.cpp / mixer.cpp, not applied): count vertical blanks per Swap from
`D3D__RenderState[0x7F] & 0x7FFFFFFF` (0/1 -> 1, 2 -> 2, 4 -> 3, 8 -> 4); pace `period * blanks`; the virtual clock
and the null audio clock follow the blank count instead of the Swap count (`PortVblankNumber()` beside
`PortFrameNumber()`); scripted input stays on Swaps. With VSync on, a Vulkan FIFO present waits one refresh, so the
same count applies there.

**Not checked:** a medal / unlock screen (the scripted cars finish last), a multi-race series event, Road Rage /
Race Retry (Crash Retry works and shares the menu). (Medals, unlocks and a series: agent 15 below.)

### World Tour progression (agent 15, 2026-11-25): medals, unlocks, save / load, the menus' title bar and selection bar

Runs: build/agent_port15/run.ps1 (agent 14's runner plus `-hdd <name> -keep`: reuse a saved HDD folder),
bg.ps1 (copies a saved HDD and runs in the background), crawl.ps1 (Driver Details crawl), saveedit.py (edits and
re-signs a port save slot); outputs and sheets in build/agent_port15/out_<tag>/. Saved HDDs: hdd_save1 (one gold),
hdd_win2 (two golds, the 10,000-points car, a bronze Road Rage after elim1).

**Winning in a script (pokes, all from src/).** The player's finishing place is the short at **0x73B8A0**
(`g_player0Result` = racerPool[0] + 0x16D0, include/game/racers.h: g_raceState 0x73A184, racerPool at +0x4C, 0x27E0
each): CRacer::Retire 0x18E050 (src/vehicle/vehiclemodel.cpp) copies the racer's progress there and, for a finish,
stores the finish counter (g_raceState + 8 = 0x73A18C). Func_61FC0 0x61FC0 (src/frontend/raceresults.cpp) then lays
the results out from it (Func_61420: place 1/2/3 -> gold/silver/bronze heading and `m_C4`, which
SelectEventOrVehicle 0x1DFC0 turns into the event's medal level) and CSeries::Score 0x2D6C0 (src/track/championshipchallenge.cpp)
adds the series points from it. So `B3_POKE=<race start>-<after results>:73B8A0:1:1` (held: written after every Swap
of the range) makes the player win whatever place the race gives it; nothing else changes (the AI finish order and the
HUD's live position stay). Other pokes used: g_eventUnlocked **0x44D01F** (73 bytes, include/assets/events.h; 49 = every
event up to the Far East) opens the Crash Nav events and regions in the live tables, g_carUnlocked **0x44CFC8** (67
bytes, profile.cpp) the cars, the profile's Burnout points total **0x44CB60** (g_profile 0x44CB20 + 0x40,
AddClamped 0x1B6F0; `B3_POKE32=3700:44CB60:26AC` = 9,900) to cross the 10,000-points car award, and the profile's
event levels **0x44CEA6 + event** (+0x386, SSelectView in profile.cpp; 255 = not played, 1-3 bronze-gold) to
make the next ApplyProfile unlock events (the "N new events unlocked" banner). Live-table pokes (0x44D01F, 0x44CFC8)
are overwritten by the next ApplyProfile; poke them after the profile is loaded (frame 3700 in the scripts below).
build/agent_port15/events.py lists the 73 events (id, kind, rank, profile byte addresses).

**What a scripted player meets, checked from the screenshots** (all Vulkan, unpaced, muted):

| Screen / event | Result | Run |
|---|---|---|
| World Tour race won (gold): "Congratulations! You won a gold medal", 1st place, "3 new events unlocked", autosave, Burnout points, takedown breakdown, Crash Nav with the new Downtown events marked NEW | OK | win1, win2 |
| 10,000 Burnout points: "Target achieved", the "10,000 Burnout points" garage reveal of the awarded car | OK | win2 |
| Bronze Road Rage (a legitimate 2-takedown run): "Totaled! Nice work! You won a bronze medal", "Advanced takedown achieved" trophy screen | OK | elim1 |
| Face-Off (Continental Run, a sports car from the poked garage): race, "You won", autosave, points | OK | fo2 |
| Grand Prix (Silver Lake Compact GP): intro, stage 1, the STANDINGS table, stage 2, stage 3 | OK until the scripted car sticks on a road-works barrier in stage 3 (no end screen) | gp2 |
| Kings of the Road GP | car stuck against a barrier from the start (script, not port) | gp1 |
| Eliminator (Silver Lake, muscle car): "Eliminated! 6th place", autosave | OK | elim1 |
| Burning Lap (Waterfront, the special-series hot rod): medal-time intro, lap timer, target time steps 1:30 -> 1:50 | OK until stuck at a barrier | bl1 |
| Crash event (Silver Lake "Trailer Trash"): targets, junction, Crashbreaker countdown, crash results with the replay behind them, Crash $ totals, autosave | OK | crash1 |
| Europe / Far East maps (Winter City, Frozen Peak, Alpine, Continental Run, Island Paradise, Tropical Drive ...) | OK | nav1 |
| Save / load: quit, restart with the same B3_HDD, Load Profile shows the slot's stats, "Load successful", progress kept (medals, unlocks, garage) | **fixed** (port) | load5 |
| Every menu's title bar (blue arc, band, right-hand caption: SELECT OPTION, LOAD PROFILE, SELECT REGION / LOCATION / EVENT ...) | **fixed** (port build) | hd1 |
| Every menu's selection bar (the bracket arrows on the selected item: main menu, profile list, Crash Nav event list ...) | **fixed** (port) | hd2 |
| Driver Details: Progress (race / crash / total tabs), Rewards (trophies, garage, signature takedowns, special-event postcards, crash headlines), Records (race / crash / team crush), Profile, Settings (gameplay, audio, controllers, EA Trax jukebox), Training, Extras | OK, except the Trophies page below | dd3, set1, trax1 |
| Driver Details -> Rewards -> Trophies: a solid light-blue 70x110 rectangle over the right end of the title bar | a src/ draft bug in DrawListConnectorLines 0xEC2E0 (agent 16, below) | dd3, tro1 |

**Fixed, port side:**
- **Saved profiles never loaded** (two bugs, port/platform/xsave.cpp and xapi.cpp). (1) CSaveDevice::CountSaves 0x1B4520
  and FindSave 0x1B45E0 (src/cg1/fs/savedevice.cpp) read GetLastError() after a successful XFindFirstSaveGame /
  XFindNextSaveGame and stop unless it is ERROR_SUCCESS; the port's FillSave had failed an fopen on "." / ".." first,
  so the save was never counted (no Load Profile prompt). The finds now SetLastError(ERROR_SUCCESS) on success.
  (2) FindSave converts the found name with its counted length (`WideCharToMultiByte(.., len, title, MAX_PATH, ..)`,
  0x1B4689) into an uninitialised stack buffer and strcmp's it with "Profile 1"; CreateSave 0x1B47F0 does the same the
  other way into WCHAR[MAX_GAMENAME]. Win32 does not terminate a counted conversion, so the names carried stack
  garbage and every slot showed "Empty". xkernel.h now maps both onto PortWideCharToMultiByte /
  PortMultiByteToWideChar (xapi.cpp), which terminate a counted conversion when the buffer has room (the Xbox
  evidently behaves that way: the game works there).
- **The title bar of every menu was missing** (the band, its two lines, the blue arc, the right-hand caption and the
  medal / arrow icons). src/frontend/widgets/heading.cpp defines its 12 layout floats (`float g_fe_570730;` ..
  0x5707C0) without address comments, so tools/portbuild.py's addressed-globals transform left them as zero
  port-side variables while the XBE's storage at 0x570704.. (filled by the replayed .CRT$XCU initialisers) went
  unread: CFeTitleSprite::SetupFull 0xC7F10 built the backdrop with size (0, 0) (watched: sprite 0x4652C0 size 0,
  invSize inf). portbuild now also takes the address from an identifier that spells it (`g_fe_570730`,
  `NAME_ADDR_RE`; 18 definitions: these 12, bottompanel.cpp's 5 (0x571268..), g_4A52B2). build/agent_port15/
  dupscan.py + dupdefs.py list every src-object data symbol whose name symbols.csv (or the name) places in the Xbox
  data range: 132 left, all with initialisers equal to the game's (statics with constants) except those the TU
  initialises itself (s_signStyle, g_scrapeTypes, g_feGlyphUv) and RW's own file statics.
- **The selection bar was invisible in every menu**: DrawFeBar 0xFB900 (src/frontend/render/barsprite.cpp) reads the UV table
  `g_feBarUV` (0x57284C..0x572874, filled at start-up), declared with the address on the comment line above the
  extern, so tools/portdata.py gave it a zero stand-in and every bar sampled texel (0, 0). port/gamegaps/
  data_alias.cpp declares `extern float g_feBarUV[12];  // 0x0057284C`, which portdata turns into an absolute
  symbol. Other unaddressed stand-ins left (build/port/b3port15.map, data__standin_*): g_bfSignStyle[8]
  (DrawBoostGlow's shadow offsets: the boost pop-up's text shadow may be missing), g_trafficLights (a dummy `this`),
  the HUD layout `k*` constants (dynamic initialisers, fine).

**Open:** the Trophies page's blue rectangle (draws 368174-368178 of out_tro1: untextured SELECTARG1 quads in
colour 0xFF365991; one 70x110 lands over the title bar; possibly the trophy picture's backing panel placed by an
unaddressed layout value, or the Xbox draws it too: needs an xemu screenshot of Driver Details -> Rewards ->
Trophies). The scripted car gets stuck on road-works barriers on several tracks (Kings of the Road, the Compact GP's
third stage, Waterfront), so a whole GP or a Burning Lap result was not reached; Preview Lap was not run.

**Debug aids added:** `$B3_POKE` takes `<frame>-<last>:..` (held: written after every Swap of the range);
`$B3_POKE32=<frame>[-<last>]:<va>:<dword>`. Note: `$B3_SCREENSHOT` keeps only the first 32 frames (the run exits at
the last of them) and `$B3_INPUT` at most 256 presses / 2047 characters.

### Port data audit (agent 16, 2026-11-25): tools/portdatacheck.py, statics at their Xbox storage, the Trophies bars

```sh
python tools/portdatacheck.py [--map build/port/b3port16.map] [--jobs 8] [--refresh-refs] [--summary]
```

**The checker.** Candidates: every data symbol of the final link's map (publics and the statics section) defined by
a src object, a generated stand-in (`data__standin_*` / `native_*`), a data trap, or a port object whose name has a
game address. Address sources, best first: the owning file's same-line comment, config/symbols.csv (not for statics:
their names repeat across TUs), other files' comments, port/ address externs, the game code's references (every
harness build's MATCH pairs and high-confidence NONMATCHING rows, datacheck.py's machinery: our operand resolved to
`symbol + offset` in the harness map, the vote is `game operand - offset`; cached per build in
build/port/portdatacheck_refs.json, ~1 min cold with 10 jobs, seconds warm), a comment-only line above the
declaration, the name (`g_fe_570730`, `g_ps3E8288`), harness comments. Then the game's start-up bytes (XBE image +
the evaluated .CRT$XCU writes; DIR32 pointer slots compared as zero / non-zero) against the port's initial bytes
(read from the exe): BUG (game non-zero, port zero, no fill entry, no `??__E` dynamic initialiser), DIFFERS, DYNINIT,
FILLED, SAME, BSS, PORTVAL (port value, game zero: function-local statics the game builds on first use), UNKNOWN,
LOCAL (statics without an address, header constants listed once with a count). `BUG?` / `DIFFERS?` = the address
comes only from a comment line above (in all 4 cases seen, another object's: `s_boxPos` under "the text box
(0x4057B0..) and the values derived from it (0x56EE18..)", kRowChoices0, s_boostVerts, s_monthIds). Column `shared`
lists the object's other names, absolute or (`port:`) other port-side copies: a split object whatever the class.
-> build/reports/portdatacheck.tsv; portbuild `--data` prints the summary after the last link.

**First run (b3port15):** 529 rows: 19 DIFFERS, 1 UNKNOWN (g_trafficLights, a dummy `this`), 24 DYNINIT, 5
PORTVAL, 1 FILLED, 226 SAME, 33 BSS, 220 LOCAL, 14 split. No zero stand-in with an initialised game object was left
(agent 15's title bar / selection bar fixes had taken the two of them), but:
- **g_bfSignStyle** (DrawBoostGlow 0x4B4D0, src/render/hudboostbar.cpp) is **s_signStyle[0]** (src/hud/hudcomponent.cpp,
  static, 0x54F510; the game reads 0x54F510..0x54F52C at 0x4B4DC..0x4B5AD). Not an initialised-data bug: the object
  is .bss, the HUD fills it at run time, but the port had two copies, the HUD writing its static and the pop-ups
  reading a zero stand-in, so the boost pop-ups ("Concrete Kiss! 25") had no text shadow (colour 0, offset 0).
  Watched after the fix (race2, frame 13300): 0x54F510 = (0, 0, 0, 0.25) colour, (2.2, 2.2) size, (1.2, 1.2) pad;
  the shadow shows (out_race1/shot_13400.png vs out_race0, the old exe).
- **File-scope statics whose src initialiser is not the game's** (all .CRT$XCU-built in the game, so the matching
  project never compared them): seven online-screen text boxes `CVec2(0.0f, 168.0f)` (or 120) where the game has
  x = 320 (s_errPos / s_waitPos 0x405E90 / 0x405EB0, s_joinBoxPos 0x405930, s_boxPos 0x404D30 / 0x405630 /
  0x404EA0, s_textAnchor 0x4060F0); **kRowWindow** 0x570D04 = 0.1 (bits 0x3DCCCCD0, = `1.0f - 0.9f`) and
  kRowWindowInv 0x570CD4 ~ 10 where src has 0.4 / 2.5 (C_vt_003AB5A0::Slot0 0xCC440's prompt-row stagger: the rows
  slid in four times slower); 1-ulp differences of computed constants (kIntroDiv, kIntroT8/T9, kBarFadeLen,
  s_pitchRange).

**Fixes (port side, generic):**
- `tools/portbuild.py` addressed-globals transform: a **file-scope static** with an address (same-line comment or a
  name that spells it) of a plain type (builtins, CVec2/3/4, __m128, a src/include struct or class without bases or
  virtuals) becomes `static T &x = *(T *)0x..;` (arrays `static T (&x)[N] = *(T (*)[N])0x..;`). VS 2022
  constant-initialises such a reference (no `??__E`, so it is valid before the .CRT$XCB fill), internal linkage
  stays (two TUs' `kPanelX` stay apart), and the value is the XBE's + the .CRT$XCU replay's, as for every other
  addressed global. 221 statics redirected (the .addressed manifests have `static` rows); unsized arrays and
  non-plain types are skipped (s_buttonUV, s_glowVel*: SAME anyway).
- portbuild also takes a src definition's missing address from port/ address externs, and a static's from
  `// PORT-STATIC <src path> <ident> 0x<addr>` lines under port/ (port/gamegaps/data_alias.cpp had three for
  messagebox.cpp; none is needed since src/ builds these constants as the game does, 2026-12-29).
- port/gamegaps/data_alias.cpp: `extern float g_bfSignStyle[8];  // 0x0054F510`.

**After (b3port16):** 301 rows: 4 DIFFERS? (the comment-above false positives), 1 UNKNOWN, 3 DYNINIT, 5 PORTVAL,
1 FILLED (g_boostCfgPath, the two-objects-one-name case: filled from 0x3EC080), 92 SAME, 14 BSS, 181 LOCAL; 7
split (kBarSlide 0x570C8C: a symbols.csv-only static in messagebox.cpp and a commented one in profilemessagebox.cpp,
both read-only; kFlowMovieA/B vs kPlayMovieA/B and the port's own RenderWare defaults table: equal constants;
s_up / s_back: function-local, overlapping only through the gap-based size). Checked: Driver Details crawl (16
pages), a World Tour race to frame 17150.

**The Trophies rectangle is not a data bug.** It is DrawListConnectorLines 0xEC2E0 (src/frontend/widgets/recordlist.cpp,
NONMATCHING 222): every CFeBarSprite::Setup(anchor, pivot, size, ..) call but index 0's first (vertical) bar passes
the bar's position as its size and its size as its position (the game's: 0xEC411 / 0xEC50F / 0xEC5AF / 0xEC63B /
0xEC6B7 / 0xEC733 / 0xEC7C2 / 0xEC888; `[ebp-8]` = position is always the last push). Index 0's right bar became a
68x111 box at (543, 41) (size = (row x + 38, row y), position = (panel width, 1.9)) instead of the 1.9-high
connector from the selected row to the panel; the side bars of rows 1-3 were the same kind of box. The harness
score does not see it (crossed stack slots of one frame). Verified with a temporary port/src override (removed
again): the four Trophies rows show the caption and the connector lines (build/agent_port16/tro2_sheet.png), the
crawl's other pages unchanged. **The fix belongs in src/**: swap `anchor` and `size` in FLU_LEFT_C, FLU_SIDE and the
index 0 right bar, index 1/2, index 3 (m_108 != 0) and mode 1/2 arms (24 lines; build/agent_port16/override/
widgets/recordlist.patch, made by build/agent_port16/patch_flu.py); re-score widgets/recordlist afterwards.

**For the matching project (comments / values):** src/frontend/render/barsprite.cpp `g_feBarUV` (address on the line above,
agent 15); src/render/hudboostbar.cpp:1370 `extern float g_bfSignStyle[8];` has no address and is a second name
for hudcomponent.cpp's `s_signStyle[0]` (0x54F510); messagebox.cpp:263-265 kRowWindow / kRowWindowInv / kHoldInv
have no address comments (0x570D04 / 0x570CD4 / 0x570C88) and wrong values (0.1 / ~10 / 2.5); the online text boxes
above (x = 320, not 0); the comment-above statics (put each object's own address on its line: online/newsandterms.cpp and
accountdetails.cpp s_boxPos, gamefilter.cpp kRowChoices0, aftertouchicon.cpp s_boostVerts, accountdetails.cpp s_monthIds 0x392D28);
symbols.csv `s_helpAnchor` 0x405188 (512, 96) vs the src comment 0x405180 (64, 304), which the XBE confirms;
symbols.csv `kPanelX` 0x570E28 is onscreenkeyboard.cpp's, medalprogress.cpp's is 0x57119C.

### PC settings (agent 17, 2026-11-25): b3port.ini and the PC SETTINGS screen

Runs: build/agent_port17/run.ps1 (agent 15's runner plus `-ini <path>` = `$B3_INI`), outputs and contact sheets in
build/agent_port17/out_<tag>/ (pc2-pc4: the screen, ini1: start-up from a file, race1 / race2: the Single Event
regression). Navigation script to the screen (fresh HDD): `2400:start,2700:a,3000:a,3300:a,3600:up,3800:a` (profile
without autosave), `4200..4500:down,4700:a` (Driver Details), `5100..5400:down,5600:a` (Settings),
`6000..6300:down,6500:a` (PC SETTINGS, on screen from ~6900).

**Settings core** (port/include/port/settings.h, port/platform/settings.cpp). One table (`kTable`: ini section and key,
the environment variable that overrides it, type, clamp, unit) plus the key map. Load order: defaults, then the file,
then the environment. The file is **b3port.ini in the working directory** (the run folder, beside disc/, hdd/ and
cache/, whose defaults are relative to it too); `$B3_INI=<path>` names another file, `$B3_INI=` (empty) turns it off.
**Scripted runs** (`$B3_INPUT`, `$B3_SCREENSHOT` or `$B3_FRAMES` set) **neither read nor write it** unless `$B3_INI`
is set, so every unattended test behaves as before (defaults + environment, 1x). The file is written only by the
screen's Confirm and by F11 (`PortSettingsSave`: a `.tmp` then MoveFileEx); an environment override that the menu
did not change is not written into it (`s_file` keeps the file's values). Keys are stored by name (`up=Up`,
`a=Z`, `lt=Left Shift`, `Keypad 1`, `F5`, `SC<n>` for others; the port has its own scancode name table because
headless runs never load SDL).

| Setting | ini (`[section] key`) | Environment | Default | Applies |
|---|---|---|---|---|
| Output resolution: Native or `<w>x<h>` | `[video] resolution` | `B3_RES_SCALE`, `B3_RES_HEIGHT` (a fixed factor instead) | native (scripted without a file: fixed factor 1) | live: window size + `gfx::SetDisplay` |
| Borderless fullscreen | `[video] fullscreen` | `B3_FULLSCREEN` | 0 | live (`SDL_SetWindowFullscreen`, as F11, which now updates and saves the setting) |
| Widescreen: 0 Off (4:3), 1 On (the Xbox's anamorphic 16:9), 2 Fill (the display's aspect; agent 24, "Ultrawide: Widescreen Fill") | `[video] widescreen` | `B3_WIDESCREEN` | 0 | live: backend at once; the front end's view at once (`SetView(0)`); a race at its next load (Fill's widening of the views: at once; changed from the pause menu: the race's views at once) |
| HUD / menus with widescreen: 0 stretched, 1 4:3 centred, 2 edges (agent 18) | `[video] hud_layout` | `B3_HUD43` | 1 | live (the draws at once; Edges' HUD rectangles at the HUD's next transition / race) |
| VSync | `[video] vsync` | `B3_VSYNC` | 1 | live: swapchain re-created at the next Present |
| Frame limiter (Hz, 0 = off) | `[video] frame_limit` | `B3_FPS` | 59.94 | live (PaceFrame reads it every Swap; a new rate restarts its schedule) |
| Frame rate of races: 0 Original, -1 the display's refresh, else Hz (agent 28, "High refresh rate") | `[video] frame_rate` | `B3_REFRESH` | 0 | live (read every race frame) |
| Crash cameras: the 30 Hz mode at 60 Hz (agent 28) | `[video] crash_60hz` | `B3_CRASH60` | 0 | live |
| Units: 0 the game's (by language), 1 metric (agent 28, "Metric units") | `[gameplay] units` | `B3_UNITS` | 0 | live (the speedometer's unit text at its next reading since agent 30; before: at the next race) |
| Master volume (percent) | `[audio] volume` | `B3_AUDIO_VOLUME` (gain, x100) | 100 | live (the mixer's master gain) |
| Gamepad rumble on / off | `[input] rumble` | `B3_RUMBLE` | 1 | live (switching off stops the motors at the next pump) |
| Gamepad rumble strength, percent of the game's motor speeds (0-200). The game never asks for more than 0.8 of full speed (`CInput::SendRumble`), and many of its jolts are only the small motor for 0.05-0.1 s (`input/rumbletuning.cpp`), so 100 is light on today's pads. One menu row with on / off; a change plays 0.3 s at half speed x strength (`PortPadRumbleTest`) | `[input] rumble_strength` | `B3_RUMBLE_STRENGTH` | 100 | live (the next pump) |
| Keyboard map (pad 0) | `[keys] up down left right start back a b x y white black lt rt` | none | arrows, Enter, Esc, Z X C V, Q W, Left Shift, Space | live (ReadKeyboard reads the map every pump) |

Nothing needs a restart. Details:
- **Resolution (reworked, 2026-11-25 follow-up).** A PC-game output resolution instead of a 1x-4x factor. Choices
  (`PortResolutionChoices`): Native, then 1024x768, 1280x720, 1280x960, 1366x768, 1600x900, 1600x1200, 1920x1080,
  2560x1440, 3840x2160, without those larger than the desktop (`PortDesktopSize`: SDL's desktop mode x pixel
  density). A size from the file that is not in the list is kept and left / right step to its neighbours by area.
  Windowed: the window's client area takes that size (`PortWindowApplySize`, clamped to the desktop's usable area
  less room for the frame, centred); Native follows the window (whatever size the player drags it to; the start-up
  window is 1280x960 at the picture's shape, as before). Fullscreen stays borderless: the picture renders at the
  chosen size and Present scales it to the display (Native = the desktop's size).
  **The fit** (port/gfx/gfx.cpp `ComputeScales`): the picture's shape is 4:3, or 16:9 with widescreen; its size is
  that shape fitted into the output (full height, or full width when the output is narrower), and every render
  target is sized from it (scale X = fitted width / 640, scale Y = fitted height / 480). Present's existing
  aspect-correct blit then shows it with black bars, 1:1 in Native and windowed sizes. Examples (out_r1080,
  out_r1080w, out_r1200w, out_race4, `out_<n>.png` = the window as the player sees it): 1920x1080 widescreen off ->
  1440x1080 picture, pillarboxed; widescreen on -> 1920x1080, full; 1600x1200 widescreen on -> 1600x900,
  letterboxed; 1600x900 window, 4:3 -> 1200x900. After every Present `gfx::Refit` compares the output size with
  the last one and, in Native, re-fits (a window resize or a fullscreen toggle re-sizes the render targets at once;
  out_res1: `B3_RESIZE=3000:1600x900` -> `internal resolution 1200x900`). A fixed size does not follow the window
  (a dragged window shows the chosen picture scaled).
  **Fixed factor** (`gfx::FixedScale`): `$B3_RES_SCALE`, else `$B3_RES_HEIGHT`, else 1 in a scripted run without a
  settings file: the old model (scale X = Y = the factor, X x 4/3 with widescreen; window = twice the game's height
  at the picture's shape). So unattended runs and their screenshots are unchanged (640x480). A resolution chosen in
  the menu ends it for the session. The menu shows `x<k> (B3_RES_SCALE / scripted)` while it is in force.
  **Old files**: `resolution_scale` is ignored (unknown keys are skipped; such a file starts in Native).
  **Test aids**: `$B3_SHOTOUTPUT=1` also writes `out_<n>.png` beside each `shot_<n>.png`: the window's picture as
  Present composes it, bars included, at the output size (`gfx::ReadOutput`); `$B3_RESIZE=<frame>:<w>x<h>[,..]` sets
  the window's client size at that frame, as a drag would.
- **Resolution / widescreen live** (port/gfx/gfx.cpp `SetDisplay`, vk_backend.cpp `RescaleTargetsImpl`): every image
  remembers the size it was asked for (`Image::base`); a change re-creates each render target and depth buffer at
  the new scaled size **under the same gfx handle** (so port/xd3d's surface -> texture map stays valid), blits the
  old colour contents into it (cube faces included; targets the game draws once keep their picture), and retires the
  old image through the frame's dead list (commands already recorded this frame still use it). Depth starts cleared.
  Screenshots follow the new size. Checked with the first (1x-4x) version: 1x -> 2x -> widescreen 2x (1707x960) -> 3x
  -> cancel back on the menu (out_pc2, out_pc3); with the resolutions: Native -> 1024x768 -> ... -> 1920x1080 ->
  widescreen on, all re-sizing the window and the targets live (out_res1).
- **Widescreen in the game**: XGetVideoFlags returns the setting (CGraphicsManager::Construct reads it once at
  start-up). Live, the screen sets `g_graphicsManager.m_widescreen` and calls `SetView(0)` (0x2F380; the front end
  load does the same); the races call SetView / SetSplitViews when they load, so a change made in the menu reaches
  the next race. From the pause menu (agent 30) the race's views change shape at once ("PC SETTINGS in the pause
  menu").
- **Frame limiter**: the choices are 59.94 Hz (the Xbox's rate, default), 60 Hz and Off. **Unlocked frame rates are
  not offered**: CFrameTimer::Update(1, 4) simulates at least one 1/60 s step per Swap and never waits, so with the
  real clock an unpaced game runs as fast as it presents. Off is only right with VSync on a 60 Hz display (on a
  144 Hz one the game runs 2.4x fast). An unlocked mode would need render interpolation between simulation steps.
  The virtual clock (`B3_VCLOCK`, `B3_FPS=0` in the environment) is still decided by the environment alone.
- **Key capture** (port/platform/window.cpp `PortKeyCaptureBegin/Poll/Cancel`): while the screen waits for a key the
  keyboard feeds no pad, and stays silent afterwards until every key is up (the key just bound does not act at
  once). Escape cancels (so Escape itself can only be bound by RESET ALL KEYS or the file); F11 is reserved. A key
  that another action had moves to that action (swap). Scripted runs stand in a key press with `frame:key<scancode>`
  in `$B3_INPUT` (`9600:key9` = F, `key41` = Escape). Keypad Enter stays a second Start and Backspace a second Back
  while Start / Back keep their default keys.

**The menu** (port/frontend/pcsettings.cpp; all game-side hooks are port overrides, src/ untouched). Driver Details >
SETTINGS is screen C_vt_003AC0C8 (g_screenMgr+0x1834, Activate 0x85170: GAMEPLAY / AUDIO / CONTROLLERS / EA GAMES
TRAX, text ids 0x97D / 0x183 / 0xAE / 0x184, caption 0x1B1 SETTINGS) under flow state C_vt_003AC1AC (g_menuFlow
+0x3C8, OnMessage 0x696D0), which sends items 0-2 to the options flow state CB3MyBurnoutSettingsDetailState (+0x400, 0x69460) with
ENTER argument 0 / 1 / 3 (GAMEPLAY CB3MyBurnoutSettingsGameplayPage 0x84E20, AUDIO CB3MyBurnoutSettingsAudioPage 0x828F0, CONTROLLERS CB3MyBurnoutSettingsControllerPage
0x82FC0) and item 3 to state +0x3E0. That menu is the game's own; PC SETTINGS is opened from the main menu ("PC SETTINGS and QUIT in the
main menu") and from the pause menu ("PC SETTINGS in the pause menu"). Hooks:
- The flow state that opened the screen calls `PcSettingsEnter` and gives RESULT codes to `PcSettingsResult` first (0x70 + page = a
  page change, only while the screen is active). The screen leaves with code 1 (B on the top page), which goes back to where it was
  opened from (no g_options copy).
- The screen is a port class deriving `CScreen` (slot 0 = the per-frame tick the front end calls through
  g_feCurrentScreen, CFeFade::Update; slot 1 = Release, called by CFeFade::Reset, empty) and is built like
  GAMEPLAY / AUDIO: `SetCurrentScreen`, `CB3VOptionsSelectComponent::Func_EF170` (g_widgetMgr+0xB9C) with
  `SMenuBody` rows, `SetItem` per value, the heading `SetText(0xE, caption)`, the fader `m_w0000.Open(0)`, the
  prompts `m_w0D80.Func_D4700(0x10A, 0xF)` (Cancel / Change / Confirm; 0x105 / 3 Back / Change / Select on the
  keyboard pages), `m_w0A7C.Refresh()`. The input is the option screens' own (`pads[padOfPlayer[0]].menu.rep[]`:
  0 left, 1 right, 2 up, 3 down, 4 select, 6 back), the change cue `g_sfx.Func_141400()`, leaving through
  `g_fe_557A68` + phase 3 / 4 as everywhere. Pages change through the fade too: the screen leaves with its own code,
  the flow state (still +0x400) hands it to `PcSettingsResult` after `CFeFade::Reset` released the widgets, and the
  next page opens through the normal fade-in.
- **Option row types** (CItem4C8 / SMenuBody::kind, `CB3VOptionsSelectComponent::SetItem` 0xEF600): 0 an action (no
  value box, no arrows), 1 a fixed text at +8 (no arrows: the key rows), 2 the same with arrows, 3 a text from a table
  of `const UTF16 *` at +8 indexed by the value (the setting rows: a one-entry table whose text the screen rewrites;
  no text-bank ids needed, so the port's strings never touch the game's bank), 4 a table of text-bank ids (GAMEPLAY's
  rows), 5 a number, 6 Off / On, 7 / 8 volume bars of 20 steps (`style` +0xC holds the level). Row labels, captions
  and values are plain UTF-16 pointers. `m_04` is a buffer the widget cuts a too-long text into (with an ellipsis).
  Rows sit 32 px apart around the given centre and the widget's panel starts 48 px above the first: with 9 rows the
  screen centres at 272 instead of 240.
- **The heading's logo** is the main menu's (style 4). Style 14's (DRIVER DETAILS, MULTIPLAYER ..) comes from FeTitleEventTextId
  0xC8710, a list of the game's screen objects compared with g_feCurrentScreen; a port screen is in none of them (no logo).

Pages: PC SETTINGS (RESOLUTION (Native (<w> x <h>) / <w> x <h>), DISPLAY MODE, WIDESCREEN, HUD / MENUS (agent 18),
VSYNC, FRAME LIMITER, MASTER VOLUME (bar), GAMEPAD RUMBLE, KEYBOARD) and two KEYBOARD pages (d-pad / Start / Back +
BUTTONS AND TRIGGERS + RESET ALL KEYS; A B X Y White Black and the triggers, whose Back returns to the first page).
The widget holds 9 rows, so agent 18 merged the two KEYBOARD rows of the settings page into one (the first page
leads on to the second). Left / right change a value at once; A confirms and writes the file (A on a keyboard
row opens that page); B cancels: everything, keys included, goes back to what it was when the screen was entered
from SETTINGS. Screenshots: out_pc3/shot_8250.png (widescreen 2x, 1707x960), out_pc3/sheet.png (confirm, re-enter,
cancel), out_pc2/sheet.png (keyboard pages, capture, swap), out_pc4/sheet.png (VSync, limiter, Escape / B cancel,
reset). Regression: the Single Event race script (agent 11's inputs) exits 0 with the race on screen (out_race1),
headless start-up (out_hl1), start-up from a file at 3x widescreen (out_ini1: `internal resolution 2560x1440`); after
the resolution rework again: race (out_race3, 640x480 as before), a 1080p race pillarboxed (out_race4/out_13000.png),
headless (out_hl2). Not run in a test: toggling fullscreen (a scripted run would cover the desktop; same SDL call as
F11, and Native re-fits through the same Refit path as a window resize).

Not done: the screen is reachable from the front end only (since agent 30 also from the pause menu: "PC SETTINGS in
the pause menu"); gamepad buttons are not remappable
(SDL's standard layout as before); no "applies on restart" items were needed.

### Graphics settings (agent 26, 2026-11-25): categories, anti-aliasing, anisotropy, sharpening, bloom, motion blur, detail distances, overlay

Runs: build/agent_port26/run.ps1 (agent 24's runner, `-exe b3port26.exe`, clears the new B3_* variables first),
batch1-3.ps1, fps.ps1 (frame rates, one run at a time), img.py (diff / sheet / crop / pair), outputs out_<tag>/.

**The screen in categories** (port/frontend/pcsettings.cpp). PC SETTINGS is now a top page (DISPLAY, GRAPHICS, AUDIO,
CONTROLS) whose rows open a page each: DISPLAY = resolution, display mode, widescreen, HUD / menus, VSync, frame
limiter, renderer; GRAPHICS = performance overlay, anti-aliasing, anisotropic filtering, sharpening, bloom, motion blur (the
three sliders are the volume bar, 20 steps of 5 %), vehicle detail, scenery detail; AUDIO = master volume; CONTROLS =
gamepad rumble, KEYBOARD (the two keyboard pages as before). Rows carry a RowId, pages are tables; a page change is
result code 0x70 + page (PcSettingsResult opens any page; each page remembers its cursor). Semantics: on a category
page left / right apply at once, **A confirms** (b3port.ini written) and **B cancels** (the settings as they were when
the page was opened from the top page, keys included for CONTROLS); both return to the top page, whose B returns to
SETTINGS. Keyboard pages back up without cancelling (CONTROLS' Cancel undoes them). Prompts: Cancel / Change / Confirm
on category pages, Back / Change / Select on the top and keyboard pages. Checked: out_pc (pc_sheet.png: top page,
GRAPHICS changed then cancelled = restored, changed then confirmed = `anti_aliasing=1` in the file, DISPLAY, AUDIO,
B back to SETTINGS).

**Settings** (port/include/port/settings.h; `[graphics]` section unless noted). All live.

| Setting | ini | Env | Default | Where |
|---|---|---|---|---|
| Anti-aliasing 0 Off / 1 FXAA / 2 SSAA 4x (2x2) / 3 SSAA 9x (3x3) | `anti_aliasing` | `B3_AA` | 0 | port/gfx/gfx.cpp (factor), vk_backend.cpp RunPostChain |
| Anisotropic filtering 1 / 2 / 4 / 8 / 16 | `anisotropic` | `B3_ANISO` | 16 | port/xd3d/draw.cpp Submit, vk_backend.cpp GetSampler |
| Sharpening 0-100 % | `sharpening` | `B3_SHARPEN` | 0 | vk_backend.cpp (CAS pass) |
| Bloom 0-100 % | `bloom` | `B3_BLOOM` | 100 | port/render/postfx.cpp + port/src/render/viewrender.cpp |
| Motion blur 0-100 % | `motion_blur` | `B3_MOTIONBLUR` | 100 | port/src/render/viewrender.cpp, zoomblur.cpp |
| Vehicle detail 0 / 1 2x / 2 4x | `vehicle_detail` | `B3_VEHICLE_DETAIL` | 0 | port/render/wideviews.cpp |
| Scenery detail 0 / 1 2x / 2 Far | `scenery_detail` | `B3_SCENERY_DETAIL` | 0 | port/render/postfx.cpp + port/src/render/trackmesh.cpp |
| Performance overlay | `[video] perf_overlay` | `B3_PERF_OVERLAY` | 0 | port/xd3d/device.cpp (text), vk_backend.cpp (drawn) |

- **Anti-aliasing: why supersampling and FXAA, not MSAA.** The Vulkan backend keeps every image in GENERAL and ends
  rendering at every upload or target switch; the game samples, blits and copies its render targets mid-frame (the
  scene target into CompositeView, the blur / bloom chains, the reflection and cube faces, the back buffer into the
  speed blur), and one depth buffer serves several targets. MSAA would need a multisampled twin of every target and
  depth buffer, a resolve at every rendering break before any of those reads, and pipelines keyed by sample count; it
  would also leave the alpha-tested foliage and fences (the game's most visible aliasing) jagged. Supersampling reuses
  the internal-resolution machinery (gfx.h "Internal resolution"): ComputeScales multiplies both scales by k (2 or 3;
  lowered while the back buffer would pass 8192 pixels on a side; the menu then shows `(2x2 here)`), every render target
  is re-created at that size live (RescaleTargetsImpl), and Present box-filters k x k back buffer texels per output
  pixel (a Load-based shader, exact). The renderer is CPU / submission bound, so 2x2 at 1080p (3840x2160 internally)
  costs nothing measurable here. FXAA (the compact console form of Lottes' FXAA with an early-out on low local contrast)
  runs on the fitted picture. Both run on the final picture, so the HUD's text is smoothed too (FXAA only where the
  contrast test fires). Known side effect of supersampling, as of any higher internal resolution: 1-pixel lines and
  native-texel post offsets are relatively thinner.
- **The post chain** (vk_backend.cpp RunPostChain, between the game's last draw and Present's blit, and in ReadOutput
  so `out_<n>.png` shows it): box filter (or a copy when only the overlay is on) -> FXAA -> CAS -> overlay, ping-pong
  between two backend-owned images of the presented size (TEX_NOSCALE: not scaled, not rescaled). Each pass is a
  DrawImpl with a full-screen triangle (SV_VertexID; huge scissor clipped by ClipRect); the render target the game had
  set is restored. With everything off nothing runs and Present blits the back buffer as before. `shot_<n>.png`
  (ReadBackBuffer) stays the raw game image (k times larger with supersampling), which makes on / off comparisons of
  the post effects exact: shot_ vs out_ of the same frame.
- **Anisotropic filtering** applies to a stage only when the texture is a swizzled 2D texture with more than one mip
  level, sampled with linear minification and mipmapping, in a 3D draw (not XYZRHW, not the 2D library's program);
  render-target reads (linear formats), cube maps, point-sampled and unmipmapped textures (fonts, HUD, menus) keep the
  game's state; the game's own D3DTSS_MAXANISOTROPY wins when larger. GetSampler now clamps to the device's
  maxSamplerAnisotropy and turns it off when the feature is missing (it was enabled unconditionally before). Default
  16x: crosswalks and road markings at grazing angles are visibly sharper (c_aniso.png: out_a1 vs out_a16 at the
  deterministic pre-race frame 11200), nothing else changes.
- **Sharpening**: the CAS algorithm (AMD FidelityFX CAS, no-scaling path, written from the published algorithm):
  peak = -1 / lerp(8, 5, sharpness), weight from the 3x3 min / max. c_sharp.png (shop signs at 80 %).
- **Bloom**: CompositeView 0x3DA90 adds the bloom texture (+0x8D8) with weight min(view[1] / 2, 1) (view record
  g_currentView2 + 0x50; 1.0 in the Silver Lake race, i.e. weight 0.5). The member is renamed by a partial override
  of viewrender.cpp and port/render/postfx.cpp defines it: view[1] (clamped at 2 first) times the setting. RenderBloom
  itself is unchanged. Log: `bloom N%: composite weight a -> b` per change. **Finding:** in the daytime Single Event
  race the bloom contributes nothing at all: the off-screen scene target is drawn at half intensity (the composite
  doubles it; max 181 / 255 = 0.71 in out_rtall), below RenderBloom's bright-pass threshold 0.75, so +0x8C0 / +0x8D8
  stay black (rt dumps `B3_SHOTRT=02078000,021A4000,021CC000,021D8000`; the data addresses from `B3_WATCH` of gm +
  0x890/0x8A8/0x8C0/0x8D8 + 4). So Bloom 0 vs 100 differs by less than run-to-run noise there; the slider acts where
  the scene is brighter than 1.5x its stored value (lights, the sun, night tracks). Compared with xemu by agent 33
  ("Bloom vs the original" below): the original does the same, its bloom targets are black in that race too.
- **Motion blur**: two effects. (1) the race's per-frame speed blur, FeViewDrawPasses 0x42AD0: FeViewPassA smears the
  back buffer into gm+0x8A8 unblended, FeViewPassB lays it back with SRCALPHA / INVSRCALPHA and alpha = record +0x1C
  (strength) * 255; the override (viewrender.cpp) calls the original at 100 %, skips both passes at 0, else scales the
  strength around pass B only, so the visible blend follows the slider linearly. (2) the boost zoom blur: BlurSetup
  0x459C0 fills g_currentView2 + 0x60; DrawScreenBlur2 0x474D0 lays the zoomed copy back with alpha p[8] (+0x20); the
  zoomblur.cpp override passes a copy with p[8] scaled (0: skipped). out_noblur/out_13000.png vs out_a16: the edge
  streaks are gone.
- **Vehicle detail**: wideviews.cpp's LOD pass now writes g_lodSwitchDistances (gm+0x68: car 15 / 30 / 60 m, traffic
  20 / 80 m) times Fill's factor times 1 / 2 / 4. Log `Widescreen Fill x.. / vehicle detail: .. LOD x4`.
- **Scenery detail**: the address takedawn's notes name (0x1ADE86 / 0x1AE00F) is RenderStreamDecals 0x1ADD60 reading
  the instanced-scenery type record's +0x64 (switch distance) and +0x68 (draw distance) for CLightVolume::Setup
  0x3A740; DrawInstanceBlock 0x3A840 draws mode 1 (the detailed model of a type that has a far model) within the
  switch distance, mode 2 (the far model) beyond it, nothing beyond the draw distance (instancedmesh.h's comment on
  rangeMode has the two modes the wrong way round; meshinstances.cpp is right). Setup is renamed by a partial override of
  trackmesh.cpp; the real member (postfx.cpp) multiplies nearSq by 4 (High: 2x distance) or sets it to farSq (Far),
  never beyond farSq, for modes 1 and 2 only. The draw distance is unchanged. Effect in the race: +18 % vertices
  (out_detail vs out_a16, 10800-11100: 44.4 M vs 37.7 M).
- **Performance overlay**: device.cpp measures, per Swap, the frame interval and WORK = the interval less PaceFrame's
  wait, averaged over 0.5 s -> `166 FPS  6.0 MS  WORK 6.0 MS`; the backend draws it with a built-in 5x7 font (digits,
  a few letters, quads per glyph pixel, glyph pixel = picture height / 240) over a dark box at the picture's top-left.
  c_overlay.png.

**Frame rates** (fps.ps1: 1920x1080 16:9 from a file, everything off, one option per run, unpaced, mean of the
progress lines 11100-13500; i7-13700K + RX 9060 XT): off 218, anisotropic 16x 221, FXAA 200 (the first two reports
include the post shaders' first compile; 190 after), SSAA 4x 221 (3840x2160 internally), SSAA 9x 219 (5760x3240),
sharpening 222, overlay 219, vehicle + scenery Ultra / Far 212, everything at once 215. The renderer is CPU bound:
none of the GPU options costs anything measurable on this machine; the detail distances cost ~3 %.

**Checked** (screenshots, build/agent_port26): pc_sheet.png (menus); s11200.png / c_aniso.png / c_aa1.png (FXAA) /
c_aa2.png (SSAA) at the deterministic pre-race frame; s_b.png (sharpening + overlay, bloom 0, motion blur 0);
c_detail.png; crash_sheet.png (Crash mode with SSAA 4x, sharpening 50, bloom 50, overlay: crash, CRASH RESULTS);
fill_sheet.png (Widescreen Fill at 2560x1080 with SSAA = 5120x2160 internally, motion blur 50, Ultra detail, overlay:
menus, pre-race, race). Regression: default settings, the Single Event race script exits 0 with no traps (out_def,
out_regress); the default picture differs from agent 24's build only by the anisotropic filtering (out_aniso1 with
`B3_ANISO=1` vs out_base: run-to-run drift only).

Not done: SMAA (FXAA and supersampling cover it), MSAA (above), the overlay's GPU time (WORK is the CPU side plus
Present), Bloom above 100 %.

### High refresh rate, 60 Hz crash cameras, metric units (agent 28, 2026-11-26)

Runs: build/agent_port28/ (run.ps1 = agent 26's runner with `-exe deburn28.exe`; cmp.ps1 off / on comparisons,
cmpstate.py compares their state logs, vk.ps1 / vkb.ps1 / menu.ps1 Vulkan checks, sheet.py / imgdiff.py pictures).
Ideas from takedawn (a static recomp of the same game, MIT): presentation above the simulation's rate, the 30 Hz
crash mode, the unit constants; no code from it.

#### High refresh rate (FRAME RATE): interpolated extra frames between simulation steps

**The split the game gives.** CB3Game::Update 0x165F0 case 5 runs, per Swap: UpdatePreSimulation (the 30 Hz mode's
render state 0x7F), `frameSteps` simulation steps (input poll, the task's Update: cars, camera, traffic, effects),
FrameService (sound, the player flows' Tick with `frameDt`), `CFrameTimer::Update` 0x1B58E0 (the next frame's step
count), then RenderCurrent (the task's Render: CB3OnePlayerStage::Render 0x1A6A0 sets the RenderWare camera from its
target's placement (CViewCamera::Update 0x1C8A60), draws the world through CB3World::BeginFrame / EntityMgr_Prepare,
the HUD) and the tail (the 2D pass, front-end sprites, EA Trax panel, `RwCameraShowRaster` = the Swap). Everything a frame
draws is read from state the steps left: the camera target (`CViewTarget`: fov +0x10, `CQuatPos` placement +0x20 =
quaternion + position), each race car's placement matrix (g_world's cars, +0x12B7A8 / count +0x12B79C, matrix at
car+0x10 with the position at +0x40, an alternate at +0x1930 while +0x19AB: DrawModel 0x18DE00 / DrawModelAtLod
0x303D0, whose wheels and panels are relative to it), each traffic car's (CB3TrafficSystem g_world+0x4DE0: active
bitmap +0x362E0 over the 0x180-byte records at +0x127D0, matrix at rec+0x70, position +0xA0; RenderTraffic 0x1A4710).

**Design (port/render/interp.cpp, `[video] frame_rate` / `B3_REFRESH`).** The simulation keeps its schedule and its
own frames; the port presents frames drawn for the display's times in their place.
- The hook is `CFrameTimer::Update`: port/src/cg1/timer/timer.cpp renames the original (`#define Update
  Update_Xbox` around `#include PORT_ORIGINAL_TU`) and interp.cpp defines the member, which calls it through
  `PortFrameTimerUpdateXbox`. In a race frame (g_game.mode 5, current task = the single-player stage g_game+0x2D430,
  no local pause, a camera target) it is the point between the steps and the render.
- It takes S_n (camera target placement + fov, cars, traffic, world clock g_worldTime) and keeps S_n-1. The period
  [start, end) of this simulation frame is its steps x 1/59.94 s (the frame limiter's rate if set): one step, two in
  the 30 Hz mode, more when the game's own timer catches up with a late host; on the present clock.
- Then, before the game's own render, it draws the period's frames through port/src/game/gameobj.cpp's
  `PortRenderOnlyFrame` (a partial override adding a function: RenderCurrent + the Update tail ending in
  RwCameraShowRaster), one per present time t in the period, each with the live objects set to S_n-1 + alpha (S_n -
  S_n-1), alpha = (t - start) / period: rotation by normalised quaternion lerp (matrices: rows to a quaternion and
  back, row lengths and position linearly), field of view and world clock linearly. After each, the live objects get
  S_n back. One period of latency, the usual price of interpolation. A cut (a camera change: other target, a jump
  over 25 m or 60 degrees; a car or traffic car placed over 25 m away) shows S_n.
- During an extra frame `g_raceFrameTime` (CB3Game::frameDt, which the spark trails' camera history decays by:
  Mvp_TrailHistory_38200) is 0 and its Swap is present only (device.cpp: no frame count, no vertical blank, no
  scripted input step, no screenshot / exit), so the game's clock, the null audio clock, `B3_INPUT` and
  `B3_SCREENSHOT` still follow the simulation frames. No input poll and no sound service run in an extra frame.
- After them the render-side state that accumulates from render to render is put back (`kPutBack`: the particle list
  g_fxListParticles, the effects manager 0x5A9A00..0x60E000, the spark trails' camera history and stamps, the sun
  flare's fades and quad, the boost blur view, the texture animation ticks, the HUD's boost pips / icon flags, the EA
  Trax panel's clock, the light volume, the name tags' range). Then the game draws its own frame from exactly the
  state the option-off game has: S_n, its own render recomputing everything every render derives from the state
  (views, the cars' light samples and world sections, the streams' visibility). That frame is **not presented** and
  its draws, clears and visibility tests are dropped (port/xd3d/draw.cpp Submit, device.cpp Clear: the renderer is
  CPU bound and the D3D translation is most of a frame), so it costs only the game's own render code; a screenshot
  at a simulation frame shows the last presented picture. If no extra frame fitted in the period (a host too slow
  for the rate) the game's frame is drawn and presented instead.
- Pacing: the present clock is the real counter (or, with the virtual game clock of scripted runs, the presents
  counted at the rate: present p at p / rate, so a scripted run draws the same frames every time). With VSync the
  presents block at the refresh and t = now + one refresh; without VSync the extra frames wait for the rate's grid
  and the next steps for the period's end (`PortPresentWaitUntil`). PaceFrame (the 59.94 Hz limiter) is skipped for
  interpolated frames; outside races (menus, loading, pause) nothing changes.
- Rate: FRAME RATE = Original (0: off), Display (-1: the window's display's refresh, SDL_GetCurrentDisplayMode,
  re-read every 0.5 s; 144 in headless / virtual-clock runs), 120, 144, 165, 240. Rates up to 61 Hz mean off.
- Put back in full first (every changed dword of .data / .bss): a crash in the WMA decoder within 600 frames. The
  game's DVD I/O thread (DvdIoThread 0x1B3CA0) writes read completions into g_dvdDevice 0x3F9040, the music player
  and the world streams while the extra frames draw; reverting them broke the music stream. Hence the list.
  `B3_INTERPDIFF=<frame>` (or 1 = every frame) prints every dword of 0x3B2360..0x759000 the extra frames of that
  frame changed (build/agent_port28/diffsyms.py names them from config/symbols.csv); that is how the list was made.

**Evidence.**
- *The simulation is unchanged.* Scripted runs were not reproducible run to run, before any of this: the game's DVD
  thread completes reads whenever the host gets to it, the null audio thread completes stream packets on its own
  sleeps, and CAudioEngine's init seeds g_soundRandom from GetSystemTime. Three test aids make a scripted run exactly
  repeatable (all off by default, virtual clock only): `B3_DVDSYNC=1` (port/src/cg1/fs/dvddevice.cpp: no I/O thread,
  requests served on the game's thread at each Swap and inside CDvdFile::Update's wait), `B3_AUDIO_NULLSYNC=1`
  (port/audio/mixer.cpp: the null output mixed on the game's thread at each Swap, and the RenderWare Audio streams'
  reader thread's work too), `B3_FIXEDTIME=1` (device.cpp `PortGetSystemTime`, via an xkernel.h macro:
  2004-09-07 12:00 + game time). Input keyed on the race's world clock (`r<step>:button:steps` in `B3_INPUT`,
  window.cpp) holds the accelerator from race step 120 whatever frame the race starts on. `B3_STATELOG=<n>` prints,
  every n steps of world time, hashes of the camera placement, the race cars' and the traffic's matrices and car 0's
  position (`B3_STATELOG_V=1`: every car's).
- Single Event race, 3 laps, 6 cars, accelerator held, three crashes with Impact Time (cmp.ps1 / vk.ps1):
  off vs FRAME RATE 144: **all 119 samples identical** over 118 s of world time (headless, out_off_s3 / out_on_s3),
  and all 35 samples identical over 340 s (Vulkan, frame 30000, lap 3/3, out_vkoff_a / out_vkon_a; that build still
  presented the game's frame, so its screenshots are the game's frames: 0.7-8 % of pixels differ by at most 28 / 255,
  mean 0.01-0.23, the render-side feedback of the motion blur / bloom targets and particles the extra frames also
  feed). Two off runs differ only in the intro fly-by's camera for its first 4 s (the hashes of t 0..4; positions
  identical): the noise floor (agent 50: the flow cameras' variant seeded from the clock, fixed for scripted runs:
  "Deterministic race intros" below); the same 5 samples are the only differences in every pair, also with the final build
  (out_off_s6 / out_on_s6).
- *Smoothness* (`B3_INTERPLOG=12000-12008`, out_smooth2): presented frames are 1/144 s apart and each shows its time:
  world clock 29.53538, 29.54231, 29.54925, 29.55619, 29.56313, 29.57006 ... (steps of 0.00694 s through the 59.94 Hz
  boundaries); camera z 1425.624, 1426.080, 1426.536, 1426.992, 1427.449, 1427.902, 1428.354, 1428.805, 1429.254,
  1429.703, 1430.152, 1430.600, 1431.050, 1431.505, 1431.960, 1432.412: 0.448-0.456 per present at 112 mph, where the
  option-off game moves 1.10 every second or third present at 144 Hz. Car 0 likewise.
- Pictures: x_sheet_f.png (the presented frames of two periods: complete pictures with HUD, lights and blur).
- Real clock (out_real144c: Vulkan, 1280x960, VSync off, FRAME RATE 144, frame limiter 59.94, the overlay): the race
  holds 58-59 simulation frames and 141-143 presents a second, the overlay reads "144 FPS 7.0 MS WORK 6.1 MS". The
  game's own frame without its draws costs about a third of a presented one; before dropping them this machine
  managed 118-153 presents and 39-51 simulation frames a second (the game's timer then takes two steps a frame, and
  the period follows the steps). The renderer is CPU bound: 240 Hz needs a faster CPU than this one.

**Not interpolated** (agent 28's list; superseded by "High refresh rate: the rest (agent 32)" below, which adds
wheels, panels, skins, hit traffic, detached parts, debris and split screen, and finds the point sparks already
smooth): particles, sparks, smoke, skid marks, debris and crash parts in world space (crash props, detached
panels), the wheels' spin and the body's lean, the boost flame, the HUD (it shows S_n; its animations are per step),
split screen and online races (other tasks: they present at the original rate), menus and the front end. The HUD
and the 3D are one period apart (HUD S_n, world S_n-1 + alpha).

#### The 30 Hz mode at 60 Hz (CRASH CAMERAS)

Where and why: CB3OnePlayerStage::Update 0x1A130 sets `saverRequest` (g_race2E1ED) while the HUD is hidden
(g_hudHidden 0x73BACA: the crash / Impact Time / takedown cameras, the replays, the results), CB3TwoPlayerSplitScreen
Stage's Start for the whole race, CB3OnlineStage::Update likewise; CB3Game::UpdatePreSimulation 0x16EF0 mirrors it
into `saverOn` (+0x2E1EE) and render state 0x7F (0x80000002 = two vertical blanks per Swap), and Update calls the
timer with (2, 8): at least two 1/60 s steps per Swap (`frameDt` 1/30). It is how the console kept the heavier crash
renders (crash props, sparks, the full-screen blur) inside the frame budget; game time is unchanged (two steps a
Swap). Other readers of saverOn: the stage's own HUD logic (unchanged) and C_vt_003AB5C0::Slot0 0xCBA80 (a front-end
text-and-arrows widget that doubles its frame time while the flag is set).

(Superseded on 2026-11-27 by "60 Hz crash cameras: per-Swap code (agent 48)": the game now keeps (2, 8) and two
blanks, and the port presents an interpolated frame between its Swaps. The original design:)
`[video] crash_60hz` / `B3_CRASH60`: port/render/interp.cpp's timer hook turns (2, 8) into (1, 4) and device.cpp's
BlanksPerSwap counts one blank, so those scenes run one step per Swap at 59.94 Hz with `frameDt` 1/60; the flag
itself stays (the HUD logic keys on it) and port/src/frontend/widgets/loadingstrip.cpp makes the widget's doubling
read `PortWidget30Hz` (the flag and not CRASH CAMERAS). Physics is per step, so identical: off vs 60 Hz over the
same race (cmp.ps1 s4), every car's position identical in all 102 common samples, the same step count at every
sample (frames 13613 vs 13946 at t 62: 333 more Swaps over the three crashes); the camera differs for 5 s after the
third crash (the player flows' Tick integrates the crash camera per Swap with `frameDt`, now in 1/60 s pieces) and
converges. With FRAME RATE too (c60on) identical to CRASH CAMERAS alone. Split screen and online races run at 60 Hz
with it as well (twice the renders of the console there).

**Crash mode (agent 36, 2026-11-26).** Reported: Crash mode events still at 30 Hz after the first impact with CRASH
CAMERAS 60 Hz. Runs: build/agent_port36/ (run.ps1 = agent 34's runner with `-exe deburn36.exe`; carpos.py = every
car's placement per state sample; framediff.py = consecutive screenshots' pixel difference; rangediff.py = the widget
ranges of two B3_STATEDUMPs; sheet.py). New test aid `B3_STEPLOG=1` (interp.cpp `StepLog`): a line whenever the game
timer's request, its answer, CFrameTimer's mode (+0x2E198 = stepSaver 0x4D5390), saverRequest / saverOn, g_hudHidden,
render state 0x7F or BlanksPerSwap change; `B3_STEPLOG=<a>-<b>` adds every frame of that range with the world clock and
hashes of the camera target's and car 0's placement (`same` = unchanged since the last frame).
- The whole event is one 30 Hz request site, CB3OnePlayerStage::Update 0x1A130 (g_hudHidden from the impact through
  Impact Time, Crashbreaker, the impact stills, the tour of the wrecks that adds up the score, to the LOADING card
  before Crash Results, and again for every crash in the Crash Results replay loop). Its other effect is CFrameTimer's
  mode: 0 (minFrames every frame) at the stage's start and while the HUD is hidden, 1 (steps counted from the real
  clock, catch-up up to maxFrames) from the end of the first crash camera on. CB3OnlineStage::Update 0x1AC30 is the
  online stage (vtable 0x3A9E5C), not reachable offline; the modes 0x3A9280 / 0x3A9EA0 / 0x3AA240 / 0x3A9528 that set
  stepper mode 2 and render state 0x7F = 0x80000001 are online too. The LOADING card is the loading arm (no timer
  call, one step a Swap); with the option it waits one blank a Swap instead of two (BlanksPerSwap), so it takes 2.1 s
  instead of 4.2 s.
- Measured (virtual clock, deterministic aids, Crash event 1, script `..,8200:down,8250:down,8300:down,..,r120:rt:7000`
  plus `13900:b` for the Replay): off, the crash cameras from frame 11599 to 12553 are 955 Swaps of 2 steps (1908
  steps, blanks 2); with the option 1947 Swaps of 1 step (blanks 1); the Crash Results replay's crash 666 Swaps / 1206
  steps off, 1207 / 1207 on. `B3_STEPLOG=11590-14500`: the camera target and car 0 change every Swap in every moving
  phase (the impact stills and the Crashbreaker prompt hold still by design, both modes); consecutive Vulkan
  screenshots during Impact Time differ by a mean of 8-30 / 255 per frame (no duplicates). The Replay chosen from
  Crash Results (rp_on) is the same stage, one step a Swap. Real clock, Vulkan, VSync on, limiter 59.94 (vsync_on,
  and hi_on at 1440 lines with SSAA 4x): 59-61 frames a second in every 100-frame window from the impact to Crash
  Results. The play build in D:\Projects\b3port-clean likewise (headless, B3_STATELOG: 60 frames per second of world
  time through the crash cameras). So CRASH CAMERAS covers the whole Crash event.
- **What did drop to 20-30 Hz, with FRAME RATE on:** SimPeriod presented a frame over as many 1/59.94 s periods as it
  had steps. In timer mode 1 a frame gets 2-4 steps only to catch up with time that has passed, and the original shows
  them in one Swap; presenting them over 2-4 periods made each such frame last as long as its steps, so the timer never
  caught up. One hitch (the LOADING card before Crash Results: the timer is not called during the loading arm) and the
  game stayed at 4, 2, 4, 2 .. steps a frame (out_real144: Vulkan, real clock, 144 Hz: frames 13673-13923 = the whole
  Crash Results replay, 32 simulation frames a second) until the next crash camera put the timer back in mode 0; in
  a race, any hitch after the first crash would do the same. Fixed: SimPeriod is the Swap's blanks (1, or 2 in the 30
  Hz mode without the option) over the limiter's rate, whatever the step count, as PaceFrame does without FRAME RATE
  (out_real144b: 3, 2, then one step a frame from frame 13675; 59-60 simulation frames and 141-144 presents a second
  in every window but the one holding the LOADING card). Under the virtual clock nothing changes (presentation only).
- *State* (same build, headless, B3_STATELOG=60 V): CRASH CAMERAS vs CRASH CAMERAS + FRAME RATE 144 (c_on3 /
  c_on144): every part of all 135 samples identical. Off vs CRASH CAMERAS (c_off3 / c_on3): every car's position in
  every sample identical (carpos.py: 0.0000), Crash $ 100,300 and 13 vehicles totalled in both (rp_off / rp_on
  screenshots, the CRASH $ screen too); the crash's cars / traffic / camera hashes differ at one sample (t 13, the
  render-side tilt pair, as agent 28 found), in the Crash Results replay loop the camera / cars / traffic hashes at 3
of 30 samples and the extra / widgets hashes at every sample (positions still identical). B3_STATEDUMP at
  t 20 (inside the crash cameras): the per-Swap code runs twice as often with the option, so the particle and
  streak pools (g_effectsManager, g_streakVerts, g_scrapeVerts), the player flows' cameras, the shared random
  generators they draw from (g_soundRandom, g_random40FBB8, g_random47A078, g_feRandom) and the results screen's
  clock (0x550C8C, 0x5563F4: 222.4 vs 223.0 s) differ; positions and score do not. Off runs of two builds also
  differ in the widgets hash (other work in the tree), so compare the widgets field within one build only.

#### Metric units (UNITS)

The game has both: every place that shows a speed or distance tests `g_language` 0x45B9BC (0 and 1 = English: mph,
feet, miles; others km/h, metres, km) with the text bank's own unit strings (0x7C2 kph, 0x7C3 mph, 0x7C4 m, 0x7C5 ft,
0x7C7 km, 0x7C8 miles; 0x7D6 / 0x7D7 in the goal lists). The internal speeds in mph (AI, cameras, audio, scoring:
m/s x 2.2369363 = g_k38994C) do not depend on it. The display sites: CB3HUDSpeedo::Init 0x59850 (unit text) / Update
0x59BD0 (x 2.2369 or x 3.6, takedawn's 0x59BF7), CB3HUDEscapeDistance 0x503E0 (x 0.000621 miles or x 0.001 km,
0x5051A), StepBarWidget 0x57040 (distance left, 0x57910), RefreshScoreList 0x58F80 (score list distance),
GetScoreMessageText 0x17A720 (feet x 3.28084 or metres), FormatDistance 0x640B0 (0x640B4), FormatDistanceText
0x81800. `[gameplay] units` / `B3_UNITS` = 1 (PC SETTINGS > GAMEPLAY > UNITS: Original / Metric): port/hud/units.cpp's
`PortUnitsLanguage` answers 2 for English, and partial overrides of the seven TUs (port/src/hud/escapedistance.cpp,
hudscore.cpp, scorelist.cpp, speedo.cpp, port/src/fx/crashrecorder.cpp, port/src/frontend/flow/formattext.cpp,
port/src/frontend/screens/stats.cpp) read g_language through it (`#define g_language (PortUnitsLanguage())`,
which also turns the headers' `extern int g_language;` into a declaration of the function). Language 2 takes the
same arms as English apart from the units (no space before the unit, '$' first in FormatMoney, which flow/formattext also
holds). Checked: the race speedometer reads "191 kph" (out_units_f/shot_12500.png; the default run "118 mph"; the
text bank's KM/H string is "kph"). The speedometer picks its unit text at Init; since agent 30 ("PC SETTINGS in the
pause menu") speedo.cpp's override re-sets it when the setting changes, so a change made in the pause menu shows at
once; the distance readouts change at once. Not checked on screen: the escape distance (Road Rage), the score list and
the goal lists' distances, the score messages with a distance (all through the same test).

#### Settings and screens

PC SETTINGS > DISPLAY gained FRAME RATE (Original (59.94 Hz) / Display (N Hz) / 120 / 144 / 165 / 240 Hz) and CRASH
CAMERAS (30 Hz (Xbox) / 60 Hz): nine rows, the widget's maximum. A fifth category GAMEPLAY holds UNITS (Original
(mph, ft) / Metric (km/h, m)). menu_sheet_d.png shows them. Defaults: all three original.

**Regression:** every new option off, the standard race script (agent 26's) exits 0 with no traps (out_reg_f; shots
at 9000 / 12500 / 13500 as before, reg_sheet_f.png with the Metric run's 191 / 166 kph below), and the off runs above
show nothing of the new code but the state log.

**Test aids added** (all off by default): `B3_INTERPLOG=<a>-<b>` (a line per present: alpha, world clock, camera,
car 0), `B3_INTERPDIFF`, `B3_INTERPDEBUG=1` (eligibility and the put-back count every 300 frames), `B3_SHOTEXTRA=<frame>[,..]`
(the extra frames after those frames as shot_<frame>_<k>.png), `B3_STATELOG[_V]`, `B3_DVDSYNC`, `B3_AUDIO_NULLSYNC`,
`B3_FIXEDTIME`, `r<step>:` input; the progress line prints presents / s when they differ from frames.

#### High refresh rate: the flash over the whole screen (2027-01-01)

`CScreenFlash::Update` 0x188750 (the head of g_effectsManager 0x5A9A00: the cut from a crash to its score, from there to CRASH RESULTS)
draws the flash and moves its clock on by a whole step, once per render. At 180 Hz the extra frames ran some five steps ahead and
`PutBack` took them back every period: the screen flickered (brightness per present 81, 99, 117, 135, 149, 162, then 99 again), on Vulkan
and Direct3D 11 alike. `RenderExtraFrame` (interp.cpp) now gives each extra frame the flash's clock at its own time. Found and checked
with `B3_PRESENTLOG=<a>-<b>` (port/xd3d/device.cpp), which writes every presented picture of those simulation frames, 160x90, to
presents.raw and its brightness to presents.csv; screenshots of chosen frames had missed it.

#### High refresh rate: the car list of SELECT CAR (2027-01-02)

While the list slides, `CB3CarouselComponent::Update` 0xBD850 frees and makes the sprites of its four rows in every step (`FreeRowSprites`
0xBD9C0, `LayoutVisibleEntries` 0xBCBA0), and the sprite heap's free list is last in, first out: a block holds another row's picture in
each step. interp.cpp paired 2D nodes by address, so it took the two middle rows, 90 pixels apart and so under the 160 of a cut, for
sprites on their way to each other's place: the silhouettes of locked cars lay on top of each other halfway for most of a slide. `KeyCarousel`
now pairs these sprites by class, entry and picture or "?" (`XItem::key`; for all other items the key is the address). The lists of the
rewards are the same widget. A new widget that makes its sprites again in every step of an animation needs such a key too.

#### High refresh rate: the rest (agent 32, 2026-11-26)

Runs: build/agent_port32/ (run.ps1 = agent 28's runner with `-exe deburn32.exe`, `-vclock 0` for real-clock runs;
cmp.ps1 `-mode race|crash|mp` off / on pairs; cmpstate.py = agent 28's plus the `extra` hash). All in
port/render/interp.cpp; nothing in src/.

**What the extra frames draw that agent 28's did not.** A second list next to agent 28's `State`: `XList` items, each
a matrix or a float at an address, captured at the timer hook (`CaptureExtras`), paired between S_n-1 and S_n by
address, kind and a **guard** (a value whose change is a cut: a wheel's or panel's state byte, a part's owner and
index), written for each extra frame (`ApplyExtras`) and put back to S_n after it (`RestoreExtras`). Kinds: X_RIGID
(quaternion + linear, agent 28's `MatBetween` with its 25 m cut), X_WHEEL, X_LINEAR (every element: skins), X_FLOAT
(linear while a step changes it less than a limit), X_ANGLE (the shorter way round).
- **Models** (what DrawModelAtLod 0x303D0 reads, placement P and block B = P + 0x80): the wheels B + i * 0x40
  (model+0xD of them; car-relative, world space in state B+0x4AC+i = 3: knocked off), the body panels B + 0x180 + i *
  0x40 (model+0xC; world space from state B+0x4B2+i >= 3), and for damage-skinned models (B+0x101B) the eight skin
  matrices B + 0x500 and each skinned panel's two at B + 0x900 + i * 0x80. For the race cars (P = car+0x10) and the
  **flow cars** (g_flowCars 0x731E90 / g_hudCarCount 0x731F9C: traffic cars that were hit, now physics bodies,
  drawn by RenderTraffic 0x1A4710 from P = car+0x1360, B = car+0x13E0, whose placements are interpolated too).
  The body's lean is in the placement itself (DrawModel 0x18DE00 resets the tilt pair P+0x44..0x50 to 0 / 1 every
  draw), and the suspension in the wheel matrices, so both now follow.
- **Wheel spin** (X_WHEEL): `B3_INTERPWHEEL=1` logged car 0's wheels: the spin rate B+0x4E8+i * 4 is rad/s, one
  step turns a wheel by rate x 1/60 s to 0.1 degree (174.65 degrees at 182.9 rad/s, 112 mph), about +x for the even
  (left) wheels and -x for the odd ones (RenderTraffic's spinA / spinB = -angle likewise), and reaches 175-390
  degrees a step at speed, where the shorter way round turns the wheel backwards. When the rate predicts more than
  135 degrees a step, the full turns that bring the shorter rotation nearest the predicted one are added about the
  axle; a rate that did not change over the step is not trusted (the crash physics leaves it frozen while the wheel
  tumbles: 122.457 rad/s for 30 steps with turns of 6-20 degrees). Checked over 14,000 wheel steps (out_w2): at
  185 degrees a step the half-way picture is 92.5 degrees the spin's way.
- **Traffic wheels**: RenderTraffic builds them per draw from the record's spin angle rec+0x128 (X_ANGLE) and
  steering rec+0x130 (X_FLOAT).
- **Detached parts in flight**: the car manager's part pool g_carMgr+0xD3380 (64 x 0x4E0, in-use bits +0xE9C98),
  state 2, the matrix at *(entry+0x204), guard = owner block and part index.
- **Debris and glass chunks**: the four shape-particle pools are analytic (DrawShapePool 0x3C390: p + v t + g t^2
  at the effects clock g_effectsManager+0x64578), so the clock is interpolated (X_FLOAT).
- **Already smooth since agent 28** (no change needed): the point sparks (DrawSparkList 0x44170: pos + vel dt +
  gravity at g_worldTime, which agent 28 interpolates), the particle light trails (CTrail, birth times + camera
  history), the glow sprites and car lights (queued at draw time from the interpolated car matrices: DrawCarLightGlow,
  DrawBoostFlameGlow), the flash quad.
- **Split screen** (CB3TwoPlayerSplitScreenStage, g_game+0x2D5F8): eligible now; its Render 0x20B30 updates both
  cameras, so g_viewCamera2's target is interpolated like the first (`State::cam2*`). Put back in addition (found
  with `B3_INTERPDIFF=1` in a split race): g_boostEffectView2 0x4D63E0, the second view's trail camera history
  (g_trailCamHist[1], range now 0x5492B0..0x549DF0), g_compositeParity 0x7547A0. `B3_INTERPSPLIT=0` turns split
  screen back off (a test aid). Split screen steps two 1/60 s steps per Swap (the 30 Hz mode), so at 144 Hz each
  simulation frame now gets 4-5 presents.
- Left over in the diff (crash mode, split screen), not put back because every render rewrites them: traffic records'
  light samples / visibility (rec+0xCA..0xCC+), RenderTraffic's wheel scratch block g_world+0x3B1A0 (`g_649B9E`+2
  in symbols.csv), the race cars' light samples (g_racers+0x6C), the view cameras, the render caches.

**Evidence.**
- *State unchanged* (headless, B3_STATELOG=60 with the deterministic aids, off vs FRAME RATE 144; the state line has
  a new `extra <hash> <n>` field over every item above): Single Event race 119/119 samples identical in all parts
  and in `extra` (61-127 items) apart from agent 28's noise floor (the intro fly-by's camera, t 0-4 s; positions
  identical); **Crash mode** (the crash and its four replays) 117/117 identical in every part, up to 450 items (15
  flow cars, 20 detached parts, 14 skinned models); **2-player split screen** 289 samples over 288 s, identical
  but for the same t 0-4 s camera samples, which two off runs also differ in (out_mp_off_a / out_mp_offb_a). Agent
  28's off and on runs (out_off_s6 / out_on_s6) against this build's: identical (same frames, same hashes but the
  noise floor).
- *Consecutive presents*: `B3_INTERPLOG` now prints per present the first flow car, the first detached part, car 0's
  wheel 0 and the effects clock (out_xl1: flow car z 1619.0703, 1619.0372, 1619.0026, 1618.9679, 1618.9331 ...;
  part y 149.3874, 149.3672, 149.3460, 149.3248 ...; clock in steps of 0.00694 s). x2_sheet.png: nine consecutive
  presents of a Crash mode crash, on (top) vs `B3_INTERPX=0` (agent 28's set only, bottom): the flying wheel and the
  hit car move every present on top, hold for five and jump below. x1_sheet.png (Impact Time), mpx_sheet.png (split
  screen: 15 consecutive presents, both halves complete, wall-scrape sparks moving).
- *CPU*: `B3_INTERPDEBUG=1` prints per 300 frames the time per extra frame. Real clock, Vulkan 640x480, VSync off,
  limiter 59.94, race (out_real2): 57-59 simulation frames and 138-143 presents a second; an extra frame's render
  4.4-6.2 ms, the interpolation itself (Apply + Restore, agent 28's and the new items) 16-19 us, the capture 9 us per
  simulation frame. Headless, Crash mode with 450 items: at most 51 us per extra frame and 37 us of capture, against
  a 3.1 ms render (1.6 %).

**Still not interpolated**, and why:
- The ribbons' newest segments: light streaks (CStreak), the spark streaks the fire sparks lay (UpdateSparks
  0x18AF90 -> SpawnSparksAlongLine), scrapes and skids add a point per step at the S_n position; the older points
  are fixed in the world and fade by the interpolated clock, so only the head is one step ahead of the car.
- Crash props knocked loose (lamp posts, signs): SCrashPropTable::Draw 0x1ACE00 draws only the standing ones; the
  loose ones were not seen to move in these runs and were not traced.
- The HUD: its widgets' sprites (CFeSprite in the front-end heap layers) are positioned by per-step Update code; a
  generic sprite lerp would also move text and glyph layouts the widgets build at SetText time. It shows S_n, one
  period ahead of the world, as before. *(Superseded: agent 34 interpolates the nodes, with text re-layouts as cuts,
  and the widgets' own floats; "The HUD and the front end at the display rate" below.)*
- The front end: mode 4 runs the menu update and draws in one pass with no CFrameTimer::Update call between them, and
  the car-select 3D (FeLoaderSlot3 -> EntityMgrSetLobbyCursor 0x1AE6F0) is drawn from inside the update
  (g_feFade.Update), so there is no render-only half to repeat; it needs its own hook and a split of that
  update. *(Wrong, agent 34: mode 4 is only the loading arm; the menus run in case 5 as the task g_game+0x2CE68, with
  CFrameTimer::Update between their steps and FeLoaderSlot3 = the task's Render; see below.)*
- Online races (CB3OnlineStage): not reachable in the offline port.

**Regression**: FRAME RATE off runs none of the new code (the extra capture runs only with B3_STATELOG). The
standard race script exits 0 without traps, off (out_reg1) and on (out_regon1); off-mode Vulkan screenshots at
9000 / 12500 / 13500 equal deburn28.exe's apart from a 4x3-pixel spot at 12500 that also differs between two runs
of this build (out_vk28, out_vk32, out_vk32b).

**Test aids added**: `B3_INTERPWHEEL=1`, `B3_INTERPX=0` (agent 28's items only), `B3_INTERPSPLIT=0`; the
B3_INTERPDEBUG lines also print the item counts (flow cars, parts, skinned models) when they change, and the CPU
cost.

#### The HUD and the front end at the display rate (agent 34, 2026-11-26)

Runs: build/agent_port34/ (run.ps1 = agent 32's runner with `-exe deburn34.exe`; cmp.ps1 `-mode race|crash|mp|fe|pause`
off / on pairs with every deterministic aid; cmpstate.py = agent 32's plus the `ui` and `widgets` fields; cmpfe.py
compares the front end's state lines; dumpcmp.py compares B3_STATEDUMP files; stepsyms.py names B3_INTERPSTEPDIFF
lines; cropsheet.py tiles one box of consecutive presents). All in port/render/interp.cpp; nothing in src/.

**The front end is a task like a race.** Agent 32's "mode 4" was wrong: CB3Game::Update's case 4 is only the loading
arm. The menus run in case 5 with g_game.current = the loader task CB3FrontEnd at g_game+0x2CE68 (vtable 0x3A9E7C;
`interp check ... mode 5 ... current +0x2CE68` in every agent 32 log): per step the menu flow's message 4 and
CFeFade::Update 0x636D0 (the fade, the current screen's Tick, the widgets' Slot0), the task's Update
(CB3FrontEnd::Slot2 0x14C80: the movie, sub-objects); then FrameService, **CFrameTimer::Update**, RenderCurrent = the
task's Render (FeLoaderSlot3 0x14D20: the clear and, on the car-pick screens, the lobby 3D pass
EntityMgrSetLobbyCursor 0x1AE6F0) and the Update tail (the front-end sprites, EA Trax, the Swap). So the existing
hook already sits between the menus' steps and their draw, and PortRenderOnlyFrame is their render half: the front
end only had to be made eligible (`FrontEndEligible`: mode 5, current = +0x2CE68). The front end's timer is the
33.3 ms one (StartTask), but Update(1, 4) still gives one step per Swap at 59.94 Hz.

**What moves, and where it lives** (found with `B3_INTERPSTEPDIFF=<frame>`: every dword of .data / .bss the steps of
that frame changed, with its float value; and `B3_INTERPUIDUMP=<frame>`: every 2D node).
1. *The 2D nodes.* The HUD (g_hudManager 0x54F900: players[i].view at +0x14 + i * 0x70) and the front end
   (g_feTexDict 0x557A20, g_feSprites557A50 pool records) draw CSpriteView trees: CGt2dFrame frames (pos, size, colour;
   SaveRect / Sync 0x1C17A0 / 0x1C1670 resolve them into the saved copy every render) and per pool record sprite nodes
   (Draw2DPool 0x1C6500: pos +0x00, size +0x08, colour +0x10, draw data +0x20..+0x37, parent frame +0x38, callback
   +0x3C). Resolved units are the 640x480 layout's pixels (both roots scale by 1 x 0.933). The widgets' per-step code
   writes these: slide-ins and fades through the widget's root frame (CB3HUDComponent::UpdateTransition), pop-up
   messages (pos, size and alpha of their text sprite), the menus' list slides.
2. *The widget objects' own floats*, read by draw callbacks at draw time: the menus' bouncing arrows (a timer in
   g_widgetMgr, 0x550D58), the screen fade (CFeObject +0x1DC timer / +0x1E0 alpha = 0x557A5C / 0x557A60; g_feObject
   0x557880 is 0x1A00 bytes and contains g_feTexDict at +0x1A0), HUD bar values and clocks (g_boostBarWidgets
   0x3FD550.., g_timeWidget ...), screens' phases.
3. *The game clock* g_timeNow 0x4AE200: the EA Trax panel's slide (CB3EATraxDisplay::Update 0x2EA40, called by its
   Render: dt = g_timeNow - its last time) and draw-time blinks.
4. *The car-pick screens' 3D*: no car turns; the lobby camera orbits. The screen's step moves g_viewCamera's target
   and calls CViewCamera::Update 0x1C8A60 itself (0xC093A), which writes the RenderWare camera frame, view window and
   m_texProj; the front end's render does not call it.

**Design.**
- 2D nodes (`CaptureUi`, X_UIFRAME / X_UISPRITE items in agent 32's XList): each frame (tree walk from the view's
  root) and each sprite of the drawn pool records, paired by address and a guard: the parent; for a sprite also the
  draw callback and, for text sprites (SetText 0xF68E0: FeTextDrawA / FeTextDrawB), the string pointer, its measured
  width (1 / width at +0x24) and its flags. Pos, size and colour are interpolated; the draw data (text pointer, uvs,
  texture, packed colours, 1 / size) stays S_n. A text whose string width changes (a re-layout) is a cut, so a text is
  never drawn at a place between two layouts; a number whose width stays (the digits are equal width,
  FontEqualiseDigits) keeps moving with its parent. Text glyphs scale with the node's size (FeTextDrawB: scale = size x
  the S_n 1 / size), so a growing pop-up stays consistent. A node that moves more than 160 layout pixels in a step is
  a cut. Restore writes the 56 captured bytes back.
- Widget floats (`kRanges`: 0x3FD460..0x3FFA60, the HUD widgets; 0x54F900..0x567170, g_hudManager, the HUD statics,
  g_widgetMgr, g_feObject, g_screenMgr): both ranges are copied at the hook; a dword is interpolated (X_RANGE) when the
  step changed it, it changed in the step before too (an animation in progress: a one-off change, a new selection's id,
  a pointer, is never interpolated; an animation's first step is not either), and both values are normal floats of
  magnitude 1e-6..1e6 or +0. Zero only as +0: 0x80000000 is a flag bit or the 0x80000000 alias base more often than
  -0, and lerping it to +0 crashed Draw2DTextBoxA in the first version. Restore writes back only the dwords whose value
  is still what this wrote.
- g_timeNow is an X_FLOAT (as g_worldTime). The EA Trax panel's sprite view memory (InitSpriteView at 0x45B9E0, 0xF0
  bytes; info.slide at 0x45BA30) joined kPutBack: with the clock interpolated, the extra frames advance the slide, and
  agent 28's put-back (0x45BB00..: the clock) did not cover it (found by B3_STATEDUMP: the off run's slide moved 1/60
  per step, the on run's had run ahead).
- The front end's camera: Capture keeps g_viewCamera's target in the front end too; when Apply moves it, it saves the
  CViewCamera (0x98 bytes at 0x4D6200) and calls CViewCamera::Update, and Restore calls it again with S_n and then
  copies the saved bytes back (TexProjection leaves column 3 of m_texProj unset: stack garbage otherwise differs).
- The in-race pause menu is eligible too (`B3_INTERPPAUSE=0` turns it off): its steps run the menu and freeze the
  world; the extra frames redraw the frozen race and the menu's 2D. FE / race switches: another g_game.current is a new
  start (nothing paired across a load).

**Evidence.**
- *State unchanged* (B3_STATELOG with every deterministic aid, off vs FRAME RATE 144). The front end got its own state
  line (`festate`, every n steps of g_frameCount: the current screen g_feCurrentScreen, the menu flow's state, the
  lobby camera's placement, the 2D nodes' hash, and `widgets` = a hash of all the bytes of both ranges); the race line
  gained `ui` (the HUD nodes) and `widgets`. fe mode (the race script's menus plus up / down / right / left on the
  option and car-pick screens, 9650 frames): **962/962 samples identical**, the same 9 screens at the same frames.
  race: 119/119 identical in every field but agent 28's noise floor (the intro fly-by's camera t 0-4 s, positions
  identical; one pair had no noise at all); crash: 6 events, 129 samples, all identical; mp (split screen, both HUD
  views): 222/222 but the same t 0-4 s camera samples; pause (two pauses with menu moves, 14000 frames): 178/178 front
  end + pause samples and 53/53 race samples identical but the noise floor. Final build (out_*_f): fe 962/962, race 119/119, crash 129/129, mp 222/222 (race
  and mp but the t 0-4 s camera samples), and the front-end samples of every mode 163-167/163-167; no crash or trap.
- *Whole data range* (`B3_STATEDUMP=<frames>`: 0x3B2360..0x759000 at the hook, compared with a second off run's dump
  to remove the runs' own noise of ~800 dwords: heap pointers, the 3D listener): at menu frames 7300 and 9150 **0**
  dwords differ between off and on beyond that noise; at race frame 12250 553 do (g_streakVerts, g_localSlotA,
  g_laneEntries, aiDrivers, g_rumbleHead, column 3 of m_texProj), and the same set differs with every agent 34
  feature off (`B3_INTERPUI=0;B3_INTERPRANGES=0;B3_INTERPCLOCK=0`): agent 32's render scratch.
- *Menus react to input as before*: the same screens at the same steps (above), and B3_INPUT stays on simulation
  frames (extra Swaps do not step it).
- *Consecutive presents* (Vulkan, B3_SHOTEXTRA): vfe2_crop.png (the main menu's list sliding out after A: SINGLE
  EVENT 40.1, 34.6, 30.7, 29.0, 23.5, 17.9 ... px per present where the steps go 44, 30.7, 17.3), vhud1_crop.png (the
  speedometer sliding up and fading in at the race start, every present a new place), vcar1_crop.png (the car-pick
  camera's orbit, camera x 4.1248, 4.1258, 4.1411, 4.1565 per present), vpause_sheet.png (the pause menu over the
  frozen race), x logs: a HUD pop-up text fading 0.991, 0.964, 0.936, 0.933, 0.908 with its position; the fade alpha
  0.16667, 0.17266, 0.19000 between steps of 0.04167.
- *CPU* (real clock, Vulkan 640x480, VSync off, limiter 59.94, FRAME RATE 144, `B3_INTERPDEBUG=1`): menus 60
  simulation frames and 143-144 presents a second, an extra frame's render 0.55 ms (car-pick screens 1.5-2.8 ms: the
  cube map, the garage and the car; the two 50 fps windows are the car loads), apply + restore 2-4 us, capture 24 us
  per simulation frame (most of it the two ranges' copy and compare, ~100 KB); race 59-60 simulation frames and
  138-144 presents a second, render 2.7-4.4 ms, apply + restore 10-15 us, capture 28 us (agent 32's 9 us + the
  ranges and nodes).

**Still not smooth**, and why:
- A widget animation's first step, and one-off jumps (a selection bar moving to the next row is a node move: it is
  interpolated if under 160 px; a widget float changed once is not).
- Text content: digits and strings change per step (the speedometer's number, timers), as on the console; a string
  whose width changes is a cut.
- What draw callbacks compute from data outside the ranges and the nodes (anything packed: byte colours of text,
  gradient colours in SetupGradientRect's ints; the HUD's boost pips are render-side and put back as before).
- The movies (the menu background is decoded per step at the movie's own rate: a 30 fps picture), loading screens
  (case 4 has no hook), online screens and races.
- Agent 32's list (the ribbons' newest segments, loose crash props).

**Regression**: FRAME RATE off runs none of the new code (the captures run only when `on`; B3_STATELOG /
B3_STATEDUMP / B3_INTERPSTEPDIFF only when set). The standard race script exits 0 without traps off and on
(out_reg_off, out_reg_on); off-mode Vulkan screenshots at 9000 / 12500 / 13500 with the deterministic aids are
identical to deburn32.exe's (12500: a few pixels, max 19 / 255; out_vk32d / out_vk34d). Without the aids two runs of
either exe differ by load timing (out_vk32 / out_vk34).

**Test aids added**: `B3_INTERPUI=0` (no 2D nodes), `B3_INTERPRANGES=<mask>` (0 = no widget floats), `B3_INTERPCLOCK=0`,
`B3_INTERPFE=0` (the front end at 59.94 Hz), `B3_INTERPPAUSE=0`, `B3_INTERPSTEPDIFF=<frame>`, `B3_INTERPUIDUMP=<frame>`,
`B3_INTERPRANGEDUMP=<frame>` (60 frames of range items), `B3_STATEDUMP=<frame>[,..]`; B3_INTERPLOG prints per present the
2D node and the widget float that moved most, and the fade alpha.

### PC SETTINGS in the pause menu (agent 30, 2026-11-26)

Runs: build/agent_port30/ (run.ps1 = agent 28's runner with `-exe deburn30.exe`), outputs out_<tag>/, contact sheets
p1_sheet.png .. p4_sheet.png, menu_sheet.png.

**The pause menu.** Start in a race enters the menu-flow state CB3PauseState (g_menuFlow+0x90, OnMessage 0x6B5B0 in
src/frontend/flow/partycrash.cpp), whose ENTER calls `g_screenMgr.m_s0054.Activate(false, instant)`: screen
CB3PausePage (g_screenMgr+0x54), Activate 0x85F70. For a race (a = false) it lists RESUME (text 0x468), RESTART
(0x474, unless the mode's slot 38 says it cannot), RESTART EVENT (0x2720, a series past its first stage), AUDIO (0x60C),
CONTROLLERS (0x2B8) and QUIT (0x47C / 0x480 / 0x470 by session), with an action per row at +0x44 (0 resume, 1 / 2 the
restart prompts, 3 AUDIO, 4 CONTROLLERS, 5 QUIT's prompt) that UpdatePauseMakeChoice 0x863F0 dispatches on A. AUDIO and CONTROLLERS
leave the screen with result 0x4C / 0x4D, which CB3PauseState turns into the options state CB3MyBurnoutSettingsDetailState (+0x400,
0x69460) with argument 1 / 3; that state's `m_fromPause` (+0x58) is set when it was entered from +0x90, i.e. **from the
pause menu**, and it gives the AUDIO screen (Prepare 0x828F0) its in-race flag. Its code 1
returns to +0x90, which re-opens the pause menu with the cursor kept (ENTER from +0x400: not `instant`); code 6 resumes
the race (state +0x30). The same screen object with a = true is the online lobby's seven-row menu, so it has room for
seven rows (+0x08, 8 bytes each) and seven actions; the race menu has six at most.

**Hooks** (port code only, src/ untouched):
- port/src/frontend/screens/pausemenu.cpp, a partial override: `#define Activate Activate_Xbox` around the
  original TU (nothing else in it calls an Activate), plus `PortPauseActivateXbox`. The real
  `CB3PausePage::Activate` is port/frontend/pausemenu.cpp's: it runs the original (with the cursor parked at 0 so the
  original's list never holds a cursor beyond its own rows), then for a = false moves QUIT down one and puts PC
  SETTINGS (`PcSettingsMenuLabel`) in its place with **action 3, AUDIO's**, and lays the list out again
  (`m_w0AC4.Release()` + `Setup(84, 240, 30, 40, ..)`, as Func_86D90 does for the lobby's voice row). Rows: RESUME /
  RESTART / AUDIO / CONTROLLERS / PC SETTINGS / QUIT.
- port/src/frontend/flow/options.cpp: ENTER with argument 1 from the pause menu opens PC SETTINGS instead of
  AUDIO when the pause menu's cursor is on that row (`PortPausePcSettingsChosen`: the cursor at +0x04 survives the
  screen's release). Sharing AUDIO's action means UpdatePauseMakeChoice and CB3PauseState stay the original code.
- port/frontend/pcsettings.cpp, `PcSettingsEnter(bool fromPause)`. In the race the pages are drawn as the pause menu's
  AUDIO page (Prepare modes 1 / 2): heading `SetText(5, caption)` (the pause style, no DRIVER DETAILS logo, so no
  g_feCurrentScreen trick), the fader in style 7 with the fader layers' modes 16 / 8 (the translucent panel over the
  race, as the pause menu's FeFaderBegin), prompts with 0x80 added (0x18A on category pages as AUDIO's in-race
  prompts, 0x185 on the top / keyboard pages: the Start Resume hint appears). The pad is the pausing player's
  (`padOfPlayer[g_game.feLocalPlayer]`, as the AUDIO screen's Slot0). **Start resumes** from any page (code 6 with the
  slide-out, as AUDIO's Start, CPad::StartButton 0x20D40): the settings stay as they are (all already live) and are saved
  as a Confirm would. B on the top page returns to the pause menu (code 1).

**What applies mid-race.** Everything is live; none needed a "next race" mark.

| Setting | In the race | How |
|---|---|---|
| Widescreen Off / On / Fill | at once | `SwapRaceViewShapes`: each view slot (g_graphicsManager + 0x90 + n * 0xA0) holding one of SetView / SetSplitViews' 4:3 pairs (ratio, scale) gets its 16:9 counterpart or back: full screen (4/3, 1.0) / (16/9, 1.2), split top / bottom (8/3, 1.35) / (32/9, 1.62), side by side (2/3, 0.55) / (8/9, 0.75); the views' layout (one player, split, the split results' winner view) is kept, which SetView(0) would not. Fill's widening is undone before and re-applied after (PortWideViewsFrame recognises its own values). The backend's targets re-size live as in the front end |
| Resolution, display mode, AA, anisotropy, sharpening, bloom, motion blur, overlay, VSync, limiter | at once | the existing live paths (RescaleTargetsImpl etc.) |
| HUD / menus (incl. Edges) | when the HUD slides back in on resume | the pause hides the race HUD; its slide-in re-reads the anchors of the rectangles port/hud/hudlayout.cpp re-widens every frame |
| Frame rate, crash cameras | from the next race frame / 30 Hz scene | read every frame; interpolation is off while paused (feLocalPlayer != -1) and starts fresh on resume |
| Units | the speedometer at its next reading (every frame while moving); distances at once | port/src/hud/speedo.cpp: the TU's headers are included first, then `#define g_language (PortSpeedoLanguage(this))` reaches only CB3HUDSpeedo::Init / Update; the helper remembers per speedometer (statics 0x3FDD48 / 0x3FEE98) the unit class it shows and, when the setting's class differs, re-runs Init's SetText of the unit sprite with Init's arguments (CFeSprite::SetText 0xF68E0 only writes the sprite's fields, no allocation) |
| Vehicle / scenery detail, volume, rumble, keys | at once | per-frame / per-use reads as before |

**Checked** (Vulkan, the Single Event race script, pause at frame 13000):
- p1_sheet.png (out_p1): pause menu with the new row (13200), PC SETTINGS top page in the pause style (13800), DISPLAY
  (14200), widescreen On mid-race (14800: `internal resolution 853x480`), resolution 1024x768 mid-race (15300:
  `1024x576 .. in 1024x768`), back to the top, back to the pause menu with the cursor on PC SETTINGS (16100), RESUME:
  the race continues at 16:9 1024x576 (17000, 18500: the HUD 4:3 centred, the game's own 16:9 strips at the top and
  bottom as in a race started in widescreen, out_ws1).
- p2_sheet.png (out_p2): HUD Edges + GAMEPLAY > UNITS Metric, then Start on the GAMEPLAY page: the race resumes, the
  speedometer reads kph at once (16700 "127 kph", 19000 "208 kph"), the HUD at the edges (same layout as a race started
  with Edges, out_ws2).
- p3_sheet.png (out_p3): FRAME RATE Display (144), CRASH CAMERAS 60 Hz, overlay, SSAA 4x mid-race (`1707x960 ..
  supersampled 2x2`); after RESUME `interp on at frame 18051`, 300 presents / s, the HUD in Edges immediately after
  resume (18060), a crash at 60 Hz (18200), the race goes on to 22500.
- p4_sheet.png (out_p4): Fill then B (Cancel) on DISPLAY mid-race: back to 640x480 4:3, the race resumes normally.
- Regression: the race script without pausing (headless, out_reg1) exits 0, no traps; the front end's PC SETTINGS
  pages (agent 28's menu script, out_menu, menu_sheet.png) unchanged.

Not tested: split-screen pause (the view swap handles the split shapes; the pad is the pausing player's), the series'
RESTART EVENT row (seven rows, the maximum), real-clock / VSync runs mid-race.

### Separate volumes and the performance overlay levels (agent 37, 2026-11-26)

Runs: build/agent_port37/ (run.ps1 = agent 34's runner with `-exe deburn37.exe`; wavsplit.py; crop.py crops / sheets;
pc.ini, fill.ini, old.ini; outputs out_<tag>/).

#### Separate volumes: GAME AUDIO / MUSIC / ANNOUNCER under MASTER

**Where each kind of sound comes from** (B3_AUDIOLOG, B3_FILELOG and B3_WATCH traces of g_musicPlayer 0x4115E8):
- **Music** = every DirectSound stream except the DJ's, and every RenderWare Audio stream. The EA Trax songs
  (`tracks\_EATrax0/1.xwb`, WMA) play on a pool `CAudioStream` (g_audioStreamPool 0x40B318, two streams) with
  `m_group` (+0x2E) = 13 (CMusicPlayerImpl::UpdateStream 0x152F30); the front end's movie soundtracks
  (`ovid\movie.xwb`, CFeLoadTask) on a pool stream with group 0; user soundtracks on CMusicStream (0x155720, its own
  stream). Every `.rws` on the disc is music: `tracks\_femain.rws` (title), `crash1..20.rws` and the tracks'
  CRASH1-3.RWS (crash cameras, Crash mode) on the RW stream voices (src/renderware/audio/stream/).
- **Announcer** = the Crash FM DJ. The game has no in-race commentary; the spoken voice is the DJ's lines, XACT
  wave banks of WMA entries: `tracks\E_DJGEN.xwb`, `E_DJWWW.xwb`, `E_DJUS/EU/AS.xwb` (regions), `E_DJM*.xwb` (one per
  event kind: djmfo, djmgp, djmra, djmel, djmrr, djmbl, djmcr; Func_1551E0 0x1551E0) and each track's
  `<track>\E_DJRACE.xwb` (LoadTrackBank 0x1550B0); `E_` = g_bankLanguage[g_language]. They do **not** share the music
  stream: the player plays them on its second pool stream, `m_streamObj2` (+0x5E0), with `m_group` = 14 (menus:
  Func_1544C0 0x1544C0, PickTrackBank 0x155630; races: Func_154A70 0x154A70 steps 3-8, Func_1554A0 0x1554A0 picks
  the bank; mode 4 Func_154800 0x154800), while the game itself ducks the music stream (-8 dB measured below).
  Before each DJ line and each new song the player plays a station ident, `sound\Ident0..9.awd` (one 16 kHz wave
  named `ident`, loaded by Func_1543B0 0x1543B0, played by Func_154270 0x154270 on a pool voice / two channel
  handles): put with the DJ on the ANNOUNCER dial.
- **Game audio** = everything else: the RW voice handles (the player car's channels and FX-in engine voices, menu
  cues) and the pool sounds (3D: AI engines, tyres, scrapes, impacts, ambience).

**The game's own sliders** (Driver Details > Settings > AUDIO, CB3MyBurnoutSettingsAudioPage 0x82BB0): row 0 = g_effectsVolume
0x4AE1D4 (effects, percent), row 1 = g_audioVolumeA 0x4AE1D5 (music, percent). The music player scales
the EA Trax stream, the DJ stream and the ident by A (Func_153BE0 0x153BE0: +0x620 = g_sfxScaleA x A / 100, +0x628
= g_sfxScaleB x A / 100), the movie soundtracks by the louder of A and B (feloadtask.cpp). So on the Xbox the DJ
follows the MUSIC slider. They keep working: the port's dials multiply on top at the mixer.

**Port.** port/audio/mixer.cpp: every voice has a category (`paudio::Category`: CAT_GAME default, CAT_MUSIC,
CAT_SPEECH, `VoiceSetCategory`); MixVoice multiplies its bin gains by the category's dial (`SetCategoryGain`, read
every 256-frame block). A voice at 0 still plays on (position, buffers, completions), as a silent voice always has
(agent 12), so the game's pools behave the same at any dial. FX-in voices are not scaled again (their sources were).
Tagging: dsstream.cpp `UpdateCategory` at every call into a stream (the game polls GetStatus each frame): a stream
whose callback is `StreamPacketDone` (0x1CE260) and whose context (the CAudioStream) has m_group 14 is speech, any
other DirectSound stream music (the two pool streams take turns, so it is re-read each time); rwastream.cpp: every
layer voice music; rwasound.cpp `RwaWavePlay`: a wave named `ident` speech, others game. Settings (`[audio]`,
percent in the file, gains like B3_AUDIO_VOLUME in the environment, default 100): `game_volume` / `B3_AUDIO_GAME`,
`music_volume` / `B3_AUDIO_MUSIC`, `announcer_volume` / `B3_AUDIO_ANNOUNCER`; live through
`PortAudioSetCategoryVolume`. PC SETTINGS > AUDIO: MASTER VOLUME, GAME AUDIO VOLUME, MUSIC VOLUME, ANNOUNCER VOLUME
(volume bars, 5 % steps; four rows). `B3_AUDIO_STATS` adds an `audio-cats:` line per second: each category's share of
the speakers (downmixed as the output, after its dial, before the master; -180 = silent), the dials and the master.

**Measured** (build/agent_port37/wavsplit.py, wavsplit.txt). Four headless runs of the race script with the
accelerator held to frame 17000 (`11400:rt:20000`), made deterministic with `B3_AUDIO_NULLSYNC=1 B3_DVDSYNC=1
B3_FIXEDTIME=1`, recorded with B3_AUDIO_WAV (B3_AUDIO=null, nothing played aloud): def (all 100), g0 / m0 / a0
(B3_AUDIO_GAME / MUSIC / ANNOUNCER = 0). A DJ line does not come on its own within a scripted race (the race step
only reaches it when a song's countdown runs out mid-song and a crash resets it), so the runs poke the player's race
step to 3 at frame 15600 (`B3_POKE32=15600:411BDC:3`): the game then plays an ident, opens
`tracks\US\C3_V1\E_djrace.xwb` and speaks for ~11 s. Mixing is linear, so def - g0 = game, def - m0 = music,
def - a0 = speech:

| window (s of the mix) | def | game (def - g0) | music (def - m0) | speech (def - a0) | game + music + speech - def |
|---|---|---|---|---|---|
| menus 60-160 | -26.1 | -54.8 (menu cues) | -26.1 | silent | -108.5 |
| race 225-244 | -16.0 | -27.7 | -16.3 | silent | -80.0 |
| ident 221-224 | -19.6 | -30.1 | -20.3 | -32.2 | -96.3 |
| DJ line 267-275 | -16.9 | -37.6 | -25.5 (ducked by the game) | -17.6 | -92.7 |
| after the DJ 279-287 | -22.1 | -34.7 | -22.3 | silent | -96.3 |

dB RMS; the residual is 16-bit rounding (and the soft limiter's knee in the race window: 0 clipped samples). In the
stats every dial at 0 shows its category at -180 in all 285 seconds while the other two are identical to def's,
second by second. Live: the menu run (out_pcaudio, `pc.ini`) changed the dials on the AUDIO page and the stats
followed at once (`dial 90%` / `85%` / `95%`), Confirm wrote `game_volume=90`, `music_volume=85`,
`announcer_volume=95`. Screenshots: out_pcaudio/shot_8300.png (the page), shot_9800.png (after the changes).

#### Performance overlay levels and its look

`[video] perf_overlay` / `B3_PERF_OVERLAY` is now 0 Off, 1 FPS, 2 FPS + FRAME TIME (`PortPerfOverlay`; an older
file's `perf_overlay=1` is FPS). GRAPHICS > PERFORMANCE OVERLAY cycles Off / FPS / FPS + Frame Time. port/xd3d/device.cpp
still measures and sets the full reading (untouched); gfx.cpp `OverlayText` formats it by level: `60 FPS`, or
`60 FPS  16.7 MS  WORK 6.1`. The look (vk_backend.cpp DrawOverlay), replacing agent 26's yellow text on a black box at
the top left:
- smaller: one glyph pixel = picture height / 360 (rounded; 7-pixel text at 480 lines, 21 at 1080, 42 at 2160)
  instead of / 240;
- top-right, right-aligned, inside the black band the game keeps at the top of its picture (h / 30: 16 of 480 lines,
  measured in races and menus), centred in it: it never covers the picture nor the race HUD's LAP panel, in 4:3,
  16:9, Fill and every HUD layout;
- muted: figures light grey (0xDCE0E4 at 88 %), units and WORK dimmer (0x939AA3 at 82 %), a one-pixel shadow and a
  31 % black plate (invisible on the band, there for screens without one);
- drawn after supersampling's box filter at the presented size, so it is as crisp with SSAA as without.

Screenshots (`out_<n>.png` = the window's picture): overlay_sheet.png (crops: FPS race / menu at 1x, FPS + FRAME TIME
race with FRAME RATE 144 / menu at 1x, at 3x (B3_RES_SCALE=3), Widescreen Fill 2560x1080 with SSAA 4x race / menu);
full frames out_ov1/out_12500.png, out_ov2/out_12500.png, out_ovfill/out_12500.png; c_oldini.png (old file: FPS).

**Regression**: every run above exits 0 with no TRAP lines; defaults (all dials 100, overlay off) mix exactly as
before (the dials multiply by 1; the category stats are only with B3_AUDIO_STATS) and draw no overlay; old.ini
(`volume=50`, `perf_overlay=1`, no new keys) starts with master 50 %, dials 100 %, the FPS overlay.

### Car body deformation (agent 22, 2026-11-25): a local named `cl` in inline asm

User report: the bodywork never crumples in crashes. **Cause: a src/ bug, not the renderer.** In
`ImpactVehicleDeform` 0x12FA40 (src/physics/partdamage.cpp), the hand-expanded ClampF stored its result with
`__asm movss cl, xmm0`, `cl` being the C local. Inline asm reads `cl` as the register CL (number 1), so it
assembled as `movss xmm1, xmm0` (port exe: `F3 0F 10 C8`): the clamped hit strength never reached the variable, and
`fx->m_17c` / `m_180` got the stale stack slot (0.0). 0x12E4D0 then returns at its `0.0002 > m_17c` test, so no
hit that goes through 0x12FA40 (crashed-car contacts from the bank update 0x110AF0 at 0x1110E2, car-car
0x111FDE / 0x112106, 0x1270D0) moved a
part: no AddHit queue, damage level (+0x1014) stuck at 0, no panel swings or detaches. Fix: the local renamed
`clamped` (marked BEHAVIOUR FIX in the source; physics/partdamage harness 43/58 before and after). It was the only
register-named C operand of inline asm in src/, include/ and port/ (grep of movss/maxss/.. with al..dl/ax..sp).

How it was found (in order; each step ruled a layer out):
- Rendering is fine: the damage-skinned draws (`DrawBlurPartsSkinned` 0x31E70, vs handle `g_graphicsManager+0x3D4`
  = 0xF) translate the NV2A palette correctly (`c[a0 + 167..]`, SHORT2 bone indices x3 and PBYTE4 weights on
  stream 1, bones 0..7 all referenced), the constants c[164..187] carry the matrices, and vertex data is copied
  per draw (no stale buffer). `B3_POKE32=12000-12051:73A894:3F800000,12000-12051:73A8D4:3F800000` (partResult[4] /
  [5] row 3 y = 1.0 on the player's damage block) bends the car visibly.
- The player's damage block is 0x73A260 (racer 0x73A1D0 + 0x90; its part fx at +0x300 = 0x73A560, partResult
  +0x500, partInput +0x700, pair poses +0x900, partState +0x4B2, level +0x1014). Per-frame watches showed
  `m_17c` (0x73A6DC) 0 at every frame and the hit slots (+0x80) never filled, while the crashed car's contact
  impulse (car 0x667E90 = `*0x73C610`, +0x194) was 100-5000 per contact; the original (xemu, race scrape) has the
  same partResult shape for a light hit, so the light deformation the port did show came from the other entry
  points (0x1243DB landing, PlayEffect).
- The disassembly of the port's `ImpactVehicleDeform` (dumpbin /disasm /range on the exe, address from
  build/port/b3port22.map) showed the `movss xmm1, xmm0`.

Lesson for drafts: never give a local the name of an x86 register (al, cl, dx, si, bp, ...) if inline asm uses it.
Whether VC 7.1's inline assembler read it the same way (the MVP build's copy) was not checked.

Result (Crash mode script, frame 12050): before build/agent_port22/out_crash2/shot_12050.png (car intact), after
build/agent_port22/out_crashfix/shot_12050.png (roof and bonnet crushed, windscreen shattered); traffic cars dent
too (out_crashfix/shot_12200.png vs out_crash2/shot_12100.png); level 2 after the crash; CRASH $ 16,096 -> 23,082
in the same script. Regression: the Single Event race script exits 0, no traps (out_race1).

## Movies (agent 9, 2026-11-24)

**Skipping (2026-11-25):** A, B or Start on any connected pad ends a non-looping movie (the boot logos, the mode
intros a new save plays once): port/platform/xmv.cpp SkipPressed makes GetNextFrame return XMV_ENDOFFILE, as when a
movie runs out or $B3_XMV_FRAMES caps it, so the game's own end-of-movie path runs. The looping front-end background
(flags 2) is never skipped; the buttons must be seen released after the movie opens first. Setting `[input]
skip_movies` in b3port.ini (default on, no menu row: the PC SETTINGS page holds 9 rows), `B3_MOVIESKIP` overrides;
scripted runs keep the old behaviour unless `B3_MOVIESKIP` is set. Checked: englis30 / cri_rw30 / Titles30 skipped
by scripted presses (build/coord/skip1.err.log with B3_XMVLOG=1), the race regression unchanged.

**Codec:** all 109 `.xmv` files are XMV version 4 with **WMV2 video** and no audio tracks (the boot movies'
soundtracks are `ovid\movie.xwb` WMA entries; the game never calls XMVDecoder_EnableAudioStream). Container
layout in xbox-platform.md "XMV movies".

**b3xmv.dll** (tools/portdeps.py `build_xmv()`, called by portbuild before linking, stamp-skipped like b3wma):
FFmpeg 8.1.3's WMV2 decoder (wmv2dec, msmpeg4dec, h263dec, intrax8, mpegvideo, error resilience and their DSPs)
and the libavcodec core it needs (avcodec / decode / options / codec_desc / bsf with the null filter, ...) plus the
libavutil core: ~120 files compiled with VS 2022 x86 cl from the pinned tarball, in parallel, with a hand-written
configuration in `port/audio/ffmpeg/video/` (`config.h` = the shared portable config + the system facilities the
core tests; `config_components.h` = the WMV2 decoder's selection on, hardware / external libraries off; the
generated `codec_list.c` / `bsf_list.c` / `ffversion.h`). No configure, make, NASM or MSYS2; plain C, so it builds
for any little-endian target. 730 KB. The glue `port/audio/ffmpeg/b3xmv.c` reads the XMV container (packets,
the per-packet WMV2 configuration rewritten into WMV2's extradata, frames byte-swapped from little-endian words)
and drives the decoder through the public API (avcodec_send_packet / receive_frame), converting YUV 4:2:0
(BT.601 limited range) to B G R A. API (`b3xmv.h`): `b3xmv_open(path)`, `b3xmv_info`, `b3xmv_decode(x, bgra,
pitch, &time_ms)`, `b3xmv_rewind`, `b3xmv_close`, `b3xmv_version`. Licence: as b3wma.dll (LGPL 2.1+, its own DLL,
delay-loaded; ship the LGPL text and offer the source: the tarball + port/audio/ffmpeg/ + build_xmv()).
Standalone check (build/agent_port9/xmvtest.c): `_FEMain.xmv` 917 frames in 1.17 s (~780 fps), `Titles30.xmv`
1,701 frames in 2.3 s, `TrD_ENG.xmv` 2,781 frames; frames read back as clean pictures (build/agent_port9/xmv/).

**port/platform/xmv.cpp:** XMVDecoder_* on b3xmv. The descriptor gives the file's size and frame rate (from the
first frames' time stamps), GetNextFrame writes the frame into the game's LIN_A8R8G8B8 surface (CXmvMovie's two
frame textures; the texture cache re-uploads changed memory). XDK flags: 1 unsynchronised (every call returns the
next frame), 2 full loop (the next pass starts one frame after the last; the time keeps counting); without flag 1
the movie runs on the game's clock (PortQueryPerformanceCounter, so unpaced virtual-clock runs are deterministic)
from the first call, returning XMV_NOFRAME until a frame is due and dropping late frames. TerminateImmediately
ends a movie at the next call. Fallbacks: no DLL / an unreadable file / `$B3_XMV=0` = the old black placeholder.
**Scripted runs:** the placeholder ended every non-looping movie after 90 calls and existing input scripts are
timed on that; with real movies the boot sequence lasts much longer (Titles30 is 57 s) and the scripts' first
Start skipped a movie instead of the title screen. So `$B3_XMV_FRAMES` (default 90 when `$B3_INPUT` is set, none
otherwise; 0 = whole movies) caps non-looping movies at that many calls. `$B3_XMVLOG=1` traces opens, loops,
frames shown and dropped.

**Verified:** Vulkan run of the Crash repro: englis30 / cri_rw30 (95 frames each, 0 dropped), Titles30, then the
title screen with `_FEMain.xmv` looping behind it (4 loop passes in 11,300 frames): build/port/run/
movie_title_screen.png (the car background under the logo; the placeholder showed black). Not done: the XMV
audio tracks (none exist), XMVDecoder_Play (unused), the 5.1 ADPCM audio sets.

## Workstreams

1. **Build target.** A CMake (or plain script) build of `src/` for Win32 x86 with a modern MSVC/clang-cl, behind
   `B3_PORT`. Every function not yet decompiled is a link error, which gives a live coverage list for the port.
   Xbox-only headers (`xtl.h`, d3d8 Xbox, DirectSound Xbox) come from port shim headers, never from `sdk/`.
2. **Xbox D3D on Vulkan (`port/xd3d/`).** The D3D8-Xbox API surface above, implemented on the backend interface:
   render-state model into cached pipelines, vertex-shader microcode and pixel combiners to HLSL, texture unswizzle
   and format conversion, push-buffer methods the game writes, render targets, tiles, palettes.
3. **RenderWare graphics source.** Decompile the reached graphics core and Xbox driver as plain C (port only),
   starting from the 85 directly called functions; replace the Xbox driver (`driver/xbox/*`) with calls into
   `port/xd3d`.
4. **Audio.** RenderWare Audio decompiled the same way, its DirectSound/XACT layer onto SDL3 audio or a mixer;
   Xbox ADPCM; the DSP effects.
5. **Platform.** XAPI files, threads, timers, save games and soundtracks; XInput/XPP onto SDL3 gamepads; XMV.
6. **Online.** Stub XONLINE/XNET and the EA online SDK (offline only).

## First milestones

1. `tools/portcensus.py` (done) and this plan.
2. The port build target (done 2026-11-23): `tools/portbuild.py` compiles all 523 `src/` TUs for Win32; the link's
   unresolved symbols by owner are the port's progress number.
2b. A linking executable (done 2026-11-23): data definitions filled from the user's XBE, generated traps, the
   first XAPI functions; it runs to `RwEngineInit`.
2c. RenderWare: decompile the engine start-up path (`RwEngineInit` / `Open` / `Start`, the device driver, cameras,
   rasters) into `port/rw/` as plain C, with the Xbox driver's D3D calls going to `port/xd3d`.
3. A window that clears the screen through `port/xd3d` on Vulkan, driven by the real `CGraphicsManager` start-up.
4. The front-end loads `Frontend.txd` and draws the 2D layer.

### Side-by-side survey, port vs original (agent 27, 2026-11-26): no new src/ differences on the reachable screens

Runs: build/agent_port27/run.ps1 (agent 23's runner, `-exe b3port27.exe`, own cache per tag; port runs from
`-hddFrom build/agent_port15/hdd_save1`), outputs out_<tag>/, sheets <tag>_sheet.png (port) and x<tag>_sheet.png
(xemu). xemu: the original (C:/Tools/b3.xiso, read only) on ports 1271-1273 with fresh copies of
hdd_macro_base.qcow2, macros build/agent_port27/*.keys (crash.keys' boot steps 1-7, then timed keys); logs
xemu_<tag>.log. Helpers: sheet.py (contact sheet; crops the xemu window's title bar), xsheet.py (sheet from an
xemurun log), pair.py (port frame | xemu shot at the matching macro time). Every run muted.

Note on the two save states: the port's save has 210 Burnout points and one gold, the xemu base profile 2,155 points,
two takedowns and Downtown unlocked, so numbers, NEW tags and lock icons differ by design; the comparison is of layout,
sizes, colours, layering and text.

| Screen | Port | xemu | Verdict | Sheets |
|---|---|---|---|---|
| Driver Details menu + info panel | yes | yes | same | dd_p1.png |
| Progress: Race / Crash / Total tabs (medal bars on the map) | yes | yes | same | dd_p1-2, xdd2_sheet |
| Progress: STATS list (scroll, arrows) | yes | yes | same | dd3_sheet / xdd3_sheet |
| Rewards menu, Trophies list + 4 tabs | yes | yes (agent 23) | same | dd_p2 |
| Garage, all 7 classes (Compact .. Special, Heavyweights) | yes | Compact (+ the load "noise" frame) | same layout; turntable angle = timing | garage_cmp.png, garage_x.png, dd3_sheet |
| Signature Takedowns, Special Events, Crash Headlines | yes | yes | same | dd_p2-p3 |
| Records: Racing / Crash / Team Crush -> region -> tables | yes | yes | same | dd2_sheet, dd_p3-p4 |
| Profile | yes | yes | same | dd_p4 |
| Settings: Gameplay, Audio, Controllers, EA Trax | yes | yes | same (PC SETTINGS row port-only) | dd_p5-p6, dd2_sheet |
| Training, Extras | yes | yes | same | dd_p6-p7 |
| Main menu, Single Event SELECT MODE, options, car select | yes | yes | same | se0_sheet / xse0_sheet |
| Crash Nav: region globe, location map with event pins, event list, car select | yes | yes | same (pins: save state) | nav_cmp.png, wt1_sheet / xwt_sheet |
| Event intro screens (medal targets: Road Rage, Burning Lap), "HAVE YOU PLAYED / DRIVEN" loading screens | yes | yes (Road Rage) | same | wt1, wt3 / xwt, xwt3 |
| Race HUD (POS, LAP, speed, boost, rival arrows, music banner) | yes | yes | same | hud_cmp1.png |
| Road Rage HUD (TAKEDOWNS, timer, SCORE, stunt pop-ups, Impact Time captions) | yes | yes | same | se2_sheet, wt2 / xse2, xrr, xwt2 |
| Time Attack HUD | yes | not run | port only | se1_sheet |
| Pause menu and its sub-pages | yes | yes | same | se0b_sheet / xse0_sheet |
| Crash: intro, junction, Crashbreaker, score, CRASH RESULTS (+replay), LOADING card, autosave, Crash $ tally, junction selection | yes | yes | same | cr1_sheet, crres_cmp.png, crload_cmp.png / xcr_sheet, xcr2_sheet |
| Road Rage end: OUT OF TIME! medal card, ROAD RAGE RESULTS, autosave, Burnout points, Takedown breakdown, back to Crash Nav | yes (no medal) | yes (silver, "2 new events unlocked") | same layout | medal_cmp.png, wt2_sheet / xwt2_sheet |
| Bronze medal card, "Advanced takedown achieved" | agent 15 (elim1) | - | port only | build/agent_port15/out_elim1 |
| Burning Lap event | yes (poked unlock) | locked on the base profile | port only | wt3_sheet |
| Multiplayer SELECT MODE + options, P1 / P2 car select | yes | SELECT MODE only | same | mp1, mp2 / xmp_sheet |
| Split-screen HUD | agent 24 (mp3440) | not reached (one pad bound in xemurun) | port only | - |
| Grand Prix standings, Face-Off, Eliminator results | agent 15 | not reached | port only | - |

**Result: no src/ fixes from this survey.** Every screen reached in both looked the same once timing was allowed for
(movie backgrounds, the garage turntable's angle, replay camera, AI traffic). The "LOADING" card with the record
panel that the port shows between CRASH RESULTS and the replay is the game's (xemu xcr2_sheet 411/413). The earlier
agents' fixes hold on these screens (title bars, selection bars, Trophies panel, Crash Nav markers).

**Not compared (one side only), for a later pass:** split screen, Grand Prix / Face-Off / Eliminator / Burning Lap
end screens, medal unlock and trophy award screens on the original (needs a progressed xemu HDD: the base profile
has Downtown only; `--poke step8+1.5:0x44D01F/1=0x31` opens the Crash Nav pins but the event list still checks the
profile's levels, so Burning Lap stayed locked), Crash Party, Road Rage 2P.

xemurun notes: a second xemu started 4 s after another on the next port sometimes stalled before the first anchor
(`macro incomplete ... step 1/8`); a retry on a third port worked. The base profile plays the crash-training video
(~128 s) before the first Crash event; key times after SELECT MODE must leave room for it.

### Soak test (agent 29, 2026-11-26): 15 h of game time, no crash / trap / hang; one handle leak fixed, one soft-lock open

Exe: the committed HEAD (7ac0251d) built in the worktree D:\Projects\deburn3-soak; runs, logs and charts in
build/agent_port29/: `soak.ps1` (runner: own HDD / cache / output dir, muted, hard timeout, samples working set,
private bytes, handles, threads, GDI / USER objects every 30 s into out_<tag>/res.csv), `launch.sh` (one segment),
`gen.py` (input plans), `analyze.py` (failures, events, fps per 30k frames, watches, `<tag>_res.png` charts),
`handles.ps1` / `hsnap.ps1` (a process's handles by object type, disk File handles by path), `<tag>_a.png` sheets.

**Self-sustaining event loops in 256 presses.** After the fresh-profile menu path, rt is held for the whole run and
`a` is pressed every 1,500 frames: the results screens, Continue, autosave and the menus' remembered selections lead
back into the same event (Single Event's Region defaults to Random), so one script plays an event every ~30k frames
for 300k frames (`gen.py race|rr|crash|ta|mp`). 2P split screen alternates `a` / `1/a` with both pads holding rt.
`pause`: pause > Restart > YES, later pause > Quit > YES and back in, every 9,000 frames. World Tour needs rt released
now and then (`wt3`: rt, then lt + a stick side) or the car stays pinned against a fence.

| Mode | Game time (Vulkan / headless) | Events | Runs |
|---|---|---|---|
| Single Event race (Random region) | 119 / 84 min | 22 | cal1, s1race, s8race |
| Road Rage | 84 / 84 min | 25 | s9rr, s2rr |
| Crash | 84 / 131 min | 61 | s10crash, s3crash, f1crash (fixed exe) |
| Multiplayer race, 2 pads, split screen | 76 min | 9 | s4mp |
| Time Attack (one continuous session) | 83 min | 3 | s7ta |
| World Tour (fresh profile, poked wins in s5wt*) | 114 min | ~8 | s5wt, s5wt2, s5wt3, r1wt-r3wt |
| Pause > Restart / Quit cycles (10 + 10) | 7 / 31 min | 21 | ptest, s6pause |

~898 min of game time in ~12,400 s of process wall time (up to six runs in parallel; 150-600 fps unpaced).

**Clean:** no TRAP, crash report or B3_HANGDUMP in any run; every run exited 0 or was stopped by me. Private bytes
plateau (Vulkan ~255-292 MB, headless ~30-36 MB) after the first events and stay flat for the remaining hours;
threads 15-23 (Vulkan) / 5-8 (headless), GDI 12, USER 22-23, flat. Texture cache entries (texcache.cpp s_textures,
watched at its map address) cycle 0-300 with the events and never accumulate; contiguous-memory blocks stay at 38
used / 8 free ranges; the one-shot voice pool's free count (0x40E0C8, B3_AUDIOPOOL's CSoundPlayer) returns to
130-140 between events (min 61 in a race). Race-phase fps per event is flat over 9 events (s1race_res.png); no
frame-time creep.

**Fixed (port, main tree port/platform/xapi.cpp): a directory handle leaked per save lookup.** Handles grew ~1 per
event in every mode that autosaves (s3crash 105 -> 125 over 24 crash events, s10crash 460 -> 477; the pause run,
which never autosaves, stayed flat at 103). handles.ps1 showed them as File handles on the save's
`hdd\u\<12 hex>` folder. CSaveDevice::FindSave 0x1B45E0 (src/cg1/fs/savedevice.cpp) calls FindFirstFile on the save
file and closes the result with CloseHandle, as the Xbox allows (its FindClose is NtClose); on Win32 that CloseHandle
fails and the search's directory handle and buffer leak. PortFindFirstFileA now ends the search itself and returns
a plain event handle for the game's CloseHandle (FindNextFile on it is unsupported: no game caller). Verified with
the same change in a scratch worktree (f1crash: 13 crash events with autosaves, handles flat at 111).

**Open: a World Tour soft-lock in the lake on US C3_V1 (repeats every run, not compared with the original).**
With the wt3 unstick presses the car turns round and races the wrong way (road node of g_roadSegs[6] 0x60EA5C
falling 0x3A7 -> 0x318 at 176 mph), leaves the road into the lake, and from then on the event never ends: every
respawn puts it on g_roadSegs[5] (0x60EA54) nodes 0x31E-0x320, it rolls forward 3-4 nodes at 8-38 mph, drops into
the water ("Air bonus", "Cut without wings!") and crashes again; 11+ minutes of game time (r1wt, r3wt; watches
0x73BA94 m_seg / 0x73BA98 m_node / 0x73BA9C progress of racerPool[0]). The placement (ResetCarInAILanes 0x18C940 ->
RepositionCarInLane 0x18E3E0, src/vehicle/vehiclemodel.cpp) was checked against the XBE: same branches, same constants
(0.2 / 0.8 / 0.5 lane, up 1.0), same Lerp operand order. Whether the original also respawns there (segment 5 looks
like a branch whose next nodes run off into the water) needs the same spot in xemu; until then it is not known to
be a port or decomp bug. A human player would not normally get there (wrong-way off-road at speed).

Script notes: B3_POKE 0x73B8A0 held for a whole run (agent 15's win poke) writes racer +0x16D0, the result block's
first short, also during the race; the soft-lock reproduced without it. A WT run with only `a` presses ends pinned
against a fence (1 mph) because rt is never released; the unpaced port is not deterministic between runs (r1wt and
r2wt diverge before frame 14000), so frame-timed repros need a few tries.

### Bloom vs the original (agent 33, 2026-11-26): the half-intensity scene is the game's; no bloom in daylight on the Xbox either

Question (agent 26's finding above): the race's scene target holds the picture at half intensity and RenderBloom's
bright-pass threshold is 0.75, so the bloom stays black in a daytime Silver Lake race. Is the half scale ours (a
mistranslated combiner scale, blend or format) or the original's? **Answer: the original's. The original stores the
scene at half intensity too, its composite doubles it, and its bloom textures are black in the same race. No port
bug, nothing changed in port/ or src/.**

Evidence (everything in build/agent_port33/):
- **The shaders, decoded from the XBE** (psdec.py: D3DPIXELSHADERDEF -> text). CompositeView's pixel shader 0x3E9EA8
  (gm+0x4A4) has one stage, `r0.rgb = (signed t1 * signed c0.a + 1 * signed t0)` with output mapping SHIFTLEFT_1
  (x2), and the final combiner passes r0 through. The game designs the scene for half intensity: stored 0.5 is white,
  and stored 0.5..1 is overbright, which the doubling clips. The bright pass 0x3EA068 (gm+0x498) computes
  `0.5 * max(2(t0 - c), 0) + 0.5 * max(2(t1 - c), 0) + sat(max(t2 - c, 0) + max(t3 - c, 0))` with c = PS constant 1 =
  0.75 (stages 0/1: `t + c * expand(0)` with x2; FC0 = 0x80808080; final D = v1 + r0 with CLAMP_SUM). So bloom picks up
  only stored values above 0.75 = 1.5x display white. shadergen.cpp's mapping of these shaders is correct (output
  mapping `(flags >> 3) & 7`: 2 = x2; input mappings; the final combiner's unsigned inputs).
- **The original's render targets, read from xemu guest memory at CompositeView's entry** (`--arm-after 0x3E520:N
  --break 0x3DA90 --snapshot 0x81B10000:0x12C000:..`; the data addresses come from `--peek` of gm+0x890..0x8DC:
  scene 0x01B10000 640x480 LIN_A8R8G8B8, +0x8A8 0x01AE8000 320x240, +0x8C0 0x01ADC000 / +0x8D8 0x01AD0000 160x120, the
  three bloom targets **LIN_R5G6B5** (format 0x11); bin2png.py converts them). Scene max channel 223 / 255 at race+7 s
  (town: 7 pixels above 0.75) and 158 at race+35 s (forest: none). +0x8C0 and +0x8D8 are **all zero** in both.
  The port's scene target at comparable frames: max 170-207, 0-15 pixels above 0.75; luma means 25-63 vs the original's
  31-45 (c_scene_targets.png). The final pictures agree too: race town frame luma mean 103 (port) vs 101 (xemu), p50
  104 / 107 (c_town.png, c_forest.png).
- **The memory reads are live, checked**: a run with the threshold constant poked to 0.375 (`--poke
  race+1:0x3A55F8=0x3EC00000`; RenderBloom loads 0.75 from .rdata 0x3A55F8) gives +0x8C0 / +0x8D8 full of blurred
  road markings and lights in the same memory (c_bloom_targets.png), and the final picture glows heavily
  (c_final.png, xemu 119.jpg; luma p95 199 -> 254). The unpoked game looks nothing like that.
- **Where the bloom does act** (port, race script frame 15500): the speed-line sparks reach stored 0.75+ (1346 pixels;
  +0x8D8 max 108 / 255, c_bloom_targets.png last panel), i.e. it is a highlight effect for sparks, lights and flares,
  as in the original. Agent 26's Bloom slider therefore acts mostly on those.

Left as is (minor, not visible): the port creates every colour render target as BGRA8 (texcache.cpp
XRenderTargetFor), the original's bloom targets are R5G6B5, so the port keeps bloom residues of 1-2 / 255 that 5/6-bit
targets would drop (rt_021D8000 max 1 at frames 12500 / 14500); the bright pass's `v1 + r0` sum uses the raw signed
registers in shadergen.cpp (unclear on the NV2A; only matters when two taps straddle the threshold). Not checked: a night
or tunnel scene (none on this route), lens flare and light trails in the original.

Found on the way (debug aid, not fixed: device.cpp has another agent's uncommitted edits): `B3_SHOTRT=all` with a
screenshot at frame 6600 of the race script (a menu / load frame) hangs the run (HANG watchdog, reproducible:
out_h6600rt); the same shot without B3_SHOTRT, and B3_SHOTRT=all at race frames 12500-15500, are fine.

Runs: run.ps1 (agent 27's runner, `-exe deburn33.exe`, own HDD / cache per tag); xemu on ports 1291-1293 (race.keys:
agent 27's se0.keys up to the race start, then rt held); xemu logs xemu_r1 / xemu_snap_{a,b,p}.log. Regression: the
race script exits 0 with no traps (out_regress, frame 16000).

### Unseen screens, the lake soft-lock, reachable traps (agent 31, 2026-11-26): XBOX LIVE crashed the port; fixed

Runs in build/agent_port31/: run.ps1 (agent 27's runner, `deburn31.exe`, the port below-normal priority so xemu beside
it keeps its timing), sl.sh (World Tour Silver Lake race, fresh profile), gp.sh / ch.py (World Tour progression chain:
`a` every 700 frames, rt on the race clock, B3_POKE laps = 1 and place = 1 held), sheet.py / xsheet.py; xemu keys
xl.keys (XBOX LIVE), xsl.keys (NEW PROFILE without save -> World Tour -> Silver Lake race), xpc.keys (Party Crash),
logs xemu_*.log, memwatch logs build/memwatch/*_p1311 / _p1312. Analysis scripts: traps.py (trap table x src/
references -> traps.tsv), findref.py (XBE instructions using an absolute address), mapsym.py (exe+offsets to map
names).

**Fixed (port): main menu > XBOX LIVE aborted the port** (`TRAP: _TagFieldSetString`, out_xl1). The original with no
network (xemu, xxl_sheet.png): the TV-standard notice, then SELECT GAMERTAG with only CREATE NEW ACCOUNT, its
"Continuing to the Xbox Dashboard ..." prompt, NO / Back return to the main menu. The path: COnlineScreen3ABE34::Slot0
0xB31D0 -> CB3OnlineSignInPage::UpdateSessionStart 0xB44D0 -> CNetSession::Func_FC5D0 0xFC5D0 returns true also when the link FAILED (offline.cpp's
XlUser stubs), so CLobbyClient::Func_1B9480 0x1B9480 opens the lobby (tagged start-up record, LobbyApiCreate, handlers,
five lists, tracker) and Func_B3340 lists the users, as on the console. port/online/offline.cpp now has the EA lobby
library offline (44 functions, each with its `// PORT 0x..` address): TagFieldSet{String,Number,Flags,Hex} (real
`TAG=value ` records), LobbyGetMachineId, LobbyApi{Create,SetHandler,Update,Send,GetInfo,Remove,CancelId,Destroy,
Logout,DestroySession}, LobbyList*, LobbyTracker*, LobbySession*, LobbyPollOp, LobbyFree4B0, LobbyRequestGetId, NetTime,
SessionHelper_210CC0, XOnlineFn_31AAD1, XNetGetTitleXnAddr (XNET_GET_XNADDR_NONE), XNetUnregisterKey: a lobby that
never connects (handles are zeroed blocks: callers read list counts at +0x14). Now the port shows the same screens
(xl2_sheet.png, xl3_sheet.png); YES at the dashboard prompt calls XLaunchNewImage, which exits the port (xsave.cpp; not run). Traps 180 -> 136.

**Traps left (136), by what reaches them** (traps.tsv; none from offline play):

| Group | n | Reached from | Offline? |
|---|---|---|---|
| EA buddy API (Buddy*) | 49 | CBuddyClient (cg1/online_007/008), online screens, CB3OnlineStage::Start 0x1A930, the friends widget CB3BuddyDisplayComponent, Func_86E70 (presence toggle) | no: the client exists only after a sign-in (BuddyApiCreate is itself a trap; never hit) |
| RankQuery* (leaderboards) 11, ProtoHttp* (news) 6, LobbyApiSetPlayInfo, TagFieldGetDate, SocketInTextGetAddr, CBuddyClient::GetMessageA | 21 | signed-in online screens | no |
| Voip* | 8 | CNetComms with m_voip != 0 (0x104770, 0x67B40, 0x863F0) | no: m_voip is set by VoipStartup (a trap, never hit) |
| net session: Crt_2147A0/214820/214840/214910/2425D0/NullSub20CD0, KeWaitForSingleObject, HandleFD7D0/FE100 | 9 | session set-up 0xFD490/0xFD830, tear-down 0xFC9F0, network message handlers | no: online / system-link sessions only (backing out of XBOX LIVE does not reach 0xFC9F0) |
| callbacks handed to the (stubbed) lobby: NetSessionLobbyCallbackA/B, LobbyAddDone, LobbyStateCallback, LobbyEventTrace; XlUserDefaultConfig (passed as a value) | 6 | never called | no |
| GetOnlineMemHooks (= RW's memory-function table getter 0x1E0E00) | 1 | CFeStreamBuffer::Release when `this == g_memHookOwner` | dead: 0x4A1ED8 is only read or cleared in the XBE |
| screen members by their C++ names: Slot0/1/2/3 of 0x3ABDEC..0x3AC0F0, CB3ChatDisplayComponent::Slot0, C_vt_003ABFA4::Activate, COnlineScreen3ABF84::ApplyIncrease | 42 | the port's own compiled vtables (and two online-only flows: state CB3OnlineNewsState = online news, ApplyIncrease from an online Slot3) | no: the live screen objects carry the XBE vtables (watched: g_screenMgr+0x3174 = 0x3ABE4C, the main menu 0x3ABFEC, the results screen 0x3AC0A4), whose slots the code table binds by address |

(on1, 2026-11-29: the port now builds src/eaonline/; the net-session row's 9 traps, 5 of the 6 lobby callbacks
(LobbyAddDone left) and XlUserDefaultConfig have bodies, aliases or their Xbox address, the EA SDK's own gaps are in port/online/eagaps.cpp; 57 traps are left,
none of them on the path to the lobby: pc-port-online.md "Client side (on1)".)

Multiplayer offers no System Link with one pad (only PARTY CRASH is enabled, as in the original); System Link was not
reachable on either side.

**Screens, port vs original** (sheets in build/agent_port31/):

| Screen | Port | xemu | Verdict | Sheets |
|---|---|---|---|---|
| XBOX LIVE: TV notice, SELECT GAMERTAG, dashboard prompt, back | yes (after the fix) | yes | same | xl2/xl3 vs xxl |
| Party Crash, one pad: set-up page, car select, Trailer Trash junction, players 1 / 2, ROUND RESULTS, FINAL STANDINGS | yes | yes (to round results) | same | pc1_sheet / xpc_sheet |
| World Tour first race won: CONGRATULATIONS gold card, RACE RESULTS "3 NEW EVENTS UNLOCKED", Burnout points, Takedown breakdown | yes | yes | same; unlock counters watched in both (0x44D15C events 1 -> 4, 0x44D160 vehicles 1) | r1_sheet, res_cmp.png / xch1_a |
| EASY / ADVANCED TAKEDOWN ACHIEVED trophy screens | agent 15 (before the DrawListConnectorLines fix 33141712; it drew the blue box there too) | yes | layout same; no current port shot (the scripted port car scored no takedowns) | trophy_cmp.png |
| Road Rage end: no medal (Continue / Retry -> same event again), bronze "TOTALED! Nice work!" | yes (bronze) | yes (both) | same layout | ch1_0 / xch1_d, xch1_e |
| SAVE PROFILE prompt after events (profile with autosave off) | - | yes | original behaviour for that profile setting | xch1_a |
| Face-Off: race, FACE-OFF RESULTS won, "YOU GOT GOLD! a new car has been delivered", Burnout points | yes | lost (Continue / Retry) | car-unlock card port only | ch1_a / xch1_e |
| Compact Grand Prix: intro, stage 1 won, "RACE 1 OF 3: NEXT RACE / RETRY RACE / RESTART GP / QUIT" | yes | not reached | port only; stage 2 stuck at the road-works barrier (as agent 15) | ch1_a |
| Signature Takedowns award (PILLAR DRILLER), "2 NEW AWARDS UNLOCKED" | yes | - | port only | ch1_0 |
| Complete GP standings / final, Burning Lap result, Eliminator end | no | no | not reached (the scripted car sticks or goes off the road; see below) | - |

**No src/ fixes**: every screen seen on both sides matched once state differences were allowed for. An xemu chain run
first showed "2 new events / 1 new award" after the first race where the port shows "3 new events"; the count is
c[0xDE] = (events + vehicles unlocked) after ApplyProfile minus before (raceresults.cpp 0x62327..0x62345, the same as
the XBE), and a second xemu run watching 0x44D15C / 0x44D160 / 0x44CB60 gave events 1 -> 4 like the port (xemu_ul.log).

**Not done:** a saved, progressed xemu HDD (xsl.keys makes a profile without autosave, so nothing is written; a
--keep-hdd from a stalled run was deleted), split screen in xemu (one pad), a complete GP / Burning Lap / Eliminator
end. The progression chain in xemu retries an event until it earns a medal (the place poke every second does not
always land between CRacer::Retire and the results layout; Road Rage and Face-Off are not decided by the place).

**The Silver Lake soft-lock (agent 29): reproduced in the port, not in the original; no evidence of a port or decomp
fault.** The port reproduces it from a fresh profile with deterministic aids (sl7 / sl9: B3_DVDSYNC, B3_AUDIO_NULLSYNC,
B3_FIXEDTIME, agent 29's wt3 inputs; also ch3 with a 90-step reverse): an unstick press turns the car round at node
~0x3A7-0x3BE, it drives the wrong way along g_roadSegs[7] (0x60EA64) to node 0x317, leaves the road into the lake, and
from then on each respawn puts it over the water (HUD "Fly boy bonus", Air timer, the tracker on seg 5 nodes 0x317-0x322,
8-43 mph), or it lies in the water at 0 mph (ch3). Checked:
- The respawn chain is the original's: ResetCarInAILanes 0x18C940 (MATCH) and FindFreeRoadNode 0x18E2F0 compared with the
  XBE instruction by instruction (walk on m_seg[pointToPoint], search on m_seg[!pointToPoint], node kinds 5 / 7
  skipped, flags & 0xC0, IsRoadPlaceFree 0x18E2A0 the same); both tail arms call 0x18E3E0 in the XBE too.
- Teleport test, same in both (`B3_POKE32` / `--poke race+32`): racer 0's position (racerPool[0] + 0x40 =
  0x73A210, matrix rows from +0x10) set to the loop's respawn point (4693.56, 141.76, 1460.56) while driving forward:
  the car falls (y -315 / -470) and the respawn puts it back on the road ahead (port node 0x370, xemu ~0x35D;
  tp1.txt, xemu_tp1.log): same behaviour.
- Getting the original into the wrong-way lake run failed in three xemu runs (xemu_sl1-3: the same course and node
  numbers as the port, but the traffic and the turn-round differ: the car stuck at node 0x387 / 0x3A6 or turned back).
So whether the console also loops after a wrong-way lake entry is still open; nothing found points at the port.
(Settled by agent 44 below: the original loops too.)
A human steers out of the wrong way long before.

**Debug aids added:** port `B3_SHOTEVERY=<n>[:<from>]` (device.cpp: a shot every n frames, beside B3_SCREENSHOT's 32;
does not end the run: use B3_FRAMES); tools/xemurun.py `--poke-repeat [race+|stepN+]T0-T1/PERIOD:MEM=VALUE` (a --poke
every PERIOD s, e.g. `race+1-2600/1:0x73B8A0/2=1` = the port's held place poke). Note: `r<step>:` presses repeat in
every race (the race clock restarts), so one plan drives a whole World Tour chain.

### XBE leaves in C (agent 39, 2026-11-26): no x86 code from the XBE runs in the port

Until now start-up copied 139 small leaf functions (3,728 bytes) out of default.xbe and pointed the data slots at the
copies (kind 6, agent 6's "ICF-folded leaves"). Now every one has a C version and start-up copies nothing
(pc-port-gaps.md items 2 and 3).

**What the 139 were** (build/agent_port39/leafdis.txt: each body with its slots; leafdis.py):
- **RenderWare Audio property accessors** (99, RW 0x1F7290..0x20E9B0): RenderWare Audio keeps a GUID-keyed property
  table per class in .data (rows `{GUID *, 0, 0, type GUID *, 1, accessor}`: the listener 0x3C1150.., the listener
  object 0x3C127C.., the stream 0x3C14BC.., the sound 0x3C1764.., the device's I3DL2 listener 0x3C36DC.., the 3D voice
  0x3C38A4..0x3C3D84, graph nodes 0x3C302C.. / 0x3C3204.. / 0x3C3F14..). All cdecl `void *f(object, int, value)`
  returning the object: a setter copies 1, 3 or 12 words in and ORs the field's dirty bit (+0x6C listener, +0x70
  listener object, +0x28 voice, +0x68 device), a getter copies out. Variants: a direction stored with x negated
  (x87 `fchs`; the voice's +0xC4 / +0xD0 / +0xE4), a byte as a 0..1 float (`fild; fmul 1/255`, sound +0x84..+0x87;
  signed +0x8B / 127), flag bits as bools, the front / top setters that recompute right = front x top with x87
  products (listener 0x1F73C0 / 0x1F7440, listener object 0x1F80B0 / 0x1F8130), an indexed read (0x1F9820), an owner's
  entry lookup (0x208280: 0x218-byte records). The linker folded identical bodies across classes (0x1FB290 `get the
  3 words at +0x30` serves the listener and the sound), so names say what the body does (RwaGetVec30).
- **ICF-folded constant returns** (7): 0x1E8760 `mov eax,1; ret` (RenderWare's p2 attach hook, game mode vtables
  0x3A92AC.., race mode slot 10 HudLayout), 0x1F30D0 `mov eax,4; ret` (game mode vtables 0x3A90D8.., CXNetLink::GetType
  0x3AC7F0), XHV's 0 / 1 / 1 / 2 and an empty `ret` (also two CRT .data hooks 0x3C611C / 0x3C6120).
- **RenderWare** (3): 0x1EBE60 (a registry callback storing `*arg2` into 0x41B210, returns 1) and the Xbox OS timer
  hooks 0x1FC960 (`rdtsc` into 0x41B960, returns 1) / 0x1FC980 (returns `rdtsc` in EDX:EAX), table 0x3C10F0.
- **XVOICE codec** (2): 0x22DB88 / 0x22FBB8, SSE sum / difference of float pairs in an aligned (`and esp,-16`) frame.
- **XDK** (23): XOnline 0x241FE0 (a 3-argument stdcall notification sink) and three E_NOTIMPL stubs (`ret 0x10 /
  0x14 / 8`); XHV CBaseMode / CVoiceChatMode members: E_FAIL with 1..5 stack arguments, `ret 4`, S_OK `ret 0xC`,
  CVoiceChatMode::GetRemoteTalkers 0x24E61D and SetMaxPlaybackStreamsCount 0x24E716 (thiscall: read ECX), a member
  returning the XHV engine's +0x24 (0x24FB2D).
- **Not code pointers at all** (5): 0x200010, 0x21B100, 0x290040, 0x2A002A and 0x2C8000 only looked like targets:
  their slots are numbers that equal a function address. 0x00200020 / 0x00200010 / 0x00200000 are CRT ctype word
  pairs (0x374360..), 0x002A002A / 0x00290040 halfword ramp tables (0x3753A0.., 0x3C20F0.., 0x37E410..), 0x0021B100
  and 0x00200000 parts of 16-byte numeric records ({0xFFFF0000, 0x55555555, lo, hi} at 0x3CCA80.., 0x3D3300..),
  0x002C8000 vertex microcode (agent 34's water bug), 0x00219A00 / 0x00200010 DOLBY DSP words, and 0x00040310 an
  NV2A push-buffer method word in g_pushWords3A8280 that start-up had been overwriting with BuildTexProjMatrix's port
  address. Start-up rewrote all of them with code addresses (the ctype tables got trap-thunk addresses).
  **config/portcode_notptr.csv** lists them (site, or `*` for every site of a value; 67 sites) and start-up leaves
  them as they are (`g_portCodeNotPtr`; start-up line "67 listed as not pointers"). Found with
  build/agent_port39/fakescan*.py: the neighbours of every redirected slot (a pointer table's neighbours are relocated
  pointers or small integers; a number table's neighbours look like code addresses nobody relocated).

**The C versions** (port/xbeleaves: xbeleaves.h helpers, misc.cpp; config/symbols.csv names them,
source port39; RenderWare's, once rwaprops.cpp and part of misc.cpp, come from src/renderware/ since rwp3). Each `// PORT 0x<va> Name` line binds the function after it (tools/portcode.py kind 2; two
addresses may name one function: XhvReturn1 = 0x24D545 and 0x24EC61). Rules, so a caller cannot tell the
difference:
- *Convention per body, not per slot:* an ICF body serves cdecl, thiscall and fastcall slots alike, so the body's own
  register and stack use decides. `ret` with no ECX read = cdecl (ECX / EDX are scratch in every convention);
  `ret N` without ECX = `__stdcall` with N/4 arguments; a body that reads ECX = `__fastcall` with an unused EDX (the
  same stack clean-up as thiscall).
- *EAX as the original leaves it:* the property accessors return the object, the XHV stubs their HRESULTs, the codec
  helpers their first argument; bodies that never write EAX are void.
- *Memory in the original's order:* words are copied with integer moves one at a time in ascending order (overlapping
  arguments behave the same), fields re-read where the original re-reads them (GetRemoteTalkers' count and list).
- *x87 arithmetic in double:* `fld a; fmul b; fld c; fmul d; fsubp` = `(float)((double)a*b - (double)c*d)` (the float
  products are exact in double, so one rounding to double and one to float match the x87 at its default 53-bit
  precision); `fild byte; fmul k` = `(float)((double)b * k)`; `fchs` = unary minus. Constants are literals with the
  .rdata values (1/255 = 0x3B808081 at 0x3B16AC, 1/127 = 0x3C010204 at 0x3B1700).
- *Data globals* through `XbeGlobal<T>(va)` (the identity image): 0x41B210, 0x41B960, 0x420674.
- The timer hooks use `__rdtsc()` (x86; another CPU needs its own cycle counter).

**tools/portcode.py:** `leaf_info` adds per leaf the flags (LEAF_EAX writes EAX, LEAF_TSC, LEAF_ECX, LEAF_X87) and the
absolute data addresses it touches; `g_portCodeLeaves` (portcode_alt.cpp) lists every copyable leaf bound to a
port/xbeleaves function or to none (kind 6); `g_portCodeNotPtr` the not-pointer sites. The summary line reads
`leaf-without-C 0 (0 slots); XBE leaves with a C version 134; not pointers 67 sites` and warns if a leaf has none.
tools/portgaps.py section 3 reads `g_portCodeLeaves`.

**port/platform/xbedata.cpp:** no copies by default; a kind-6 slot makes start-up print `N XBE leaf function(s) the
data points at have no C version` with the addresses and exit 1. Diagnostics: `B3_LEAFCOPY=1` gives every leaf slot
its XBE copy instead of the C (an A/B run of the old behaviour; `B3_LEAFCOPY=0x1E8760,0x1F30D0` only those, for
bisecting), `B3_LEAFCHECK=1` the differential check, then exit.

**The differential check** (port/xbeleaves/leafcheck.cpp, `B3_LEAFCHECK=1`, optional `B3_LEAFCHECK_RUNS` (2000),
`B3_LEAFCHECK_SEED`, `B3_LEAFCHECK_SHIFT=1`): per leaf, until 2000 runs pass (at most 80,000 attempts): a 64 KB arena of
four 16 KB buffers between inaccessible pages is filled with generated words (30 % pointers into the arena, a quarter
of them next to an earlier pointer so arguments overlap; 0, 1, small integers, plain floats, random words without
NaN / infinity patterns and never an address of committed memory outside the arena); EAX..EDI, eight stack arguments
and the leaf's data globals (except .rdata constants) get such words; the XBE copy runs, then the C version from the
same state, both through one inline-asm trampoline. Compared: EAX (if the leaf writes it), the bytes the callee pops,
EBX / ESI / EDI / EBP kept, the x87 stack depth, the whole arena and the globals. An input that makes the XBE copy
fault (not a valid object) is skipped and counted; the C version faulting where the copy did not is a failure.
Not compared: ECX / EDX, flags, and the caller's argument slots (0x1FB1F0's family uses its first argument slot as
scratch). Time-stamp results must be equal or later (< 2^40 cycles). Result (build/agent_port39/out_leafcheck2):
**134 leaves (3,606 bytes of XBE code), 134 passed, 0 failed**, ~2.2 min (all 2000 runs except GetRemoteTalkers,
924: its count field must be small and its talker list valid). Negative control `B3_LEAFCHECK_SHIFT=1` (each copy
against the next leaf's C version, out_leafshift): 133 of 134 fail; the one pass is the empty `ret` 0x24FC8C against
XbeReturn1, which behaves alike as far as a void caller can see. Two harness bugs on the way: callee-saved
registers are compared against the call's own inputs (the trampoline's frame EBP differs between call sites), and a
copy loop must not be turned into memcpy (CopyWords is a plain loop; /O1 does not vectorise).

**Proof nothing is copied:** the start-up line now reads `code pointers 18954: 1869 to src functions, 184 to port
functions, 0 to leaves copied from the XBE, traps 12 game / 200 RenderWare / 82 other, ..., 67 listed as not
pointers` (before: 1870 / 0 / 191 / 12 / 258 / 83); `g_portCodeTable` has no kind-6 row, and CopyLeaves runs only
under B3_LEAFCHECK / B3_LEAFCOPY.

**Regression** (headless, B3_DVDSYNC=1 B3_AUDIO_NULLSYNC=1 B3_FIXEDTIME=1 B3_STATELOG=60, build/agent_port39/run.ps1
+ stcmp.py, which compares state samples keyed by step):
- Single Event race script (16200 frames): C (race_new) vs the same exe with B3_LEAFCOPY=1 (race_copy) vs the exe
  before this work (race_base, deburn39_base.exe): exit 0, no TRAP; copy = base in all 271 samples; C vs copy: all
  163 front-end samples and 103 of 108 race samples identical, car positions identical throughout. The 5 that differ
  are the camera hash in the race's first 4 s (time 0..4), and they differ just as much between two runs of the same
  mode (race_copy vs race_copy2; race_new vs race_new2): a pre-existing run-to-run variation of the race-start
  camera, not the leaves: race_tsc (copies for the two timer hooks only, the other 132 leaves in C) and race_game
  (copies for the two game-vtable constant returns only) match race_copy in every sample, while race_copy2 (all
  copies) does not. The final exe (out_final_race) behaves the same.
- Crash mode script (8200:down x3 before 8400:a; one car): C vs copy, 274 of 274 samples identical, exit 0, no TRAP.
- Menu navigation script (9000 frames, four screens): C vs copy, 150 of 150 front-end samples identical.

### No-asm build (agent 40, 2026-11-26): the port without inline assembly

```sh
python tools/portbuild.py --jobs 10 --data                 # the default build first (it generates build/port/data)
python tools/portbuild.py --jobs 10 --noasm --link         # -> build/port/deburn3_noasm.exe (or $B3_PORT_EXE)
python tools/portnoasm.py --check                          # 0 live asm lines after the transform (exit 1 otherwise)
python tools/portnoasm.py --pp | --clang arm|arm64|wasm32  # completeness proofs (below)
python tools/portnoasm.py --diff 2000000 [--game-fpenv]    # asm vs C, bit for bit, per helper
```

**Mechanism.** src/ and include/ keep their asm. `--noasm` (or `B3_PORT_NOASM=1`) is a second configuration of
tools/portbuild.py, additive to the default one: tools/portnoasm.py's `noasm_text` transforms every src/ and include/
file it compiles, in copies under build/port/ (headers in `build/port/xinc_noasm/`, put before include/ on the include
path; TUs in `build/port/xsrc_noasm/`, objects in `build/port/obj_noasm/`, reports `portbuild_noasm*.tsv`). The link
reuses the default build's generated `build/port/data` (data definitions, code-pointer table, traps: the asm sites
change no symbol) and compiles those sources and port/ again (port/ includes the game headers). Two mechanical rules:
1. `#if defined(_M_IX86)` -> `#if 0` and `#if !defined(_M_IX86)` -> `#if 1`. The matching project already wrote a C
   `#else` body for almost every asm site (72 guards in 31 files; only these two guard forms occur, --scan checks).
   So nothing about the x86 build is special: on a non-x86 compiler `_M_IX86` is undefined and the same bodies apply.
2. `SUBST`: exact text -> replacement, per file (a block that no longer occurs is an error; line numbers are kept).
   Used for the one unguarded site and for `#else` bodies that were not exactly the asm's result (below).

**Every asm site and its replacement** (152 live `__asm` lines in 32 files; portgaps' 195 / 48 also counts comments):
- *Shared helpers (8 headers).* core/maths.h: Min / Max / Clamp (MMX pcmpgtd select), Abs, AbsInt, Sin, Cos, Tan,
  ATan2 (x87), MinF / MaxF / ClampF / Sqrt (SSE through memory), Floor (fist / fisub); core/vec4.h: operator-, Lerp,
  LerpCall; core/matrix.h: operator*, operator*=, TransformPoint, TransformPointsInline, TransformDirection;
  core/conv.h: CONV_STACK_THIS / CONV_STACK_ASM / CONV_EXPOSE / CONV_EXPOSE_BYTE (dead `if (0) { __asm .. }` that
  only shapes LTCG conventions; empty); core/ftoi.h FloatToInt and audio/dspfilter.h TruncSS (`cvttss2si eax` ->
  `(int)`), dspfilter MinSS, render/carmeshdraw.h CosF, vehicle/collisionhull.h Vec4Min / Vec4Max. Replacement: the
  `#else` bodies (SSE intrinsics / plain C), with the SUBSTs below.
- *TU-local copies of those helpers* (forceinline twins kept for matching): LerpDirect (math/intersection, hud/stylisedtext2d,
  render/hudboostbar, sparks), LerpSpillA (hud/stylisedtext2d, widgets/postevent), LerpAB (hud/stylisedtext2d), LerpVecAsm (trafficmodels);
  AbsVec (net/networkplayer), AbsVec4 (math/intersection), AbsOf (vehicle/rigidbody), AbsOfQ (playercarrumble), AbsOfV (vehicle/hullcollision);
  MaxZeroVec4 / MaxF3 (math/intersection), FxMaxF3 (corona), StreakMin3 (render/streaks), MinForced / MaxForced (trafficmodels),
  MinU (render2d/batch2d, `cmova`), FeVec4Min (frontend/render/textsprites), FeVec4Equal (widgets/onscreenkeyboard, `cmovne`),
  ClampVec (net/networkplayer), ClampToBounds (physics/partdamage), ClampInto (race/crashcamera), Dot4 (race/blendcamera), AbsIntCopy
  (worldstream). Replacement: their `#else` bodies.
- *Transforms and whole functions:* FxTransformPointExpand / FxTransformDirectionExpand (corona),
  TransformDirectionsInline and the TRANSFORM_POINTS_ASM macro (vehicle/hullcollision: CollideHulls' inline copy ->
  TransformPointsSSE), TransformPointsSSE (render/trailend), TransformVec3Array (render/lensflare), TagTransformPoint
  (vehicle/cartags), NormaliseLook (water), CBoxCorners::Build and FrustumTest (math/intersection; naked asm, scalar C `#else`).
- *Statements inside long functions:* physics/partdamage (GetBoxFrom's corner min / max blocks, DeformRoof's two ClampF
  expansions, the Vec4Min / Vec4Max and MaxF expansions after it, two ClampF expansions in the pose code, the
  damage clamp of `fx->m_17c` where the `cl` bug was) and traffic/trafficwreck's written-out Abs (the only unguarded block).

**SUBST list (where the `#else` was not exact):**
- maths.h Sin / Cos / Tan / ATan2: `(float)sin((double)x)` etc. instead of `sinf` (x87 computes in extended
  precision and rounds once at the fstp); fsin / fcos leave |x| >= 2^63 unchanged (PortX87Range). The game runs with
  SSE **DAZ + FTZ** (main.cpp `_controlfp(_DN_FLUSH)`, xbdevice.cpp `_mm_setcsr(| 0x8000)`) and the x87 ignores
  both, so the C forms widen / narrow with PortF2D / PortD2F (denormals built and rounded in integer / double
  arithmetic the SSE unit never sees as denormals). Abs: bit and (fabsf flushed a denormal under DAZ).
- maths.h Floor: exact fist semantics: (float)(int)floorf(x); -0.0 -> +0.0; NaN / |x| >= 2^31 -> -2^31, or 2^31 - 1
  for negative x and negative NaNs (the remainder's borrow); negative denormal -> -1 (fist 0, remainder < 0).
- **__forceinline on every float-returning helper** (maths.h, MinSS, CosF, Dot4). Found by the whole-game test: an
  out-of-line float function returns in ST0, and MSVC then does x87 arithmetic on it (`fmul [k]`), which ignores DAZ /
  FTZ; values near the denormal range came out unflushed and physics/partdamage's part physics (the detached parts in the
  state log's `extra` hash, race t = 15-16 s, every Crash attempt from the impact on) diverged. The asm forms leave
  their result in memory for SSE code. Bisection: mixed links of default / no-asm objects -> partdamage.obj alone;
  -> its headers, not its own asm statements; each helper alone matched, the set did not, and the no-asm object at
  /O2 gave a third result: inlining-dependent, the ST0 signature. With __forceinline the object matches at /O1 and /O2.
- physics/partdamage: `c = c2 = t < 0 ? 0 : (t > 1 ? 1 : t)`, `m = a; if (m < b) m = b` and the m_17c clamp -> ClampF /
  MaxF (maxss / minss keep the second operand for NaN and equal zeros: -0.0 -> +0.0, NaN -> 0).
- net/networkplayer ClampVec: `_mm_min_ps(max, hi)` operand order (minps t, [hi]).
- math/intersection FrustumTest: the `< 0.0f` plane test -> the sign bit (movmskps counts -0.0 and negative NaNs).
- vehicle/hullcollision: the C TRANSFORM_POINTS_ASM needs a `;` (the asm macro was a statement).
- traffic/trafficwreck: the unguarded `fld / fabs / fstp ad` -> a bit and.

**Completeness proofs** (build/reports/portnoasm_*.tsv):
- x86, the configuration itself: every src/ TU and port/ source preprocessed with MSVC `/E` in the no-asm
  configuration: **0 `__asm` tokens from project files in 523 src/ TUs** and the port/ sources (the default
  configuration: 17,597 in 453 of 605 files). Not counted: winnt.h's x86 inline functions (MemoryBarrier & co., a Windows SDK
  header on x86 only). One port file has asm: agent 39's port/xbeleaves/leafcheck.cpp (the B3_LEAFCHECK trampoline
  that calls XBE x86 copies, x86-only test code by nature).
- Non-x86: clang-cl 19 `--target=thumbv7-pc-windows-msvc` (32-bit ARM: 32-bit pointers like the port, Windows
  headers work) syntax-checks every src/ TU: **0 "MS-style inline assembly" errors** in the no-asm configuration;
  the default configuration has 1 (traffic/trafficwreck's unguarded block: the detection works, and the rest of the tree
  was already asm-free off x86 thanks to the guards). Same on aarch64 and wasm32 (0).
- The differential test (`--diff`, tools/portnoasm_diff/): kernels.inc takes each helper / region from the real
  src/ and include/ text (`@FUNC`, `@GUARD`, `@BLOCK` directives), builds it twice (asm and no-asm transform, same
  compiler and flags as the port) and compares 69 kernels over 2M (scalar) / 500k (vector) inputs, with specials (±0,
  denormals, ±inf, NaNs, 2^31, 2^63, FLT_MAX, equal operands). **Result: bit-identical everywhere**, default and game
  FP environment, except (a) Tan for |x| >= 2^63 (fptan leaves the stack in an undefined state; no game angle) and
  (b) NaN payload / sign when both sides are NaN: vector adds with two NaN operands pick either (MatMul, transforms,
  BoxCornersBuild) and fld quiets a signalling NaN in Abs. The CRT's sin / cos / tan / atan2 rounded to float equal
  the x87 in every sample (|x| up to 1e18 tested; the x87's own pi reduction does not show at float precision).

**Whole game** (worktree D:\Projects\deburn40-wt at 8815298a + this change, so the other agents' work in progress did
not enter; build/agent_port40/run.ps1 / cmp.ps1 / cmpstate40.py, headless, B3_DVDSYNC B3_AUDIO_NULLSYNC
B3_FIXEDTIME B3_STATELOG=60 V; cmpstate40.py also compares festate lines and every car's position):
- Single Event race (accelerator held from race step 120, 17000 frames): front end 163 / 163 samples identical;
  race 114 of 119 identical, every car position identical; the 5 that differ are the race start's camera hash
  (t 0-4 s), which differs between two runs of one exe too (agent 39's note).
- Crash mode (8 attempts, 20000 frames): all 194 race samples identical. The junction-selection menu's `ui` hash
  (steps 8460-9000) differs; it differs the same way for the *default* objects linked in another order
  (mixlink ROTATE): the ui hash includes node addresses, and ~40-80 glyph-edge pixels of that menu's list text
  move with the code layout (Vulkan shots: default vs rotated default 80 pixels, default vs no-asm 44). In Crash
  frames 12100 / 12300 2-7 pixels differ by 1-4 levels, likewise in both comparisons. Nothing visible otherwise.
- The given race script (11400:rt:4600, 16500 frames): exit 0, no TRAP, 108 of 113 race samples (the same t 0-4
  camera noise) and every front-end sample identical.
- Data dumps (B3_STATEDUMP, dumpcmp40.py: exe pointers mapped through each exe's .map, heap offsets, run-to-run noise
  removed) show the other differences between any two builds: NaN signs in w lanes (both NaN), and stack garbage in
  CB3EffectsManager's skid / scrape records (stack addresses, return addresses into SpawnDamageSteam) and showroom /
  AI-slot scratch: fields read uninitialised, which take whatever the build's stack held. Leads, not no-asm issues.

**Recommendation:** keep the asm in the default x86 build (bit-identical to before: deburn40.exe vs one linked by the
unchanged tool, `.text` / `.data` byte-identical, `.rdata` differs only in the export / import directories that hold
the exe's name), and use the no-asm configuration as the portable baseline for the ARM / wasm32 work. The C forms are
now proven identical, so switching the default over would be safe too; it gains nothing on x86 and moves the
inlining (code layout) the layout-dependent effects above follow.

**Non-x86 inventory** (from the clang runs; what a non-x86 build needs next, besides the asm):
- SSE intrinsics: 434 of 523 TUs include xmmintrin.h (through core/vec4.h / maths.h); clang's x86 headers refuse
  other targets. A port header (SIMDe, sse2neon or a small set of `_mm_*` in C / wasm SIMD) is the next step.
- Windows headers: 369 TUs reach windows.h through port/include's xtl.h shim; fine on Windows ARM, missing on wasm32
  (`No Target Architecture`): the shim needs a non-Windows path.
- 64-bit pointers (aarch64): 401 TUs fail the static size checks (array of negative size) and 52 more have arrays
  sized from pointer arithmetic: the 32-bit layout is load-bearing (pc-port-future.md "The constraint").
- The SSE DAZ / FTZ mode the game sets (x86 MXCSR) has no wasm equivalent (wasm floats keep denormals): results at
  the denormal boundary would differ from the PC build; ARM has FZ but no separate DAZ.
- Smaller: `cannot use 'throw' with exceptions disabled` (5 TUs, MSVC headers), a few overload / lvalue errors
  (discerror.cpp, savedevice.cpp, screens/stats.cpp, playerstats.cpp) that MSVC's /permissive accepts.
- 89 TUs are already clean on 32-bit ARM, 46 on wasm32.

### Stutter between menus and 3D scenes (agent 42, 2026-11-26): shader compiles and driver pipeline compiles

The user saw a "big stutter between menus and 3D scenes" in other agents' test windows, which each run with a fresh,
empty `B3_CACHE`. Measured cause: **first-use compiles on the render thread**. Every new HLSL shader ran a
`dxc.exe` process (~27 ms each, the wait polled in 10 ms steps), and every new pipeline state cost the AMD driver
~14-16 ms. The car select screen (the first 3D car) needs ~24 shaders and ~35 pipelines in its first frames, the race
start ~19 and ~27, the first crash ~2 and ~11. Not the cause, measured: texture uploads and hashing (texcache hashes
each used texture once per frame, ~0.9 ms a frame in total, steady), render-target creation, the game's own loading
(the `other` column stays at 3-12 ms in those frames), the swapchain, and the GPU's clocks (below).

**Frame trace** (`$B3_FRAMETRACE=<csv>`, gfx.h "frame trace"; works in any run): one row per present with the time
since the previous present and the part of it spent in each one-off renderer job: `shader_compile` (a cache miss),
`shader_load` (a cached SPIR-V file and its module), `pipeline` (a new pipeline), `tex_create`, `tex_upload`,
`tex_hash`, `present`; `other` = the rest (the game's update and draw submission, its own loading); `gpu_ms` = Vulkan
timestamps around a frame's command buffer (a frame or two late). Every present over `$B3_HITCHMS` (default 50) is
named on stderr as `deburn3: hitch: present N took X ms: shader_compile .. (n) pipeline .. (n) .., rest ..`. Off, it
costs two `getenv`-cached branches per scope. It sits beside agent 41's `$B3_FRAMETIME` (testscript.cpp: present
times only, for porttest.py), which it does not replace.

**Fixes** (pictures unchanged: the same SPIR-V byte for byte, the same pipelines):
- `port/gfx/shadercache.cpp`: DXC **in process**: the 32-bit `dxcompiler.dll` of the same DXC release (portdeps
  `dxc32`, copied by portbuild to `build/port/dxc32/`; the 64-bit one beside the exe belongs to dxc.exe) through
  `IDxcCompiler3`, one compiler per thread: **~9 ms a shader instead of ~27**; all 64 SPIR-V files of the race
  script byte-identical to dxc.exe's. The DLL's first load costs 25 ms from the file cache, ~700 ms from a cold disk
  (once, at the first new shader of a run: the boot logo). `$B3_DXC=<dxc.exe>` or `$B3_DXC_INPROC=0` = the process
  as before; `$B3_DXC_DLL=<path>` another DLL. Cache files are written through `<name>.<pid>.tmp` + a rename, so runs
  that **share one cache folder** no longer corrupt each other (the "white / smeared race" of agent 18's parallel
  runs was two dxc processes writing the same `<hash>.spv.tmp`).
- `port/gfx/vulkan/vk_backend.cpp`: the **pipeline list** `<cache>/vk_pipelist.txt` (one line per pipeline any run
  created: the shaders' cache names, the attachment formats, the `PipelineState` bytes with the handles zeroed; no
  game data beyond what the cache folder already holds) and **PrewarmPipelines** at start-up: every listed pipeline
  whose shaders are cached is created on up to 8 threads before the first frame (shader modules from the `.spv`
  files; `CreateShaderImpl` now returns one handle per source, so the game's own shaders find them). 105 pipelines:
  **~13 ms when the driver has them, ~265 ms when it does not** (a driver update, or a new executable name: AMD's
  driver keeps its disk cache per executable), instead of ~1.6 s spread over the first visits of the scenes.
  `$B3_VK_PREWARM=0` = off (the list is still written). Shaders a newer build no longer generates stay listed and
  are built in vain at start-up (cheap); a new cache folder resets it.
- The driver's **VkPipelineCache** is now kept on disk (`<cache>/vk_pipelines_<vendor>_<device>.bin`, header checked
  against the GPU's vendor / device / pipelineCacheUUID, saved 5 s after the last new pipeline and at shutdown).
  On the RX 9060 XT it saves nothing measurable (a new executable recompiles whatever the file holds, and the file
  grows by a copy; past 64 MB it starts again); kept as the standard practice for other drivers.
  `$B3_VK_PIPECACHE=0` = off.

What a cold cache still costs is the driver's pipeline compiles of the scenes not seen before (~0.45 s at the car
select and the race start each), plus ~9 ms a new shader. Doing those asynchronously would mean drawing without
them (a different picture for a frame or two) or deferring command recording; not done. Shipping a pipeline list
(takedawn's approach) would need a list generated from game data: not in git. For test runners: give parallel runs
one shared `B3_CACHE` folder (now safe) instead of a fresh one each, and they start warm.

**Hitch tables** (presents over 50 ms; race script `2400:start .. 11400:rt:4600`, 16400 frames, Vulkan 640x480, `B3_FPS=0`
virtual clock, RX 9060 XT; build/agent_port42/, runner run.ps1 there, traces `<tag>.trace.csv`):

| Case | Build | Boot | Car select (3D car) | Race start | First crash | Others | Shaders compiled | Pipelines compiled |
|---|---|---|---|---|---|---|---|---|
| cold: empty cache, new exe name (a first launch) | before (cold1) | 125 | 843 + 377 | 1011 + 58 | 272 + 63 + 85 | 66, 58, 78, 71, 79 | 65 = 1.77 s | 118 = 1.64 s |
| cold | after (cold3) | 85 | 602 + 256 | 661 + 51 | 252 + 74 | - | 63 = 0.58 s | 105 = 1.72 s |
| cached shaders, new exe name (driver update / new build name) | after, prewarm (B, C) | prewarm 260-270 ms before the first picture | - | - | - | - | 0 | 1 |
| same, no prewarm (`B3_VK_PREWARM=0`, = before) | estimated from cold3's pipeline column | | ~590 | ~440 | ~215 | | 0 | ~105 = ~1.7 s |
| warm (later launches) | before (warm1) | | - | - (max 41: 93 textures created, 25 ms) | - | - | 0 | 0 |
| warm | after (R2, R3) | prewarm 13 ms | - | - | - | - | 0 | 0 |

So a player with the persistent cache (`build/port/run/cache`) saw ~1.2 s / ~1.1 s / ~0.4 s stalls at the first car
select, race start and crash of the very first launch and no hitch over 50 ms after that; now ~0.86 / ~0.71 /
~0.33 s on the first launch, nothing later, and nothing after a driver update either.

**GPU clock ramp-up** (the GPU BOOST idea from another Burnout 3 PC project): measured with a warm cache, real clock
(`B3_FPS=60 B3_VCLOCK=0 B3_VSYNC=1`), `gpu_ms` per frame. At 1920x1440 (P1): menus 0.2 ms, car select first frame
1.33 ms then 0.85, race first frame 2.35 then 0.8; at 5760x4320 with SSAA (P2): menus 1.9-2.0 ms, car select first
5.86 then ~5.0, race first 5.89 then 4.3-4.6. One frame ~1.3x, no multi-frame ramp, all far inside 16.7 ms: on this
GPU there is nothing for a "keep the clocks up" load to fix, and it would cost idle power, so no such option was
added. A slower or laptop GPU at a high internal resolution may differ: the frame trace's `gpu_ms` shows it. The only
over-budget frame left in the paced warm run is the race start's present (29.9 ms: 74 textures created at
~0.28 ms each, one `vkAllocateMemory` per image; a sub-allocator would remove it) and, in the menus, a few 20-46 ms
frames whose time is all `other` (the game's side, e.g. its own disc reads), not the renderer.

Regression: the race script exits 0 with no TRAP; deterministic runs (`B3_AUDIO_NULLSYNC=1 B3_DVDSYNC=1`) with
everything off (`B3_VK_PREWARM=0 B3_VK_PIPECACHE=0 B3_DXC_INPROC=0`, R1) and on (R2) give identical screenshots at
frames 3000-16400 (mean 0, max 0) except 10050, the race intro's camera cut, which varies run to run: a second
run with everything on (R3, the final exe) matches R1 there exactly and R2 everywhere else.

### High refresh rate with VSync: extra frames bunched (2026-11-26)

User report: at 180 Hz the overlay showed 60 fps / 180 presents/s, but motion looked like 60 Hz. Cause
(port/render/interp.cpp DrawExtras): with VSync each extra frame's time was `now + 1 / rate`, the CPU clock. The CPU
renders a period's extra frames in a burst of ~2 ms into the swapchain's FIFO queue (`porttest.py timing --real
--refresh 180`: p50 3.4 ms, p95 18.4 ms between presents, a ~20 ms wait for the next simulation step every few
presents), so the three frames got alphas a few hundredths apart: the display showed nearly one picture three times,
then jumped. The virtual-clock tests never saw it (their present clock is the present count).

Fix: VSync at the display's own rate uses the same rate grid as no-VSync, run on across periods, without waiting
(FIFO presentation paces one frame per refresh); a FRAME RATE that differs from the display's rate with VSync still
waits for its grid times. `B3_INTERPLOG=1000-1030` on the real-clock run: alphas 0.289, 0.622, 0.955 per period, a
third apart. `porttest.py timing` takes `--env NAME=VALUE` for such logs now (run_port strips the caller's B3_*).
Full suite: 8/8 PASS (71 EXACT, 18 CLOSE, 10 KNOWN). Also: the progress line's vertex total is 64-bit (it wrapped at
2^32 after about an hour of play).

### Sun flare flicker when boosting (agent 43, 2026-11-26)

User report: "the sunburst was flickering when boosting during a race" (3440x1440 Fill, 180 Hz, VSync, FRAME RATE
Display). The sunburst is the sun flare: FlushFlareA 0x33130 draws the sun's screen rectangle inside a visibility
test and turns an earlier test's count into `g_flareFade` 0x45D180 = count / the rectangle's area in the game's
pixels (`g_flareNoZ` 0x45D188 = a result was in); FlushFlareC 0x33740 draws the sun quad and the 12 lens ghosts with
it. On D3DERR_TESTINCOMPLETE the fade is 1.0 with depth test on (the game's fallback). Tests go round a ring:
render k opens test `g_flareFrame` 0x45D18C % 10 and reads `g_flareQueryIdx` 0x45D174 % 10, which moves on only when
that result is in. Two port bugs, both port-only (the Xbox ran at 640x480 without multisampling,
graphicsmgr.cpp `multiSample = 0x11` D3DMULTISAMPLE_NONE, so its counts are at most the area):

1. **Counts at the internal resolution** (port/xd3d/draw.cpp). The backend renders every target at RenderScaleX x
   RenderScaleY (gfx.h), so the occlusion query counted that many times the Xbox's samples: `B3_RES_SCALE=3`, a
   rectangle of ~282 game pixels came back as 2344-2391 samples (fade ~8.5; at the user's 3440x1440 Fill x 5.375 x 3
   it is ~16). FlushFlareC packs `fade x colour` and `fade x 255` into bytes without a clamp, so colour and alpha wrap
   and jump with every small change of the count: when the boost shakes and widens the view the count changes every
   frame and the flare flickers; at 60 Hz too. Fix: each backend slot records `RenderScaleX x RenderScaleY` when its
   test opens, GetVisibilityTestResult divides the count by it (same run, fixed: 261-270 for the same rectangle).
2. **The ring with FRAME RATE** (port/render/interp.cpp `FlareRing`). The ring's variables are in the put-back range
   (0x45D120..0x45D1A0), so every period's extra frames started from S_n's ring, which the hidden game frame had
   moved on (its tests are dropped, but it read and advanced the read index). The extra frame that reached the
   index opened one present earlier got TESTINCOMPLETE: one present in three at 180 Hz drew the flare at full
   strength with depth test, the others at the real fade (B3_VISLOG, virtual clock, 180 Hz: 35 incomplete of 102
   extra-frame reads; each index also read twice, so the fade lagged). Fix: after a period's extra frames the ring
   (query index, fade, NoZ, frame) as the last presented frame left it is saved, PutBack runs as before, and after
   the hidden game frame's Swap (PortInterpAfterShow) the saved ring is written back, so the ring advances once per
   presented frame, like the option-off game per Swap. A period whose game frame is presented (no extra fitted)
   keeps that frame's advance. Fixed: 2 incomplete of 102 (the first two after the sun comes into view, as
   option-off), the index one per present.

**Evidence** (build/agent_port43: run.py = a race with RT from step 120 and A (boost) held from step 1500; the sun
is on screen at frames 10932-10940 and 11405-11430, during the boost; flaremeasure.py = mean luminance per present
of the box 430,310,170,110 of 640x480 where the biggest ghost sits; proof/):
- 180 Hz, `B3_RES_SCALE=3`, extra presents after frames 11400-11425 (78 presents): before (`B3_VISRAW=1
  B3_INTERPFLARE=0`) box mean 71.5, mean |delta| between consecutive presents 9.63, max 45.75, 38 of 76 sign flips
  (a 1-in-3 pattern: 81.7, 80.0, 97.9, 99.1, 81.2, 105.1, 103.3, 82.5, 103.9 ..); after: mean 61.1, |delta| 2.23,
  max 9.27 (the scene moving). proof/flare_180hz_before_after.png: six consecutive presents, ghosts on / off / on
  before, steady after.
- 60 Hz (FRAME RATE off), frames 11400-11431: scale 1 (the original's counts) mean 58.26; scale 3 unscaled 70.99
  with jumps of up to 42.7 (11415-11420: 45.8, 76.2, 76.9, 56.0, 61.5, 87.6); scale 3 fixed 58.54, every frame
  within 0.7 of scale 1 (proof/flare_60hz_scale_s1_old_new.png).

**Test aids**: `B3_VISLOG=<a>-<b>` (a line per GetVisibilityTestResult in simulation frames a..b: present, extra /
hidden / shown frame, index, ok / incomplete, count, the sun rectangle's area estimate and the render scale),
`B3_VISRAW=1` (unscaled counts), `B3_INTERPFLARE=0` (the old put-back of the ring).
Full suite (deburn43.exe, `--full --against both`): 8/8 PASS, 71 EXACT, 18 CLOSE, 10 KNOWN, 0 FAIL, as before. The
suite's scenes run at scale 1 with FRAME RATE off, so they show no change; the runs above are the proof of the fix.

### Silver Lake soft-lock against the original (agent 44, 2026-11-26)

**Verdict: the original loops too. The soft-lock is the game's own behaviour, not a port or decomp fault. Nothing
was changed in src/ or port/.** One teleport puts the port and the original (xemu) into the same endless loop. The
cause is the forward-only world-streaming ring: the car's collision comes from the streamed blocks.

**Mechanism.** CWorldStream::Follow 0x19CF20 (src/world/worldstream.cpp) keeps a ring of streamed blocks around
the racer's stream section. The section is RacerSection 0x18CAF0, the slot car's word at +0x216: car 0x667E90 in
both builds, so 0x6680A6. The ring advances only when the section is ahead of m_curB (0x7397CC) by at most 8.
When no loaded block holds the car, the section is -1 (0xFF), and Follow then uses m_curB, so the ring never moves
back. The ground the car drives on is in those blocks, so a car outside the ring falls through the world.
Each respawn (ResetCarInAILanes 0x18C940 / FindFreeRoadNode 0x18E2F0) starts from the road tracker, which follows the
falling car's x/z. So the respawn lands near the same nodes (seg 5 = 0x60EA54, nodes 0x312-0x322). Those nodes
are outside the ring too, so the car falls again, every 4-7 s. A wrong-way drive leaves the ring
behind, which is how agent 29/31's script got there.

**Experiment: the same pokes in both** (port `B3_POKE32`, xemu `--poke race+T:`). Racer 0 is set to the loop's
first respawn point: 0x73A210/14/18 = 0x4594CBE9 / 0x4314C5F4 / 0x44BBFC52 (4761.5, 148.8, 1503.9). Its tracker
is set to seg 5 node 0x316 (0x73BA94 = 0x60EA54, 0x73BA98 = 0x316), and the car's linear and angular velocity
(0x667F40..0x667F58) to 0. The race is Silver Lake from a fresh profile with rt held.
- Control, port s0 (poke at frame 12000, the car just before the lake, stream section 0xD): the point is the
  section 0xE road. The car stays at y 149.1 and drives on.
- Port s1 (poke at frame 13800, the car past the lake, section 2, ring at 2): section 0xFF, the car falls (y down
  to about -150, "Fly boy bonus"). It respawns at seg 5 nodes 0x312, 0x316, 0x31A, 0x31D, 0x320, 0x31D, 0x31C,
  0x31F, 0x322, 0x31E, 0x321, ... at y 144-149, falling every time, until the run ends (3,200 frames). The ring
  stays at 2.
- Original, xemu s1 (port 1341, poke at race+60, the car at node 0x3C6, section 2, ring at 2; the car pointer
  0x64B38C = 0x667E90 there too): section 0xFF at once, and the same loop. It respawns at seg 5 nodes 0x312,
  0x315, 0x318, 0x31B, 0x31E, 0x321, 0x31D, 0x320, 0x31D, 0x31C, ... at y 141-148 and falls to -100..-165 each
  time, for 140 s (race+61 to race+200, about 25 respawns, the end of the run). The ring stays at 2.
- Agent 31's teleport tp1 repeated with the underground point and tracker seg 7 node 0x316 (t1: port poke 12000,
  xemu race+12): in both, the falling car carries its forward speed, the tracker moves on to 0x32A-0x32C, and the
  respawn lands on the road ahead (port seg 5 0x32C at y 149.6, xemu seg 5 0x325 at y 149.2). Both recover in the
  same way.
- The original wrong-way run, reproduced in the port (w27: agent 29's wt3 inputs, `gen.py wt3 11400 2700`,
  B3_DVDSYNC / B3_AUDIO_NULLSYNC / B3_FIXEDTIME): it turns round at node 0x3C7 (frame 13800-16600) and drives the
  wrong way to 0x315 on seg 7. It falls at (4613, 145, 1449) (frame 18422), and the first respawn is at frame 18756
  on seg 5 node 0x316 (4761.5, 148.8, 1503.9). The loop that follows is the one above.

Proof in build/agent_port44/proof/:
- xemu_s1_race67_respawn.jpg and xemu_s1_race130.jpg: the original, respawned over the lake, "FLY BOY BONUS",
  underwater camera.
- port_s1_14400.png and port_w27_19200.png: the same picture in the port.
- xemu_s1_table.txt / xemu_s1_memwatch.log: the original, 1 s table and raw memwatch.
- port_s1_table.txt, port_s0_table.txt, port_w27_table.txt: the port, per frame.
- xemu_t1_memwatch.log.

Scripts in build/agent_port44/:
- pr.sh: port run, World Tour Silver Lake from a fresh profile, `INP=` to override the inputs.
- run.ps1: the runner.
- xr.sh: xemu run on agent 31's xsl.keys.
- pos.py: the port's watch table.
- mw.py: memwatch log -> table.

Not a port bug, so no fix in port/ or src/. A PC-only option could detect the state and respawn the car on the
ring's road (section -1 for more than one respawn: place it at the tracker node of the ring's current section).
That would change the original's behaviour, so it would need a port/README.md row and a setting; not done. A human
player gets there only by driving far the wrong way.

### Car reflections (agent 45, 2026-11-26)

**Symptom** (user, 3440x1440 Fill): the player car's rear window reflected the ground or its own red bodywork, "at
an impossible angle". The original reflects sky, trees and buildings there. Compare the xemu refs
(build/porttest/refs/xemu/race/shot_race_hud.*: the rear window is grey-blue sky) with the old port baseline
(race_hud: green grass swirls in the window; crash_drive: red bodywork in the window).

**How the reflection is drawn:**
- The environment cube is the probe at g_graphicsManager+0x9D0: InitCubeProbe 0x40B90 creates a 128x128 A8R8G8B8
  cube with one level and gets its six face surfaces with GetCubeMapSurface2. RenderEnvCube 0x3FA20 (and
  RenderLobbyCube 0x3FEE0 in the garage) draws the world into each face, after SetCubeFaceView 0x40CF0 (the D3D face
  bases).
- The car (vs 0xD, gfx shaders 22 / 23-26) samples the cube at stage 1 with the world-space reflection vector
  `oT1 = 2 (N.E) N - E`.

**Root cause:** port/xd3d gives every render-target surface its own 2D backend texture, keyed by the surface's Data.
The six faces sit at cube Data + face * XFaceBytes, and face 0's Data is the cube's own Data. So XTextureFor
(texcache.cpp) found face 0's target under the cube's Data and returned it as a plain **2D** texture. The cube flag
was false, so texType was 1. The combiner then sampled the +X face alone with `t1.xy / t1.w`, i.e. the reflection
vector's x and y. An upward reflection (y > 0) lands in the lower half of the +X face, which holds the ground. A
backward one lands on whatever that face shows, here the car's own bodywork. Faces 1-5 were never sampled.

The face images themselves were right (rt dumps: +Y sky, -Y ground, upright, D3D orientation). This was not a Y-flip
or face-order problem in the Vulkan backend.

**Fix:**
- texcache.cpp: a texture with the cube bit whose Data is a colour render target is assembled into a backend cube
  (CubeFromFaces). That cube is a TEX_SAMPLED | TEX_RENDER_TARGET | TEX_CUBE texture, so it is scaled with the
  internal resolution and re-created by RescaleTargets. Each face target carries a generation that XRenderTargetFor
  bumps on every draw or clear into it. A face is copied into its layer only when its generation changed since the
  last copy: once per frame after the six faces are drawn, then nothing for the remaining car draws.
- New gfx call `CopyToLayer(src, dst, layer)` (gfx.h, optional backend entry `copyToLayer`). In Vulkan
  (CopyToLayerImpl) it is a vkCmdCopyImage at equal sizes. Otherwise it is a linear vkCmdBlitImage: under widescreen
  Fill the face targets are anamorphic (3440x1440: 688x384), and the cube is square at ScaledW. A FullBarrier
  follows it. Headless: a no-op.

**Proof** (build/agent_port45/proof/):
- cmp_hud0.png: race_hud, xemu / before / after. The rear window now shows sky with clouds instead of grass.
- faces_11746.png: the six faces at race_hud.
- cmp_rr_hud.png: road_rage, xemu / before / after.
- diffs_sheet.png: baseline diffs, confined to the player car. crash_drive's window shows sky instead of the red
  bodywork, matching the user's report.
- ws_crop.png: B3_WIDESCREEN=1 with B3_RES_SCALE=2, which takes the blit path.

**Nothing else changed:**
- The lake reflection, the sky gradient, the blur / bloom chains and the HUD are 2D targets. They are untouched (only
  the generation counter is new there).
- Static cube textures still go through the upload path.
- The suite's baseline diffs before the rebaseline were all on the player car.

**Suite:**
- Before (deburn45b = the tree without the fix): 71 EXACT / 18 CLOSE / 10 KNOWN.
- With the fix, against the old baseline: 20 FAIL, every one a car shot (vs xemu: the same verdicts, metrics within
  noise).
- Rebaselined (`porttest.py baseline --full --exe build/port/deburn45.exe`) because the change is deliberate and
  closer to the original. Logs: build/agent_port45/suite_before.log, suite1.log, suite2.log. Then `run --full --against both`: 8/8 PASS, 69 EXACT /
  18 CLOSE / 12 KNOWN, 0 FAIL. rr_card / rr_intro are now KNOWN by their existing reason (the intro fly-by is not
  repeatable run to run).
- `determinism --scene race`: 15 EXACT + race_intro KNOWN.

### Pacing check, fresh-cache hitches, race-start frame (agent 47, 2026-11-27)

**1. A real-clock pacing check in the suite** (`porttest.py pacing [--selftest]`, port-testing.md "Pacing check").
The virtual-clock tests could not see the bunched-alpha bug above (their present clock is the present count). The
new mode runs a scene (`pacing`: World Tour from the pinned save, no training video, RT held, race steps 300-1500
measured) on the real clock with VSync at the display's refresh and at a rate below it (120 Hz, or half the display's),
logs every present's alpha with `B3_INTERPLOG`, and FAILs unless 95 % of consecutive presented extra frames step by
one rate slot `(1 / rate) / (blanks / 59.94)` (+- 25 %, across period boundaries too) and at most 1 % repeat an alpha.
Proof: a test aid `B3_INTERPVSYNCNOW=1` (interp.cpp DrawExtras) brings back the pre-fix VSync timing `t = now +
1 / rate`; `--selftest` runs it and requires a FAIL. 180 Hz display: HEAD 3588 / 3598 steps on the grid (10 off: grid
restarts after a late frame and the 30 Hz mode switching), 0 repeats, 177.5 presents / s; 120 Hz 2385 / 2399, 7
repeats; the old timing **0 / 2765**, 2543 repeats (the same alpha 4-5 presents running, then a jump). ~1 min per
rate, attended only (window visible), never in parallel.

**2. First-use hitches on a fresh cache: the cache seed.** Measured with `porttest.py timing --scene race` (virtual
clock, every run its own empty `B3_CACHE`; `timing` now writes `$B3_FRAMETRACE` and lists every present over
`--hitch-ms`, 25, with its script mark). What the empty cache costs is the shader compiles (~9 ms each, 65 in the
race scene) and, with a cold driver cache (a new executable name: AMD keys its disk cache by it), the pipelines
(~15 ms each, ~107). The prewarm of agent 42 only helps a cache that already has them. Fix: a read-only **seed**,
`cache_seed/` next to the executable (shadercache.cpp `ShaderSeedDir`; `$B3_CACHE_SEED=<dir>`, `0` = none):
`CompileHlsl` reads `<seed>/<name>.spv` on a cache miss (counted as `shader_load`), and `PrewarmPipelines` reads the
seed's `vk_pipelist.txt` after the cache's own, so its pipelines are built on 8 threads before the first frame.
porttest grows build/port/cache_seed from every passing Vulkan run (`merge_seed`: the run's new list lines whose two
`.spv` exist, and those files; `--no-seed` = neither). The seed is build output (shaders made from the game's), not in
git; a release folder would ship it beside the exe. Same pictures (the same SPIR-V by name, a hash of the HLSL):
full suite below.

| Race scene, empty B3_CACHE | presents over 25 ms | total | car select (first 3D car) | race start | worst |
|---|---|---|---|---|---|
| cold driver (new exe name), before (`--no-seed`) | 23 | 2287 ms | 619 + 247 ms | 460 + 74 ms, then 15 more 25-185 ms in the race | 619 ms |
| warm driver, before | 8 | 618 ms | 170 + 82 ms | 209 + 27 + 45 ms | 209 ms |
| cold driver, seed (107 pipelines, 65 shaders) | 1 (the prewarm, before the first picture) | 270 ms | - | - | 270 ms (start) |
| warm driver, seed | 0 in the scenes (start 29 ms: prewarm 15 ms) | 29 ms | - | - | 29 ms (start) |

(The seed was filled by one passing race run; the full suite then adds the other scenes' pipelines.) Left: the very
first run of a new build without a seed still compiles in the scenes, and new shaders (a renderer change) compile at
first use as before; asynchronous pipeline creation was not attempted (it would draw a frame without them or need
deferred command recording).

**3. The race-start frame: a texture sub-allocator** (vk_backend.cpp `MemBlock`, `ImageMemAlloc` / `ImageMemFree`).
Measured inside CreateTextureImpl (a temporary profile over 550 textures): vkAllocateMemory 191 ms, vkCreateImage
3.7, the views 1.5, the clears 1.7, binding 0.4: **one allocation per texture was 95 % of a texture's creation**
(~0.33 ms each on the RX 9060 XT), and the race start creates ~91 textures in one frame. Textures now take ranges of
64 MB DEVICE_LOCAL blocks per memory type (first fit at the image's alignment, sorted free ranges merged on free, the
free deferred with the image as before; only optimal-tiling images live there, so bufferImageGranularity does not
apply); render targets, depth buffers and images over 16 MB keep their own allocation. `$B3_VK_SUBALLOC=0` = one
allocation per texture as before. Real clock, paced at 59.94, seed-warm cache (`timing --real`, build/porttest/runs/
*_real_nosub / *_real_sub):

| | race-start frame | its tex_create (91 textures) | car-select frame's tex_create (38) |
|---|---|---|---|
| before (`B3_VK_SUBALLOC=0`) | 33.97 ms (a missed refresh) | 23.0 ms | 10.8 ms |
| after | 16.67 ms (on time) | 0.45 ms | 3.9 ms |

Virtual clock (unpaced, warm): race-start frame 29.8 ms of tex_create -> 0.43 ms, the frame 11.2 ms. The
remaining over-period presents of the real-clock race run are the game's own (the 30 Hz mode's 33 ms Swaps,
`blanks2_share` 5.2 %, and loading-screen frames whose time is all `other`); `late_share` 0.17 % / 0.21 %, the same.

**Also:** porttest runs from a git worktree: the extracted disc, the pinned saves and the references come from the
main checkout when the worktree has none (read only; `baseline` / `xemu` write the tree's own refs).

**Suite** (deburn47.exe, `run --full --against both`, references of the main checkout): 8/8 PASS, 69 EXACT, 18 CLOSE, 12 KNOWN, 0 FAIL, as on main; twice, the
second with every scene prewarmed from the seed the first one grew (122 pipelines, 71 shaders, prewarm 18-57 ms per
run): the same verdicts, 64 s each.

### 60 Hz crash cameras: per-Swap code (agent 48, 2026-11-27)

The gap (agents 28 / 36, "The 30 Hz mode at 60 Hz" above): CRASH CAMERAS 60 Hz turned the game timer's (2, 8) into
(1, 4) and BlanksPerSwap 2 into 1, so the 30 Hz scenes ran one step per Swap. Everything the game runs once per Swap
instead of once per step then ran twice as often: positions and the score stayed equal, but the random generators,
the particle pools and the audio did not.

**Finding it.** New test aid `B3_RNGLOG=1` (interp.cpp `RngLog`, `=<a>-<b>` for a step range): at every timer hook a
line with the step count, the world clock and the state of 15 global generators in 16 columns (CRandom {a, b}:
g_feRandom, g_aiRandom, g_audioRandom, g_scrapeRandom, g_trafficRandom, g_musicRandom, g_random64ACE8 / 478A38 /
478A40 / 40FBB8, g_dspJitterRandom, g_soundRandom, g_fxRng, g_trailRng, g_slotRand, and `race`, the race object's
CRandomGen at g_game + 0x2AE38, which turned out to be g_feRandom itself). `python tools/rnglogcmp.py A/err.log B/err.log [--all]` pairs two runs by step count (the 30 Hz mode logs
every second step) and prints each generator's first differing step. The race scene (Impact Time at t 27-30 s and a
second crash at t 36-38 s), old option vs off (build/a48/before_race_rng.txt):
- **First divergence: step 11519, the 30 Hz mode's first Swap (frame 11537 off / 11538 on, t 27.283)**, three
  generators at once:
  - g_game + 0x2AE38 = **0x4D1FD8** (the same object as g_feRandom): CB3Game::Update **0x165F0** steps it once per
    call, i.e. once per Swap (src/game/gameobj.cpp:798, `randomA = (randomA << 16) + ...`). Its other users are the front
    end's random picks (PickEventCar 0x5EC40, CEventCars::PickRandomCars 0x5FFD0, PickRandomTrackA 0x79BF0 /
    PickRandomTrackB 0x9AC40, PickRandomCrashEvent 0x8D630, SetupSingleRace, the loading hints ShowHintPanel): with the
    old option every event car / track / hint picked after a crash camera differed from the original's.
  - g_dspJitterRandom: CDspFilter::Commit **0x152CC0** (a filter wobble every m_5c-th call, period 15 + rand % 10), called
    from g_soundMgr.Service in CB3Game::FrameService **0x170B0** (once per Swap).
  - g_soundRandom: the sound player's (AccumulateVoiceJitter 0x149150, VehicleSlotEngineStep 0x149270,
    CSfxPlayer::Func_1401F0), also from the per-Swap sound service.
- Then g_audioRandom (step 11597), g_random64ACE8 (14063, after the second crash), g_fxRng (one sample at 13771)
  and g_trafficRandom (14290, t 44.95: the traffic picks after the second crash); 2500+ of 13827 samples differ.
- The rest of the per-Swap code: FrameService's player flows' Tick(frameDt) (the crash cameras, agent 28's camera
  difference), the render (the effects manager, the particle and streak pools, the sun flare), the DSP filters'
  real-time period (half as long), C_vt_003AB5C0::Slot0's fade (agent 36's port override).

**The fix (port/render/interp.cpp `DrawKeep30`, device.cpp).** The game keeps its 30 Hz mode exactly: the timer's
(2, 8), two steps and two vertical blanks a Swap, so every per-Swap piece runs as on the console, and the port
presents one extra frame in the Swap's first blank. The extra frame is FRAME RATE's machinery (agent 28's extra
frames: Snapshot, Apply, PortRenderOnlyFrame, Restore, PutBack) at alpha 0.5: the last two simulated states S_n-1
and S_n are two steps apart, so S_n-1 + 0.5 (S_n - S_n-1) is the state one step later. Then the game's own frame
(S_n, the option-off picture) is presented in the second blank, not hidden as with FRAME RATE. So the screen shows
S_n-1+1/2, S_n, S_n+1/2, S_n+1 .. at 59.94 Hz, one blank (16.7 ms) later than the option off shows S_n.
- Keyed on the Swap's blanks (render state 0x7F = 2, `PortBlanksPerSwap`), with FRAME RATE off; FRAME RATE above
  60 Hz interpolates the 30 Hz mode anyway (agent 36: SimPeriod = the Swap's blanks), so CRASH CAMERAS changes
  nothing there now. Eligibility as FRAME RATE's (RaceEligible / FrontEndEligible: single-player and split-screen
  races); the online stage stays at 30 Hz.
- Pacing: the virtual clock does not wait. The real clock: the extra frame's Swap waits for the period's start
  after its render (`PortInterpExtraAt`, device.cpp), the game's frame for start + one blank
  (`PortInterpTrueFrameAt`), unless VSync runs at the limiter's rate (FIFO paces both). A period whose steps end
  more than half a blank late gets no extra frame (the original's one present; counted in the `interp on/off` log
  lines as "30 Hz periods without theirs"; 0 in the runs below).
- **A clock bug found on the way (device.cpp `PortPresentClock`)**: the real present clock was
  `(double)QPC / (double)freq` of the raw counter, and came out in steps of exactly 1/32 s on this machine (5.3 days
  of uptime, 461968.7 s: a float's resolution there; consistent with the 32-bit build dividing the converted 64-bit
  integers on the x87 with its precision control at 24 bits, not verified further). Every real-clock wait on it landed on a
  32 ms grid: the first real-clock CRASH CAMERAS run presented its two frames 2-27 ms apart in a sawtooth, and FRAME
  RATE without VSync waited the same way (the pacing check runs with VSync, FIFO-paced: it never waits on this
  clock). Now seconds since the first call from whole seconds and the remainder as 32-bit integers.
- The sun flare's visibility-test ring follows the presented frames (agent 43): it is kept as the extra frame left
  it, so the game's own (presented) frame continues from it; everything else is put back before the game's frame.
- Reverted: the timer's (1, 4), BlanksPerSwap 1, the widget override port/src/frontend/widgets/loadingstrip.cpp
  and `PortWidget30Hz` (the widget sees the original flag again). The LOADING card before Crash Results is back at
  the original's 4.2 s (two blanks a Swap; it is the loading arm, no timer hook, so no extra frame: a still card).
- kPutBack gained three ranges the extra frames wrote and the game's own render did not always rewrite (found by
  B3_STATEDUMP below and `B3_INTERPDIFF=1`): g_playerFlows 0x4CFB20..0x4D13C0 (the w lanes of the flow cameras'
  matrices: NaN after an extra frame, 0 without), g_streakVerts 0x4D9430..0x4E1430 (the light streaks' vertex
  scratch; declared [256] in streaks.cpp but used past it, to 0x4DD9A0 at least) and g_raceState
  0x73A184..0x74A7C0 (a 36-byte block at +0x68 of the racers and AI drivers in view, which every render writes:
  0x73A238, 0x73F1F8, 0x743AD8). Positions never depended on them; FRAME RATE gets the same put-back.

**Evidence** (deburn48, virtual clock, deterministic aids, headless unless noted; build/a48/):
- Race scene, off vs on (grace_0 / grace_1): the same 14076 frames (before: 14076 / 14317), the RNG log equal for
  all 16 columns at all 13827 step counts (after_race_rng.txt; before: 9 of 16 differ), all 236 state lines
  equal but two: the pause menu's PC SETTINGS DISPLAY page (`ui`: it shows the option's own value); the intro
  fly-by's known noise did not even show in this pair (5 lines between the two off runs). The steplog equal (timer
  requests, blanks, camera and car hashes). B3_STATEDUMP of the whole data range 0x3B2360..0x759000 at frames 11600,
  11640, 13700 (inside the two crash cameras), a second off run as the noise filter: left only the streak scratch
  past 0x4DB430 (fixed by the wider range after this run), three w lanes of g_viewCamera's matrix 0x4D620C /
  0x4D621C / 0x4D622C (the game's own render's SSE garbage: putting 0x4D6200..0x4D6240 back changed nothing) and,
  at 13700, g_flareFrame (the flare ring follows the presents, by design). Before the put-back additions also
  g_playerFlows (2 w lanes) and the g_raceState blocks (8 dwords).
- Crash scene (gcrash_0 / gcrash_1, Vulkan): the same 10214 frames, the RNG log equal at all 9831 step counts, all
  168 state lines equal (the whole Crash event: impact, Impact Time, Crashbreaker, the wreck tour, Crash Results
  and its replay; the 30 Hz mode from frame 9107 to 9968, 735 extra frames), the steplog identical. Screenshots
  (`porttest.py compare`, the game's own frames): junction, crash_intro, crash_drive, crash_results2,
  se_mode_crash, title EXACT; crash_results CLOSE (MAD 0.00) and crash_score (the score over the crash, a 30 Hz
  scene) CLOSE at MAD 0.024, 0.06 % of pixels, worst tile 1.2: render-side state that follows the presented
  frames (the sun flare's ring and fade, the blur's feedback targets). Two off runs: all EXACT.
- Real clock (`porttest.py timing --scene crash --real --gfx headless --from crash_wait --env B3_CRASH60=1`, paced
  at 59.94 without VSync): in the 30 Hz mode 1597 presents for 862 simulation frames (735 extra; the other 127
  are the LOADING card, no extra frame), consecutive presents 16.68 ms apart (p10 16.68, p50 16.68, p90 16.70; p99
  33.37 = the card), 0 periods without their extra frame, 30.1 simulation frames a second as off (off: one present
  every 33.37 ms). Before the clock fix: 4-27 ms gaps in a sawtooth. Vulkan real-clock runs on this machine stall
  ~900 ms per present when the window is not attended (option off as well: the control timed out at 9.6 frames a
  second), so the pacing was measured headless.

**Suite** (deburn48.exe, references of the main checkout): `options` 7/7 EXACT (CRASH CAMERAS and CRASH CAMERAS +
FRAME RATE included; the race scene's 14076 frames in every run, where the old option took 14317). `pacing` 2/2
PASS (180 Hz 3590 / 3598 steps on the grid, 120 Hz 2392 / 2397, 0 repeats). `run --full --against both`: 11/11 runs
PASS, 79 EXACT / 29 CLOSE / 19 KNOWN / 1 SKIP and 6 FAIL, all six world_tour vs baseline: agent 49 re-recorded that
baseline in the main checkout at 00:49 with an uncommitted scene change (World Tour from build/porttest/hdd/unlocked
instead of saved1), which this worktree's scenes.toml does not have; nothing of this change runs with the option off
(the present clock, the put-back and DrawKeep30 serve the interpolation only; the widget TU is the original's
with the flag as before).

### Deterministic race intros: the flow cameras' seed (agent 50, 2026-11-28)

The "noise floor" of the off / on comparisons above (the intro fly-by's camera in a race's first 4 s, different in
two runs of one script) was not noise: **EnterCrash 0x169390** (src/race/rollingstartcamerastate.cpp, the ENTER of the flow state
CB3PlayerCameraStateRollingStart, at every race start) seeds a CRandom from `QueryPerformanceCounter`'s low dword and stores
`rnd.Int() % 12` into CB3PlayerCameraManager +0x408 / +0x448 / +0x488, the flow cameras' variant: which intro fly-by (and crash
camera) the race plays. The port's virtual game clock (device.cpp PortQueryPerformanceCounter) added the vertical
blanks to the host counter's value at its first read, so the low dword, and the fly-by, differed per run. The
original picks a random fly-by per race too (its counter is the console's). Found with porttest's
`determinism --env B3_STEPLOG=.. / B3_STATEDUMP=..` (port-testing.md "Synchronised intros, turntables and movies").

Port changes (test aids; normal play reads the clock as before):
- device.cpp PortQueryPerformanceCounter: with `$B3_FIXEDTIME` (and the virtual clock) the counter starts at 1000 s
  instead of the host's uptime: every absolute read is the same run to run.
- port/src/race/rollingstartcamerastate.cpp (new partial override: `QueryPerformanceCounter` redefined around the src/ TU):
  `$B3_CRASHSEED=<n>` makes EnterCrash's read return n as its low dword, so a scripted run plays the variant the
  original plays with porttest's code patch `xemu_crash_seed0` (n = 0). Unset, the read is the game's own.
- testscript.cpp: the script command `peek <va>[/size]` (logs a value; the backdrop movie's clock was found with it).
- interp.cpp: `$B3_STEPLOG=<a>-<b>` range lines also print the camera target's pointer, rotation and position.

`porttest.py determinism --full`: 99 / 99 EXACT (before: the race intros and every intro card KNOWN, the race state of
t 0-4 s listed as `[[known_state]]`, now empty).

## MULTIPLAYER: LOCAL / ONLINE (the merged main menu) (mm1, 2026-11-29)

User request (pc-port-online.md plan item 6): one MULTIPLAYER row in the main menu that opens a LOCAL / ONLINE choice,
leading into the game's own split-screen and Xbox Live flows.

**The main menu in the game.** Screen CB3MainMenuPage = `g_screenMgr.m_s0000` (0x559390, vtable 0x3ABFEC; the "main
menu" of the screen tables). Its fields sit at the front of CScreenMgr (src/frontend/screens/mainmenu.cpp
`SMainMenuView`): +0x04 the row to start on (an int: MainMenuNextPage reads all of it, PrepareMainMenuPage the low word), +0x08 five
"greyed" bytes (the decomp calls them `enabled`; set = greyed), +0x10 the screen state (0 the prompt box is up, 1 the
list runs), +0x14 the CFeListPos (pos 0x5593A4, count 0x5593A6), +0x18 five CMenuItem rows, +0x40 five help texts.
- **Open**: menu-flow state CB3MainMenuState (g_menuFlow+0xC0 = 0x567230; `kMenuStateMainMenu`) ENTER: unless g_game+0x2D09C
  sends it on to +0x4F0, it releases the pads, clears the five greyed bytes and calls PrepareMainMenuPage 0x77DC0: rows 0xD0
  BURNOUT 3 WORLD TOUR, 0xD1 SINGLE EVENT, 0xD2 MULTIPLAYER, 0x90 XBOX LIVE, 0xD3 DRIVER DETAILS; help lines 0xD4..0xD8
  (RACE AND CRASH AROUND THE WORLD, SET UP YOUR OWN RACE OR CRASH EVENTS, RACE OR CRASH AGAINST ANOTHER PLAYER, PLAY
  BURNOUT 3 ONLINE, BURNOUT 3 DRIVER DETAILS); the list at (84, 240), heading style 4 with 0xC9 SELECT OPTION, fader
  Open(1), help bar, prompt set 0x104 (Change / Select: no Back), the movie stopped and the menu music (mode 1).
- **Nothing greys a row in retail.** The flow's ENTER is the only writer of the greyed bytes 0x559398..0x55939C (no
  other src/ or Ghidra reference), and it clears all five. MULTIPLAYER has no pad or System Link check on the main menu
  (the game has no System Link: pc-port-online.md); the second player is asked for later in the split-screen flow
  (its car pick takes pad 1's A). XBOX LIVE has no network check here either: with no lobby server SELECT GAMERTAG
  lists only CREATE NEW ACCOUNT (agent 31, "Unseen screens").
- **Input**: Slot0 0x782C0 -> Func_78160 0x78160: A on a row that is not greyed stores the row at +0x04 and leaves
  with code 0 (phase 3); **on row 3 (XBOX LIVE) while g_netSession+0x9A55 is clear** it first sets that flag and
  shows the NTSC / PAL notice (text 0xF88 "You may see European players using a different television standard...") in
  prompt 2 (g_widgetMgr+0xE70, style 15) with the screen in state 0; PollPrompt 0x780D0 leaves with code 0 once it is
  dismissed. CNetSession clears the flag again (src/net/netsession.cpp, `self[0x9A55] = 0`), so the notice comes
  once per network session.
- **Dispatch**: the flow state's RESULT with code 0 calls MainMenuNextPage 0x67B40, which switches on +0x04: 0 World Tour
  (`kMenuStateCrashNav`, g_gameMode 0), 1 Single Event (+0xE0, mode 1), 2 MULTIPLAYER: both view-slot names from the profile,
  the Team Crash tally cleared, g_gameMode 2, state +0x100 (CB3TwoPlayerModeSelectState, OnMessage 0x6C410: SELECT MODE, screen
  0x55C460 = g_screenMgr+0x30D0), 3 XBOX LIVE: g_fe_5A375A set, g_gameMode 3, state +0x610 (CB3OnlineOpenConnectionState: SELECT
  GAMERTAG +0x684C), 4 DRIVER DETAILS (+0x138 with argument 2).
- **Back to the main menu** is always ENTER of +0xC0: the split-screen flow's Back from SELECT MODE, the Xbox Live
  flow's result handlers FlowState17C_6EC60 / 6ED80 (code 3 = Back; NO on the dashboard prompt), quitting races.
  +0x04 still holds the row that was picked, so the cursor comes back on it.

**The port** always has the merged menu; `B3_CLASSIC_MENU=1` brings the original rows back for tests ("Tests" below), there
is no setting. Files: port/frontend/mpmenu.cpp (+ port/include/port/mpmenu.h), port/src/frontend/flow/mainmenu.cpp
(whole-file override: PrepareMainMenuPage -> `PortMainMenuOpen`, RESULT asks `PortMainMenuResult` first; MainMenuNextPage as in
src/), testscript.cpp (`screen=mpchoice`, `cursor mpchoice`).
- **The merged main menu** is PrepareMainMenuPage with four of its rows, and two of the port ("PC SETTINGS and QUIT in the main menu"
  below), in the same screen object (WORLD TOUR, SINGLE EVENT,
  MULTIPLAYER, DRIVER DETAILS, their own help lines and greyed bytes), so the game's own Slot0 / Func_78160 run it.
  Func_78160 then stores the merged row; `PortMainMenuResult` maps it back (3 -> 4) before MainMenuNextPage. Its notice on
  row 3 would now fire on DRIVER DETAILS, so while the merged menu is up the port keeps g_netSession+0x9A55 set and
  remembers in `s_noticeDue` whether the notice is still owed (restored when another row or LOCAL is taken, or the
  classic menu opens). No src/ code changes.
- **The choice** is a port screen (`CMpChoiceScreen`, a CScreen like PC SETTINGS: slot 0 = the per-frame input, slot
  1 empty) built from the game's widgets the way the MULTIPLAYER screens and Driver Details > SETTINGS are: the list
  g_widgetMgr+0xAC4 at (84, 240) with LOCAL (port string) and ONLINE (the game's text 0x1C0), the heading style 0xE
  with caption SELECT OPTION and the **MULTIPLAYER logo** (FeTitleEventTextId 0xC8710 returns 4 for the multiplayer
  screens: the port sets g_feCurrentScreen to 0x55BD98 = g_screenMgr+0x2A08 around SetText), the help bar with the main menu's own lines for the two original
  rows (0xD6 / 0xD7), the fader Open(0), prompt set 0x105 (Back / Change / Select). Input as the SETTINGS menu's Slot0
  0x852B0 (MenuUp / Down / Accept / Back of player 0), leaving through phase 3 (A) / 4 (B) with the start / back cues.
  A on ONLINE shows the notice first when it is owed (Func_78160's prompt, same text and style) and polls it as
  PollPrompt does.
- **Codes**: the choice leaves with code 0 (A) or 0x61 (B) to the same flow state +0xC0. Code 0 sets +0x04 = 2
  (LOCAL) or 3 (ONLINE) and runs MainMenuNextPage unchanged: the flows start exactly as from the original rows (g_gameMode,
  names, tally, g_fe_5A375A). 0x61 sets +0x04 = 2 and re-opens the main menu with MULTIPLAYER selected.
- **Coming back**: ENTER of +0xC0 with +0x04 = 2 or 3 opens the choice (LOCAL or ONLINE selected) instead of the main
  menu, so Back out of SELECT MODE or SELECT GAMERTAG lands on the choice. (Quitting a split-screen or online race to
  the main menu lands there too: the same ENTER.) A main-menu row picked later overwrites +0x04 as before.

**Tests.** porttest runs every scene with `B3_CLASSIC_MENU=1` unless the scene says `classic_menu = 0`
(tools/porttest.py port_env; `[settings] classic_menu` would change the default): the scenes compared with the original
in xemu (boot's main menu shot, the DRIVER DETAILS / split / World Tour paths) keep the original's five rows and their
baselines. Scene `mp_menu` (full suite, port only, `classic_menu = 0`, two pads): six rows (`wait
mem:0x5593A6/2==6`), MULTIPLAYER -> the choice (`screen=mpchoice`, LOCAL selected), LOCAL -> SELECT MODE (screen
0x55C460, flow state 0x567270 = +0x100), B -> the choice, ONLINE -> the notice -> SELECT GAMERTAG (+0x684C), B -> the
choice with ONLINE selected, B -> the main menu with MULTIPLAYER selected (`wait mem:0x5593A4/2==2`), DRIVER DETAILS on
row 3 (+0x2F0); shots mm_menu, mm_choice, mm_local, mm_notice, mm_online, mm_choice_online, mm_menu_back, mm_dd.
tools/onlinetest.py drives MULTIPLAYER > ONLINE (its instances set `classic_menu = 0`).

## PC SETTINGS and QUIT in the main menu (2027-01-01)

The merged main menu has two rows of the port below DRIVER DETAILS, so the row count at 0x5593A6 is 6. The screen object has room for
five, so the list and the help bar get arrays of `port/frontend/mpmenu.cpp`. `CB3MainMenuPage::UpdateMenu` would read the picked row from
the object and leave the screen at once on A, so `port/src/frontend/screens/mainmenuupdate.cpp` renames the game's `Update` (0x782C0) and
asks `PortMainMenuUpdate` first, which takes A on the two rows.

**PC SETTINGS** leaves with code 0x63 and then runs within the main menu's flow state (+0xC0): `PortMainMenuResult` hands the page codes
to `PcSettingsResult`, and code 1 (B on the top page) opens the main menu with the row selected. The pages have the main menu's logo
(heading style 4). Driver Details > SETTINGS is the game's own menu with its four rows.

**QUIT** (not in the browser version): everything but the help line (RETURN TO THE DESKTOP, a port
string) is the game's own, in the language that is set: the row is text 0x11F, the question text 0x123 "Are you sure you want to quit?" in the
message box with YES / NO (MSGBOX_YES_NO), NO selected. B counts as NO. YES leaves through the fade with code 0x62, on which
`PortMainMenuResult` ends the program (`PortExitRun(0)`).

The scene `mp_menu` checks PC SETTINGS and back, NO and B; YES was tried by hand-written script in both builds (exit code 0).

## Game folder: files next to the exe, the disc read from the image (loc1, 2026-11-29)

**Before:** default.xbe from `$B3_XBE` or the working directory, the disc extracted into `disc/` (`$B3_DVD`), saves under
`hdd/` (`$B3_HDD`), `deburn3.ini` and `cache/` in the working directory. The README told players to extract 2.4 GB and
set `B3_XBE`.

**Now** (port/platform/gamefolder.cpp, disc.cpp; port/include/port/gamefolder.h, disc.h):
- The *game folder* is the exe's directory (`SDL_GetBasePath`, which is `GetModuleFileName`; the only platform-specific
  line, in `PortGameFolder`).
- Disc, first match: `$B3_ISO` (image), `$B3_DVD` (extracted folder), then in the game folder and then the working
  directory: a `disc/` folder, else a single `*.iso` (several: the one named by `deburn3.ini [game] iso = ...`, else a
  start-up error that lists them). default.xbe: `$B3_XBE`, the image's / folder's, then loose `default.xbe` /
  `disc/default.xbe` / `orig/default.xbe`. Nothing found: a clear message, in an `SDL_ShowSimpleMessageBox` box too
  (skipped with `$B3_NOMESSAGEBOX` or `$B3_TESTSCRIPT`).
- The *data folder* (`PortDataFolder`): `$B3_DATA`, else `<game>` if it holds `portable.txt`, saves or settings, else the
  working directory if that holds saves or settings, else the user's `Saved Games\deburn3`.
- Saves: `$B3_HDD`, else `<game>/saves`, `<game>/hdd`, `<data>/saves`, `./saves`, `./hdd` (first that exists), else
  `<data>/saves` is created. Ini: `$B3_INI`, else `deburn3.ini` in `<game>`, `<data>`, `.`, (old `b3port.ini`), else
  `<data>/deburn3.ini` is written on the first save. Cache: `$B3_CACHE`, `<game>/cache`, `./cache`, else
  `%LOCALAPPDATA%\deburn3\cache` (data folder in Saved Games) or `<data>/cache`.
- Log: the exe is a window program (`/SUBSYSTEM:WINDOWS`), so no console opens. When stderr leads nowhere, `PortOpenLog`
  (crash.cpp) makes it `<data>/deburn3.log`; a redirected stderr is left alone, which the test tools rely on. With the log
  file in use, a crash also shows a message box. `dxc.exe` is started with `CREATE_NO_WINDOW`: a console program started by
  a program without a console gets a visible console window otherwise. Nothing is moved or
  renamed; the user's `build/port/run` setup (exe in `build/port/`, run from `run/`) picks up the working directory's
  `disc/`, `hdd/`, `cache/`, ini with no variables (checked: boots, SHA-1 verified).
- `$B3_ISO` / `*.iso`: **a read-only XDVDFS reader** (disc.cpp). Partition at 0x18300000 (Redump) or 0 (XISO), also
  0xFD90000 / 0x2080000 (XGD2 / XGD3 layouts, untested); detected by `MICROSOFT*XBOX*MEDIA` at sector 32. The tree
  (716 files) is read once into a lower-case path map (about 1 ms); reads are positioned `ReadFile`s of one shared
  `FILE_FLAG_OVERLAPPED` handle (no shared file pointer, any thread). The XBE's SHA-1 is checked against the retail
  `2b25b18c...5da5d5c` (a warning for other dumps, not a refusal).
- How the game's calls reach it: xkernel.h maps `ReadFile`, `SetFilePointer`, `SetFilePointerEx`, `GetFileSize` and
  `CloseHandle` onto `Port*` versions beside the existing `CreateFile` one. A disc file's handle is a real, signalled
  event handle (unique, closable) with a table row {image offset, size, position}; every other handle passes through.
  **`SetFilePointerEx` is used by CDvdFile::DoSeek (src/cg1/fs/filedevice.cpp:428)**: without it the first streamed
  file hung the front end after `mode 7`. RenderWare's file table (bafsys), the DSP image, wave banks and streams use
  `PortVf*` (a FILE-like handle over the same file); the XMV decoder (FFmpeg opens a path) gets a copy of the movie under
  `cache/disc/` through `PortMapPath` (reused when the size matches). `PortFindFirstFileA` on D: is not served from the
  image (no game caller).
- A trap met on the way: this runs at `.CRT$XCB`, before the C++ dynamic initialisers, so every global with a
  constructor (the `unordered_map`s) must be a function-local static (an early crash otherwise).

**Checks.** `porttest run --scene boot --scene race` with `B3_ISO` set and `B3_DVD` / `B3_XBE` empty: 2/2 PASS, 19
EXACT against the baselines. `porttest run --full --against both` with the loc1 exe: 13/13, 109 EXACT, 58 CLOSE, 4
KNOWN (the previous verdicts plus mp_menu's 10). Race scene wall time, single runs on a busy machine: folder 67.3 / 47.5
s, image 50.3 / 74.9 / 68.4 s: indistinguishable from the noise. No-disc, two-image and `[game] iso` start-ups give the
messages in the README. The build already leaves the exe, `SDL3.dll`, `dxc.exe` + DLLs, `b3wma.dll`, `b3xmv.dll`,
`juice.dll` together in `build/port/`; `tools/portpackage.py` makes the zip and the installer of the 64-bit build in `build/port64/`, with the
licences (`port/installer/`). `disc.txt` next to the exe, which the installer writes, names an image that lies somewhere else; it comes
before a `*.iso` in the game folder. Paths are UTF-8 (`port/platform/deburn3.manifest`).

## XCU at run time (xcu1, 2026-12-04)

**The build carries no value taken from the game.** Until xcu1, tools/portxcu.py evaluated the XBE's 13,958 `.CRT$XCU`
initialisers at build time and `build/port/data/portdata_xcu.cpp` (16,433 `{addr, value, size}` entries) was compiled
into `deburn3.exe` and `deburn3.wasm`. Now `port/platform/xcueval.cpp` (header `port/include/port/xcueval.h`) decodes and
evaluates them at start-up from the `default.xbe` bytes xbedata.cpp already loads (disc image, folder or `$B3_XBE`).

- **Where.** `LoadXbeBytes` calls `PortXcuEvaluate(file image)` right after the section copy (the identity image holds
  data only, and the pointer redirection that follows rewrites values the initialisers read, so the evaluator reads the
  file image through its own byte overlay, as portxcu.py's `Machine` did). `xcu.cpp`'s `PortXcuReplay` (step 4, unchanged
  order: writes in table order, constructors at their markers) now iterates `PortXcuResult()` instead of
  `g_portXcuWrites[]`.
- **Evaluator.** A small x86 decoder + interpreter in portable C++ (no inline asm, no exceptions, no SSE intrinsics):
  ModRM/SIB addressing, `mov` (8/16/32 bit, moffs, imm, `66` prefix), `lea`, push/pop, `leave`, add/or/and/sub/xor
  to a register (the aligned prologue's `and esp,-8`, `sub esp,N`), movss/movaps/movups, add/sub/mul/div/min/max/sqrt
  ss, add/sub/mul/div ps, and/andn/or/xor ps, shufps, cvtsi2ss. 205 distinct instruction shapes occur in the table
  (not 72: the 72 in earlier notes counted the float-initialiser forms). A dry decode pass finds the constructors (the
  first `call`/`jmp`/`ff /2-/5` before a `ret`); the 8 become size-0 markers; for 0x26AED0 (g_screenMgr) the
  vtable-store run of the constructor 0x63B80 is decoded from the XBE's code too (`mov [eax+d],imm|reg` with the
  registers set by `mov reg,imm`). An unknown instruction is reported and the initialiser left out (0 on the USA XBE).
- **Float exactness.** One float operation per statement through a `volatile float` (single-precision SSE scalar code
  from `/arch:AVX` on x86, f32 ops on wasm), the second operand rule of min/max, `sqrt` through a double (correctly
  rounded to single). The table holds no NaN or infinity (checked), so wasm's NaN non-determinism cannot matter.
- **Equivalence.** `B3_XCU_DUMP=<file>` writes the runtime result as `{addr, value, size}` dwords; `B3_XCU_CHECK=<file>`
  compares with a reference and exits 0/1 (before the game starts). `python tools/portxcu.py` (the old evaluator, kept as
  the reference; now writes only `build/xcu_ref/`: `portdata_xcu.cpp` for tools/portdatacheck.py and `xcu_ref.bin`) and
  `python tools/portxcu.py --check-against <dump>`. Result on the USA XBE (SHA-1 2b25b18c...): **16,433 runtime entries,
  16,433 reference entries, 0 differences**, both ways (C++ against the .bin, and the python comparing the dump).
  `B3_XCU_VTABLES=0` still disables the vtable stores (A/B).
- **Cost.** 12-13 ms for the whole table in the native exe (the log line `.CRT$XCU evaluated at start-up (12.0 ms)`), (the
  same log line in the web build prints 0.0 ms: browsers' coarse clock). The old replay-only start-up skipped this but
  compiled 550 KB of table source.
- **Build.** `portbuild.py --data` no longer runs portxcu.py and deletes a stale `build/port/data/portdata_xcu.cpp`
  (webbuild.py globs that folder: a left-over file would be linked). tools/portdatacheck.py reads the reference from
  build/xcu_ref/ (it runs portxcu.py itself when missing).
- **What the build still carries from the XBE, audit of build/port/data.** Only addresses, names, sizes and kinds:
  `portdata_relocs.cpp` (22,250 reloc site addresses from config/port_pointers.csv), `portcode.asm` / `portcode_alt.cpp`
  (va, port symbol, kind; names), `porttraps.cpp` (symbol names), `portdata_abs.asm` (`name EQU address`), `standin_*.cpp` /
  `native_*.cpp` (declarations, `PortDataEntry {&var, va, size}`; no initialisers taken from the game),
  `g_portCodeLeaves` (va, size). No game-derived value is in any of them. Still address-level knowledge: the table range
  0x3B2390..0x3BFDB0 and the 8 constructor initialiser addresses in xcueval.cpp / xcu.cpp (`kTableLo/Hi`, `kVtableCtors`,
  `Construct`'s switch). The table bounds could be read from the XBE's CRT marker symbols, but they carry no game value.
- **Checks.** Windows `deburn3_xcu1.exe` (`B3_PORT_EXE=deburn3_xcu1.exe python tools/portbuild.py --link --data`):
  `porttest run --full --against baseline`: 13/13 PASS, 109 EXACT (as before). Web (Node, `B3_WEB_OUT=build/web_xcu1`):
  13/13 run, 5 EXACT, race state identical until t = 16.0 s (first differing sample race_hud t16.000: the wb4 / wb8 / wb9
  parity, 15.7 s). Browser link (`--browser --link --site build/web_xcu1/site`) boots in headless Chrome (tools/webbrowser_test.py, 30 s)
  and presents frames at 60 fps with `.CRT$XCU ... 13950 evaluated, 0 unknown`.

## Pixel shader constants belong to the shader: the mirror windscreens (2026-12-25)

- **Symptom.** From c4fb5e284 on 26 test shots failed: the cars had no window glass and no lamp covers. Before that commit the
  glass was a nearly opaque mirror, which the port's own baseline had recorded as right. Both were wrong.
- **Cause.** port/xd3d kept the registers of `SetPixelShaderConstant` across `SetPixelShader`. The car glass (definition
  0x3E8378, bound by DrawPart 0x31AB0) maps combiner stage 0 to register 5, which the game never sets for it. The register
  still held RenderBloom's c5 (0x3E520: x = y = z = 0.18, w never written), so the glass alpha was RenderBloom's stack
  leftover: 0.992 by luck, 2.6e-38 once a caller's frame grew by 4 bytes.
- **The original.** `D3DDevice_SetPixelShader` 0x34E790 pushes the definition's PSConstant0 / 1 and the final combiner's constants
  on every call; the glass gets its own 0x4DE5B2E5 (alpha 0.30). `D3DDevice_SetPixelShaderConstant` 0x34E9A0 clamps to 0..1, rounds
  to an 8-bit colour and writes the stages of the CURRENT shader whose mapping nibble equals the register, 8..15 too (the car body
  uses 0xD, 0xE, 0xF; the port ignored those). port/xd3d/state.cpp does the same now.
- **Result.** `porttest run --full --against both`: 0 FAIL against the original, 18 of 62 shots closer (mean mad 8.30 -> 7.91), one
  0.15 further. The port's baseline had to be recorded again.
- **How it was found.** Zero-filling locals per file pointed at nothing; `B3_DRAWLOG=<frame>` of a good and a bad build side by side
  did it in one step (`porttest --env B3_DRAWLOG=9877`; the caller's own B3_ variables are dropped by porttest).

## RenderWare from the original source (rwp1, 2026-12-29)

The PC version compiles the graphics half of `src/renderware/` (67 C files: src, world, driver, os) as it is; `port/rw/*.cpp`, our own
rewrite of about 110 functions, is gone. The audio half followed: next section.

- **Compiling** (`tools/portbuild.py`): `renderware_units()`, `C_FLAGS`; `renderware_text()` makes two changes to the copy in
  `build/port/xsrc/`: an uninitialised global with a `// GLOBAL:` address becomes `extern` and is bound to that address
  (portdata.py), since the game's code uses it under names of its own; a static function whose address stands in the XBE's data gets
  the name `<file>__<name>`, which portcode.py binds. Everything else (tables with values, statics) is the C file's own storage.
- **Overrides** (`port/src/renderware/src/plcore/`, each the original with one function replaced): `bafsys.c` files through the game
  folder or disc image; `baerr.c` errors also go to the log; `bamemory.c` memory on 16-byte borders and zero-filled.
- **16-byte borders matter:** `_rwMatrixMultiply` 0x1E0650 and `RwV3dTransformPoint` 0x1DBBD0 read matrices with `movaps`, and with
  the free lists off every frame is a malloc of its own. The PC's malloc gives 8.
- **`port/rw/names.cpp`:** the game's other names for RenderWare functions, the functions that the console's linker folded away
  (`// EXTERN:` in src/renderware), and the hook of the interpolated frames after the Swap.
- **`port/xd3d`** got what the driver calls beyond our old rewrite: CopyRects (memory only), the locks of vertex buffers, palettes and
  cube textures, the viewport's offset and scale, SetLight / SetMaterial (values kept, no lighting).
- **No-asm build:** C forms of the matrix product, the point transform and two vertex copies in `tools/portnoasm.py`; the first two are
  equal bit for bit over 75,000 samples each.
- **Result:** every picture of the 13 test scenes is byte-equal to the build before.

## RenderWare Audio from the original source (rwp3, 2026-12-29)

The 67 C files of `src/renderware/audio/` run in the PC version. Distance, pan, Doppler, levels, loops, the 24 shared voices, sound banks
and streams are the original's code. Ours is what lies below: Xbox DirectSound (`port/include/dsound.h`, `port/audio/dsbuffer.cpp`) on
the mixer. `port/rw/audio`, `port/audio/headless.cpp` and RenderWare's leaves in `port/xbeleaves` are gone.

- **The buffer layer** follows the DSOUND section of the game; each rule in dsbuffer.cpp has its address: attenuation in 1/64 dB with
  12 bits (0x2FA7A5), pitch in 1/4096 octave (0x2F424C), headroom 602 / 0 mB (0x2F68B9), play and loop regions, the position after
  Stop and after the natural end (0x2FC5F5, 0x2FC1B1), FXIN buffers (0x2FEF78). A buffer plays from the live wave memory (`paudio::Region`),
  as on the console, where RenderWare streams overwrite a ring while it plays. Not there, with a message if ever asked for: 3D
  buffers, submix buffers, ADPCM. The game asks for none.
- **Overrides** (`port/src/`): `renderware/audio/xbox/rwavoice.c` (the original plus a call that tells the mixer which volume dial a
  sound belongs to and feeds the voice log), `renderware/audio/core/rwatimer.c` (rdtsc replaced by the game's clock at 733 MHz),
  `cg1/audio/audioengine.cpp` (a local structure 4 bytes too small for what RenderWare writes into it; harmless on the console).
- **`$B3_AUDIO_VOICELOG=<file>`**: one line per buffer and frame in which something changed: rate, pitch, volume, headroom, bins with
  their dB, play and loop region, starts and stops, and for positioned sounds place, velocity, distance level. The old `B3_AUDIO3D`,
  `B3_AUDIO3DLOG`, `B3_AUDIOPOOL` are gone.
- **Loading takes more frames, as on the console.** RenderWare reads a sound bank in pieces of 0x10000 bytes, one per frame
  (`_rwaWaveDictReadData` 0x1F6CA0); our old code read the whole file at once. `Fe.awd` (3.1 MB) takes 51 frames more, the start of
  the game 85 more. The race of a scene is the same step for step where the scene pins `g_feRandom` 0x4D1FD8; where it does not
  (`world_tour`), that generator has moved on by the extra frames and picks other rival cars.
- **Imitations:** the reverb and the engine filter (the DSP programs are not readable) and the hardware's resampling (linear here).
- **Null output in scripted runs** (`B3_AUDIO_NULLSYNC`): from the fifth DirectSoundDoWork within one frame each call moves the mixer 256
  samples on, or loops that wait for a sound would hang.

## Direct3D 11 (2027-01-01)

`port/gfx/d3d11/d3d11_backend.cpp`, a second native backend for graphics cards without a Vulkan 1.3 driver. It needs feature level 11_0.

- **Choice** (`gfx::Init`): `--renderer vulkan|d3d11|headless` (also `--renderer=NAME`), else `B3_GFX`, else the setting `[video] renderer`:
  0 Auto (Vulkan, then Direct3D 11), 1 Vulkan, 2 Direct3D 11. When the setting's renderer does not start the other one is tried, or nobody
  could change it back; one from the command line or `B3_GFX` that does not start runs headless. `B3_GFX_FAIL=<name>` (a test aid) makes
  one fail.
- **PC SETTINGS > DISPLAY > RENDERER** is read at start-up only. Confirming another renderer than the one that runs opens the game's message
  box (`MSGBOX_CUSTOM`), RESTART NOW / LATER (B = LATER; from the pause menu the cursor starts on LATER). `PortRestartGame`
  (port/platform/crash.cpp) starts the same exe without `--renderer`, `B3_GFX` and `B3_TESTSCRIPT` and ends this run. The widget has 9 rows,
  so PERFORMANCE OVERLAY is on the GRAPHICS page. Scene: `pc_renderer`.
- **Nothing to ship:** d3d11.dll, dxgi.dll and d3dcompiler_47.dll belong to Windows. They are loaded at run time, not linked, so that
  start-up maps the Xbox memory ranges first.
- **Shaders:** the generators' HLSL, compiled by FXC (`CompileFxc`, cached as `<hash>.dxbc`) after `AdaptHlsl` removes the `[[vk::..]]`
  attributes and negates clip-space y at the last `return o;` of a vertex shader: a new vertex shader must end that way. Strict IEEE
  mode, or FXC drops the `isinf` / `isnan` tests. There is no prewarm: a scene's first visit compiles its shaders (Road Rage from an
  empty cache: 56 in 415 ms, DXC 53 in 476 ms), later runs read them.
- **What Direct3D does not have** and what stands in for it is listed at the top of the file: scaled-integer and 3-component vertex formats
  (shader variants), triangle fans, clears of a rectangle, a depth buffer of another size than the colour target, small BC textures.
- **The post chain** (anti-aliasing, sharpening, overlay) is `port/gfx/postchain.cpp`, shared with Vulkan, whose 65 test pictures and 18
  with the options on are equal bit for bit to those from before the move.
- **Checked** (RX 9060 XT, `porttest.py run --full --gfx d3d11`): 13 of 13 scenes, 96 pictures against Vulkan's: the menus are equal, in
  races at most 0.17 % of the pixels differ by more than 16 of 255. Also FXAA, SSAA 4x, sharpening, Widescreen Fill, 2x scale and window
  resizes. Road Rage, median of the last 1,500 frames: 2.53 ms, Vulkan 2.24 ms. Not tried: Intel and NVIDIA cards, a real level 11_0 card.
- `B3_D3D_DEBUG=1` turns the debug layer on (Windows' optional feature "Graphics Tools") and writes its messages to the log.

## The PAL release (2027-01-01)

The port plays the European disc too ("(Europe) (En,Es,Nl,Sv)", `default.xbe` SHA-1 `8b898f43583179aca4058187be9afa4580ccb508`), from
that disc alone. `PortIsPal()` (`port/include/port/region.h`) is true once its SHA-1 has been seen; the code is the same exe's.

**How close the two are.** The disc has the USA release's files and, in place of `globalus.bin` / `headus.bin`, `globalen`, `du`, `sp`,
`sw` and `heden` .. `headsw`; also Dutch, Spanish and Swedish films and a Spanish DJ (`s_dj*.xwb`). 711 files are equal. Of the code, 96 % of the
22,291 pieces between alignment gaps are the same but for addresses. Compared by what they use (constants, data, calls, members), the rest is
numbers one higher, members of the screen manager some bytes further on, the compiler's order, and the list below. Nothing in the driving, the AI,
the traffic or the crashes differs: 13 scenes played from both discs had equal states at every step.

**Loading** (`port/platform/palxbe.cpp`). The code finds data at the USA release's addresses. `palmap.inc` (made by `tools/palmap.py` from both
executables; addresses only) says where PAL has each object: 31 ranges with their distance (0x3A0 to 0x3D0), the class tables, which are in another
order, and the numbers that are one higher. The PAL sections are copied to the USA places, pointers are moved, code pointers get the USA function's
address (`g_portRelocCode`, `tools/portdata.py`), and the start-up calculations are evaluated from the PAL file and their addresses moved. Where the
distance becomes smaller two ranges overlap in PAL: the one that starts last counts.

**Text numbers.** PAL has one text more, 0xB22 "DISCONNECT", so all later ones are one higher. In memory they keep the USA numbers:
`PortRegionFixRead` moves that text to the end of the table when a text bank is read. Likewise the message box's answers and kinds (PAL has the answer
DISCONNECT = 4 and the kind CANCEL / DISCONNECT = 7; no use of it has been found, the port does not have it).

**What PAL does differently**, each only with that disc:

| PAL | What | Port |
|---|---|---|
| 0x6C410 | START on the title opens the language screen, once per start | `port/src/frontend/flow/title.cpp` |
| 0x77720, 0x77940, 0xCC420, 0xCD3E0, 0xCD030 | the language screen: four flags (GB, Dutch, Spanish, Swedish). The USA code has three rows, shows the wrong flags and does nothing for Swedish | `port/src/frontend/screens/languageselect.cpp` |
| 0x17470 | starts in British English. PAL starts in Spanish on a Spanish console; the port's console is English | `port/src/game/gameobj.cpp`, `PortRegionFile` |
| 0x174C0 | number separators: 105 405 in Swedish, 105.405 in Dutch and Spanish | `port/src/game/gameobj.cpp` |
| 0x2F750 | the first loading screen says LOADING / LADEN / CARGANDO / LADDAR | `port/src/render/viewsetup.cpp` |
| 0x17AA60 | the decimal point of a time in a crash message | `port/src/fx/crashrecorder.cpp` |

Speeds and distances follow the language as the game always did: miles in English, kilometres in the others. The port's own texts (PC SETTINGS, the
LOCAL / ONLINE choice) are English only. The console stays an NTSC one: PAL's 50 Hz is not imitated, the game runs at 60 as with the USA disc.

**Checked** (64-bit, Vulkan): 14 scenes spread over the four languages; before the language screen was added, 13 scenes step by step against the USA
disc; the game's memory at the title, where only times, pointers, the values of the list above, two columns of the online rankings (0x3EB0D4, 0x3EB0F4)
and code addresses of library parts that the port does not use differ. The 32-bit build: the menus in Dutch, split screen in Swedish. With the USA disc nothing changed:
5 scenes and 202 pictures equal to the build before. Not tried: online play with a PAL disc.

