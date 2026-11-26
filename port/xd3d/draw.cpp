// PC port: Xbox D3D8 draws -> port/gfx draw calls (port/xd3d/xd3d.h).
//
// Each draw reads the recorded state: the vertex shader (a programmable handle: its declaration gives the
// layout, its microcode the HLSL; an FVF: the fixed-function layout and HLSL), the pixel shader (0 = the
// fixed-function texture stages), D3D__RenderState / D3D__TextureState, the bound textures (texcache.cpp), and the
// constants. Vertex data is copied per draw: DrawVerticesUP's pointer, the stream vertex buffers' Data, or the
// immediate-mode vertices (Begin / SetVertexData* / End). Quads, quad strips, polygons and line loops become
// indexed triangles / strips / fans / line strips. Push buffers (BeginPush / EndPush) are interpreted for BEGIN_END + INLINE_ARRAY (the sparks).
// $B3_DRAWLOG=<frame>[,<frame>..] logs every draw of those frames.
#include "xd3d.h"

#include <intrin.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <port/interp.h>
#include <port/settings.h>

extern unsigned long g_2dVSHandle;   // 0x004A1B94: the 2D library's vertex shader (cg1/render2d/render2d_006.cpp)

namespace {

DWORD s_draws;
unsigned long long s_vertices;   // 64-bit: a few hours of play pass 2^32

// ---- render-state values (the Xbox's, mostly the OpenGL enums) ----
enum {
    RS_ZFUNC = 57, RS_ALPHAFUNC = 58, RS_ALPHABLENDENABLE = 59, RS_ALPHATESTENABLE = 60, RS_ALPHAREF = 61,
    RS_SRCBLEND = 62, RS_DESTBLEND = 63, RS_ZWRITEENABLE = 64, RS_COLORWRITEENABLE = 67, RS_STENCILZFAIL = 68,
    RS_STENCILPASS = 69, RS_STENCILFUNC = 70, RS_STENCILREF = 71, RS_STENCILMASK = 72, RS_STENCILWRITEMASK = 73,
    RS_BLENDOP = 74, RS_BLENDCOLOR = 75, RS_FOGENABLE = 92, RS_FOGTABLEMODE = 93, RS_FOGSTART = 94, RS_FOGEND = 95,
    RS_FOGDENSITY = 96, RS_RANGEFOGENABLE = 97, RS_FOGCOLOR = 138, RS_SPECULARENABLE = 103, RS_ZENABLE = 143,
    RS_STENCILENABLE = 144, RS_STENCILFAIL = 145, RS_CULLMODE = 147, RS_TEXTUREFACTOR = 148,
};
enum {
    TSS_ADDRESSU = 0, TSS_ADDRESSV = 1, TSS_ADDRESSW = 2, TSS_MAGFILTER = 3, TSS_MINFILTER = 4, TSS_MIPFILTER = 5,
    TSS_MIPMAPLODBIAS = 6, TSS_MAXANISOTROPY = 8, TSS_COLORSIGN = 10, TSS_ALPHAKILL = 11, TSS_COLOROP = 12,
    TSS_COLORARG0 = 13, TSS_COLORARG1 = 14, TSS_COLORARG2 = 15, TSS_ALPHAOP = 16, TSS_ALPHAARG0 = 17,
    TSS_ALPHAARG1 = 18, TSS_ALPHAARG2 = 19, TSS_RESULTARG = 20, TSS_TEXTURETRANSFORMFLAGS = 21,
    TSS_BUMPENVMAT00 = 22, TSS_BUMPENVLSCALE = 26, TSS_BUMPENVLOFFSET = 27, TSS_TEXCOORDINDEX = 28,
    TSS_BORDERCOLOR = 29,
};

inline DWORD RS(int i) { return D3D__RenderState[i]; }
inline DWORD TSS(int stage, int type) { return D3D__TextureState[stage][type]; }

gfx::BlendFactor Blend(DWORD v)
{
    switch (v) {
    case 0: return gfx::BF_ZERO;
    case 1: return gfx::BF_ONE;
    case 0x300: return gfx::BF_SRC_COLOR;
    case 0x301: return gfx::BF_INV_SRC_COLOR;
    case 0x302: return gfx::BF_SRC_ALPHA;
    case 0x303: return gfx::BF_INV_SRC_ALPHA;
    case 0x304: return gfx::BF_DST_ALPHA;
    case 0x305: return gfx::BF_INV_DST_ALPHA;
    case 0x306: return gfx::BF_DST_COLOR;
    case 0x307: return gfx::BF_INV_DST_COLOR;
    case 0x308: return gfx::BF_SRC_ALPHA_SAT;
    case 0x8001: return gfx::BF_CONST_COLOR;
    case 0x8002: return gfx::BF_INV_CONST_COLOR;
    case 0x8003: return gfx::BF_CONST_ALPHA;
    case 0x8004: return gfx::BF_INV_CONST_ALPHA;
    default: return gfx::BF_ONE;
    }
}
gfx::BlendOp BlendOpOf(DWORD v)
{
    switch (v) {
    case 0x8007: return gfx::BO_MIN;
    case 0x8008: return gfx::BO_MAX;
    case 0x800A: return gfx::BO_SUBTRACT;
    case 0x800B: return gfx::BO_REV_SUBTRACT;
    default: return gfx::BO_ADD;
    }
}
gfx::CompareFunc Cmp(DWORD v) { return (gfx::CompareFunc)((v >= 0x200 && v <= 0x207) ? v - 0x200 : 7); }
gfx::StencilOp StencilOpOf(DWORD v)
{
    switch (v) {
    case 0: return gfx::SO_ZERO;
    case 0x1E01: return gfx::SO_REPLACE;
    case 0x1E02: return gfx::SO_INCR_SAT;
    case 0x1E03: return gfx::SO_DECR_SAT;
    case 0x150A: return gfx::SO_INVERT;
    case 0x8507: return gfx::SO_INCR_WRAP;
    case 0x8508: return gfx::SO_DECR_WRAP;
    default: return gfx::SO_KEEP;
    }
}

gfx::VertexFormat VFOf(DWORD t)
{
    switch (t) {
    case 0x12: return gfx::VF_FLOAT1;
    case 0x22: return gfx::VF_FLOAT2;
    case 0x32: case 0x72: return gfx::VF_FLOAT3;
    case 0x42: return gfx::VF_FLOAT4;
    case 0x40: return gfx::VF_BGRA8_UNORM;
    case 0x15: return gfx::VF_SHORT1;
    case 0x25: return gfx::VF_SHORT2;
    case 0x35: return gfx::VF_SHORT3;
    case 0x45: return gfx::VF_SHORT4;
    case 0x11: return gfx::VF_SHORT1_NORM;
    case 0x21: return gfx::VF_SHORT2_NORM;
    case 0x31: return gfx::VF_SHORT3_NORM;
    case 0x41: return gfx::VF_SHORT4_NORM;
    case 0x14: return gfx::VF_UBYTE1_NORM;
    case 0x24: return gfx::VF_UBYTE2_NORM;
    case 0x34: return gfx::VF_UBYTE3_NORM;
    case 0x44: return gfx::VF_UBYTE4_NORM;
    case 0x16: return gfx::VF_UINT1;
    default: return gfx::VF_NONE;
    }
}

XVertexShader *CurrentProgram()
{
    DWORD h = g_xd3d.vertexShader, i = h >> 1;
    if ((h & 1) && i < g_xd3d.vertexShaders.size() && g_xd3d.vertexShaders[i].live)
        return &g_xd3d.vertexShaders[i];
    return NULL;
}

// The vertex layout: attributes[] by register, and the streams it reads (bit mask).
// immediateMask != 0: the immediate-mode vertex (16 float4 on stream 0, the registers set between Begin / End).
uint32_t BuildLayout(gfx::PipelineState &ps, uint32_t immediateMask, UINT upStride)
{
    uint32_t streams = 0;
    if (immediateMask) {
        ps.streamStride[0] = 256;
        for (int r = 0; r < 16; r++)
            if (immediateMask & (1u << r))
                ps.attributes[r] = {0, gfx::VF_FLOAT4, (uint16_t)(r * 16)};
        return 1;
    }
    if (XVertexShader *vs = CurrentProgram()) {
        for (int r = 0; r < 16; r++) {
            const XVertexAttr &a = vs->attrs[r];
            if (!a.type)
                continue;
            ps.attributes[r] = {a.stream, VFOf(a.type), a.offset};
            streams |= 1u << a.stream;
        }
    } else {
        DWORD fvf = g_xd3d.vertexShader, off = 0, pos = fvf & 0x00E;
        if (pos == 0x004) {
            ps.attributes[0] = {0, gfx::VF_FLOAT4, 0};
            off = 16;
        } else if (pos) {
            ps.attributes[0] = {0, gfx::VF_FLOAT3, 0};
            off = 12;
            if (pos >= 0x006) {
                DWORD weights = (pos - 0x004) / 2;
                ps.attributes[1] = {0, (gfx::VertexFormat)(gfx::VF_FLOAT1 + weights - 1), (uint16_t)off};
                off += weights * 4;
            }
        }
        if (fvf & 0x010) { ps.attributes[2] = {0, gfx::VF_FLOAT3, (uint16_t)off}; off += 12; }
        if (fvf & 0x020) off += 4;   // point size
        if (fvf & 0x040) { ps.attributes[3] = {0, gfx::VF_BGRA8_UNORM, (uint16_t)off}; off += 4; }
        if (fvf & 0x080) { ps.attributes[4] = {0, gfx::VF_BGRA8_UNORM, (uint16_t)off}; off += 4; }
        DWORD tex = (fvf >> 8) & 0xF;
        for (DWORD t = 0; t < tex && t < 4; t++) {
            DWORD size = (fvf >> (16 + 2 * t)) & 3;   // 0: 2 floats, 1: 3, 2: 4, 3: 1
            static const DWORD kCount[4] = {2, 3, 4, 1};
            DWORD n = kCount[size];
            ps.attributes[9 + t] = {0, (gfx::VertexFormat)(gfx::VF_FLOAT1 + n - 1), (uint16_t)off};
            off += n * 4;
        }
        streams = 1;
    }
    for (int s = 0; s < 16; s++)
        if (streams & (1u << s))
            ps.streamStride[s] = (uint16_t)(upStride && s == 0 ? upStride : g_xd3d.streamStrides[s]);
    return streams;
}

void ColorToFloat(DWORD argb, float *out)
{
    out[0] = ((argb >> 16) & 0xFF) / 255.0f;
    out[1] = ((argb >> 8) & 0xFF) / 255.0f;
    out[2] = (argb & 0xFF) / 255.0f;
    out[3] = (argb >> 24) / 255.0f;
}

void TargetSize(float *w, float *h)
{
    D3DSurface *s = g_xd3d.renderTarget ? g_xd3d.renderTarget : g_xd3d.depthStencil;
    *w = s ? (float)XWidthOf(s) : 640.0f;
    *h = s ? (float)XHeightOf(s) : 480.0f;
}

void MatMul(const D3DMATRIX &a, const D3DMATRIX &b, D3DMATRIX &out)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            out.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
}

bool LogThisFrame()
{
    static int s_parsed;
    static DWORD s_frames[16], s_n;
    if (!s_parsed) {
        s_parsed = 1;
        const char *e = getenv("B3_DRAWLOG");
        for (const char *p = e; p && *p && s_n < 16;) {
            s_frames[s_n++] = strtoul(p, (char **)&p, 10);
            while (*p == ',' || *p == ' ')
                p++;
        }
    }
    for (DWORD i = 0; i < s_n; i++)
        if (s_frames[i] == g_xd3d.frame)
            return true;
    return false;
}

std::vector<uint16_t> s_indexScratch;

// Converts the Xbox primitive to a backend topology; returns the index list to use (NULL: draw as is).
const uint16_t *Topology(DWORD prim, const uint16_t *indices, uint32_t &count, gfx::Topology &topo)
{
    switch (prim) {
    case 1: topo = gfx::TOPO_POINTS; return indices;
    case 2: topo = gfx::TOPO_LINES; return indices;
    case 4: topo = gfx::TOPO_LINE_STRIP; return indices;
    case 5: topo = gfx::TOPO_TRIANGLES; return indices;
    case 6: case 9: topo = gfx::TOPO_TRIANGLE_STRIP; return indices;   // a quad strip is a triangle strip
    case 7: case 10: topo = gfx::TOPO_TRIANGLE_FAN; return indices;    // a polygon is a fan
    case 3: {                                                         // line loop -> strip + closing vertex
        topo = gfx::TOPO_LINE_STRIP;
        s_indexScratch.resize(count + 1);
        for (uint32_t i = 0; i < count; i++)
            s_indexScratch[i] = indices ? indices[i] : (uint16_t)i;
        s_indexScratch[count] = s_indexScratch[0];
        count++;
        return s_indexScratch.data();
    }
    case 8: {                                                         // quads -> two triangles each
        topo = gfx::TOPO_TRIANGLES;
        uint32_t quads = count / 4;
        s_indexScratch.resize(quads * 6);
        for (uint32_t q = 0; q < quads; q++) {
            uint16_t v[4];
            for (int k = 0; k < 4; k++)
                v[k] = indices ? indices[q * 4 + k] : (uint16_t)(q * 4 + k);
            uint16_t *o = &s_indexScratch[q * 6];
            o[0] = v[0]; o[1] = v[1]; o[2] = v[2]; o[3] = v[0]; o[4] = v[2]; o[5] = v[3];
        }
        count = quads * 6;
        return s_indexScratch.data();
    }
    default:
        topo = gfx::TOPO_TRIANGLES;
        return indices;
    }
}

const char *PrimName(DWORD p)
{
    static const char *k[] = {"?", "points", "lines", "lineloop", "linestrip", "tris", "tristrip", "trifan",
                              "quads", "quadstrip", "polygon"};
    return p <= 10 ? k[p] : "?";
}

void Submit(gfx::DrawCall &dc, DWORD prim, uint32_t count, const uint16_t *indices, int32_t baseVertex);
uint8_t s_spriteDraw;   // Submit is drawing expanded point sprites
float s_firstSprite[5];   // screen x, y, size, depth and diffuse of the batch's first sprite (B3_SHADERLOG report)

inline float AsFloat(DWORD v)
{
    float f;
    memcpy(&f, &v, 4);
    return f;
}

// Point sprites. D3DRS_POINTSPRITEENABLE turns each point into a screen-aligned square whose texture coordinates run
// 0..1 across it (on the Xbox, texture stage 3's); D3DRS_POINTSIZE is its size in pixels, or with
// D3DRS_POINTSCALEENABLE the D3D8 distance formula: viewport height * size * sqrt(1 / (A + B d + C d^2)), d the
// eye-space distance, clamped to POINTSIZE_MIN..MAX. Vulkan points are 1 pixel without a PointSize output (and
// cannot be textured that way), so fixed-function points become two screen-space triangles each, transformed here on
// the CPU: XYZRHW | DIFFUSE | TEX4 with the sprite coordinates in all four sets (whatever D3DTSS_TEXCOORDINDEX the
// stages use). The crash sparks (DrawSparkList, render/render_020.cpp: FVF xyz | diffuse, pushed points) are the
// race's only point sprites.
bool ExpandPointSprites(const gfx::DrawCall &src, uint32_t count, const uint16_t *indices, int32_t baseVertex)
{
    const gfx::VertexAttribute &pa = src.state.attributes[0], &ca = src.state.attributes[3];
    uint32_t stride = src.state.streamStride[0];
    const uint8_t *base = (const uint8_t *)src.streams[0].data;
    if (!base || !stride || pa.stream != 0 || pa.format != gfx::VF_FLOAT3)
        return false;
    D3DMATRIX wv, wvp;
    MatMul(g_xd3d.transforms[D3DTS_WORLD], g_xd3d.transforms[D3DTS_VIEW], wv);
    MatMul(wv, g_xd3d.transforms[D3DTS_PROJECTION], wvp);
    float size = AsFloat(RS(D3DRS_POINTSIZE)), minSize = AsFloat(RS(D3DRS_POINTSIZE_MIN));
    float maxSize = AsFloat(RS(D3DRS_POINTSIZE_MAX));
    float a = AsFloat(RS(D3DRS_POINTSCALE_A)), b = AsFloat(RS(D3DRS_POINTSCALE_B)), c = AsFloat(RS(D3DRS_POINTSCALE_C));
    bool scale = RS(D3DRS_POINTSCALEENABLE) != 0;
    const D3DVIEWPORT8 &vp = g_xd3d.viewport;
    float zScale = XDepthScale();
    struct SpriteVertex {
        float x, y, z, rhw;
        DWORD diffuse;
        float uv[4][2];
    };
    static std::vector<SpriteVertex> s_out;
    s_out.clear();
    for (uint32_t k = 0; k < count; k++) {
        int32_t i = indices ? (int32_t)indices[k] + baseVertex : (int32_t)k;
        if (i < 0 || (size_t)(i + 1) * stride > src.streams[0].bytes)
            continue;
        const uint8_t *v = base + (size_t)i * stride;
        float p[3];
        memcpy(p, v + pa.offset, 12);
        float e[3], cl[4];
        for (int j = 0; j < 3; j++)
            e[j] = p[0] * wv.m[0][j] + p[1] * wv.m[1][j] + p[2] * wv.m[2][j] + wv.m[3][j];
        for (int j = 0; j < 4; j++)
            cl[j] = p[0] * wvp.m[0][j] + p[1] * wvp.m[1][j] + p[2] * wvp.m[2][j] + wvp.m[3][j];
        if (cl[3] <= 1e-6f)
            continue;   // behind the eye
        float px = size;
        if (scale) {
            float d = sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
            float q = a + b * d + c * d * d;
            px = q > 0.0f ? vp.Height * size * sqrtf(1.0f / q) : maxSize;
        }
        if (maxSize > 0.0f && px > maxSize)
            px = maxSize;
        if (px < minSize)
            px = minSize;
        if (!(px > 0.0f))
            continue;
        float rhw = 1.0f / cl[3];
        float sx = vp.X + (1.0f + cl[0] * rhw) * vp.Width * 0.5f;
        float sy = vp.Y + (1.0f - cl[1] * rhw) * vp.Height * 0.5f;
        float sz = (vp.MinZ + cl[2] * rhw * (vp.MaxZ - vp.MinZ)) * zScale;
        DWORD diffuse = ca.format != gfx::VF_NONE && ca.stream == 0 ? *(const DWORD *)(v + ca.offset) : 0xFFFFFFFFu;
        float h = px * 0.5f;
        if (s_out.empty()) {
            s_firstSprite[0] = sx;
            s_firstSprite[1] = sy;
            s_firstSprite[2] = px;
            s_firstSprite[3] = sz / zScale;
            memcpy(&s_firstSprite[4], &diffuse, 4);
        }
        static const float kCorner[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
        for (int q = 0; q < 6; q++) {
            SpriteVertex o;
            o.x = sx + (kCorner[q][0] * 2.0f - 1.0f) * h;
            o.y = sy + (kCorner[q][1] * 2.0f - 1.0f) * h;
            o.z = sz;
            o.rhw = rhw;
            o.diffuse = diffuse;
            for (int t = 0; t < 4; t++) {
                o.uv[t][0] = kCorner[q][0];
                o.uv[t][1] = kCorner[q][1];
            }
            s_out.push_back(o);
        }
    }
    if (s_out.empty())
        return true;
    // $B3_SPRITESHOT=n: screenshots of the first n frames that draw point sprites (at least 20 frames apart)
    static int s_spriteShots = -1;
    static DWORD s_lastSpriteShot;
    if (s_spriteShots < 0) {
        const char *e = getenv("B3_SPRITESHOT");
        s_spriteShots = e ? atoi(e) : 0;
    }
    if (s_spriteShots > 0 && (!s_lastSpriteShot || g_xd3d.frame >= s_lastSpriteShot + 20)) {
        s_spriteShots--;
        s_lastSpriteShot = g_xd3d.frame;
        g_xd3d.shotRequest = true;
    }
    static int s_reported;
    if (s_reported < 10 && getenv("B3_SHADERLOG")) {
        s_reported++;
        fprintf(stderr, "deburn3: xd3d: frame %lu: %u point sprites, size %g scale %d (%g %g %g) min %g max %g, stage "
                "colorops %lu %lu %lu %lu; first at %.0f,%.0f, %.1f px, z %.5f, diffuse %08lX; tex3 %s tci3 %lX "
                "blend %lu %lX/%lX zfunc %lX ps %lX kill %lu/%lu\n", (unsigned long)g_xd3d.frame,
                (unsigned)(s_out.size() / 6), size, (int)scale, a, b, c, minSize, maxSize,
                (unsigned long)TSS(0, TSS_COLOROP), (unsigned long)TSS(1, TSS_COLOROP),
                (unsigned long)TSS(2, TSS_COLOROP), (unsigned long)TSS(3, TSS_COLOROP), s_firstSprite[0],
                s_firstSprite[1], s_firstSprite[2], s_firstSprite[3], (unsigned long)*(DWORD *)&s_firstSprite[4],
                g_xd3d.textures[3] ? "set" : "none", (unsigned long)TSS(3, TSS_TEXCOORDINDEX),
                (unsigned long)RS(RS_ALPHABLENDENABLE), (unsigned long)RS(RS_SRCBLEND), (unsigned long)RS(RS_DESTBLEND),
                (unsigned long)RS(RS_ZFUNC), (unsigned long)g_xd3d.pixelShader, (unsigned long)TSS(0, TSS_ALPHAKILL),
                (unsigned long)TSS(3, TSS_ALPHAKILL));
        // the first point in world space, the eye position the D3D view matrix implies, and the point through the
        // view-projection the vertex programs use (c[0x70..0x73] = hardware c[-26..-23] + 96, transposed)
        const uint8_t *v0 = base + (size_t)(indices ? (int32_t)indices[0] + baseVertex : 0) * stride;
        float p0[3];
        memcpy(p0, v0 + pa.offset, 12);
        const D3DMATRIX &V = g_xd3d.transforms[D3DTS_VIEW];
        float eye[3];
        for (int j = 0; j < 3; j++)
            eye[j] = -(V.m[3][0] * V.m[j][0] + V.m[3][1] * V.m[j][1] + V.m[3][2] * V.m[j][2]);
        float pc[4];
        for (int r = 0; r < 4; r++) {
            const float *cr = g_xd3d.vsConstants[0x70 + r];
            pc[r] = cr[0] * p0[0] + cr[1] * p0[1] + cr[2] * p0[2] + cr[3];
        }
        fprintf(stderr, "deburn3: xd3d:   point (%.2f %.2f %.2f) eye(view) (%.2f %.2f %.2f) world.t (%.2f %.2f %.2f) "
                "viewport %lu,%lu %lux%lu; through c[0x70]: ndc %.3f %.3f w %.3f\n", p0[0], p0[1], p0[2], eye[0], eye[1],
                eye[2], g_xd3d.transforms[D3DTS_WORLD].m[3][0], g_xd3d.transforms[D3DTS_WORLD].m[3][1],
                g_xd3d.transforms[D3DTS_WORLD].m[3][2], (unsigned long)vp.X, (unsigned long)vp.Y,
                (unsigned long)vp.Width, (unsigned long)vp.Height, pc[0] / pc[3], pc[1] / pc[3], pc[3]);
    }
    DWORD saved = g_xd3d.vertexShader;
    g_xd3d.vertexShader = 0x004 | 0x040 | 0x400;   // D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4 (2D sets)
    gfx::DrawCall dc;
    memset(&dc, 0, sizeof dc);
    BuildLayout(dc.state, 0, sizeof(SpriteVertex));
    dc.streams[0].data = s_out.data();
    dc.streams[0].bytes = (uint32_t)(s_out.size() * sizeof(SpriteVertex));
    // BeginSparks (render/render_020.cpp) sets up stage 3 only, with stages 1 and 2 left at DISABLE: the sprite's
    // texture stage still runs (the Xbox feeds point-sprite coordinates to stage 3 alone)
    s_spriteDraw = 1;
    // $B3_SPRITEDEBUG=1: sprites opaque magenta without the depth test (checks their placement and size)
    static int s_debug = getenv("B3_SPRITEDEBUG") ? atoi(getenv("B3_SPRITEDEBUG")) : 0;
    DWORD savedZ = RS(RS_ZENABLE), savedBlend = RS(RS_ALPHABLENDENABLE), savedCull = RS(RS_CULLMODE);
    D3D__RenderState[RS_CULLMODE] = 0;   // points are never culled (the sparks draw with D3DCULL_CW set)
    D3DBaseTexture *savedTex[4];
    memcpy(savedTex, g_xd3d.textures, sizeof savedTex);
    if (s_debug) {
        for (SpriteVertex &v : s_out)
            v.diffuse = 0xFFFF00FFu;
        D3D__RenderState[RS_ZENABLE] = 0;
        D3D__RenderState[RS_ALPHABLENDENABLE] = 0;
        if (s_debug == 2)   // 2: also untextured (checks placement independently of the sprite texture)
            memset(g_xd3d.textures, 0, sizeof g_xd3d.textures);
    }
    Submit(dc, 5, (uint32_t)s_out.size(), NULL, 0);
    memcpy(g_xd3d.textures, savedTex, sizeof savedTex);
    D3D__RenderState[RS_ZENABLE] = savedZ;
    D3D__RenderState[RS_ALPHABLENDENABLE] = savedBlend;
    D3D__RenderState[RS_CULLMODE] = savedCull;
    s_spriteDraw = 0;
    g_xd3d.vertexShader = saved;
    return true;
}

// ---- the 2D at 4:3 with widescreen on (pc-port.md "HUD and menus at 4:3 in widescreen") ----
// The game draws its HUD, menus and fonts for a 4:3 640x480 screen; with the anamorphic 16:9 picture they come out 33 %
// wide. HUD_CENTRED squeezes them by 3/4 about x = 320 (an unstretched 4:3 area in the middle of the 16:9 picture),
// HUD_EDGES is the same squeeze plus wider HUD view rectangles (port/hud/hudlayout.cpp), which put the race HUD's
// corner widgets at the 16:9 edges. Which draws: screen-space draws into the back buffer, i.e. the 2D library's vertex
// program (render2d_006.cpp Present2D: screen x = v0.x + c[191].x) and XYZRHW vertices. Within a draw each primitive
// (a quad, a triangle pair, a strip between degenerate joins) is placed on its own: one that spans the whole 0..640
// width is a full-screen layer (fades, flashes, letterbox bars, movie and menu backgrounds) and keeps the full width;
// the rest is moved on the CPU (x' = 3/4 x + 80; with Widescreen Fill x' = s x + 320 (1 - s), s = (4/3) / aspect,
// and the 4:3 clip at 320 (1 - s) .. 640 - that). CompositeView's scene quad and the bloom pass are other programs
// reading render targets and never qualify. 2D-library draws into the 640x480 scene target are labels at projected 3D
// points (split screen's "P1 5th" over the cars): each label keeps its place and is squeezed about its own centre.
char s_hudNote[48];   // the decision for the draw log
std::vector<uint8_t> s_hudVerts;

int XHudLayout()
{
    const PortSettings &s = PortSettingsGet();
    return s.widescreen ? s.hudLayout : HUD_STRETCHED;
}

// The squeeze: an unstretched 4:3 area in a picture of gfx::DisplayAspect (3/4 at 16:9, (4/3) / aspect with
// Widescreen Fill: pc-port.md "Ultrawide: Widescreen Fill"), and where the 4:3 area's left edge lands for an anchor
// (0 left, 1 centred, 2 right)
inline float HudSqueeze() { return (4.0f / 3.0f) / gfx::DisplayAspect(); }
inline float HudOffset(int anchor) { return (float)anchor * 320.0f * (1.0f - HudSqueeze()); }

// Moves the draw's 2D (see above): may point stream 0 at a moved copy and narrow the scissor.
void Hud43(gfx::DrawCall &dc, DWORD prim, uint32_t count, const uint16_t *indices)
{
    s_hudNote[0] = 0;
    int layout = XHudLayout();
    if (layout == HUD_STRETCHED)
        return;
    D3DSurface *rt = g_xd3d.renderTarget;
    if (!rt || s_spriteDraw || XWidthOf(rt) != 640 || XHeightOf(rt) != 480)
        return;
    bool screen = rt == &g_xd3d.backBuffer || rt->Data == g_xd3d.backBuffer.Data;
    float xo, yo;
    if (CurrentProgram()) {
        if (g_xd3d.vertexShader != g_2dVSHandle)
            return;
        xo = g_xd3d.vsConstants[191][0];
        yo = g_xd3d.vsConstants[191][1];
    } else if (screen && (g_xd3d.vertexShader & 0x00E) == 0x004) {
        xo = yo = 0.0f;
    } else {
        return;
    }
    const gfx::VertexAttribute &pa = dc.state.attributes[0];
    uint32_t stride = dc.state.streamStride[0];
    if (pa.stream != 0 || pa.format < gfx::VF_FLOAT2 || pa.format > gfx::VF_FLOAT4 || !dc.streams[0].data || !stride)
        return;
    uint32_t nv = dc.streams[0].bytes / stride;
    if (!nv)
        return;
    s_hudVerts.assign((const uint8_t *)dc.streams[0].data, (const uint8_t *)dc.streams[0].data + (size_t)nv * stride);
    uint8_t *base = s_hudVerts.data() + pa.offset;
    auto X = [&](uint32_t i) { float x; memcpy(&x, base + (size_t)i * stride, 4); return x + xo; };
    auto Same = [&](uint32_t a, uint32_t b) { return !memcmp(base + (size_t)a * stride, base + (size_t)b * stride, 8); };
    // the primitives: [first, end) vertex ranges
    static std::vector<std::pair<uint32_t, uint32_t>> segs;
    segs.clear();
    uint32_t n = count < nv ? count : nv;
    if (indices) {
        segs.push_back(std::make_pair(0u, nv));   // indexed: moved as a whole
    } else if (prim == 8 || prim == 5) {          // quads: 4 each; triangles: a pair (a rectangle) or one
        uint32_t k = prim == 8 ? 4 : (n % 6 == 0 ? 6 : 3);
        for (uint32_t i = 0; i < n; i += k)
            segs.push_back(std::make_pair(i, i + k < n ? i + k : n));
    } else if (prim == 6 || prim == 9) {          // strips: split at the degenerate joins (.. d d | e e ..)
        uint32_t s = 0;
        for (uint32_t i = 1; i + 2 < n; i++)
            if (Same(i - 1, i) && Same(i + 1, i + 2) && !Same(i, i + 1)) {
                segs.push_back(std::make_pair(s, i + 1));
                s = i + 1;
            }
        segs.push_back(std::make_pair(s, n));
    } else {
        segs.push_back(std::make_pair(0u, n));
    }
    // each primitive's box; a full-width one stays as it is (cluster -1)
    struct Box { float lo, hi, ylo, yhi; int cluster; };
    static std::vector<Box> boxes;
    boxes.clear();
    int full = 0;
    bool log = LogThisFrame();
    for (const auto &sg : segs) {
        Box b = {1e30f, -1e30f, 1e30f, -1e30f, 0};
        for (uint32_t i = sg.first; i < sg.second; i++) {
            float x = X(i), y;
            memcpy(&y, base + (size_t)i * stride + 4, 4);
            y += yo;
            b.lo = x < b.lo ? x : b.lo;
            b.hi = x > b.hi ? x : b.hi;
            b.ylo = y < b.ylo ? y : b.ylo;
            b.yhi = y > b.yhi ? y : b.yhi;
        }
        if (log && boxes.size() < 6)
            fprintf(stderr, "    seg %u..%u x %.1f..%.1f y %.1f..%.1f\n", sg.first, sg.second, b.lo, b.hi, b.ylo, b.yhi);
        if (b.lo <= 1.0f && b.hi >= 639.0f) {
            b.cluster = -1;
            full++;
        }
        boxes.push_back(b);
    }
    // Widescreen Fill (pc-port.md "Ultrawide: Widescreen Fill"): a tall full-width layer of the 2D library (the menus'
    // movie background 640x352, the grid backdrop) keeps the whole width, and its texture is cropped top and bottom
    // by the aspect over 16:9 so the picture keeps On's proportions instead of stretching further (thin strips,
    // fades and bars are left as they are: flat colours, or borders a crop would cut)
    int cropped = 0;
    float crop = gfx::DisplayAspect() / (16.0f / 9.0f);
    if (screen && crop > 1.001f && CurrentProgram() && pa.offset + 16 <= stride) {
        for (size_t k = 0; k < segs.size(); k++) {
            if (boxes[k].cluster >= 0 || boxes[k].yhi - boxes[k].ylo < 300.0f)
                continue;
            float vlo = 1e30f, vhi = -1e30f, v;
            for (uint32_t i = segs[k].first; i < segs[k].second; i++) {
                memcpy(&v, base + (size_t)i * stride + 12, 4);
                vlo = v < vlo ? v : vlo;
                vhi = v > vhi ? v : vhi;
            }
            float mid = 0.5f * (vlo + vhi);
            for (uint32_t i = segs[k].first; i < segs[k].second; i++) {
                memcpy(&v, base + (size_t)i * stride + 12, 4);
                v = mid + (v - mid) / crop;
                memcpy(base + (size_t)i * stride + 12, &v, 4);
            }
            cropped++;
        }
        if (cropped)
            dc.streams[0].data = s_hudVerts.data();
    }
    int moved = (int)boxes.size() - full;
    if (!moved) {
        snprintf(s_hudNote, sizeof s_hudNote, cropped ? " hud full %d cropped %d" : " hud full %d", full, cropped);
        return;
    }
    const float sq = HudSqueeze(), off = HudOffset(1);
    if (screen) {
        // the back buffer: the 4:3 layout squeezed about the screen's centre
        for (size_t k = 0; k < segs.size(); k++) {
            if (boxes[k].cluster < 0)
                continue;
            for (uint32_t i = segs[k].first; i < segs[k].second; i++) {
                float x = sq * X(i) + off - xo;
                memcpy(base + (size_t)i * stride, &x, 4);
            }
        }
    } else {
        // the scene target: labels placed at projected 3D points (the split-screen racers' "P1 5th" over the cars,
        // drawn with the depth test before CompositeView). Their place is right already; each label (the primitives
        // that touch or nearly touch, glyphs of a word, lines of a label) is squeezed about its own centre
        size_t nb = boxes.size();
        for (size_t k = 0; k < nb; k++)
            if (boxes[k].cluster >= 0)
                boxes[k].cluster = (int)k;
        for (bool changed = true; changed;) {   // transitive merge by box proximity (a handful of labels per draw)
            changed = false;
            for (size_t a = 0; a < nb; a++)
                for (size_t b = a + 1; b < nb; b++) {
                    Box &p = boxes[a], &q = boxes[b];
                    if (p.cluster < 0 || q.cluster < 0 || p.cluster == q.cluster)
                        continue;
                    if (p.lo - 8.0f <= q.hi && q.lo - 8.0f <= p.hi && p.ylo - 6.0f <= q.yhi && q.ylo - 6.0f <= p.yhi) {
                        int from = q.cluster > p.cluster ? q.cluster : p.cluster, to = from == q.cluster ? p.cluster : q.cluster;
                        for (Box &r : boxes)
                            if (r.cluster == from)
                                r.cluster = to;
                        changed = true;
                    }
                }
        }
        for (size_t c = 0; c < nb; c++) {
            float lo = 1e30f, hi = -1e30f;
            for (const Box &r : boxes)
                if (r.cluster == (int)c) {
                    lo = r.lo < lo ? r.lo : lo;
                    hi = r.hi > hi ? r.hi : hi;
                }
            if (lo > hi)
                continue;
            float mid = 0.5f * (lo + hi);
            for (size_t k = 0; k < nb; k++) {
                if (boxes[k].cluster != (int)c)
                    continue;
                for (uint32_t i = segs[k].first; i < segs[k].second; i++) {
                    float x = mid + sq * (X(i) - mid) - xo;
                    memcpy(base + (size_t)i * stride, &x, 4);
                }
            }
        }
        dc.streams[0].data = s_hudVerts.data();
        snprintf(s_hudNote, sizeof s_hudNote, " hud labels %d full %d", moved, full);
        return;
    }
    dc.streams[0].data = s_hudVerts.data();
    // a scissor narrower than the screen (list boxes, scrolling panels) follows the 2D it cuts
    int32_t x0 = dc.scissor.x, x1 = dc.scissor.x + dc.scissor.w;
    if (x0 > 0 || x1 < 640) {
        x0 = (int32_t)floorf(sq * (float)x0 + off);
        x1 = (int32_t)ceilf(sq * (float)x1 + off);
        dc.scissor.x = x0;
        dc.scissor.w = x1 - x0;
    }
    // 4:3 centred: the console's screen edge (x 0 / 640) is the 4:3 area's edge (80 / 560) after the squeeze, so 2D
    // laid out past the screen (Crash Nav's map tiles, x 0..1231, and its zoom; the event screen's sign at x -140..217)
    // stays cut there instead of showing in the side areas. A draw of moved primitives only takes the scissor; in a
    // draw that also holds a full-width layer, a moved primitive wholly off the console's screen is dropped (made
    // degenerate). Edges keeps the whole picture: its race HUD lives out there on purpose.
    if (layout == HUD_CENTRED) {
        if (!full) {
            int32_t a = dc.scissor.x, b = dc.scissor.x + dc.scissor.w;
            int32_t lo = (int32_t)floorf(off + 0.5f), hi = 640 - lo;   // 80 .. 560 at 16:9
            a = a < lo ? lo : a;
            b = b > hi ? hi : b;
            dc.scissor.x = a;
            dc.scissor.w = b > a ? b - a : 0;
        } else {
            for (size_t k = 0; k < segs.size(); k++) {
                if (boxes[k].cluster < 0 || (boxes[k].hi > 0.0f && boxes[k].lo < 640.0f))
                    continue;
                for (uint32_t i = segs[k].first; i < segs[k].second; i++)
                    memcpy(base + (size_t)i * stride, base + (size_t)segs[k].first * stride, 8);
            }
        }
    }
    snprintf(s_hudNote, sizeof s_hudNote, " hud moved %d full %d", moved, full);
}

// Fills everything but the vertex data and draws.
void Submit(gfx::DrawCall &dc, DWORD prim, uint32_t count, const uint16_t *indices, int32_t baseVertex)
{
    // the game's own frame of an interpolated race frame is not presented (port/render/interp.cpp): it runs for its
    // state, its draws are dropped (the renderer is CPU bound: this is most of a frame's cost)
    if (PortInterpHideTrueFrame())
        return;
    if (prim == 1 && RS(D3DRS_POINTSPRITEENABLE) && !CurrentProgram() && ExpandPointSprites(dc, count, indices, baseVertex))
        return;
    gfx::PipelineState &ps = dc.state;
    // targets
    gfx::Texture color = XRenderTargetFor(g_xd3d.renderTarget, false);
    gfx::Texture depth = g_xd3d.depthStencil ? XRenderTargetFor(g_xd3d.depthStencil, true) : 0;
    gfx::SetRenderTarget(color, depth);

    // textures and samplers
    XFFPixelKey pk;
    memset(&pk, 0, sizeof pk);
    XPSConstants pc;
    memset(&pc, 0, sizeof pc);
    bool program = CurrentProgram() != NULL;
    // a screen-space 2D draw (Hud43's test): no anisotropic filtering
    bool draw2D = program ? g_xd3d.vertexShader == g_2dVSHandle : (g_xd3d.vertexShader & 0x00E) == 0x004;
    int anisoSetting = PortSettingsGet().anisotropy;
    if (anisoSetting > 16)
        anisoSetting = 16;
    XPixelShader *combiner = NULL;
    if (g_xd3d.pixelShader) {
        DWORD i = g_xd3d.pixelShader >> 1;
        if (i < g_xd3d.pixelShaders.size() && g_xd3d.pixelShaders[i].live)
            combiner = &g_xd3d.pixelShaders[i];
    }
    for (int st = 0; st < 4; st++) {
        pc.texScale[st][0] = pc.texScale[st][1] = 1.0f;
        bool cube = false;
        gfx::Texture t = 0;
        D3DBaseTexture *xt = g_xd3d.textures[st];
        if (xt)
            t = XTextureFor(xt, g_xd3d.palettes[st], &cube);
        dc.textures[st] = t;
        XFFStageKey &k = pk.stages[st];
        k.texType = t ? (cube ? 2 : 1) : 0;
        if (t && !cube && XIsLinear(XFormatOf(xt))) {
            k.linear = 1;
            pc.texScale[st][0] = 1.0f / XWidthOf(xt);
            pc.texScale[st][1] = 1.0f / XHeightOf(xt);
        }
        gfx::SamplerState &ss = dc.samplers[st];
        DWORD mag = TSS(st, TSS_MAGFILTER), min = TSS(st, TSS_MINFILTER), mip = TSS(st, TSS_MIPFILTER);
        ss.magFilter = mag >= 2 ? gfx::FILTER_LINEAR : gfx::FILTER_POINT;
        ss.minFilter = min >= 2 ? gfx::FILTER_LINEAR : gfx::FILTER_POINT;
        ss.mipFilter = mip >= 2 ? gfx::FILTER_LINEAR : gfx::FILTER_POINT;
        ss.mipEnable = mip != 0;
        static const gfx::Address kAddr[6] = {gfx::ADDR_WRAP, gfx::ADDR_WRAP, gfx::ADDR_MIRROR, gfx::ADDR_CLAMP,
                                              gfx::ADDR_BORDER, gfx::ADDR_CLAMP};
        DWORD au = TSS(st, TSS_ADDRESSU), av = TSS(st, TSS_ADDRESSV), aw = TSS(st, TSS_ADDRESSW);
        ss.u = kAddr[au < 6 ? au : 0];
        ss.v = kAddr[av < 6 ? av : 0];
        ss.w = kAddr[aw < 6 ? aw : 0];
        ss.maxAnisotropy = (min == 3 || mag == 3) ? (uint8_t)TSS(st, TSS_MAXANISOTROPY) : 0;
        // the PC setting (pc-port.md "Graphics settings"): the world's own textures only, i.e. swizzled 2D textures
        // with a mip chain, sampled with linear minification and mipmapping in a 3D draw. Render-target reads
        // (linear), cubes, point-sampled and unmipmapped textures (fonts, the HUD, menus) and the 2D (XYZRHW vertices,
        // the 2D library's program) keep the game's state
        if (t && !cube && !k.linear && ss.mipEnable && ss.minFilter == gfx::FILTER_LINEAR && XLevelsOf(xt) > 1 &&
            anisoSetting > ss.maxAnisotropy && !draw2D)
            ss.maxAnisotropy = (uint8_t)anisoSetting;
        ss.borderColor = TSS(st, TSS_BORDERCOLOR);
        float bias;
        DWORD b = TSS(st, TSS_MIPMAPLODBIAS);
        memcpy(&bias, &b, 4);
        ss.lodBias = bias == bias && bias > -16.0f && bias < 16.0f ? bias : 0.0f;
        k.colorOp = (uint8_t)TSS(st, TSS_COLOROP);
        k.colorArg0 = (uint8_t)TSS(st, TSS_COLORARG0);
        k.colorArg1 = (uint8_t)TSS(st, TSS_COLORARG1);
        k.colorArg2 = (uint8_t)TSS(st, TSS_COLORARG2);
        k.alphaOp = (uint8_t)TSS(st, TSS_ALPHAOP);
        k.alphaArg0 = (uint8_t)TSS(st, TSS_ALPHAARG0);
        k.alphaArg1 = (uint8_t)TSS(st, TSS_ALPHAARG1);
        k.alphaArg2 = (uint8_t)TSS(st, TSS_ALPHAARG2);
        k.resultArg = (uint8_t)TSS(st, TSS_RESULTARG);
        k.projected = (TSS(st, TSS_TEXTURETRANSFORMFLAGS) & 0x100) != 0;
        k.alphaKill = TSS(st, TSS_ALPHAKILL) == 4;
    }
    pk.alphaFunc = RS(RS_ALPHATESTENABLE) ? (uint8_t)(Cmp(RS(RS_ALPHAFUNC)) + 1) : 0;
    pk.skipDisabled = s_spriteDraw;
    pk.specular = RS(RS_SPECULARENABLE) != 0;
    // shaders
    if (XVertexShader *vs = CurrentProgram()) {
        ps.vs = XVertexProgramShader(*vs);
    } else {
        XFFVertexKey vk;
        memset(&vk, 0, sizeof vk);
        vk.fvf = g_xd3d.vertexShader;
        for (int st = 0; st < 4; st++) {
            DWORD tci = TSS(st, TSS_TEXCOORDINDEX), ttf = TSS(st, TSS_TEXTURETRANSFORMFLAGS);
            vk.texIndex[st] = (uint8_t)(tci & 0xFF);
            vk.texGen[st] = (uint8_t)((tci >> 16) & 7);
            vk.texTransform[st] = (uint8_t)((ttf & 7) | ((ttf & 0x100) ? 0x80 : 0));
        }
        // fixed-function fog: the eye-space depth (or distance with D3DRS_RANGEFOGENABLE) for the table fog equation
        if (RS(RS_FOGENABLE) && (RS(RS_FOGTABLEMODE) & 3))
            vk.fog = RS(RS_RANGEFOGENABLE) ? 2 : 1;
        ps.vs = XFFVertexShader(vk);
    }
    if (combiner) {
        XCombinerKey ck;
        memset(&ck, 0, sizeof ck);
        ck.def = combiner->def;
        for (int st = 0; st < 4; st++) {
            ck.texType[st] = pk.stages[st].texType;
            ck.linear[st] = pk.stages[st].linear;
            // signed texels: V8U8 (biased by texcache.cpp) and the D3DTSS_COLORSIGN channels (A 0x1000_0000,
            // R 0x2000_0000, G 0x4000_0000, B 0x8000_0000)
            DWORD sign = TSS(st, TSS_COLORSIGN);
            ck.signedTex[st] = (uint8_t)(((sign >> 29) & 1) | (((sign >> 30) & 1) << 1) | (((sign >> 31) & 1) << 2) |
                                         (((sign >> 28) & 1) << 3));
            if (g_xd3d.textures[st] && pk.stages[st].texType && XFormatOf(g_xd3d.textures[st]) == XF_V8U8)
                ck.signedTex[st] |= 0x10;
            for (int k = 0; k < 4; k++) {
                DWORD v = TSS(st, TSS_BUMPENVMAT00 + k);
                float f;
                memcpy(&f, &v, 4);
                // stored order 00, 01, 11, 10 -> constants 00, 01, 10, 11
                static const int kSlot[4] = {0, 1, 3, 2};
                pc.bumpEnv[st][kSlot[k]] = f == f ? f : 0.0f;
            }
            DWORD ls = TSS(st, TSS_BUMPENVLSCALE), lo = TSS(st, TSS_BUMPENVLOFFSET);
            memcpy(&pc.bumpLum[st][0], &ls, 4);
            memcpy(&pc.bumpLum[st][1], &lo, 4);
        }
        ck.alphaFunc = pk.alphaFunc;
        ps.ps = XCombinerPixelShader(ck);
        // stage constants: the definition's, unless SetPixelShaderConstant set the register a stage maps to
        // (PSC0Mapping / PSC1Mapping: a nibble per stage, 0xF = none)
        const D3DPIXELSHADERDEF &d = combiner->def;
        for (int st = 0; st < 8; st++) {
            DWORD m0 = (d.PSC0Mapping >> (4 * st)) & 0xF, m1 = (d.PSC1Mapping >> (4 * st)) & 0xF;
            if (m0 < 8 && g_xd3d.psConstantSet & (1u << m0))
                memcpy(pc.c0[st], g_xd3d.psConstants[m0], 16);
            else
                ColorToFloat(d.PSConstant0[st], pc.c0[st]);
            if (m1 < 8 && g_xd3d.psConstantSet & (1u << m1))
                memcpy(pc.c1[st], g_xd3d.psConstants[m1], 16);
            else
                ColorToFloat(d.PSConstant1[st], pc.c1[st]);
        }
        ColorToFloat(d.PSFinalCombinerConstant0, pc.fc0);
        ColorToFloat(d.PSFinalCombinerConstant1, pc.fc1);
        DWORD fm0 = d.PSFinalCombinerConstants & 0xF, fm1 = (d.PSFinalCombinerConstants >> 4) & 0xF;
        if (fm0 < 8 && g_xd3d.psConstantSet & (1u << fm0))
            memcpy(pc.fc0, g_xd3d.psConstants[fm0], 16);
        if (fm1 < 8 && g_xd3d.psConstantSet & (1u << fm1))
            memcpy(pc.fc1, g_xd3d.psConstants[fm1], 16);
    } else {
        ps.ps = XFFPixelShader(pk);
    }
    (void)program;
    if (!ps.vs || !ps.ps) {
        static int s_noShader;
        if (s_noShader++ < 5)
            fprintf(stderr, "deburn3: xd3d: draw dropped: no %s shader (vs 0x%lX ps 0x%lX)\n", ps.vs ? "pixel" : "vertex",
                    (unsigned long)g_xd3d.vertexShader, (unsigned long)g_xd3d.pixelShader);
        return;
    }

    // fixed-function and blend state
    ps.blendEnable = RS(RS_ALPHABLENDENABLE) != 0;
    ps.srcBlend = Blend(RS(RS_SRCBLEND));
    ps.dstBlend = Blend(RS(RS_DESTBLEND));
    ps.blendOp = BlendOpOf(RS(RS_BLENDOP));
    DWORD cw = RS(RS_COLORWRITEENABLE);
    ps.colorWriteMask = (uint8_t)(((cw >> 16) & 1) | (((cw >> 8) & 1) << 1) | ((cw & 1) << 2) | (((cw >> 24) & 1) << 3));
    bool zOn = RS(RS_ZENABLE) != 0 && depth;
    ps.depthTest = zOn;
    ps.depthWrite = zOn && RS(RS_ZWRITEENABLE);
    ps.depthFunc = zOn ? Cmp(RS(RS_ZFUNC)) : gfx::CMP_ALWAYS;
    ps.stencilEnable = RS(RS_STENCILENABLE) != 0 && depth;
    if (ps.stencilEnable) {
        ps.stencilFunc = Cmp(RS(RS_STENCILFUNC));
        ps.stencilFail = StencilOpOf(RS(RS_STENCILFAIL));
        ps.stencilDepthFail = StencilOpOf(RS(RS_STENCILZFAIL));
        ps.stencilPass = StencilOpOf(RS(RS_STENCILPASS));
        ps.stencilReadMask = (uint8_t)RS(RS_STENCILMASK);
        ps.stencilWriteMask = (uint8_t)RS(RS_STENCILWRITEMASK);
        dc.stencilRef = (uint8_t)RS(RS_STENCILREF);
    }
    DWORD cull = RS(RS_CULLMODE);
    ps.cull = cull == 0x900 ? gfx::CULL_CW : cull == 0x901 ? gfx::CULL_CCW : gfx::CULL_NONE;
    // $B3_HILITEVS=<handle>[z|p] (hex): draws with that vertex shader handle without depth test, blending or culling
    // (z: without depth test only; p: unchanged) and, in B3_DRAWLOG frames, their first 8 stream-0 vertices through
    // c[0x70..0x73] as clip coordinates (`*p`: for every vertex-program draw). Finds where a draw lands.
    static DWORD s_hilite = getenv("B3_HILITEVS") ? strtoul(getenv("B3_HILITEVS"), NULL, 16) : 0xFFFFFFFF;
    static int s_reportAll = getenv("B3_HILITEVS") && getenv("B3_HILITEVS")[0] == '*';   // "*p": report every draw
    if ((g_xd3d.vertexShader == s_hilite || (s_reportAll && CurrentProgram())) && LogThisFrame() &&
        dc.streams[0].data && ps.streamStride[0] >= 12) {
        // the first vertices through c[0x70..0x73] (object -> clip) as screen x, y and z/w
        const float *c58 = g_xd3d.vsConstants[58], *c59 = g_xd3d.vsConstants[59];
        fprintf(stderr, "    c58 %g %g %g %g c59 %g %g %g %g viewport z %g..%g\n", c58[0], c58[1], c58[2], c58[3], c59[0],
                c59[1], c59[2], c59[3], g_xd3d.viewport.MinZ, g_xd3d.viewport.MaxZ);
        for (uint32_t v = 0; v < count && v < 8; v++) {
            float p[3];
            memcpy(p, (const uint8_t *)dc.streams[0].data + (size_t)v * ps.streamStride[0], 12);
            float q[4];
            for (int r = 0; r < 4; r++) {
                const float *cr = g_xd3d.vsConstants[0x70 + r];
                q[r] = cr[0] * p[0] + cr[1] * p[1] + cr[2] * p[2] + cr[3];
            }
            fprintf(stderr, "    v%u (%.3f %.3f %.3f) -> clip (%.2f %.2f %.4f %.3f)\n", v, p[0], p[1], p[2], q[0], q[1],
                    q[2], q[3]);
        }
    }
    static int s_printOnly = getenv("B3_HILITEVS") && strchr(getenv("B3_HILITEVS"), 'p');   // "<h>p": only the report
    if (g_xd3d.vertexShader == s_hilite && !s_printOnly) {
        static int s_depthOnly = getenv("B3_HILITEVS") && strchr(getenv("B3_HILITEVS"), 'z');   // "<h>z": depth only
        ps.depthTest = ps.depthWrite = false;
        ps.depthFunc = gfx::CMP_ALWAYS;
        if (!s_depthOnly) {
            ps.blendEnable = false;
            ps.cull = gfx::CULL_NONE;
        }
    }
    ColorToFloat(RS(RS_BLENDCOLOR), dc.blendConstant);

    // constants
    static XVSConstants vc;
    memcpy(vc.c, g_xd3d.vsConstants, sizeof vc.c);
    float rtW, rtH;
    TargetSize(&rtW, &rtH);
    const D3DVIEWPORT8 &vp = g_xd3d.viewport;
    vc.xd[0][0] = 2.0f / rtW;
    vc.xd[0][1] = 2.0f / rtH;
    vc.xd[0][2] = 1.0f / XDepthScale();
    vc.xd[0][3] = 0.0f;
    D3DMATRIX wv, wvp;
    MatMul(g_xd3d.transforms[D3DTS_WORLD], g_xd3d.transforms[D3DTS_VIEW], wv);
    MatMul(wv, g_xd3d.transforms[D3DTS_PROJECTION], wvp);
    memcpy(vc.xd[1], wvp.m, sizeof wvp.m);
    memcpy(vc.xd[7], wv.m, sizeof wv.m);
    for (int t = 0; t < 4; t++)   // D3DTS_TEXTURE0..3 = 2..5
        memcpy(vc.xd[12 + 4 * t], g_xd3d.transforms[2 + t].m, sizeof(D3DMATRIX));
    vc.xd[5][0] = vp.Width / rtW;
    vc.xd[5][1] = vp.Height / rtH;
    vc.xd[5][2] = (2.0f * vp.X + vp.Width) / rtW - 1.0f;
    vc.xd[5][3] = (2.0f * vp.Y + vp.Height) / rtH - 1.0f;
    vc.xd[6][0] = vp.MinZ;
    vc.xd[6][1] = vp.MaxZ - vp.MinZ;
    dc.vsConstants = &vc;
    dc.vsConstantBytes = sizeof vc;
    ColorToFloat(RS(RS_TEXTUREFACTOR), pc.tfactor);
    pc.alphaRef[0] = (float)(RS(RS_ALPHAREF) & 0xFF);
    ColorToFloat(RS(RS_FOGCOLOR), pc.fog);
    // fog equation for FogFactor (shadergen.cpp kPSConstants): mode (0 = off), start, end, density
    pc.pad[0] = RS(RS_FOGENABLE) ? (float)(RS(RS_FOGTABLEMODE) & 3) : 0.0f;
    memcpy(&pc.pad[1], &D3D__RenderState[RS_FOGSTART], 4);
    memcpy(&pc.pad[2], &D3D__RenderState[RS_FOGEND], 4);
    memcpy(&pc.pad[3], &D3D__RenderState[RS_FOGDENSITY], 4);
    dc.psConstants = &pc;
    dc.psConstantBytes = sizeof pc;
    dc.constantAttributes = &g_xd3d.vertexData[0][0];

    // scissor: the viewport, cut by SetScissors
    int32_t x0 = (int32_t)vp.X, y0 = (int32_t)vp.Y, x1 = x0 + (int32_t)vp.Width, y1 = y0 + (int32_t)vp.Height;
    if (g_xd3d.scissorOn) {
        const D3DRECT &r = g_xd3d.scissor;
        if (r.x1 > x0) x0 = r.x1;
        if (r.y1 > y0) y0 = r.y1;
        if (r.x2 < x1) x1 = r.x2;
        if (r.y2 < y1) y1 = r.y2;
    }
    dc.scissor = {x0, y0, x1 - x0, y1 - y0};
    Hud43(dc, prim, count, indices);

    uint32_t n = count;
    gfx::Topology topo;
    const uint16_t *idx = Topology(prim, indices, n, topo);
    ps.topology = topo;
    dc.indices = idx;
    dc.vertexCount = n;
    dc.baseVertex = idx ? baseVertex : 0;
    static int s_spriteLogs = getenv("B3_SHADERLOG") ? 6 : 0;   // the first point-sprite draws, whatever the frame
    if (LogThisFrame() || (s_spriteDraw && s_spriteLogs > 0 && s_spriteLogs--)) {
        fprintf(stderr, "  draw %lu: %s %u%s vs 0x%lX ps 0x%lX blend %d %lX/%lX z %d/%d cull %lX tex",
                (unsigned long)s_draws, PrimName(prim), (unsigned)count, indices ? " indexed" : "",
                (unsigned long)g_xd3d.vertexShader, (unsigned long)g_xd3d.pixelShader, ps.blendEnable,
                (unsigned long)RS(RS_SRCBLEND), (unsigned long)RS(RS_DESTBLEND), ps.depthTest, ps.depthWrite,
                (unsigned long)cull);
        for (int st = 0; st < 4; st++) {
            D3DBaseTexture *t = g_xd3d.textures[st];
            if (t && (pk.stages[st].colorOp > 1 || g_xd3d.pixelShader))
                fprintf(stderr, " [%d: %lux%lu f%02lX op %u/%u @%08lX a%lu%lu]", st, (unsigned long)XWidthOf(t),
                        (unsigned long)XHeightOf(t), (unsigned long)XFormatOf(t), pk.stages[st].colorOp,
                        pk.stages[st].alphaOp, (unsigned long)t->Data, (unsigned long)TSS(st, TSS_ADDRESSU),
                        (unsigned long)TSS(st, TSS_ADDRESSV));
        }
        if (RS(RS_BLENDOP) != 0x8006)   // not D3DBLENDOP_ADD
            fprintf(stderr, " bop %lX", (unsigned long)RS(RS_BLENDOP));
        fprintf(stderr, " wrap %lX/%lX", (unsigned long)RS(98), (unsigned long)RS(99));
        fprintf(stderr, " fog %lu/%lu", (unsigned long)RS(RS_FOGENABLE), (unsigned long)RS(RS_FOGTABLEMODE));
        if (!combiner)
            fprintf(stderr, " args0 %lX,%lX/%lX,%lX tf %08lX", (unsigned long)TSS(0, TSS_COLORARG1),
                    (unsigned long)TSS(0, TSS_COLORARG2), (unsigned long)TSS(0, TSS_ALPHAARG1),
                    (unsigned long)TSS(0, TSS_ALPHAARG2), (unsigned long)RS(RS_TEXTUREFACTOR));
        for (int r = 0; r < 16; r++)   // the first colour attribute's first vertex
            if (ps.attributes[r].format == gfx::VF_BGRA8_UNORM && ps.attributes[r].stream == 0 &&
                dc.streams[0].data && dc.streams[0].bytes >= ps.attributes[r].offset + 4u) {
                fprintf(stderr, " v%d[0] %08lX", r,
                        (unsigned long)*(const DWORD *)((const uint8_t *)dc.streams[0].data + ps.attributes[r].offset));
                break;
            }
        if (combiner)   // the first stage's c0 as the draw sees it, the alpha test and the depth function
            fprintf(stderr, " c0 %.3g,%.3g,%.3g,%.3g atest %lu/%lu zf %lX", pc.c0[0][0], pc.c0[0][1], pc.c0[0][2],
                    pc.c0[0][3], (unsigned long)RS(RS_ALPHATESTENABLE), (unsigned long)(RS(RS_ALPHAREF) & 0xFF),
                    (unsigned long)RS(RS_ZFUNC));
        if (!CurrentProgram())
            fprintf(stderr, " ff light %lu tci %lX/%lX ttf %lX/%lX", (unsigned long)RS(102),
                    (unsigned long)TSS(0, TSS_TEXCOORDINDEX), (unsigned long)TSS(1, TSS_TEXCOORDINDEX),
                    (unsigned long)TSS(0, TSS_TEXTURETRANSFORMFLAGS), (unsigned long)TSS(1, TSS_TEXTURETRANSFORMFLAGS));
        fprintf(stderr, " gfx %u/%u cw %X st %d/%d sc %d,%d %dx%d", (unsigned)ps.vs, (unsigned)ps.ps,
                ps.colorWriteMask, ps.stencilEnable, ps.stencilEnable ? (int)ps.stencilFunc : 0, dc.scissor.x,
                dc.scissor.y, dc.scissor.w, dc.scissor.h);
        fprintf(stderr, " rt %lux%lu@%08lX z@%08lX%s\n", (unsigned long)rtW, (unsigned long)rtH,
                (unsigned long)(g_xd3d.renderTarget ? g_xd3d.renderTarget->Data : 0),
                (unsigned long)(g_xd3d.depthStencil ? g_xd3d.depthStencil->Data : 0), s_hudNote);
    }
    s_draws++;
    s_vertices += count;
    // $B3_SKIPVS=<handle>[,<handle>..]: drop draws with these vertex shader handles (debugging what draws what)
    static DWORD s_skip[8], s_numSkip = 0xFFFFFFFF;
    if (s_numSkip == 0xFFFFFFFF) {
        s_numSkip = 0;
        for (const char *p = getenv("B3_SKIPVS"); p && *p && s_numSkip < 8;) {
            s_skip[s_numSkip++] = strtoul(p, (char **)&p, 16);
            while (*p == ',')
                p++;
        }
    }
    for (DWORD i = 0; i < s_numSkip; i++)
        if (g_xd3d.vertexShader == s_skip[i])
            return;
    // $B3_SKIPTEX=<data>[,<data>..]: drop draws whose stage-0 texture has that Data address
    static DWORD s_skipTex[8], s_numSkipTex = 0xFFFFFFFF;
    if (s_numSkipTex == 0xFFFFFFFF) {
        s_numSkipTex = 0;
        for (const char *p = getenv("B3_SKIPTEX"); p && *p && s_numSkipTex < 8;) {
            s_skipTex[s_numSkipTex++] = strtoul(p, (char **)&p, 16);
            while (*p == ',')
                p++;
        }
    }
    for (DWORD i = 0; i < s_numSkipTex; i++)
        if (g_xd3d.textures[0] && g_xd3d.textures[0]->Data == s_skipTex[i])
            return;
    // $B3_TRACETEX=<data>: for the first 4 draws with that stage-0 texture, print the caller chain (EBP frames,
    // exe-relative like the crash report; build/agent_port6/mapaddr.py names them)
    static const char *s_traceEnv = getenv("B3_TRACETEX");
    static int s_traced;
    if (s_traceEnv && s_traced < 4 && g_xd3d.textures[0] && g_xd3d.textures[0]->Data == strtoul(s_traceEnv, NULL, 16)) {
        s_traced++;
        fprintf(stderr, "deburn3: xd3d: frame %lu draw with texture %s, colour args %lu/%lu, callers (exe+):",
                (unsigned long)g_xd3d.frame, s_traceEnv, (unsigned long)TSS(0, TSS_COLOROP),
                (unsigned long)TSS(0, TSS_COLORARG1));
        void **fp = (void **)_AddressOfReturnAddress() - 1;
        size_t base = (size_t)GetModuleHandleA(NULL);
        for (int k = 0; k < 12 && fp; k++) {
            void *ret = fp[1];
            fprintf(stderr, " %lX", (unsigned long)((size_t)ret - base));
            void **next = (void **)fp[0];
            if (next <= fp || (size_t)next - (size_t)fp > 0x100000)
                break;
            fp = next;
        }
        fprintf(stderr, "\n");
    }
    // $B3_STOPAFTER=<handle>: drop every draw of a frame after the first one with this vertex shader handle
    static const char *s_stopEnv = getenv("B3_STOPAFTER");
    static DWORD s_stopFrame = 0xFFFFFFFF;
    if (s_stopEnv) {
        if (s_stopFrame == g_xd3d.frame)
            return;
        if (g_xd3d.vertexShader == strtoul(s_stopEnv, NULL, 16))
            s_stopFrame = g_xd3d.frame;
    }
    if (n)
        gfx::Draw(dc);
}

// Vertices used by a non-indexed primitive of `count` (the whole list).
void StreamsFromBuffers(gfx::DrawCall &dc, uint32_t streams, uint32_t first, uint32_t vertices)
{
    for (int s = 0; s < 16; s++) {
        if (!(streams & (1u << s)))
            continue;
        D3DVertexBuffer *vb = g_xd3d.streams[s];
        uint32_t stride = dc.state.streamStride[s];
        if (!vb || !vb->Data) {   // stream missing: the backend reads zeros
            dc.streams[s].data = NULL;
            dc.streams[s].bytes = vertices * stride;
            continue;
        }
        const uint8_t *base = (vb->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_PUSHBUFFER
                                  ? (const uint8_t *)(size_t)vb->Data
                                  : XMem(vb->Data);
        dc.streams[s].data = base + (size_t)first * stride;
        dc.streams[s].bytes = vertices * stride;
    }
}

// ---- immediate mode ----
struct Immediate {
    bool active;
    DWORD prim;
    uint32_t mask;
    std::vector<float> verts;   // 64 floats per vertex
};
Immediate s_imm;

void ImmSet(INT reg, float a, float b, float c, float d)
{
    if (reg < 0 || reg >= 16)
        return;
    float *v = g_xd3d.vertexData[reg];
    v[0] = a; v[1] = b; v[2] = c; v[3] = d;
    if (!s_imm.active)
        return;
    s_imm.mask |= 1u << reg;
    if (reg == 0)   // writing the position emits the vertex
        s_imm.verts.insert(s_imm.verts.end(), &g_xd3d.vertexData[0][0], &g_xd3d.vertexData[0][0] + 64);
}

} // namespace

// $B3_SPRITETEST=1: at every Swap, draw a row of 16-pixel point sprites (magenta to yellow, identity transforms,
// no texture) into the back buffer through the same path as the game's sparks: checks the expansion without waiting
// for a crash. Saves and restores the state it touches.
void XSpriteSelfTest()
{
    static int s_on = getenv("B3_SPRITETEST") ? atoi(getenv("B3_SPRITETEST")) : 0;
    if (!s_on)
        return;
    D3DSurface *savedRT = g_xd3d.renderTarget, *savedZ = g_xd3d.depthStencil;
    D3DVIEWPORT8 savedVP = g_xd3d.viewport;
    D3DMATRIX savedM[3] = {g_xd3d.transforms[D3DTS_WORLD], g_xd3d.transforms[D3DTS_VIEW],
                           g_xd3d.transforms[D3DTS_PROJECTION]};
    DWORD savedVS = g_xd3d.vertexShader, savedPS = g_xd3d.pixelShader;
    D3DBaseTexture *savedTex[4];
    memcpy(savedTex, g_xd3d.textures, sizeof savedTex);
    static const int kRS[] = {D3DRS_POINTSPRITEENABLE, D3DRS_POINTSCALEENABLE, D3DRS_POINTSIZE, D3DRS_POINTSIZE_MIN,
                              D3DRS_POINTSIZE_MAX, RS_ZENABLE, RS_ALPHABLENDENABLE, RS_ALPHATESTENABLE, RS_FOGENABLE,
                              RS_CULLMODE, RS_STENCILENABLE, RS_COLORWRITEENABLE};
    DWORD savedRS[sizeof kRS / sizeof kRS[0]];
    for (size_t i = 0; i < sizeof kRS / sizeof kRS[0]; i++)
        savedRS[i] = D3D__RenderState[kRS[i]];
    DWORD savedTSS[4][2];
    for (int st = 0; st < 4; st++) {
        savedTSS[st][0] = TSS(st, TSS_COLOROP);
        savedTSS[st][1] = TSS(st, TSS_ALPHAOP);
    }

    g_xd3d.renderTarget = &g_xd3d.backBuffer;
    g_xd3d.depthStencil = NULL;
    g_xd3d.viewport.X = g_xd3d.viewport.Y = 0;
    g_xd3d.viewport.Width = XWidthOf(&g_xd3d.backBuffer);
    g_xd3d.viewport.Height = XHeightOf(&g_xd3d.backBuffer);
    g_xd3d.viewport.MinZ = 0.0f;
    g_xd3d.viewport.MaxZ = 1.0f;
    for (int i = 0; i < 3; i++) {
        D3DMATRIX &m = g_xd3d.transforms[i == 0 ? D3DTS_WORLD : i == 1 ? D3DTS_VIEW : D3DTS_PROJECTION];
        memset(&m, 0, sizeof m);
        m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f;
    }
    g_xd3d.vertexShader = 0x002 | 0x040;   // XYZ | DIFFUSE
    g_xd3d.pixelShader = 0;
    memset(g_xd3d.textures, 0, sizeof g_xd3d.textures);
    float sizePx = 16.0f, maxPx = 64.0f;
    D3D__RenderState[D3DRS_POINTSPRITEENABLE] = 1;
    D3D__RenderState[D3DRS_POINTSCALEENABLE] = 0;
    memcpy(&D3D__RenderState[D3DRS_POINTSIZE], &sizePx, 4);
    D3D__RenderState[D3DRS_POINTSIZE_MIN] = 0;
    memcpy(&D3D__RenderState[D3DRS_POINTSIZE_MAX], &maxPx, 4);
    D3D__RenderState[RS_ZENABLE] = 0;
    D3D__RenderState[RS_ALPHABLENDENABLE] = 0;
    D3D__RenderState[RS_ALPHATESTENABLE] = 0;
    D3D__RenderState[RS_FOGENABLE] = 0;
    D3D__RenderState[RS_CULLMODE] = 0x900;   // D3DCULL_CW, as the sparks draw: sprites must ignore it
    D3D__RenderState[RS_STENCILENABLE] = 0;
    D3D__RenderState[RS_COLORWRITEENABLE] = 0x01010101;
    // the sparks' stage set-up: stages 0-2 off, stage 3 texture * diffuse (no texture here: white)
    for (int st = 0; st < 3; st++)
        D3D__TextureState[st][TSS_COLOROP] = D3D__TextureState[st][TSS_ALPHAOP] = 1;
    D3D__TextureState[3][TSS_COLOROP] = D3D__TextureState[3][TSS_ALPHAOP] = 4;
    struct V {
        float x, y, z;
        DWORD c;
    } v[8];
    for (int i = 0; i < 8; i++) {
        v[i].x = -0.7f + 0.2f * i;
        v[i].y = 0.8f;
        v[i].z = 0.5f;
        v[i].c = 0xFF000000u | 0xFF0000u | (DWORD)(i * 36) << 8 | (DWORD)(255 - i * 36);
    }
    D3DDevice_DrawVerticesUP((D3DPRIMITIVETYPE)1, 8, v, sizeof(V));

    g_xd3d.renderTarget = savedRT;
    g_xd3d.depthStencil = savedZ;
    g_xd3d.viewport = savedVP;
    g_xd3d.transforms[D3DTS_WORLD] = savedM[0];
    g_xd3d.transforms[D3DTS_VIEW] = savedM[1];
    g_xd3d.transforms[D3DTS_PROJECTION] = savedM[2];
    g_xd3d.vertexShader = savedVS;
    g_xd3d.pixelShader = savedPS;
    memcpy(g_xd3d.textures, savedTex, sizeof savedTex);
    for (size_t i = 0; i < sizeof kRS / sizeof kRS[0]; i++)
        D3D__RenderState[kRS[i]] = savedRS[i];
    for (int st = 0; st < 4; st++) {
        D3D__TextureState[st][TSS_COLOROP] = savedTSS[st][0];
        D3D__TextureState[st][TSS_ALPHAOP] = savedTSS[st][1];
    }
}

void XDrawStats(DWORD *draws, unsigned long long *vertices)
{
    *draws = s_draws;
    *vertices = s_vertices;
}

bool XDrawLogFrame()
{
    return LogThisFrame();
}

extern "C" void WINAPI D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE prim, UINT count, CONST void *data, UINT stride)
{
    if (!count || !data)
        return;
    gfx::DrawCall dc;
    memset(&dc, 0, sizeof dc);
    BuildLayout(dc.state, 0, stride);
    dc.streams[0].data = data;
    dc.streams[0].bytes = count * stride;
    Submit(dc, prim, count, NULL, 0);
}

extern "C" void WINAPI D3DDevice_DrawVertices(D3DPRIMITIVETYPE prim, UINT start, UINT count)
{
    if (!count)
        return;
    gfx::DrawCall dc;
    memset(&dc, 0, sizeof dc);
    uint32_t streams = BuildLayout(dc.state, 0, 0);
    StreamsFromBuffers(dc, streams, start, count);
    Submit(dc, prim, count, NULL, 0);
}

extern "C" void WINAPI D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE prim, UINT count, CONST WORD *indices)
{
    if (!count || !indices)
        return;
    uint16_t lo = 0xFFFF, hi = 0;
    for (UINT i = 0; i < count; i++) {
        if (indices[i] < lo) lo = indices[i];
        if (indices[i] > hi) hi = indices[i];
    }
    gfx::DrawCall dc;
    memset(&dc, 0, sizeof dc);
    uint32_t streams = BuildLayout(dc.state, 0, 0);
    StreamsFromBuffers(dc, streams, lo, (uint32_t)(hi - lo) + 1);
    Submit(dc, prim, count, (const uint16_t *)indices, -(int32_t)lo);
}

extern "C" void WINAPI D3DDevice_Begin(D3DPRIMITIVETYPE prim)
{
    s_imm.active = true;
    s_imm.prim = prim;
    s_imm.mask = 0;
    s_imm.verts.clear();
}
extern "C" void WINAPI D3DDevice_End()
{
    if (!s_imm.active)
        return;
    s_imm.active = false;
    uint32_t n = (uint32_t)(s_imm.verts.size() / 64);
    if (!n)
        return;
    gfx::DrawCall dc;
    memset(&dc, 0, sizeof dc);
    BuildLayout(dc.state, s_imm.mask | 1, 0);
    dc.streams[0].data = s_imm.verts.data();
    dc.streams[0].bytes = n * 256;
    Submit(dc, s_imm.prim, n, NULL, 0);
}
extern "C" void WINAPI D3DDevice_SetVertexData2f(INT reg, float a, float b) { ImmSet(reg, a, b, 0.0f, 1.0f); }
extern "C" void WINAPI D3DDevice_SetVertexData4f(INT reg, float a, float b, float c, float d) { ImmSet(reg, a, b, c, d); }
extern "C" void WINAPI D3DDevice_SetVertexDataColor(INT reg, D3DCOLOR color)
{
    float f[4];
    ColorToFloat(color, f);
    ImmSet(reg, f[0], f[1], f[2], f[3]);
}

// ---- push buffers (a small interpreter) and visibility tests (not executed) ----
extern "C" DWORD *WINAPI D3DDevice_BeginPush(DWORD count)
{
    if (count > sizeof(g_xd3d.pushBuffer) / 4) {
        fprintf(stderr, "deburn3: xd3d: BeginPush(%u) is larger than the scratch buffer\n", (unsigned)count);
        abort();
    }
    return g_xd3d.pushBuffer;
}
// The NV2A methods the game writes itself are interpreted at EndPush: BEGIN_END (0x17FC: a primitive type opens a
// batch, 0 draws it) and INLINE_ARRAY (0x1818: vertices in the current FVF's layout). That is all of DrawSparkList
// (render/render_020.cpp, the crash sparks: points, xyz + diffuse); other methods are skipped (reported once).
static DWORD FvfStride(DWORD fvf)
{
    DWORD pos = fvf & 0x00E, off = pos == 0x004 ? 16 : pos ? 12 + (pos >= 0x006 ? (pos - 0x004) / 2 * 4 : 0) : 0;
    if (fvf & 0x010) off += 12;
    if (fvf & 0x020) off += 4;
    if (fvf & 0x040) off += 4;
    if (fvf & 0x080) off += 4;
    static const DWORD kCount[4] = {2, 3, 4, 1};
    for (DWORD t = 0; t < ((fvf >> 8) & 0xF) && t < 4; t++)
        off += kCount[(fvf >> (16 + 2 * t)) & 3] * 4;
    return off;
}
extern "C" void WINAPI D3DDevice_EndPush(DWORD *end)
{
    const DWORD *p = g_xd3d.pushBuffer;
    static std::vector<DWORD> s_inline;
    DWORD prim = 0;
    bool open = false;
    while (p < end) {
        DWORD h = *p++;
        DWORD method = h & 0x1FFC, count = (h >> 18) & 0x7FF;
        if ((h & 3) || count == 0)
            break;   // jumps / calls / return: not written by the game
        const DWORD *data = p;
        p += count;
        if (p > end)
            break;
        if (method == 0x17FC) {
            DWORD v = data[count - 1];
            if (v) {
                prim = v;
                open = true;
                s_inline.clear();
            } else if (open) {
                open = false;
                DWORD stride = CurrentProgram() ? g_xd3d.streamStrides[0] : FvfStride(g_xd3d.vertexShader);
                if (stride && s_inline.size() * 4 >= stride)
                    D3DDevice_DrawVerticesUP((D3DPRIMITIVETYPE)prim, (UINT)(s_inline.size() * 4 / stride),
                                             s_inline.data(), (UINT)stride);
            }
        } else if (method == 0x1818) {
            s_inline.insert(s_inline.end(), data, data + count);
        } else {
            static bool s_warned;
            if (!s_warned) {
                s_warned = true;
                fprintf(stderr, "deburn3: xd3d: push-buffer method 0x%04lX skipped\n", (unsigned long)method);
            }
        }
    }
}
// Visibility tests run as backend occlusion queries (gfx::BeginQuery): BeginVisibilityTest opens one on the next
// free backend slot, EndVisibilityTest(index) files it under the game's index, GetVisibilityTestResult(index) gives
// the sample count once the GPU has it (two frames later on Vulkan) and D3DERR_TESTINCOMPLETE (0x88760828), the
// Xbox's "no result yet", until then or without a backend that counts (headless). The sun flare
// (render/render_006.cpp, a 10-entry ring) reads its results that late: before they arrive it draws at full
// strength with depth testing, its own fallback.
// The count is in the game's pixels (agent 43): the backend renders every target at the internal resolution
// (gfx.h RenderScaleX x RenderScaleY, supersampling included), so a test covers scaleX x scaleY times the samples
// the Xbox counted at 640x480, and the flare divides the count by its rectangle's area in the game's pixels
// (FlushFlareA 0x33130). Unscaled, 3440x1440 Fill (x 5.375 x 3) gave g_flareFade ~16 for a visible sun: FlushFlareC
// 0x33740 packs fade x colour and fade x 255 into bytes without a clamp, so the colour and alpha wrapped and jumped
// with every small change of the count (the sun flare flickering, most of all while the boost moves the view).
// $B3_VISRAW=1 (a test aid) gives the backend's raw count.
namespace {
uint32_t s_nextQuerySlot;
int s_openQuerySlot = -1;
std::vector<std::pair<DWORD, uint32_t>> s_queryOfIndex;   // game index -> backend slot (the latest test)
float s_queryScale[gfx::kMaxQueries];                     // per backend slot: samples per game pixel when it ran
}
extern "C" void WINAPI D3DDevice_BeginVisibilityTest()
{
    if (PortInterpHideTrueFrame())
        return;   // no draws in that frame (Submit): the tests keep the last presented frame's queries
    s_openQuerySlot = (int)(s_nextQuerySlot++ % gfx::kMaxQueries);
    s_queryScale[s_openQuerySlot] = gfx::RenderScaleX() * gfx::RenderScaleY();
    gfx::BeginQuery((uint32_t)s_openQuerySlot);
}
extern "C" HRESULT WINAPI D3DDevice_EndVisibilityTest(DWORD index)
{
    if (s_openQuerySlot < 0)
        return S_OK;
    gfx::EndQuery((uint32_t)s_openQuerySlot);
    bool found = false;
    for (auto &q : s_queryOfIndex)
        if (q.first == index) {
            q.second = (uint32_t)s_openQuerySlot;
            found = true;
        }
    if (!found)
        s_queryOfIndex.push_back(std::make_pair(index, (uint32_t)s_openQuerySlot));
    s_openQuerySlot = -1;
    return S_OK;
}
uint32_t PortPresentNumber();   // device.cpp
static HRESULT D3DDevice_GetVisibilityTestResultImpl(DWORD index, UINT *result, ULONGLONG *stamp);
// $B3_VISLOG=<a>-<b> (agent 43): a line per GetVisibilityTestResult in simulation frames a..b: present number, the
// kind of frame (extra / hidden game frame / presented game frame), the game's index, the answer
static void VisLog(DWORD index, HRESULT hr, UINT samples)
{
    static int s_on = -1;
    static unsigned long s_a, s_b;
    if (s_on < 0) {
        const char *e = getenv("B3_VISLOG");
        s_on = e && sscanf(e, "%lu-%lu", &s_a, &s_b) == 2;
    }
    if (!s_on || g_xd3d.frame < s_a || g_xd3d.frame > s_b)
        return;
    // the sun's test rectangle in the game's pixels (FlushFlareA 0x33130: half width g_flareSizeY 0x45D134, half
    // height g_flareAspect 0x45D178 x that)
    float hw = *(const float *)0x45D134, hh = *(const float *)0x45D178 * hw;
    fprintf(stderr, "deburn3: vislog frame %lu present %u %s index %lu %s %u (rect ~%.0f, scale %.3f x %.3f)\n",
            (unsigned long)g_xd3d.frame, PortPresentNumber(),
            PortInterpExtraFrame() ? "extra" : PortInterpHideTrueFrame() ? "hidden" : "shown", (unsigned long)index,
            hr == S_OK ? "ok" : "incomplete", samples, (double)(4.0f * hw * hh), (double)gfx::RenderScaleX(),
            (double)gfx::RenderScaleY());
}
extern "C" HRESULT WINAPI D3DDevice_GetVisibilityTestResult(DWORD index, UINT *result, ULONGLONG *stamp)
{
    HRESULT hr = D3DDevice_GetVisibilityTestResultImpl(index, result, stamp);
    VisLog(index, hr, result ? *result : 0);
    return hr;
}
static HRESULT D3DDevice_GetVisibilityTestResultImpl(DWORD index, UINT *result, ULONGLONG *stamp)
{
    if (result)
        *result = 0;
    if (stamp)
        *stamp = 0;
    for (auto &q : s_queryOfIndex) {
        uint64_t samples;
        if (q.first == index && gfx::QueryResult(q.second, &samples) == 1) {
            static bool s_raw = getenv("B3_VISRAW") != NULL;
            float k = s_queryScale[q.second];
            if (!s_raw && k > 0.0f && k != 1.0f)
                samples = (uint64_t)((double)samples / k + 0.5);
            if (result)
                *result = (UINT)samples;
            static int s_logged;
            if (s_logged < 8 && getenv("B3_SHADERLOG") && g_xd3d.frame > 6000 && (g_xd3d.frame % 50) == 0) {
                s_logged++;
                fprintf(stderr, "deburn3: xd3d: frame %lu: visibility test %lu: %lu samples\n",
                        (unsigned long)g_xd3d.frame, (unsigned long)index, (unsigned long)samples);
            }
            return S_OK;
        }
    }
    return (HRESULT)0x88760828;
}
