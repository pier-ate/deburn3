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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

DWORD s_draws, s_vertices;

// ---- render-state values (the Xbox's, mostly the OpenGL enums) ----
enum {
    RS_ZFUNC = 57, RS_ALPHAFUNC = 58, RS_ALPHABLENDENABLE = 59, RS_ALPHATESTENABLE = 60, RS_ALPHAREF = 61,
    RS_SRCBLEND = 62, RS_DESTBLEND = 63, RS_ZWRITEENABLE = 64, RS_COLORWRITEENABLE = 67, RS_STENCILZFAIL = 68,
    RS_STENCILPASS = 69, RS_STENCILFUNC = 70, RS_STENCILREF = 71, RS_STENCILMASK = 72, RS_STENCILWRITEMASK = 73,
    RS_BLENDOP = 74, RS_BLENDCOLOR = 75, RS_FOGENABLE = 92, RS_FOGTABLEMODE = 93, RS_FOGSTART = 94, RS_FOGEND = 95,
    RS_FOGDENSITY = 96, RS_FOGCOLOR = 138, RS_SPECULARENABLE = 103, RS_ZENABLE = 143,
    RS_STENCILENABLE = 144, RS_STENCILFAIL = 145, RS_CULLMODE = 147, RS_TEXTUREFACTOR = 148,
};
enum {
    TSS_ADDRESSU = 0, TSS_ADDRESSV = 1, TSS_ADDRESSW = 2, TSS_MAGFILTER = 3, TSS_MINFILTER = 4, TSS_MIPFILTER = 5,
    TSS_MIPMAPLODBIAS = 6, TSS_MAXANISOTROPY = 8, TSS_ALPHAKILL = 11, TSS_COLOROP = 12, TSS_COLORARG0 = 13,
    TSS_COLORARG1 = 14, TSS_COLORARG2 = 15, TSS_ALPHAOP = 16, TSS_ALPHAARG0 = 17, TSS_ALPHAARG1 = 18,
    TSS_ALPHAARG2 = 19, TSS_RESULTARG = 20, TSS_TEXTURETRANSFORMFLAGS = 21, TSS_TEXCOORDINDEX = 28,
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

// Fills everything but the vertex data and draws.
void Submit(gfx::DrawCall &dc, DWORD prim, uint32_t count, const uint16_t *indices, int32_t baseVertex)
{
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
    pk.specular = RS(RS_SPECULARENABLE) != 0;
    // shaders
    if (XVertexShader *vs = CurrentProgram()) {
        ps.vs = XVertexProgramShader(*vs);
    } else {
        XFFVertexKey vk;
        memset(&vk, 0, sizeof vk);
        vk.fvf = g_xd3d.vertexShader;
        for (int st = 0; st < 4; st++)
            vk.texIndex[st] = (uint8_t)(TSS(st, TSS_TEXCOORDINDEX) & 0xFF);
        ps.vs = XFFVertexShader(vk);
    }
    if (combiner) {
        XCombinerKey ck;
        memset(&ck, 0, sizeof ck);
        ck.def = combiner->def;
        for (int st = 0; st < 4; st++) {
            ck.texType[st] = pk.stages[st].texType;
            ck.linear[st] = pk.stages[st].linear;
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
    if (!ps.vs || !ps.ps)
        return;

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

    uint32_t n = count;
    gfx::Topology topo;
    const uint16_t *idx = Topology(prim, indices, n, topo);
    ps.topology = topo;
    dc.indices = idx;
    dc.vertexCount = n;
    dc.baseVertex = idx ? baseVertex : 0;
    if (LogThisFrame()) {
        fprintf(stderr, "  draw %lu: %s %u%s vs 0x%lX ps 0x%lX blend %d %lX/%lX z %d/%d cull %lX tex",
                (unsigned long)s_draws, PrimName(prim), (unsigned)count, indices ? " indexed" : "",
                (unsigned long)g_xd3d.vertexShader, (unsigned long)g_xd3d.pixelShader, ps.blendEnable,
                (unsigned long)RS(RS_SRCBLEND), (unsigned long)RS(RS_DESTBLEND), ps.depthTest, ps.depthWrite,
                (unsigned long)cull);
        for (int st = 0; st < 4; st++) {
            D3DBaseTexture *t = g_xd3d.textures[st];
            if (t && (pk.stages[st].colorOp > 1 || g_xd3d.pixelShader))
                fprintf(stderr, " [%d: %lux%lu f%02lX op %u/%u @%08lX]", st, (unsigned long)XWidthOf(t),
                        (unsigned long)XHeightOf(t), (unsigned long)XFormatOf(t), pk.stages[st].colorOp,
                        pk.stages[st].alphaOp, (unsigned long)t->Data);
        }
        fprintf(stderr, " wrap %lX/%lX", (unsigned long)RS(98), (unsigned long)RS(99));
        fprintf(stderr, " gfx %u/%u cw %X st %d/%d sc %d,%d %dx%d", (unsigned)ps.vs, (unsigned)ps.ps,
                ps.colorWriteMask, ps.stencilEnable, ps.stencilEnable ? (int)ps.stencilFunc : 0, dc.scissor.x,
                dc.scissor.y, dc.scissor.w, dc.scissor.h);
        fprintf(stderr, " rt %lux%lu@%08lX z@%08lX\n", (unsigned long)rtW, (unsigned long)rtH,
                (unsigned long)(g_xd3d.renderTarget ? g_xd3d.renderTarget->Data : 0),
                (unsigned long)(g_xd3d.depthStencil ? g_xd3d.depthStencil->Data : 0));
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

void XDrawStats(DWORD *draws, DWORD *vertices)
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
        fprintf(stderr, "b3port: xd3d: BeginPush(%u) is larger than the scratch buffer\n", (unsigned)count);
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
                fprintf(stderr, "b3port: xd3d: push-buffer method 0x%04lX skipped\n", (unsigned long)method);
            }
        }
    }
}
extern "C" void WINAPI D3DDevice_BeginVisibilityTest() {}
extern "C" HRESULT WINAPI D3DDevice_EndVisibilityTest(DWORD) { return S_OK; }
// Visibility tests are not executed: report D3DERR_TESTINCOMPLETE (0x88760828), the Xbox's "no result yet". The sun
// flare (render/render_006.cpp) then draws at full strength with depth testing, its own fallback; a result of 0
// pixels hid it.
extern "C" HRESULT WINAPI D3DDevice_GetVisibilityTestResult(DWORD, UINT *result, ULONGLONG *stamp)
{
    if (result)
        *result = 0;
    if (stamp)
        *stamp = 0;
    return (HRESULT)0x88760828;
}
