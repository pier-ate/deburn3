# PC port in a browser (WebAssembly + WebGPU)

Working notes for the browser build (batches wb1, wb2, ..). Sections are appended by the batch that learned them; read
the whole file before adding one. Background and the open legal / architecture questions: `pc-port-future.md` "In a
browser".

## Shaders: WGSL

Status (wb2, 2026-12-02): `port/xd3d/shadergen_wgsl.cpp` emits WGSL for all four shader kinds the game generates. The
72 shaders of the porttest suite (`--full`, 13 scenes) and 6 020 fuzzed ones all pass Dawn's Tint, including a render
pipeline per shader against the binding contract below. Nothing renders yet: the WebGPU backend (`port/gfx/webgpu`)
is not written.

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
