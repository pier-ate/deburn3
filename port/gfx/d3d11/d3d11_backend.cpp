// PC port: the Direct3D 11 backend of port/gfx/gfx.h, for graphics cards without a Vulkan 1.3 driver (`--renderer
// d3d11` or $B3_GFX=d3d11; gfx.cpp also tries it when Vulkan does not start).
//
// Feature level 11_0, immediate context only. d3d11.dll, dxgi.dll and d3dcompiler_47.dll belong to Windows and are
// loaded in InitImpl, not linked: start-up must have mapped the Xbox memory ranges before any of them takes addresses.
// The game draws into an offscreen back buffer at the internal resolution; Present draws it, aspect-correct, into a
// flip-model swapchain.
//
// Where Direct3D differs from the interface's (Vulkan's) conventions:
// - Clip space is y up here: AdaptHlsl negates SV_Position.y at the end of every vertex shader. Pixels, winding and
//   scissors then agree with Vulkan's, so nothing else changes.
// - No scaled-integer vertex formats (VF_SHORT*): the shader reads them as int4 and converts (InputFixes).
// - No 3-component 8 / 16-bit formats: fetched as 4 components, with w replaced by 1 (InputFixes).
// - No triangle fans: drawn as indexed lists.
// - A depth buffer must have the colour target's size: others get a stand-in of that size (DepthFor).
// - Clears take no rectangle: a partial clear is a quad (ClearQuad).
// - BC textures need a size in multiples of 4: smaller ones are decoded on the CPU.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_5.h>

#include <SDL3/SDL.h>

#include "../gfx.h"
#include "../postchain.h"
#include "../shadercache.h"
#include "../webgpu/wgpu_bc.h"
#include <port/settings.h>
#include <port/window.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace gfx {
namespace {

// The backend's own render targets (the post chain's images): created at the size given, not scaled by RenderScaleX/Y,
// and left alone by RescaleTargetsImpl
const uint32_t TEX_NOSCALE = 0x80000000u;
const uint32_t kRingBytes = 16u << 20;

template <class T> void SafeRelease(T *&p)
{
    if (p)
        p->Release();
    p = NULL;
}

struct Image {
    bool live;
    TextureDesc base;   // as requested (the game's size: RescaleTargetsImpl re-creates targets from it)
    TextureDesc desc;
    bool decodeBc;      // a BC format held as BGRA8 (its size is not a multiple of 4)
    DXGI_FORMAT format;
    ID3D11Texture2D *tex;
    ID3D11ShaderResourceView *srv;
    ID3D11RenderTargetView *rtv[6];   // level 0 of each layer
    ID3D11DepthStencilView *dsv;
};

// How a vertex shader must read attribute i (a bit per attribute), for formats Direct3D 11 does not have
struct InputFixes {
    uint16_t asInt;   // declared int4: the integers are converted to float
    uint16_t wOne;    // w is not in the vertex: 1
    uint32_t Key() const { return (uint32_t)asInt << 16 | wOne; }
};

struct VertexVariant {
    ID3D11VertexShader *vs;
    std::vector<uint8_t> code;   // for CreateInputLayout
};

struct ShaderEntry {
    ShaderStage stage;
    std::string hlsl;            // adapted (AdaptHlsl)
    ID3D11PixelShader *ps;
    uint8_t cubeMask;            // pixel shaders: the texture slots declared TextureCube
    std::unordered_map<uint32_t, VertexVariant> variants;   // vertex shaders, by InputFixes::Key
};

struct Pipeline {
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11InputLayout *layout;
    ID3D11BlendState *blend;
    ID3D11DepthStencilState *depth;
    ID3D11RasterizerState *raster;
    D3D11_PRIMITIVE_TOPOLOGY topology;
    uint8_t cubeMask;
};

struct ConstantBuffer {
    ID3D11Buffer *buffer;
    uint32_t size;
    std::vector<uint8_t> last;   // what it holds: an unchanged block is not written again
};

struct State {
    SDL_Window *window;
    ID3D11Device *device;
    ID3D11DeviceContext *ctx;
    IDXGIFactory2 *factory;
    ID3D11InfoQueue *messages;   // $B3_D3D_DEBUG=1
    IDXGISwapChain1 *swapchain;
    UINT swapFlags;
    uint32_t swapW, swapH;
    bool tearing, vsync;

    std::vector<Image> images;   // index = Texture handle
    std::vector<uint32_t> freeImages;
    std::vector<ShaderEntry> shaders;   // index = Shader handle
    std::unordered_map<std::string, Shader> shaderByText;
    std::unordered_map<std::string, Pipeline> pipelines;
    std::unordered_map<std::string, ID3D11InputLayout *> layouts;
    std::unordered_map<std::string, ID3D11BlendState *> blends;
    std::unordered_map<std::string, ID3D11DepthStencilState *> depths;
    ID3D11RasterizerState *rasters[3];   // by CullMode
    std::unordered_map<std::string, ID3D11SamplerState *> samplers;
    std::map<std::pair<Texture, uint64_t>, Image> standInDepths;   // DepthFor

    Texture backBuffer, white2D, whiteCube;
    Texture rtColor, rtDepth;    // requested
    Image feedback;              // a copy of the colour target for a draw that also samples it

    ID3D11Buffer *ring;          // vertex and index data of the draws
    uint32_t ringSize, ringOffset;
    ConstantBuffer vsConst, psConst;

    // what the context has bound (Invalidate forgets it)
    bool targetsBound;
    uint32_t targetW, targetH;   // the area the colour and depth targets share
    bool targetDepth, targetStencil;
    const Pipeline *pipeline;
    ID3D11ShaderResourceView *srvs[kMaxTextures];
    ID3D11SamplerState *smps[kMaxTextures];
    SamplerState smpDesc[kMaxTextures];

    ID3D11VertexShader *utilVS;  // the full-screen triangle of Blit and ClearQuad
    ID3D11PixelShader *blitPS, *clearPS;
    ID3D11Buffer *utilConst;
    ID3D11SamplerState *linearClamp;
    ID3D11BlendState *writeAll, *writeNone;
    ID3D11RasterizerState *utilRaster;
    ID3D11DepthStencilState *utilDepth[4];   // bit 0: writes depth, bit 1: writes stencil

    ID3D11Query *queries[kMaxQueries];
    uint8_t queryState[kMaxQueries];   // 0 never issued, 1 open, 2 ended
    int openQuery;
};
State s;

void DrainMessages()
{
    if (!s.messages)
        return;
    UINT64 n = s.messages->GetNumStoredMessages();
    for (UINT64 i = 0; i < n; i++) {
        SIZE_T size = 0;
        s.messages->GetMessage(i, NULL, &size);
        std::vector<uint8_t> buf(size);
        D3D11_MESSAGE *m = (D3D11_MESSAGE *)buf.data();
        if (size && SUCCEEDED(s.messages->GetMessage(i, m, &size)) && m->Severity <= D3D11_MESSAGE_SEVERITY_WARNING)
            fprintf(stderr, "deburn3: d3d11: %s: %.*s\n", m->Severity == D3D11_MESSAGE_SEVERITY_WARNING ? "warning" : "error",
                    (int)m->DescriptionByteLength, m->pDescription);
    }
    s.messages->ClearStoredMessages();
}

// For calls that only fail when the device is lost or memory runs out
void Check(HRESULT hr, const char *what)
{
    if (SUCCEEDED(hr))
        return;
    DrainMessages();
    HRESULT why = s.device ? s.device->GetDeviceRemovedReason() : S_OK;
    fprintf(stderr, "deburn3: d3d11: %s failed (0x%08lx, device state 0x%08lx)\n", what, (unsigned long)hr,
            (unsigned long)why);
    fflush(stderr);
    abort();
}

bool IsBlock(Format f) { return f == FMT_BC1 || f == FMT_BC2 || f == FMT_BC3; }

DXGI_FORMAT DxgiFormatOf(Format f)
{
    switch (f) {
    case FMT_BGRA8: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case FMT_BC1: return DXGI_FORMAT_BC1_UNORM;
    case FMT_BC2: return DXGI_FORMAT_BC2_UNORM;
    case FMT_BC3: return DXGI_FORMAT_BC3_UNORM;
    case FMT_D16: return DXGI_FORMAT_D16_UNORM;
    case FMT_D24S8: return DXGI_FORMAT_D24_UNORM_S8_UINT;
    case FMT_D32F: return DXGI_FORMAT_D32_FLOAT;
    default: return DXGI_FORMAT_UNKNOWN;
    }
}

Image *Get(Texture t) { return t && t < s.images.size() && s.images[t].live ? &s.images[t] : NULL; }

// Forgets what is bound: after code that talks to the context itself
void Invalidate()
{
    ID3D11ShaderResourceView *none[kMaxTextures] = {};
    s.ctx->PSSetShaderResources(0, kMaxTextures, none);
    memset(s.srvs, 0, sizeof s.srvs);
    memset(s.smps, 0, sizeof s.smps);
    s.pipeline = NULL;
    s.targetsBound = false;
}

// ---- images ----
void ReleaseImage(Image &im)
{
    SafeRelease(im.srv);
    for (auto &v : im.rtv)
        SafeRelease(v);
    SafeRelease(im.dsv);
    SafeRelease(im.tex);
    im = Image();
}

// An image of exactly d's size: render targets black, depth buffers at 1
bool MakeImage(const TextureDesc &d, Image &im)
{
    im = Image();
    im.base = im.desc = d;
    bool depth = (d.flags & TEX_DEPTH) != 0, cube = (d.flags & TEX_CUBE) != 0;
    if (cube)
        im.desc.height = d.width;
    if (!im.desc.levels)
        im.desc.levels = 1;
    im.decodeBc = IsBlock(d.format) && ((im.desc.width & 3) || (im.desc.height & 3));
    im.format = im.decodeBc ? DXGI_FORMAT_B8G8R8A8_UNORM : DxgiFormatOf(d.format);
    if (im.format == DXGI_FORMAT_UNKNOWN || !im.desc.width || !im.desc.height)
        return false;
    // a plain cube is a target too: CopyToLayer may have to scale a face into it
    bool target = (d.flags & TEX_RENDER_TARGET) || (cube && !IsBlock(d.format) && !depth);
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = im.desc.width;
    td.Height = im.desc.height;
    td.MipLevels = im.desc.levels;
    td.ArraySize = cube ? 6 : 1;
    td.Format = im.format;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = depth ? D3D11_BIND_DEPTH_STENCIL : D3D11_BIND_SHADER_RESOURCE | (target ? D3D11_BIND_RENDER_TARGET : 0);
    td.MiscFlags = cube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;
    HRESULT hr = s.device->CreateTexture2D(&td, NULL, &im.tex);
    if (FAILED(hr)) {
        fprintf(stderr, "deburn3: d3d11: cannot create a %ux%u image (format %d, %u levels, 0x%08lx)\n", td.Width,
                td.Height, (int)td.Format, td.MipLevels, (unsigned long)hr);
        return false;
    }
    if (depth) {
        Check(s.device->CreateDepthStencilView(im.tex, NULL, &im.dsv), "CreateDepthStencilView");
        s.ctx->ClearDepthStencilView(im.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    } else {
        Check(s.device->CreateShaderResourceView(im.tex, NULL, &im.srv), "CreateShaderResourceView");
    }
    if (target) {
        for (UINT layer = 0; layer < td.ArraySize; layer++) {
            D3D11_RENDER_TARGET_VIEW_DESC rd = {};
            rd.Format = im.format;
            rd.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
            rd.Texture2DArray.FirstArraySlice = layer;
            rd.Texture2DArray.ArraySize = 1;
            Check(s.device->CreateRenderTargetView(im.tex, &rd, &im.rtv[layer]), "CreateRenderTargetView");
            const float black[4] = {0, 0, 0, 0};
            s.ctx->ClearRenderTargetView(im.rtv[layer], black);
        }
    }
    im.live = true;
    return true;
}

Texture CreateTextureImpl(const TextureDesc &d)
{
    TextureDesc scaled = d;
    if ((d.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) && !(d.flags & TEX_NOSCALE)) {
        scaled.width = ScaledW(d.width);
        scaled.height = ScaledH(d.height);
    }
    Image im;
    if (!MakeImage(scaled, im))
        return 0;
    im.base = d;
    if (!s.freeImages.empty()) {
        uint32_t h = s.freeImages.back();
        s.freeImages.pop_back();
        s.images[h] = im;
        return h;
    }
    s.images.push_back(im);
    return (Texture)(s.images.size() - 1);
}

// The stand-ins that DepthFor made for depth buffer `t`
void DropStandIns(Texture t)
{
    for (auto it = s.standInDepths.begin(); it != s.standInDepths.end();) {
        if (it->first.first == t) {
            ReleaseImage(it->second);
            it = s.standInDepths.erase(it);
        } else {
            ++it;
        }
    }
}

void DestroyTextureImpl(Texture t)
{
    Image *im = Get(t);
    if (!im || t == s.backBuffer)
        return;
    if (s.rtColor == t) s.rtColor = 0;
    if (s.rtDepth == t) s.rtDepth = 0;
    Invalidate();   // a later texture may reuse the handle
    DropStandIns(t);
    ReleaseImage(*im);
    s.freeImages.push_back(t);
}

void UploadImpl(Texture t, uint32_t level, uint32_t layer, const void *data, uint32_t rowBytes)
{
    Image *im = Get(t);
    if (!im || level >= im->desc.levels)
        return;
    std::vector<uint8_t> decoded;
    if (im->decodeBc) {
        uint32_t w = im->desc.width >> level, h = im->desc.height >> level;
        if (!w) w = 1;
        if (!h) h = 1;
        decoded.resize((size_t)w * h * 4);
        webgpu::DecodeBcToBgra(im->desc.format, (const uint8_t *)data, rowBytes, w, h, decoded.data());
        data = decoded.data();
        rowBytes = w * 4;
    }
    s.ctx->UpdateSubresource(im->tex, D3D11CalcSubresource(level, layer, im->desc.levels), NULL, data, rowBytes, 0);
}

Texture BackBufferImpl() { return s.backBuffer; }

// ---- shaders ----
// The generators' HLSL for FXC: without the [[vk::..]] attributes, and with clip-space y up
std::string AdaptHlsl(ShaderStage stage, const char *hlsl)
{
    std::string t(hlsl);
    for (size_t p; (p = t.find("[[vk::")) != std::string::npos;) {
        size_t e = t.find("]]", p);
        if (e == std::string::npos)
            break;
        t.erase(p, e + 2 - p);
    }
    if (stage == STAGE_VERTEX) {
        size_t p = t.rfind("return o;");   // every vertex shader ends main with it (shadergen.cpp, postchain.cpp)
        if (p == std::string::npos)
            return std::string();
        t.insert(p, "o.pos.y = -o.pos.y; ");
    }
    return t;
}

// The text of a vertex shader that reads its attributes as `fix` says (shadergen.cpp: `float4 v<i> : TEXCOORD<i>;` in
// VIn, used as `vin.v<i>`)
std::string FixInputs(const std::string &hlsl, const InputFixes &fix)
{
    std::string t = hlsl;
    for (int i = 0; i < kMaxAttributes; i++) {
        char from[48], use[16];
        if (fix.asInt & (1u << i)) {
            snprintf(from, sizeof from, "float4 v%d : TEXCOORD%d;", i, i);
            size_t p = t.find(from);
            if (p != std::string::npos)
                t.replace(p, 6, "int4");
        }
        if (fix.wOne & (1u << i)) {
            int n = snprintf(use, sizeof use, "vin.v%d", i);
            for (size_t p = 0; (p = t.find(use, p)) != std::string::npos;) {
                if (t[p + n] >= '0' && t[p + n] <= '9') {   // vin.v1 in vin.v10
                    p += n;
                    continue;
                }
                std::string with = std::string("float4(") + use + ".xyz, 1.0)";
                t.replace(p, (size_t)n, with);
                p += with.size();
            }
        }
    }
    return t;
}

const VertexVariant *GetVertexVariant(ShaderEntry &e, const InputFixes &fix)
{
    auto it = e.variants.find(fix.Key());
    if (it != e.variants.end())
        return it->second.vs ? &it->second : NULL;
    VertexVariant &v = e.variants[fix.Key()];
    v.vs = NULL;
    if (CompileFxc(STAGE_VERTEX, (fix.Key() ? FixInputs(e.hlsl, fix) : e.hlsl).c_str(), v.code) &&
        FAILED(s.device->CreateVertexShader(v.code.data(), v.code.size(), NULL, &v.vs)))
        v.vs = NULL;
    return v.vs ? &v : NULL;
}

Shader CreateShaderImpl(ShaderStage stage, const char *hlsl)
{
    std::string key = std::string(stage == STAGE_VERTEX ? "v" : "p") + hlsl;
    auto known = s.shaderByText.find(key);
    if (known != s.shaderByText.end())
        return known->second;
    ShaderEntry e;
    e.stage = stage;
    e.hlsl = AdaptHlsl(stage, hlsl);
    e.ps = NULL;
    e.cubeMask = 0;
    if (e.hlsl.empty()) {
        fprintf(stderr, "deburn3: d3d11: a vertex shader without `return o;` cannot be adapted\n");
        return 0;
    }
    if (stage == STAGE_VERTEX) {
        if (!GetVertexVariant(e, InputFixes()))
            return 0;
    } else {
        std::vector<uint8_t> code;
        if (!CompileFxc(stage, e.hlsl.c_str(), code) ||
            FAILED(s.device->CreatePixelShader(code.data(), code.size(), NULL, &e.ps)))
            return 0;
        for (int i = 0; i < kMaxTextures; i++) {
            char decl[32];
            snprintf(decl, sizeof decl, "TextureCube tex%d ", i);
            if (e.hlsl.find(decl) != std::string::npos)
                e.cubeMask |= (uint8_t)(1 << i);
        }
    }
    s.shaders.push_back(e);
    Shader h = (Shader)(s.shaders.size() - 1);
    s.shaderByText[key] = h;
    return h;
}

// ---- render targets ----
void SetRenderTargetImpl(Texture color, Texture depth)
{
    if (s.rtColor != color || s.rtDepth != depth)
        s.targetsBound = false;
    s.rtColor = color;
    s.rtDepth = depth;
}

// The depth buffer to bind with a colour target of w x h: `t` itself, or, where the sizes differ (Vulkan draws into
// the area both have; Direct3D refuses the pair), a stand-in of the colour target's size that belongs to the two. What
// it holds stays between draws with this pair but is not shared with `t`.
Image *DepthFor(Texture t, uint32_t w, uint32_t h)
{
    Image *d = Get(t);
    if (!d || (d->desc.width == w && d->desc.height == h))
        return d;
    std::pair<Texture, uint64_t> key(t, (uint64_t)w << 32 | h);
    auto it = s.standInDepths.find(key);
    if (it != s.standInDepths.end())
        return &it->second;
    TextureDesc desc = d->desc;
    desc.width = w;
    desc.height = h;
    desc.flags |= TEX_NOSCALE;
    Image im;
    if (!MakeImage(desc, im))
        return NULL;
    return &(s.standInDepths[key] = im);
}

bool EnsureTargets()
{
    if (s.targetsBound)
        return true;
    Image *c = Get(s.rtColor), *d = Get(s.rtDepth);
    if (c && !c->rtv[0])
        c = NULL;
    if (!c && !d)
        return false;
    uint32_t w = c ? c->desc.width : d->desc.width, h = c ? c->desc.height : d->desc.height;
    s.targetW = d && d->desc.width < w ? d->desc.width : w;
    s.targetH = d && d->desc.height < h ? d->desc.height : h;
    Image *bound = d && c ? DepthFor(s.rtDepth, w, h) : d;
    Invalidate();   // a new target may still be bound as a texture
    s.ctx->OMSetRenderTargets(c ? 1 : 0, c ? &c->rtv[0] : NULL, bound ? bound->dsv : NULL);
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)s.targetW, (float)s.targetH, 0.0f, 1.0f};
    s.ctx->RSSetViewports(1, &vp);
    s.targetDepth = bound != NULL;
    s.targetStencil = bound && bound->desc.format == FMT_D24S8;
    s.targetsBound = true;
    return true;
}

// `r` is in the game's pixels; the result in the image's (gfx.h RenderScaleX: each edge scaled and rounded, so
// adjacent rectangles stay adjacent).
bool ClipRect(const Rect &r, D3D11_RECT *out)
{
    float kx = RenderScaleX(), ky = RenderScaleY();
    int32_t x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    if (kx != 1.0f || ky != 1.0f) {
        x0 = (int32_t)floorf((float)x0 * kx + 0.5f);
        y0 = (int32_t)floorf((float)y0 * ky + 0.5f);
        x1 = (int32_t)floorf((float)x1 * kx + 0.5f);
        y1 = (int32_t)floorf((float)y1 * ky + 0.5f);
    }
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (int32_t)s.targetW) x1 = (int32_t)s.targetW;
    if (y1 > (int32_t)s.targetH) y1 = (int32_t)s.targetH;
    *out = {x0, y0, x1, y1};
    return x1 > x0 && y1 > y0;
}

// ---- full-screen helpers ----
// c0 = the colour (ClearQuad), c1.x = the depth
const char *const kUtilHlsl =
    "cbuffer U : register(b0) { float4 color; float4 depth; };\n"
    "Texture2D tex : register(t0); SamplerState smp : register(s0);\n"
    "struct V { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n";
const char *const kUtilVS =
    "V main(uint id : SV_VertexID) {\n"
    "    V o; o.uv = float2((id << 1) & 2, id & 2);\n"
    "    o.pos = float4(o.uv.x * 2.0 - 1.0, 1.0 - o.uv.y * 2.0, depth.x, 1.0); return o;\n"
    "}\n";
const char *const kBlitPS = "float4 main(V i) : SV_Target { return tex.SampleLevel(smp, i.uv, 0); }\n";
const char *const kClearPS = "float4 main(V i) : SV_Target { return color; }\n";

bool InitUtil()
{
    std::vector<uint8_t> vs, blit, clear;
    std::string common(kUtilHlsl);
    if (!CompileFxc(STAGE_VERTEX, (common + kUtilVS).c_str(), vs) ||
        !CompileFxc(STAGE_PIXEL, (common + kBlitPS).c_str(), blit) ||
        !CompileFxc(STAGE_PIXEL, (common + kClearPS).c_str(), clear) ||
        FAILED(s.device->CreateVertexShader(vs.data(), vs.size(), NULL, &s.utilVS)) ||
        FAILED(s.device->CreatePixelShader(blit.data(), blit.size(), NULL, &s.blitPS)) ||
        FAILED(s.device->CreatePixelShader(clear.data(), clear.size(), NULL, &s.clearPS)))
        return false;
    D3D11_BUFFER_DESC bd = {32, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    Check(s.device->CreateBuffer(&bd, NULL, &s.utilConst), "CreateBuffer");
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    Check(s.device->CreateSamplerState(&sd, &s.linearClamp), "CreateSamplerState");
    D3D11_BLEND_DESC bl = {};
    bl.RenderTarget[0].SrcBlend = bl.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bl.RenderTarget[0].DestBlend = bl.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bl.RenderTarget[0].BlendOp = bl.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    Check(s.device->CreateBlendState(&bl, &s.writeNone), "CreateBlendState");
    bl.RenderTarget[0].RenderTargetWriteMask = 0xF;
    Check(s.device->CreateBlendState(&bl, &s.writeAll), "CreateBlendState");
    D3D11_RASTERIZER_DESC rd = {};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.ScissorEnable = TRUE;
    rd.DepthClipEnable = TRUE;
    Check(s.device->CreateRasterizerState(&rd, &s.utilRaster), "CreateRasterizerState");
    for (int i = 0; i < 4; i++) {
        D3D11_DEPTH_STENCIL_DESC dd = {};
        dd.DepthEnable = (i & 1) != 0;
        dd.DepthWriteMask = i & 1 ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
        dd.DepthFunc = D3D11_COMPARISON_ALWAYS;
        dd.StencilEnable = (i & 2) != 0;
        dd.StencilReadMask = dd.StencilWriteMask = 0xFF;
        D3D11_DEPTH_STENCILOP_DESC so = {D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_REPLACE,
                                         D3D11_COMPARISON_ALWAYS};
        dd.FrontFace = dd.BackFace = so;
        Check(s.device->CreateDepthStencilState(&dd, &s.utilDepth[i]), "CreateDepthStencilState");
    }
    return true;
}

// Draws the full-screen triangle into the bound target; the caller has set the target and the viewport
void UtilDraw(ID3D11PixelShader *ps, ID3D11BlendState *blend, ID3D11DepthStencilState *depth, UINT stencilRef,
              const D3D11_RECT &scissor, const float consts[8])
{
    s.ctx->UpdateSubresource(s.utilConst, 0, NULL, consts, 0, 0);
    s.ctx->IASetInputLayout(NULL);
    s.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    s.ctx->VSSetShader(s.utilVS, NULL, 0);
    s.ctx->PSSetShader(ps, NULL, 0);
    s.ctx->VSSetConstantBuffers(0, 1, &s.utilConst);
    s.ctx->PSSetConstantBuffers(0, 1, &s.utilConst);
    s.ctx->RSSetState(s.utilRaster);
    s.ctx->RSSetScissorRects(1, &scissor);
    s.ctx->OMSetBlendState(blend, NULL, 0xFFFFFFFFu);
    s.ctx->OMSetDepthStencilState(depth, stencilRef);
    s.ctx->Draw(3, 0);
}

// Draws all of `src` (layer 0, level 0) with a linear filter into the rectangle (x, y, w, h) of `dst`
void Blit(Image &src, ID3D11RenderTargetView *dst, int32_t x, int32_t y, uint32_t w, uint32_t h)
{
    Invalidate();
    s.ctx->OMSetRenderTargets(1, &dst, NULL);
    D3D11_VIEWPORT vp = {(float)x, (float)y, (float)w, (float)h, 0.0f, 1.0f};
    s.ctx->RSSetViewports(1, &vp);
    s.ctx->PSSetShaderResources(0, 1, &src.srv);
    s.ctx->PSSetSamplers(0, 1, &s.linearClamp);
    D3D11_RECT all = {x, y, x + (LONG)w, y + (LONG)h};
    const float consts[8] = {};
    UtilDraw(s.blitPS, s.writeAll, s.utilDepth[0], 0, all, consts);
    Invalidate();
}

void ClearImpl(uint32_t flags, const Rect &rect, uint32_t argb, float depth, uint8_t stencil)
{
    D3D11_RECT r;
    if (!EnsureTargets() || !ClipRect(rect, &r))
        return;
    Image *c = Get(s.rtColor);
    bool color = (flags & CLEAR_COLOR) && c && c->rtv[0];
    bool z = (flags & CLEAR_DEPTH) && s.targetDepth, st = (flags & CLEAR_STENCIL) && s.targetStencil;
    if (!color && !z && !st)
        return;
    const float consts[8] = {((argb >> 16) & 0xFF) / 255.0f, ((argb >> 8) & 0xFF) / 255.0f, (argb & 0xFF) / 255.0f,
                             (argb >> 24) / 255.0f, depth, 0, 0, 0};
    Image *d = Get(s.rtDepth);
    uint32_t w = c ? c->desc.width : d->desc.width, h = c ? c->desc.height : d->desc.height;
    if (r.left == 0 && r.top == 0 && (uint32_t)r.right == w && (uint32_t)r.bottom == h) {
        if (color)
            s.ctx->ClearRenderTargetView(c->rtv[0], consts);
        if (z || st) {
            Image *bound = c ? DepthFor(s.rtDepth, w, h) : d;
            s.ctx->ClearDepthStencilView(bound->dsv, (z ? D3D11_CLEAR_DEPTH : 0) | (st ? D3D11_CLEAR_STENCIL : 0), depth,
                                         stencil);
        }
        return;
    }
    // part of the target: a quad. (Inside an open occlusion query it would be counted; the game does not clear there.)
    UtilDraw(s.clearPS, color ? s.writeAll : s.writeNone, s.utilDepth[(z ? 1 : 0) | (st ? 2 : 0)], stencil, r, consts);
    s.pipeline = NULL;
}

// ---- draws ----
DXGI_FORMAT VertexFormatOf(VertexFormat f)
{
    switch (f) {
    case VF_FLOAT1: return DXGI_FORMAT_R32_FLOAT;
    case VF_FLOAT2: return DXGI_FORMAT_R32G32_FLOAT;
    case VF_FLOAT3: return DXGI_FORMAT_R32G32B32_FLOAT;
    case VF_FLOAT4: return DXGI_FORMAT_R32G32B32A32_FLOAT;
    case VF_BGRA8_UNORM: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case VF_SHORT1: return DXGI_FORMAT_R16_SINT;                  // InputFixes::asInt
    case VF_SHORT2: return DXGI_FORMAT_R16G16_SINT;
    case VF_SHORT3: return DXGI_FORMAT_R16G16B16A16_SINT;         // and wOne
    case VF_SHORT4: return DXGI_FORMAT_R16G16B16A16_SINT;
    case VF_SHORT1_NORM: return DXGI_FORMAT_R16_SNORM;
    case VF_SHORT2_NORM: return DXGI_FORMAT_R16G16_SNORM;
    case VF_SHORT3_NORM: return DXGI_FORMAT_R16G16B16A16_SNORM;   // wOne
    case VF_SHORT4_NORM: return DXGI_FORMAT_R16G16B16A16_SNORM;
    case VF_UBYTE1_NORM: return DXGI_FORMAT_R8_UNORM;
    case VF_UBYTE2_NORM: return DXGI_FORMAT_R8G8_UNORM;
    case VF_UBYTE3_NORM: return DXGI_FORMAT_R8G8B8A8_UNORM;       // wOne
    case VF_UBYTE4_NORM: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case VF_UINT1: return DXGI_FORMAT_R32_UINT;
    default: return DXGI_FORMAT_UNKNOWN;
    }
}

const D3D11_BLEND kBlend[] = {
    D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_SRC_COLOR, D3D11_BLEND_INV_SRC_COLOR, D3D11_BLEND_SRC_ALPHA,
    D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_DEST_ALPHA, D3D11_BLEND_INV_DEST_ALPHA, D3D11_BLEND_DEST_COLOR,
    D3D11_BLEND_INV_DEST_COLOR, D3D11_BLEND_SRC_ALPHA_SAT, D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR,
    D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR,   // constant alpha: DrawImpl sets the factor to (a, a, a, a)
};
// alpha channel: colour factors on alpha are the alpha factors
const D3D11_BLEND kBlendAlpha[] = {
    D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_SRC_ALPHA,
    D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_DEST_ALPHA, D3D11_BLEND_INV_DEST_ALPHA, D3D11_BLEND_DEST_ALPHA,
    D3D11_BLEND_INV_DEST_ALPHA, D3D11_BLEND_ONE, D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR,
    D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR,
};
const D3D11_BLEND_OP kBlendOp[] = {D3D11_BLEND_OP_ADD, D3D11_BLEND_OP_SUBTRACT, D3D11_BLEND_OP_REV_SUBTRACT,
                                   D3D11_BLEND_OP_MIN, D3D11_BLEND_OP_MAX};
const D3D11_STENCIL_OP kStencilOp[] = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_ZERO, D3D11_STENCIL_OP_REPLACE,
                                       D3D11_STENCIL_OP_INCR_SAT, D3D11_STENCIL_OP_DECR_SAT, D3D11_STENCIL_OP_INVERT,
                                       D3D11_STENCIL_OP_INCR, D3D11_STENCIL_OP_DECR};
const D3D11_PRIMITIVE_TOPOLOGY kTopology[] = {
    D3D11_PRIMITIVE_TOPOLOGY_POINTLIST, D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP,
    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP,
    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST,   // a fan: FanIndices
};
// CompareFunc is D3D11_COMPARISON_FUNC less 1
D3D11_COMPARISON_FUNC Compare(CompareFunc f) { return (D3D11_COMPARISON_FUNC)(f + 1); }

template <class T> std::string BytesOf(const T &v) { return std::string((const char *)&v, sizeof v); }

ID3D11InputLayout *GetLayout(const PipelineState &ps, const VertexVariant &vs)
{
    D3D11_INPUT_ELEMENT_DESC el[kMaxAttributes];
    std::string key = std::to_string((uintptr_t)vs.vs) + ":" + std::string((const char *)ps.attributes, sizeof ps.attributes);
    auto it = s.layouts.find(key);
    if (it != s.layouts.end())
        return it->second;
    for (UINT i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = ps.attributes[i];
        bool given = a.format != VF_NONE && a.stream < kMaxStreams;
        el[i].SemanticName = "TEXCOORD";
        el[i].SemanticIndex = i;
        el[i].Format = given ? VertexFormatOf(a.format) : DXGI_FORMAT_R32G32B32A32_FLOAT;
        el[i].InputSlot = given ? a.stream : kMaxStreams - 1;
        el[i].AlignedByteOffset = given ? a.offset : i * 16;
        el[i].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
        el[i].InstanceDataStepRate = 0;
    }
    ID3D11InputLayout *l = NULL;
    HRESULT hr = s.device->CreateInputLayout(el, kMaxAttributes, vs.code.data(), vs.code.size(), &l);
    if (FAILED(hr)) {
        fprintf(stderr, "deburn3: d3d11: CreateInputLayout failed (0x%08lx); its draws are left out\n", (unsigned long)hr);
        l = NULL;
    }
    return s.layouts[key] = l;
}

ID3D11BlendState *GetBlend(const PipelineState &ps)
{
    D3D11_BLEND_DESC d;
    memset(&d, 0, sizeof d);
    D3D11_RENDER_TARGET_BLEND_DESC &t = d.RenderTarget[0];
    t.BlendEnable = ps.blendEnable != 0;
    t.SrcBlend = kBlend[ps.srcBlend];
    t.DestBlend = kBlend[ps.dstBlend];
    t.BlendOp = t.BlendOpAlpha = kBlendOp[ps.blendOp];
    t.SrcBlendAlpha = kBlendAlpha[ps.srcBlend];
    t.DestBlendAlpha = kBlendAlpha[ps.dstBlend];
    t.RenderTargetWriteMask = ps.colorWriteMask;
    ID3D11BlendState *&b = s.blends[BytesOf(d)];
    if (!b)
        Check(s.device->CreateBlendState(&d, &b), "CreateBlendState");
    return b;
}

ID3D11DepthStencilState *GetDepth(const PipelineState &ps, bool depth, bool stencil)
{
    D3D11_DEPTH_STENCIL_DESC d;
    memset(&d, 0, sizeof d);
    d.DepthEnable = depth && ps.depthTest;
    d.DepthWriteMask = ps.depthWrite ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    d.DepthFunc = Compare(ps.depthFunc);
    d.StencilEnable = stencil && ps.stencilEnable;
    d.StencilReadMask = ps.stencilReadMask;
    d.StencilWriteMask = ps.stencilWriteMask;
    d.FrontFace = {kStencilOp[ps.stencilFail], kStencilOp[ps.stencilDepthFail], kStencilOp[ps.stencilPass],
                   Compare(ps.stencilFunc)};
    d.BackFace = d.FrontFace;
    ID3D11DepthStencilState *&o = s.depths[BytesOf(d)];
    if (!o)
        Check(s.device->CreateDepthStencilState(&d, &o), "CreateDepthStencilState");
    return o;
}

ID3D11RasterizerState *GetRaster(CullMode cull)
{
    ID3D11RasterizerState *&r = s.rasters[cull];
    if (!r) {
        D3D11_RASTERIZER_DESC d = {};
        d.FillMode = D3D11_FILL_SOLID;
        d.CullMode = cull == CULL_NONE ? D3D11_CULL_NONE : D3D11_CULL_BACK;
        d.FrontCounterClockwise = cull == CULL_CW;
        d.DepthClipEnable = TRUE;
        d.ScissorEnable = TRUE;
        Check(s.device->CreateRasterizerState(&d, &r), "CreateRasterizerState");
    }
    return r;
}

// Every state object of `ps` with the bound targets; NULL if a shader or the input layout is missing
const Pipeline *GetPipeline(const PipelineState &ps)
{
    std::string key = BytesOf(ps);
    key += (char)((s.targetDepth ? 1 : 0) | (s.targetStencil ? 2 : 0));
    auto it = s.pipelines.find(key);
    if (it != s.pipelines.end())
        return it->second.layout ? &it->second : NULL;
    if (!ps.vs || !ps.ps || ps.vs >= s.shaders.size() || ps.ps >= s.shaders.size() || !s.shaders[ps.ps].ps)
        return NULL;
    PerfScope perf(PERF_PIPELINE);   // gfx.h "frame trace"
    Pipeline &p = s.pipelines[key];
    p = Pipeline();
    InputFixes fix = {};
    for (int i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = ps.attributes[i];
        if (a.stream >= kMaxStreams)
            continue;
        if (a.format >= VF_SHORT1 && a.format <= VF_SHORT4)
            fix.asInt |= (uint16_t)(1u << i);
        if (a.format == VF_SHORT3 || a.format == VF_SHORT3_NORM || a.format == VF_UBYTE3_NORM)
            fix.wOne |= (uint16_t)(1u << i);
    }
    const VertexVariant *v = GetVertexVariant(s.shaders[ps.vs], fix);
    if (!v)
        return NULL;
    p.vs = v->vs;
    p.ps = s.shaders[ps.ps].ps;
    p.cubeMask = s.shaders[ps.ps].cubeMask;
    p.blend = GetBlend(ps);
    p.depth = GetDepth(ps, s.targetDepth, s.targetStencil);
    p.raster = GetRaster(ps.cull);
    p.topology = kTopology[ps.topology];
    p.layout = GetLayout(ps, *v);
    return p.layout ? &p : NULL;
}

ID3D11SamplerState *GetSampler(const SamplerState &ss)
{
    ID3D11SamplerState *&o = s.samplers[BytesOf(ss)];
    if (o)
        return o;
    static const D3D11_TEXTURE_ADDRESS_MODE kAddr[] = {D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_MIRROR,
                                                       D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_BORDER};
    D3D11_SAMPLER_DESC d = {};
    bool minLinear = ss.minFilter == FILTER_LINEAR, magLinear = ss.magFilter == FILTER_LINEAR;
    bool mipLinear = ss.mipEnable && ss.mipFilter == FILTER_LINEAR;
    // Direct3D's anisotropic filter is linear in all three
    bool aniso = ss.maxAnisotropy > 1 && minLinear && magLinear;
    d.Filter = aniso ? D3D11_FILTER_ANISOTROPIC
                     : D3D11_ENCODE_BASIC_FILTER(minLinear ? D3D11_FILTER_TYPE_LINEAR : D3D11_FILTER_TYPE_POINT,
                                                 magLinear ? D3D11_FILTER_TYPE_LINEAR : D3D11_FILTER_TYPE_POINT,
                                                 mipLinear ? D3D11_FILTER_TYPE_LINEAR : D3D11_FILTER_TYPE_POINT,
                                                 D3D11_FILTER_REDUCTION_TYPE_STANDARD);
    d.AddressU = kAddr[ss.u];
    d.AddressV = kAddr[ss.v];
    d.AddressW = kAddr[ss.w];
    d.MipLODBias = ss.lodBias < -16.0f ? -16.0f : ss.lodBias > 15.99f ? 15.99f : ss.lodBias;
    d.MaxAnisotropy = aniso ? (ss.maxAnisotropy > 16 ? 16 : ss.maxAnisotropy) : 1;
    d.ComparisonFunc = D3D11_COMPARISON_NEVER;
    for (int i = 0; i < 4; i++)   // r, g, b, a of an ARGB dword
        d.BorderColor[i] = (float)((ss.borderColor >> (i == 3 ? 24 : 16 - 8 * i)) & 0xFF) / 255.0f;
    d.MinLOD = 0.0f;
    // no mipmaps: 0.25 rounds to level 0 and still lets the minification filter act
    d.MaxLOD = ss.mipEnable ? 16.0f : aniso ? 0.0f : 0.25f;
    Check(s.device->CreateSamplerState(&d, &o), "CreateSamplerState");
    return o;
}

// The constants of a draw; an unchanged block stays
void SetConstants(ConstantBuffer &cb, const void *data, uint32_t bytes)
{
    static const uint8_t kZero[16] = {};
    if (!data || !bytes) {
        data = kZero;
        bytes = sizeof kZero;
    }
    if (cb.buffer && cb.last.size() == bytes && !memcmp(cb.last.data(), data, bytes))
        return;
    if (!cb.buffer || cb.size < bytes) {
        SafeRelease(cb.buffer);
        cb.size = (bytes + 255) & ~255u;
        D3D11_BUFFER_DESC bd = {cb.size, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0};
        Check(s.device->CreateBuffer(&bd, NULL, &cb.buffer), "CreateBuffer (constants)");
    }
    D3D11_MAPPED_SUBRESOURCE m;
    Check(s.ctx->Map(cb.buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m), "Map (constants)");
    memcpy(m.pData, data, bytes);
    s.ctx->Unmap(cb.buffer, 0);
    cb.last.assign((const uint8_t *)data, (const uint8_t *)data + bytes);
}

// `bytes` of the ring for this draw, mapped
uint8_t *MapRing(uint32_t bytes, uint32_t *offset)
{
    if (!s.ring || bytes > s.ringSize) {
        SafeRelease(s.ring);
        s.ringSize = bytes > kRingBytes ? bytes : kRingBytes;
        D3D11_BUFFER_DESC bd = {s.ringSize, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER | D3D11_BIND_INDEX_BUFFER,
                                D3D11_CPU_ACCESS_WRITE, 0, 0};
        Check(s.device->CreateBuffer(&bd, NULL, &s.ring), "CreateBuffer (ring)");
        s.ringOffset = s.ringSize;   // the first map discards
    }
    bool wrap = s.ringOffset + bytes > s.ringSize;
    if (wrap)
        s.ringOffset = 0;
    D3D11_MAPPED_SUBRESOURCE m;
    Check(s.ctx->Map(s.ring, 0, wrap ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE, 0, &m), "Map (ring)");
    *offset = s.ringOffset;
    s.ringOffset += bytes;
    return (uint8_t *)m.pData + *offset;
}

// The texture of slot `t`: what the draw names, or a white one of the kind the shader declares
ID3D11ShaderResourceView *TextureFor(const DrawCall &dc, uint32_t t, bool cube)
{
    Image *im = Get(dc.textures[t]);
    if (!im || !im->srv || ((im->desc.flags & TEX_CUBE) != 0) != cube)
        return Get(cube ? s.whiteCube : s.white2D)->srv;
    if (dc.textures[t] != s.rtColor)
        return im->srv;
    // the draw samples the target it draws into, which Direct3D does not allow: it reads a copy
    if (!s.feedback.live || s.feedback.desc.width != im->desc.width || s.feedback.desc.height != im->desc.height ||
        s.feedback.desc.flags != (im->desc.flags | TEX_NOSCALE)) {
        ReleaseImage(s.feedback);
        TextureDesc d = im->desc;
        d.flags |= TEX_NOSCALE;
        if (!MakeImage(d, s.feedback))
            return Get(s.white2D)->srv;
    }
    s.ctx->CopyResource(s.feedback.tex, im->tex);
    return s.feedback.srv;
}

void DrawImpl(const DrawCall &dc)
{
    if (!dc.vertexCount)
        return;
    D3D11_RECT scissor;
    if (!EnsureTargets() || !ClipRect(dc.scissor, &scissor))
        return;
    const Pipeline *p = GetPipeline(dc.state);
    if (!p)
        return;
    bool fan = dc.state.topology == TOPO_TRIANGLE_FAN;
    if (fan && dc.vertexCount < 3)
        return;

    // the draw's data in the ring: 16 bytes of zeros after each stream, for 4-component fetches of a last
    // 3-component vertex
    bool used[kMaxStreams] = {};
    for (uint32_t i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = dc.state.attributes[i];
        used[a.format == VF_NONE || a.stream >= kMaxStreams ? kMaxStreams - 1 : a.stream] = true;
    }
    const uint32_t kConst = kMaxStreams - 1;
    uint32_t at[kMaxStreams] = {}, bytes = 0;
    for (uint32_t b = 0; b < kConst; b++)
        if (used[b]) {
            at[b] = bytes;
            bytes += (dc.streams[b].bytes + 16 + 15) & ~15u;
        }
    at[kConst] = bytes;
    bytes += 256;
    uint32_t indexAt = bytes;
    uint32_t count = fan ? (dc.vertexCount - 2) * 3 : dc.vertexCount;
    bytes += fan ? count * 4 : dc.indices ? (count * 2 + 15) & ~15u : 0;
    bytes = (bytes + 15) & ~15u;
    uint32_t base;
    uint8_t *m = MapRing(bytes, &base);
    for (uint32_t b = 0; b < kConst; b++)
        if (used[b]) {
            uint32_t n = dc.streams[b].data ? dc.streams[b].bytes : 0;
            if (n)
                memcpy(m + at[b], dc.streams[b].data, n);
            memset(m + at[b] + n, 0, dc.streams[b].bytes - n + 16);
        }
    // the defaults of vk_backend.cpp's DrawImpl
    static const float kDefaults[16][4] = {{0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0},
                                           {0, 0, 0, 1}, {0, 0, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 1},
                                           {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1},
                                           {0, 0, 0, 1}};
    memcpy(m + at[kConst], dc.constantAttributes ? dc.constantAttributes : &kDefaults[0][0], 256);
    if (fan) {
        uint32_t *o = (uint32_t *)(m + indexAt);
        for (uint32_t i = 1; i + 1 < dc.vertexCount; i++) {
            *o++ = dc.indices ? dc.indices[0] : 0;
            *o++ = dc.indices ? dc.indices[i] : i;
            *o++ = dc.indices ? dc.indices[i + 1] : i + 1;
        }
    } else if (dc.indices) {
        memcpy(m + indexAt, dc.indices, count * 2);
    }
    s.ctx->Unmap(s.ring, 0);

    SetConstants(s.vsConst, dc.vsConstants, dc.vsConstantBytes);
    SetConstants(s.psConst, dc.psConstants, dc.psConstantBytes);
    s.ctx->VSSetConstantBuffers(0, 1, &s.vsConst.buffer);
    s.ctx->PSSetConstantBuffers(1, 1, &s.psConst.buffer);

    if (s.pipeline != p) {
        s.ctx->VSSetShader(p->vs, NULL, 0);
        s.ctx->PSSetShader(p->ps, NULL, 0);
        s.ctx->IASetInputLayout(p->layout);
        s.ctx->IASetPrimitiveTopology(p->topology);
        s.ctx->RSSetState(p->raster);
        s.pipeline = p;
    }
    ID3D11Buffer *bufs[kMaxStreams];
    UINT strides[kMaxStreams], offsets[kMaxStreams];
    for (uint32_t b = 0; b < kMaxStreams; b++) {
        bufs[b] = used[b] ? s.ring : NULL;
        strides[b] = used[b] && b != kConst ? dc.state.streamStride[b] : 0;
        offsets[b] = used[b] ? base + at[b] : 0;
    }
    s.ctx->IASetVertexBuffers(0, kMaxStreams, bufs, strides, offsets);

    ID3D11ShaderResourceView *srvs[kMaxTextures];
    for (uint32_t t = 0; t < kMaxTextures; t++) {
        srvs[t] = TextureFor(dc, t, (p->cubeMask >> t) & 1);
        if (!s.smps[t] || memcmp(&s.smpDesc[t], &dc.samplers[t], sizeof(SamplerState))) {
            s.smps[t] = GetSampler(dc.samplers[t]);
            s.smpDesc[t] = dc.samplers[t];
            s.ctx->PSSetSamplers(t, 1, &s.smps[t]);
        }
    }
    if (memcmp(srvs, s.srvs, sizeof srvs)) {
        s.ctx->PSSetShaderResources(0, kMaxTextures, srvs);
        memcpy(s.srvs, srvs, sizeof srvs);
    }

    const PipelineState &ps = dc.state;
    bool alphaFactor = ps.srcBlend >= BF_CONST_ALPHA || ps.dstBlend >= BF_CONST_ALPHA;
    const float a = dc.blendConstant[3], alpha[4] = {a, a, a, a};
    s.ctx->OMSetBlendState(p->blend, alphaFactor ? alpha : dc.blendConstant, 0xFFFFFFFFu);
    s.ctx->OMSetDepthStencilState(p->depth, dc.stencilRef);
    s.ctx->RSSetScissorRects(1, &scissor);
    if (fan || dc.indices) {
        s.ctx->IASetIndexBuffer(s.ring, fan ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT, base + indexAt);
        s.ctx->DrawIndexed(count, 0, dc.indices ? dc.baseVertex : 0);
    } else {
        s.ctx->Draw(count, 0);
    }
}

// ---- the window ----
ID3D11RenderTargetView *SwapTarget()
{
    ID3D11Texture2D *t = NULL;
    ID3D11RenderTargetView *v = NULL;
    Check(s.swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&t), "GetBuffer");
    Check(s.device->CreateRenderTargetView(t, NULL, &v), "CreateRenderTargetView (swapchain)");
    t->Release();
    return v;
}

bool CreateSwapchain()
{
    HWND hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(s.window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(s.window, &w, &h);
    IDXGIFactory5 *f5 = NULL;
    BOOL tearing = FALSE;
    if (SUCCEEDED(s.factory->QueryInterface(__uuidof(IDXGIFactory5), (void **)&f5))) {
        if (FAILED(f5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing, sizeof tearing)))
            tearing = FALSE;
        f5->Release();
    }
    s.tearing = tearing != FALSE;
    s.swapFlags = tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
    DXGI_SWAP_CHAIN_DESC1 d = {};
    d.Width = w > 0 ? (UINT)w : 1;
    d.Height = h > 0 ? (UINT)h : 1;
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = 3;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    d.Flags = s.swapFlags;
    HRESULT hr = s.factory->CreateSwapChainForHwnd(s.device, hwnd, &d, NULL, NULL, &s.swapchain);
    if (FAILED(hr)) {
        fprintf(stderr, "deburn3: d3d11: CreateSwapChainForHwnd failed (0x%08lx)\n", (unsigned long)hr);
        return false;
    }
    s.factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_WINDOW_CHANGES);   // F11 is the window code's
    s.swapW = d.Width;
    s.swapH = d.Height;
    return true;
}

// The picture fitted by its aspect (gfx.h DisplayAspect) into w x h, black around it
void DrawFitted(Image &picture, ID3D11RenderTargetView *dst, uint32_t w, uint32_t h)
{
    const float black[4] = {0, 0, 0, 1};
    s.ctx->ClearRenderTargetView(dst, black);
    float aspect = DisplayAspect();
    uint32_t dw = w, dh = (uint32_t)((float)w / aspect + 0.5f);
    if (dh > h) {
        dh = h;
        dw = (uint32_t)((float)h * aspect + 0.5f);
        if (dw > w) dw = w;
    }
    Blit(picture, dst, (int32_t)(w - dw) / 2, (int32_t)(h - dh) / 2, dw, dh);
}

Texture CreatePostTarget(uint32_t w, uint32_t h)
{
    TextureDesc d = {w, h, 1, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET | TEX_NOSCALE};
    return CreateTextureImpl(d);
}
const PostBackend kPostBackend = {"d3d11", CreateShaderImpl, CreatePostTarget, DestroyTextureImpl, SetRenderTargetImpl,
                                  DrawImpl};

// What the window shows: the back buffer, or the post chain's result
Image *Picture()
{
    Texture color = s.rtColor, depth = s.rtDepth;
    Image *bb = Get(s.backBuffer);
    uint32_t w = bb->desc.width, h = bb->desc.height;
    Texture t = RunPostChain(kPostBackend, s.backBuffer, &w, &h);
    SetRenderTargetImpl(color, depth);
    return Get(t);
}

void PresentImpl()
{
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(s.window, &w, &h);
    if (w > 0 && h > 0 && !(SDL_GetWindowFlags(s.window) & SDL_WINDOW_MINIMIZED)) {
        Image *picture = Picture();
        if ((uint32_t)w != s.swapW || (uint32_t)h != s.swapH) {
            s.ctx->OMSetRenderTargets(0, NULL, NULL);
            Invalidate();
            s.ctx->Flush();
            Check(s.swapchain->ResizeBuffers(0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN, s.swapFlags), "ResizeBuffers");
            s.swapW = (uint32_t)w;
            s.swapH = (uint32_t)h;
        }
        ID3D11RenderTargetView *v = SwapTarget();
        DrawFitted(*picture, v, s.swapW, s.swapH);
        s.ctx->OMSetRenderTargets(0, NULL, NULL);
        v->Release();
        Check(s.swapchain->Present(s.vsync ? 1 : 0, !s.vsync && s.tearing ? DXGI_PRESENT_ALLOW_TEARING : 0), "Present");
    } else {
        s.ctx->Flush();
    }
    DrainMessages();
    PortWindowPump();
}

bool ReadImage(Image *im, void *out, uint32_t w, uint32_t h)
{
    if (!im || w != im->desc.width || h != im->desc.height)
        return false;
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = w;
    td.Height = h;
    td.MipLevels = td.ArraySize = 1;
    td.Format = im->format;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_STAGING;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *staging = NULL;
    if (FAILED(s.device->CreateTexture2D(&td, NULL, &staging)))
        return false;
    s.ctx->CopySubresourceRegion(staging, 0, 0, 0, 0, im->tex, 0, NULL);
    D3D11_MAPPED_SUBRESOURCE m;
    bool ok = SUCCEEDED(s.ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m));
    if (ok) {
        for (uint32_t y = 0; y < h; y++)
            memcpy((uint8_t *)out + (size_t)y * w * 4, (const uint8_t *)m.pData + (size_t)y * m.RowPitch, (size_t)w * 4);
        s.ctx->Unmap(staging, 0);
    }
    staging->Release();
    return ok;
}

bool ReadBackBufferImpl(void *out, uint32_t w, uint32_t h) { return ReadImage(Get(s.backBuffer), out, w, h); }

bool ReadTextureImpl(Texture t, void *out, uint32_t w, uint32_t h)
{
    Image *im = Get(t);
    return im && im->desc.format == FMT_BGRA8 && ReadImage(im, out, w, h);
}

bool ReadOutputImpl(void *out, uint32_t w, uint32_t h)
{
    Texture t = CreatePostTarget(w, h);
    if (!t)
        return false;
    Image *picture = Picture();   // what Present shows (anti-aliasing, sharpening, the overlay)
    DrawFitted(*picture, Get(t)->rtv[0], w, h);
    bool ok = ReadImage(Get(t), out, w, h);
    DestroyTextureImpl(t);
    return ok;
}

void CopyToLayerImpl(Texture src, Texture dst, uint32_t layer)
{
    Image *a = Get(src), *b = Get(dst);
    if (!a || !b || a->format != b->format || !a->srv || layer >= ((b->desc.flags & TEX_CUBE) ? 6u : 1u))
        return;
    if (a->desc.width == b->desc.width && a->desc.height == b->desc.height)
        s.ctx->CopySubresourceRegion(b->tex, D3D11CalcSubresource(0, layer, b->desc.levels), 0, 0, 0, a->tex, 0, NULL);
    else if (b->rtv[layer])   // an anamorphic Widescreen Fill makes the face targets wider than tall
        Blit(*a, b->rtv[layer], 0, 0, b->desc.width, b->desc.height);
}

// RenderScaleX/Y changed: every target is re-created at its new size under the same handle. Colour is carried over with
// a linear blit (targets the game renders once keep their picture); depth is left cleared (every frame clears it).
void RescaleTargetsImpl()
{
    Invalidate();
    s.ctx->OMSetRenderTargets(0, NULL, NULL);
    for (Texture t = 1; t < (Texture)s.images.size(); t++) {
        Image &o = s.images[t];
        if (!o.live || !(o.base.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) || (o.base.flags & TEX_NOSCALE))
            continue;
        TextureDesc d = o.base;
        d.width = ScaledW(d.width);
        d.height = ScaledH(d.height);
        bool cube = (d.flags & TEX_CUBE) != 0;
        if (d.width == o.desc.width && (cube || d.height == o.desc.height))
            continue;
        Image n;
        if (!MakeImage(d, n))
            continue;
        n.base = o.base;
        if (!cube && o.srv && n.rtv[0])
            Blit(o, n.rtv[0], 0, 0, n.desc.width, n.desc.height);
        DropStandIns(t);
        ReleaseImage(o);
        o = n;
    }
    Invalidate();
}

bool OutputSizeImpl(uint32_t *w, uint32_t *h)
{
    int ww = 0, wh = 0;
    if (!s.window || !SDL_GetWindowSizeInPixels(s.window, &ww, &wh) || ww <= 0 || wh <= 0)
        return false;
    *w = (uint32_t)ww;
    *h = (uint32_t)wh;
    return true;
}

void SetVsyncImpl(bool on) { s.vsync = on; }

// ---- occlusion queries ----
void BeginQueryImpl(uint32_t slot)
{
    if (s.openQuery >= 0)
        return;
    if (!s.queries[slot]) {
        D3D11_QUERY_DESC d = {D3D11_QUERY_OCCLUSION, 0};
        Check(s.device->CreateQuery(&d, &s.queries[slot]), "CreateQuery");
    }
    s.ctx->Begin(s.queries[slot]);
    s.queryState[slot] = 1;
    s.openQuery = (int)slot;
}

void EndQueryImpl(uint32_t slot)
{
    if (s.openQuery != (int)slot)
        return;
    s.ctx->End(s.queries[slot]);
    s.queryState[slot] = 2;
    s.openQuery = -1;
}

int QueryResultImpl(uint32_t slot, uint64_t *samples)
{
    UINT64 n = 0;
    if (s.queryState[slot] != 2 ||
        s.ctx->GetData(s.queries[slot], &n, sizeof n, D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK)
        return 0;
    *samples = n;
    return 1;
}

// ---- init ----
bool InitDevice()
{
    HMODULE d3d = LoadLibraryExA("d3d11.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    PFN_D3D11_CREATE_DEVICE create = d3d ? (PFN_D3D11_CREATE_DEVICE)GetProcAddress(d3d, "D3D11CreateDevice") : NULL;
    if (!create) {
        fprintf(stderr, "deburn3: d3d11: d3d11.dll not loaded (error %lu)\n", (unsigned long)GetLastError());
        return false;
    }
    const char *debug = getenv("B3_D3D_DEBUG");   // needs Windows' optional feature "Graphics Tools"
    bool wantDebug = debug && *debug && *debug != '0';
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = create(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, flags | (wantDebug ? D3D11_CREATE_DEVICE_DEBUG : 0), levels,
                        2, D3D11_SDK_VERSION, &s.device, &level, &s.ctx);
    if (FAILED(hr) && wantDebug) {
        fprintf(stderr, "deburn3: d3d11: no debug layer (0x%08lx)\n", (unsigned long)hr);
        hr = create(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, flags, levels, 2, D3D11_SDK_VERSION, &s.device, &level, &s.ctx);
    }
    if (FAILED(hr)) {
        fprintf(stderr, "deburn3: d3d11: no device with feature level 11_0 (0x%08lx)\n", (unsigned long)hr);
        return false;
    }
    if (wantDebug)
        s.device->QueryInterface(__uuidof(ID3D11InfoQueue), (void **)&s.messages);
    IDXGIDevice1 *dxgi = NULL;
    IDXGIAdapter *adapter = NULL;
    if (FAILED(s.device->QueryInterface(__uuidof(IDXGIDevice1), (void **)&dxgi)))
        return false;
    dxgi->SetMaximumFrameLatency(2);   // as the Vulkan backend's two frames in flight
    hr = dxgi->GetAdapter(&adapter);
    dxgi->Release();
    if (FAILED(hr))
        return false;
    DXGI_ADAPTER_DESC ad = {};
    adapter->GetDesc(&ad);
    hr = adapter->GetParent(__uuidof(IDXGIFactory2), (void **)&s.factory);
    adapter->Release();
    fprintf(stderr, "deburn3: d3d11: %ls (feature level %d_%d)\n", ad.Description, (int)level >> 12, ((int)level >> 8) & 15);
    return SUCCEEDED(hr);
}

bool InitImpl(const InitDesc &desc)
{
    s.openQuery = -1;
    if (!InitDevice())
        return false;
    int winH = desc.windowH ? (int)desc.windowH : (int)desc.height * 2;
    int winW = desc.windowW ? (int)desc.windowW : (int)((float)winH * DisplayAspect() + 0.5f);
    s.window = PortWindowCreate(desc.title, winW, winH, 0);   // the window there is, if Vulkan was tried first
    if (!s.window || !CreateSwapchain())
        return false;
    s.vsync = PortSettingsGet().vsync;   // deburn3.ini vsync / $B3_VSYNC
    if (!InitUtil()) {
        fprintf(stderr, "deburn3: d3d11: the backend's own shaders did not compile\n");
        return false;
    }
    s.images.resize(1);    // handle 0 = none
    s.shaders.resize(1);
    TextureDesc bb = {desc.width, desc.height, 1, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET};
    s.backBuffer = CreateTextureImpl(bb);
    TextureDesc w = {1, 1, 1, FMT_BGRA8, TEX_SAMPLED};
    s.white2D = CreateTextureImpl(w);
    w.flags |= TEX_CUBE;
    s.whiteCube = CreateTextureImpl(w);
    if (!s.backBuffer || !s.white2D || !s.whiteCube)
        return false;
    const uint32_t white = 0xFFFFFFFFu;
    UploadImpl(s.white2D, 0, 0, &white, 4);
    for (uint32_t f = 0; f < 6; f++)
        UploadImpl(s.whiteCube, 0, f, &white, 4);
    s.rtColor = s.backBuffer;
    return true;
}

void ShutdownImpl()
{
    if (s.ctx) {
        s.ctx->ClearState();
        s.ctx->Flush();
    }
}

} // namespace

const Backend kD3D11Backend = {
    "d3d11", InitImpl, ShutdownImpl, CreateTextureImpl, DestroyTextureImpl, UploadImpl, BackBufferImpl,
    CreateShaderImpl, SetRenderTargetImpl, ClearImpl, DrawImpl, PresentImpl, ReadBackBufferImpl, ReadTextureImpl,
    BeginQueryImpl, EndQueryImpl, QueryResultImpl, SetVsyncImpl, RescaleTargetsImpl, OutputSizeImpl,
    ReadOutputImpl, CopyToLayerImpl,
};

} // namespace gfx
#endif // _WIN32
