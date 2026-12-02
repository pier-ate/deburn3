# wb1: the whole game in wasm32, headless under Node.js (2026-12-02)

Browser step 1 (pc-port-future.md "In a browser"). Details, decisions and evidence: pc-port-web.md "The whole game in
wasm32, headless under Node.js (wb1)".

## Result

- **Milestone partly reached.** The whole game builds for wasm32 (`python tools/webbuild.py --jobs 14 --link`) and runs
  headless under Node.js 24 through porttest (`--exe build/web/deburn3.js --gfx headless`).
- **Parity vs the native baseline** (`porttest run --full --against baseline`, headless, so only state compares):
  boot, driver_details, pc_settings_fe, mp_menu **EXACT**; race, road_rage, split run to the end but their race state
  differs from the first race sample; crash, world_tour, grand_prix, eliminator, face_off fail a script wait after
  the race (the outcome differs); burning_lap stops with an out-of-bounds access in FeTextRectsA (not investigated).
- **Speed**: race scene headless, alone: Node 27.9 s / 14,246 frames (511 fps, start-up included), native 23.9 s /
  14,249 frames (596 fps): ~86 %.
- **Native unchanged**: `B3_PORT_EXE=deburn3_wb1.exe python tools/portbuild.py --link --data`, then
  `porttest run --full --against baseline --exe build/port/deburn3_wb1.exe`: 13/13 PASS, 109 EXACT.

## Files

New:
- tools/webbuild.py (compile + link driver), tools/webdata.py (link step: Xbox-range labels, code table, vtables,
  signature adapters, data traps), tools/wasmobj.py (wasm object symbol-table reader), tools/weblayout.py (MSVC vs
  Itanium layout check), tools/webparamaddr.py (parameter-address overlays).
- port/web/include/: windows.h, winsock2.h, ws2tcpip.h, mmsystem.h, intrin.h, mmintrin.h, delayimp.h, msvccrt.h,
  webprelude.h, port/contiguous.h.
- port/web/platform/: win32.cpp, crt.cpp, winsock.cpp, nullnet.cpp, contiguous.cpp, webmain.cpp, srcaliases.cpp,
  leafcheck.cpp; port/web/gfx/nogpu.cpp; port/web/online/webonline.cpp, eaaliases.cpp; port/web/shell/node_env.js.
Changed (Windows behaviour unchanged; guarded with `__EMSCRIPTEN__` where web-only):
- port/include/port/xbedata.h, port/platform/xbedata.cpp (b3pd section, constructor(101), the range check),
  port/platform/gamefolder.cpp, port/audio/mixer.cpp, port/audio/wma.cpp, port/platform/xmv.cpp,
  port/online/eagaps.cpp, port/online/xonline.cpp, port/src/cg1/fs/filedevice.cpp (PortVirtualClock at file scope).
- tools/porttest.py (`port_command`: `.js` exes run under Node, B3_* paths made drive-relative).
- docs/research/pc-port-web.md (section appended), docs/README.md (row), PROGRESS.md (entry).
Nothing in src/ or include/ was edited; their web-only changes are build-copy substitutions (WEB_SUBST / WEB_LAYOUT in
tools/webbuild.py).

## Found (worth knowing outside the web build)

- Classes whose layout depends on MSVC rules: tail padding (8) and the 16-aligned vfptr (CB3AICar, CB3PlayerCar,
  C_vt_003A93D0). Any non-MSVC compiler of src/ needs the WEB_LAYOUT fixes (tools/weblayout.py finds them).
- src/ code that relies on x86's stack argument layout: CB3OnScreenKeyboardComponent::Func_CF2E0 (`(CFeIdPair *)&type`)
  and FormatBankText (`&out + 1`).
- CBootTask's member-object virtual calls (`m_sub.Slot0()`) only work because MSVC does not devirtualise them.
- port/src/cg1/fs/filedevice.cpp's block-scope `bool PortVirtualClock();` inside an anonymous namespace declared a
  function of that namespace (MSVC accepted it).
- A PORT_XBE_DATA entry exists in the generated data (g_boostCfgPath) — the "1 port-side globals filled".

## Open

1. Race-state parity: g_graphicsManager+0x62C / +0x64C differ from frame 3 (CB3Game::Init); writer not found. Then
   DAZ / FTZ: wasm keeps denormals (seen at the race start in the effects records); exact parity needs FTZ emulation
   (a pass flushing every f32 / f32x4 result) or proof that the denormals do not matter after the first fix.
2. g_loadQueue entries hold the XBE vtable 0x3AD3AC natively and 0 here; g_netComms+0x83CC (a socket figure).
3. burning_lap: out-of-bounds access in FeTextRectsA (wasm traps where x86 read stale memory).
4. Argument evaluation order: clang evaluates call arguments left to right on wasm (Itanium ABI); MSVC right to left.
   Calls whose arguments have side effects on each other (RNG draws, shared static buffers) differ. Not observed yet,
   not ruled out; no clang switch exists for non-MS targets.
5. The browser itself (pc-port-web.md "Next: the browser").
6. WebGPU sources (port/gfx/webgpu) are left out unless `--webgpu`.

## Scratch tools (build/web/, not committed)

runweb.py (a scene's environment, any exe, extra B3_* settings), mkscript.py (a scene script with `dump`s after
marks), dumpcmp.py (two game-data dumps compared, pointers masked), peek.py, vdbentry.py, cmpcode.py (native vs web
code tables).
