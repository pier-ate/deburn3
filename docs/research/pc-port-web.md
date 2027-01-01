# PC port in a browser (WebAssembly + WebGPU)

Working notes for the browser build (batches wb1, wb2, ..). Sections are appended by the batch that learned them; read
the whole file before adding one. Background and the open legal / architecture questions: `pc-port-future.md` "In a
browser".

**Supported browsers (user decision, 2026-12-04):** Chrome, Edge and Firefox. **Safari is unsupported.** It runs,
but textures are missing (clean log, "BC textures native"). Don't spend work on it. The format / sampler switches
wb7 wrote for it stay inert.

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
  `Data | 0x80000000`, viewrender.cpp `pBits | 0xF0000000` -> the address itself).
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
7. MSVC extensions clang rejects: `__m128::m128_f32` (render2d/viewfrustum), the address of a returned temporary's member
   (physics/partdamage `&PartMatrix(3).row[3]`), a string literal passed as `void *` (buddyclient), Emscripten's xmmintrin.h
   naming a struct `__unaligned` (an MS keyword under -fms-extensions: renamed in the prelude), em_asm.h specialising
   both `wchar_t` and `unsigned short` (pre-included with wchar_t standing for its own type).

### Floating point

WebAssembly has round-to-nearest, keeps denormals and has no flush-to-zero: the game's SSE DAZ + FTZ
(main.cpp `_controlfp(_DN_FLUSH)`, xbdevice.cpp `_mm_setcsr(| 0x8000)`) cannot be applied; both calls are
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
not installed here: not tried.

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

## Race-state parity (wb4, 2026-12-02)

**Result.** Before: every race scene's state differed from the first race sample (the player car's position was NaN
from race step 1), five scenes failed a script wait after their races and burning_lap trapped. After: **all 13 scenes
run to their end** (`porttest run --full --against baseline --exe <web>/deburn3.js --gfx headless`: 13/13 PASS; the
shot verdicts are FAIL "no port shot" by nature of the headless backend), boot / driver_details / pc_settings_fe /
mp_menu **and split** are state-EXACT, and the race scene's state (camera, cars, traffic, extra, every sample at 1/60 s)
is identical to the native build's **for the first 15.7 s of racing** (race steps 1..943, through the pause menu);
the other race scenes match until their first sample at 5-13 s. What is left is under "Open" below.

### How it was found (reusable)

- `python tools/webstate.py SCENE --b <web>/deburn3.js` runs a scene with the native build (default
  build/port/deburn3_wb4n.exe, the no-asm native exe: its race state equals the asm build's for the whole race) and
  the web build in parallel with `B3_STATELOG=1 B3_STATELOG_V=1` (every 1/60 s step; port/render/interp.cpp now
  prints each race car's and traffic car's placement hash in the verbose lines) and prints the first differing
  sample, the fields (cam / cars / traffic / extra) and the cars whose placement differs. `--logs A B` compares two
  existing logs.
- Game-data dumps at given steps: script lines `wait steps>=N` (g_frameCount is the same in both builds; frame
  numbers are not) + `dump`; build/web/dumpcmp.py; the new-differences view (equal at step N, differing at N+1) names
  the data the diverging step wrote.
- Probes on both sides: `B3_WEB_DEBUG_SUBST=probe.json B3_WEB_OUT=build/web_probe python tools/webbuild.py --link`
  and `B3_PORT_EXE=deburn3_<x>.exe python tools/natdbg.py probe.json` (the no-asm native build with the same
  substitutions: `{"src/x.cpp": [[orig, replacement]]}`, printf lines; `extern "C"` declarations at file scope only;
  native stdout is block-buffered, so print ~4 KB of padding after the window). Comparing the two printouts names the
  first differing value inside a step.
- Writers of a memory range on the web side: an instrumented build (`B3_WEB_OUT=build/web_dbg
  B3_WEB_SRC_CFLAGS=-finstrument-functions-after-inlining
  B3_WEB_LDFLAGS=-sBINARYEN_EXTRA_PASSES=--pass-arg=max-func-params@24`) with port/web/platform/nantrace.cpp:
  `B3_NANTRACE=<va>:<len>:<from g_frameCount>` prints the JS call stack where a NaN first appears in the range,
  `B3_NANTRACE_MODE=change` where any dword changes (`B3_NANTRACE_MAX`). About 10x slower.
- `python tools/webscan.py` (clang's AST of the web build copies): ORDER-* (calls whose arguments' side effects
  depend on evaluation order) and F2U (float -> unsigned conversions) -> build/reports/webscan.tsv;
  `--write-fixes` regenerates port/web/f2u_fixes.json; `--warn` runs clang's -Wdangling / -Wuninitialized family ->
  build/reports/webscan_warn.tsv.
- `python tools/x86approx.py` (+ `--check`, `--libm`, `--qsort`): the CPU's RSQRTSS / RCPSS tables and their
  exhaustive check, the C library maths and qsort / rand of the native CRT against the web build's.
- `python tools/x87scan.py [exe]`: the native build's game functions that compute floats on the x87 (Open 1).

### Causes and fixes (in the order they were found)

1. **`__fastcall F(T *self, int /*EDX*/, float dt)` called through the XBE's vtables** (thiscall-shaped:
   `slot->Update(dt)`). On x86 the dummy EDX parameter costs nothing; on WebAssembly the caller's dt landed in the
   dummy and the real `dt` read 0. The player car's physics step ran with dt = 0, CPlayerCar_TyreBicycle computed
   `mass / dt` = inf and `0 * inf` = NaN: the player car was NaN from race step 1. Fix (tools/webdata.py): every code
   table target whose native decoration is fastcall (`@@YI`, `@name@N`) with two or more parameters gets a thunk
   without the dummy (`<name>__web_noedx`): Mvp_PlayerCarUpdate_117870, Mvp_CrashParts_123000, PoolCarUpdate,
   XhvVoiceChatGetRemoteTalkers, XhvVoiceChatSetMaxPlaybackStreams.
2. **A negative float converted to unsigned char** (carcontrols.cpp CCarControls::Pack / PackFull:
   `analog -= (unsigned char)(pedal * -31.0f)`, the decompiled form of the game's `+31`). x86 converts through a
   32-bit int (-31 -> 225, and `-= 225` adds 31); WebAssembly's unsigned conversion gave 0. Every throttle that went
   through the replay snapshot packing read back 0 (race step 272 diverged). Fixed by a web substitution, then by the
   general F2U rule below.
3. **float -> integer conversions in general.** UBSan (`-fsanitize=float-cast-overflow`, a web debug build) found
   NaN -> int in ai/aiavoidance (7 sites), -2.8 -> unsigned short (ai/aiplanner), 265.4 -> unsigned char (corona), NaN -> unsigned
   (render/glowsprites). VS 2022 x86 (tools/x86approx/f2i.c): signed types and narrow unsigned types go through cvttss2si
   (out of range / NaN -> 0x80000000, then the low bits), unsigned int through a 64-bit conversion (wraps). Fixes:
   `-mno-nontrapping-fptoint` (LLVM then lowers fptosi with a range check that yields INT_MIN, x86's value, instead
   of the saturating trunc_sat), and port/web/f2u_fixes.json: the 79 float -> unsigned sites of the tree get the
   native intermediate cast in the build copy (`(unsigned char)(x)` -> `(unsigned char)(int)(x)`, unsigned int via
   `(long long)`); webbuild applies them by line / column with a text check and lists sites whose text moved.
4. **bool bytes holding other values** (UBSan: effectsmanager.cpp 16, audio/trackaudio 2..7): MSVC tests the byte (`test al,al`),
   clang assumes 0 / 1. `-fno-strict-bool=nonzero`.
5. **RSQRTSS / RCPSS are estimates on x86**, exact in Emscripten's xmmintrin.h. CVec4::NormaliseFast (0xFF030) and
   four other sites use `_mm_rsqrt_ss`. port/web/include/xmmintrin.h wraps Emscripten's and maps the four
   intrinsics onto port/web/include/x86approx.h: table lookups of this machine's Intel CPU (RSQRTSS depends on the
   exponent's parity and the top 10 mantissa bits, RCPSS on the top 11: 2 x 2048 entries in x86approx_table.inc,
   written by tools/x86approx.py; `--check` compares the emulation with the hardware for all 2^32 inputs, default
   MXCSR and DAZ + FTZ: 0 mismatches). AMD CPUs estimate differently, so the native build itself differs between
   vendors here.
6. **C library maths.** VS 2022's x86 CRT computes the float functions in double and rounds once: `powf(x, y)` ==
   `(float)pow((double)x, (double)y)`, likewise atan2f / expf / logf / acosf / atanf / log10f (tools/x86approx.py
   --libm: 0 of 256 sample blocks differ); musl's float versions differ in the last bit for ~0.06 % of powf inputs
   (the camera tuning's `pow(cp, 1.2f)`, the gamma ramp, render/zoomblur) and 6 % of atan2f. port/web/platform/webmath.cpp
   defines those functions (and sinf / cosf / tanf / asinf) as the double forms (an object's definition wins over
   libc.a). The double functions agree (sin / cos / tan / atan2 / acos / asin / pow / log10 / sqrt / fmod) except
   sin / cos / tan of |x| > ~2^21 (argument reduction; no game angle is that large).
7. **qsort and rand.** qsort is unstable; the order of equal keys is the library's. The game sorts with equal keys
   (EntityBankUpdate's physics sweep, the AI sort entries, effects particle lists, vehicles by distance): musl's
   order differed from MSVC's (swapped particle entries and racer slots in the dumps). rand(): musl's sequence is not
   MSVC's LCG (audio/trafficaudio's breaker sounds). port/web/platform/msvcsort.h implements the UCRT's quicksort as
   documented (median of three, selection sort for 8 elements or fewer, smaller partition first, explicit stack) and
   the per-thread LCG; msvccrt_sort.cpp installs them. `x86approx.py --qsort`: 200,000 random arrays full of equal
   keys sorted identically, 101,000 rand values equal.
8. **A pointer into a returned temporary used after its full-expression** (partdamage.cpp `PF_ROWS` /
   `PF_VROWS(dst, Func_129640(..).row)`: clang -Wdangling). MSVC leaves the temporary's slot alone; clang reused it,
   so the detached parts' hinge rotations were the identity (race state from 11.5 s: `extra`). Web substitution:
   the macros copy the source into a local array inside its own full-expression first.
9. **An out-of-bounds read the game does** (sprites.cpp FeTextRectsA: `g_2dCorners[n] = g_2dCorners[n - 1]` with
   n == 0 when a caption starts with an invisible glyph: burning_lap). x86 reads the 8 bytes before the array;
   WebAssembly trapped, because the unsigned `n - 1` made a 0xFFFFFFF8 address operand that the load's constant offset
   does not wrap. Web substitution: the address computed as an integer (base - 8, the same neighbouring global as on
   x86, since both arrays sit at their Xbox addresses).

### Checked and not (yet) a cause

- **Argument evaluation order** (lead from wb1): tools/webscan.py lists 59 ORDER-* sites with side-effecting calls in
  two arguments; none draws random numbers or reads a stream twice in one argument list (field accessors returning
  values, two `SocketInAddrGetText` in one online report line, the front end's tally helpers). No fix was needed for
  what diverged; the report is the place to look when a divergence involves two calls in one argument list.
- **DAZ / FTZ**: after the fixes above no dword of the data range differs as "denormal on the web, 0 natively" at the
  dumped race steps (the remaining zero-vs-tiny pairs are w lanes holding integers). wb1's sighting (effects records
  `-0.0` vs `0x800AF57D` at the race start) is gone with the fixes above. Emulating FTZ would mean flushing after
  every f32 / f32x4 instruction (a binaryen pass, a few % of speed); not needed for what is measured so far.
- g_graphicsManager+0x62C / +0x64C (wb1 lead 1) and +0x80C.. / +0x9C..: w lanes of matrices (natively stack
  garbage), never read as x / y / z. g_loadQueue's vtable entries no longer differ. g_netComms+0x83CC (0x148 vs
  0x4000) is the null network's socket answer, not simulation state.
- **w lanes** in general: many CVec4 w lanes differ (`CVec4 dtv; dtv.x = ..` leaves w unset; stack garbage natively).
  Length / Dot / Normalise use x, y, z only; the state hashes skip w; no difference traced to one.

### Open

   **Correction (2027-01-01, the 64-bit build):** the x87 does not compute with 53 bits in a race. The game sets it to float precision
   (`_controlfp(_PC_24)`, `src/assets/main.cpp`; control word 0x7F read from the running game), so excess precision is not the reason. In the
   64-bit build, which had late differences in the same scenes, all of them came from one line of `CVehicle::SuspensionStep`: in
   `(fabs(sideways) + 1.0f) * m_mass * ..` MSVC does the addition on the x87, rounded to float, and the rest in double. Rounding that
   one sum (`port/x64/fixes.py`, `vehicle/playercarphysics.cpp`) made every scene equal. Not tried in the web build yet; do that before
   the proposal below.
1. **x87 arithmetic in the native build** (the race scene from 15.73 s, race step 944). AI car 4 (0x6754B0) is
   in its crash step (Mvp_CrashParts_123000 -> CVehicle::Func_123FD0 -> contact impulses); the change trace and probes
   on both sides show the torque one unit in the last place off after Func_123FD0. The native disassembly of the
   impulse helper Func_106720 (deburn3_wb4n.exe 0x1A13AE) shows why: VS 2022 at /O1 calls CVec4::Dot out of line,
   receives its float in ST0 and goes on with `fadd [1/m]; fdivr; fstp` on the x87 (53-bit), so `denom` is never
   rounded to float; the web build rounds every step. Emulating that one body in double made things worse (the same
   function is inlined at other sites and computed in SSE there: the x87 use is per call site). `python
   tools/x87scan.py` lists the native build's game functions with x87 arithmetic: 128 functions, 218 instructions.
   **Proposal (native side, changes the baseline):** keep game float maths off the x87 in the port build, the way
   tools/portnoasm.py made maths.h's float helpers `__forceinline` (force-inline CVec4::Dot / Length / LengthSq and
   the other float-returning vec4.h / matrix.h members in the port's build copies, or build those TUs with an option
   that avoids x87 returns), re-baseline, and compare again: the web build is the pure-f32 reference then.
   The other race scenes (road_rage from 5 s, crash 13 s, grand_prix / eliminator / burning_lap / world_tour 9 s,
   face_off 10 s) were not traced one by one; x87 sites are the first suspect.
2. `-Wsometimes-uninitialized` / `-Wuninitialized` (23 sites, build/reports/webscan_warn.tsv): stack garbage reads
   give build-dependent values (front-end widgets, audio/trafficaudio, fx C_vt_003B122C, trafficmodels' `unset` default arm,
   gamemodes/onlinemode `result`); none traced to a state difference yet.
3. src/ bugs to fix at the source (behaviour the native build gets by luck; not edited here): physics/partdamage's PF_ROWS /
   PF_VROWS dangling pointer (copy into a local `CMatrix`), vehicle/carcontrols's `(unsigned char)(pedal * -31.0f)` (write the
   game's `+ (unsigned char)(pedal * 31.0f)`), FeTextRectsA's `n - 1` read at n == 0 (guard `n > 0` as stylisedtext2d.cpp's
   twin does), the fastcall dummy-EDX signatures (declare them as the thiscall members they are).

## Movies, sound, Firefox and the saves fallback (wb6, 2026-12-02)

**Result.** XMV movies play in the browser (EA logo, Criterion logo, the Titles movie and the menu backdrop), sound reaches
Web Audio with no underruns, Firefox 161 renders the game (it was a black screen), saves have an OPFS fallback with Export /
Import. Link into a folder of your own: `python tools/webbuild.py --browser --link --site
build/web_wb6/site` (`$B3_WEB_SITE` too; `$B3_WEB_OUT=build/web_wb6` moves obj / gen as well, copy `build/web/{obj,gen,xsrc,
xdata,xinc}` there first with `cp -a` so the compile is up to date: 20 s instead of a full build), then `python
tools/webpack_game.py <xiso or iso> --out build/web_wb6/site/game --link` (no second copy of the disc).

### Movies

The "FFmpeg DLL missing" shim was never the problem (`port/web/include/delayimp.h` always succeeds; the decoder is linked in).
`b3xmv_open(path)` wants a `FILE *` on a real path, and `PortMapPath` made it a copy of the movie under `cache/disc`
(`PortDiscExtract`), which does not work in the browser. Now `XMVDecoder_CreateDecoderForFile` (port/platform/xmv.cpp, web
only) hands it the path `"\x01b3disc:<xbox path>"`, and `__wrap_fopen` (port/web/platform/browserfs.cpp, the same `--wrap`
as the saves) turns that into a `fopencookie` stream whose read / seek / close are `PortVfread / PortVfseek / PortVfclose`
(port/platform/disc.cpp: positioned reads of the image, then the 256 KB block cache over HTTP range requests). Nothing is
copied into browser storage; seeks inside a movie are range requests. Checked in headless Chrome (build/web_wb6/t1):
englis30.xmv (EA) 640x480, 3634 ms, 30 fps; cri_rw30.xmv; Titles30.xmv (57 s, the racing montage; screenshots
shot_004s.png, shot_044s.png), `0 late frames dropped`. The soundtracks are not in the XMV files (the game plays them as
movie.xwb entries), so they come through the mixer.

### Sound: an AudioWorklet fed from a ring in the wasm memory

SDL3's Emscripten audio runs the callback on the page's main thread (a ScriptProcessor), which would call the mixer next to
a game thread that holds its locks; so the web build does not use it. `port/audio/mixer.cpp` `StartSdl()` (web only) calls
`B3WebAudioStart(&Mix)` (port/web/platform/webaudio.cpp, `port/web/shell/webaudio.js`):

- the **mixer thread** (a pthread of its own) writes 48 kHz float stereo into a 16,384-frame ring (a static array in the wasm
  memory, which is a SharedArrayBuffer) in 128-frame chunks and keeps it filled to 2,048 frames (`$B3_WEB_AUDIO_FILL`);
- an **AudioWorkletProcessor** (created from a Blob URL on the page, one `postMessage` with the SharedArrayBuffer and the
  addresses) reads it with `Atomics` on a 16-word control block (write index, read index, underruns, blocks processed, the
  smallest ring fill, peak, RMS, non-silent blocks); no wasm and no message traffic in the worklet;
- while the AudioContext is **suspended** (no user gesture) or the worklet is not running, the thread mixes and drops at the
  wall-clock rate, like the null output, so the game's voices and streams keep finishing; it resynchronises to the worklet's
  read index when the worklet starts;
- `index.html` resumes the context on the first pointerdown / keydown / touchend / click and shows "Click here (or press a
  key) to enable sound" until it runs (`navigator.userActivation` also triggers it); `window.b3AudioStats()` returns the
  measurements; gamepad buttons alone are not user activation in browsers, so a pad user clicks once.

Measured (headless Chrome 158, an unscripted run through the three movies and the menu, `tools/webbrowser_test.py --audio`):
state running after 1.8 s, base latency 10 ms, output latency 40 to 56 ms, ring fill 1,800 frames on average (min 640), **0
underruns in 14,800 worklet blocks (40 s)**, peak 0.27, RMS 0.016 to 0.07, 10,500 of 14,800 blocks non-silent (music and the
movie soundtracks). Firefox 161 (visible window): 0 underruns in 16,700 blocks (45 s), fill 1,700 average (min 1,152), output
latency 43 to 59 ms, peak 0.27, RMS 0.07. Total latency to the speakers is about the ring fill (2,048 frames = 43 ms) plus the
browser's output latency: ~90 to 100 ms. The first Firefox run showed 50 underruns in 30 s while a Windows build was
compiling on the same machine (the mixer thread is a normal-priority pthread: CPU starvation shows as underruns, not
silence); `$B3_WEB_AUDIO_FILL=4096` doubles the margin. The gesture path: `--gesture` leaves out Chrome's autoplay flag; a
DevTools key press at 10 s took the context from `suspended` (hint visible) to `running` (hint hidden), 0 underruns after.
Scripted tests keep `B3_AUDIO=null` (the test tools add it unless `--audio`).

### Firefox: the black screen was the far plane

Firefox 161 on Windows needs a visible window (`firefox --headless` finds no WebGPU adapter: "no graphics adapter"); with one,
`navigator.gpu` works, `crossOriginIsolated` is true, every thread / OffscreenCanvas / `requestAnimationFrame` path works,
and wb5's build showed black (the same on macOS: coordinator's report). Install: the release installer unpacked with 7-Zip
(`7z x setup.exe`: `core/` is the whole browser) into `D:/Tools/firefox`, no registry, no system-wide change;
`tools/webfirefox_test.py` drives it over WebDriver BiDi (stdlib WebSocket client from webbrowser_test.py;
`browsingContext.captureScreenshot`, `script.evaluate`; a throw-away profile with `dom.webgpu.enabled`) and kills only its own
process tree.

Bisect (each step one run, ~25 s; the diagnostics are env vars the page passes through, `?B3_WEBGPU_TESTCLEAR=<n>` etc.):
the presentation path is fine (solid colour 1, the back buffer cleared to magenta 3 shows through the post chain and the
blit); the game's draws are all valid (`B3_WEBGPU_ERRSCOPE=1` wraps each Tick in validation / out-of-memory / internal error
scopes: Firefox reports a deliberately invalid probe buffer, nothing else) and all recorded (`B3_WEBGPU_TRACE=1`: 726 draws
recorded, none skipped); a draw with the game's state but a full-screen-triangle vertex shader shows (5), the game's vertex
data with a minimal vertex shader shows (6 to 12), the game's vertex shader with a magenta pixel shader does not (4). Then
the vertex shader itself: `B3_WEBGPU_TESTCLEAR=20` loads `saves/_test/vs.wgsl` as the vertex shader of every draw (edit the
file, reload, no rebuild) and `TRACE=2` dumps shader texts; gates on `select(2w, 0.5w, <expr>)` and probes that return a
value as the colour (`TESTCLEAR=21`, read the pixel) showed `r12.w = c191.w = 0.1`, `r12.z = 1.678e7 = 2^24 - 1` and
`pp.z > pp.w` for the movie quads. The Xbox pretransformed shader puts a vertex on the far plane exactly (screen z =
16777215 of 2^24, w 0.1): `p.z * xd[0].z * w` is `w` to a rounding error, and Naga's code (both D3D12 and Metal) rounds it one
ulp past `w`, so the **primitive is clipped** (z > w); Tint's does not. The fix is in the emitter (port/xd3d/shadergen_wgsl.cpp
`kWScreenToClip`): `if (w > 0.0) { z = clamp(z, 0.0, w); }` (a valid vertex has z / w in [0, 1]; the HLSL path is untouched).
Chrome renders the same; the Windows suite is 13/13. Everything else the game does in Firefox (menus, movies, the profile
screens, the main menu from the boot script at 24 s) renders; the screenshots are in build/web_wb6/ff27 and ff28.
The other things wb3's report had as suspects were not at fault: `unorm8x4-bgra` vertex attributes, BC textures (`NOBC` still
black before the fix), the 8 inter-stage varyings, dynamic uniform offsets, `arrayStride: 0` constant stream.

### The saves fallback (a server without serve.py's endpoints)

`serve.py --no-saves` makes `/saves/` and `/deburn3.ini` 404 / 405 (a plain static host that still sends COOP / COEP).
`index.html` then (`prepareStorage`) lists the browser's OPFS directory `b3saves/`, and writes every file into the game's
in-memory file system in `Module.preRun` (before the static constructors that load the saves); `Module.FS` is exported
(`-sEXPORTED_RUNTIME_METHODS=ENV,FS`). When the game closes a file it wrote, `b3_http_put` (browserio.js) tries the server
once, and on a refusal switches to OPFS: `b3_opfs_put` / `b3_opfs_del` are **proxied to the main thread** (the game's pthread
never returns to its event loop, so an async OPFS write started there never completed; the first version of this lost the
files), copy the bytes before returning and write with `createWritable`, one promise chain per path. Console: `saves: no
server endpoint: the browser's storage (OPFS), N file(s) loaded`, `deburn3.ini (708 bytes) stored in the browser (OPFS)`,
`saves: OPFS wrote deburn3.ini`. Tested in Chrome with the PC settings script: the ini lands in OPFS (708 bytes), and a second
page load reports `1 file(s) loaded` and `settings: deburn3.ini`.
**Export saves / Import saves** (two small buttons, top right, faint until hovered): Export zips `saves/**` and `deburn3.ini`
from the live in-memory file system (whichever backend stores them) as `deburn3-saves.zip` (stored entries, CRC-32); Import
reads a zip (stored or deflate through `DecompressionStream('deflate-raw')`), keeps only `deburn3.ini` and `saves/...` paths
(no `..`, no `_test/`), writes them with serve.py PUT or into OPFS, and reloads. `window.b3Saves` exposes `makeZip / readZip /
gameFiles / storeFile` (the round trip was checked in the test: 1 file -> 721-byte zip -> the same file). `?scripturl=<url>`
puts a test script into `saves/_test/script.txt` for servers without the endpoints (webbrowser_test `--no-saves`).

### Tools and switches added

- `tools/webfirefox_test.py` (`--visible`, `--url`, `--eval-file`, `--wgsl-file`, `--fs-save`, `--no-saves`), `tools/webbrowser_test.py`
  `--audio --gesture --eval --profile --no-saves` (give a Chrome profile an absolute path: a relative `--user-data-dir`
  silently made the page never load).
- `?B3_WEBGPU_TESTCLEAR=1|3|4|5|6|7|8|9|10|11|12|20|21`, `?B3_WEBGPU_ERRSCOPE=1`, `?B3_WEBGPU_TRACE=1|2|3` (port/gfx/webgpu/wgpu_exec.cpp,
  all inert when unset): the bisect tools above; 1 = a solid colour per second, no picture.
- `webbuild.py --site DIR` / `$B3_WEB_SITE`; `serve.py --no-saves`.

### Open

Safari; rumble; the audio latency could drop with a smaller `$B3_WEB_AUDIO_FILL` (not tried: only 2,048 was measured); a gamepad-only user needs one click for sound; Firefox headless on Windows has no adapter
(use `--visible`); the movies' `0 audio track(s)` (the game's own soundtrack path) was not listened to, only measured.

## Firefox freeze (wb7, 2026-12-03)

**Symptom** (user, Firefox on macOS and Windows): the game shows for a few seconds, then the canvas stops updating (macOS:
the last picture stays; Windows here: the canvas goes black) while the game keeps running at 60 fps, every present gets
a surface texture, no WebGPU error. A window resize shows one frame. Sometimes it works after reloads.

**Cause.** A garbage collection on the page's main thread. Emscripten hands the canvas over twice: `transferControlToOffscreen`
on the main thread -> the game's pthread (PROXY_TO_PTHREAD), then the render thread's `pthread_create` with
`emscripten_pthread_attr_settransferredcanvases` sends it back through the main thread to the render pthread. The main
thread is left with transferred (neutered) OffscreenCanvas objects nothing references. When Firefox 161 collects them
(a full GC: big typed-array allocations, e.g. the in-memory file system growing for a written file; otherwise whenever the
GC decides, hence "after a few seconds, sometimes not"), the canvas element no longer shows what the render worker's WebGPU
context presents. Chrome / Edge are not affected.

**Fix** (port/web/shell/index.html, before deburn3.js loads): `Worker.prototype.postMessage` is wrapped on the main thread
and every OffscreenCanvas in a transfer list is pushed to `window.b3KeptOffscreen` (2 objects for this game), so they
live as long as the page. No wasm change. `?B3_KEEPOFFSCREEN=0` turns it off (to show the bug).

**Measured** (Firefox 161, Windows, visible window; `tools/webfreeze.py`):

| run | before (no fix / `B3_KEEPOFFSCREEN=0`) | after |
| --- | --- | --- |
| race script (`build/porttest/refs/baseline/race/script.txt`, with its `shot` read-backs) | 4/4 + 3/3 + 2/2 froze at 8-9 s (the title shots: 25 PNG files of 3.6 MB into MEMFS) | 4 runs x 200 s: no freeze through menus, the race and the pause menu (2 runs flagged at the pause menu, see below) |
| race script without `shot` | 2/2 froze at ~31 s (the race loading screen) | (covered by the row above) |
| main-thread GC stress (`--js-at "5:<allocate 60 x 7.3 MB>"`, title screen) | 2/2 froze, 2/2 with `B3_KEEPOFFSCREEN=0` | 4/4 OK (GC at 5, 12, 20 s) |
| no script (intro movies, title, attract), 120 s | | 3/3 OK |

The two "froze" flags of the after-row were the race's PAUSED menu (a still picture for > 4 s while the game is paused;
the same script's other two runs passed through it; a `--keep-going` run confirmed the picture changes again after it).

**How it was found** (each step one Firefox run, 25-60 s; the repro is deterministic, which made bisecting cheap):
1. `webfreeze.py` with the race script: 100 % freeze at the title's `shot` lines; Chrome (same tool, `--browser chrome`): none.
2. `B3_WEBGPU_TESTCLEAR=1` (solid colour per second) froze the same way: presentation, not content. `B3_WEBGPU_SKIP=1/2/4/128`
   (no draws / uploads / clears / colour clears): still froze. So not the game's GPU work.
3. Read-backs alone (`B3_WEBGPU_TESTREAD`, render-thread side, at a frame boundary or inside a frame; `B3_WEBGPU_TESTGREAD` /
   `TESTGREADMID`, the game thread waiting for them as the shot does), animation frames without a game frame
   (`B3_WEBGPU_TESTGAP`), resource lifetime (`B3_WEBGPU_TESTFREE`: no destroy / leak textures / leak buffers), surface
   reconfigure every frame (`B3_WEBGPU_RECONFIG=1`), Firefox's `dom.webgpu.allow-present-without-readback=false`, a
   1.5 s main-thread busy loop, an opacity toggle on the canvas every animation frame, keeping the main thread's GPUAdapter:
   none changed anything.
4. Writing the shot's 3.6 MB files without the read-back (`B3_WEBGPU_TESTFS`) froze it at the title. Those writes are proxied to
   the main thread (MEMFS): allocating 60 x 7.3 MB typed arrays on the main thread from the test tool (`--js-at`) froze it as
   well, small-object garbage did not: a full GC.
5. Holding every OffscreenCanvas the main thread transfers (game page) fixed it: GC stress 4/4 OK, 2/2 frozen with the
   switch off. A standalone page (build/web_wb7/site/repro.html: worker + transferred canvas + main-thread allocations;
   `?drop=1` drops the main thread's OffscreenCanvas reference, `?hops=2` routes the canvas through a second worker and back
   through the main thread) is not a minimal repro: with one hop it never froze (GC or not, reference kept or not); with
   two hops its canvas went blank within seconds even without a GC and with the references kept. The game's two-hop
   hand-over (Emscripten's own messages) does show the GC dependence above, so the fix is measured on the game itself.

**Tools and switches added** (all inert unless set):
- `tools/webfreeze.py`: N runs of the page in a visible Firefox (or `--browser chrome`), screenshot + `Module._b3_wgpu_frames()`
  (new export: the render thread's executed presents) every `--interval` s; FROZE = the canvas area pixel-identical for
  `--stale` s (`--stale-blank` 12 s for a one-colour picture: fades and loading are black) while the counter advances;
  `--script` (`--drop-shots`), `--query`, `--js-at T:CODE`, `--keep-going`, `--save-every`, `--path` (another page on the
  site), `--moz-log`, `--extra-pref`, `--fresh`; prints `SUMMARY: N runs, M froze`. In Git Bash set `MSYS_NO_PATHCONV=1`
  for `--path /x.html`.
- wgpu_exec.cpp: `B3_WEBGPU_TESTGAP=N`, `B3_WEBGPU_TESTREAD=N` (+ `TESTREADMODE` 1 no map, 2 inside the frame, 4 then a
  6-frame gap), `B3_WEBGPU_TESTFREE=1|2|4|8`, `B3_WEBGPU_RECONFIG=n`, `B3_WEBGPU_KEEPALIVE=1` (every animation frame presents,
  re-showing the last picture from a copy when the game has no frame: off by default, it was not the cause); the device
  start-up logs one `compat:` line (BC, the switches below, surface format, adapter).
- wgpu_backend.cpp: `B3_WEBGPU_TESTGREAD=N`, `B3_WEBGPU_TESTGREADMID=N`, `B3_WEBGPU_TESTFS=N` (game-thread read-backs / file
  writes for 25 frames).
- Format / sampler switches written before the Safari work was dropped (inert unless set; not tried in Safari):
  `B3_WEBGPU_RGBA=1` (RGBA8 textures with swapped bytes), `B3_WEBGPU_NOMIPS=1`, `B3_WEBGPU_SAMPLER=1|2|4|8`,
  `B3_WEBGPU_NOBGRAVTX=1` (no `unorm8x4-bgra` vertex format: CPU conversion), `B3_WEBGPU_UPLOAD=1` (staging buffer +
  copyBufferToTexture). Always on: textures get at most floor(log2(max(w, h))) + 1 levels (a larger count is a WebGPU
  validation error).

**`game/` after `webbuild --site`.** The link never touches `<site>/game` (checked: several relinks of build/web_wb7/site kept
game/manifest.json). Two guards now: webbuild remembers game/manifest.json before the link, restores it if it is missing
afterwards and prints what game/ holds (or the webpack_game command when there is none); `webpack_game.py --link` refuses a
source that is the output folder's own deburn3-assets.xiso (it used to delete the image it was asked to link to).
The cause of the empty build/web_main/site/game on 2026-12-02 was not found.

## Performance (wb8, 2026-12-04)

**Result.** Races hold 60 frames/s in Firefox 161 and Chrome on this PC (i7-13700K, RX 9060 XT, a 180 Hz display) at an
internal resolution of 1719x1289: Firefox went from 39 presents/s (89 % of frames late) to a steady rate with 1.6 % of
frames one animation frame late, Chrome from 4-14 % late frames to 0.7 %. The game thread was never the problem (3 ms of
work per frame in both browsers); the costs were the render thread's per-draw WebGPU calls in Firefox, a too-tight GPU
back-pressure limit, and the game's frame limiter, whose waitable-timer sleeps woke up to a Windows timer tick (15.6 ms)
late in a browser worker.

### How it is measured

- `?B3_WEB_PROF=1` (any page parameter is a game setting): every 120 presents the page log gets
  - `prof gt` (game thread, wgpu_backend.cpp): the frame from the end of one Present's wait to the next Present, split into
    *busy* (CPU) and *blocked* (WaitFor* / Sleep of the win32 layer: the frame limiter's timer, the game's own waits), the
    draws' recording, waits for room in the command ring, disc reads (browserfs.cpp: the whole read with its lock, and the
    synchronous XHRs), the wait for the render thread in Present, frames of the game's 30 Hz scenes, late frames, and how
    late the limiter's timer woke up (win32.cpp `b3_prof_timer`);
  - `prof rt` (render thread, wgpu_exec.cpp): presents/s (average, from the 99th-percentile and the longest interval), the
    executor's CPU time per frame (every animation-frame task between two presents), the draws' share, draws / writeBuffer
    calls and bytes / submits per frame, pipelines and bind groups created and their ms, the GPU latency (a present's submit
    to its `onSubmittedWorkDone`), animation frames skipped by the in-flight limit or with no game frame ready, the
    animation-frame interval;
  - `prof iv`: every present interval of the window in 0.1 ms, **divided by the frame's vertical blanks**. The game runs
    some scenes at 30 Hz on purpose (crash cameras, takedown replays: `D3DRS_PRESENTATIONINTERVAL` 2, natively too; see
    port/xd3d/device.cpp `BlanksPerSwap`), so a 33.3 ms interval there is on time. `PresentPayload::blanks` carries it.
- `python tools/webprof.py <console.log> [--from MARK|S] [--to MARK|S] [--fields]`: frames, average fps, the 1st- and
  0.1th-percentile and minimum fps, the share of intervals over 17.5 ms, the longest run of them, and the averages of the
  gt / rt fields, between two script marks (default `race_hud` .. `bench_end`); `presents/s (wall)` is the undivided rate.
  `--cpuprofile F ..` summarises DevTools CPU profiles (self and inclusive time per function).
- `tools/webbrowser_test.py --cpuprofile T0,T1 [--cpu-interval US]`: the DevTools sampling profiler on every worker (game
  thread, render thread, mixer, the pool) from second T0 to T1, `<out>/cpu_<n>.cpuprofile` (function names come from
  `--profiling-funcs`).
- The benchmark: build/web_wb8/bench_race.txt, the race scene's script (boot, new profile, single event) without its shots
  and pause menu, then 60 s of race steps with RT held (`race_hud` at race step 540 to `bench_end` at 4140; ~62 s of wall
  time). Chrome: `webbrowser_test.py --script .. --query "B3_WEB_PROF=1&B3_RES_HEIGHT=1289" --size 1760,1400`; Firefox:
  `webfirefox_test.py --visible` with the same query and `--size 1600,1300`. `B3_RES_HEIGHT` fixes the internal
  resolution (1719x1289, the user's report: 1718x1289) whatever the window.

### Where the time went (race window, 1719x1289)

| | Firefox before | Firefox after | Chrome before | Chrome after |
| --- | --- | --- | --- | --- |
| game thread: CPU per frame | ~3 ms | 2.6 ms | ~3 ms | 2.7 ms |
| game thread: limiter timer waits that woke > 2 ms late, per 120 frames | ~95, up to 16 ms (once the executor was fast: `B3_WEB_PACE=0`) | none (no timer waits) | 2-5, up to 15.4 ms | none |
| render thread: executor CPU per frame | 14.8 ms (p99 23.9) | 6.2 ms (p99 7.4) | 5.1 ms | 3.6 ms |
| of it, the draws | 14.4 ms | 4.3 ms | 4.8 ms | 2.9 ms |
| writeBuffer calls per frame | 1,049 (one per draw, 9 MB) | 1-2 (7.3 MB) | 1,049 | 1-2 |
| GPU latency (submit -> work done) | 31.6 ms | 21.6 ms | 4.0 ms | 6.1 ms |
| animation frames skipped by the in-flight limit, per 120 presents | 247 | 0.8 | 0.2 | 0 |
| disc reads on the game thread | 0.01 ms / frame | 0.01 | 0.01 | 0.01 |

Draws: ~1,050 per frame in the race (the user's log: ~1,100), 114 k vertices. Changing the internal resolution to 640x480
changed nothing measurable in Firefox (1.8 % late frames, GPU latency 21.6 ms): on this GPU the post chain and the fill
are not a factor. The GPU latency in Firefox is a pipeline delay of its GPU process (~21 ms whatever the load), not GPU
work. The DevTools profile of Chrome's game thread (15 s of race): 83 % waiting, the rest spread over the game, the
recorder (`Submit` / `DrawImpl` 8 %) and `emscripten_get_now`; `EMULATE_FUNCTION_POINTER_CASTS` thunks are present but
small. The mixer thread uses ~9 % of a core (muted) and is not on the frame's path.

### Frame rates (race window; fps per 60 Hz blank, see above)

| Run | avg | 1 % low | 0.1 % low | min | intervals > 17.5 ms | longest run |
| --- | --- | --- | --- | --- | --- | --- |
| Firefox, wb7 build (raw intervals, 30 Hz scenes not divided) | 39.3 (39.1 presents/s) | 22.1 | 16.5 | 9.5 | 89.4 % | 165 |
| Firefox, wb8 build, all three changes off | 48.8 | 34.6 | 20.0 | 10.1 | 69.8 % | 26 |
| + batched uploads and state (`B3_WEB_PACE=0 B3_WEBGPU_INFLIGHT=2`) | 59.2 | 30.0 | 16.6 | 8.1 | 19.8 % | 7 |
| + render-thread pacing (`B3_WEBGPU_INFLIGHT=2`) | 59.8 | 46.9 | 24.5 | 11.2 | 9.0 % | 3 |
| + in-flight limit 3 (the defaults now) | **59.9** | **51.5** | 34.4 | 12.7 | **1.6 %** | 2 |
| the same at 640x480 internal | 59.9 | 51.3 | 35.0 | 11.9 | 1.8 % | 2 |
| the same with 60 Hz animation frames (`layout.frame_rate=60`) | 59.7 | 31.5 | 29.9 | 10.8 | 9.3 % | 2 |
| Chrome headless, wb7 build (raw) | 54.5 | 29.8 | 23.8 | 17.5 | 14.3 % | 121 |
| Chrome, all three changes off | 59.9 | 44.8 | 30.1 | 25.8 | 4.2 % | 2 |
| Chrome, the defaults now | **59.9** | **57.8** | 44.8 | 24.6 | **0.7 %** | 1 |

At 180 Hz a late frame is one animation frame late (22.2 ms, the next one 11.1 ms); the remaining late frames are mostly
single animation frames the browser itself delivered late (`raf max` in the rt lines) and the 59.94 Hz rate meeting a
180 Hz display (one extra animation frame every ~6 s, by design). The `layout.frame_rate=60` row is Firefox's *software*
vsync timer, which on Windows delivers animation frames 31 ms apart about 12 times in every 2 s (raf max 31-34 ms in every
window, whatever the game does, the executor's 6 ms included); a real 60 Hz display's hardware vsync was not available
here (the display was not switched). The minimum (one 70-90 ms frame per run) is a pipeline creation or the race's first
frames, not a pattern.

### The changes

1. **Uploads batched** (wgpu_exec.cpp, `$B3_WEBGPU_BATCH` bit 1): the draws' constants, vertices and indices go into an
   8 MB CPU buffer at their ring offsets and reach the GPU buffer with one `writeBuffer` per batch (FlushUpload: when the
   batch is full, and before every submit, so queue order still puts the data before the commands that read it).
   Firefox pays an IPC message and a shared-memory copy per `writeBuffer`: 1,050 of them per frame were most of its
   executor time.
2. **Constant blocks deduplicated** (bit 2): a draw whose 3,520-byte vertex-constant or 544-byte pixel-constant block equals
   the last uploaded one of this submit binds that block (its dynamic offset) instead of uploading a copy; a draw that has
   to start a new submit because the ring is full stages them again.
3. **Redundant pass state skipped** (bit 4): pipeline, bind group + dynamic offsets, vertex / index buffers, viewport,
   scissor, blend constant and stencil reference are set only when they differ from what the pass already has (the cache
   resets when a pass begins). Together 1-3: Firefox's executor 14.8 -> 6.2 ms per frame. `?B3_WEBGPU_BATCH=0` = the wb7
   executor.
4. **The render thread paces the game** (`$B3_WEB_PACE`, default 1): port/xd3d/device.cpp skips its frame limiter
   (`PaceFrame`) while the WebGPU backend says it paces (`b3_wgpu_paces`, a weak symbol: always false in the Windows build
   and under Node.js). Each present carries the limiter's rate (`PortSettings::fps`, 59.94) and its blanks; the render
   thread executes a present on the first animation frame no more than half an animation frame before its time: on a
   display within 6 % of the rate every animation frame (each present timed from the last, so a 60.05 Hz display never
   drops a frame: the game follows the display, as natively with VSync), on 120 / 144 / 180 Hz displays an absolute
   schedule that averages the rate exactly (a frame more than a period late restarts it). The game thread waits for the
   presents with a futex the render thread wakes (no sleep loop) and runs at most `$B3_WEB_AHEAD` (default 1, was 2)
   frames ahead, so the input-to-screen delay did not grow. Why: the limiter's `WaitForSingleObject` on a waitable timer is
   a `pthread_cond_timedwait`, an `Atomics.wait` with a timeout, and on Windows those woke up as much as a timer tick
   (15.6 ms) late: in Firefox ~80 % of the waits by more than 2 ms, in Chrome 2-4 %: frames missed their animation frame
   although the game needed 3 ms of its 16.7. Not used with the interpolated FRAME RATE modes (interp.cpp paces those) or an unlimited frame
   rate; `?B3_WEB_PACE=0` = the wb7 scheme.
5. **GPU in-flight limit 3** (`$B3_WEBGPU_INFLIGHT`, was 2): Firefox reports a present's work done ~21 ms after its submit
   even when it keeps up, so with 2 a frame often waited for the one before last (247 skipped animation frames per 120
   presents before, 0.8 after). Still bounded (the reason for the limit, wb6: Firefox on macOS queued frames without end).

Not changed, with the reasons: `-sEMULATE_FUNCTION_POINTER_CASTS` (the game thread needs 3 ms per frame with it; replacing it
needs every cast call site fixed and buys nothing visible now), the compiler options (-O2, no LTO, no assertions or
SAFE_HEAP: checked in the link line; `--profiling-funcs` only keeps names), the mixer (not on the frame's path), disc reads
(0.01 ms per frame in races: the block cache holds), pipeline creation (0-5 new pipelines per 2 s in races, 0.1-0.7 ms).

### Correctness

- Game state: the Node build of the same tree (`B3_WEB_OUT=build/web_wb8 python tools/webbuild.py --link`, then `porttest
  run --full --against baseline --exe build/web_wb8/deburn3.js --gfx headless`): 13/13 runs PASS, boot / driver_details /
  pc_settings_fe / mp_menu / split state-EXACT, race identical through 15.7 s (first differing sample t16.000), crash 13 s,
  road_rage 5 s, the others 9-10 s: the same as wb4. None of the changes is in the simulation: the batching is in the
  render thread, the pacing only decides when the game thread's Present returns (the game reads the same real clock and
  is given frames at the same 59.94 Hz average; the virtual-clock test runs use neither).
- Windows: device.cpp's change is `#if defined(__EMSCRIPTEN__)`; deburn3_wb8.exe `porttest run --full --against baseline`:
  13/13 PASS, 109 EXACT.
- Firefox freezes (wb7): `tools/webfreeze.py` with the race scene's script (shots included), 3 x 200 s: 0 froze.

### Open

- A real 60 Hz display was not measured (this one runs at 180 Hz; Firefox's software 60 Hz timer is too irregular to
  judge). The executor's 6 ms in Firefox leaves room at 60 Hz; the user's other PC and the Retina Mac should be re-measured
  with `?B3_WEB_PROF=1&log=1`.
- Firefox's ~21 ms GPU latency is two frames of delay to the screen; the in-flight limit hides it, it does not remove it.
- Vertex buffers are still bound per draw (each draw's data has its own ring offset); one binding per pass with
  `firstVertex` / `baseVertex` offsets would remove ~1-3 calls per draw if Firefox ever needs it.
- Pipeline creation is synchronous (wb3's open item: `createRenderPipelineAsync` + a prewarm list).

## Frame pacing and hitches (wb9, 2026-12-04)

**Result.** In the race benchmark the pictures now reach the screen on time in both browsers: Firefox 161 went from
0.65 % late frames (delivered 0.1 % low 45 fps, minimum 13.9) to 0.03 % (0.1 % low 58.8, minimum 56.5), visible Chrome
from 1.79 % (1 % low 45.5, minimum 25.7) to 0.09 % (1 % low 59.5, 0.1 % low 59.2); no frame over 25 ms after the race's
first second caused by our work in either (Firefox's race start: no hitch at all once the pipeline list is complete),
but about once a minute the browser itself delivers an animation frame 15-20 ms late, which shows as one 26-28 ms
frame (in one of the two Firefox default runs, in most of the A/B runs); the present
tick (the animation-frame task the vertical blank waits for) costs 0.15 ms instead of ~2 ms. The causes were the 59.94 Hz
schedule on a 180 Hz display (one late frame every ~6 s, by design in wb8), pipeline compiles in Firefox's GPU process
(~290 ms at the race start, 70-100 ms per new pipeline later), and the draws' execution sharing the present's task.

### What nfsu2.xyz does (read, not run: its public page, main.js, gpu/render-worker.js, host/game-worker.js)

Need for Speed Underground 2 recompiled to wasm ("Underground 2 Revived", a NFSU2Recomp-based static recompilation;
the files were fetched into build/web_wb9/nfsu2_ref/ and only read).
- **Graphics**: WebGPU only (`getContext("webgpu")`, `powerPreference: "high-performance"`, `alphaMode: "opaque"`);
  WebGL2 appears only for a VR / XR path. Optional `timestamp-query` for GPU times.
- **Threads**: the game runs in wasm workers (host/game-worker.js, a pool, SharedArrayBuffer + Atomics control blocks);
  the renderer is a separate **plain JavaScript module worker** (gpu/render-worker.js), not an Emscripten pthread. The
  page's canvas is transferred **once**, main thread -> render worker (`transferControlToOffscreen`); if that fails
  (no OffscreenCanvas / worker / SharedArrayBuffer) it renders on the main thread instead. So the same architecture as
  ours (a render worker that owns the OffscreenCanvas), with one hop instead of Emscripten's two (wb7's Firefox
  freeze came from the second hop).
- **Frame loop**: the worker's own `requestAnimationFrame` (when a worker has none, it asks the main thread for animation
  frames by message), **plus** an `Atomics.waitAsync` loop on a word of the control block that the game bumps: the
  worker processes the game's GPU work as soon as it arrives, outside animation frames. The animation frame then only
  shows the finished frame. This is what our `B3_WEBGPU_EARLY` now does.
- **Firefox "poke"**: while a frame waits for the GPU, the worker submits an empty command list every millisecond
  (`queue.submit([])` and `Atomics.waitAsync(..., 1)` as the timer), counted as "pokes" in its stats and on by
  default only in Firefox. Firefox's GPU process notices finished work (and runs `onSubmittedWorkDone` / `mapAsync`
  callbacks) when it handles a submit; without one, "done" arrives late. Our `B3_WEBGPU_POKE` is the same idea.
- **Pipelines**: created synchronously on first use (counted), and every one is recorded as a key of the two shaders'
  hashes plus the state; the list is sent to the main thread and kept in localStorage; at the next start the list is
  warmed with `createRenderPipelineAsync`, **at most two in flight with 4 ms gaps, one with 16 ms gaps in Firefox**
  (Firefox compiles on its GPU process thread, so a burst of warm-ups would stall presentation).
- **Frame rate**: the page measures the display rate from the animation-frame intervals (median) and the game (a PC game
  with a variable time step) renders at 60, 120 or 240 fps to match the screen ("Auto picks 60, 120 or 240 fps from
  your screen"); the page's own claim is "up to 120 fps". Our game's logic is fixed at 60 Hz (the native port can show
  interpolated frames above that: port/render/interp.cpp), so "180 fps" there is not comparable to our 60.
- Lessons taken: early execution outside animation frames, the Firefox poke, a persisted pipeline list warmed at
  start-up, and locking to the display's refresh. Not taken: their canvas is transferred directly to a JS render
  worker (ours goes through Emscripten's pthread hand-over; with wb7's fix it no longer matters), main-thread rendering
  (their fallback only; ours delivers 99.9 % of frames on time from the worker, so it was not built, see below).

### How it is measured (additions to wb8's)

- `prof dv` (render thread): the **delivered** interval of every present: the difference between the animation-frame
  time stamps of the two ticks that presented, divided by the frame's blanks as `prof iv`. That is the vertical blank a
  picture belongs to; wb8's `prof iv` is the time the present's work finished, which moves with the executor's own
  time (in wb8's "off" row below `iv` says 3.1 % late, `dv` 0.65 %). The `prof dv` line also has the present tick's own
  time (`ptick`), the early-execution time, asynchronous pipelines (made / not ready / warmed / loaded) and pokes;
  `prof dl` lists the delivered intervals as `prof iv` does.
- `prof hitch`: one line for every delivered interval over 25 ms per blank, with the frame's executor time, pipelines,
  textures and uploads it created and the animation frames the in-flight limit skipped.
- `tools/webprof.py` prints both distributions (`work done (iv)`, `delivered (dv)`) with a histogram, the number of
  intervals over 25 ms, the hitch lines of the window and of the minute before it (the race start), the game thread's
  busy time with its p99 / max, and the present tick.
- `tools/webbrowser_test.py --visible`: a real Chrome window (headless Chrome's animation frames are less regular:
  `raf max` 10-17 ms several times a minute, 0.12 % late frames from that alone).

### Frame-time distributions (race window, 60 s, 1719x1289, 180 Hz display; delivered fps per 60 Hz blank)

| Run | delivered avg / 1 % low / 0.1 % low / min | late (> 17.5 ms) | > 25 ms | render thread exec avg / p99 / max ms | present tick avg / p99 | GPU latency | game thread busy avg / p99 / max |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Firefox, every wb9 switch off (= wb8) | 59.8 / 59.9 / 45.0 / 13.9 | 0.65 % | 3 | 6.52 / 8.70 / 17.3 | 1.94 / 3.66 | 21.7 | 2.69 / 4.11 / 6.4 |
| Firefox, lock + early + poke (sync pipelines, no list) | 59.8 / 59.9 / 52.4 / 15.0 | 0.15 % | 1 | 6.83 / 8.62 / 14.9 | 0.18 / 0.90 | 11.1 | 2.85 / 3.94 / 20.1 |
| + asynchronous pipelines (first session) | 59.8 / 59.9 / 53.2 / 15.0 | 0.12 % | 1 | 6.67 / 8.15 / 18.1 | 0.17 / 1.00 | 10.8 | 2.79 / 3.62 / 8.0 |
| **+ the pipeline list (second session) + shared vertex bindings = the defaults** | **59.9 / 59.9 / 58.8 / 56.5** | **0.03 %** | **0** | 6.07 / 8.04 / 11.4 | 0.17 / 0.51 | 9.9 | 2.87 / 4.16 / 14.5 |
| the defaults again, the final build (list complete, seed in the site) | 59.9 / 59.9 / 58.8 / 37.2 | 0.09 % | 1 (26.9 ms: `raf max` 15.5 in that window, a browser-late animation frame) | 5.77 / 7.41 / 10.7 | 0.16 / 0.57 | 9.6 | 2.79 / 3.82 / 13.2 |
| defaults without early execution (`B3_WEBGPU_EARLY=0`) | 59.9 / 59.9 / 56.5 / 36.0 | 0.12 % | 1 | 5.44 / 6.84 / 11.9 | 2.12 / 3.14 | 6.0 | 2.70 / 3.73 / 28.7 |
| defaults without the poke (`B3_WEBGPU_POKE=0`) | 59.9 / 59.9 / 53.2 / 36.6 | 0.24 % | 1 | 5.79 / 7.12 / 17.5 | 0.13 / 0.40 | 9.5 | 2.81 / 3.73 / 16.2 |
| defaults without the lock (`B3_WEB_LOCK=0`) | 59.8 / 59.9 / 45.0 / 38.9 | 0.36 % (10 of them 22.2 ms: the slip) | 1 | 5.79 / 7.49 / 17.7 | 0.13 / 0.35 | 9.6 | 2.77 / 3.61 / 13.9 |
| defaults with wb8's batching (`B3_WEBGPU_BATCH=7`) | 59.9 / 59.9 / 49.8 / 37.0 | 0.24 % | 1 | 6.63 / 8.48 / 18.5 (draws 4.53) | 0.15 / 0.44 | 10.6 | 2.77 / 3.74 / 14.3 |
| defaults, Firefox's 60 Hz software timer (`layout.frame_rate=60`) | 59.8 / 58.1 / 50.8 / 30.3 | 0.27 % (`iv`: 9.1 %, wb8's 9.3 %) | 3 (33 ms: the timer) | 5.97 / 7.88 / 17.9 | 0.18 / 0.73 | 9.9 | 2.88 / 4.21 / 7.7 |
| Chrome headless, wb8 build (work-done intervals only) | (iv) 59.9 / 56.2 / 44.6 / 23.8 | 1.16 % | 1 | 3.62 / 4.91 / 14.8 | - | 6.3 | 2.74 / 3.97 / 26.7 |
| Chrome headless, defaults | 60.0 / 59.2 / 54.6 / 44.8 | 0.12 % | 0 | 3.46 / 4.56 / 13.4 | 0.14 / 0.30 | 3.8 | 2.87 / 3.98 / 8.3 |
| Chrome window, every wb9 switch off | 59.9 / 45.5 / 45.0 / 25.7 | 1.79 % (55 of them 22.2 ms: the slip) | 1 (39 ms) | 3.72 / 5.07 / 8.3 | 0.53 / 1.14 | 6.2 | 2.75 / 4.09 / 15.4 |
| **Chrome window, defaults** | **60.0 / 59.5 / 59.2 / 50.5** | **0.09 %** | **0** | 3.41 / 4.29 / 15.5 | 0.14 / 0.27 | 3.7 | 2.88 / 3.89 / 12.7 |

Per thread, every frame's CPU work is now well under 8 ms on average and at the 99th percentile: the game thread 2.9 ms
(p99 4), Firefox's render thread 6.1 ms (p99 8.0; all of it outside the present tick), Chrome's 3.4 ms (p99 4.3); the
present tick 0.15 ms. The maxima (11-18 ms) are single frames: a texture upload, a loading screen's frame. The GPU
latency (a present's submit to its `onSubmittedWorkDone`) in Firefox dropped from 21.7 to ~10 ms; with the poke and
without early execution it is 6 ms, so most of wb8's "21 ms GPU process delay" was the moment Firefox noticed the work
was done, not GPU work (see the poke below).

The remaining late frames: in Chrome, animation frames the browser delivered late itself (`raf max` 10-17 ms in the
windows that had one; headless more often than a window); in Firefox, single 17.5-20 ms intervals. Neither is in
our tasks' time (present tick max 0.5-1.8 ms).

### Hitches

| Where | Before | Cause | After |
| --- | --- | --- | --- |
| race start (first frames) | Firefox 290 ms, Chrome window 105 ms | 25-30 pipelines first used in one frame (Chrome: the 3 its earlier screens had not made); Firefox compiles them on its GPU process thread (`gpu lat max` 310 ms, 52 animation frames skipped by the in-flight limit); the draws' own CPU time 0.6 ms | Firefox 39 ms (3 pipelines the list did not have yet; 0 with a list that has them), Chrome none |
| ~12 s into the race (Firefox) | 66-72 ms | 9 new pipelines (`gpu lat max` 99 ms) | none (in the list) |
| single frames in the race (Firefox, wb8 = every switch off) | 27-28 ms, ~2 a minute | the present tick (the frame's draws, 6-9 ms, in the animation frame that presents) ran past the vertical blank | none (early execution) |
| every ~6 s on 120 / 180 / 240 Hz displays | 22.2 ms (one animation frame late) | the 59.94 Hz schedule meeting a 60.00 Hz multiple | none (`B3_WEB_LOCK`) |

Asynchronous creation (`createRenderPipelineAsync`) alone does **not** remove a hitch in Firefox: its GPU process
compiles the pipeline on the thread that also handles the queue, so the frames after it wait (first-session run: 26
asynchronous pipelines at the race start took 4.2 s to all arrive, the frame still 289 ms). In Chrome Dawn compiles
them on worker threads. What removes it in both is creating them before they are needed: the pipeline list.

### The changes (each a page parameter for A/B tests)

1. **Locked cadence on multiples of the rate** (`$B3_WEB_LOCK`, default 1; wgpu_exec.cpp `CadenceLock`). wb8 locked
   the present cadence to the display only near 60 Hz; on 120 / 180 / 240 Hz it kept an absolute 59.94 Hz schedule,
   which on a 180 Hz display (exactly 3 x 60.00) lets one animation frame slip every ~6 s: a 22.2 ms frame followed by an
   11.1 ms one, half of wb8's late frames in Firefox and most of Chrome's. Now any display within 6 % of k x the rate
   (k = 1..4) presents every k-th animation frame, timed from the last present: the game then runs at 60.00 Hz, as it
   does natively with VSync on a 60 Hz display. 144 Hz is no multiple and keeps the schedule (2 and 3 animation frames
   alternating, as wb8; the interpolated FRAME RATE modes would be the way to use such a display).
2. **Early execution** (`$B3_WEBGPU_EARLY`, default 1; `EarlyRun`). A frame's commands (draws, uploads, the occlusion
   queries) run and are submitted as soon as the game thread has committed the frame's present, in a task of their own:
   an `emscripten_set_timeout(0)` after each animation frame, or an `Atomics.waitAsync` on `Shared::framesQueued`, which
   `PresentImpl` now notifies (`emscripten_atomic_wait_async`; Firefox has `Atomics.waitAsync` since 145). Only whole
   frames (never past a present: the next frame draws into the back buffer the present reads; never split, so an
   occlusion query or a pending clear stays in one submit), and not while the in-flight limit holds the presents back.
   The animation frame whose present is due has the post chain, the blit and one submit left: 0.15 ms instead of ~2 ms
   (p99 0.5 instead of 3.7), so the present no longer depends on how long the frame's draws take (Firefox's 6 ms are
   longer than a 180 Hz animation frame; wb8 got away with it because the draws usually ran in an earlier animation
   frame, but not always).
3. **The Firefox poke** (`$B3_WEBGPU_POKE`, default on in Firefox only; `StartPoke` / `PokeStep`): while presented frames
   are on the GPU, an empty `wgpuQueueSubmit` every ~1 ms (the timer is `emscripten_atomic_wait_async` with a 1 ms
   timeout: unlike `setTimeout` it is not clamped to 4 ms). ~3 per frame. GPU latency without early execution 21.7 ->
   6.0 ms; with early execution ~10 ms either way (the late-frame share is lower with it: 0.03 vs 0.24 %, one run each).
4. **Asynchronous pipelines** (`$B3_WEBGPU_ASYNCPIPE`, default 1; `GetPipeline`, `CreatePipelineAsync`): a pipeline of
   the game's shaders that does not exist yet is created with `wgpuDeviceCreateRenderPipelineAsync`; its draws are left
   out until it is ready (a frame or a few without that object, `not ready` in `prof dv`; the renderer's own pipelines:
   post chain, clears, stay synchronous). Pipelines are now keyed by shader records that are unique per WGSL text
   (`MakeShader` returns the existing record for the same text: `ShaderRec::hash`).
5. **The pipeline list** (`$B3_WEBGPU_PREWARM`, default 1; `NoteWarm` / `SaveWarm` / `LoadWarm`): every game pipeline is
   recorded (its `PipelineState` with the shader handles zeroed, the two shaders' WGSL hashes, the colour / depth formats,
   the strip index format; the vertex layout follows from the state and the vertex shader); 4 s after the last new one,
   the list with the shaders' WGSL is written to `saves/_cache/webgpu_pipelines.bin` (the saves endpoint of serve.py,
   else OPFS) by a helper pthread (the synchronous upload must not stall a frame). At start-up (`OnDevice`) the list's
   shaders and pipelines are created asynchronously: 108 pipelines / 66 shaders (270 KB) from the benchmark, started in
   5 ms; in Chrome all arrive within ~2 s during the boot logos; in Firefox they occupy its GPU process for a while at
   boot (the intro movies). `=2` writes but does not read. A list of another build (state size or version) is ignored.
   **Seed**: the site may carry `webgpu_seed.bin` (tools/webseed.py merges lists; tools/webbuild.py `--site` copies
   `<web out>/webgpu_seed.bin` beside index.html), read with the list (`?B3_WEBGPU_SEED=0` = not), so a browser's
   first session starts warm too; its new entries join the browser's own list.
6. **Shared vertex / index bindings** (`$B3_WEBGPU_BATCH` bit 8, default now 15): a draw with one vertex stream gets its
   data at a multiple of its stride from the ring's start, and draws from the ring bound once per pass
   (`firstVertex` = offset / stride, `firstIndex`, `baseVertex` + `firstVertex` for indexed draws); the constant-attribute
   stream reuses the last equal block of the submit. A typical draw is now `setBindGroup` + `draw`. Firefox's draw time
   4.4-4.6 -> 3.5 ms per frame, Chrome's 2.9 -> 2.7. (A draw whose ring block moves because the ring filled is staged
   again.)

**Render bundles** were looked at and not used: the game sends every draw's vertices and constants each frame (no
static vertex buffers survive between frames), so a bundle would have to be re-recorded every frame.

**Main-thread rendering** (nfsu2.xyz's fallback) was not built: it needs a different link (the canvas must not be
transferred to the game pthread, `-sOFFSCREENCANVASES_TO_PTHREAD`), the main thread also serves the proxied file
system and input, and with early execution the worker's present tick is 0.15 ms and 99.97 % (Firefox) / 99.91 %
(Chrome) of frames are delivered on their vertical blank. The late ones left are animation frames the browser itself
delivered late, which would hit a main-thread loop the same way.

### Correctness

- Nothing here is in the simulation: the changes are in the render thread (when commands run, how draws are bound,
  pipelines) and in when the game thread's Present returns (the lock: every 3rd animation frame at 180 Hz instead of an
  absolute 59.94 Hz schedule; the game reads the same clock, as with VSync natively). Draws can be left out for a frame
  or a few while an asynchronous pipeline compiles (pictures only; occlusion queries of such a draw read "not visible"
  for that frame).
- Game state: the Node build of the same tree (`B3_WEB_OUT=build/web_wb9 python tools/webbuild.py --link`, then
  `porttest run --full --against baseline --exe build/web_wb9/deburn3.js --gfx headless`): 13/13 PASS, 5 state-EXACT,
  race first differing sample t16.000 (identical through 15.7 s), crash t13.017, road_rage t5.000: the same as wb8.
- Windows: nothing the Windows build compiles changed (port/gfx/webgpu/ and the tools only), so no exe was built.
- Firefox freezes (`tools/webfreeze.py`, the race scene's script with its shots, 200 s each): 6 runs; 5 OK and one
  flagged at the car-select screen (the picture identical for 4 s while frames advanced). That screen is static: the
  native baseline's three car-select shots, a second apart, are byte-identical, and the script stays on it ~4 s for its
  shots, so the 4 s stale limit is at the edge; three `--keep-going` runs passed it without a flag. wb7's freeze (a
  canvas that stops updating) did not occur.
- Chrome: the race scene's script (shots left out, headless) runs to its last mark (`race_resumed` at racestep 2700, `script done` frame 14073, 239 s).
- The pipeline seed: a first session without a list (the list moved aside) logs `66 shaders and 108 pipelines from
  webgpu_seed.bin started` and writes the browser's own list 4 s later.

### Open

- A real 60 Hz display (this one is 180 Hz) and the user's other machines: `?B3_WEB_PROF=1&log=1`, then
  `python tools/webprof.py <log>` (look at the `delivered (dv)` line).
- 144 Hz displays cannot show a 60 Hz game evenly (2 and 3 refreshes alternate); presenting interpolated frames at the
  display rate (port/render/interp.cpp, the FRAME RATE setting) is the way, not yet tried in the browser.
- The first session of a browser without a seed still compiles each new scene's pipelines when first used (in
  Firefox a visible hitch). The seed in build/web_wb9 covers the benchmark (boot, menus, one race); a seed from the
  full porttest scenes (all event types, the crash mode) would cover more.
- Firefox's warm-up at start-up is all at once (nfsu2.xyz paces it: one at a time, 16 ms apart); at boot it only
  delays the intro's first frames.
- Browser-late animation frames (a 15-20 ms gap between animation frames, ~1 per minute in Firefox, a few per minute in
  headless Chrome) remain the only source of > 25 ms frames in races. Not ruled out: a garbage collection in the render
  worker, or the early-execution task (up to 7-9 ms in Firefox) delaying an animation frame; executing a frame's
  commands in ~2 ms slices (the encoder may stay open across tasks) would bound the latter.

## Opponents vanish when left far behind (wb10, 2026-12-04)

**Report** (the user, browser, the first Riviera race): "go too fast and the opponent cars disappear entirely and never
reappear; I sat stopped on the road for a minute and no opponents came."

**Result.** Web only. The AI's off-screen mover read a rotation matrix through a pointer to a temporary that had
already died; clang reused the slot, the matrix was garbage, and every AI car that took that path became NaN for the
rest of the race. Fixed in the web build copy (tools/webbuild.py WEB_SUBST, 8 sites). The native port and the original
behave the same as each other, and they already did before the fix.

### Classification: native, web and the original on one scene

`x_far_ai` (config/porttest/scenes.toml, explore suite) plays a Single Event race from a fresh profile (RT and A held).
`far_ai_hold` pins the five AI drivers' m_18fa byte (+0x18FA, at 0x73F190 + i x 0x2470). With it set,
CB3AICar::Slot1 0x170820 runs neither the planner nor the off-screen mover, so the AI cars stay on the grid. At race
step 4800 `far_ai_release` clears the bytes; by then the player is ~3 km ahead. At step 5400 the player lets go and
stops. `far_ai_peeks` logs racer 0's split (0x73BAA0) and each AI driver's split (+0x18D0) and gap (+0x18A4: racer 0's
race distance minus its own, UpdateRacerGaps 0x18E0E0). Its check is
`wait memchanged:0x740A60 memchanged:0x749C20 timeout 900`: AI 0 and AI 4 must leave the grid. The `[scene.xemu]` block
does the same on the original: config/porttest/xemu/far_ai.keys (race.keys with RT held for 230 s), the hold and
release as game-time pokes, the peeks as xemurun `--peek` lines.

| | AI 0 split / gap at race step 4800 (released) | 7200 | 9000 | 12600 |
|---|---|---|---|---|
| original (xemu, port 1361) | 690 / 2892 | 19 (lap 2) / 2062 | 274 / 438 | 800 / -2861 |
| native (deburn3_wb10.exe) | 735 / 3035 | 56 / 1922 | 307 / 281 | 821 / -2918 |
| web before (build/web_wb9's Node build) | 735 / 3049 | 735 / 4024 | 735 / 4024 | 735 / 4024 (cars NaN) |
| web after (build/web_wb10) | 735 / 3049 | 56 / 1930 | 307 / 290 | 823 / -2924 |

The original and the native port agree. The AI come back and pass the stopped player about 70 s after their release,
and they cover the same distance (AI 0: 1110 splits from step 4800 to 12600 on the original, 1086 natively). Their
desired speed (driver +0x9C4) is 48-62 m/s on both. The web build before the fix: the AI cars' placements were NaN
from the first second after the release (`B3_STATELOG_V=1`: `car 1 nan nan nan`), and the splits never moved. The
scene's check fails there: `SCRIPT-FAIL line 159: wait memchanged:..` on build/web_wb9/deburn3.js, PASS on
build/web_wb10/deburn3.js.

AI pace on the native port (the user found it "a bit too easy"): nothing here shows a native difference.
CB3AIDriver::CalcCatchupSpeed 0x1734C0 is the one NONMATCHING function in the rubber-band chain. It was compared with
the game's disassembly branch by branch and is equivalent:
- the lap-fraction latch (m_9E8 = 0.7, m_A31);
- the human-within-`kCatchupRankSlack[mode]`-places test;
- speed + 45, or top speed + 45 without the car flag.

The rest of the chain matches (CalculateDesiredSpeed 0x1724F0, Update 0x171A10, Slot1 0x170820, 0x1714F0,
UpdateRacerGaps 0x18E0E0). The single race's mode object (0x4D4B40, vtable 0x3A9770) has no slot 67. So the teleport
catch-up of C_vt_003A99A8::V67 0x25500 (an AI driver more than 140 m behind its target, or 160 m ahead of it, is
moved 30 splits past or behind it) belongs to another mode, likely Road Rage. AI pace was compared on this one setup
only (a held start, one track, the player stopped); a normal race against the original was not.

### Root cause

The AI cars far from the player are moved kinematically, not by the car physics: CB3AICar::Func_170B30 (slot 9,
"OOR" in the tuning names). That function turns the previous direction m_19C0 towards the wanted one m_21B0 by at most
`g_aiTuning.m_maxDesDirAngleChangeOOR` (1 degree) through

    const CMatrix *t = &CMatrix::Rotation(g_vecUp, side > 0.0f ? 0.0f - ang : ang);
    rot.row[0].v = t->row[0].v; ...

This is the matching form: the game reads the rows through EAX. It is an MSVC extension (taking the address of an
rvalue). The temporary dies at the end of the declaration. MSVC leaves its stack slot alone; clang does not, so `rot`
was garbage. TransformPoint(rot, m_19D0) gave a NaN direction, the matrix and the speed (Func_1204C0) followed, and
the car never recovered. The first call after the release takes the `else` arm (m_19D0 is zero) and is fine. The
second call measures 1.79 degrees, above the 1-degree limit, takes the rotation arm, and turns NaN. Probes with
B3_WEB_DEBUG_SUBST printed this frame by frame.

In a real race the same thing happens to any AI car that falls far enough behind to switch to the mover, as soon as
its road bends more than 1 degree in a frame. That matches the report: the opponents vanish and never reappear.

How it was found:
1. The scene's peeks and per-step placements showed web-only NaN AI cars.
2. An instrumented build (`B3_NANTRACE=73F1D0:10:16200`, pc-port-web.md "Race-state parity (wb4)") named the writer:
   Func_170B30, the entry of KeyLookupSeg with row 3 already NaN. Runs at ~7 fps: the scene's `timeout_s` is 3600.
3. Probes inside Func_170B30 named the rotation arm.

### The fix: every dangling address of a temporary

`tools/webscan.py --warn` now includes `-Waddress-of-temporary`. It finds 22 sites. 14 pass the address as a call
argument, which is safe because the temporary lives to the end of the full-expression. 8 keep the pointer past the
statement. Each of those 8 gets a WEB_SUBST in tools/webbuild.py: a named local copy, in the pointer's own scope, on
the same line.

| File | Site |
|---|---|
| src/ai/b3aicar.cpp | `t = &CMatrix::Rotation(..)` (this bug) |
| src/net/networkplayer.cpp | `rt = &CMatrix::Rotation(..)` |
| src/vehicle/playercarphysics.cpp | `m = &..->ToMatrix()`, `um = &uq.ToMatrix()`, `turned = &TransformDirection(..)` |
| src/camera/pathcamera.cpp | `lookMatrix = &CamLookAt(..)` |
| src/camera/flyaroundcamera.cpp | `qm = &qp->ToMatrix()`, `rt = &CMatrix::Rotation(..)` |

Side effect: the camera and player-car sites were behind earlier web-vs-native state differences. In the full Node
suite against the native baseline, the state of these scenes is now EXACT:
- burning_lap (was t9.000)
- face_off (t10.000)
- grand_prix (t9.000)
- road_rage (t5.000)
- world_tour (t9.000)

That is 10 state-EXACT verdicts instead of 5. Still differing:
- race, t16.000 (the x87 lead, "Race-state parity (wb4)" Open 1);
- crash, t13.017;
- eliminator, t9.000.

`webstate.py race`: identical through 15.73 s, as before.

### Open

- The pointers to temporaries are also undefined in standard C++ in src/. A portable form that keeps the game's
  read-through-EAX code is not known: plain `CMatrix rot = Rotation(..)` changes the matching build. So they stay
  web-build substitutions, and new ones show up in `webscan.py --warn`.
- The eliminator (t9.000) and crash (t13.017) state differences are not traced.
- The user's track (Riviera) was not run; the scene's race is the fresh profile's Single Event default. The mover is
  the same code on every track.
