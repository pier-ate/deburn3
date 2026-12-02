// Standalone test of the WebGPU backend through gfx.h (docs/research/pc-port-web.md "WebGPU backend"): a few draws
// with hand-written WGSL that follows the binding contract, then pixel checks on gfx::ReadBackBuffer. Not part of the
// game: build and run it with port/gfx/webgpu/test/run_test.py.
//
// Scenes: a clear, a BGRA8 texture, a BC1 texture, a BC3 texture blended, a triangle fan with vertex colours, a
// render-to-texture pass sampled by the next draw, a scissored clear, and an occlusion query; every check prints
// PASS / FAIL on stderr and the run ends with "wgpu_test: ALL PASS" or "wgpu_test: FAILED n".
#include "../../gfx.h"

#include <port/settings.h>

#include <emscripten/emscripten.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dirent.h>

#include <string>
#include <vector>

// what gfx.cpp takes from the port: no settings file, a scripted run (so a fixed 1x scale)
static PortSettings s_settings;
const PortSettings &PortSettingsGet() { return s_settings; }
const char *PortSettingsPath() { return NULL; }
bool PortRunScripted() { return true; }

using namespace gfx;

static const char *kVS =
    "struct VOut {\n"
    "    @builtin(position) pos: vec4f,\n"
    "    @location(0) d0: vec4f, @location(1) d1: vec4f, @location(2) t0: vec4f, @location(3) t1: vec4f,\n"
    "    @location(4) t2: vec4f, @location(5) t3: vec4f, @location(6) fog: vec4f,\n"
    "};\n"
    "struct VSC { c: array<vec4f, 192>, xd: array<vec4f, 28> };\n"
    "@group(0) @binding(0) var<uniform> vsc: VSC;\n"
    "@vertex fn main(@location(0) p: vec4f, @location(1) uv: vec4f, @location(2) col: vec4f) -> VOut {\n"
    "    var o: VOut;\n"
    "    o.pos = vec4f(p.xyz, 1.0);\n"
    "    o.d0 = col; o.d1 = vec4f(0.0); o.t0 = uv; o.t1 = vec4f(0.0); o.t2 = vec4f(0.0); o.t3 = vec4f(0.0);\n"
    "    o.fog = vsc.c[0];\n"
    "    return o;\n"
    "}\n";
static const char *kPS =
    "struct VOut {\n"
    "    @builtin(position) pos: vec4f,\n"
    "    @location(0) d0: vec4f, @location(1) d1: vec4f, @location(2) t0: vec4f, @location(3) t1: vec4f,\n"
    "    @location(4) t2: vec4f, @location(5) t3: vec4f, @location(6) fog: vec4f,\n"
    "};\n"
    "@group(0) @binding(2) var tex0: texture_2d<f32>;\n"
    "@group(0) @binding(6) var smp0: sampler;\n"
    "@fragment fn main(i: VOut) -> @location(0) vec4f { return textureSample(tex0, smp0, i.t0.xy) * i.d0; }\n";

struct Vertex { float x, y, z, u, v; uint32_t color; };

static int s_fail = 0;
static void Check(const char *what, bool ok, const char *detail = "")
{
    fprintf(stderr, "wgpu_test: %s %s %s\n", ok ? "PASS" : "FAIL", what, detail);
    if (!ok)
        s_fail++;
}

static void Draw(Shader vs, Shader ps, const Vertex *v, uint32_t nv, const uint16_t *idx, uint32_t ni, Topology topo,
                 Texture tex, bool blend, bool depthTest = false, bool linear = false)
{
    DrawCall dc;
    memset(&dc, 0, sizeof dc);
    dc.state.vs = vs;
    dc.state.ps = ps;
    dc.state.topology = topo;
    dc.state.colorWriteMask = 0xF;
    dc.state.cull = CULL_NONE;
    dc.state.depthTest = depthTest;
    dc.state.depthWrite = depthTest;
    dc.state.depthFunc = CMP_LESS_EQUAL;
    dc.state.blendEnable = blend;
    dc.state.srcBlend = BF_SRC_ALPHA;
    dc.state.dstBlend = BF_INV_SRC_ALPHA;
    dc.state.blendOp = BO_ADD;
    dc.state.streamStride[0] = sizeof(Vertex);
    dc.state.attributes[0] = {0, VF_FLOAT3, 0};
    dc.state.attributes[1] = {0, VF_FLOAT2, 12};
    dc.state.attributes[2] = {0, VF_BGRA8_UNORM, 20};
    dc.streams[0].data = v;
    dc.streams[0].bytes = nv * sizeof(Vertex);
    dc.vertexCount = idx ? ni : nv;
    dc.indices = idx;
    dc.textures[0] = tex;
    for (int t = 0; t < kMaxTextures; t++) {
        dc.samplers[t].minFilter = dc.samplers[t].magFilter = linear ? FILTER_LINEAR : FILTER_POINT;
        dc.samplers[t].u = dc.samplers[t].v = dc.samplers[t].w = ADDR_CLAMP;
    }
    dc.scissor = {0, 0, 1 << 16, 1 << 16};
    gfx::Draw(dc);
}

// a quad in the pixel rectangle (x, y, w, h) of the 640 x 480 picture (clip space is y up here: hand-written VS)
static void Quad(Shader vs, Shader ps, float x, float y, float w, float h, uint32_t color, Texture tex, bool blend,
                 float z = 0.5f, bool depthTest = false)
{
    float l = x / 640.0f * 2.0f - 1.0f, r = (x + w) / 640.0f * 2.0f - 1.0f;
    float t = 1.0f - y / 480.0f * 2.0f, b = 1.0f - (y + h) / 480.0f * 2.0f;
    Vertex v[4] = {{l, t, z, 0, 0, color}, {r, t, z, 1, 0, color}, {r, b, z, 1, 1, color}, {l, b, z, 0, 1, color}};
    uint16_t idx[6] = {0, 1, 2, 0, 2, 3};
    Draw(vs, ps, v, 4, idx, 6, TOPO_TRIANGLES, tex, blend, depthTest);
}

static int s_imgW = 640, s_scale = 1;   // the image being checked: its width and its scale over the 640 x 480 scene
static uint32_t Px(const std::vector<uint32_t> &img, int x, int y)
{
    return img[(size_t)(y * s_scale + s_scale / 2) * s_imgW + x * s_scale + s_scale / 2] & 0xFFFFFF;
}

static bool Near(uint32_t a, uint32_t b, int tol)
{
    for (int s = 0; s <= 16; s += 8)
        if (abs((int)((a >> s) & 255) - (int)((b >> s) & 255)) > tol)
            return false;
    return true;
}

static void CheckPx(const std::vector<uint32_t> &img, const char *what, int x, int y, uint32_t rgb, int tol = 2)
{
    uint32_t got = Px(img, x, y);
    char d[64];
    snprintf(d, sizeof d, "(%d,%d) got %06X want %06X", x, y, got, rgb);
    Check(what, Near(got, rgb, tol), d);
}

// Every shader of a $B3_WGSL_DUMP folder (preloaded as /corpus when the test was built with it: the 72 shaders of the
// game's scenes, pc-port-web.md "Validation"), each drawn once with a hand-written partner so that its pipeline is
// created: a pixel shader after kVS, a vertex shader before kPS (every vertex register read from the constant stream).
// A shader the browser rejects shows up as a "webgpu: error" line, which run_test.py counts.
static void RunCorpus(Shader handVs, Shader handPs, Texture white)
{
    DIR *d = opendir("/corpus");
    if (!d)
        return;
    int vsN = 0, psN = 0;
    SetRenderTarget(BackBuffer(), 0);
    while (struct dirent *e = readdir(d)) {
        std::string name = e->d_name;
        bool isVs = name.size() > 8 && name.compare(name.size() - 8, 8, ".vs.wgsl") == 0;
        bool isPs = name.size() > 8 && name.compare(name.size() - 8, 8, ".ps.wgsl") == 0;
        if (!isVs && !isPs)
            continue;
        std::string text;
        if (FILE *f = fopen(("/corpus/" + name).c_str(), "rb")) {
            char buf[4096];
            size_t n;
            while ((n = fread(buf, 1, sizeof buf, f)) > 0)
                text.append(buf, n);
            fclose(f);
        }
        Shader s = CreateShader(isVs ? STAGE_VERTEX : STAGE_PIXEL, text.c_str());
        if (isPs) {
            Vertex v[3] = {{-0.9f, 0.9f, 0.5f, 0, 0, 0xFFFFFFFF}, {-0.5f, 0.9f, 0.5f, 1, 0, 0xFFFFFFFF},
                           {-0.9f, 0.5f, 0.5f, 0, 1, 0xFFFFFFFF}};
            Draw(handVs, s, v, 3, NULL, 0, TOPO_TRIANGLES, white, false);
            psN++;
        } else {
            DrawCall dc;
            memset(&dc, 0, sizeof dc);
            dc.state.vs = s;
            dc.state.ps = handPs;
            dc.state.topology = TOPO_TRIANGLES;
            dc.state.colorWriteMask = 0xF;
            dc.state.depthFunc = CMP_ALWAYS;
            dc.vertexCount = 3;
            dc.textures[0] = white;
            dc.scissor = {0, 0, 640, 480};
            gfx::Draw(dc);
            vsN++;
        }
    }
    closedir(d);
    gfx::Present();
    gfx::Present();
    fprintf(stderr, "wgpu_test: corpus: %d pixel and %d vertex shaders drawn\n", psN, vsN);
}

int main(int argc, char **argv)
{
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "nobc"))   // the page's ?nobc=1: BC textures decoded on the CPU
            setenv("B3_WEBGPU_NOBC", "1", 1);
    InitDesc desc = {"wgpu_test", 640, 480, 0, 0};
    if (!gfx::Init(desc) || IsHeadless()) {
        fprintf(stderr, "wgpu_test: FAILED the WebGPU backend did not start\n");
        return 1;
    }
    fprintf(stderr, "wgpu_test: backend %s, shaders in %s\n", BackendName(), ShaderLanguage() == LANG_WGSL ? "WGSL" : "HLSL");
    Check("shader language is WGSL", ShaderLanguage() == LANG_WGSL);
    Shader vs = CreateShader(STAGE_VERTEX, kVS), ps = CreateShader(STAGE_PIXEL, kPS);
    Check("shaders created", vs && ps);

    // a 4 x 4 BGRA8 checker: red / blue
    uint32_t checker[16];
    for (int i = 0; i < 16; i++)
        checker[i] = ((i % 4 + i / 4) & 1) ? 0xFF0000FFu : 0xFFFF0000u;   // BGRA dword: 0xAARRGGBB
    TextureDesc td = {4, 4, 1, FMT_BGRA8, TEX_SAMPLED};
    Texture checkerTex = CreateTexture(td);
    UploadTexture(checkerTex, 0, 0, checker, 16);
    // BC1 8 x 8: four blocks, each solid colour0 (indices 0): RGB565 F800 (red), 07E0 (green), 001F (blue), FFFF (white)
    TextureDesc bd = {8, 8, 1, FMT_BC1, TEX_SAMPLED};
    Texture bc1 = CreateTexture(bd);
    uint16_t cols[4] = {0xF800, 0x07E0, 0x001F, 0xFFFF};
    uint8_t blocks1[4][8];
    for (int i = 0; i < 4; i++) {
        memset(blocks1[i], 0, 8);
        blocks1[i][0] = (uint8_t)cols[i];
        blocks1[i][1] = (uint8_t)(cols[i] >> 8);
        blocks1[i][2] = 0;   // colour1 = 0 < colour0: 4-colour mode, all indices 0 -> colour0
    }
    UploadTexture(bc1, 0, 0, blocks1, 16);   // two blocks per block row
    // BC3 4 x 4: one block, alpha0 = alpha1 = 128, colour0 = F800 red, all indices 0
    TextureDesc cd = {4, 4, 1, FMT_BC3, TEX_SAMPLED};
    Texture bc3 = CreateTexture(cd);
    uint8_t block3[16] = {128, 128, 0, 0, 0, 0, 0, 0, 0x00, 0xF8, 0, 0, 0, 0, 0, 0};
    UploadTexture(bc3, 0, 0, block3, 16);
    // a render target 64 x 64 and the depth buffer
    TextureDesc rd = {64, 64, 1, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET};
    Texture rt = CreateTexture(rd);
    TextureDesc dd = {640, 480, 1, FMT_D24S8, TEX_DEPTH};
    Texture depth = CreateTexture(dd);
    Texture bb = BackBuffer();
    Texture white = CreateTexture({1, 1, 1, FMT_BGRA8, TEX_SAMPLED});
    uint32_t w1 = 0xFFFFFFFFu;
    UploadTexture(white, 0, 0, &w1, 4);

    auto scene = [&]() {
        // the render target: green, with a red triangle in its lower-left half
        SetRenderTarget(rt, 0);
        Clear(CLEAR_COLOR, {0, 0, 64, 64}, 0xFF00FF00, 1.0f, 0);
        Vertex tri[3] = {{-1, 1, 0.5f, 0, 0, 0xFFFF0000}, {-1, -1, 0.5f, 0, 1, 0xFFFF0000}, {1, -1, 0.5f, 1, 1, 0xFFFF0000}};
        Draw(vs, ps, tri, 3, NULL, 0, TOPO_TRIANGLES, white, false);

        SetRenderTarget(bb, depth);
        Clear(CLEAR_COLOR | CLEAR_DEPTH | CLEAR_STENCIL, {0, 0, 640, 480}, 0xFF202040, 1.0f, 0);
        Quad(vs, ps, 20, 20, 160, 160, 0xFFFFFFFF, checkerTex, false);                  // A: 4x4 checker, point filtered
        Quad(vs, ps, 220, 20, 160, 160, 0xFFFFFFFF, bc1, false);                        // B: BC1
        Quad(vs, ps, 20, 220, 160, 160, 0xFFFFFFFF, bc3, true);                         // C: BC3, alpha 128 over the clear
        // D: a triangle fan (hexagon around (500, 300)) with a vertex colour
        {
            Vertex fan[8];
            fan[0] = {500.0f / 640.0f * 2 - 1, 1 - 300.0f / 480.0f * 2, 0.5f, 0, 0, 0xFF00FFFF};
            for (int i = 0; i < 7; i++) {
                float a = (float)i / 6.0f * 6.2831853f;
                fan[1 + i] = {(500.0f + 80.0f * cosf(a)) / 640.0f * 2 - 1, 1 - (300.0f + 80.0f * sinf(a)) / 480.0f * 2,
                              0.5f, 0, 0, 0xFF00FFFF};
            }
            Draw(vs, ps, fan, 8, NULL, 0, TOPO_TRIANGLE_FAN, white, false);
        }
        Quad(vs, ps, 420, 20, 128, 128, 0xFFFFFFFF, rt, false);                         // E: the render target
        // G: an occlusion query round a quad behind a nearer one (depth test) and one in front
        Quad(vs, ps, 240, 260, 100, 100, 0xFFFFFFFF, white, false, 0.2f, true);
        BeginQuery(0);
        Quad(vs, ps, 250, 270, 40, 40, 0xFF00FF00, white, false, 0.8f, true);           // behind: fails the depth test
        Quad(vs, ps, 300, 320, 20, 20, 0xFF00FF00, white, false, 0.1f, true);           // in front: passes
        EndQuery(0);
        // F: a scissored clear
        Clear(CLEAR_COLOR, {560, 400, 40, 40}, 0xFFFF00FF, 1.0f, 0);
    };
    // reads the back buffer (at the internal resolution: s_scale x 640 x 480) and checks the scene's pixels
    auto checkScene = [&](const char *tag) {
        {
            std::vector<uint32_t> img((size_t)PictureW() * PictureH());
            s_imgW = (int)PictureW();
            s_scale = (int)(PictureW() / 640);
            bool ok = ReadBackBuffer(img.data(), PictureW(), PictureH());
            Check(tag, ok);
            if (ok) {
                CheckPx(img, "clear colour", 5, 5, 0x202040);
                CheckPx(img, "A checker texel (0,0) blue", 20 + 20, 20 + 20, 0xFF0000);      // 0xFFFF0000 = red in ARGB
                CheckPx(img, "A checker texel (1,0)", 20 + 60, 20 + 20, 0x0000FF);
                CheckPx(img, "B bc1 red", 220 + 40, 20 + 40, 0xFF0000);
                CheckPx(img, "B bc1 green", 220 + 120, 20 + 40, 0x00FF00);
                CheckPx(img, "B bc1 blue", 220 + 40, 20 + 120, 0x0000FF);
                CheckPx(img, "B bc1 white", 220 + 120, 20 + 120, 0xFFFFFF);
                // C: red at alpha 128 over (0x20,0x20,0x40)
                CheckPx(img, "C bc3 blended", 20 + 80, 220 + 80, 0x901020, 4);
                CheckPx(img, "D fan", 500, 300, 0x00FFFF);
                CheckPx(img, "E render target: red triangle (lower left)", 420 + 20, 20 + 100, 0xFF0000);
                CheckPx(img, "E render target: green clear (upper right)", 420 + 110, 20 + 20, 0x00FF00);
                CheckPx(img, "F scissored clear inside", 580, 420, 0xFF00FF);
                CheckPx(img, "F scissored clear outside", 550, 420, 0x202040);
                CheckPx(img, "G depth: the near quad is white", 245, 265, 0xFFFFFF);
                CheckPx(img, "G depth: the far quad is hidden", 270, 290, 0xFFFFFF);
                CheckPx(img, "G depth: the passing quad is green", 310, 330, 0x00FF00);
            }
        }
    };
    for (int frame = 0; frame < 8; frame++) {
        scene();
        if (frame == 4)
            checkScene("read back the back buffer");
        gfx::Present();
    }
    uint64_t samples = 0;
    int qr = -1;
    for (int i = 0; i < 200 && (qr = QueryResult(0, &samples)) == 0; i++) {
        gfx::Present();
    }
    char d[64];
    snprintf(d, sizeof d, "result %d samples %llu", qr, (unsigned long long)samples);
    Check("occlusion query read back with samples > 0", qr == 1 && samples > 0, d);
    RunCorpus(vs, ps, white);
    // the window's picture, and the post chain on it: FXAA + sharpening + the performance overlay (flat areas stay)
    uint32_t ow = 0, oh = 0;
    OutputSize(&ow, &oh);
    char dd2[96];
    snprintf(dd2, sizeof dd2, "output %ux%u", ow, oh);
    Check("output size known", ow > 0 && oh > 0, dd2);
    std::vector<uint32_t> out((size_t)ow * oh);
    Check("read the output", ow && oh && ReadOutput(out.data(), ow, oh));
    s_settings.antiAlias = AA_FXAA;
    s_settings.sharpen = 50;
    s_settings.perfOverlay = PERF_FULL;
    SetOverlayText("60.0 FPS  16.7 MS  WORK 5.0 MS");
    for (int i = 0; i < 3; i++) {
        scene();
        gfx::Present();
    }
    scene();
    std::vector<uint32_t> post((size_t)ow * oh);
    bool pok = ow && oh && ReadOutput(post.data(), ow, oh);
    Check("read the output with FXAA, sharpening and the overlay", pok);
    if (pok) {
        // the picture is fitted into the output with the display aspect: compare the middle of quad B's red block
        int pw = (int)(oh * 4 / 3 > ow ? ow : oh * 4 / 3), ph = pw * 3 / 4;
        int ox = ((int)ow - pw) / 2, oy = ((int)oh - ph) / 2;
        uint32_t got = post[(size_t)(oy + (20 + 40) * ph / 480) * ow + ox + (220 + 40) * pw / 640] & 0xFFFFFF;
        Check("post chain keeps a flat colour", Near(got, 0xFF0000, 8));
        bool overlay = false;   // the overlay plate / text change pixels in the picture's top-right corner
        for (int y = 0; y < ph / 20 && !overlay; y++)
            for (int x = pw * 3 / 4; x < pw && !overlay; x++)
                if ((post[(size_t)(oy + y) * ow + ox + x] & 0xFFFFFF) != (out[(size_t)(oy + y) * ow + ox + x] & 0xFFFFFF))
                    overlay = true;
        Check("the overlay drew into the picture", overlay);
    }
    // 2 x 2 supersampling: every render target is re-created at twice the size (SetAntiAlias -> RescaleTargets), the
    // box filter brings the picture back for the output
    s_settings.antiAlias = AA_SSAA4;
    s_settings.sharpen = 0;
    s_settings.perfOverlay = PERF_OFF;
    SetAntiAlias(AA_SSAA4);
    char dd3[64];
    snprintf(dd3, sizeof dd3, "picture %ux%u", PictureW(), PictureH());
    Check("supersampling doubles the picture", PictureW() == 1280 && PictureH() == 960, dd3);
    for (int i = 0; i < 3; i++) {
        scene();
        gfx::Present();
    }
    scene();
    checkScene("read back the supersampled back buffer");
    scene();
    std::vector<uint32_t> ss((size_t)ow * oh);
    Check("read the supersampled output", ow && oh && ReadOutput(ss.data(), ow, oh));
    for (int i = 0; i < 3; i++)
        gfx::Present();
    if (s_fail) {
        fprintf(stderr, "wgpu_test: FAILED %d\n", s_fail);
        return 1;
    }
    fprintf(stderr, "wgpu_test: ALL PASS\n");
    return 0;
}
