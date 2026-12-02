// PC port, browser build: the WGSL of the backend's own passes (the Vulkan backend's kPost* / kOverlay* HLSL in
// port/gfx/vulkan/vk_backend.cpp, statement for statement) plus the final blit and the rectangle clear.
//
// They follow the binding contract of the game's shaders (docs/research/pc-port-web.md "Binding contract for the
// WebGPU backend"): @group(0) binding 1 = pixel constants (here two vec4f), 2 = texture 0, 6 = sampler 0, so one
// pipeline layout serves every pass. Clip space is y up (WebGPU), the vertex shaders do the flip the HLSL left to the
// Vulkan convention: the full-screen triangle maps uv (0,0) to the top-left of the target and the overlay's
// y-down coordinates (the same vertices as the Vulkan overlay) are negated.
#pragma once

namespace gfx {
namespace webgpu {

// full-screen triangle: vertex_index 0, 1, 2 -> uv (0,0), (2,0), (0,2)
const char *const kWgslPostVS =
    "struct VOut { @builtin(position) pos: vec4f, @location(0) uv: vec2f };\n"
    "@vertex fn main(@builtin(vertex_index) id: u32) -> VOut {\n"
    "    var o: VOut;\n"
    "    let p = vec2f(f32((id << 1u) & 2u), f32(id & 2u));\n"
    "    o.uv = p;\n"
    "    o.pos = vec4f(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);\n"
    "    return o;\n"
    "}\n";

const char *const kWgslPostCommon =
    "struct PSC { p0: vec4f, p1: vec4f };\n"
    "@group(0) @binding(1) var<uniform> psc: PSC;\n"
    "@group(0) @binding(2) var tex0: texture_2d<f32>;\n"
    "@group(0) @binding(6) var smp0: sampler;\n";

// p0 = (k, source width - 1, source height - 1): the k x k source texels under each output pixel, averaged
const char *const kWgslResolvePS =
    "@fragment fn main(@builtin(position) pos: vec4f) -> @location(0) vec4f {\n"
    "    let k = i32(psc.p0.x);\n"
    "    let base = vec2i(pos.xy) * k;\n"
    "    let hi = vec2i(psc.p0.yz);\n"
    "    var sum = vec4f(0.0);\n"
    "    for (var j = 0; j < k; j++) {\n"
    "        for (var i = 0; i < k; i++) {\n"
    "            sum += textureLoad(tex0, min(base + vec2i(i, j), hi), 0);\n"
    "        }\n"
    "    }\n"
    "    return vec4f(sum.rgb / f32(k * k), 1.0);\n"
    "}\n";

// FXAA (after Timothy Lottes' compact "console" form); p0.xy = 1 / size
const char *const kWgslFxaaPS =
    "fn Luma(c: vec3f) -> f32 { return dot(c, vec3f(0.299, 0.587, 0.114)); }\n"
    "fn S(uv: vec2f) -> vec3f { return textureSampleLevel(tex0, smp0, uv, 0.0).rgb; }\n"
    "@fragment fn main(@builtin(position) pos: vec4f, @location(0) uv: vec2f) -> @location(0) vec4f {\n"
    "    let r = psc.p0.xy;\n"
    "    let m = S(uv);\n"
    "    let nw = Luma(S(uv + vec2f(-1.0, -1.0) * r));\n"
    "    let ne = Luma(S(uv + vec2f(1.0, -1.0) * r));\n"
    "    let sw = Luma(S(uv + vec2f(-1.0, 1.0) * r));\n"
    "    let se = Luma(S(uv + vec2f(1.0, 1.0) * r));\n"
    "    let lm = Luma(m);\n"
    "    let lo = min(lm, min(min(nw, ne), min(sw, se)));\n"
    "    let hi = max(lm, max(max(nw, ne), max(sw, se)));\n"
    "    if (hi - lo < max(0.0312, hi * 0.125)) { return vec4f(m, 1.0); }\n"
    "    var dir = vec2f(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));\n"
    "    let reduce = max((nw + ne + sw + se) * (0.25 / 8.0), 1.0 / 128.0);\n"
    "    let rcpMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);\n"
    "    dir = clamp(dir * rcpMin, vec2f(-8.0), vec2f(8.0)) * r;\n"
    "    let a = 0.5 * (S(uv + dir * (1.0 / 3.0 - 0.5)) + S(uv + dir * (2.0 / 3.0 - 0.5)));\n"
    "    let b = a * 0.5 + 0.25 * (S(uv - dir * 0.5) + S(uv + dir * 0.5));\n"
    "    let lb = Luma(b);\n"
    "    if (lb < lo || lb > hi) { return vec4f(a, 1.0); }\n"
    "    return vec4f(b, 1.0);\n"
    "}\n";

// Contrast-adaptive sharpening (the algorithm of AMD FidelityFX CAS, no scaling); p0.x = sharpness 0..1,
// p0.yz = size - 1
const char *const kWgslCasPS =
    "fn L(p: vec2i) -> vec3f { return textureLoad(tex0, clamp(p, vec2i(0, 0), vec2i(psc.p0.yz)), 0).rgb; }\n"
    "@fragment fn main(@builtin(position) pos: vec4f) -> @location(0) vec4f {\n"
    "    let q = vec2i(pos.xy);\n"
    "    let a = L(q + vec2i(-1, -1)); let b = L(q + vec2i(0, -1)); let c = L(q + vec2i(1, -1));\n"
    "    let d = L(q + vec2i(-1, 0)); let e = L(q); let f = L(q + vec2i(1, 0));\n"
    "    let g = L(q + vec2i(-1, 1)); let h = L(q + vec2i(0, 1)); let i = L(q + vec2i(1, 1));\n"
    "    var mn = min(min(min(d, e), min(f, b)), h);\n"
    "    mn += min(mn, min(min(a, c), min(g, i)));\n"
    "    var mx = max(max(max(d, e), max(f, b)), h);\n"
    "    mx += max(mx, max(max(a, c), max(g, i)));\n"
    "    var amp = clamp(min(mn, vec3f(2.0) - mx) / max(mx, vec3f(1e-5)), vec3f(0.0), vec3f(1.0));\n"
    "    amp = sqrt(amp);\n"
    "    let peak = -1.0 / mix(8.0, 5.0, psc.p0.x);\n"
    "    let w = amp * peak;\n"
    "    let o = clamp(((b + d + f + h) * w + e) / (vec3f(1.0) + 4.0 * w), vec3f(0.0), vec3f(1.0));\n"
    "    return vec4f(o, 1.0);\n"
    "}\n";

// The final blit (the picture into the swapchain / the read-back image, inside a viewport): linear filter. Alpha is
// forced to 1: the game's back buffer alpha is whatever its clears and blends left (often 0), and Firefox on macOS
// composites the canvas with that alpha despite alphaMode "opaque" (2026-12-02: a black page).
const char *const kWgslBlitPS =
    "@fragment fn main(@builtin(position) pos: vec4f, @location(0) uv: vec2f) -> @location(0) vec4f {\n"
    "    return vec4f(textureSampleLevel(tex0, smp0, uv, 0.0).rgb, 1.0);\n"
    "}\n";

// The overlay: quads in the picture's y-down NDC (vertex = float2 position + a D3DCOLOR), blended
const char *const kWgslOverlayVS =
    "struct VIn { @location(0) p: vec4f, @location(1) c: vec4f };\n"
    "struct VOut { @builtin(position) pos: vec4f, @location(0) c: vec4f };\n"
    "@vertex fn main(i: VIn) -> VOut {\n"
    "    var o: VOut;\n"
    "    o.pos = vec4f(i.p.x, -i.p.y, 0.0, 1.0);\n"
    "    o.c = i.c;\n"
    "    return o;\n"
    "}\n";
const char *const kWgslOverlayPS =
    "@fragment fn main(@builtin(position) pos: vec4f, @location(0) c: vec4f) -> @location(0) vec4f {\n"
    "    return c;\n"
    "}\n";

// The rectangle clear (WebGPU has no clear-attachment-rect): a full-screen triangle inside a scissor. p0 = colour,
// p1.x = depth. `color` / `depth`: the outputs the pass has (a fragment output without its attachment is an error).
inline const char *WgslClearPS(bool color, bool depth)
{
    if (color && depth)
        return "struct PSC { p0: vec4f, p1: vec4f };\n"
               "@group(0) @binding(1) var<uniform> psc: PSC;\n"
               "struct FOut { @location(0) c: vec4f, @builtin(frag_depth) d: f32 };\n"
               "@fragment fn main() -> FOut { var o: FOut; o.c = psc.p0; o.d = psc.p1.x; return o; }\n";
    if (color)
        return "struct PSC { p0: vec4f, p1: vec4f };\n"
               "@group(0) @binding(1) var<uniform> psc: PSC;\n"
               "@fragment fn main() -> @location(0) vec4f { return psc.p0; }\n";
    if (depth)
        return "struct PSC { p0: vec4f, p1: vec4f };\n"
               "@group(0) @binding(1) var<uniform> psc: PSC;\n"
               "@fragment fn main() -> @builtin(frag_depth) f32 { return psc.p1.x; }\n";
    return "@fragment fn main() {}\n";
}

} // namespace webgpu
} // namespace gfx
