// PC port: HLSL for the Xbox's shaders (port/xd3d/xd3d.h), compiled by the backend (port/gfx).
//
// - Vertex programs: NV2A vertex-program microcode (what D3DDevice_CreateVertexShader receives: a header dword
//   0x2078 | count << 16, then 4 dwords per instruction) -> one HLSL statement group per instruction. Fields, by
//   dword (bit, width): ILU op (1: 25,3), MAC op (1: 21,4), constant (1: 13,8), input v (1: 9,4); A neg/swizzle
//   (1: 8 / 0-7), A temp (2: 28,4), A mux (2: 26,2); B neg (2: 25), swizzle (2: 17-24), temp (2: 13,4), mux
//   (2: 11,2); C neg (2: 10), swizzle (2: 2-9), temp (2: 0-1 high, 3: 30-31 low), mux (3: 28,2); MAC temp mask
//   (3: 24,4), temp (3: 20,4), ILU temp mask (3: 16,4), output mask (3: 12,4), output to o (3: 11), output
//   address (3: 3,8), output from ILU (3: 2), relative constant (3: 1), final (3: 0). Mux 1 = temp, 2 = input,
//   3 = constant; masks bit 3 = x .. bit 0 = w; r12 reads the position output; an ILU paired with a MAC op
//   writes r1. Outputs: 0 oPos, 3 oD0, 4 oD1, 5 oFog, 6 oPts, 7 oB0, 8 oB1, 9-12 oT0-3.
//   The program's oPos is in screen space (the XDK assembler's epilogue scales by c[-38] / c[-37]); the shader
//   converts it to Vulkan clip space with the render target's size (xd[0]), undoing the divide by w.
// - Fixed-function vertex processing (an FVF handle): XYZRHW (screen space) or XYZ through world * view *
//   projection and the viewport; no lighting yet.
// - Fixed-function texture stages (pixel shader 0): COLOROP / ALPHAOP with their three arguments, RESULTARG, alpha
//   kill, alpha test, specular add.
// - Register combiners (D3DPIXELSHADERDEF): not translated yet; a texture-0 * diffuse fallback (logged once).
#include "xd3d.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <unordered_map>

// Hands a shader to the backend in the language it compiles (gfx::ShaderLanguage): the HLSL built here, or, for the
// WebGPU backend, the WGSL of the same key (shadergen_wgsl.cpp; `wgsl` is only called then). The HLSL text, and so
// the Vulkan shader cache's hash of it, is unchanged.
template <class WgslFn> static gfx::Shader CreateShaderFor(gfx::ShaderStage stage, const std::string &hlsl, WgslFn wgsl)
{
    if (gfx::ShaderLanguage() == gfx::LANG_WGSL) {
        std::string w = wgsl();
        return gfx::CreateShader(stage, w.c_str());
    }
    return gfx::CreateShader(stage, hlsl.c_str());
}

namespace {

void Add(std::string &s, const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    s += buf;
}

const char *kVOut =
    "struct VOut {\n"
    "    float4 pos : SV_Position;\n"
    "    [[vk::location(0)]] float4 d0 : COLOR0;\n"
    "    [[vk::location(1)]] float4 d1 : COLOR1;\n"
    "    [[vk::location(2)]] float4 t0 : TEXCOORD0;\n"
    "    [[vk::location(3)]] float4 t1 : TEXCOORD1;\n"
    "    [[vk::location(4)]] float4 t2 : TEXCOORD2;\n"
    "    [[vk::location(5)]] float4 t3 : TEXCOORD3;\n"
    "    [[vk::location(6)]] float4 fog : TEXCOORD4;\n"
    "};\n";

const char *kVSConstants =
    "[[vk::binding(0, 0)]] cbuffer VSC : register(b0) { float4 c[192]; float4 xd[28]; };\n";

// pspad = the fog (draw.cpp): x = D3DRS_FOGTABLEMODE (1 exp, 2 exp2, 3 linear) or 0 when D3DRS_FOGENABLE is off,
// y = FOGSTART, z = FOGEND, w = FOGDENSITY. The vertex program's oFog.x is a fog *coordinate* (a distance): the NV2A
// turns it into the factor the combiners see as FOG.a (1 = no fog) with the fixed-function fog equation.
const char *kPSConstants =
    "[[vk::binding(1, 0)]] cbuffer PSC : register(b1) { float4 tfactor; float4 alphaRef; float4 pc0[8];\n"
    "    float4 pc1[8]; float4 fc0; float4 fc1; float4 fogColor; float4 pspad; float4 texScale[4];\n"
    "    float4 bumpEnv[4]; float4 bumpLum[4]; };\n"
    "float FogFactor(float d) {\n"
    "    d = abs(d);\n"
    "    if (pspad.x == 3.0) return saturate((pspad.z - d) / max(pspad.z - pspad.y, 1e-6));\n"
    "    if (pspad.x == 1.0) return saturate(exp(-pspad.w * d));\n"
    "    if (pspad.x == 2.0) return saturate(exp(-(pspad.w * d) * (pspad.w * d)));\n"
    "    return 1.0;\n"
    "}\n";

// screen space (Xbox pixels, depth-buffer units) -> clip space
const char *kScreenToClip =
    "float4 ScreenToClip(float4 p) {\n"
    "    float w = p.w;\n"
    "    if (w == 0.0 || isinf(w) || isnan(w)) w = 1.0;\n"
    "    return float4((p.x * xd[0].x - 1.0) * w, (p.y * xd[0].y - 1.0) * w, p.z * xd[0].z * w, w);\n"
    "}\n";

std::string MaskOf(DWORD m)
{
    std::string s;
    if (m & 8) s += 'x';
    if (m & 4) s += 'y';
    if (m & 2) s += 'z';
    if (m & 1) s += 'w';
    return s;
}

inline DWORD Field(const DWORD *d, int dw, int bit, int len) { return (d[dw] >> bit) & ((1u << len) - 1); }

std::string Operand(DWORD mux, DWORD reg, DWORD v, DWORD cidx, bool rel, DWORD swz, bool neg, DWORD *usedV)
{
    std::string b;
    char buf[64];
    switch (mux) {
    case 1: snprintf(buf, sizeof buf, "r[%u]", (unsigned)reg); break;
    case 2: snprintf(buf, sizeof buf, "v%u", (unsigned)v); *usedV |= 1u << v; break;
    case 3:
        if (rel)
            snprintf(buf, sizeof buf, "c[clamp(a0 + %u, 0, 191)]", (unsigned)cidx);
        else if (cidx < 192)
            snprintf(buf, sizeof buf, "c[%u]", (unsigned)cidx);
        else   // not a constant register (192 of them): reads 0 instead of the port's own constants after c[]
            snprintf(buf, sizeof buf, "float4(0, 0, 0, 0)");
        break;
    default: snprintf(buf, sizeof buf, "float4(0, 0, 0, 0)"); break;
    }
    b = buf;
    static const char kC[] = "xyzw";
    b += '.';
    b += kC[(swz >> 6) & 3];
    b += kC[(swz >> 4) & 3];
    b += kC[(swz >> 2) & 3];
    b += kC[swz & 3];
    if (neg)
        b = "-" + b;
    return b;
}

const char *kInputName[] = {"pos", "weight", "normal", "diffuse", "specular", "fog", "psize", "backdiffuse",
                            "backspecular", "tex0", "tex1", "tex2", "tex3", "v13", "v14", "v15"};

} // namespace

// ---- vertex programs ----
gfx::Shader XVertexProgramShader(XVertexShader &vs)
{
    if (vs.shader || vs.failed)
        return vs.shader;
    std::string body;
    DWORD usedV = 0;
    size_t n = vs.program.size() / 4;
    for (size_t k = 0; k < n; k++) {
        const DWORD *d = &vs.program[k * 4];
        DWORD ilu = Field(d, 1, 25, 3), mac = Field(d, 1, 21, 4), cidx = Field(d, 1, 13, 8), v = Field(d, 1, 9, 4);
        bool rel = Field(d, 3, 1, 1) != 0;
        DWORD amux = Field(d, 2, 26, 2), bmux = Field(d, 2, 11, 2), cmux = Field(d, 3, 28, 2);
        std::string A = Operand(amux, Field(d, 2, 28, 4), v, cidx, rel, Field(d, 1, 0, 8), Field(d, 1, 8, 1), &usedV);
        std::string B = Operand(bmux, Field(d, 2, 13, 4), v, cidx, rel, Field(d, 2, 17, 8), Field(d, 2, 25, 1), &usedV);
        DWORD creg = (Field(d, 2, 0, 2) << 2) | Field(d, 3, 30, 2);
        std::string C = Operand(cmux, creg, v, cidx, rel, Field(d, 2, 2, 8), Field(d, 2, 10, 1), &usedV);
        DWORD macMask = Field(d, 3, 24, 4), outR = Field(d, 3, 20, 4), iluMask = Field(d, 3, 16, 4);
        DWORD oMask = Field(d, 3, 12, 4), toO = Field(d, 3, 11, 1), oAddr = Field(d, 3, 3, 8), oIlu = Field(d, 3, 2, 1);
        Add(body, "    // %u: mac %u ilu %u (%08lX %08lX %08lX)\n    {\n", (unsigned)k, (unsigned)mac, (unsigned)ilu,
            (unsigned long)d[1], (unsigned long)d[2], (unsigned long)d[3]);
        Add(body, "        float4 A = %s, B = %s, C = %s, m = 0, il = 0;\n", A.c_str(), B.c_str(), C.c_str());
        (void)amux; (void)bmux;
        switch (mac) {
        case 0: break;
        case 1: body += "        m = A;\n"; break;
        case 2: body += "        m = A * B;\n"; break;
        case 3: body += "        m = A + C;\n"; break;
        case 4: body += "        m = A * B + C;\n"; break;
        case 5: body += "        m = dot(A.xyz, B.xyz).xxxx;\n"; break;
        case 6: body += "        m = (dot(A.xyz, B.xyz) + B.w).xxxx;\n"; break;
        case 7: body += "        m = dot(A, B).xxxx;\n"; break;
        case 8: body += "        m = float4(1.0, A.y * B.y, A.z, B.w);\n"; break;
        case 9: body += "        m = min(A, B);\n"; break;
        case 10: body += "        m = max(A, B);\n"; break;
        case 11: body += "        m = float4(A < B);\n"; break;
        case 12: body += "        m = float4(A >= B);\n"; break;
        case 13: body += "        a0 = (int)floor(A.x + 0.0001);\n"; break;
        default: Add(body, "        // MAC op %u not known\n", (unsigned)mac); break;
        }
        switch (ilu) {
        case 0: break;
        case 1: body += "        il = C;\n"; break;
        case 2: body += "        il = (1.0 / C.x).xxxx;\n"; break;
        case 3:
            body += "        { float x = 1.0 / C.x; float ax = clamp(abs(x), 5.42101e-20, 1.884467e19);"
                    " il = (x < 0 ? -ax : ax).xxxx; }\n";
            break;
        case 4: body += "        il = (1.0 / sqrt(abs(C.x))).xxxx;\n"; break;
        case 5: body += "        il = float4(exp2(floor(C.x)), C.x - floor(C.x), exp2(C.x), 1.0);\n"; break;
        case 6:
            body += "        { float ax = abs(C.x); if (ax == 0.0) il = float4(-1e38, 1.0, -1e38, 1.0); else {"
                    " float e = floor(log2(ax)); il = float4(e, ax / exp2(e), log2(ax), 1.0); } }\n";
            break;
        case 7:
            body += "        { float p = clamp(C.w, -127.9961, 127.9961);"
                    " il = float4(1.0, max(C.x, 0.0), C.x > 0.0 ? pow(max(C.y, 0.0), p) : 0.0, 1.0); }\n";
            break;
        }
        if (macMask && mac && mac != 13)
            Add(body, "        r[%u].%s = m.%s;\n", (unsigned)outR, MaskOf(macMask).c_str(), MaskOf(macMask).c_str());
        if (iluMask && ilu) {
            DWORD reg = mac ? 1 : outR;
            Add(body, "        r[%u].%s = il.%s;\n", (unsigned)reg, MaskOf(iluMask).c_str(), MaskOf(iluMask).c_str());
        }
        if (oMask) {
            const char *src = oIlu ? "il" : "m";
            std::string mk = MaskOf(oMask);
            if (!toO) {
                Add(body, "        // c[%u].%s write (not emulated)\n", (unsigned)oAddr, mk.c_str());
            } else {
                static const char *kOut[13] = {"r[12]", 0, 0, "oD0", "oD1", "oFog", "oPts", "oB0", "oB1", "oT0",
                                               "oT1", "oT2", "oT3"};
                if (oAddr < 13 && kOut[oAddr])
                    Add(body, "        %s.%s = %s.%s;\n", kOut[oAddr], mk.c_str(), src, mk.c_str());
                else
                    Add(body, "        // output %u not known\n", (unsigned)oAddr);
            }
        }
        body += "    }\n";
        if (Field(d, 3, 0, 1))
            break;
    }
    std::string s;
    s += kVSConstants;
    s += kVOut;
    s += kScreenToClip;
    s += "struct VIn {\n";
    for (int i = 0; i < 16; i++) {
        if (!(usedV & (1u << i)))
            continue;
        Add(s, "    // v%d: stream %u type 0x%02X offset %u\n", i, (unsigned)vs.attrs[i].stream,
            (unsigned)vs.attrs[i].type, (unsigned)vs.attrs[i].offset);
        if (vs.attrs[i].type == 0x16)
            Add(s, "    [[vk::location(%d)]] uint v%d : TEXCOORD%d;\n", i, i, i);
        else
            Add(s, "    [[vk::location(%d)]] float4 v%d : TEXCOORD%d;\n", i, i, i);
    }
    if (!usedV)
        s += "    [[vk::location(0)]] float4 v0 : TEXCOORD0;\n";
    s += "};\n";
    s += "VOut main(VIn vin) {\n";
    for (int i = 0; i < 16; i++) {
        if (!(usedV & (1u << i)))
            continue;
        if (vs.attrs[i].type == 0x16)   // NORMPACKED3: 11:11:10 signed normalised
            Add(s, "    float4 v%d = float4(float((int)(vin.v%d << 21) >> 21) / 1023.0, float((int)(vin.v%d << 10) >> 21)"
                   " / 1023.0, float((int)vin.v%d >> 22) / 511.0, 1.0);\n", i, i, i, i);
        else
            Add(s, "    float4 v%d = vin.v%d;\n", i, i);
    }
    s += "    float4 r[13];\n"
         "    for (int i = 0; i < 13; i++) r[i] = float4(0, 0, 0, 0);\n"
         "    float4 oD0 = float4(0, 0, 0, 1), oD1 = float4(0, 0, 0, 1), oB0 = float4(0, 0, 0, 1),"
         " oB1 = float4(0, 0, 0, 1);\n"
         "    float4 oT0 = float4(0, 0, 0, 1), oT1 = float4(0, 0, 0, 1), oT2 = float4(0, 0, 0, 1),"
         " oT3 = float4(0, 0, 0, 1);\n"
         "    float4 oFog = float4(0, 0, 0, 0), oPts = float4(0, 0, 0, 0);\n"
         "    int a0 = 0;\n";
    s += body;
    s += "    VOut o;\n"
         "    o.pos = ScreenToClip(r[12]);\n"
         "    o.d0 = saturate(oD0); o.d1 = saturate(oD1);\n"
         "    o.t0 = oT0; o.t1 = oT1; o.t2 = oT2; o.t3 = oT3;\n"
         "    o.fog = oFog.xxxx;\n"
         "    return o;\n"
         "}\n";
    if (XWgslDumpEnabled())
        XWgslDump(gfx::STAGE_VERTEX, s, XVertexProgramWgsl(vs));
    vs.shader = CreateShaderFor(gfx::STAGE_VERTEX, s, [&]() { return XVertexProgramWgsl(vs); });
    if (!vs.shader) {
        vs.failed = true;
        fprintf(stderr, "deburn3: xd3d: vertex program (%u instructions) did not translate\n", (unsigned)n);
    }
    return vs.shader;
}

// ---- fixed-function vertex processing ----
gfx::Shader XFFVertexShader(const XFFVertexKey &key)
{
    static std::unordered_map<std::string, gfx::Shader> cache;
    std::string k((const char *)&key, sizeof key);
    auto it = cache.find(k);
    if (it != cache.end())
        return it->second;
    DWORD fvf = key.fvf, posType = fvf & 0x00E, texCount = (fvf >> 8) & 0xF;
    bool rhw = posType == 0x004;
    std::string s;
    s += kVSConstants;
    s += kVOut;
    s += kScreenToClip;
    bool normal = (fvf & 0x010) != 0 && !rhw;
    s += "struct VIn {\n    [[vk::location(0)]] float4 v0 : TEXCOORD0;\n";
    if (normal) s += "    [[vk::location(2)]] float4 v2 : TEXCOORD2;\n";
    if (fvf & 0x040) s += "    [[vk::location(3)]] float4 v3 : TEXCOORD3;\n";
    if (fvf & 0x080) s += "    [[vk::location(4)]] float4 v4 : TEXCOORD4;\n";
    for (DWORD t = 0; t < texCount && t < 4; t++)
        Add(s, "    [[vk::location(%u)]] float4 v%u : TEXCOORD%u;\n", (unsigned)(9 + t), (unsigned)(9 + t), (unsigned)(9 + t));
    s += "};\n";
    s += "VOut main(VIn vin) {\n    VOut o;\n    float4 p = vin.v0;\n";
    if (rhw) {
        s += "    float rhw = p.w;\n"
             "    float pw = (rhw == 0.0 || isinf(rhw)) ? 1.0 : 1.0 / rhw;\n"
             "    o.pos = ScreenToClip(float4(p.xyz, pw));\n"
             "    float3 eye = float3(0, 0, pw), en = float3(0, 0, -1);\n";
    } else {
        s += "    float4 cp = p.x * xd[1] + p.y * xd[2] + p.z * xd[3] + xd[4];\n"
             "    o.pos = float4(cp.x * xd[5].x + cp.w * xd[5].z, -cp.y * xd[5].y + cp.w * xd[5].w,\n"
             "                   cp.z * xd[6].y + cp.w * xd[6].x, cp.w);\n"
             "    float3 eye = (p.x * xd[7] + p.y * xd[8] + p.z * xd[9] + xd[10]).xyz;\n";
        // camera-space normal: world * view's 3x3 (the game's matrices carry no non-uniform scale)
        s += normal ? "    float3 en = normalize(vin.v2.x * xd[7].xyz + vin.v2.y * xd[8].xyz + vin.v2.z * xd[9].xyz);\n"
                    : "    float3 en = float3(0, 0, -1);\n";
    }
    s += (fvf & 0x040) ? "    o.d0 = vin.v3;\n" : "    o.d0 = float4(1, 1, 1, 1);\n";
    s += (fvf & 0x080) ? "    o.d1 = vin.v4;\n" : "    o.d1 = float4(0, 0, 0, 0);\n";
    for (int st = 0; st < 4; st++) {
        DWORD idx = key.texIndex[st];
        // texture-coordinate generation (D3DTSS_TCI_*), then the stage's texture transform
        switch (key.texGen[st]) {
        case 1: Add(s, "    float4 tc%d = float4(en, 1);\n", st); break;
        case 2: Add(s, "    float4 tc%d = float4(eye, 1);\n", st); break;
        case 3: Add(s, "    float4 tc%d = float4(reflect(normalize(eye), en), 1);\n", st); break;
        case 4:
            Add(s, "    float4 tc%d; { float3 r = reflect(normalize(eye), en); float m = 2.0 * sqrt(r.x * r.x + r.y * r.y"
                   " + (r.z + 1.0) * (r.z + 1.0)); tc%d = float4(r.x / m + 0.5, -r.y / m + 0.5, 0, 1); }\n", st, st);
            break;
        default:
            if (idx < texCount) {
                // D3D completes a texture transform's input with 1 after the vertex's last element (2D: (u, v, 1, 0),
                // so the matrix's third row translates): what the stage sees without a transform is the same set
                static const char *kFill[4] = {"vin.v%u.xy, 1, 0", "vin.v%u.xyz, 1", "vin.v%u", "vin.v%u.x, 1, 0, 0"};
                char e[64];
                snprintf(e, sizeof e, kFill[(fvf >> (16 + 2 * idx)) & 3], (unsigned)(9 + idx));
                Add(s, "    float4 tc%d = float4(%s);\n", st, e);
            } else
                Add(s, "    float4 tc%d = float4(0, 0, 0, 1);\n", st);
            break;
        }
        DWORD tt = key.texTransform[st], n = tt & 7;
        if (n) {
            // D3D feeds (u, v, w, 1) with the vertex's missing elements as 1 after the last one it has
            Add(s, "    { float4 t = tc%d; t = t.x * xd[%d] + t.y * xd[%d] + t.z * xd[%d] + t.w * xd[%d];\n", st,
                12 + 4 * st, 13 + 4 * st, 14 + 4 * st, 15 + 4 * st);
            if (tt & 0x80)   // projected: the last element of the count divides
                Add(s, "      tc%d = float4(t.xy, 0, t.%c); }\n", st, "xxyzw"[n]);
            else
                Add(s, "      tc%d = float4(t.xyz, 1); }\n", st);
        }
        Add(s, "    o.t%d = tc%d;\n", st, st);
    }
    if (key.fog == 2)
        s += "    o.fog = length(eye).xxxx;\n";
    else if (key.fog == 1)
        s += "    o.fog = abs(eye.z).xxxx;\n";
    else
        s += "    o.fog = float4(0, 0, 0, 0);\n";
    s += "    return o;\n}\n";
    if (XWgslDumpEnabled())
        XWgslDump(gfx::STAGE_VERTEX, s, XFFVertexWgsl(key));
    gfx::Shader sh = CreateShaderFor(gfx::STAGE_VERTEX, s, [&]() { return XFFVertexWgsl(key); });
    cache[k] = sh;
    return sh;
}

// ---- fixed-function texture stages ----
namespace {

const char *kStageTex[4] = {"tex0", "tex1", "tex2", "tex3"};

void PixelResources(std::string &s, const uint8_t texType[4])
{
    s += kPSConstants;
    for (int i = 0; i < 4; i++) {
        Add(s, "[[vk::binding(%d, 0)]] %s tex%d : register(t%d);\n", 2 + i,
            texType[i] == 2 ? "TextureCube" : "Texture2D", i, i);
        Add(s, "[[vk::binding(%d, 0)]] SamplerState smp%d : register(s%d);\n", 6 + i, i, i);
    }
}

void AlphaTest(std::string &s, uint8_t alphaFunc, const char *var)
{
    if (!alphaFunc)
        return;
    static const char *kCmp[8] = {"false", "<", "==", "<=", ">", "!=", ">=", "true"};
    int f = alphaFunc - 1;
    if (f == 0)
        s += "    discard;\n";
    else if (f != 7)
        Add(s, "    if (!(round(%s.a * 255.0) %s alphaRef.x)) discard;\n", var, kCmp[f]);
}

std::string Arg(uint8_t a, bool alpha)
{
    static const char *kSrc[8] = {"diffuse", "cur", "tex", "tfactor", "specular", "temp", "float4(0,0,0,0)",
                                  "float4(0,0,0,0)"};
    std::string v = kSrc[a & 7];
    if (a & 0x20)
        v = "(" + v + ").aaaa";
    if (a & 0x10)
        v = "(1.0 - " + v + ")";
    return v + (alpha ? ".a" : ".rgb");
}

// D3DTOP_* (Xbox values) applied to arguments of type T (float3 / float)
std::string Op(uint8_t op, const std::string &a0, const std::string &a1, const std::string &a2, bool alpha)
{
    std::string sel = alpha ? ".a" : ".rgb";
    switch (op) {
    case 2: return a1;                                     // SELECTARG1
    case 3: return a2;                                     // SELECTARG2
    case 4: return a1 + " * " + a2;                        // MODULATE
    case 5: return "2.0 * " + a1 + " * " + a2;             // MODULATE2X
    case 6: return "4.0 * " + a1 + " * " + a2;             // MODULATE4X
    case 7: return a1 + " + " + a2;                        // ADD
    case 8: return a1 + " + " + a2 + " - 0.5";             // ADDSIGNED
    case 9: return "2.0 * (" + a1 + " + " + a2 + " - 0.5)";   // ADDSIGNED2X
    case 10: return a1 + " - " + a2;                       // SUBTRACT
    case 11: return a1 + " + " + a2 + " - " + a1 + " * " + a2;   // ADDSMOOTH
    case 12: return "lerp(" + a2 + ", " + a1 + ", diffuse.a)";   // BLENDDIFFUSEALPHA
    case 13: return "lerp(" + a2 + ", " + a1 + ", cur.a)";       // BLENDCURRENTALPHA
    case 14: return "lerp(" + a2 + ", " + a1 + ", tex.a)";       // BLENDTEXTUREALPHA
    case 15: return "lerp(" + a2 + ", " + a1 + ", tfactor.a)";   // BLENDFACTORALPHA
    case 16: return a1 + " + " + a2 + " * (1.0 - tex.a)";        // BLENDTEXTUREALPHAPM
    case 17: return a1;                                          // PREMODULATE (approximation)
    case 18: return alpha ? a1 : a1 + " + " + a1.substr(0, a1.size() - 4) + ".a * " + a2;   // MODULATEALPHA_ADDCOLOR
    case 19: return alpha ? a1 + " * " + a2 : a1 + " * " + a2 + " + " + a1.substr(0, a1.size() - 4) + ".a";
    case 20: return alpha ? a1 : "(1.0 - " + a1.substr(0, a1.size() - 4) + ".a) * " + a2 + " + " + a1;
    case 21: return alpha ? a1 : "(1.0 - " + a1 + ") * " + a2 + " + " + a1.substr(0, a1.size() - 4) + ".a";
    case 22: return "saturate(4.0 * dot(" + a1.substr(0, a1.size() - (alpha ? 2 : 4)) + ".rgb - 0.5, " +
                    a2.substr(0, a2.size() - (alpha ? 2 : 4)) + ".rgb - 0.5))" + (alpha ? "" : ".xxx");   // DOTPRODUCT3
    case 23: return a0 + " + " + a1 + " * " + a2;          // MULTIPLYADD
    case 24: return "lerp(" + a2 + ", " + a1 + ", " + a0 + ")";   // LERP
    default: return a1;                                    // bump mapping etc.: not emulated
    }
}

} // namespace

gfx::Shader XFFPixelShader(const XFFPixelKey &key)
{
    static std::unordered_map<std::string, gfx::Shader> cache;
    std::string k((const char *)&key, sizeof key);
    auto it = cache.find(k);
    if (it != cache.end())
        return it->second;
    uint8_t types[4];
    for (int i = 0; i < 4; i++)
        types[i] = key.stages[i].texType;
    std::string s;
    PixelResources(s, types);
    s += kVOut;
    s += "float4 main(VOut i) : SV_Target {\n"
         "    float4 diffuse = i.d0, specular = i.d1, cur = i.d0, temp = float4(0, 0, 0, 0), tex;\n";
    static const char *kT[4] = {"i.t0", "i.t1", "i.t2", "i.t3"};
    for (int st = 0; st < 4; st++) {
        const XFFStageKey &k2 = key.stages[st];
        if (k2.colorOp <= 1) {   // DISABLE: this and later stages off (point sprites: only this one)
            if (key.skipDisabled)
                continue;
            break;
        }
        char scale[32] = "";
        if (k2.linear)
            snprintf(scale, sizeof scale, " * texScale[%d].xy", st);
        if (k2.texType == 2)
            Add(s, "    tex = %s.Sample(smp%d, %s.xyz);\n", kStageTex[st], st, kT[st]);
        else if (k2.texType == 1 && k2.projected)
            Add(s, "    tex = %s.Sample(smp%d, %s.xy / %s.w%s);\n", kStageTex[st], st, kT[st], kT[st], scale);
        else if (k2.texType == 1)
            Add(s, "    tex = %s.Sample(smp%d, %s.xy%s);\n", kStageTex[st], st, kT[st], scale);
        else
            s += "    tex = float4(1, 1, 1, 1);\n";
        if (k2.alphaKill && k2.texType)
            s += "    if (tex.a == 0.0) discard;\n";
        std::string c0 = Arg(k2.colorArg0, false), c1 = Arg(k2.colorArg1, false), c2 = Arg(k2.colorArg2, false);
        std::string a0 = Arg(k2.alphaArg0, true), a1 = Arg(k2.alphaArg1, true), a2 = Arg(k2.alphaArg2, true);
        Add(s, "    { float3 rc = %s;\n", Op(k2.colorOp, c0, c1, c2, false).c_str());
        if (k2.alphaOp <= 1)
            s += "      float ra = cur.a;\n";
        else
            Add(s, "      float ra = %s;\n", Op(k2.alphaOp, a0, a1, a2, true).c_str());
        Add(s, "      %s = saturate(float4(rc, ra)); }\n", (k2.resultArg & 7) == 5 ? "temp" : "cur");
    }
    if (key.specular)
        s += "    cur.rgb = saturate(cur.rgb + specular.rgb);\n";
    // fog: what the Xbox's fixed-function final combiner does (FogFactor is 1 with D3DRS_FOGENABLE off)
    s += "    cur.rgb = lerp(fogColor.rgb, cur.rgb, FogFactor(i.fog.x));\n";
    AlphaTest(s, key.alphaFunc, "cur");
    s += "    return cur;\n}\n";
    if (XWgslDumpEnabled())
        XWgslDump(gfx::STAGE_PIXEL, s, XFFPixelWgsl(key));
    gfx::Shader sh = CreateShaderFor(gfx::STAGE_PIXEL, s, [&]() { return XFFPixelWgsl(key); });
    if (!sh)
        fprintf(stderr, "deburn3: xd3d: fixed-function pixel shader did not compile\n");
    cache[k] = sh;
    return sh;
}

// ---- register combiners ----
// D3DPIXELSHADERDEF (NV2A register combiners): texture modes (5 bits per stage: 0 none, 1 project2d, 2 project3d,
// 3 cube, 4 pass-through, 5 clip plane, 6.. dependent reads: approximated by a plain 2D lookup); up to 8 general
// combiner stages, each an RGB and an alpha half with inputs A B C D (byte: register 0-3 bits, alpha channel 0x10,
// input mapping 0xE0) and outputs AB / CD / SUM (register nibbles, dot products, mux on r0.a, output scale / bias,
// blue-to-alpha); then the final combiner A*B + (1-A)*C + D for RGB, G for alpha, with E*F and v1+r0 as extra
// inputs. Registers: 0 zero, 1 C0, 2 C1, 3 fog, 4 v0 (diffuse), 5 v1 (specular), 8-11 t0-t3, 12 r0, 13 r1,
// 14 v1+r0, 15 E*F. Stage constants: PSConstant0/1[i] (or [0] without the UNIQUE_C0 / C1 flags), as pc0/pc1.
namespace {

const char *kRegName[16] = {"zero", "c0", "c1", "fogc", "v0", "v1", "zero", "zero", "t0", "t1", "t2", "t3",
                            "r0", "r1", "sumv1r0", "prodef"};

// One combiner input (rgb: float3; alpha: float) with its channel and mapping.
std::string CombInput(DWORD in, bool alpha)
{
    DWORD reg = in & 0xF, chanAlpha = in & 0x10, map = (in >> 5) & 7;
    std::string v = kRegName[reg];
    if (alpha)
        v += chanAlpha ? ".a" : ".b";
    else
        v += chanAlpha ? ".aaa" : ".rgb";
    switch (map) {
    case 0: return "max(" + v + ", 0.0)";                   // unsigned identity
    case 1: return "(1.0 - saturate(" + v + "))";           // unsigned invert
    case 2: return "(2.0 * max(" + v + ", 0.0) - 1.0)";     // expand normal
    case 3: return "(-2.0 * max(" + v + ", 0.0) + 1.0)";    // expand negate
    case 4: return "(max(" + v + ", 0.0) - 0.5)";           // half-bias normal
    case 5: return "(-max(" + v + ", 0.0) + 0.5)";          // half-bias negate
    case 6: return v;                                       // signed identity
    default: return "(-" + v + ")";                         // signed negate
    }
}

const char *OutMap(DWORD mapping)
{
    switch (mapping) {
    case 1: return "(%s - 0.5)";
    case 2: return "(%s * 2.0)";
    case 3: return "((%s - 0.5) * 2.0)";
    case 4: return "(%s * 4.0)";
    case 6: return "(%s * 0.5)";
    default: return "(%s)";
    }
}

std::string Mapped(DWORD mapping, const std::string &v)
{
    char buf[512];
    snprintf(buf, sizeof buf, OutMap(mapping), v.c_str());
    return std::string("clamp(") + buf + ", -1.0, 1.0)";
}

void CombinerHalf(std::string &s, int stage, DWORD inputs, DWORD outputs, bool alpha, bool muxMsb)
{
    std::string A = CombInput(inputs >> 24, alpha), B = CombInput(inputs >> 16, alpha);
    std::string C = CombInput(inputs >> 8, alpha), D = CombInput(inputs, alpha);
    DWORD cdDest = outputs & 0xF, abDest = (outputs >> 4) & 0xF, sumDest = (outputs >> 8) & 0xF;
    DWORD flags = outputs >> 12;
    bool cdDot = flags & 1, abDot = flags & 2, mux = flags & 4;
    DWORD mapping = (flags >> 3) & 7;
    const char *t = alpha ? "float" : "float3";
    const char *sfx = alpha ? "a" : "c";
    Add(s, "    { // stage %d %s\n", stage, alpha ? "alpha" : "rgb");
    if (abDot && !alpha)
        Add(s, "      %s ab%s = dot(%s, %s).xxx;\n", t, sfx, A.c_str(), B.c_str());
    else
        Add(s, "      %s ab%s = %s * %s;\n", t, sfx, A.c_str(), B.c_str());
    if (cdDot && !alpha)
        Add(s, "      %s cd%s = dot(%s, %s).xxx;\n", t, sfx, C.c_str(), D.c_str());
    else
        Add(s, "      %s cd%s = %s * %s;\n", t, sfx, C.c_str(), D.c_str());
    if (mux)
        Add(s, "      %s sm%s = (r0.a %s) ? cd%s : ab%s;\n", t, sfx, muxMsb ? ">= 0.5" : "> 0.0", sfx, sfx);
    else
        Add(s, "      %s sm%s = ab%s + cd%s;\n", t, sfx, sfx, sfx);
    std::string ab = Mapped(mapping, std::string("ab") + sfx), cd = Mapped(mapping, std::string("cd") + sfx);
    std::string sm = Mapped(mapping, std::string("sm") + sfx);
    // results are written after all three are computed (the stage reads its inputs before writing)
    Add(s, "      %s oab = %s, ocd = %s, osm = %s;\n", t, ab.c_str(), cd.c_str(), sm.c_str());
    const char *ch = alpha ? ".a" : ".rgb";
    if (abDest && abDest != 6 && abDest != 7)
        Add(s, "      w_%s%s = oab;\n", kRegName[abDest], ch);
    if (cdDest && cdDest != 6 && cdDest != 7)
        Add(s, "      w_%s%s = ocd;\n", kRegName[cdDest], ch);
    if (sumDest && sumDest != 6 && sumDest != 7)
        Add(s, "      w_%s%s = osm;\n", kRegName[sumDest], ch);
    if (!alpha && (flags & 0x80) && abDest)   // AB blue to alpha
        Add(s, "      w_%s.a = oab.b;\n", kRegName[abDest]);
    if (!alpha && (flags & 0x40) && cdDest)   // CD blue to alpha
        Add(s, "      w_%s.a = ocd.b;\n", kRegName[cdDest]);
    s += "    }\n";
}

std::string CombinerHlsl(const XCombinerKey &key)
{
    const D3DPIXELSHADERDEF &d = key.def;
    std::string s;
    PixelResources(s, key.texType);
    s += kVOut;
    s += "float4 main(VOut i) : SV_Target {\n"
         "    float4 zero = float4(0, 0, 0, 0), v0 = i.d0, v1 = i.d1, fogc = float4(fogColor.rgb, FogFactor(i.fog.x));\n"
         "    float4 t0 = zero, t1 = zero, t2 = zero, t3 = zero, r0 = zero, r1 = zero, c0, c1;\n";
    static const char *kT[4] = {"i.t0", "i.t1", "i.t2", "i.t3"};
    for (int st = 0; st < 4; st++) {
        DWORD mode = (d.PSTextureModes >> (st * 5)) & 0x1F;
        char scale[32] = "";
        if (key.linear[st])
            snprintf(scale, sizeof scale, " * texScale[%d].xy", st);
        // the texture a dependent read takes its offsets from: stage 1 reads t0, stages 2 / 3 PSInputTexture
        int in = st == 1 ? 0 : st == 2 ? (int)((d.PSInputTexture >> 16) & 1) : (int)((d.PSInputTexture >> 20) & 3);
        switch (mode) {
        case 0: break;
        case 4: Add(s, "    t%d = saturate(%s);\n", st, kT[st]); break;                         // pass-through
        case 5: Add(s, "    if (any(%s < 0.0)) discard;\n", kT[st]); break;                      // clip plane (approx.)
        case 3: case 14:
            if (key.texType[st] == 2)
                Add(s, "    t%d = tex%d.Sample(smp%d, %s.xyz);\n", st, st, st, kT[st]);
            break;
        case 6: case 7:   // BUMPENVMAP(_LUM): (du, dv) from the input texture through the stage's 2x2 matrix
            if (st == 0 || key.texType[st] != 1)
                break;
            Add(s, "    { float2 dsdt = float2(dot(t%d.rg, bumpEnv[%d].xz), dot(t%d.rg, bumpEnv[%d].yw));\n", in, st, in,
                st);
            Add(s, "      t%d = tex%d.Sample(smp%d, (%s.xy + dsdt)%s);\n", st, st, st, kT[st], scale);
            if (mode == 7)
                Add(s, "      t%d.rgb *= saturate(t%d.b * bumpLum[%d].x + bumpLum[%d].y);\n", st, in, st, st);
            s += "    }\n";
            break;
        default:
            if (key.texType[st] == 1)
                Add(s, "    t%d = tex%d.Sample(smp%d, %s.xy / (%s.w == 0.0 ? 1.0 : %s.w)%s);\n", st, st, st, kT[st],
                    kT[st], kT[st], scale);
            else if (key.texType[st] == 2)
                Add(s, "    t%d = tex%d.Sample(smp%d, %s.xyz);\n", st, st, st, kT[st]);
            break;
        }
        // signed texels: V8U8 (texcache.cpp stores U and V biased by 128 in r and g) back to -1..1; other formats read
        // with D3DTSS_COLORSIGN bits as two's complement bytes (xemu's sign3)
        DWORD sg = key.signedTex[st];
        if (sg && mode != 0 && mode != 4 && mode != 5) {
            if (sg & 0x10)
                Add(s, "    t%d.rg = clamp((t%d.rg * 255.0 - 128.0) / 127.0, -1.0, 1.0);\n", st, st);
            static const char kCh[4] = {'r', 'g', 'b', 'a'};
            for (int ch = 0; ch < 4; ch++)
                if ((sg & (1u << ch)) && !((sg & 0x10) && ch < 2))
                    Add(s, "    { float x = t%d.%c * 255.0; t%d.%c = (x >= 127.5 ? x - 256.0 : x) / 127.0; }\n", st,
                        kCh[ch], st, kCh[ch]);
        }
    }
    s += "    r0.a = t0.a;\n";
    DWORD stages = d.PSCombinerCount & 0xFF, cflags = d.PSCombinerCount >> 8;
    if (stages > 8)
        stages = 8;
    bool muxMsb = (cflags & 1) != 0;
    for (DWORD st = 0; st < stages; st++) {
        Add(s, "    c0 = pc0[%u]; c1 = pc1[%u];\n", (cflags & 0x10) ? st : 0, (cflags & 0x100) ? st : 0);
        s += "    { float4 w_zero = zero, w_c0 = c0, w_c1 = c1, w_fogc = fogc, w_v0 = v0, w_v1 = v1, w_t0 = t0,"
             " w_t1 = t1, w_t2 = t2, w_t3 = t3, w_r0 = r0, w_r1 = r1, w_sumv1r0 = zero, w_prodef = zero;\n"
             "    float4 sumv1r0 = zero, prodef = zero;\n";
        CombinerHalf(s, (int)st, d.PSRGBInputs[st], d.PSRGBOutputs[st], false, muxMsb);
        CombinerHalf(s, (int)st, d.PSAlphaInputs[st], d.PSAlphaOutputs[st], true, muxMsb);
        s += "    v0 = w_v0; v1 = w_v1; t0 = w_t0; t1 = w_t1; t2 = w_t2; t3 = w_t3; r0 = w_r0; r1 = w_r1; }\n";
    }
    // final combiner
    DWORD abcd = d.PSFinalCombinerInputsABCD, efg = d.PSFinalCombinerInputsEFG;
    s += "    c0 = fc0; c1 = fc1;\n";
    if (!abcd && !efg) {
        s += "    float4 result = r0;\n";
    } else {
        DWORD fflags = efg & 0xFF;
        Add(s, "    float4 prodef = float4(%s * %s, 0);\n", CombInput(efg >> 24, false).c_str(),
            CombInput(efg >> 16, false).c_str());
        Add(s, "    float4 sumv1r0 = float4(%s(%s + %s), 0);\n", (fflags & 0x80) ? "saturate" : "",
            (fflags & 0x40) ? "(1.0 - v1.rgb)" : "v1.rgb", (fflags & 0x20) ? "(1.0 - r0.rgb)" : "r0.rgb");
        // the final combiner's inputs are unsigned (identity or invert)
        auto fin = [&](DWORD in) {
            std::string v = CombInput(in & 0x3F, false);
            return v;
        };
        Add(s, "    float3 fa = %s, fb = %s, fc = %s, fd = %s;\n", fin(abcd >> 24).c_str(), fin(abcd >> 16).c_str(),
            fin(abcd >> 8).c_str(), fin(abcd).c_str());
        Add(s, "    float4 result = float4(saturate(fa * fb + (1.0 - fa) * fc + fd), saturate(%s));\n",
            CombInput((efg >> 8) & 0x3F, true).c_str());
    }
    AlphaTest(s, key.alphaFunc, "result");
    s += "    return result;\n}\n";
    return s;
}

} // namespace

gfx::Shader XCombinerPixelShader(const XCombinerKey &key)
{
    static std::unordered_map<std::string, gfx::Shader> cache;
    std::string k((const char *)&key, sizeof key);
    auto it = cache.find(k);
    if (it != cache.end())
        return it->second;
    std::string s = CombinerHlsl(key);
    if (XWgslDumpEnabled())
        XWgslDump(gfx::STAGE_PIXEL, s, XCombinerWgsl(key));
    gfx::Shader sh = CreateShaderFor(gfx::STAGE_PIXEL, s, [&]() { return XCombinerWgsl(key); });
    if (!sh)
        fprintf(stderr, "deburn3: xd3d: register-combiner pixel shader did not compile\n");
    cache[k] = sh;
    return sh;
}
