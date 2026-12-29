// PC port: Xbox D3D8 state: render / texture-stage states, textures, transforms, viewport, streams, vertex and
// pixel shaders and their constants (port/xd3d/xd3d.h). Values are recorded; draw.cpp reads them at each draw.
#include "xd3d.h"

#include <port/xbedata.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- render and texture-stage state (D3D's own arrays, at their Xbox addresses) ----
extern "C" void WINAPI D3DDevice_SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    if ((DWORD)state < 0xA6)
        D3D__RenderState[state] = value;
}
extern "C" void WINAPI D3DDevice_SetRenderStateNotInline(D3DRENDERSTATETYPE state, DWORD value)
{
    D3DDevice_SetRenderState(state, value);
}
extern "C" void WINAPI D3DDevice_SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    if (stage < 4 && (DWORD)type < 32)
        D3D__TextureState[stage][type] = value;
}
extern "C" void WINAPI D3DDevice_SetTextureStageStateNotInline(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    D3DDevice_SetTextureStageState(stage, type, value);
}
extern "C" void WINAPI D3DDevice_SetTexture(DWORD stage, D3DBaseTexture *t)
{
    if (stage < 4)
        g_xd3d.textures[stage] = t;
}
extern "C" void WINAPI D3DDevice_SetPalette(DWORD stage, D3DPalette *p)
{
    if (stage < 4)
        g_xd3d.palettes[stage] = p;
}
extern "C" void WINAPI D3DDevice_SetTransform(D3DTRANSFORMSTATETYPE state, CONST D3DMATRIX *m)
{
    if ((DWORD)state < 16)
        g_xd3d.transforms[state] = *m;
}
extern "C" void WINAPI D3DDevice_GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *m)
{
    if ((DWORD)state < 16)
        *m = g_xd3d.transforms[state];
}
extern "C" void WINAPI D3DDevice_SetViewport(CONST D3DVIEWPORT8 *vp)
{
    g_xd3d.viewport = *vp;
    XUpdateViewportConstants();
}
extern "C" void WINAPI D3DDevice_GetViewport(D3DVIEWPORT8 *vp) { *vp = g_xd3d.viewport; }
// 0x355770: from clip space to pixels, what SetViewport puts into the two reserved constants
extern "C" void WINAPI D3DDevice_GetViewportOffsetAndScale(D3DVECTOR4 *offset, D3DVECTOR4 *scale)
{
    XViewportConstants(&scale->x, &offset->x);
}
// The fixed-function light source values: kept, but no draw uses them (no lighting in shadergen.cpp's fixed-function
// shaders; nothing in the game draws with D3DRS_LIGHTING on, draw.cpp reports it if something does).
extern "C" void WINAPI D3DDevice_SetMaterial(CONST D3DMATERIAL8 *m) { g_xd3d.material = *m; }
extern "C" HRESULT WINAPI D3DDevice_SetLight(DWORD index, CONST D3DLIGHT8 *light)
{
    if (index >= g_xd3d.lights.size())
        g_xd3d.lights.resize(index + 1);
    g_xd3d.lights[index] = *light;
    return S_OK;
}
extern "C" HRESULT WINAPI D3DDevice_LightEnable(DWORD index, BOOL enable)
{
    if (index >= g_xd3d.lights.size())
        g_xd3d.lights.resize(index + 1);
    if (index < 32)
        g_xd3d.lightsOn = enable ? g_xd3d.lightsOn | 1u << index : g_xd3d.lightsOn & ~(1u << index);
    return S_OK;
}
extern "C" void WINAPI D3DDevice_SetScissors(DWORD count, BOOL exclusive, CONST D3DRECT *rects)
{
    // one inclusive rectangle is all the game uses (src/cg1/render2d); exclusive scissors are not emulated
    g_xd3d.scissorOn = count > 0 && rects && !exclusive;
    if (g_xd3d.scissorOn)
        g_xd3d.scissor = rects[0];
}
extern "C" void WINAPI D3DDevice_SetScreenSpaceOffset(float x, float y)
{
    g_xd3d.screenOffsetX = x;
    g_xd3d.screenOffsetY = y;
    XUpdateViewportConstants();
}
extern "C" void WINAPI D3DDevice_GetScreenSpaceOffset(float *x, float *y)
{
    *x = g_xd3d.screenOffsetX;
    *y = g_xd3d.screenOffsetY;
}
extern "C" void WINAPI D3DDevice_SetStreamSource(UINT n, D3DVertexBuffer *vb, UINT stride)
{
    if (n < 16) {
        g_xd3d.streams[n] = vb;
        g_xd3d.streamStrides[n] = stride;
    }
}

// ---- vertex shaders ----
// Declaration tokens (D3DVSD_*): type in bits 29-31 -- 1 STREAM(n), 2 STREAMDATA (REG: data type bits 16-23,
// register bits 0-4; SKIP: bit 28, dword count bits 16-19; SKIPBYTES: bits 27-28, byte count bits 16-24),
// 3 TESSELLATOR, 4 CONSTMEM (count bits 25-28, address bits 0-7, then count * 4 dwords), 7 END (0xFFFFFFFF).
DWORD XVertexTypeBytes(DWORD type)
{
    DWORD count = (type >> 4) & 0xF, kind = type & 0xF;
    switch (kind) {
    case 0x2: return type == 0x72 ? 12 : count * 4;   // FLOAT1..4, FLOAT2H (3 floats)
    case 0x0: return 4;                               // D3DCOLOR (0x40)
    case 0x5: case 0x1: return count * 2;             // SHORTn, NORMSHORTn
    case 0x4: return count;                           // PBYTEn
    case 0x6: return 4;                               // NORMPACKED3
    default: return 0;
    }
}

static void ParseDeclaration(const DWORD *decl, XVertexShader &vs)
{
    if (!decl)
        return;
    DWORD stream = 0, offset = 0;
    for (int guard = 0; guard < 256; guard++) {
        DWORD t = *decl++;
        if (t == 0xFFFFFFFFu)
            break;
        switch (t >> 29) {
        case 0:
            break;   // NOP
        case 1:
            stream = t & 0xF;
            offset = 0;
            break;
        case 2:
            if (t & 0x10000000u) {
                if (t & 0x08000000u)
                    offset += (t >> 16) & 0x1FF;   // SKIPBYTES
                else
                    offset += ((t >> 16) & 0xF) * 4;   // SKIP
            } else {
                DWORD reg = t & 0x1F, type = (t >> 16) & 0xFF;
                if (reg < 16 && type != 0x02) {
                    vs.attrs[reg].stream = (uint8_t)stream;
                    vs.attrs[reg].type = (uint8_t)type;
                    vs.attrs[reg].offset = (uint16_t)offset;
                }
                offset += XVertexTypeBytes(type);
            }
            break;
        case 3:
            break;   // TESSELLATOR (not emulated)
        case 4: {
            DWORD count = (t >> 25) & 0xF;
            vs.constLoads.push_back(t & 0xFF);
            vs.constLoads.push_back(count);
            for (DWORD i = 0; i < count * 4; i++)
                vs.constLoads.push_back(decl[i]);
            decl += count * 4;
            break;
        }
        default:
            break;
        }
    }
}

extern "C" HRESULT WINAPI D3DDevice_CreateVertexShader(CONST DWORD *decl, CONST DWORD *function, DWORD *handle, DWORD)
{
    XVertexShader vs = XVertexShader();
    vs.live = true;
    ParseDeclaration(decl, vs);
    if (function) {
        // microcode words that look like code addresses were rewritten at start-up (port/include/port/xbedata.h)
        PortXbeRestoreWords(function, 4);
        DWORD header = function[0], type = header & 0xFFFF, count = header >> 16;
        if (type != 0x2078 && type != 0x7778 && type != 0x7378)
            fprintf(stderr, "deburn3: xd3d: vertex shader header 0x%08lX not understood\n", (unsigned long)header);
        if (count > XD3D_MAX_PROGRAM)
            count = XD3D_MAX_PROGRAM;
        if (unsigned n = PortXbeRestoreWords(function, 4 + count * 16))
            if (getenv("B3_SHADERLOG"))
                fprintf(stderr, "deburn3: xd3d: vertex program %p: %u words restored\n", (const void *)function, n);
        vs.program.assign(function + 1, function + 1 + count * 4);
    }
    g_xd3d.vertexShaders.push_back(vs);
    *handle = ((DWORD)(g_xd3d.vertexShaders.size() - 1) << 1) | 1;   // odd: a programmable shader (FVFs are even)
    return S_OK;
}
extern "C" void WINAPI D3DDevice_DeleteVertexShader(DWORD h)
{
    DWORD i = h >> 1;
    if ((h & 1) && i < g_xd3d.vertexShaders.size())
        g_xd3d.vertexShaders[i].live = false;   // the backend shader stays cached
}
extern "C" void WINAPI D3DDevice_SetVertexShader(DWORD h)
{
    g_xd3d.vertexShader = h;
    DWORD i = h >> 1;
    if ((h & 1) && i < g_xd3d.vertexShaders.size()) {
        const std::vector<DWORD> &c = g_xd3d.vertexShaders[i].constLoads;
        for (size_t k = 0; k + 1 < c.size();) {   // the declaration's D3DVSD_CONST loads
            DWORD addr = c[k], count = c[k + 1];
            if (addr + count <= 192)
                memcpy(g_xd3d.vsConstants[addr], &c[k + 2], count * 16);
            k += 2 + count * 4;
        }
    }
}

// ---- pixel shaders ----
extern "C" void WINAPI D3DDevice_CreatePixelShader(CONST D3DPIXELSHADERDEF *def, DWORD *handle)
{
    XPixelShader ps = XPixelShader();
    ps.live = true;
    if (def) {
        PortXbeRestoreWords(def, sizeof *def);   // see D3DDevice_CreateVertexShader
        ps.def = *def;
    }
    g_xd3d.pixelShaders.push_back(ps);
    *handle = (DWORD)(g_xd3d.pixelShaders.size() - 1) << 1;
}
extern "C" void WINAPI D3DDevice_DeletePixelShader(DWORD h)
{
    if (h && (h >> 1) < g_xd3d.pixelShaders.size())
        g_xd3d.pixelShaders[h >> 1].live = false;   // the backend shader stays cached
}
extern "C" void WINAPI D3DDevice_SetPixelShader(DWORD h)
{
    g_xd3d.pixelShader = h;
    // D3DRS_PSTEXTUREMODES follows the shader (RenderWare's cache reads it back: src/renderware/driver/xbox/xbrendst.c)
    DWORD i = h >> 1;
    if (h && i < g_xd3d.pixelShaders.size()) {
        // Every call loads the definition's constants into the combiners (0x34E8CA: PSConstant0 / 1, 0x34E8F7: the
        // final combiner's). Nothing an earlier SetPixelShaderConstant wrote survives: the car glass 0x3E8378 maps
        // register 5 but the game never sets it there, so its tint is the definition's 0x4DE5B2E5. Until 2026-12-24
        // the port kept the registers and the glass took RenderBloom's c5, whose w the game leaves unset.
        const D3DPIXELSHADERDEF &d = g_xd3d.pixelShaders[i].def;
        D3D__RenderState[0x88] = d.PSTextureModes;
        memcpy(g_xd3d.psC0, d.PSConstant0, sizeof g_xd3d.psC0);
        memcpy(g_xd3d.psC1, d.PSConstant1, sizeof g_xd3d.psC1);
        g_xd3d.psFinalC[0] = d.PSFinalCombinerConstant0;
        g_xd3d.psFinalC[1] = d.PSFinalCombinerConstant1;
    } else {
        D3D__RenderState[0x88] = 0;
    }
}

// ---- constants ----
static void VSConst(INT reg, CONST void *data, DWORD count)
{
    reg += 96;   // the public range -96..95 starts at hardware register 0
    if (reg >= 0 && reg + (INT)count <= 192)
        memcpy(g_xd3d.vsConstants[reg], data, count * 16);
}
extern "C" void WINAPI D3DDevice_SetVertexShaderConstant(INT reg, CONST void *data, DWORD count) { VSConst(reg, data, count); }
// d3d8ltcg's fastcall forms (0x34F8F0 for 4 registers) are what the public inline calls after adding 96: ECX is
// the hardware register (0..191), stored straight into the NV2A constant-load method. The game calls them by name
// with 0x60..0x78 (hardware c0..c24: the view-projection at 0x70); adding 96 again dropped every one of them.
static void VSConstHw(INT reg, CONST void *data, DWORD count)
{
    if (reg >= 0 && reg + (INT)count <= 192)
        memcpy(g_xd3d.vsConstants[reg], data, count * 16);
}
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(INT reg, CONST void *data) { VSConstHw(reg, data, 1); }
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1Fast(INT reg, CONST void *data) { VSConstHw(reg, data, 1); }
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data) { VSConstHw(reg, data, 4); }
// The NotInlineFast forms take the hardware register (0..191) and a count of DWORDs (meshinstances.cpp passes
// 12 for three registers; the 2D library 8 for two at 0xBE).
extern "C" void __fastcall D3DDevice_SetVertexShaderConstantNotInlineFast(INT reg, CONST void *data, DWORD dwords)
{
    if (reg >= 0 && reg * 4 + (INT)dwords <= 192 * 4)
        memcpy(g_xd3d.vsConstants[reg], data, dwords * 4);
}
void __fastcall D3D_SetVSConstNotInlineFast(int reg, const void *data, int dwords)
{
    D3DDevice_SetVertexShaderConstantNotInlineFast(reg, data, (DWORD)dwords);
}
extern "C" void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count)
{
    // 0x34E9A0: each register becomes an ARGB colour (clamped to 0..1, x 255, rounded to nearest; a NaN gives 1, as
    // minps does) and goes to every stage of the current shader whose mapping nibble equals the register (0xF too).
    DWORD s = g_xd3d.pixelShader >> 1;
    if (!g_xd3d.pixelShader || s >= g_xd3d.pixelShaders.size())
        return;
    const D3DPIXELSHADERDEF &d = g_xd3d.pixelShaders[s].def;
    const float *f = (const float *)data;
    for (DWORD r = reg; r < reg + count && r < 16; r++, f += 4) {
        DWORD b[4];
        for (int k = 0; k < 4; k++) {
            float v = f[k] < 1.0f ? f[k] : 1.0f;
            b[k] = (DWORD)lrintf((v > 0.0f ? v : 0.0f) * 255.0f);
        }
        DWORD argb = b[3] << 24 | b[0] << 16 | b[1] << 8 | b[2];
        for (int st = 0; st < 8; st++) {
            if ((d.PSC0Mapping >> (4 * st) & 0xF) == r)
                g_xd3d.psC0[st] = argb;
            if ((d.PSC1Mapping >> (4 * st) & 0xF) == r)
                g_xd3d.psC1[st] = argb;
        }
        if ((d.PSFinalCombinerConstants & 0xF) == r)
            g_xd3d.psFinalC[0] = argb;
        if ((d.PSFinalCombinerConstants >> 4 & 0xF) == r)
            g_xd3d.psFinalC[1] = argb;
    }
}
