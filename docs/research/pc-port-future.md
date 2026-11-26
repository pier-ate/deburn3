# deburn3: future plans (not started)

Ideas for the PC port that are planned but not under way. When work starts on one, move it to pc-port.md.

## Other platforms

### The constraint: the port is a 32-bit x86 program

- The game code keeps 4-byte pointers inside its structures and keeps its data image at the Xbox's own addresses
  (the `.xbox` section, 0x2CC000-0x76C000). A 64-bit build would mean rewriting every pointer field in src/.
- src/ has hand-written x86 assembly in 48 files (195 lines; e.g. SpawnDebrisPiece's clamp) and SSE intrinsics in
  about 100 files. The asm has proven-identical C replacements in the port's no-asm configuration (agent 40,
  pc-port.md "No-asm build"); the SSE intrinsics remain (434 TUs include xmmintrin.h).
- No XBE code runs any more (agent 39): the 134 small leaf functions the data points at have C versions in
  port/xbeleaves (pc-port.md "XBE leaves in C"); the two RenderWare timer hooks use `__rdtsc`, which another CPU
  must replace with its own counter.
- Only about 20 of the ~135 port files use Win32 directly: file I/O, waitable timers, VirtualAlloc, the crash
  handler.
- tools/portbuild.py, portcode.py, portxcu.py and portdata.py rely on MSVC specifics: map-file mangled names,
  `.CRT$XCU` initialisers and `/alternatename`.

### Linux / Steam Deck

1. **Proton / Wine (cheapest):** deburn3.exe is a plain 32-bit Windows program using Vulkan and SDL3. Test it,
   fix Wine quirks, package it. About days of work, but it needs a Linux machine or a Deck to test on.
2. **Native i686 Linux (weeks):**
   - build with clang `-m32 -fms-extensions -fasm-blocks` (portbuild already has a clang-cl path);
   - POSIX versions of the ~20 Win32 port files (mmap MAP_FIXED for the Xbox range, clock_gettime, pthreads,
     signals for the crash report);
   - ELF equivalents for the build tools' MSVC-specific steps (linker scripts or --defsym, init_array);
   - 32-bit SDL3, Vulkan loader and FFmpeg (the Steam runtime still ships i386).
3. Package as an AppImage or Flatpak.

### macOS (hard)

macOS has run no 32-bit processes since Catalina, and Apple Silicon is ARM64.

- **CrossOver / Wine with Rosetta 2 (quick to try):** wow64 runs 32-bit Windows programs, with MoltenVK for
  Vulkan. Performance and compatibility unknown.
- **Native through WebAssembly:** compile src/ for **wasm32**, which keeps pointers at 32 bits on any CPU, then
  turn it into native C ahead of time with **wasm2c**. That gives ARM64 Mac, Linux, and possibly one build route
  for every platform. It needs:
  - C replacements for the inline assembly, as port overrides, so src/ stays unchanged (the XBE leaf functions are
    done: port/xbeleaves);
  - SSE intrinsics mapped to WebAssembly SIMD;
  - the data image at fixed addresses in linear memory.

  Probably somewhat slower than native, which is fine for this game: it reaches 540 fps uncapped natively.
  (takedawn, a static recomp of the same game, reaches Mac by recompiling the binary and emulating the Xbox's
  memory instead.)

### In a browser

This follows from a wasm32 build:

- **Graphics:** a WebGPU backend behind port/gfx/gfx.h. The shaders, currently HLSL compiled to SPIR-V by dxc,
  become WGSL via Tint or naga compiled to wasm.
- **Game loop:** the game, with its own blocking loop, runs in a Web Worker drawing to an OffscreenCanvas.
  WebAssembly threads cover the disc I/O and audio threads; they need SharedArrayBuffer, so the page must be
  served with COOP/COEP headers. SDL3's Emscripten backend handles input (Gamepad API) and audio (Web Audio).
- **Game data:** the user supplies their own ISO or extracted folder through the browser's file APIs; no game data
  is hosted. Saves and settings go in OPFS or IndexedDB.
- **Movies:** FFmpeg's decoders compile to wasm (LGPL).
- **Distribution:** the page would contain our compiled decompilation, which raises the same legal questions as
  publishing the decompilation itself.

### Suggested order

1. A wasm32 feasibility study: a handful of src/ files plus the platform layer, and a list of blockers.
2. Replace the inline assembly with C (the XBE leaf functions are done, agent 39; the inline asm too, agent 40:
   `portbuild.py --noasm`, pc-port.md "No-asm build", with the non-x86 to-do list from clang: SSE intrinsics,
   windows.h through xtl.h, the 32-bit layout, DAZ / FTZ). This helps the Mac, ARM and browser routes alike.
3. A full wasm32 build run natively through wasm2c (the Mac build).
4. The browser shell: the WebGPU backend, the Worker and OffscreenCanvas, loading the user's disc.
5. Linux: try Proton first; a native i686 build only if that is not good enough.

## Features from takedawn not taken up yet

Ideas only; takedawn is MIT-licensed, but nothing is copied from it.

- **Your own music:** a folder of MP3 / FLAC / Ogg / WAV files shown in the EA GAMES TRAX menu, loudness-matched.
- **Button prompts and controls:** PlayStation, Nintendo or neutral prompt icons; the PS2 driving layout.
- **Gamepad button remapping:** declined for now (user, 2026-11-25).
- **Saves:** history with restore, atomic writes, import of Xbox and PS2 saves.
- **5.1 surround** with per-group speaker mixing.
- **HDR output.**
- **Mods:** texture packs and a mods folder.
- **Graphics extras:** upscaled films, menu art and textures; SMAA.
- **Gameplay and HUD:** the rival marker shown farther away; a smooth score board.
- **Online play** through a lobby server (the port currently has an offline lobby that never connects).
