// PC port: internals of the Xbox D3D8 emulation (port/xd3d/*.cpp), shared between its files.
//
// port/xd3d keeps the Xbox semantics: resource headers with the Xbox layouts and a physical Data (contiguous
// memory, port/include/port/contiguous.h), D3D's render / texture-stage state arrays at their Xbox addresses
// (D3D__RenderState, D3D__TextureState: absolute symbols shared with the game's names), Xbox vertex-shader
// microcode and declarations, register-combiner pixel shaders. Draws become port/gfx calls (draw.cpp); the
// backend never sees an Xbox type.
#pragma once

#include <xtl.h>
#include <xgraphics.h>
#include <port/contiguous.h>

#include "../gfx/gfx.h"

#include <stdint.h>
#include <string>
#include <vector>

// ---- Xbox header encodings ----
enum {
    D3DCOMMON_REFCOUNT_MASK = 0x0000FFFF,   // the others are in port/include/xbox/xd3d8.h
    D3DCOMMON_TYPE_PALETTE = 0x00030000,
    D3DCOMMON_TYPE_TEXTURE = 0x00040000,
    D3DCOMMON_TYPE_SURFACE = 0x00050000,
    D3DCOMMON_INTREFCOUNT_1 = 0x00080000,
};

// Xbox D3DFORMAT values used by the converters (port/include/xbox/xd3d8.h names the ones the game uses).
enum XFormat : uint32_t {
    XF_L8 = 0x00, XF_AL8 = 0x01, XF_A1R5G5B5 = 0x02, XF_X1R5G5B5 = 0x03, XF_A4R4G4B4 = 0x04, XF_R5G6B5 = 0x05,
    XF_A8R8G8B8 = 0x06, XF_X8R8G8B8 = 0x07, XF_P8 = 0x0B, XF_DXT1 = 0x0C, XF_DXT3 = 0x0E, XF_DXT5 = 0x0F,
    XF_LIN_A1R5G5B5 = 0x10, XF_LIN_R5G6B5 = 0x11, XF_LIN_A8R8G8B8 = 0x12, XF_LIN_L8 = 0x13, XF_LIN_R8B8 = 0x16,
    XF_LIN_G8B8 = 0x17, XF_A8 = 0x19, XF_A8L8 = 0x1A, XF_LIN_AL8 = 0x1B, XF_LIN_X1R5G5B5 = 0x1C,
    XF_LIN_A4R4G4B4 = 0x1D, XF_LIN_X8R8G8B8 = 0x1E, XF_LIN_A8 = 0x1F, XF_LIN_A8L8 = 0x20, XF_YUY2 = 0x24,
    XF_UYVY = 0x25, XF_L6V5U5 = 0x27, XF_V8U8 = 0x28, XF_R8B8 = 0x29, XF_D24S8 = 0x2A, XF_F24S8 = 0x2B,
    XF_D16 = 0x2C, XF_F16 = 0x2D, XF_LIN_D24S8 = 0x2E, XF_LIN_F24S8 = 0x2F, XF_LIN_D16 = 0x30, XF_LIN_F16 = 0x31,
    XF_L16 = 0x32, XF_V16U16 = 0x33, XF_LIN_L16 = 0x35, XF_LIN_V16U16 = 0x36, XF_LIN_L6V5U5 = 0x37,
    XF_R6G5B5 = 0x38, XF_LIN_R6G5B5 = 0x39, XF_A8B8G8R8 = 0x3A, XF_B8G8R8A8 = 0x3B, XF_R8G8B8A8 = 0x3C,
    XF_LIN_A8B8G8R8 = 0x3F, XF_LIN_B8G8R8A8 = 0x40, XF_LIN_R8G8B8A8 = 0x41,
};

bool XIsLinear(DWORD fmt);
bool XIsDepth(DWORD fmt);
DWORD XBitsPerPixel(DWORD fmt);
inline DWORD XFormatOf(const D3DPixelContainer *p) { return (p->Format >> 8) & 0xFF; }
DWORD XWidthOf(const D3DPixelContainer *p);
DWORD XHeightOf(const D3DPixelContainer *p);
DWORD XPitchOf(const D3DPixelContainer *p);
inline DWORD XLevelsOf(const D3DPixelContainer *p) { DWORD l = (p->Format >> 16) & 0xF; return l ? l : 1; }
inline bool XIsCube(const D3DPixelContainer *p) { return (p->Format & 4) != 0; }
DWORD XLevelBytes(DWORD fmt, DWORD w, DWORD h);
DWORD XTextureBytes(DWORD fmt, DWORD w, DWORD h, DWORD levels);   // one face
DWORD XFaceBytes(const D3DPixelContainer *p);                       // one face, cube-aligned
void XSetPixelHeader(D3DPixelContainer *p, DWORD type, DWORD w, DWORD h, DWORD levels, D3DFORMAT fmt, DWORD data,
                     DWORD pitch);
inline BYTE *XMem(DWORD data) { return (BYTE *)PortContiguousVirtual(data); }
DWORD XAllocMemory(DWORD bytes);
void XFreeMemory(DWORD data);

// ---- shader objects ----
enum { XD3D_MAX_PROGRAM = 136 };   // NV2A program slots

struct XVertexAttr {
    uint8_t stream;
    uint8_t type;      // D3DVSDT_* (0 = not in the declaration)
    uint16_t offset;
};

DWORD XVertexTypeBytes(DWORD type);   // of a D3DVSDT_* (state.cpp)

struct XVertexShader {
    bool live;
    XVertexAttr attrs[16];               // by vertex register
    std::vector<DWORD> program;          // 4 dwords per instruction (dword 0 unused)
    std::vector<DWORD> constLoads;       // D3DVSD_CONST tokens: address, count, then count * 4 dwords
    gfx::Shader shader;                  // translated (0 = not yet / failed)
    bool failed;
};

struct XPixelShader {
    bool live;
    D3DPIXELSHADERDEF def;
};

// ---- the recorded state ----
struct XD3DState {
    D3DPRESENT_PARAMETERS present;
    D3DSurface backBuffer, depthBuffer;
    D3DSurface *renderTarget, *depthStencil;
    D3DBaseTexture *textures[4];
    D3DPalette *palettes[4];
    DWORD vertexShader, pixelShader;
    D3DVertexBuffer *streams[16];
    UINT streamStrides[16];
    float vsConstants[192][4];
    // The combiners' constant colours (ARGB), as the hardware holds them: SetPixelShader loads the definition's,
    // SetPixelShaderConstant writes the stages of the current shader whose mapping names the register (state.cpp).
    DWORD psC0[8], psC1[8], psFinalC[2];
    D3DMATRIX transforms[16];
    D3DVIEWPORT8 viewport;
    D3DGAMMARAMP gamma;
    D3DTILE tiles[8];
    float screenOffsetX, screenOffsetY;
    D3DRECT scissor;                     // SetScissors (count 0 = none)
    bool scissorOn;
    float vertexData[16][4];             // SetVertexData* current values (the constant attributes)
    DWORD frame;                         // Swap count
    bool shotRequest;                    // write a screenshot at this frame's Swap ($B3_SPRITESHOT, draw.cpp)
    DWORD drawnVertices, drawCalls;      // totals
    DWORD pushBuffer[0x4000];            // BeginPush space
    std::vector<XVertexShader> vertexShaders;   // handle (i << 1) | 1
    std::vector<XPixelShader> pixelShaders;     // handle i << 1 (i >= 1)
    D3DMATERIAL8 material;               // the fixed-function light values: only kept (state.cpp)
    std::vector<D3DLIGHT8> lights;
    DWORD lightsOn;                      // bit i: LightEnable(i, TRUE)
};
extern XD3DState g_xd3d;

// device.cpp
void XSyncDeviceFields();
float XDepthScale();          // the depth buffer's largest value (screen-space z of the far plane)
void XUpdateViewportConstants();
void XViewportConstants(float *scale, float *offset);   // four values each: clip space -> pixels and depth values

// texcache.cpp: Xbox resources -> backend textures
gfx::Texture XTextureFor(D3DBaseTexture *t, D3DPalette *palette, bool *cube);
gfx::Texture XRenderTargetFor(D3DSurface *s, bool depth);
void XTextureCacheFrame();     // per-frame bookkeeping (eviction)
void XForgetResource(D3DResource *r);

// shadergen.cpp: HLSL generation
struct XFFVertexKey {
    DWORD fvf;
    uint8_t texIndex[4];        // D3DTSS_TEXCOORDINDEX (low bits) per stage
    uint8_t texTransform[4];    // D3DTSS_TEXTURETRANSFORMFLAGS: element count (1-4, 0 = off) | 0x80 projected
    uint8_t texGen[4];          // D3DTSS_TEXCOORDINDEX >> 16: 0 the vertex's set, 1 camera-space normal, 2 camera-space
                                // position, 3 camera-space reflection vector, 4 sphere map
    uint8_t fog;                // fog coordinate: 0 none, 1 eye-space depth (|z|), 2 eye-space distance (range fog)
    uint8_t pad[3];
};
struct XFFStageKey {
    uint8_t colorOp, colorArg0, colorArg1, colorArg2;
    uint8_t alphaOp, alphaArg0, alphaArg1, alphaArg2;
    uint8_t resultArg, texType, projected, alphaKill;   // texType: 0 none, 1 2D, 2 cube
    uint8_t linear;                                     // texel-unit coordinates (Xbox linear textures)
    uint8_t pad[3];
};
struct XFFPixelKey {
    XFFStageKey stages[4];
    uint8_t alphaFunc;          // 0 = alpha test off, else (D3DCMPFUNC & 7) + 1
    uint8_t specular;
    uint8_t skipDisabled;       // a DISABLE stage does not end the cascade (point sprites: stage 3 alone)
    uint8_t pad;
};
struct XCombinerKey {
    D3DPIXELSHADERDEF def;
    uint8_t texType[4];
    uint8_t linear[4];
    uint8_t signedTex[4];       // the stage's texture holds signed values (V8U8: stored biased by 128 per channel)
    uint8_t alphaFunc;
    uint8_t pad[3];
};
gfx::Shader XVertexProgramShader(XVertexShader &vs);
gfx::Shader XFFVertexShader(const XFFVertexKey &key);
gfx::Shader XFFPixelShader(const XFFPixelKey &key);
gfx::Shader XCombinerPixelShader(const XCombinerKey &key);

// shadergen_wgsl.cpp: the same four shader kinds as WGSL (docs/research/pc-port-web.md "Shaders: WGSL"). The
// emitters need no device; shadergen.cpp's creators call XWgslDump (if $B3_WGSL_DUMP=<dir>) with the HLSL they just
// built and the WGSL of the same key.
struct XWgslOptions {
    bool flipY = true;   // clip-space y negated at the end of every vertex shader (HLSL / Vulkan: y down; WebGPU: y up)
};
std::string XVertexProgramWgsl(const XVertexShader &vs, const XWgslOptions &opt = XWgslOptions());
std::string XFFVertexWgsl(const XFFVertexKey &key, const XWgslOptions &opt = XWgslOptions());
std::string XFFPixelWgsl(const XFFPixelKey &key);
std::string XCombinerWgsl(const XCombinerKey &key);
bool XWgslDumpEnabled();
void XWgslDump(gfx::ShaderStage stage, const std::string &hlsl, const std::string &wgsl);

// draw.cpp
void XDrawStats(DWORD *draws, unsigned long long *vertices);
void XSpriteSelfTest();   // $B3_SPRITETEST: a row of point sprites into the back buffer at each Swap
bool XDrawLogFrame();   // $B3_DRAWLOG names this frame: device.cpp logs clears and target changes too
gfx::Texture XTargetTexture(DWORD data, DWORD *w, DWORD *h);   // the render target at that Data, or 0 (texcache.cpp)
size_t XTargetList(DWORD *data, size_t max);                     // the Data of every colour render target (texcache.cpp)

// constant-buffer layouts (match shadergen.cpp's HLSL)
struct XVSConstants {
    float c[192][4];
    float xd[28][4];  // [0] (2/rtW, 2/rtH, 1/zScale, 0); [1..4] FF world*view*proj rows; [5] FF viewport
                      // (vpW/rtW, vpH/rtH, (2vpX+vpW)/rtW-1, (2vpY+vpH)/rtH-1); [6] (MinZ, MaxZ-MinZ);
                      // [7..10] FF world*view rows; [11] unused; [12 + 4t ..] texture stage t's transform rows
};
struct XPSConstants {
    float tfactor[4];
    float alphaRef[4];
    float c0[8][4];
    float c1[8][4];
    float fc0[4], fc1[4];
    float fog[4];
    float pad[4];
    float texScale[4][4];   // per stage: 1/width, 1/height of a linear texture (else 1, 1)
    float bumpEnv[4][4];    // per stage: D3DTSS_BUMPENVMAT00, 01, 10, 11
    float bumpLum[4][4];    // per stage: D3DTSS_BUMPENVLSCALE, LOFFSET
};
