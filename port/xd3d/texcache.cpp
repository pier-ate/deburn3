// PC port: Xbox textures and surfaces -> backend textures (port/xd3d/xd3d.h).
//
// Textures: keyed by their header (Data, Format, Size and the palette's Data for P8), hashed once per frame on
// first use and re-uploaded when the memory changed (the game writes textures through LockRect / raw Data
// pointers at any time). Swizzled formats are unswizzled (Xbox order: x and y bits interleaved, x first, the
// larger dimension's bits continuing alone), 16-bit / 8-bit / palettized formats converted to BGRA8, DXT1/3/5
// uploaded as BC1/2/3 (the Xbox stores them as linear 4x4 blocks). Cube maps: six faces, each 128-byte aligned.
// Render targets: one backend texture per surface Data (the back buffer is the backend's own); a texture whose
// Data is a render target's samples that target directly (render to texture); a cube whose faces are render
// targets is assembled from them into a backend cube (CubeFromFaces: the car's environment cube).
#include "xd3d.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unordered_map>

namespace {

struct Entry {
    gfx::Texture tex;
    uint64_t hash;
    DWORD checkedFrame, usedFrame;
    DWORD w, h, levels, fmt;
    bool cube;
};

struct Target {
    gfx::Texture tex;
    DWORD w, h, fmt;
    bool depth;
    uint32_t gen;   // bumped each time a draw or clear goes to it (XRenderTargetFor): CubeFromFaces copies on change
};

// A cube texture whose faces are render targets (the environment-cube probe, InitCubeProbe 0x40B90: the game draws
// each face through GetCubeMapSurface2, whose surfaces get their own 2D targets here, keyed by the face's Data =
// the cube's Data + face * XFaceBytes). Sampled as a cube, the six targets are copied into the layers of one backend
// cube when any of them was drawn to since the last copy.
struct CubeTarget {
    gfx::Texture tex;
    DWORD w;
    uint32_t gens[6];
};

std::unordered_map<uint64_t, Entry> s_textures;   // key: Data, Format, Size, palette Data
std::unordered_map<DWORD, Target> s_targets;      // key: surface Data (physical)
std::unordered_map<DWORD, CubeTarget> s_cubes;    // key: the cube's Data (= face 0's target)

uint64_t KeyOf(const D3DPixelContainer *t, const D3DPalette *pal)
{
    uint32_t lo = t->Format * 0x9E3779B1u ^ (t->Size << 7) ^ (t->Size >> 13);
    if (pal)
        lo ^= pal->Data * 0x85EBCA77u;
    return ((uint64_t)t->Data << 32) | lo;   // high half: Data (XForgetResource matches on it)
}

uint64_t HashMemory(const uint8_t *p, size_t n, uint64_t h)
{
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        uint64_t v;
        memcpy(&v, p + i, 8);
        h = (h ^ v) * 0x100000001b3ull;
        h ^= h >> 29;
    }
    for (; i < n; i++)
        h = (h ^ p[i]) * 0x100000001b3ull;
    return h;
}

// ---- swizzle ----
// Offset of texel (x, y) in a swizzled w x h image, in texels.
struct Swizzle {
    uint32_t xmask[4096], ymask[4096];
    void Build(uint32_t w, uint32_t h)
    {
        uint32_t mx = 0, my = 0, bit = 1;
        for (uint32_t i = 1; i < w || i < h; i <<= 1) {
            if (i < w) { mx |= bit; bit <<= 1; }
            if (i < h) { my |= bit; bit <<= 1; }
        }
        // deposit the bits of x / y into the masks' positions
        for (uint32_t x = 0; x < w && x < 4096; x++) {
            uint32_t v = 0, src = 1;
            for (uint32_t b = 1; b && b <= mx; b <<= 1)
                if (mx & b) { if (x & src) v |= b; src <<= 1; }
            xmask[x] = v;
        }
        for (uint32_t y = 0; y < h && y < 4096; y++) {
            uint32_t v = 0, src = 1;
            for (uint32_t b = 1; b && b <= my; b <<= 1)
                if (my & b) { if (y & src) v |= b; src <<= 1; }
            ymask[y] = v;
        }
    }
};
Swizzle s_swz;

inline uint32_t Expand5(uint32_t v) { return (v << 3) | (v >> 2); }
inline uint32_t Expand6(uint32_t v) { return (v << 2) | (v >> 4); }
inline uint32_t Expand4(uint32_t v) { return v * 17; }

// One texel of format `fmt` (bits at `p`) as an ARGB dword.
inline uint32_t Texel(DWORD fmt, const uint8_t *p, const uint32_t *pal)
{
    switch (fmt) {
    case XF_L8: case XF_LIN_L8: { uint32_t l = p[0]; return 0xFF000000u | l << 16 | l << 8 | l; }
    case XF_AL8: case XF_LIN_AL8: { uint32_t l = p[0]; return l << 24 | l << 16 | l << 8 | l; }
    case XF_A8: case XF_LIN_A8: return (uint32_t)p[0] << 24;
    case XF_P8: return pal ? pal[p[0]] : 0xFFFF00FFu;
    case XF_A1R5G5B5: case XF_LIN_A1R5G5B5: {
        uint32_t v = p[0] | p[1] << 8;
        return (v & 0x8000 ? 0xFF000000u : 0) | Expand5((v >> 10) & 31) << 16 | Expand5((v >> 5) & 31) << 8 |
               Expand5(v & 31);
    }
    case XF_X1R5G5B5: case XF_LIN_X1R5G5B5: {
        uint32_t v = p[0] | p[1] << 8;
        return 0xFF000000u | Expand5((v >> 10) & 31) << 16 | Expand5((v >> 5) & 31) << 8 | Expand5(v & 31);
    }
    case XF_A4R4G4B4: case XF_LIN_A4R4G4B4: {
        uint32_t v = p[0] | p[1] << 8;
        return Expand4(v >> 12) << 24 | Expand4((v >> 8) & 15) << 16 | Expand4((v >> 4) & 15) << 8 | Expand4(v & 15);
    }
    case XF_R5G6B5: case XF_LIN_R5G6B5: {
        uint32_t v = p[0] | p[1] << 8;
        return 0xFF000000u | Expand5(v >> 11) << 16 | Expand6((v >> 5) & 63) << 8 | Expand5(v & 31);
    }
    case XF_A8L8: case XF_LIN_A8L8: { uint32_t l = p[0]; return (uint32_t)p[1] << 24 | l << 16 | l << 8 | l; }
    case XF_V8U8: { return 0xFF000000u | (uint32_t)(uint8_t)(p[0] + 128) << 16 | (uint32_t)(uint8_t)(p[1] + 128) << 8; }
    case XF_R8B8: case XF_LIN_R8B8: return 0xFF000000u | (uint32_t)p[1] << 16 | p[0];
    case XF_LIN_G8B8: return 0xFF000000u | (uint32_t)p[1] << 8 | p[0];
    case XF_A8R8G8B8: case XF_LIN_A8R8G8B8: return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
    case XF_X8R8G8B8: case XF_LIN_X8R8G8B8: return 0xFF000000u | p[0] | p[1] << 8 | p[2] << 16;
    case XF_A8B8G8R8: case XF_LIN_A8B8G8R8: return p[2] | p[1] << 8 | p[0] << 16 | (uint32_t)p[3] << 24;
    case XF_B8G8R8A8: case XF_LIN_B8G8R8A8: return p[3] | p[2] << 8 | p[1] << 16 | (uint32_t)p[0] << 24;
    case XF_R8G8B8A8: case XF_LIN_R8G8B8A8: return p[1] | p[2] << 8 | p[3] << 16 | (uint32_t)p[0] << 24;
    default: return 0xFFFF00FFu;   // magenta: not converted
    }
}

bool IsBlock(DWORD fmt) { return fmt == XF_DXT1 || fmt == XF_DXT3 || fmt == XF_DXT5; }

// Converts one level (w x h texels at `src`) to tightly packed BGRA8 rows in `out`.
void ConvertLevel(DWORD fmt, const uint8_t *src, DWORD w, DWORD h, DWORD pitch, bool swizzled, const uint32_t *pal,
                  uint32_t *out)
{
    DWORD bpp = XBitsPerPixel(fmt) / 8;
    if (swizzled) {
        s_swz.Build(w, h);
        for (DWORD y = 0; y < h; y++)
            for (DWORD x = 0; x < w; x++)
                out[y * w + x] = Texel(fmt, src + (size_t)(s_swz.xmask[x] | s_swz.ymask[y]) * bpp, pal);
    } else {
        for (DWORD y = 0; y < h; y++)
            for (DWORD x = 0; x < w; x++)
                out[y * w + x] = Texel(fmt, src + (size_t)y * pitch + x * bpp, pal);
    }
}

void LogUnknown(DWORD fmt)
{
    static uint8_t seen[256];
    if (!seen[fmt & 0xFF]) {
        seen[fmt & 0xFF] = 1;
        fprintf(stderr, "deburn3: xd3d: texture format 0x%02lX not converted (magenta)\n", (unsigned long)fmt);
    }
}

bool Known(DWORD fmt)
{
    return IsBlock(fmt) || (Texel(fmt, (const uint8_t *)"\0\0\0\0", NULL) != 0xFFFF00FFu || fmt == XF_P8);
}

void Upload(Entry &e, const D3DPixelContainer *t, const D3DPalette *pal)
{
    DWORD fmt = e.fmt;
    bool linear = XIsLinear(fmt);
    gfx::PerfScope perf(gfx::PERF_TEX_UPLOAD, (uint64_t)XFaceBytes(t) * (e.cube ? 6 : 1));   // gfx.h "frame trace"
    const uint8_t *base = XMem(t->Data);
    uint32_t palette[256];
    const uint32_t *pp = NULL;
    if (fmt == XF_P8 && pal && pal->Data) {
        static const DWORD kEntries[4] = {256, 128, 64, 32};
        DWORD n = kEntries[(pal->Common >> 30) & 3];
        memset(palette, 0, sizeof palette);
        memcpy(palette, XMem(pal->Data), n * 4);
        pp = palette;
    }
    if (!Known(fmt))
        LogUnknown(fmt);
    std::vector<uint32_t> buf;
    DWORD faces = e.cube ? 6 : 1, faceBytes = XFaceBytes(t);
    for (DWORD face = 0; face < faces; face++) {
        const uint8_t *p = base + face * faceBytes;
        DWORD w = e.w, h = e.h;
        for (DWORD l = 0; l < e.levels; l++) {
            if (IsBlock(fmt)) {
                DWORD bw = (w + 3) / 4, blockBytes = fmt == XF_DXT1 ? 8 : 16;
                gfx::UploadTexture(e.tex, l, face, p, bw * blockBytes);
            } else {
                buf.resize((size_t)w * h);
                ConvertLevel(fmt, p, w, h, linear ? XPitchOf(t) : w * XBitsPerPixel(fmt) / 8, !linear, pp, buf.data());
                gfx::UploadTexture(e.tex, l, face, buf.data(), w * 4);
            }
            p += XLevelBytes(fmt, w, h);
            w = w > 1 ? w / 2 : 1;
            h = h > 1 ? h / 2 : 1;
        }
    }
}

uint64_t ContentHash(const Entry &e, const D3DPixelContainer *t, const D3DPalette *pal)
{
    gfx::PerfScope perf(gfx::PERF_TEX_HASH);   // gfx.h "frame trace"
    DWORD bytes;
    if (XIsLinear(e.fmt))
        bytes = XPitchOf(t) * e.h;
    else
        bytes = XFaceBytes(t) * (e.cube ? 6 : 1);
    uint64_t h = HashMemory(XMem(t->Data), bytes, 0xcbf29ce484222325ull);
    if (pal && pal->Data)
        h = HashMemory(XMem(pal->Data), 256 * 4, h);
    return h;
}

const Target *TargetAt(DWORD data)
{
    auto it = s_targets.find(data);
    return it == s_targets.end() ? NULL : &it->second;
}

gfx::Texture CubeFromFaces(const D3DPixelContainer *t)
{
    DWORD w = XWidthOf(t), faceBytes = XFaceBytes(t);
    CubeTarget &c = s_cubes[t->Data];
    if (c.tex && c.w != w) {
        gfx::DestroyTexture(c.tex);
        c.tex = 0;
    }
    if (!c.tex) {
        gfx::TextureDesc d;
        d.width = d.height = w;
        d.levels = 1;
        d.format = gfx::FMT_BGRA8;
        // a render target for the backend: created at the internal resolution and re-created with it (gfx.h
        // RenderScaleX), like the face targets it is copied from
        d.flags = gfx::TEX_SAMPLED | gfx::TEX_RENDER_TARGET | gfx::TEX_CUBE;
        c.tex = gfx::CreateTexture(d);
        c.w = w;
        memset(c.gens, 0, sizeof c.gens);
    }
    for (DWORD face = 0; face < 6; face++) {
        const Target *f = TargetAt(t->Data + face * faceBytes);
        if (f && !f->depth && f->gen != c.gens[face]) {
            gfx::CopyToLayer(f->tex, c.tex, face);
            c.gens[face] = f->gen;
        }
    }
    return c.tex;
}

} // namespace

gfx::Texture XTextureFor(D3DBaseTexture *t, D3DPalette *palette, bool *cube)
{
    *cube = false;
    if (!t || !t->Data)
        return 0;
    DWORD type = t->Common & 0x70000;
    if (type != D3DCOMMON_TYPE_TEXTURE && type != D3DCOMMON_TYPE_SURFACE)
        return 0;
    if (t->Data == g_xd3d.backBuffer.Data)
        return gfx::BackBuffer();
    if (const Target *rt = TargetAt(t->Data)) {
        if (rt->depth)
            return 0;
        // a cube drawn into face by face: its faces assembled into a backend cube (before this, face 0 alone was
        // sampled as a 2D texture at the reflection vector's xy: cars reflected the +X face, ground and bodywork)
        if (XIsCube(t) && type == D3DCOMMON_TYPE_TEXTURE) {
            *cube = true;
            return CubeFromFaces(t);
        }
        return rt->tex;
    }
    DWORD fmt = XFormatOf(t);
    if (XIsDepth(fmt))
        return 0;
    if (fmt != XF_P8)
        palette = NULL;
    uint64_t key = KeyOf(t, palette);
    Entry &e = s_textures[key];
    if (!e.tex) {
        e.fmt = fmt;
        e.w = XWidthOf(t);
        e.h = XHeightOf(t);
        e.cube = XIsCube(t);
        e.levels = XIsLinear(fmt) ? 1 : XLevelsOf(t);
        // levels past 1x1 are not stored
        DWORD maxLevels = 1;
        for (DWORD s = e.w > e.h ? e.w : e.h; s > 1; s >>= 1)
            maxLevels++;
        if (e.levels > maxLevels)
            e.levels = maxLevels;
        gfx::TextureDesc d;
        d.width = e.w;
        d.height = e.h;
        d.levels = e.levels;
        d.format = fmt == XF_DXT1 ? gfx::FMT_BC1 : fmt == XF_DXT3 ? gfx::FMT_BC2 : fmt == XF_DXT5 ? gfx::FMT_BC3
                                                                                                  : gfx::FMT_BGRA8;
        d.flags = gfx::TEX_SAMPLED | (e.cube ? gfx::TEX_CUBE : 0);
        e.tex = gfx::CreateTexture(d);
        e.checkedFrame = 0xFFFFFFFFu;
        e.hash = 0;
    }
    e.usedFrame = g_xd3d.frame;
    // $B3_DUMPTEX=<data> in a $B3_DRAWLOG frame: the whole texture (every level) as the draw sees it, once per frame,
    // as tex_<data>_<frame>.bin
    static const char *s_dumpAll = getenv("B3_DUMPTEX");
    static DWORD s_dumpedFrame = 0xFFFFFFFFu;
    if (s_dumpAll && XDrawLogFrame() && s_dumpedFrame != g_xd3d.frame && strtoul(s_dumpAll, NULL, 16) == t->Data) {
        s_dumpedFrame = g_xd3d.frame;
        char name[64];
        snprintf(name, sizeof name, "tex_%08lX_%lu.bin", (unsigned long)t->Data, (unsigned long)g_xd3d.frame);
        if (FILE *f = fopen(name, "wb")) {
            fwrite(XMem(t->Data), 1, XFaceBytes(t) * (e.cube ? 6 : 1), f);
            fclose(f);
        }
        fprintf(stderr, "deburn3: xd3d: wrote %s (format 0x%02lX, %lux%lu, %lu levels, cache hash %016llX)\n", name,
                (unsigned long)fmt, (unsigned long)e.w, (unsigned long)e.h, (unsigned long)e.levels,
                (unsigned long long)e.hash);
    }
    if (e.checkedFrame != g_xd3d.frame) {
        e.checkedFrame = g_xd3d.frame;
        uint64_t h = ContentHash(e, t, palette);
        if (h != e.hash) {
            e.hash = h;
            Upload(e, t, palette);
            // $B3_DUMPTEX=<data>: write that texture's level 0 as stored (tex_<data>.bin) when it is uploaded
            static const char *s_dump = getenv("B3_DUMPTEX");
            if (s_dump && strtoul(s_dump, NULL, 16) == t->Data) {
                char name[64];
                snprintf(name, sizeof name, "tex_%08lX.bin", (unsigned long)t->Data);
                if (FILE *f = fopen(name, "wb")) {
                    fwrite(XMem(t->Data), 1, XLevelBytes(fmt, e.w, e.h), f);
                    fclose(f);
                }
                fprintf(stderr, "deburn3: xd3d: wrote %s (format 0x%02lX, %lux%lu, palette %p)\n", name,
                        (unsigned long)fmt, (unsigned long)e.w, (unsigned long)e.h, (void *)palette);
            }
        }
    }
    *cube = e.cube;
    return e.tex;
}

size_t XTargetList(DWORD *data, size_t max)
{
    size_t n = 0;
    for (auto &kv : s_targets)
        if (!kv.second.depth && n < max)
            data[n++] = kv.first;
    return n;
}

gfx::Texture XTargetTexture(DWORD data, DWORD *w, DWORD *h)
{
    const Target *t = TargetAt(data);
    if (!t || t->depth)
        return 0;
    *w = t->w;
    *h = t->h;
    return t->tex;
}

gfx::Texture XRenderTargetFor(D3DSurface *s, bool depth)
{
    if (!s)
        return 0;
    if (s == &g_xd3d.backBuffer || s->Data == g_xd3d.backBuffer.Data)
        return depth ? 0 : gfx::BackBuffer();
    DWORD w = XWidthOf(s), h = XHeightOf(s), fmt = XFormatOf(s);
    auto it = s_targets.find(s->Data);
    if (it != s_targets.end()) {
        Target &t = it->second;
        if (t.w == w && t.h == h && t.fmt == fmt && t.depth == depth) {
            t.gen++;
            return t.tex;
        }
        gfx::DestroyTexture(t.tex);
        s_targets.erase(it);
    }
    Target t;
    t.w = w;
    t.h = h;
    t.fmt = fmt;
    t.depth = depth;
    t.gen = 1;
    gfx::TextureDesc d;
    d.width = w;
    d.height = h;
    d.levels = 1;
    if (depth) {
        d.format = (fmt == XF_D16 || fmt == XF_LIN_D16) ? gfx::FMT_D16 : gfx::FMT_D24S8;
        d.flags = gfx::TEX_DEPTH;
    } else {
        d.format = gfx::FMT_BGRA8;
        d.flags = gfx::TEX_SAMPLED | gfx::TEX_RENDER_TARGET;
    }
    t.tex = gfx::CreateTexture(d);
    s_targets[s->Data] = t;
    fprintf(stderr, "deburn3: xd3d: render target %lux%lu format 0x%02lX at 0x%08lX%s\n", (unsigned long)w,
            (unsigned long)h, (unsigned long)fmt, (unsigned long)s->Data, depth ? " (depth)" : "");
    return t.tex;
}

void XTextureCacheFrame()
{
    if (g_xd3d.frame % 120)
        return;
    for (auto it = s_textures.begin(); it != s_textures.end();) {
        if (g_xd3d.frame - it->second.usedFrame > 600) {
            gfx::DestroyTexture(it->second.tex);
            it = s_textures.erase(it);
        } else {
            ++it;
        }
    }
}

void XForgetResource(D3DResource *r)
{
    DWORD type = r->Common & 0x70000;
    if (type != D3DCOMMON_TYPE_TEXTURE && type != D3DCOMMON_TYPE_SURFACE)
        return;
    // a texture's cache entry dies with its memory; render targets stay (their memory may be reused as one)
    D3DPixelContainer *p = (D3DPixelContainer *)r;
    for (auto it = s_textures.begin(); it != s_textures.end();) {
        if ((DWORD)(it->first >> 32) == p->Data) {
            gfx::DestroyTexture(it->second.tex);
            it = s_textures.erase(it);
        } else {
            ++it;
        }
    }
}
