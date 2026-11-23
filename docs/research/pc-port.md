# PC port: plan and census

Plan for PLAN.md Phase 6: a native PC build from the matched source. Started 2026-11-23. The matching
build stays the reference; port code sits behind configuration and never changes the XBE build.

## Decisions (2026-11-23)

| Question | Decision | Why |
|---|---|---|
| When to start | Now, in parallel with matching | The platform layer does not depend on match status. Switching the main effort waits for 100% decompiled coverage plus an all-C build that passes the xemu race smoke. |
| Graphics API | Cross-platform: an internal backend interface, **Vulkan** first, D3D12 later | Vulkan runs natively on Windows too; the work is the Xbox-D3D translation layer, which is the same for both backends |
| Shader language | **HLSL**, compiled with DXC to SPIR-V (Vulkan) and DXIL (D3D12) | One translator output for both backends |
| Platform layer | **SDL3** (window, input, audio output, files, threads) | Portable from day one |
| Pointer size | **32-bit x86 Windows first**; 64-bit later | Asset loaders read files in place and turn stored 32-bit offsets into pointers (`FixupInline` in `src/render/graphicsmgr.cpp`, the `.bgv` / `streamed.dat` tables). 64-bit needs separate on-disk and in-memory types; it is the real gate for Linux and macOS, not the graphics API. |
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
through `D3DDevice_BeginPush` (`render_020.cpp`), immediate-mode `SetVertexData*` / `Begin` / `End`.

### Assets

| Files | Count | What | Port work |
|---|---|---|---|
| `.bgv`, `.btv`, `streamed.dat`, `.bgd` | 67 + 40 + 36, one `streamed.dat` per track variant | Criterion's own vehicle, traffic, track-stream and game-data formats; GPU resources loaded in place and registered (`D3DResource_Register`) | Unswizzle textures, convert vertex formats at load; 32-bit pointer fix-ups |
| `.txd` | 2 (`Frontend.txd`, `Global.txd`) | RenderWare texture dictionaries (Xbox platform) | Xbox texture native reader |
| `.RWS`, `.awd`, `.hwd`, `.lwd` | 111 + 40 + 67 + 67 | RenderWare Audio streams and wave dictionaries | Xbox ADPCM decode |
| `.xwb` | 33 | XACT wave banks (DJ voice, EA Trax) | XACT bank reader |
| `.xmv` | 109 | XMV video | Decoder (WMV-family) or pre-converted video |
| `dsstdfx.bin` | 1 | Xbox audio DSP effects image | Reimplement the effects used (reverb) |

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
2. The port build target: compile `src/` for Win32 with shim headers; count compile errors and missing symbols per
   subsystem (the port's own progress number).
3. A window that clears the screen through `port/xd3d` on Vulkan, driven by the real `CGraphicsManager` start-up.
4. The front-end loads `Frontend.txd` and draws the 2D layer.
