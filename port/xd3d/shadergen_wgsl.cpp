// PC port: WGSL for the Xbox's shaders, for a WebGPU backend (docs/research/pc-port-web.md "Shaders: WGSL").
//
// The same four shader kinds as shadergen.cpp, emitted statement for statement from the same keys / microcode: the
// math, the constant layout (VSC / PSC), the vertex-input locations and the varyings are unchanged. What differs is
// the language (WGSL has no implicit scalar -> vector widening in built-ins, no multi-component swizzle stores, no
// scalar swizzles, no isnan / isinf, no combined samplers) and one convention: WebGPU clip space has y up, the HLSL
// (Vulkan) shaders produce y down (gfx.h), so every vertex shader ends with the y flip (XWgslOptions::flipY). With it
// the WebGPU backend uses an ordinary viewport (0, 0, w, h, 0, 1) and the same front-face / cull state as Vulkan.
//
// Binding contract (all in @group(0), numbers as in HLSL / gfx.h kBinding*): 0 = VSC uniform (vertex), 1 = PSC uniform
// (fragment), 2..5 = texture_2d<f32> or texture_cube<f32> (fragment; cube when the stage's key texType is 2), 6..9 =
// sampler (fragment, filtering). Vertex inputs: @location(i) = Xbox vertex register i, f32 vec4 (u32 for NORMPACKED3).
// Entry points are named `main`.
#include "xd3d.h"

#include "../gfx/shadercache.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

namespace {

void Add(std::string &s, const char *fmt, ...)
{
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    s += buf;
}

const char *kWVOut =
    "struct VOut {\n"
    "    @builtin(position) pos: vec4f,\n"
    "    @location(0) d0: vec4f,\n"
    "    @location(1) d1: vec4f,\n"
    "    @location(2) t0: vec4f,\n"
    "    @location(3) t1: vec4f,\n"
    "    @location(4) t2: vec4f,\n"
    "    @location(5) t3: vec4f,\n"
    "    @location(6) fog: vec4f,\n"
    "};\n";

const char *kWVSConstants =
    "struct VSC { c: array<vec4f, 192>, xd: array<vec4f, 28> };\n"
    "@group(0) @binding(0) var<uniform> vsc: VSC;\n";

const char *kWPSConstants =
    "struct PSC { tfactor: vec4f, alphaRef: vec4f, pc0: array<vec4f, 8>, pc1: array<vec4f, 8>, fc0: vec4f, fc1: vec4f,\n"
    "    fogColor: vec4f, pspad: vec4f, texScale: array<vec4f, 4>, bumpEnv: array<vec4f, 4>, bumpLum: array<vec4f, 4> };\n"
    "@group(0) @binding(1) var<uniform> psc: PSC;\n"
    "fn FogFactor(d0: f32) -> f32 {\n"
    "    let d = abs(d0);\n"
    "    if (psc.pspad.x == 3.0) { return saturate((psc.pspad.z - d) / max(psc.pspad.z - psc.pspad.y, 1e-6)); }\n"
    "    if (psc.pspad.x == 1.0) { return saturate(exp(-psc.pspad.w * d)); }\n"
    "    if (psc.pspad.x == 2.0) { return saturate(exp(-(psc.pspad.w * d) * (psc.pspad.w * d))); }\n"
    "    return 1.0;\n"
    "}\n";

// WGSL has no isinf / isnan (and lets an implementation assume neither occurs): test the IEEE-754 bits.
const char *kWFloatClass =
    "fn IsInf(x: f32) -> bool { return (bitcast<u32>(x) & 0x7fffffffu) == 0x7f800000u; }\n"
    "fn IsNan(x: f32) -> bool { return (bitcast<u32>(x) & 0x7fffffffu) > 0x7f800000u; }\n";

const char *kWScreenToClip =
    "fn ScreenToClip(p: vec4f) -> vec4f {\n"
    "    var w = p.w;\n"
    "    if (w == 0.0 || IsInf(w) || IsNan(w)) { w = 1.0; }\n"
    "    var z = p.z * vsc.xd[0].z * w;\n"
    // A pretransformed vertex on the far plane (screen z 16777215 of 2^24, w 0.1 in the movie quads) sits exactly on
    // z == w: the products above round differently in Naga's output (Firefox) and land a ulp past w, which clips the
    // whole primitive (black screen in Firefox, Windows and macOS). z / w is in [0, 1] on a valid vertex: clamp it.
    "    if (w > 0.0) { z = clamp(z, 0.0, w); }\n"
    "    return vec4f((p.x * vsc.xd[0].x - 1.0) * w, (p.y * vsc.xd[0].y - 1.0) * w, z, w);\n"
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

// `dst.<c> = src.<c>;` per written channel (WGSL stores one component at a time)
void AssignMask(std::string &s, const char *dst, DWORD mask, const char *src)
{
    static const char kC[4] = {'x', 'y', 'z', 'w'};
    for (int c = 0; c < 4; c++)
        if (mask & (8 >> c))
            Add(s, "        %s.%c = %s.%c;\n", dst, kC[c], src, kC[c]);
}

std::string WOperand(DWORD mux, DWORD reg, DWORD v, DWORD cidx, bool rel, DWORD swz, bool neg, DWORD *usedV)
{
    std::string b;
    char buf[64];
    switch (mux) {
    case 1:
        if (reg < 13)
            snprintf(buf, sizeof buf, "r[%u]", (unsigned)reg);
        else   // not a register (13 of them): reads 0 (HLSL would index out of range; a WGSL constant index is an error)
            snprintf(buf, sizeof buf, "vec4f(0.0, 0.0, 0.0, 0.0)");
        break;
    case 2: snprintf(buf, sizeof buf, "v%u", (unsigned)v); *usedV |= 1u << v; break;
    case 3:
        if (rel)
            snprintf(buf, sizeof buf, "vsc.c[clamp(a0 + %u, 0, 191)]", (unsigned)cidx);
        else if (cidx < 192)
            snprintf(buf, sizeof buf, "vsc.c[%u]", (unsigned)cidx);
        else
            snprintf(buf, sizeof buf, "vec4f(0.0, 0.0, 0.0, 0.0)");
        break;
    default: snprintf(buf, sizeof buf, "vec4f(0.0, 0.0, 0.0, 0.0)"); break;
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

// The shared vertex-shader ending: Vulkan clip space (y down) -> WebGPU clip space (y up).
const char *kWToClip =
    "fn ToWebGpuClip(p: vec4f) -> vec4f { return vec4f(p.x, -p.y, p.z, p.w); }\n";
const char *kWNoFlip =
    "fn ToWebGpuClip(p: vec4f) -> vec4f { return p; }\n";

} // namespace

// ---- vertex programs ----
std::string XVertexProgramWgsl(const XVertexShader &vs, const XWgslOptions &opt)
{
    std::string body;
    DWORD usedV = 0;
    size_t n = vs.program.size() / 4;
    for (size_t k = 0; k < n; k++) {
        const DWORD *d = &vs.program[k * 4];
        DWORD ilu = Field(d, 1, 25, 3), mac = Field(d, 1, 21, 4), cidx = Field(d, 1, 13, 8), v = Field(d, 1, 9, 4);
        bool rel = Field(d, 3, 1, 1) != 0;
        DWORD amux = Field(d, 2, 26, 2), bmux = Field(d, 2, 11, 2), cmux = Field(d, 3, 28, 2);
        std::string A = WOperand(amux, Field(d, 2, 28, 4), v, cidx, rel, Field(d, 1, 0, 8), Field(d, 1, 8, 1), &usedV);
        std::string B = WOperand(bmux, Field(d, 2, 13, 4), v, cidx, rel, Field(d, 2, 17, 8), Field(d, 2, 25, 1), &usedV);
        DWORD creg = (Field(d, 2, 0, 2) << 2) | Field(d, 3, 30, 2);
        std::string C = WOperand(cmux, creg, v, cidx, rel, Field(d, 2, 2, 8), Field(d, 2, 10, 1), &usedV);
        DWORD macMask = Field(d, 3, 24, 4), outR = Field(d, 3, 20, 4), iluMask = Field(d, 3, 16, 4);
        DWORD oMask = Field(d, 3, 12, 4), toO = Field(d, 3, 11, 1), oAddr = Field(d, 3, 3, 8), oIlu = Field(d, 3, 2, 1);
        Add(body, "    // %u: mac %u ilu %u (%08lX %08lX %08lX)\n    {\n", (unsigned)k, (unsigned)mac, (unsigned)ilu,
            (unsigned long)d[1], (unsigned long)d[2], (unsigned long)d[3]);
        Add(body, "        let A = %s; let B = %s; let C = %s;\n", A.c_str(), B.c_str(), C.c_str());
        body += "        var m = vec4f(0.0);\n        var il = vec4f(0.0);\n";
        switch (mac) {
        case 0: break;
        case 1: body += "        m = A;\n"; break;
        case 2: body += "        m = A * B;\n"; break;
        case 3: body += "        m = A + C;\n"; break;
        case 4: body += "        m = A * B + C;\n"; break;
        case 5: body += "        m = vec4f(dot(A.xyz, B.xyz));\n"; break;
        case 6: body += "        m = vec4f(dot(A.xyz, B.xyz) + B.w);\n"; break;
        case 7: body += "        m = vec4f(dot(A, B));\n"; break;
        case 8: body += "        m = vec4f(1.0, A.y * B.y, A.z, B.w);\n"; break;
        case 9: body += "        m = min(A, B);\n"; break;
        case 10: body += "        m = max(A, B);\n"; break;
        case 11: body += "        m = select(vec4f(0.0), vec4f(1.0), A < B);\n"; break;
        case 12: body += "        m = select(vec4f(0.0), vec4f(1.0), A >= B);\n"; break;
        case 13: body += "        a0 = i32(floor(A.x + 0.0001));\n"; break;
        default: Add(body, "        // MAC op %u not known\n", (unsigned)mac); break;
        }
        switch (ilu) {
        case 0: break;
        case 1: body += "        il = C;\n"; break;
        case 2: body += "        il = vec4f(1.0 / C.x);\n"; break;
        case 3:
            body += "        { let x = 1.0 / C.x; let ax = clamp(abs(x), 5.42101e-20, 1.884467e19);"
                    " il = vec4f(select(ax, -ax, x < 0.0)); }\n";
            break;
        case 4: body += "        il = vec4f(1.0 / sqrt(abs(C.x)));\n"; break;
        case 5: body += "        il = vec4f(exp2(floor(C.x)), C.x - floor(C.x), exp2(C.x), 1.0);\n"; break;
        case 6:
            body += "        { let ax = abs(C.x); if (ax == 0.0) { il = vec4f(-1e38, 1.0, -1e38, 1.0); } else {"
                    " let e = floor(log2(ax)); il = vec4f(e, ax / exp2(e), log2(ax), 1.0); } }\n";
            break;
        case 7:
            // pow(0, p <= 0) and pow(x < 0, p) are undefined in WGSL (an inf / NaN in HLSL); the guard gives 1 for
            // p == 0 and 0 for the other zero base
            body += "        { let p = clamp(C.w, -127.9961, 127.9961); var pw = 0.0;"
                    " if (C.x > 0.0) { let y = max(C.y, 0.0); if (y > 0.0) { pw = pow(y, p); }"
                    " else if (p == 0.0) { pw = 1.0; } }"
                    " il = vec4f(1.0, max(C.x, 0.0), pw, 1.0); }\n";
            break;
        }
        if (macMask && mac && mac != 13 && outR < 13) {
            char dst[16];
            snprintf(dst, sizeof dst, "r[%u]", (unsigned)outR);
            AssignMask(body, dst, macMask, "m");
        }
        if (iluMask && ilu) {
            DWORD reg = mac ? 1 : outR;
            if (reg < 13) {
                char dst[16];
                snprintf(dst, sizeof dst, "r[%u]", (unsigned)reg);
                AssignMask(body, dst, iluMask, "il");
            }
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
                    AssignMask(body, kOut[oAddr], oMask, src);
                else
                    Add(body, "        // output %u not known\n", (unsigned)oAddr);
            }
        }
        body += "    }\n";
        if (Field(d, 3, 0, 1))
            break;
    }
    std::string s;
    s += kWVSConstants;
    s += kWVOut;
    s += kWFloatClass;
    s += kWScreenToClip;
    s += opt.flipY ? kWToClip : kWNoFlip;
    s += "struct VIn {\n";
    for (int i = 0; i < 16; i++) {
        if (!(usedV & (1u << i)))
            continue;
        Add(s, "    // v%d: stream %u type 0x%02X offset %u\n", i, (unsigned)vs.attrs[i].stream,
            (unsigned)vs.attrs[i].type, (unsigned)vs.attrs[i].offset);
        if (vs.attrs[i].type == 0x16)
            Add(s, "    @location(%d) v%d: u32,\n", i, i);
        else
            Add(s, "    @location(%d) v%d: vec4f,\n", i, i);
    }
    if (!usedV)
        s += "    @location(0) v0: vec4f,\n";
    s += "};\n";
    s += "@vertex fn main(vin: VIn) -> VOut {\n";
    for (int i = 0; i < 16; i++) {
        if (!(usedV & (1u << i)))
            continue;
        if (vs.attrs[i].type == 0x16)   // NORMPACKED3: 11:11:10 signed normalised
            Add(s, "    let v%d = vec4f(f32(bitcast<i32>(vin.v%d << 21u) >> 21u) / 1023.0,"
                   " f32(bitcast<i32>(vin.v%d << 10u) >> 21u) / 1023.0, f32(bitcast<i32>(vin.v%d) >> 22u) / 511.0, 1.0);\n",
                i, i, i, i);
        else
            Add(s, "    let v%d = vin.v%d;\n", i, i);
    }
    s += "    var r: array<vec4f, 13>;\n"
         "    for (var i = 0; i < 13; i++) { r[i] = vec4f(0.0); }\n"
         "    var oD0 = vec4f(0.0, 0.0, 0.0, 1.0);\n    var oD1 = vec4f(0.0, 0.0, 0.0, 1.0);\n"
         "    var oB0 = vec4f(0.0, 0.0, 0.0, 1.0);\n    var oB1 = vec4f(0.0, 0.0, 0.0, 1.0);\n"
         "    var oT0 = vec4f(0.0, 0.0, 0.0, 1.0);\n    var oT1 = vec4f(0.0, 0.0, 0.0, 1.0);\n"
         "    var oT2 = vec4f(0.0, 0.0, 0.0, 1.0);\n    var oT3 = vec4f(0.0, 0.0, 0.0, 1.0);\n"
         "    var oFog = vec4f(0.0);\n    var oPts = vec4f(0.0);\n"
         "    var a0: i32 = 0;\n";
    s += body;
    s += "    var o: VOut;\n"
         "    o.pos = ToWebGpuClip(ScreenToClip(r[12]));\n"
         "    o.d0 = saturate(oD0); o.d1 = saturate(oD1);\n"
         "    o.t0 = oT0; o.t1 = oT1; o.t2 = oT2; o.t3 = oT3;\n"
         "    o.fog = vec4f(oFog.x);\n"
         "    return o;\n"
         "}\n";
    return s;
}

// ---- fixed-function vertex processing ----
std::string XFFVertexWgsl(const XFFVertexKey &key, const XWgslOptions &opt)
{
    DWORD fvf = key.fvf, posType = fvf & 0x00E, texCount = (fvf >> 8) & 0xF;
    bool rhw = posType == 0x004;
    std::string s;
    s += kWVSConstants;
    s += kWVOut;
    s += kWFloatClass;
    s += kWScreenToClip;
    s += opt.flipY ? kWToClip : kWNoFlip;
    bool normal = (fvf & 0x010) != 0 && !rhw;
    s += "struct VIn {\n    @location(0) v0: vec4f,\n";
    if (normal) s += "    @location(2) v2: vec4f,\n";
    if (fvf & 0x040) s += "    @location(3) v3: vec4f,\n";
    if (fvf & 0x080) s += "    @location(4) v4: vec4f,\n";
    for (DWORD t = 0; t < texCount && t < 4; t++)
        Add(s, "    @location(%u) v%u: vec4f,\n", (unsigned)(9 + t), (unsigned)(9 + t));
    s += "};\n";
    s += "@vertex fn main(vin: VIn) -> VOut {\n    var o: VOut;\n    let p = vin.v0;\n";
    if (rhw) {
        s += "    let rhw = p.w;\n"
             "    let pw = select(1.0 / rhw, 1.0, rhw == 0.0 || IsInf(rhw));\n"
             "    o.pos = ToWebGpuClip(ScreenToClip(vec4f(p.xyz, pw)));\n"
             "    let eye = vec3f(0.0, 0.0, pw);\n    let en = vec3f(0.0, 0.0, -1.0);\n";
    } else {
        s += "    let cp = p.x * vsc.xd[1] + p.y * vsc.xd[2] + p.z * vsc.xd[3] + vsc.xd[4];\n"
             "    o.pos = ToWebGpuClip(vec4f(cp.x * vsc.xd[5].x + cp.w * vsc.xd[5].z,"
             " -cp.y * vsc.xd[5].y + cp.w * vsc.xd[5].w,\n"
             "                   cp.z * vsc.xd[6].y + cp.w * vsc.xd[6].x, cp.w));\n"
             "    let eye = (p.x * vsc.xd[7] + p.y * vsc.xd[8] + p.z * vsc.xd[9] + vsc.xd[10]).xyz;\n";
        s += normal ? "    let en = normalize(vin.v2.x * vsc.xd[7].xyz + vin.v2.y * vsc.xd[8].xyz + vin.v2.z * vsc.xd[9].xyz);\n"
                    : "    let en = vec3f(0.0, 0.0, -1.0);\n";
    }
    s += (fvf & 0x040) ? "    o.d0 = vin.v3;\n" : "    o.d0 = vec4f(1.0, 1.0, 1.0, 1.0);\n";
    s += (fvf & 0x080) ? "    o.d1 = vin.v4;\n" : "    o.d1 = vec4f(0.0, 0.0, 0.0, 0.0);\n";
    for (int st = 0; st < 4; st++) {
        DWORD idx = key.texIndex[st];
        switch (key.texGen[st]) {
        case 1: Add(s, "    var tc%d = vec4f(en, 1.0);\n", st); break;
        case 2: Add(s, "    var tc%d = vec4f(eye, 1.0);\n", st); break;
        case 3: Add(s, "    var tc%d = vec4f(reflect(normalize(eye), en), 1.0);\n", st); break;
        case 4:
            Add(s, "    var tc%d: vec4f; { let r = reflect(normalize(eye), en); let m = 2.0 * sqrt(r.x * r.x + r.y * r.y"
                   " + (r.z + 1.0) * (r.z + 1.0)); tc%d = vec4f(r.x / m + 0.5, -r.y / m + 0.5, 0.0, 1.0); }\n", st, st);
            break;
        default:
            if (idx < texCount) {
                static const char *kFill[4] = {"vin.v%u.xy, 1.0, 0.0", "vin.v%u.xyz, 1.0", "vin.v%u",
                                               "vin.v%u.x, 1.0, 0.0, 0.0"};
                char e[64];
                snprintf(e, sizeof e, kFill[(fvf >> (16 + 2 * idx)) & 3], (unsigned)(9 + idx));
                Add(s, "    var tc%d = vec4f(%s);\n", st, e);
            } else
                Add(s, "    var tc%d = vec4f(0.0, 0.0, 0.0, 1.0);\n", st);
            break;
        }
        DWORD tt = key.texTransform[st], n = tt & 7;
        if (n) {
            Add(s, "    { var t = tc%d; t = t.x * vsc.xd[%d] + t.y * vsc.xd[%d] + t.z * vsc.xd[%d] + t.w * vsc.xd[%d];\n", st,
                12 + 4 * st, 13 + 4 * st, 14 + 4 * st, 15 + 4 * st);
            if (tt & 0x80)
                Add(s, "      tc%d = vec4f(t.xy, 0.0, t.%c); }\n", st, "xxyzw"[n]);
            else
                Add(s, "      tc%d = vec4f(t.xyz, 1.0); }\n", st);
        }
        Add(s, "    o.t%d = tc%d;\n", st, st);
    }
    if (key.fog == 2)
        s += "    o.fog = vec4f(length(eye));\n";
    else if (key.fog == 1)
        s += "    o.fog = vec4f(abs(eye.z));\n";
    else
        s += "    o.fog = vec4f(0.0, 0.0, 0.0, 0.0);\n";
    s += "    return o;\n}\n";
    return s;
}

// ---- pixel shader resources ----
namespace {

void WPixelResources(std::string &s, const uint8_t texType[4])
{
    s += kWPSConstants;
    for (int i = 0; i < 4; i++) {
        Add(s, "@group(0) @binding(%d) var tex%d: %s;\n", 2 + i, i,
            texType[i] == 2 ? "texture_cube<f32>" : "texture_2d<f32>");
        Add(s, "@group(0) @binding(%d) var smp%d: sampler;\n", 6 + i, i);
    }
}

void WAlphaTest(std::string &s, uint8_t alphaFunc, const char *var)
{
    if (!alphaFunc)
        return;
    static const char *kCmp[8] = {"false", "<", "==", "<=", ">", "!=", ">=", "true"};
    int f = alphaFunc - 1;
    if (f == 0)
        s += "    discard;\n";
    else if (f != 7)
        Add(s, "    if (!(round(%s.a * 255.0) %s psc.alphaRef.x)) { discard; }\n", var, kCmp[f]);
}

std::string WArg(uint8_t a, bool alpha)
{
    static const char *kSrc[8] = {"diffuse", "cur", "tex", "tfactor", "specular", "temp", "vec4f(0.0, 0.0, 0.0, 0.0)",
                                  "vec4f(0.0, 0.0, 0.0, 0.0)"};
    std::string v = kSrc[a & 7];
    if (a & 0x20)
        v = "(" + v + ").aaaa";
    if (a & 0x10)
        v = "(1.0 - " + v + ")";
    return v + (alpha ? ".a" : ".rgb");
}

std::string WOp(uint8_t op, const std::string &a0, const std::string &a1, const std::string &a2, bool alpha)
{
    switch (op) {
    case 2: return a1;
    case 3: return a2;
    case 4: return a1 + " * " + a2;
    case 5: return "2.0 * " + a1 + " * " + a2;
    case 6: return "4.0 * " + a1 + " * " + a2;
    case 7: return a1 + " + " + a2;
    case 8: return a1 + " + " + a2 + " - 0.5";
    case 9: return "2.0 * (" + a1 + " + " + a2 + " - 0.5)";
    case 10: return a1 + " - " + a2;
    case 11: return a1 + " + " + a2 + " - " + a1 + " * " + a2;
    case 12: return "mix(" + a2 + ", " + a1 + ", diffuse.a)";
    case 13: return "mix(" + a2 + ", " + a1 + ", cur.a)";
    case 14: return "mix(" + a2 + ", " + a1 + ", tex.a)";
    case 15: return "mix(" + a2 + ", " + a1 + ", tfactor.a)";
    case 16: return a1 + " + " + a2 + " * (1.0 - tex.a)";
    case 17: return a1;
    case 18: return alpha ? a1 : a1 + " + " + a1.substr(0, a1.size() - 4) + ".a * " + a2;
    case 19: return alpha ? a1 + " * " + a2 : a1 + " * " + a2 + " + " + a1.substr(0, a1.size() - 4) + ".a";
    case 20: return alpha ? a1 : "(1.0 - " + a1.substr(0, a1.size() - 4) + ".a) * " + a2 + " + " + a1;
    case 21: return alpha ? a1 : "(1.0 - " + a1 + ") * " + a2 + " + " + a1.substr(0, a1.size() - 4) + ".a";
    case 22: {
        // DOTPRODUCT3: the HLSL scalar swizzle `.xxx` becomes a vec3f(..) constructor
        std::string d = "saturate(4.0 * dot(" + a1.substr(0, a1.size() - (alpha ? 2 : 4)) + ".rgb - 0.5, " +
                        a2.substr(0, a2.size() - (alpha ? 2 : 4)) + ".rgb - 0.5))";
        return alpha ? d : "vec3f(" + d + ")";
    }
    case 23: return a0 + " + " + a1 + " * " + a2;
    case 24: return "mix(" + a2 + ", " + a1 + ", " + a0 + ")";
    default: return a1;
    }
}

} // namespace

std::string XFFPixelWgsl(const XFFPixelKey &key)
{
    uint8_t types[4];
    for (int i = 0; i < 4; i++)
        types[i] = key.stages[i].texType;
    std::string s;
    WPixelResources(s, types);
    s += kWVOut;
    s += "@fragment fn main(i: VOut) -> @location(0) vec4f {\n"
         "    let tfactor = psc.tfactor;\n"
         "    let diffuse = i.d0;\n    let specular = i.d1;\n    var cur = i.d0;\n    var temp = vec4f(0.0);\n"
         "    var tex = vec4f(0.0);\n";
    static const char *kT[4] = {"i.t0", "i.t1", "i.t2", "i.t3"};
    for (int st = 0; st < 4; st++) {
        const XFFStageKey &k2 = key.stages[st];
        if (k2.colorOp <= 1) {
            if (key.skipDisabled)
                continue;
            break;
        }
        char scale[48] = "";
        if (k2.linear)
            snprintf(scale, sizeof scale, " * psc.texScale[%d].xy", st);
        if (k2.texType == 2)
            Add(s, "    tex = textureSample(tex%d, smp%d, %s.xyz);\n", st, st, kT[st]);
        else if (k2.texType == 1 && k2.projected)
            Add(s, "    tex = textureSample(tex%d, smp%d, %s.xy / %s.w%s);\n", st, st, kT[st], kT[st], scale);
        else if (k2.texType == 1)
            Add(s, "    tex = textureSample(tex%d, smp%d, %s.xy%s);\n", st, st, kT[st], scale);
        else
            s += "    tex = vec4f(1.0, 1.0, 1.0, 1.0);\n";
        if (k2.alphaKill && k2.texType)
            s += "    if (tex.a == 0.0) { discard; }\n";
        std::string c0 = WArg(k2.colorArg0, false), c1 = WArg(k2.colorArg1, false), c2 = WArg(k2.colorArg2, false);
        std::string a0 = WArg(k2.alphaArg0, true), a1 = WArg(k2.alphaArg1, true), a2 = WArg(k2.alphaArg2, true);
        Add(s, "    { let rc: vec3f = %s;\n", WOp(k2.colorOp, c0, c1, c2, false).c_str());
        if (k2.alphaOp <= 1)
            s += "      let ra: f32 = cur.a;\n";
        else
            Add(s, "      let ra: f32 = %s;\n", WOp(k2.alphaOp, a0, a1, a2, true).c_str());
        Add(s, "      %s = saturate(vec4f(rc, ra)); }\n", (k2.resultArg & 7) == 5 ? "temp" : "cur");
    }
    if (key.specular)
        s += "    cur = vec4f(saturate(cur.rgb + specular.rgb), cur.a);\n";
    s += "    cur = vec4f(mix(psc.fogColor.rgb, cur.rgb, FogFactor(i.fog.x)), cur.a);\n";
    WAlphaTest(s, key.alphaFunc, "cur");
    s += "    return cur;\n}\n";
    return s;
}

// ---- register combiners ----
namespace {

const char *kWRegName[16] = {"zero", "c0", "c1", "fogc", "v0", "v1", "zero", "zero", "t0", "t1", "t2", "t3",
                             "r0", "r1", "sumv1r0", "prodef"};

// One combiner input (rgb: vec3f; alpha: f32) with its channel and mapping. HLSL's `max(v, 0.0)` widens the scalar,
// WGSL's built-ins do not: the zero is typed.
std::string WCombInput(DWORD in, bool alpha)
{
    DWORD reg = in & 0xF, chanAlpha = in & 0x10, map = (in >> 5) & 7;
    std::string v = kWRegName[reg];
    if (alpha)
        v += chanAlpha ? ".a" : ".b";
    else
        v += chanAlpha ? ".aaa" : ".rgb";
    const char *z = alpha ? "0.0" : "vec3f(0.0)";
    switch (map) {
    case 0: return "max(" + v + ", " + z + ")";
    case 1: return "(1.0 - saturate(" + v + "))";
    case 2: return "(2.0 * max(" + v + ", " + z + ") - 1.0)";
    case 3: return "(-2.0 * max(" + v + ", " + z + ") + 1.0)";
    case 4: return "(max(" + v + ", " + z + ") - 0.5)";
    case 5: return "(-max(" + v + ", " + z + ") + 0.5)";
    case 6: return v;
    default: return "(-" + v + ")";
    }
}

const char *WOutMap(DWORD mapping)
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

std::string WMapped(DWORD mapping, const std::string &v, bool alpha)
{
    char buf[512];
    snprintf(buf, sizeof buf, WOutMap(mapping), v.c_str());
    return std::string("clamp(") + buf + (alpha ? ", -1.0, 1.0)" : ", vec3f(-1.0), vec3f(1.0))");
}

void WCombinerHalf(std::string &s, int stage, DWORD inputs, DWORD outputs, bool alpha, bool muxMsb)
{
    std::string A = WCombInput(inputs >> 24, alpha), B = WCombInput(inputs >> 16, alpha);
    std::string C = WCombInput(inputs >> 8, alpha), D = WCombInput(inputs, alpha);
    DWORD cdDest = outputs & 0xF, abDest = (outputs >> 4) & 0xF, sumDest = (outputs >> 8) & 0xF;
    DWORD flags = outputs >> 12;
    bool cdDot = flags & 1, abDot = flags & 2, mux = flags & 4;
    DWORD mapping = (flags >> 3) & 7;
    const char *t = alpha ? "f32" : "vec3f";
    const char *sfx = alpha ? "a" : "c";
    Add(s, "    { // stage %d %s\n", stage, alpha ? "alpha" : "rgb");
    if (abDot && !alpha)
        Add(s, "      let ab%s: %s = vec3f(dot(%s, %s));\n", sfx, t, A.c_str(), B.c_str());
    else
        Add(s, "      let ab%s: %s = %s * %s;\n", sfx, t, A.c_str(), B.c_str());
    if (cdDot && !alpha)
        Add(s, "      let cd%s: %s = vec3f(dot(%s, %s));\n", sfx, t, C.c_str(), D.c_str());
    else
        Add(s, "      let cd%s: %s = %s * %s;\n", sfx, t, C.c_str(), D.c_str());
    if (mux)
        Add(s, "      let sm%s: %s = select(ab%s, cd%s, r0.a %s);\n", sfx, t, sfx, sfx, muxMsb ? ">= 0.5" : "> 0.0");
    else
        Add(s, "      let sm%s: %s = ab%s + cd%s;\n", sfx, t, sfx, sfx);
    std::string ab = WMapped(mapping, std::string("ab") + sfx, alpha), cd = WMapped(mapping, std::string("cd") + sfx, alpha);
    std::string sm = WMapped(mapping, std::string("sm") + sfx, alpha);
    Add(s, "      let oab: %s = %s; let ocd: %s = %s; let osm: %s = %s;\n", t, ab.c_str(), t, cd.c_str(), t, sm.c_str());
    auto store = [&](DWORD dest, const char *val) {
        if (!dest || dest == 6 || dest == 7)
            return;
        if (alpha)
            Add(s, "      w_%s.a = %s;\n", kWRegName[dest], val);
        else   // .rgb store: WGSL writes one component at a time, so rebuild the vector
            Add(s, "      w_%s = vec4f(%s, w_%s.a);\n", kWRegName[dest], val, kWRegName[dest]);
    };
    store(abDest, "oab");
    store(cdDest, "ocd");
    store(sumDest, "osm");
    if (!alpha && (flags & 0x80) && abDest)
        Add(s, "      w_%s.a = oab.b;\n", kWRegName[abDest]);
    if (!alpha && (flags & 0x40) && cdDest)
        Add(s, "      w_%s.a = ocd.b;\n", kWRegName[cdDest]);
    s += "    }\n";
}

std::string CombinerWgsl(const XCombinerKey &key)
{
    const D3DPIXELSHADERDEF &d = key.def;
    std::string s;
    WPixelResources(s, key.texType);
    s += kWVOut;
    s += "@fragment fn main(i: VOut) -> @location(0) vec4f {\n"
         "    let zero = vec4f(0.0, 0.0, 0.0, 0.0);\n"
         "    var v0 = i.d0;\n    var v1 = i.d1;\n"
         "    var fogc = vec4f(psc.fogColor.rgb, FogFactor(i.fog.x));\n"
         "    var t0 = zero;\n    var t1 = zero;\n    var t2 = zero;\n    var t3 = zero;\n"
         "    var r0 = zero;\n    var r1 = zero;\n    var c0 = zero;\n    var c1 = zero;\n";
    static const char *kT[4] = {"i.t0", "i.t1", "i.t2", "i.t3"};
    for (int st = 0; st < 4; st++) {
        DWORD mode = (d.PSTextureModes >> (st * 5)) & 0x1F;
        char scale[48] = "";
        if (key.linear[st])
            snprintf(scale, sizeof scale, " * psc.texScale[%d].xy", st);
        int in = st == 1 ? 0 : st == 2 ? (int)((d.PSInputTexture >> 16) & 1) : (int)((d.PSInputTexture >> 20) & 3);
        switch (mode) {
        case 0: break;
        case 4: Add(s, "    t%d = saturate(%s);\n", st, kT[st]); break;
        case 5: Add(s, "    if (any(%s < vec4f(0.0))) { discard; }\n", kT[st]); break;
        case 3: case 14:
            if (key.texType[st] == 2)
                Add(s, "    t%d = textureSample(tex%d, smp%d, %s.xyz);\n", st, st, st, kT[st]);
            break;
        case 6: case 7:
            if (st == 0 || key.texType[st] != 1)
                break;
            Add(s, "    { let dsdt = vec2f(dot(t%d.rg, psc.bumpEnv[%d].xz), dot(t%d.rg, psc.bumpEnv[%d].yw));\n", in, st, in,
                st);
            Add(s, "      t%d = textureSample(tex%d, smp%d, (%s.xy + dsdt)%s);\n", st, st, st, kT[st], scale);
            if (mode == 7)
                Add(s, "      t%d = vec4f(t%d.rgb * saturate(t%d.b * psc.bumpLum[%d].x + psc.bumpLum[%d].y), t%d.a);\n", st,
                    st, in, st, st, st);
            s += "    }\n";
            break;
        default:
            if (key.texType[st] == 1)
                Add(s, "    t%d = textureSample(tex%d, smp%d, %s.xy / select(%s.w, 1.0, %s.w == 0.0)%s);\n", st, st, st,
                    kT[st], kT[st], kT[st], scale);
            else if (key.texType[st] == 2)
                Add(s, "    t%d = textureSample(tex%d, smp%d, %s.xyz);\n", st, st, st, kT[st]);
            break;
        }
        DWORD sg = key.signedTex[st];
        if (sg && mode != 0 && mode != 4 && mode != 5) {
            if (sg & 0x10)
                Add(s, "    t%d = vec4f(clamp((t%d.rg * 255.0 - 128.0) / 127.0, vec2f(-1.0), vec2f(1.0)), t%d.b, t%d.a);\n",
                    st, st, st, st);
            static const char kCh[4] = {'r', 'g', 'b', 'a'};
            for (int ch = 0; ch < 4; ch++)
                if ((sg & (1u << ch)) && !((sg & 0x10) && ch < 2))
                    Add(s, "    { let x = t%d.%c * 255.0; t%d.%c = select(x, x - 256.0, x >= 127.5) / 127.0; }\n", st,
                        kCh[ch], st, kCh[ch]);
        }
    }
    s += "    r0.a = t0.a;\n";
    DWORD stages = d.PSCombinerCount & 0xFF, cflags = d.PSCombinerCount >> 8;
    if (stages > 8)
        stages = 8;
    bool muxMsb = (cflags & 1) != 0;
    for (DWORD st = 0; st < stages; st++) {
        Add(s, "    c0 = psc.pc0[%u]; c1 = psc.pc1[%u];\n", (cflags & 0x10) ? st : 0, (cflags & 0x100) ? st : 0);
        s += "    {\n"
             "    var w_zero = zero;\n    var w_c0 = c0;\n    var w_c1 = c1;\n    var w_fogc = fogc;\n"
             "    var w_v0 = v0;\n    var w_v1 = v1;\n    var w_t0 = t0;\n    var w_t1 = t1;\n    var w_t2 = t2;\n"
             "    var w_t3 = t3;\n    var w_r0 = r0;\n    var w_r1 = r1;\n    var w_sumv1r0 = zero;\n"
             "    var w_prodef = zero;\n    let sumv1r0 = zero;\n    let prodef = zero;\n";
        WCombinerHalf(s, (int)st, d.PSRGBInputs[st], d.PSRGBOutputs[st], false, muxMsb);
        WCombinerHalf(s, (int)st, d.PSAlphaInputs[st], d.PSAlphaOutputs[st], true, muxMsb);
        s += "    v0 = w_v0; v1 = w_v1; t0 = w_t0; t1 = w_t1; t2 = w_t2; t3 = w_t3; r0 = w_r0; r1 = w_r1; }\n";
    }
    DWORD abcd = d.PSFinalCombinerInputsABCD, efg = d.PSFinalCombinerInputsEFG;
    s += "    c0 = psc.fc0; c1 = psc.fc1;\n";
    if (!abcd && !efg) {
        s += "    var result = r0;\n";
    } else {
        DWORD fflags = efg & 0xFF;
        // declared first, then assigned: a key whose E / F / sum inputs name prodef / sumv1r0 reads them as 0 (HLSL
        // reads them uninitialised inside their own initialiser; the hardware has no such inputs)
        s += "    var prodef = zero;\n    var sumv1r0 = zero;\n";
        Add(s, "    prodef = vec4f(%s * %s, 0.0);\n", WCombInput(efg >> 24, false).c_str(),
            WCombInput(efg >> 16, false).c_str());
        Add(s, "    sumv1r0 = vec4f(%s(%s + %s), 0.0);\n", (fflags & 0x80) ? "saturate" : "",
            (fflags & 0x40) ? "(1.0 - v1.rgb)" : "v1.rgb", (fflags & 0x20) ? "(1.0 - r0.rgb)" : "r0.rgb");
        auto fin = [&](DWORD in) { return WCombInput(in & 0x3F, false); };
        Add(s, "    let fa: vec3f = %s;\n    let fb: vec3f = %s;\n    let fc: vec3f = %s;\n    let fd: vec3f = %s;\n",
            fin(abcd >> 24).c_str(), fin(abcd >> 16).c_str(), fin(abcd >> 8).c_str(), fin(abcd).c_str());
        Add(s, "    var result = vec4f(saturate(fa * fb + (1.0 - fa) * fc + fd), saturate(%s));\n",
            WCombInput((efg >> 8) & 0x3F, true).c_str());
    }
    WAlphaTest(s, key.alphaFunc, "result");
    s += "    return result;\n}\n";
    return s;
}

} // namespace

std::string XCombinerWgsl(const XCombinerKey &key) { return CombinerWgsl(key); }

// ---- $B3_WGSL_DUMP=<dir> ----
// Every shader the game makes, as <hash>.<vs|ps>.hlsl + .wgsl (the hash is the shader cache's name of the HLSL, so
// the pair is keyed like the .spv). tools/wgslcheck.py validates the folder.
static void WgslFuzz(const char *dir);

bool XWgslDumpEnabled()
{
    static int s_on = -1;
    if (s_on < 0) {
        const char *e = getenv("B3_WGSL_DUMP");
        s_on = e && *e ? 1 : 0;
        const char *fz = getenv("B3_WGSL_FUZZ");
        if (fz && *fz) {
            WgslFuzz(fz);
            s_on = 1;
        }
    }
    return s_on != 0;
}

// $B3_WGSL_FUZZ=<dir> (also needs a first shader to be created: the game running): WGSL of random keys / microcode in
// the whole field space (random vertex programs of 1-8 instructions, fixed-function vertex and pixel keys, random
// register-combiner definitions), written as fuzz_<kind>_<n>.<vs|ps>.wgsl for tools/wgslcheck.py: paths the scenes do
// not reach. Deterministic (fixed seed); $B3_WGSL_FUZZ_N = shaders per kind (default 1500).
static uint32_t s_fuzzState;
static uint32_t FuzzRand()
{
    s_fuzzState = s_fuzzState * 1664525u + 1013904223u;
    return s_fuzzState >> 8 ^ (s_fuzzState << 16);
}

static void FuzzWrite(const char *dir, const char *kind, int n, const char *stage, const std::string &wgsl)
{
    char name[256];
    snprintf(name, sizeof name, "%s/fuzz_%s_%05d.%s.wgsl", dir, kind, n, stage);
    if (FILE *f = fopen(name, "wb")) {
        fwrite(wgsl.data(), 1, wgsl.size(), f);
        fclose(f);
    }
}

static void WgslFuzz(const char *dir)
{
    const char *ne = getenv("B3_WGSL_FUZZ_N");
    int count = ne && atoi(ne) > 0 ? atoi(ne) : 1500;
    s_fuzzState = 12345;
    for (int n = 0; n < count; n++) {
        XVertexShader vs;
        memset(&vs.attrs, 0, sizeof vs.attrs);
        for (int i = 0; i < 16; i++) {
            vs.attrs[i].stream = (uint8_t)(FuzzRand() & 3);
            vs.attrs[i].type = (FuzzRand() & 3) == 0 ? 0x16 : 0x02;
            vs.attrs[i].offset = (uint16_t)(i * 16);
        }
        int ninst = 1 + (int)(FuzzRand() % 8);
        for (int k = 0; k < ninst; k++) {
            DWORD d[4] = {0, FuzzRand(), FuzzRand(), FuzzRand()};
            // bias towards the interesting space: ILU 0-7, MAC 0-13, mux 1-3, "to o" outputs of the known range
            d[1] = (d[1] & ~(7u << 25 | 15u << 21)) | ((FuzzRand() & 7) << 25) | ((FuzzRand() % 15) << 21);
            if (FuzzRand() & 1)
                d[3] |= 1u << 11;
            if (k == ninst - 1)
                d[3] |= 1;
            else
                d[3] &= ~1u;
            vs.program.insert(vs.program.end(), d, d + 4);
        }
        FuzzWrite(dir, "vp", n, "vs", XVertexProgramWgsl(vs));
        if (n < 20) {
            XWgslOptions noFlip;
            noFlip.flipY = false;
            FuzzWrite(dir, "vpnf", n, "vs", XVertexProgramWgsl(vs, noFlip));
        }
    }
    for (int n = 0; n < count; n++) {
        XFFVertexKey k;
        memset(&k, 0, sizeof k);
        DWORD tex = FuzzRand() % 5;
        k.fvf = ((FuzzRand() & 1) ? 0x004 : 0x002) | ((FuzzRand() & 1) ? 0x010 : 0) | ((FuzzRand() & 1) ? 0x040 : 0) |
                ((FuzzRand() & 1) ? 0x080 : 0) | (tex << 8) | ((FuzzRand() & 0xFF) << 16);
        for (int st = 0; st < 4; st++) {
            k.texIndex[st] = (uint8_t)(FuzzRand() % 5);
            k.texTransform[st] = (uint8_t)((FuzzRand() % 5) | ((FuzzRand() & 1) ? 0x80 : 0));
            k.texGen[st] = (uint8_t)(FuzzRand() % 5);
        }
        k.fog = (uint8_t)(FuzzRand() % 3);
        FuzzWrite(dir, "ffv", n, "vs", XFFVertexWgsl(k));
    }
    for (int n = 0; n < count; n++) {
        XFFPixelKey k;
        memset(&k, 0, sizeof k);
        for (int st = 0; st < 4; st++) {
            XFFStageKey &s = k.stages[st];
            s.colorOp = (uint8_t)(FuzzRand() % 27);
            s.alphaOp = (uint8_t)(FuzzRand() % 27);
            uint8_t *a[6] = {&s.colorArg0, &s.colorArg1, &s.colorArg2, &s.alphaArg0, &s.alphaArg1, &s.alphaArg2};
            for (int i = 0; i < 6; i++)
                *a[i] = (uint8_t)(FuzzRand() & 0x37);
            s.resultArg = (uint8_t)(FuzzRand() & 7);
            s.texType = (uint8_t)(FuzzRand() % 3);
            s.projected = (uint8_t)(FuzzRand() & 1);
            s.alphaKill = (uint8_t)(FuzzRand() & 1);
            s.linear = (uint8_t)(FuzzRand() & 1);
        }
        k.alphaFunc = (uint8_t)(FuzzRand() % 9);
        k.specular = (uint8_t)(FuzzRand() & 1);
        k.skipDisabled = (uint8_t)(FuzzRand() & 1);
        FuzzWrite(dir, "ffp", n, "ps", XFFPixelWgsl(k));
    }
    for (int n = 0; n < count; n++) {
        XCombinerKey k;
        for (size_t i = 0; i < sizeof k; i++)
            ((uint8_t *)&k)[i] = (uint8_t)(FuzzRand() >> 3);
        for (int st = 0; st < 4; st++) {
            k.texType[st] = (uint8_t)(FuzzRand() % 3);
            k.linear[st] = (uint8_t)(FuzzRand() & 1);
            k.signedTex[st] = (uint8_t)(FuzzRand() & 0x1F);
        }
        k.alphaFunc = (uint8_t)(FuzzRand() % 9);
        // texture modes: mostly the real ones (0 none, 1-3, 4 pass-through, 5 clip, 6-7 bump)
        k.def.PSTextureModes = 0;
        for (int st = 0; st < 4; st++)
            k.def.PSTextureModes |= (FuzzRand() % 16) << (st * 5);
        FuzzWrite(dir, "comb", n, "ps", XCombinerWgsl(k));
    }
}

void XWgslDump(gfx::ShaderStage stage, const std::string &hlsl, const std::string &wgsl)
{
    const char *dir = getenv("B3_WGSL_DUMP");
    if (!dir || !*dir)
        return;
    std::string name = gfx::ShaderCacheName(stage, hlsl.c_str(), true);
    std::string base = std::string(dir) + "/" + name + (stage == gfx::STAGE_VERTEX ? ".vs" : ".ps");
    for (int k = 0; k < 2; k++) {
        const std::string &text = k ? wgsl : hlsl;
        FILE *f = fopen((base + (k ? ".wgsl" : ".hlsl")).c_str(), "wb");
        if (!f)
            return;
        fwrite(text.data(), 1, text.size(), f);
        fclose(f);
    }
}
