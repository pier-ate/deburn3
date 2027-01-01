// PC port: anti-aliasing, sharpening and the performance overlay (port/gfx/postchain.h).
#include "postchain.h"

#include <port/settings.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

namespace gfx {
namespace {

// Two ping-pong images at the presented picture's size, and the shaders. One backend runs per process.
struct PostState {
    Texture image[2];
    uint32_t imageW[2], imageH[2];
    bool tried, ok;
    Shader vs, resolve, fxaa, cas, overlayVS, overlayPS;
};
PostState s_post;

const char *const kPostVS =
    "struct VOut { float4 pos : SV_Position; [[vk::location(0)]] float2 uv : TEXCOORD0; };\n"
    "VOut main(uint id : SV_VertexID) {\n"
    "    VOut o; float2 p = float2((id << 1) & 2, id & 2);\n"
    "    o.uv = p; o.pos = float4(p * 2.0 - 1.0, 0.0, 1.0); return o;\n"
    "}\n";
const char *const kPostCommon =
    "[[vk::binding(1, 0)]] cbuffer PSC : register(b1) { float4 p0; float4 p1; };\n"
    "[[vk::binding(2, 0)]] Texture2D tex0 : register(t0);\n"
    "[[vk::binding(6, 0)]] SamplerState smp0 : register(s0);\n";
// p0 = (k, source width - 1, source height - 1): the k x k source texels under each output pixel, averaged
const char *const kResolvePS =
    "float4 main(float4 pos : SV_Position) : SV_Target {\n"
    "    int k = (int)p0.x; int2 base = int2(pos.xy) * k; int2 hi = int2(p0.yz); float4 sum = 0;\n"
    "    for (int j = 0; j < k; j++) for (int i = 0; i < k; i++) sum += tex0.Load(int3(min(base + int2(i, j), hi), 0));\n"
    "    return float4(sum.rgb / (float)(k * k), 1.0);\n"
    "}\n";
// FXAA (after Timothy Lottes' FXAA, the compact "console" form): flat areas are left alone (local contrast below
// max(1/32, 1/8 of the brightest neighbour)); on an edge, two or four taps along the edge's direction. p0.xy = 1 / size
const char *const kFxaaPS =
    "float Luma(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }\n"
    "float3 S(float2 uv) { return tex0.SampleLevel(smp0, uv, 0).rgb; }\n"
    "float4 main(float4 pos : SV_Position, [[vk::location(0)]] float2 uv : TEXCOORD0) : SV_Target {\n"
    "    float2 r = p0.xy;\n"
    "    float3 m = S(uv);\n"
    "    float nw = Luma(S(uv + float2(-1, -1) * r)), ne = Luma(S(uv + float2(1, -1) * r));\n"
    "    float sw = Luma(S(uv + float2(-1, 1) * r)), se = Luma(S(uv + float2(1, 1) * r)), lm = Luma(m);\n"
    "    float lo = min(lm, min(min(nw, ne), min(sw, se))), hi = max(lm, max(max(nw, ne), max(sw, se)));\n"
    "    if (hi - lo < max(0.0312, hi * 0.125)) return float4(m, 1.0);\n"
    "    float2 dir = float2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));\n"
    "    float reduce = max((nw + ne + sw + se) * (0.25 / 8.0), 1.0 / 128.0);\n"
    "    float rcpMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);\n"
    "    dir = clamp(dir * rcpMin, -8.0, 8.0) * r;\n"
    "    float3 a = 0.5 * (S(uv + dir * (1.0 / 3.0 - 0.5)) + S(uv + dir * (2.0 / 3.0 - 0.5)));\n"
    "    float3 b = a * 0.5 + 0.25 * (S(uv - dir * 0.5) + S(uv + dir * 0.5));\n"
    "    float lb = Luma(b);\n"
    "    return float4((lb < lo || lb > hi) ? a : b, 1.0);\n"
    "}\n";
// Contrast-adaptive sharpening (the algorithm of AMD FidelityFX CAS, no scaling): a cross-shaped negative lobe whose
// weight follows the local contrast, so already sharp edges and noise are not over-sharpened. p0.x = sharpness 0..1,
// p0.yz = size - 1
const char *const kCasPS =
    "float3 L(int2 p) { return tex0.Load(int3(clamp(p, int2(0, 0), int2(p0.yz)), 0)).rgb; }\n"
    "float4 main(float4 pos : SV_Position) : SV_Target {\n"
    "    int2 q = int2(pos.xy);\n"
    "    float3 a = L(q + int2(-1, -1)), b = L(q + int2(0, -1)), c = L(q + int2(1, -1));\n"
    "    float3 d = L(q + int2(-1, 0)), e = L(q), f = L(q + int2(1, 0));\n"
    "    float3 g = L(q + int2(-1, 1)), h = L(q + int2(0, 1)), i = L(q + int2(1, 1));\n"
    "    float3 mn = min(min(min(d, e), min(f, b)), h);\n"
    "    mn += min(mn, min(min(a, c), min(g, i)));\n"
    "    float3 mx = max(max(max(d, e), max(f, b)), h);\n"
    "    mx += max(mx, max(max(a, c), max(g, i)));\n"
    "    float3 amp = saturate(min(mn, 2.0 - mx) / max(mx, 1e-5));\n"
    "    amp = sqrt(amp);\n"
    "    float peak = -1.0 / lerp(8.0, 5.0, p0.x);\n"
    "    float3 w = amp * peak;\n"
    "    float3 o = saturate(((b + d + f + h) * w + e) / (1.0 + 4.0 * w));\n"
    "    return float4(o, 1.0);\n"
    "}\n";
const char *const kOverlayVS =
    "struct VIn { [[vk::location(0)]] float4 p : TEXCOORD0; [[vk::location(1)]] float4 c : TEXCOORD1; };\n"
    "struct VOut { float4 pos : SV_Position; [[vk::location(0)]] float4 c : COLOR0; };\n"
    "VOut main(VIn i) { VOut o; o.pos = float4(i.p.xy, 0.0, 1.0); o.c = i.c; return o; }\n";
const char *const kOverlayPS =
    "float4 main(float4 pos : SV_Position, [[vk::location(0)]] float4 c : COLOR0) : SV_Target { return c; }\n";

bool PostShaders(const PostBackend &b)
{
    if (s_post.tried)
        return s_post.ok;
    s_post.tried = true;
    std::string common(kPostCommon);
    s_post.vs = b.createShader(STAGE_VERTEX, kPostVS);
    s_post.resolve = b.createShader(STAGE_PIXEL, (common + kResolvePS).c_str());
    s_post.fxaa = b.createShader(STAGE_PIXEL, (common + kFxaaPS).c_str());
    s_post.cas = b.createShader(STAGE_PIXEL, (common + kCasPS).c_str());
    s_post.overlayVS = b.createShader(STAGE_VERTEX, kOverlayVS);
    s_post.overlayPS = b.createShader(STAGE_PIXEL, kOverlayPS);
    s_post.ok = s_post.vs && s_post.resolve && s_post.fxaa && s_post.cas && s_post.overlayVS && s_post.overlayPS;
    if (!s_post.ok)
        fprintf(stderr, "deburn3: %s: the post-processing shaders did not compile: anti-aliasing, sharpening and "
                        "the overlay are off\n", b.name);
    return s_post.ok;
}

// One of the two images of the presented size (re-created when the size changes)
Texture PostTarget(const PostBackend &b, int i, uint32_t w, uint32_t h)
{
    if (s_post.image[i] && s_post.imageW[i] == w && s_post.imageH[i] == h)
        return s_post.image[i];
    if (s_post.image[i])
        b.destroyTexture(s_post.image[i]);
    s_post.image[i] = b.createTarget(w, h);
    s_post.imageW[i] = w;
    s_post.imageH[i] = h;
    return s_post.image[i];
}

void InitDraw(DrawCall &dc, Shader vs, Shader ps)
{
    memset(&dc, 0, sizeof dc);
    dc.state.vs = vs;
    dc.state.ps = ps;
    dc.state.topology = TOPO_TRIANGLES;
    dc.state.colorWriteMask = 0xF;
    dc.state.cull = CULL_NONE;
    dc.state.depthFunc = CMP_ALWAYS;
    for (int t = 0; t < kMaxTextures; t++) {
        dc.samplers[t].minFilter = dc.samplers[t].magFilter = FILTER_LINEAR;
        dc.samplers[t].u = dc.samplers[t].v = dc.samplers[t].w = ADDR_CLAMP;
    }
    dc.scissor = {0, 0, 1 << 20, 1 << 20};   // the backend clips it to the target
}

// A full-screen pass of `ps` reading `src` into `dst`
void PostPass(const PostBackend &b, Shader ps, Texture src, Texture dst, const float *p0)
{
    DrawCall dc;
    InitDraw(dc, s_post.vs, ps);
    dc.vertexCount = 3;
    float consts[8] = {p0[0], p0[1], p0[2], p0[3], 0, 0, 0, 0};
    dc.psConstants = consts;
    dc.psConstantBytes = sizeof consts;
    dc.textures[0] = src;
    b.setRenderTarget(dst, 0);
    b.draw(dc);
}

// 5 x 7 glyphs of the overlay's characters (rows top-down, bit 4 = the left column)
struct Glyph { char c; uint8_t rows[7]; };
const Glyph kGlyphs[] = {
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}, {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}}, {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}}, {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}}, {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}}, {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}}, {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
};

// The overlay's text in the top-right corner of `dst` (w x h; pc-port.md "Performance overlay levels"), each glyph
// pixel a small quad. Kept quiet on purpose: a glyph pixel of 1/360 of the picture's height (7-pixel-high text at
// 480 lines, 21 at 1080), right-aligned in the picture's top-right corner inside the game's own black top band
// (above the race HUD's LAP panel in every widescreen / Fill / HUD layout), soft grey figures with dimmer units, a
// one-pixel shadow for bright skies, on a faint dark plate. Drawn after supersampling's box filter, at the size
// presented, so it is equally crisp with SSAA.
void DrawOverlay(const PostBackend &be, Texture dst, uint32_t w, uint32_t h, const char *text)
{
    struct V { float x, y; uint32_t c; };
    std::vector<V> v;
    float px = floorf((float)h / 360.0f + 0.5f);   // one glyph pixel: 1 at 480, 2 at 720, 3 at 1080, 6 at 2160
    if (px < 1.0f) px = 1.0f;
    size_t n = strlen(text);
    const uint32_t kPlate = 0x50000000u;      // 0xAARRGGBB: black at 31 %
    const uint32_t kShadow = 0x90000000u;
    const uint32_t kFigure = 0xE0DCE0E4u;     // light grey, faintly cool
    const uint32_t kUnit = 0xD0939AA3u;       // the units and labels, dimmer
    float textW = ((float)n * 6.0f - 1.0f) * px;
    // centred in the black band the game itself keeps at the top of its picture (16 of 480 lines: h / 30, in every
    // race and menu screen), so the plate never straddles the band's edge; the right margin a little wider
    float pad = px;
    float plateH = 7.0f * px + 2.0f * pad;
    float top = floorf(((float)h / 30.0f - plateH) * 0.5f);
    if (top < 1.0f) top = 1.0f;
    float x0 = (float)w - (top + 2.0f * px) - pad - textW, y0 = top + pad;
    auto quad = [&](float ax, float ay, float bx, float by, uint32_t c) {
        float l = ax / (float)w * 2.0f - 1.0f, r = bx / (float)w * 2.0f - 1.0f;
        float t = ay / (float)h * 2.0f - 1.0f, b = by / (float)h * 2.0f - 1.0f;
        V q[6] = {{l, t, c}, {r, t, c}, {r, b, c}, {l, t, c}, {r, b, c}, {l, b, c}};
        v.insert(v.end(), q, q + 6);
    };
    quad(x0 - pad, y0 - pad, x0 + textW + pad, y0 + 7.0f * px + pad, kPlate);
    for (int pass = 0; pass < 2; pass++) {   // the shadow, then the text
        float off = pass ? 0.0f : px;
        for (size_t i = 0; i < n; i++) {
            char ch = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 32) : text[i];
            const Glyph *g = NULL;
            for (const Glyph &k : kGlyphs)
                if (k.c == ch)
                    g = &k;
            if (!g)
                continue;
            bool figure = (ch >= '0' && ch <= '9') || ch == '.' || ch == '-';
            uint32_t col = pass ? (figure ? kFigure : kUnit) : kShadow;
            for (int r = 0; r < 7; r++)
                for (int c = 0; c < 5; c++)
                    if (g->rows[r] & (0x10 >> c)) {
                        float gx = x0 + ((float)i * 6.0f + (float)c) * px + off, gy = y0 + (float)r * px + off;
                        quad(gx, gy, gx + px, gy + px, col);
                    }
        }
    }
    DrawCall dc;
    InitDraw(dc, s_post.overlayVS, s_post.overlayPS);
    dc.state.blendEnable = 1;
    dc.state.srcBlend = BF_SRC_ALPHA;
    dc.state.dstBlend = BF_INV_SRC_ALPHA;
    dc.state.blendOp = BO_ADD;
    dc.state.streamStride[0] = sizeof(V);
    dc.state.attributes[0] = {0, VF_FLOAT2, 0};
    dc.state.attributes[1] = {0, VF_BGRA8_UNORM, 8};
    dc.streams[0].data = v.data();
    dc.streams[0].bytes = (uint32_t)(v.size() * sizeof(V));
    dc.vertexCount = (uint32_t)v.size();
    be.setRenderTarget(dst, 0);
    be.draw(dc);
}

} // namespace

Texture RunPostChain(const PostBackend &b, Texture backBuffer, uint32_t *w, uint32_t *h)
{
    const PortSettings &st = PortSettingsGet();
    int k = SupersampleFactor();
    bool fxaa = st.antiAlias == AA_FXAA;
    float sharpen = (float)st.sharpen / 100.0f;
    const char *text = OverlayText();
    bool overlay = text && *text;
    if ((k <= 1 && !fxaa && sharpen <= 0.0f && !overlay) || !PostShaders(b))
        return backBuffer;
    uint32_t bw = *w, bh = *h;
    uint32_t pw = k > 1 ? (bw + (uint32_t)k / 2) / (uint32_t)k : bw, ph = k > 1 ? (bh + (uint32_t)k / 2) / (uint32_t)k : bh;
    Texture src = backBuffer;
    int next = 0;
    auto dst = [&]() { Texture t = PostTarget(b, next, pw, ph); next ^= 1; return t; };
    if (k > 1 || (!fxaa && sharpen <= 0.0f)) {   // the box filter (k = 1: a copy, so the overlay never touches the game's image)
        float p[4] = {(float)k, (float)bw - 1.0f, (float)bh - 1.0f, 0.0f};
        Texture t = dst();
        PostPass(b, s_post.resolve, src, t, p);
        src = t;
    }
    if (fxaa) {
        float p[4] = {1.0f / (float)pw, 1.0f / (float)ph, 0.0f, 0.0f};
        Texture t = dst();
        PostPass(b, s_post.fxaa, src, t, p);
        src = t;
    }
    if (sharpen > 0.0f) {
        float p[4] = {sharpen > 1.0f ? 1.0f : sharpen, (float)pw - 1.0f, (float)ph - 1.0f, 0.0f};
        Texture t = dst();
        PostPass(b, s_post.cas, src, t, p);
        src = t;
    }
    if (overlay)
        DrawOverlay(b, src, pw, ph, text);
    *w = pw;
    *h = ph;
    return src;
}

} // namespace gfx
