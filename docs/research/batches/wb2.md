# Batch wb2: WGSL emitter for the browser build

Goal: the port's runtime-generated HLSL shaders (`port/xd3d/shadergen.cpp`) as WGSL for a future WebGPU backend,
validated over every shader the game generates.

## Done

- `port/xd3d/shadergen_wgsl.cpp` (new): `XVertexProgramWgsl`, `XFFVertexWgsl`, `XFFPixelWgsl`, `XCombinerWgsl` (+
  `XWgslOptions`, `XWgslDump`, `XWgslDumpEnabled`, fuzz generator), declared in `port/xd3d/xd3d.h`. Mirrors the HLSL
  emitters statement for statement; same constant layout, locations and varyings.
- `port/xd3d/shadergen.cpp`: four 2-line hooks (`if (XWgslDumpEnabled()) XWgslDump(..)`); HLSL byte-identical (72 of 72
  corpus hashes already existed as `.spv` in `build/port/cache_seed` from 2026-11-27). `shadercache.cpp` and
  `vk_backend.cpp` untouched.
- Dump: `B3_WGSL_DUMP=<dir>` writes `<hash>.<vs|ps>.hlsl/.wgsl`; `B3_WGSL_FUZZ=<dir>` writes random-key WGSL.
  `tools/porttest.py` now lets `B3_WGSL_*` through its env scrub (one line).
- `tools/wgslcheck.py` + `tools/wgslcheck.mjs`: validation with Dawn's Tint (npm `webgpu`, installed in
  `D:/Tools/wgslcheck`), module + render-pipeline check against the binding contract, HLSL/WGSL structural pairing,
  chunked (the node binding segfaults after ~3 500 modules).
- `docs/research/pc-port-web.md` (created): "Shaders: WGSL" with the binding contract, y-flip / viewport notes for the
  WebGPU backend, the HLSL-vs-WGSL trap table, how to re-run.

## Results

- Corpus (porttest `--full`, 13 scenes): 72 shaders (23 vertex programs, 3 FF vertex, 14 FF pixel, 32 combiners):
  72/72 valid (module and pipeline), 72/72 structurally identical to their HLSL. Suite with `deburn3_wb2.exe`: 13/13
  PASS (109 EXACT).
- Fuzz: 6 020 shaders (random microcode, FF keys, texture stages, combiner definitions): 6 020/6 020 valid with
  pipelines. The one bug it found (final combiner self-reference to `prodef` / `sumv1r0`) is fixed.

## Contract in one paragraph

Group 0: 0 VSC uniform (vertex, 3 520 B), 1 PSC uniform (fragment, 544 B), 2..5 `texture_2d<f32>` / `texture_cube<f32>`
(cube from the shader text -> a pipeline layout per cube mask), 6..9 filtering samplers; vertex inputs `@location(i)` =
Xbox register i (`vec4f`, `u32` for NORMPACKED3); entry points `main`; the vertex shaders flip clip y themselves so the
backend uses the Vulkan viewport / scissor / front-face unchanged; always bind full-size uniform structs; <= 8 vertex
buffers (arrayStride 0 works for the constant-attribute stream); triangle fans need an index rewrite.

## Open items

- The WebGPU backend itself (and a `gfx` entry that takes WGSL, or the keys, instead of HLSL).
- WGSL for the backend's own post chain / overlay shaders (`vk_backend.cpp` kPost*, kOverlay*).
- Numeric equivalence is not tested (structure only): compare first frames against the Vulkan port.
- Tint accepts `discard` before `textureSample` today; if a browser rejects it, hoist every sample above the first
  discard (all samples are unconditional).
- The Node `webgpu` package needs a GPU / software adapter; `build/wgsl_corpus` and `build/wgsl_fuzz` are regenerated
  by the commands in the doc (not committed).
- Built with `B3_PORT_EXE=deburn3_wb2.exe python tools/portbuild.py --link --data` (build/port/deburn3_wb2.exe; the
  main exe was not touched). Nothing committed.
