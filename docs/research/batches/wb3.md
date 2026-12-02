# wb3: WebGPU backend for gfx.h (browser build)

Date 2026-12-02. Part of the browser effort (pc-port-web.md); wb1 builds the game for wasm32, wb2 wrote the WGSL emitters.

## Done

- `port/gfx/webgpu/`: `wgpu_backend.cpp` (game-thread half: gfx.h calls -> shared command ring, handle allocation, texture
  size mirror, pacing, read-backs), `wgpu_exec.cpp` (render-thread half: adapter / device / surface, resources, passes,
  pipelines, post chain, present, queries), `wgpu_protocol.h`, `wgpu_wgsl.h` (post / overlay / blit / clear WGSL),
  `wgpu_bc.h` (BC1-3 -> BGRA8 CPU decode), `test/` (standalone test: `run_test.py`, `wgpu_test.cpp`, `wgpu_test.html`).
- Why two threads and what the page must provide: pc-port-web.md "WebGPU backend" (canvas transferred to a render
  pthread, `requestAnimationFrame` frames, no Asyncify, `Module._b3_wgpu_set_output_size`, COOP/COEP, link flags).
- gfx.h, additive only: `enum ShaderLang { LANG_HLSL, LANG_WGSL }`, `ShaderLang ShaderLanguage()`, `Backend::shaderLang`
  (trailing, zero = HLSL, so existing tables are unchanged), `extern const Backend kWebGpuBackend`. gfx.cpp: backend
  selection `#ifdef B3_WEBGPU` -> `kWebGpuBackend`, `ShaderLanguage()`, the `B3_SHADERLOG` file extension.
- xd3d: `shadergen.cpp` `CreateShaderFor(...)` at its four creation sites hands the backend the WGSL of the same key when
  `ShaderLanguage() == LANG_WGSL`. The HLSL path is unchanged.
- `tools/portbuild.py`: `port_sources()` skips `web/` and `gfx/webgpu/` (the Windows build compiled them and failed; the
  `web/` part is wb1's files: without it the Windows exe failed to link on their duplicate symbols).

## Verified

- emcc (7.0.1, `--use-port=emdawnwebgpu`): backend, executor, test, `gfx.cpp` (`-DB3_WEBGPU`) compile and link for wasm32 with
  `-Wall -Wextra` clean; `shadergen.cpp` and `gfx.cpp` syntax-check with webbuild's flags.
- `python port/gfx/webgpu/test/run_test.py` in headless Chrome (desktop GPU): ALL PASS, 44 checks (native BC and `--nobc`),
  72 / 72 corpus shaders create pipelines with no browser validation error, post chain (FXAA + CAS + overlay) and 2x2
  supersampling (RescaleTargets) work. Found and fixed by it: a depth sampled-view validation error, the u32 vertex-register
  type mismatch.
- Windows: `B3_PORT_EXE=deburn3_wb3.exe python tools/portbuild.py --link --data`, then `python tools/porttest.py run --full
  --against baseline --exe build/port/deburn3_wb3.exe`: 13 / 13 PASS, 109 EXACT. `build/port/deburn3.exe` not touched.

## Not done / open

See pc-port-web.md "WebGPU backend" -> Open: the game itself is not run on it; no Firefox / Safari / software-adapter run;
sync pipeline creation (hitches); no lod bias / border colours; occlusion results are booleans in practice.
`port/web/gfx/nogpu.cpp` is superseded (link `port/gfx/webgpu/*.cpp` and compile `gfx.cpp` with `-DB3_WEBGPU`).
