# PC port in a browser (WebAssembly + WebGPU)

Working notes for the browser build (batches wb1, wb2, ..). Sections are appended by the batch that learned them; read
the whole file before adding one. Background and the open legal / architecture questions: `pc-port-future.md` "In a
browser".

## Shaders: WGSL

Status (wb2, 2026-12-02): `port/xd3d/shadergen_wgsl.cpp` emits WGSL for all four shader kinds the game generates. The
72 shaders of the porttest suite (`--full`, 13 scenes) and 6 020 fuzzed ones all pass Dawn's Tint, including a render
pipeline per shader against the binding contract below. (The WebGPU backend, `port/gfx/webgpu`, is written since: see
"WebGPU backend" below.)

### Why a second emitter, not a translator

Browsers cannot run dxc, and a wasm Tint / naga plus an HLSL front end would be large and slow to load. The HLSL is
built from small keys (vertex-program microcode, fixed-function FVF / texture-stage keys, `D3DPIXELSHADERDEF`), so the
WGSL is emitted from the same keys, statement for statement. `port/xd3d/shadergen.cpp` is unchanged except for four
hook lines that call `XWgslDump` (below); its HLSL is byte-identical (all 72 corpus hashes existed as `.spv` in
`cache_seed` from before the change; the shader cache is keyed by a hash of the HLSL).

API (`port/xd3d/xd3d.h`): `XVertexProgramWgsl(vs, opt)`, `XFFVertexWgsl(key, opt)`, `XFFPixelWgsl(key)`,
`XCombinerWgsl(key)` return the WGSL text; `XWgslOptions::flipY` (default true) is the clip-space y flip below. No
device is needed, so the browser backend calls them where `gfx::CreateShader(stage, hlsl)` is called today (the
future backend interface needs the key or the WGSL, not the HLSL: pass both, or add a `CreateShaderWgsl`; the WGSL is
the only thing the WebGPU backend compiles).

### Binding contract for the WebGPU backend

All resources are in `@group(0)`, with the same binding numbers as the Vulkan backend (`gfx.h` `kBinding*`):

| binding | WGSL | visibility | layout entry |
| --- | --- | --- | --- |
| 0 | `var<uniform> vsc: VSC` | vertex | `buffer: {type: 'uniform'}` |
| 1 | `var<uniform> psc: PSC` | fragment | `buffer: {type: 'uniform'}` |
| 2..5 | `tex0..3: texture_2d<f32>` or `texture_cube<f32>` | fragment | `texture: {sampleType: 'float', viewDimension: '2d' or 'cube'}` |
| 6..9 | `smp0..3: sampler` | fragment | `sampler: {type: 'filtering'}` |

- **Uniform sizes.** `VSC` = `c: array<vec4f,192>` + `xd: array<vec4f,28>` = 3 520 bytes (`XVSConstants`); `PSC` =
  34 vec4 = 544 bytes (`XPSConstants`). WebGPU checks the bound range against the struct's size at draw time, so
  upload and bind the **full** struct every draw (the Vulkan backend binds `dc.vsConstantBytes ? .. : 16`, which would
  fail here; pad with zeros). Offsets into the ring buffer must be multiples of `minUniformBufferOffsetAlignment`
  (256 in Dawn, not Vulkan's 16 `uboAlign` path); 64 KiB uniform limit is no issue. vec4 arrays have the 16-byte
  stride the C structs use, so the memcpy layout is unchanged.
- **Cube textures need a different bind group layout.** Vulkan has one `SAMPLED_IMAGE` layout for both view types; in
  WebGPU `viewDimension` is part of the layout. The pixel shader's text says which slots are cubes
  (`@binding(2+i) var texI: texture_cube<f32>`), i.e. the key's `texType[i] == 2`. Keep a pipeline layout per 4-bit
  cube mask (at most 16, usually 1-2) and bind a 2D view (the white fallback if needed) in every slot the shader
  declares 2D; `tools/wgslcheck.mjs` does the same with a regex. `sampleType: 'float'` everywhere: depth-format textures
  must keep falling back to the white texture as in `DrawImpl`; 'unfilterable-float' formats (r32float) must not be
  used for game textures.
- **Vertex inputs.** `@location(i)` = Xbox vertex register `i` (0..15), `vec4f` (uploaded as `float32x4`, `unorm8x4`,
  `float32x2`, ... the format is converted by the vertex fetch: missing components read (0,0,0,1), as in Vulkan); the
  NORMPACKED3 register (type 0x16) is `u32` and must be `uint32`. Registers a program does not read are not declared,
  and WebGPU has no requirement that unused buffer attributes be bound. The Vulkan backend feeds missing registers from
  a 256-byte `constantAttributes` buffer with `arrayStride 0` (a stream index 15): Dawn accepts `arrayStride: 0`
  (tested) so the same trick works. Limits: `maxVertexBuffers` is **8** by default (the Vulkan path allows 16 streams):
  bind only the used streams plus the constant one (the game uses 1-3), `maxVertexAttributes` 16 is enough.
  Index buffers: `uint16` as now; triangle fans have no WebGPU topology (convert to a list on the CPU; Vulkan's
  `TRIANGLE_FAN` becomes an index rewrite), line loops / point lists are not used (sprites are expanded on the CPU,
  `draw.cpp` "Point sprites"). WebGPU's point topology has no size output anyway.
- **Entry points** are named `main` in both stages (`@vertex fn main`, `@fragment fn main`). The vertex output / pixel
  input struct is the same `VOut` text in every shader: position, then `@location(0..6)` = d0 d1 t0 t1 t2 t3 fog (all
  `vec4f`), so every vertex shader fits every pixel shader.
- **Fragment output** `@location(0) vec4f`, one colour target. Blend state, write mask, depth / stencil, cull and
  front face are set exactly as in `CreatePipeline` (see y flip: the front-face mapping does **not** change).

### Viewport and y: what differs from the Vulkan backend

HLSL shaders produce Vulkan clip space (y down, `gfx.h`), and the Vulkan backend uses an ordinary positive-height
viewport `(0, 0, rtW, rtH, 0, 1)`. WebGPU clip space has y **up** (like D3D), framebuffer y is down. The emitter
handles it in the shader: every vertex shader ends in `ToWebGpuClip(p) = vec4f(p.x, -p.y, p.z, p.w)`
(`XWgslOptions::flipY`). Consequences for the backend:

- Viewport: `setViewport(0, 0, w, h, 0, 1)` as in Vulkan, no flip, no negative height. Scissor rect: same pixels as
  Vulkan (framebuffer space, y down).
- Culling / front face: as in `CreatePipeline` (`frontFace` follows `CULL_CW` the same way). Winding is judged in
  framebuffer space in both APIs, and the flip makes the framebuffer image identical, so nothing is swapped.
- Depth: clip z is 0..1 in both; the depth formats' compare functions are unchanged. (`ScreenToClip` maps the Xbox's
  screen-space z through `xd[0].z = 1 / depthScale`.)
- Texture coordinates and render-target sampling: top-left origin in both APIs, so render-target textures are sampled
  with the same uv as in Vulkan. Cube faces are +X, -X, +Y, -Y, +Z, -Z layers with the same direction convention.
- If the backend wants a y-up pipeline (e.g. to share code with a D3D12 backend), build the vertex shaders with
  `XWgslOptions{false}` and use a negative-height viewport only where the API allows it; WebGPU does not, so do not.

### Fixed-function and combiner differences from HLSL (all deliberate, all behaviour-neutral on valid input)

| HLSL | WGSL emitter |
| --- | --- |
| `frac`, `lerp`, `saturate`, `rsqrt` | not used by the emitters. `lerp` -> `mix` (same `x(1-t) + yt`), `saturate` exists, reciprocal square root is `1.0 / sqrt(abs(x))` as in the HLSL |
| scalar broadcast in built-ins: `max(v, 0.0)`, `clamp(v, -1, 1)` with a vector `v` | WGSL built-ins need equal types: `max(v, vec3f(0.0))`, `clamp(v, vec3f(-1.0), vec3f(1.0))` (combiner inputs / output mapping are typed rgb vs alpha) |
| `float3 x = dot(a, b).xxx`, `dot(..).xxxx`, `(1.0 / C.x).xxxx` (scalar swizzle) | `vec3f(dot(a, b))`, `vec4f(..)` |
| multi-component swizzle stores `r[1].xyz = m.xyz`, `cur.rgb = ..` | one component per statement, or the vector rebuilt (`cur = vec4f(rgb, cur.a)`); recent Tint accepts swizzle stores, older ones do not |
| `isinf`, `isnan` | do not exist; `IsInf` / `IsNan` test the IEEE bits (`ScreenToClip`, rhw). WGSL lets an implementation assume NaN / inf never occur, so the checks are written on `bitcast<u32>` |
| `float4(A < B)`, `float4(A >= B)` (SLT / SGE) | `select(vec4f(0.0), vec4f(1.0), A < B)` |
| `c ? x : y` | `select(y, x, c)` (both evaluated; all operands are side-effect free) |
| `(int)floor(x)` for the ARL | `i32(floor(x))` (saturating, NaN unspecified) |
| `pow(max(y, 0), p)` of LIT | `pow(0, p <= 0)` and `pow(x < 0, p)` are undefined in WGSL: guarded, 1 for `p == 0`, 0 for another zero base (HLSL gives NaN / inf there) |
| `r[15]` and other out-of-range register indices | HLSL silently ignores; a constant out-of-range index is a WGSL shader-creation error. Reads return 0, writes are dropped (a real program never uses r13..r15) |
| `c[clamp(a0 + k, 0, 191)]` relative addressing | unchanged (an `i32` index into a uniform array is legal; the clamp keeps it in range, so WGSL's out-of-bounds rules never trigger) |
| `float4 prodef = float4(.. prodef ..)` self-reference in the final combiner | declared first (`var prodef = zero`), then assigned: reads as 0 instead of undefined |
| `Texture.Sample` after a divergent `discard` | WGSL requires `textureSample` in uniform control flow. Tint (demote-to-helper `discard`) accepts it after the alpha-kill / clip-plane discards, which are the only discards; no sample is ever inside an `if`. Tested on the whole corpus and the fuzz set |
| `saturate(NaN)` (0 in HLSL) | `clamp` of NaN is implementation-defined; NaNs only arise from garbage vertex data |
| division by zero (RCP, RCC, RSQ, `1.0/rhw`) | IEEE inf at run time. All divisors are `let` values, never const-expressions, so shader creation does not reject `1.0 / 0.0` |
| `mul(v, M)` / row vs column major | not used: matrices are applied as `p.x * row0 + p.y * row1 + ..` on `xd[]` rows exactly as in the HLSL, so the CPU-side upload layout is unchanged |
| `ddx` / `ddy`, shadow compare, 3D, projective `tex2Dproj` samplers | not used: projective is `xy / w`, cubes are `textureSample(cube, s, xyz)` |
| alpha test | `discard` inside `if (!(round(a * 255.0) OP alphaRef.x)) { .. }`; `round` is half-to-even in both languages |

Not covered: the post-processing chain's own shaders (resolve / FXAA / CAS / overlay in `vk_backend.cpp`, hand-written
HLSL strings, not from `shadergen.cpp`) still need WGSL when the WebGPU backend gets a post chain. They are plain
full-screen passes using `Texture2D.Load`, `SV_VertexID` and `SV_Position`, which map to `textureLoad`,
`@builtin(vertex_index)` and `@builtin(position)`.

### Validation

`B3_WGSL_DUMP=<dir>` (native build, opt-in) writes `<hash>.<vs|ps>.hlsl` and `.wgsl` for every shader created; the hash is
`gfx::ShaderCacheName(stage, hlsl, true)`, so a pair is keyed like the `.spv`. `tools/porttest.py` passes `B3_WGSL_*`
variables through to the runs (it strips every other `B3_*` variable). `B3_WGSL_FUZZ=<dir>` (also needs the game running
for its first shader) writes WGSL of random keys: 1 500 random vertex programs (1-8 instructions, every ILU / MAC op,
mux, relative addressing, outputs including unknown ones), 1 500 fixed-function vertex keys, 1 500 texture-stage keys
(ops 0..26), 1 500 random register-combiner definitions (mappings, dot products, mux, bump / signed modes, final
combiner); `B3_WGSL_FUZZ_N` sets the count.

```
mkdir build/wgsl_corpus
B3_WGSL_DUMP=D:/Projects/burnout3recomp/build/wgsl_corpus python tools/porttest.py run --full --against baseline --exe build/port/deburn3_wb2.exe
python tools/wgslcheck.py build/wgsl_corpus --pipelines --stats --pairs
B3_WGSL_FUZZ=D:/Projects/burnout3recomp/build/wgsl_fuzz python tools/porttest.py run --full --scene boot --against none --exe build/port/deburn3_wb2.exe
python tools/wgslcheck.py build/wgsl_fuzz --pipelines
```

`tools/wgslcheck.py` runs `tools/wgslcheck.mjs` under Node with the npm package `webgpu` (Dawn's node bindings: the
Tint that Chrome ships) installed once outside the repo (`D:/Tools/wgslcheck`: `npm init -y && npm i webgpu`; override
with `$WGSLCHECK_WEBGPU`). Per shader: `createShaderModule` + `getCompilationInfo`; `--pipelines` also creates a render
pipeline against the contract above (explicit layout with the cube mask read from the text, generic partner stage,
`rgba8unorm` target), which checks stage interfaces and binding types; `--pairs` compares each HLSL with its WGSL
structurally (instruction list, constant / texture-scale / combiner-constant indices in order, samples, discards,
output writes). It works in chunks of 800 files because Dawn's node binding segfaults after about 3 500 live modules.
Report: `build/reports/wgslcheck.tsv`.

Results (2026-12-02): corpus 72 shaders (combiner 32, fixed-function pixel 14, fixed-function vertex 3, vertex
program 23): 72 / 72 valid with pipelines, 0 structural mismatches; fuzz 6 020 / 6 020 valid with pipelines. The first
fuzz run found 363 failures, all one bug (the final combiner referencing `prodef` / `sumv1r0` in its own initialiser;
no game shader does), fixed. Suite: 13 / 13 PASS with the instrumented exe (`deburn3_wb2.exe`).

Not verified: numeric equivalence. The structural comparison and the review above stand in for it; the first WebGPU
frame is the real test (compare against the Vulkan port with `porttest.py`'s scene shots). A cheap next step is a
compute harness that runs a vertex program's WGSL for a few inputs and compares against the SPIR-V result.

## WebGPU backend

Status (wb3, 2026-12-02): `port/gfx/webgpu/` implements `gfx.h` on WebGPU (`kWebGpuBackend`), compiled for wasm32 with
Emscripten 7.0.1 + emdawnwebgpu (v20261105). `port/gfx/webgpu/test/run_test.py` builds a standalone test (no game: the
real `gfx.cpp` + the backend + a hand-written WGSL VS / PS) and runs it in a headless Chrome (desktop GPU): 44 pixel /
behaviour checks pass, with native BC and with the CPU decode (`--nobc`), and all 72 corpus shaders of "Validation"
create pipelines in Chrome without a validation error. Not yet run: the game itself (wb1's wasm build does not link the backend yet).

### Why a render thread

A WebGPU canvas is presented when the thread that owns it returns to its event loop, and there is no
`wgpuSurfacePresent` on the web (emdawnwebgpu aborts; `wgpuInstanceWaitAny` needs Asyncify / JSPI, which the pthread
build does not use). Adapter / device requests, buffer maps (read-backs, occlusion results) are JavaScript promises that
also resolve only on that loop. The game thread never returns to its loop, so the backend is split in two:

- **Game thread** (`wgpu_backend.cpp`, the `gfx::Backend` table): every call is serialized into a shared-memory
  single-producer ring (`wgpu_protocol.h`, 32 MB, `B3_WEBGPU_RING_MB`). Handles (textures, shaders) are allocated here,
  so calls return at once; a mirror of the texture sizes clips scissors and clears to the target. `Present` queues a
  present record, then waits until the render thread is at most 2 presents behind (that is the frame pacing: a hidden
  tab, where `requestAnimationFrame` stops, pauses the game there). Read-backs (`ReadBackBuffer`, `ReadTexture`,
  `ReadOutput`) wait for the render thread, 10 s at most.
- **Render thread** (`wgpu_exec.cpp`): a pthread that owns the canvas (transferred to it) and the device. `Tick` runs
  once per animation frame: it executes every record the game thread has written, up to and including one present, and
  returns, so the frame's draws, the post chain and the blit into the canvas are one task. Without
  `requestAnimationFrame` (a worker without it) it falls back to a 16 ms timeout loop.

`gfx::Init` returns false when the render thread reports no WebGPU / adapter / device (after 30 s at most), and gfx.cpp
falls back to the headless backend as for Vulkan.

### What the page and the build must provide

- **Link / compile**: `--use-port=emdawnwebgpu` (emcc downloads the port into its cache on first use), `-sDEFAULT_TO_CXX`
  (or `em++`), `-pthread -sPROXY_TO_PTHREAD`, `-sOFFSCREENCANVAS_SUPPORT -sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$GL`
  (Emscripten's canvas transfer lives in its GL library), `-sEXPORTED_FUNCTIONS=...,_b3_wgpu_set_output_size`, enough
  `-sPTHREAD_POOL_SIZE` for the game's threads + 1 (the render thread is created at `gfx::Init`; with the main thread
  free under PROXY_TO_PTHREAD it also starts without the pool), a memory size that holds the 32 MB ring. `gfx.cpp` must be
  compiled with `-DB3_WEBGPU` (it then selects `kWebGpuBackend` instead of `kVulkanBackend`; `port/web/gfx/nogpu.cpp` is no
  longer needed). Sources: `port/gfx/webgpu/wgpu_backend.cpp`, `wgpu_exec.cpp` (headers beside them). The Windows build
  must not compile `port/gfx/webgpu/` (nor `port/web/`): `tools/portbuild.py port_sources` now skips both.
- **Page**: a `<canvas id="canvas">` handed to the module as `Module.canvas` (the id must be `canvas`; the selector is
  `$B3_WEBGPU_CANVAS`, default `#canvas`). Under PROXY_TO_PTHREAD Emscripten transfers it to the game pthread at start-up
  (`OFFSCREENCANVASES_TO_PTHREAD` default `#canvas`) and the backend hands it on to the render thread
  (`emscripten_pthread_attr_settransferredcanvases`); `B3_WEBGPU_NO_TRANSFER=1` if the page transfers it itself. After
  the transfer the page cannot resize the canvas: it calls `Module._b3_wgpu_set_output_size(w, h)` (pixels = CSS size x
  devicePixelRatio, any thread, any time, also before `main`); the render thread reconfigures the surface at the next
  present, and `gfx::OutputSize` reports it (so internal resolution Native / Fill follow the page). The CSS size is the
  page's.
- **Cross-origin isolation**: `Cross-Origin-Opener-Policy: same-origin` + `Cross-Origin-Embedder-Policy: require-corp`
  (SharedArrayBuffer; `test/run_test.py` serves it like that on 127.0.0.1).
- **Environment** (read with `getenv` before `gfx::Init`, so the page may set them in `Module.preRun` through `ENV` or the
  game's own setenv): `B3_WEBGPU_RING_MB` (8..256), `B3_WEBGPU_CANVAS`, `B3_WEBGPU_NO_TRANSFER`, `B3_WEBGPU_NOBC=1`
  (pretend `texture-compression-bc` is absent, to test the decode path).

### Shaders

`ShaderLanguage()` (gfx.h, additive: `Backend::shaderLang`, trailing and zero = HLSL for every older table) is
`LANG_WGSL` for this backend; `port/xd3d/shadergen.cpp` calls `CreateShaderFor(...)` at its four creation sites, which
hands `gfx::CreateShader` the WGSL of the same key (`XVertexProgramWgsl`, `XFFVertexWgsl`, `XFFPixelWgsl`,
`XCombinerWgsl`) instead of the HLSL when the backend asks. The HLSL string is still built and nothing about it changed
(Windows / Vulkan behaviour, the shader cache and its hashes are untouched). `CreateShader` returns a handle at once
(deduplicated by a hash of the text); the module is created on the render thread, and a rejected module shows as a
`webgpu: error` line on the console and skipped draws (the browser invalidates a command buffer that uses an invalid
pipeline, so that frame is lost once). `port/gfx/webgpu/wgpu_wgsl.h` holds the backend's own WGSL (resolve / FXAA / CAS /
blit / overlay / rectangle clear), validated with Dawn's Tint like the emitter's (compile + a pipeline per shader and
target format, in the executor's own layout) and exercised by the Chrome test below.

### How `vk_backend.cpp`'s features map

| Vulkan backend | WebGPU backend |
| --- | --- |
| one descriptor set per draw, pool per frame | one bind-group layout + pipeline layout per cube mask (the shader text says which slots are cubes: `var texN: texture_cube`); uniform buffers bound with **dynamic offsets** (bind groups cached by the four texture and sampler ids), full `VSC` 3520 / `PSC` 544 byte blocks each draw |
| host-visible ring per frame | one 64 MB GPU buffer (vertex + index + uniform); each draw's constants, streams, constant attributes and indices are assembled on the CPU and sent with **one** `writeBuffer`; a ring that fills (or a texture upload to a texture the open encoder uses, a read-back, a present) submits the encoder and starts the ring again |
| image layouts, `vkCmdBlitImage`, GENERAL | none needed; textures are `CopySrc | CopyDst | TextureBinding (| RenderAttachment)`; render targets and cubes keep their `CopyToLayer` (copy at equal sizes, a filtered full-screen blit otherwise) |
| `vkCmdClearAttachments` with a rect | no such call: a whole-target clear before the first draw of a pass becomes the pass's `loadOp: clear` (also the new depth buffers: WebGPU zero-fills, the game expects 1), anything else is a full-screen triangle in a scissor whose WGSL writes colour / `frag_depth`, with stencil `replace` |
| triangle fan topology | index rewrite to a triangle list (uint16, uint32 past 65 535) |
| strips | the pipeline carries `stripIndexFormat` when indexed (the key includes it) |
| 16 vertex streams, 16 attributes, unused ones fed from the constant stream (index 15) | the used streams in order + the constant stream, at most 8 buffers (beyond that the extra streams read constants, logged once). Attributes WebGPU cannot fetch are **repacked on the CPU** as float32 appended to the vertex: the sscaled `VF_SHORT1..4` (no WebGPU format), attributes at an offset not a multiple of `min(4, size)`, whose fetch would run past the stride (`SHORT3_NORM` reads 8 bytes), strides not a multiple of 4. A register the vertex shader reads as `u32` (NORMPACKED3, text `@location(i) vi: u32`) is fed `uint32` (VF_UINT1), any other kind reads the constant stream's zero |
| `D24S8` as D24 or D32S8 | `depth24plus-stencil8`; D16 `depth16unorm`; D32F `depth32float`; depth is never sampled (white fallback as in `DrawImpl`) |
| colour and depth of different sizes (render area = the smaller) | WebGPU requires equal sizes: a scratch depth buffer of the colour's size is used (contents not kept, logged once) |
| sampler: wrap / mirror / clamp / border, lod bias, anisotropy | repeat / mirror-repeat / clamp-to-edge / **clamp-to-edge for border** (no border colours), **no lod bias** (samplers have none), anisotropy only when min, mag and mip filters are all linear (WebGPU rule), `lodMaxClamp` 16 or 0.25 as before |
| blend factors, `CONST_ALPHA` | the constant is one colour: `CONST_ALPHA` factors set the blend constant to `(a, a, a, a)`; min / max blend ops force factors to one (WebGPU rule) |
| BC1-3 textures | native when the device has `texture-compression-bc` and the level-0 size is a multiple of 4 (the copy covers the physical block size of small mips), else decoded to BGRA8 on upload (`wgpu_bc.h`) |
| occlusion queries (`vkCmdBeginQuery`, precise) | one 64-entry `occlusionQuerySet` per submit, an index per query begun by its first draw, ended with the pass (as the Vulkan code), resolved + copied + `mapAsync`'d at the submit; results land in shared atomics a frame or two later. **WebGPU occlusion counts are not guaranteed to be sample counts** (Chrome returned 1 for a 400-pixel quad): fine for visible / not visible |
| post chain (box resolve, FXAA, CAS, overlay) | the same passes in WGSL (`wgpu_wgsl.h`), same two ping-pong images, same glyph quads; `Present` then draws the picture aspect-correct into the surface with a linear blit (black bars from the clear) |
| swapchain, present modes, vsync | the canvas's surface (`bgra8unorm` / `rgba8unorm`, whatever the browser lists first), always compositor-synchronised: `SetVsync` is a no-op |
| `RescaleTargets` | targets re-created at the new size under the same handles; colour is carried over with a filtered blit pass (cubes and depth are not) |
| pipeline cache on disk, prewarm list | none: pipelines are created synchronously on the render thread when first used (a frame hitch each, but not on the game thread). A prewarm list is open work |

### Test

```
python port/gfx/webgpu/test/run_test.py [--nobc] [--swiftshader] [--browser PATH] [--timeout S]
```

Builds `wgpu_test.cpp` + `gfx.cpp` (`-DB3_WEBGPU`) + `headless.cpp` + the backend into `build/wb3/web/` (with
`build/wgsl_corpus` preloaded as `/corpus` when it exists), serves it on 127.0.0.1 with COOP / COEP, opens Chrome (or
Edge) headless and reads the page's console through POSTs to `/log`. The scenes: clear colour, BGRA texture (point),
BC1 (four colours), BC3 + alpha blend, a triangle fan, render-to-texture sampled by the next draw, a scissored clear, a
depth-tested quad pair with an occlusion query, the corpus (46 pixel + 26 vertex shaders each in a draw), then
FXAA + sharpening + the overlay on `ReadOutput`, then 2x2 supersampling (`SetAntiAlias` -> `RescaleTargets`, picture
1280 x 960) with the same pixel checks. Ends `wgpu_test: ALL PASS` (exit 0) and treats any `webgpu: error` line as a
failure. Not covered: widescreen / Fill, `CopyToLayer`, cube textures, mipmaps, a real game's shaders and vertex data.

### Open

- The game is not run on it (wb1's wasm link does not include the backend; the page / shell and the data loading are
  other batches). The first real frames will show the numeric differences the structural WGSL checks cannot.
- Pipeline compile hitches (no async creation / prewarm); `wgpuDeviceCreateRenderPipelineAsync` + the seed list idea of
  the Vulkan prewarm would hide them.
- Lod bias and border colours are not representable (a bias could be applied in WGSL with `textureSampleBias` from the
  state in `psc`, if a game shader needs it); `CONST_ALPHA` / `CONST_COLOR` mixed in one blend is approximate.
- Firefox, Safari and a software adapter were not tried (only desktop Chrome with a GPU); `unorm8x4-bgra` vertex
  attributes are used as is (a browser without it would need the CPU repack for `VF_BGRA8_UNORM`, one line in
  `BuildLayout`).
- Device loss ends drawing (state -1, calls become no-ops); re-creating the device is not done.

## The whole game in wasm32, headless under Node.js (wb1, 2026-12-02)

**Result.** The game (all 523 src/ TUs, the port, RenderWare's port, the EA SDK, FFmpeg's WMA / WMV2 decoders)
compiles to one `build/web/deburn3.wasm` (4 MB) + `deburn3.js` and runs headless under Node.js 24 with the porttest
scripts. Against the native baseline (`porttest run --full --against baseline --exe build/web/deburn3.js --gfx
headless`): the front-end scenes **boot, driver_details, pc_settings_fe, mp_menu are EXACT** (every state sample);
race, road_rage and split run to their end (PASS) but their race state differs from the first race sample on (`cam`,
`cars`, `traffic`, `pos`); crash, world_tour, grand_prix, eliminator, face_off fail a script wait after their races
(the race outcome differs), burning_lap stops with an out-of-bounds access in FeTextRectsA. Speed: the race scene
headless takes 27.9 s for 14,246 frames under Node (511 frames/s, start-up included) against 23.9 s / 14,249 frames for
the native exe headless (596 frames/s): **about 86 % of native**. The native build is unchanged in behaviour:
`deburn3_wb1.exe` (this tree) `porttest run --full --against baseline` 13/13 PASS, 109 EXACT.

### Toolchain and build

- Emscripten 7.0.1 (`emsdk install/activate latest`) in `D:/Tools/emsdk` (`$B3_EMSDK`); its LLVM 24 clang, wasm-ld,
  Node 24 (porttest runs the web build with it; `$B3_NODE` overrides).
- `python tools/webbuild.py [--jobs 14] [--link] [--force] [--O 2] [--webgpu] [filter ..]`: about 17 s for all 1,108
  units (src, port, generated data, FFmpeg), incremental (clang `-MD` files, flags + main-source hash per object, and a
  digest of the header copies that shadow include/); `--link` ~1-3 min (two or three wasm-ld passes, below).
  Outputs only under `build/web/` (obj/, xsrc/, xinc/, xdata/, gen/, deburn3.js/.wasm/.map, link.log). Needs a native
  `portbuild.py --data` build of the same tree first (it reuses `build/port/data`).
- Sources: `portbuild.tus()` + `portbuild.port_sources()` (minus `WEB_EXCLUDE`: Vulkan, DXC shader cache, nat.cpp,
  crash.cpp, leafcheck.cpp, sseemu.cpp, contiguous.cpp; and `port/gfx/webgpu/` unless `--webgpu`) + `port/web/**`
  + the generated data TUs + FFmpeg. Override order for a src TU: `port/web/src/<path>`, `port/src/<path>`, `src/<path>`
  (no web override exists yet); `portbuild.transformed()` makes the build copies (extern inline, no-asm, addressed
  globals) with the web transforms hooked into `portnoasm.noasm_text`.
- clang is run directly with `emcc --cflags -pthread` (no Python per TU). Flags (tools/webbuild.py COMMON / SRC_FLAGS):
  `-pthread -msimd128 -D__SSE__ -D__SSE2__` (clang refuses `-msse*` for wasm32; Emscripten's xmmintrin / emmintrin
  map the intrinsics onto wasm SIMD), `-fms-extensions -fms-compatibility -fms-compatibility-version=19.40 -fdeclspec`
  (19.40: char16_t / char32_t are keywords, libc++ needs them; `_MSC_VER` is still not defined on this target, so
  `#if defined(_MSC_VER)` code takes its non-MSVC branch), `-fshort-wchar -Xclang -fno-wchar` (+ the prelude's
  `typedef unsigned short wchar_t`: VC's `/Zc:wchar_t-`, so `L""` and UTF16 mix), `-ffp-contract=off`,
  `-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks`, `-fno-strict-return`, `-fapple-kext` (both below),
  `-fno-exceptions -fno-rtti`, `-Wno-error=address-of-temporary`. Every TU gets `-include port/web/include/webprelude.h`.
- Link (tools/webdata.py): `em++` (libc++), `-pthread -sPROXY_TO_PTHREAD -sPTHREAD_POOL_SIZE=8 -sEXIT_RUNTIME
  -sENVIRONMENT=node -sNODERAWFS -sINITIAL_MEMORY=256MB -sALLOW_MEMORY_GROWTH=0 -sGLOBAL_BASE=0x2CC000
  -sSTACK_SIZE=4MB -sDEFAULT_PTHREAD_STACK_SIZE=2MB -sERROR_ON_UNDEFINED_SYMBOLS=0 -sEMULATE_FUNCTION_POINTER_CASTS
  -sUSE_SDL=3 --profiling-funcs`, `--pre-js port/web/shell/node_env.js` (copies `process.env` into the module's
  environment: the B3_* settings). Missing functions (64: the native build's traps, b3wma / b3xmv names are linked
  now) become JS stubs that abort naming the function.
- porttest: `--exe build/web/deburn3.js` runs `node deburn3.js` (`port_command`); absolute Windows paths in the B3_*
  variables become drive-relative (`D:\x` -> `/x`), which Node resolves on the working directory's drive.

### Memory map

| Linear address | What |
|---|---|
| 0 .. 0x2CC000 | unused (null pointers read zeros instead of faulting) |
| 0x2CC000 .. 0x76C000 | the Xbox data range: the first data segment, `xbox_range_lo` (tools/webdata.py `xboxrange.s`) |
| 0x76C000 .. | the module's .rodata / .data / .tdata / .bss (the 112 MB contiguous arena is .bss), stack, heap |
| < 0x10000000 | everything: fixed 256 MB memory |

- **Absolute symbols.** wasm-ld has none (`.set g, 0x2CC100` fails: "absolute addressing not supported"; no
  `--defsym`). Instead the range is one data segment, placed first at `--global-base 0x2CC000` (its object first on
  the link line; the link checks the map), with every game global of the native `portdata_abs.asm` as a label at its
  Xbox address: 2,893 labels, MSVC data names translated to Itanium ones (`?g_x@@3HA` -> `g_x`, `?m@C@@2HA` ->
  `_ZN1C1mE`), src/'s data `/alternatename` aliases as extra labels. A label needs a `.size` (1). wasm-opt packs the
  zeros (the .wasm stays 4 MB).
- **PORT_XBE_DATA** entries: a `b3pd` data section with `__start_b3pd` / `__stop_b3pd` (port/include/port/xbedata.h,
  weak in xbedata.cpp); the generated data TUs spell the MSVC section, rewritten in the build copy
  (g_boostCfgPath, the ValueDB key of the boost volumes: without it 9 tunables stayed 0). xbedata.cpp's init runs as
  `__attribute__((constructor(101)))` (before every C++ dynamic initialiser, like `.CRT$XCB`).
- **Contiguous memory** (port/web/include/port/contiguous.h, port/web/platform/contiguous.cpp): wasm cannot map one
  memory twice, so a physical address is the linear address of a 112 MB .bss arena. The game's `& 0x7FFFFFFF` /
  `& 0x0FFFFFFF` (resource Register, moviectl, radialblur, staticworld) leave such addresses as they are because all
  memory is below 0x10000000; the two places that add an alias are web substitutions (graphicsmgr.cpp
  `Data | 0x80000000`, water.cpp `pBits | 0xF0000000` -> the address itself).
- **Code pointers in the data image**: tools/webdata.py rebuilds portcode's table for the wasm objects (wasm symbol
  tables read by tools/wasmobj.py, names demangled with llvm-cxxfilt, bound by qualified name as portcode.py does; each
  function referenced with its exact `.functype`). The table is the native one entry for entry (1,118 targets, same
  kinds, same names: checked). The values are table indices.

### Win32 on POSIX (`port/web/include`, `port/web/platform`)

- Shim headers first on the include path: `windows.h` (types / macros / declarations with the Windows values; the
  x86 sizes: CRITICAL_SECTION 24 bytes), `winsock2.h` / `ws2tcpip.h` (Windows names over POSIX sockets),
  `mmsystem.h`, `intrin.h` (`__rdtsc` = ns counter; no frame chain), `mmintrin.h` (SSE only), `delayimp.h` (FFmpeg
  "DLL" always present), `msvccrt.h` (the MSVC CRT names; force-included), `port/contiguous.h`.
- `win32.cpp`: handles are kind-tagged objects; events, semaphores, waitable timers, threads (pthreads, ≥1 MB stack,
  CREATE_SUSPENDED), waits on one mutex + condition variable; critical sections = recursive pthread mutexes, SRW
  locks lazily allocated rwlocks; files on file descriptors (overlapped reads complete at once with `pread`, as
  Windows may; disc.cpp's positioned image reads go through it unchanged); FindFirstFile(Ex) sorted like NTFS;
  Windows-1252 / UTF-8 conversions; 16-bit `lstr*W`.
- `crt.cpp`: MSVC `_snprintf` / `_vsnprintf` semantics (no terminator when full, -1 when truncated), a 16-bit
  `_vsnwprintf` (MS rules: `%s` wide, `%S`/`%hs` narrow), `wcslen` (macro to a 16-bit version: the libc's is 32-bit),
  `_controlfp` / `_mm_setcsr` recorded only, `_exit` -> `emscripten_force_exit` (a plain `_exit` from a pthread leaves
  Node running: the other workers keep it alive).
- `nullnet.cpp`: the libc's socket functions replaced by a network with nobody on it (socket numbers of their own,
  binds / sends succeed, nothing arrives, select reports nothing). The game opens its race UDP socket at boot even
  offline (CXNetLink::OpenSocket) and waits for it; Emscripten's own sockets need Node's `ws` module. `winsock.cpp`:
  WSAStartup succeeds. Online play is out of scope (no UDP in browsers).
- `webmain.cpp`, `srcaliases.cpp` (Min_114E0 and the vtable-slot trap), `nogpu.cpp` (the Vulkan slot refuses, gfx
  falls back to headless), `leafcheck.cpp`, `port/web/online/` (nat.cpp's API as "no peer", eagaps' `/alternatename`
  aliases as forwarding functions).
- port/ files changed (guarded `#if defined(__EMSCRIPTEN__)` or neutral on Windows): xbedata.h / xbedata.cpp (above),
  gamefolder.cpp (`$B3_GAMEFOLDER`, else the working directory), mixer.cpp (no register dump in the hang watch),
  eagaps.cpp (BuddySockControl), wma.cpp / xmv.cpp (the delay-load check), xonline.cpp (POSIX branch: sys/select.h,
  a const cast), port/src/cg1/fs/filedevice.cpp (`PortVirtualClock` declared at file scope: a block-scope declaration
  inside an anonymous namespace names that namespace's function; MSVC let it slide).

### What clang does differently from MSVC (each found by a failing run)

1. **Class layout** (tools/weblayout.py: clang's record-layout dumps of every TU, ~1 min): (a) Itanium reuses a non-POD
   base's tail padding for the derived class's members, MSVC never does (8 classes: SBoardIconCtx, CBootTask,
   CBlankWidget, CVehicleSoundBank / Slot, three race flow states); (b) MSVC rounds a class's own vfptr up to the class
   alignment, so with CVec4 members the first field is at +0x10, Itanium at +4 (CB3AICar, CB3PlayerCar,
   C_vt_003A93D0: the racers' `kind` at +0x1920 landed at +0x1914). Fix: `alignas(<alignment>)` on the first member
   concerned, as a web substitution (`WEB_LAYOUT`); the header copies go to build/web/xinc. weblayout now reports 0.
   ms_struct does not help (bitfields only; it refuses classes with bases).
2. **Devirtualisation**: clang turns `m_sub.Slot0()` on a member object into a direct call of the declared class's
   function; MSVC calls through the vptr, which for many game objects is the XBE's vtable whose slots are the real
   functions (CBootTask::m_sub: CBootSub::Slot0 is declared and defined nowhere). `-fapple-kext` makes every virtual
   call go through the vtable (and qualified calls load the named class's vtable). Side effects of kext mode: freestanding
   (`main` is `_Z4mainv`: port/web/platform/webmain.cpp), inline functions internal to their TU (the `inline`
   member definitions and `inline __declspec(noinline)` helpers in .cpp files other TUs call lose `inline` in the build
   copy), hidden visibility (irrelevant in a static link).
3. **Vtables nobody emits**: Itanium emits a vtable beside the class's key function; for classes whose key function is
   not decompiled no object has one (MSVC emits vtables where they are used). tools/webdata.py generates them from
   clang's `-fdump-vtable-layouts` of the referencing TU (34 vtables, 97 slots trapping with the slot's name).
4. **Signatures**: a WebAssembly call checks the callee's type. (a) Calls through cast function pointers (the vector
   constructor iterator's member pointer to a `this`-returning function, callback tables) need
   `-sEMULATE_FUNCTION_POINTER_CASTS`. (b) C functions the game and the EA SDK declare differently (void vs int returns,
   argument counts: 38 references in 23 objects) would get wasm-ld's trapping stubs: tools/webdata.py compiles each such
   object again with `-D<name>=<name>__web_<object>` and links a generated adapter (adapters.s) that converts the
   arguments and the result (`build/web/gen/renames.json`).
5. **Falling off the end of a value-returning function** (CNetSession::Func_FC5D0): clang emits `unreachable`;
   `-fno-strict-return` returns an undefined value as x86 does.
6. **Arguments read as a block through a parameter's address** (x86 passes them consecutively on the stack; wasm
   parameters are locals): `(const CFeIdPair *)&type` in CB3OnScreenKeyboardComponent::Func_CF2E0 (the name keyboard's
   Done key did nothing: the boot scene stopped there), FormatBankText's `&out + 1` varargs. Web substitutions; 
   tools/webparamaddr.py lists the candidates (22, these two real).
7. MSVC extensions clang rejects: `__m128::m128_f32` (movie_005), the address of a returned temporary's member
   (physics_002 `&PartMatrix(3).row[3]`), a string literal passed as `void *` (buddyclient), Emscripten's xmmintrin.h
   naming a struct `__unaligned` (an MS keyword under -fms-extensions: renamed in the prelude), em_asm.h specialising
   both `wchar_t` and `unsigned short` (pre-included with wchar_t standing for its own type).

### Floating point

WebAssembly has round-to-nearest, keeps denormals and has no flush-to-zero: the game's SSE DAZ + FTZ
(assets_001.cpp `_controlfp(_DN_FLUSH)`, xbdevice.cpp `_mm_setcsr(| 0x8000)`) cannot be applied; both calls are
recorded and ignored. Evidence that it matters: at the race start the effects manager's records hold `-0.0` natively
and the denormal `0x800AF57D` in the web build (g_fxBodySparkSpeeds+0xBC, g_60E0F0+0xC/+0x4C). f32 arithmetic is
otherwise IEEE single precision as on SSE (`-ffp-contract=off`: no fused multiply-add); the no-asm configuration's
x87 forms use `(float)sin((double)x)` etc. as natively.

### State parity: where it stands

Game-data dumps (testscript `dump`, compared with build/web/dumpcmp.py; function pointers, contiguous-memory and handle
values masked) at the same script points, native headless vs web:
- **Front end**: equal after the fixes above, apart from values that are addresses by nature. The four front-end scenes
  are EXACT.
- **Remaining differences**, first seen at frame 3 (CB3Game::Init) and at the race start:
  1. g_graphicsManager +0x62C / +0x64C at frame 3: -3.732 (= -cot 15°) and 0 natively, -1.866 and 0.5 in the web build;
     at the race start +0x80C.. and +0x9C.. (a matrix and a vector) too. Not found yet which code writes them (no
     src/ or port/ code names those offsets).
  2. the DAZ / FTZ values above (effects records), from the race start.
  3. g_netComms+0x83CC: 0x148 / 0x150 natively, 0x4000 in the web build (a socket figure: the null network's answer).
  4. g_loadQueue entries: the XBE vtable address 0x3AD3AC natively, 0 in the web build, at +0x1C28.. stride 0x20.
- The race state (`cam`, `cars`, `traffic`, `pos`) differs from the first race sample; the camera (1) and the effects
  (2) are the leads. Next steps: find the writer of gm+0x62C (a temporary data watch in a debug web build:
  `-sSAFE_HEAP` / a store hook, or bisect with dumps inside LoadStep), then decide FTZ: emulating it means flushing the
  result of every f32 / f32x4 arithmetic instruction (a binaryen pass over the module) — measurable cost, needed for
  exact parity.

### Generated files and game bytes

The web build reuses the native `build/port/data`: `portdata_xcu.cpp` (the XBE's .CRT$XCU results: game values, see
pc-port-web-assets.md "Our own files must carry no game bytes"), `portdata_relocs.cpp` and `portdata_abs.asm` (addresses
only), `portcode_alt.cpp` (addresses and names from config/symbols.csv), the data stand-ins (src/ declarations and
initialisers, no XBE bytes). The web link adds addresses and layouts only (xboxrange.s is zeros, vtables.s symbols).
So the .wasm carries the XCU values as the native exe does.

### Next: the browser

- WebGPU: wb3's backend (port/gfx/webgpu, `-DB3_WEBGPU`, its link flags above) in place of `nogpu.cpp`;
  `tools/webbuild.py --webgpu` includes its sources (they need Emscripten's WebGPU port).
- `-sENVIRONMENT=web,worker`, PROXY_TO_PTHREAD kept (main() on a worker), an OffscreenCanvas transferred to it;
  COOP / COEP headers (SharedArrayBuffer).
- Files: NODERAWFS goes; the disc through disc.cpp's positioned reads backed by synchronous range requests in the
  worker (pc-port-web-assets.md) — win32.cpp's file layer is the seam (`CreateFileA` on the image path can hand out a
  handle whose `pread` is the range request); saves / ini through serve.py PUT/GET or OPFS.
- Input and audio: SDL3's Emscripten port is already linked (`-sUSE_SDL=3`); the mixer's SDL path and the window
  code's gamepad path then need a real (non-headless) window.
- Movies and music already decode (FFmpeg in the module); the movie copy to `cache/disc` (PortDiscExtract) must become
  reads from the image.
- Licensing: FFmpeg (LGPL 2.1+) is linked statically into the .wasm here, unlike the native DLLs.

## Browser shell (wb5, 2026-12-02)

**Result.** The game runs in a browser tab: boot, the title, a new profile and the main menu, rendered with WebGPU, 60
frames/s, served from a local packed copy of the user's disc. Headless Chrome 158 and Edge (both with a desktop GPU) run
the porttest boot script to the main menu; screenshots in build/web/shots/ (`shot_040s.png` is the main menu). Firefox is
not installed here: not tried. Batch report: batches/wb5.md.

### What the user runs

```
python tools/portbuild.py --data                       # once: the generated data of the native build (webbuild reuses it)
python tools/webbuild.py --browser --jobs 14 --link    # build/web/site/{index.html,deburn3.js,deburn3.wasm,serve.py}
python tools/webpack_game.py "Burnout 3 - Takedown (USA).iso"       # build/web/site/game/ (the trimmed XISO + manifest.json)
python build/web/site/serve.py                          # http://127.0.0.1:8000/  (Chrome / Edge 113+, Firefox 141+ on Windows)
```

`webpack_game.py` takes a Redump `.iso`, a trimmed XISO or an extracted folder, refuses any `default.xbe` that is not the
USA retail one (SHA-1 `2b25b18c...`), and writes `game/deburn3-assets.xiso` (714 files, 2,415 MB: everything but
`dashupdate.xbe` and `update.xbe`; ~2 s from a warm disk cache) and `game/manifest.json`. `--link` copies nothing: the
manifest names the user's image and serve.py serves it at the same URL (a Redump image works: disc.cpp finds the partition
at 0x18300000). An `--out` inside the repository but outside build/ is refused. The site folder is self-contained: copy it
anywhere with its `serve.py`. The output XISO is verified by `tools/xdvdfs.py` (now finds the partition base by itself:
`B3_ISO=<xiso> python tools/xdvdfs.py list`), by comparing every file's start / middle / end with the source image, and by
the native exe's own disc.cpp: `deburn3_wb5.exe` with `B3_ISO=<xiso>` reads 714 files, verifies the XBE SHA-1 and plays the
boot script to the main menu.

Page parameters: any `B3_*` name goes to the game's environment (`?B3_HTTPLOG=1`, `?B3_RES_SCALE=1`,
`?B3_INPUT=300:start,...`, `?B3_TESTSCRIPT=...`); `?log=1` POSTs every console line to serve.py's `/log`. The page checks
cross-origin isolation, `navigator.gpu` and an adapter, then `game/manifest.json`, and says what is missing in the status
box (not isolated: use serve.py / localhost; no WebGPU; no game data: run the pack step; no deburn3.js: build).

### Pieces

| File | What |
| --- | --- |
| tools/webpack_game.py | the pack step; its XISO writer (balanced directory trees, root first, no entry across a sector, `MICROSOFT*XBOX*MEDIA` at sector 32 and 0x7EC) is new; Python stdlib only |
| port/web/shell/serve.py | stdlib server: COOP same-origin + COEP require-corp (+ CORP same-origin), `.wasm` / `.js` / `.mjs` MIME, `Range` (206, suffix, open-ended, 416), game/manifest.json `link`, `GET /saves/` (JSON list), GET / PUT / DELETE `/saves/<path>` and `/deburn3.ini` into `<site>/saves/` and `<site>/deburn3.ini` (normalised, confined, no `..` / `\` / `:` / NUL; every other path is read-only), `POST /log`; 127.0.0.1 unless `--host`. tools/test_webserve.py: 40 checks |
| port/web/shell/index.html | canvas (`id="canvas"`, handed to the render thread), `Module._b3_wgpu_set_output_size(w, h)` on resize (CSS size x devicePixelRatio), status box, keyboard + Gamepad API polled every animation frame into `b3_web_pad` |
| port/web/shell/browser_env.js | `--pre-js` of the browser link: `B3_ISO=game/deburn3-assets.xiso`, `B3_*` page parameters into `ENV` |
| port/web/shell/browserio.js | `--js-library`: synchronous XHR (`b3_http_size / range / get / put / delete`) |
| port/web/platform/browserfs.cpp | the 256 KB block cache (LRU, 48 blocks = 12 MB, a miss after the previous block fetches 4 blocks at once, reads >= 256 KB go straight to the destination), the saves load at start-up, write-back, `__wrap_fopen` / `__wrap_fclose` |
| port/web/platform/win32.cpp | the seam (below) |
| port/platform/window.cpp | `#if __EMSCRIPTEN__`: `b3_web_pad` (page input -> `PortPadRead`, merged with scripted input as the SDL pads are) and the connected-pads mask |
| tools/webbuild.py `--browser`, tools/webdata.py `BROWSER` | the browser link (below) |
| tools/webbrowser_test.py | the scripted browser run (below) |

### Disc reads over HTTP: the seam

`disc.cpp` already reads one image file with positioned overlapped `ReadFile`s. In the web build those land in
`port/web/platform/win32.cpp`: `CreateFileA` of a read-only path under `game/` (browser only: `b3_is_browser()`, 0 under
Node, where NODERAWFS has the real files and nothing changes) returns a K_FILE with `remote` set instead of a descriptor;
its `ReadFile` (overlapped or not), `SetFilePointerEx`, `GetFileSizeEx` go to `BrowserRemoteRead` (a size by a 1-byte range
request). disc.cpp, gamefolder.cpp and everything above are untouched; `B3_ISO=game/deburn3-assets.xiso` is the only
configuration. The movies' `PortDiscExtract` copy to `cache/disc` was not reached (movies are not decoded yet, below).

- **Which thread.** `main()` runs on a worker (PROXY_TO_PTHREAD), but the static constructors run first, on the page's main
  thread: xbedata.cpp's `constructor(101)` reads `default.xbe` (4 MB) and the directory tree from the image, and
  `browserfs.cpp`'s `constructor(102)` loads the saves. A synchronous XHR with `responseType = 'arraybuffer'` is refused
  there ("not allowed from a document"), so browserio.js reads the body as text with `overrideMimeType('text/plain;
  charset=x-user-defined')` (one char per byte) on the main thread and as an arraybuffer on workers. Both work.
- **Cost.** 64 requests / 54.8 MB / 218 cache hits in the first 7 s (`?B3_HTTPLOG=1`, logs every 64 requests); a request
  to 127.0.0.1 is about a millisecond. Memory: the cache is 12 MB malloc'd lazily out of the fixed 256 MB.
- **Saves and settings.** serve.py's endpoints, as designed in pc-port-web-assets.md: at start-up `GET /saves/` lists the
  files, every `saves/...` and `deburn3.ini` is loaded into the in-memory file system (the game then uses ordinary file
  calls); when the game closes a file it wrote (`CloseHandle`, `fclose` through `-Wl,--wrap=fopen,--wrap=fclose`, the
  settings' `MoveFileExA` rename) the whole file is `PUT` back, `DeleteFileA` sends `DELETE`. Tested: PC SETTINGS >
  DISPLAY > resolution changed and confirmed -> `saves: deburn3.ini (708 bytes) stored on the server` -> the next page load
  `1 file(s) loaded` and the setting is back. The `fclose` path (xsave.cpp's profile saves) is linked but not exercised
  (the boot script plays without saving). **Not done**: the OPFS fallback for any other static server (without the
  endpoints the files stay in memory for the session, with a console line), Export / Import buttons.

### The browser link (`webbuild.py --browser`)

- `port__gfx__gfx_webgpu`: gfx.cpp compiled again with `-DB3_WEBGPU` next to the plain object (both in build/web/obj, so
  the Node link, which wb4 uses at the same time, never sees it: the browser link leaves out `port__gfx__gfx` and
  `port__web__gfx__nogpu`); `port/gfx/webgpu/*.cpp` (not in `portbuild.port_sources`, which the Windows build uses)
  compiled with emcc's `-isystem` of the emdawnwebgpu port (`emcc --cflags --use-port=emdawnwebgpu`, read once).
- Link: the Node flags with `-sENVIRONMENT=web,worker` and no NODERAWFS, `PTHREAD_POOL_SIZE=16`, `--use-port=emdawnwebgpu`,
  `-sOFFSCREENCANVAS_SUPPORT=1 -sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$GL`,
  `EXPORTED_FUNCTIONS=_main,_b3_wgpu_set_output_size,_b3_web_pad`, `EXPORTED_RUNTIME_METHODS=ENV`, `--pre-js
  browser_env.js`. Output `build/web/site/deburn3.js` / `.wasm` (5 MB), log `build/web/link_browser.log`, response file
  `link_browser.rsp`; `publish_site()` copies index.html and serve.py beside them. The shared flags (both links) gained
  `--js-library browserio.js` and the two `--wrap` options: inert under Node (checked: the Node build links, `porttest run
  --exe build/web/deburn3.js --gfx headless --scene mp_menu --scene boot` passes both). The generated files in
  build/web/gen are shared by both modes (same content): do not run two links at once.

### Scripted run: `tools/webbrowser_test.py`

```
python tools/webbrowser_test.py [--browser PATH] --script build/web/boot_menu_script.txt --wait 90 --shots 20,40,60
         [--keys 6:KeyZ,12:Enter] [--query "B3_CLASSIC_MENU=1&B3_INI=deburn3.ini"] [--out build/web/shots]
```

Starts the site's serve.py (127.0.0.1:8765, `--log`), headless Chrome / Edge with WebGPU and a DevTools port, a stdlib
WebSocket client for `Page.captureScreenshot` and `Input.dispatchKeyEvent` (no extra Python packages), and stops only those
two processes. `--script` copies a porttest-style script (port/platform/testscript.cpp, the macros of
config/porttest/scenes.toml expanded: build/web/expand_scene.py is a scratch helper) to `site/saves/_test/script.txt`,
which the game loads from serve.py at start and runs as `B3_TESTSCRIPT`; the script's `shot` commands are left out (the
screenshots are the browser's). Console lines get a `[seconds since the server started]` prefix in `console.log`.

Timings (headless Chrome, desktop GPU, server start = page load; the packed XISO read over loopback):

| t (s) | event |
| --- | --- |
| 1.1 | page loaded, manifest read, deburn3.js requested |
| 1.4 - 1.5 | image opened (2,303 MB: the XISO's partition), XBE SHA-1 verified, data image set up, WebGPU device ready, `graphics backend: webgpu` |
| 1.5 - 1.6 | frames 1-3 |
| ~6 | title (the three intro movies skipped by the script's A; the movies are black) |
| 18.8 | main menu (script `mark mainmenu`, frame 1035: title, START, name keyboard, Done, NO, YES) |

So: **about 1.5 s from page load to the first game frame, 18.8 s to the main menu with the script** (about 9 s to the
title when left alone; the movies are black but keep their length). Frame rate: 60 frames/s (the game is paced by
`requestAnimationFrame`; main menu ~30 draws / frame, the log shows `59-60 fps` throughout 3,000 frames). Edge: the same
(webgpu device at 2.2 s, main menu at 20.0 s). The main-menu screenshot matches the native baseline's layout (title logo,
four rows, ticker, Select / Change) minus the backdrop movie and the EA Trax box (movies black); a pixel comparison with
`build/porttest/refs/baseline/mp_menu/shot_mm_menu.png` was not made (the browser shot is the window's size, 1264 x 809
with bars; the baseline is the 640 x 480 internal image).

### Input and audio

- **Keyboard and gamepads** work: index.html maps them as the native window.cpp does (arrows = d-pad and left stick, Enter
  Start, Esc / Backspace Back, Z X C V = A B X Y, Space RT, Left Shift LT, Q / W = White / Black; standard-mapping gamepads
  onto ports 0..3, y negated) and calls `b3_web_pad(port, buttons, analogMask, lx, ly, rx, ry, connected)`; tested with
  DevTools key events through the title, the name keyboard and the profile dialogs. No SDL window is involved. Not done:
  the PC SETTINGS key remapping screen (needs SDL scancodes), rumble (`navigator.getGamepads()[i].vibrationActuator`), a
  fullscreen button.
- **Audio** is SDL3's Emscripten output (`audio: SDL3 output 'emscripten', 48 kHz stereo`); the scripted runs use
  `B3_AUDIO=null`. A real run needs a user gesture before the AudioContext starts (the browser's autoplay rule): the page
  does not yet resume it on the first key press / click, and latency / underruns were not looked at. Music (WMA) and the
  movies: the log says `XMV movie ... not decoded (black)` (the delay-load shim of wb1 reports the FFmpeg "DLL" missing in
  the wasm build too, despite FFmpeg being linked; `port/web/include/delayimp.h`): the next batch's first item, with the
  `PortDiscExtract` -> image reads change.

### Open

1. Movies and music (above); OPFS saves fallback and Export / Import for a plain static server; resume the AudioContext.
2. Race-state parity (wb4) and a race in the browser (not tried: the boot to the menu is what was run); pipeline-creation
   hitches (wb3's open item) show only as the first frames of each new screen.
3. Firefox / Safari not tried (Firefox is not installed here; Edge works).
4. A server that ignores `Range` (200 instead of 206) fails with a console line. A linked Redump image (7.8 GB) works
   through serve.py; the JS offsets are doubles, exact to 2^53.
5. serve.py binds 127.0.0.1 by default; `--host 0.0.0.0` exposes the saves endpoints and the disc to the network (no
   authentication).

### Other computers on the LAN (`--https`)

Over plain `http://<lan-ip>` a page is not a secure context: no `SharedArrayBuffer` (crossOriginIsolated false) and no
WebGPU, so the page stops with its status message. For another computer:

```
python build/web/site/serve.py --host 0.0.0.0 --https [--port 8000]
```

`--https` makes a self-signed certificate on first use with openssl (PATH, `/usr/bin`, or Git for Windows' usr/bin) in
`<site>/cert/` (cert.pem, key.pem, ips.txt: never the repository; made again when the machine's IPs change), with
subjectAltName `localhost`, `127.0.0.1` and every IPv4 address of the machine, and serves TLS with the stdlib `ssl`. It
prints the URLs (`https://127.0.0.1:8000/`, `https://<lan-ip>:8000/`). **One-time step per browser and address**: the
certificate is untrusted, so Chrome / Edge show "Your connection is not private": Advanced > Proceed to <address>
(unsafe); Firefox: Advanced > Accept the Risk and Continue. Tested: `webbrowser_test.py --host 10.0.0.46 --https` (headless
Chrome with `--ignore-certificate-errors`): `crossOriginIsolated=true secureContext=true webgpu=true`, the boot script
reaches the main menu at 19.4 s. `--host 0.0.0.0` also opens the disc image and the save endpoints to everyone who can
reach the port: use it on a trusted network only.
