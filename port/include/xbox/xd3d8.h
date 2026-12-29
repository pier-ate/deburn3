// PC-port shim: the Xbox D3D8 API surface the game uses (docs/research/pc-port.md), implemented later by
// port/xd3d on the backend interface. Our own declarations: names, values and layouts are the Xbox ones (game
// structs embed these types at fixed offsets, and game tables hold the raw state values), written only for what
// tools/portbuild.py reports as used. Add to it from build/reports/portbuild_idents.tsv.
#pragma once
#define _D3D8_H_   // the XDK header's guard: game headers test it before declaring D3D functions themselves

#include <windows.h>

typedef DWORD D3DCOLOR;

// ---- enums (Xbox values) ----
typedef enum _D3DFORMAT {
    D3DFMT_X1R5G5B5 = 0x03,
    D3DFMT_A8R8G8B8 = 0x06,
    D3DFMT_X8R8G8B8 = 0x07,
    D3DFMT_LIN_X1R5G5B5 = 0x1C,
    D3DFMT_LIN_X8R8G8B8 = 0x1E,
    D3DFMT_LIN_D24S8 = 0x2E,
    D3DFMT_R5G6B5 = 0x05,
    D3DFMT_P8 = 0x0B,
    D3DFMT_DXT1 = 0x0C,
    D3DFMT_LIN_R5G6B5 = 0x11,
    D3DFMT_LIN_A8R8G8B8 = 0x12,
    D3DFMT_V8U8 = 0x28,
    D3DFMT_A1R5G5B5 = 0x02,
    D3DFMT_LIN_A1R5G5B5 = 0x10,
    D3DFMT_DXT3 = 0x0E,
    D3DFMT_DXT5 = 0x0F,
    D3DFMT_D24S8 = 0x2A,
    D3DFMT_F24S8 = 0x2B,
    D3DFMT_D16 = 0x2C,
    D3DFMT_LIN_F24S8 = 0x2F,
    D3DFMT_LIN_D16 = 0x30,
    D3DFMT_FORCE_DWORD = 0x7fffffff
} D3DFORMAT;

typedef enum _D3DRENDERSTATETYPE {
    D3DRS_ZFUNC = 57,
    D3DRS_ALPHAFUNC = 58,
    D3DRS_ALPHABLENDENABLE = 59,
    D3DRS_ALPHATESTENABLE = 60,
    D3DRS_ALPHAREF = 61,
    D3DRS_SRCBLEND = 62,
    D3DRS_DESTBLEND = 63,
    D3DRS_ZWRITEENABLE = 64,
    D3DRS_DITHERENABLE = 65,
    D3DRS_SHADEMODE = 66,
    D3DRS_COLORWRITEENABLE = 67,
    D3DRS_BLENDOP = 74,
    D3DRS_BLENDCOLOR = 75,
    D3DRS_SWATHWIDTH = 76,
    D3DRS_POLYGONOFFSETZSLOPESCALE = 77,
    D3DRS_POLYGONOFFSETZOFFSET = 78,
    D3DRS_POINTOFFSETENABLE = 79,
    D3DRS_WIREFRAMEOFFSETENABLE = 80,
    D3DRS_SOLIDOFFSETENABLE = 81,
    D3DRS_DEPTHCLIPCONTROL = 82,
    D3DRS_STIPPLEENABLE = 83,
    D3DRS_FOGENABLE = 92,
    D3DRS_FOGTABLEMODE = 93,
    D3DRS_FOGSTART = 94,
    D3DRS_FOGEND = 95,
    D3DRS_FOGDENSITY = 96,
    D3DRS_RANGEFOGENABLE = 97,
    D3DRS_WRAP0 = 98,
    D3DRS_WRAP1 = 99,
    D3DRS_WRAP2 = 100,
    D3DRS_WRAP3 = 101,
    D3DRS_LIGHTING = 102,
    D3DRS_SPECULARENABLE = 103,
    D3DRS_LOCALVIEWER = 104,
    D3DRS_COLORVERTEX = 105,
    D3DRS_BACKSPECULARMATERIALSOURCE = 106,
    D3DRS_BACKDIFFUSEMATERIALSOURCE = 107,
    D3DRS_BACKAMBIENTMATERIALSOURCE = 108,
    D3DRS_BACKEMISSIVEMATERIALSOURCE = 109,
    D3DRS_SPECULARMATERIALSOURCE = 110,
    D3DRS_DIFFUSEMATERIALSOURCE = 111,
    D3DRS_AMBIENTMATERIALSOURCE = 112,
    D3DRS_EMISSIVEMATERIALSOURCE = 113,
    D3DRS_BACKAMBIENT = 114,
    D3DRS_AMBIENT = 115,
    D3DRS_POINTSIZE = 116,
    D3DRS_POINTSIZE_MIN = 117,
    D3DRS_POINTSPRITEENABLE = 118,
    D3DRS_POINTSCALEENABLE = 119,
    D3DRS_POINTSCALE_A = 120,
    D3DRS_POINTSCALE_B = 121,
    D3DRS_POINTSCALE_C = 122,
    D3DRS_POINTSIZE_MAX = 123,
    D3DRS_PRESENTATIONINTERVAL = 127,
    D3DRS_VERTEXBLEND = 137,
    D3DRS_FOGCOLOR = 138,
    D3DRS_FILLMODE = 139,
    D3DRS_BACKFILLMODE = 140,
    D3DRS_TWOSIDEDLIGHTING = 141,
    D3DRS_NORMALIZENORMALS = 142,
    D3DRS_ZENABLE = 143,
    D3DRS_STENCILENABLE = 144,
    D3DRS_FRONTFACE = 146,
    D3DRS_CULLMODE = 147,
    D3DRS_ZBIAS = 149,
    D3DRS_LOGICOP = 150,
    D3DRS_EDGEANTIALIAS = 151,
    D3DRS_MULTISAMPLEANTIALIAS = 152,
    D3DRS_MULTISAMPLEMASK = 153,
    D3DRS_MULTISAMPLERENDERTARGETMODE = 155,
    D3DRS_SHADOWFUNC = 156,
    D3DRS_LINEWIDTH = 157,
    D3DRS_DXT1NOISEENABLE = 159,
    D3DRS_YUVENABLE = 160,
    D3DRS_OCCLUSIONCULLENABLE = 161,
    D3DRS_STENCILCULLENABLE = 162,
    D3DRS_ROPZCMPALWAYSREAD = 163,
    D3DRS_ROPZREAD = 164,
    D3DRS_DONOTCULLUNCOMPRESSED = 165,
    D3DRS_MAX = 166,
    D3DRS_FORCE_DWORD = 0x7fffffff
} D3DRENDERSTATETYPE;

typedef enum _D3DTEXTURESTAGESTATETYPE {
    D3DTSS_ADDRESSU = 0,
    D3DTSS_ADDRESSV = 1,
    D3DTSS_ADDRESSW = 2,
    D3DTSS_MAGFILTER = 3,
    D3DTSS_MINFILTER = 4,
    D3DTSS_MIPFILTER = 5,
    D3DTSS_MIPMAPLODBIAS = 6,
    D3DTSS_MAXMIPLEVEL = 7,
    D3DTSS_COLORKEYOP = 9,
    D3DTSS_COLORSIGN = 10,
    D3DTSS_ALPHAKILL = 11,
    D3DTSS_COLOROP = 12,
    D3DTSS_COLORARG1 = 14,
    D3DTSS_COLORARG2 = 15,
    D3DTSS_ALPHAOP = 16,
    D3DTSS_ALPHAARG1 = 18,
    D3DTSS_ALPHAARG2 = 19,
    D3DTSS_RESULTARG = 20,
    D3DTSS_TEXTURETRANSFORMFLAGS = 21,
    D3DTSS_BUMPENVMAT00 = 22,
    D3DTSS_BUMPENVMAT01 = 23,
    D3DTSS_BUMPENVMAT11 = 24,   // before MAT10
    D3DTSS_BUMPENVMAT10 = 25,
    D3DTSS_BORDERCOLOR = 29,
    D3DTSS_MAX = 32,
    D3DTSS_FORCE_DWORD = 0x7fffffff
} D3DTEXTURESTAGESTATETYPE;
#define D3DTSS_MAXSTAGES 4

typedef enum _D3DTEXTUREOP {
    D3DTOP_DISABLE = 1,
    D3DTOP_SELECTARG1 = 2,
    D3DTOP_MODULATE = 4,
    D3DTOP_MODULATE2X = 5,
    D3DTOP_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREOP;

#define D3DTA_DIFFUSE 0x00000000
#define D3DTA_CURRENT 0x00000001
#define D3DTA_TEXTURE 0x00000002

// the channels whose texels are signed (D3DTSS_COLORSIGN)
#define D3DTSIGN_RSIGNED 0x20000000
#define D3DTSIGN_GSIGNED 0x40000000
#define D3DTSIGN_BSIGNED 0x80000000

typedef enum _D3DTEXTURETRANSFORMFLAGS {
    D3DTTFF_DISABLE = 0,
    D3DTTFF_FORCE_DWORD = 0x7fffffff
} D3DTEXTURETRANSFORMFLAGS;

typedef enum _D3DTEXTUREFILTERTYPE {
    D3DTEXF_NONE = 0,
    D3DTEXF_POINT = 1,
    D3DTEXF_LINEAR = 2,
    D3DTEXF_ANISOTROPIC = 3,
    D3DTEXF_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREFILTERTYPE;

typedef enum _D3DTEXTUREADDRESS {
    D3DTADDRESS_WRAP = 1,
    D3DTADDRESS_MIRROR = 2,
    D3DTADDRESS_CLAMP = 3,
    D3DTADDRESS_BORDER = 4,
    D3DTADDRESS_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREADDRESS;

typedef enum _D3DTEXTUREALPHAKILL {
    D3DTALPHAKILL_DISABLE = 0,
    D3DTALPHAKILL_ENABLE = 4,
    D3DTALPHAKILL_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREALPHAKILL;

typedef enum _D3DBLEND {
    D3DBLEND_ZERO = 0,
    D3DBLEND_ONE = 1,
    D3DBLEND_SRCALPHA = 0x302,
    D3DBLEND_INVSRCALPHA = 0x303,
    D3DBLEND_DESTALPHA = 0x304,
    D3DBLEND_INVDESTALPHA = 0x305,
    D3DBLEND_CONSTANTALPHA = 0x8003,
    D3DBLEND_FORCE_DWORD = 0x7fffffff
} D3DBLEND;

typedef enum _D3DBLENDOP {
    D3DBLENDOP_ADD = 0x8006,
    D3DBLENDOP_REVSUBTRACT = 0x800b,
    D3DBLENDOP_FORCE_DWORD = 0x7fffffff
} D3DBLENDOP;

typedef enum _D3DCMPFUNC {
    D3DCMP_NEVER = 0x200,
    D3DCMP_LESS = 0x201,
    D3DCMP_LESSEQUAL = 0x203,
    D3DCMP_GREATER = 0x204,
    D3DCMP_GREATEREQUAL = 0x206,
    D3DCMP_FORCE_DWORD = 0x7fffffff
} D3DCMPFUNC;

typedef enum _D3DCULL {
    D3DCULL_NONE = 0,
    D3DCULL_CW = 0x900,
    D3DCULL_CCW = 0x901,
    D3DCULL_FORCE_DWORD = 0x7fffffff
} D3DCULL;

typedef enum _D3DFRONT {
    D3DFRONT_CCW = 0x901,
    D3DFRONT_FORCE_DWORD = 0x7fffffff
} D3DFRONT;

typedef enum _D3DSHADEMODE {
    D3DSHADE_GOURAUD = 0x1d01,
    D3DSHADE_FORCE_DWORD = 0x7fffffff
} D3DSHADEMODE;

typedef enum _D3DFILLMODE {
    D3DFILL_SOLID = 0x1b02,
    D3DFILL_FORCE_DWORD = 0x7fffffff
} D3DFILLMODE;

typedef enum _D3DFOGMODE {
    D3DFOG_LINEAR = 3,
    D3DFOG_FORCE_DWORD = 0x7fffffff
} D3DFOGMODE;

typedef enum _D3DLOGICOP {
    D3DLOGICOP_NONE = 0,
    D3DLOGICOP_FORCE_DWORD = 0x7fffffff
} D3DLOGICOP;

typedef enum _D3DSWATHWIDTH {
    D3DSWATH_128 = 4,
    D3DSWATH_FORCE_DWORD = 0x7fffffff
} D3DSWATHWIDTH;

typedef enum _D3DMATERIALCOLORSOURCE {
    D3DMCS_MATERIAL = 0,
    D3DMCS_COLOR1 = 1,
    D3DMCS_COLOR2 = 2,
    D3DMCS_FORCE_DWORD = 0x7fffffff
} D3DMATERIALCOLORSOURCE;

typedef enum _D3DVERTEXBLENDFLAGS {
    D3DVBF_DISABLE = 0,
    D3DVBF_FORCE_DWORD = 0x7fffffff
} D3DVERTEXBLENDFLAGS;

typedef enum _D3DMULTISAMPLEMODE_TYPE {
    D3DMULTISAMPLEMODE_1X = 0,
    D3DMULTISAMPLEMODE_FORCE_DWORD = 0x7fffffff
} D3DMULTISAMPLEMODE_TYPE;

// D3DRS_DEPTHCLIPCONTROL
#define D3DDCC_CULLPRIMITIVE 0x001

// D3DRS_COLORWRITEENABLE: one byte for each channel (the PC's Direct3D 8 has one bit)
#define D3DCOLORWRITEENABLE_BLUE 0x00000001L
#define D3DCOLORWRITEENABLE_GREEN 0x00000100L
#define D3DCOLORWRITEENABLE_RED 0x00010000L
#define D3DCOLORWRITEENABLE_ALPHA 0x01000000L
#define D3DCOLORWRITEENABLE_ALL 0x01010101L

// D3DDevice_Clear; the target's bits are one for each channel
#define D3DCLEAR_ZBUFFER 0x00000001L
#define D3DCLEAR_STENCIL 0x00000002L
#define D3DCLEAR_TARGET_A 0x00000080L
#define D3DCLEAR_TARGET 0x000000f0L

// D3DRS_PRESENTATIONINTERVAL: every blank, or at once when the picture is late
#define D3DPRESENT_INTERVAL_ONE_OR_IMMEDIATE 0x80000001L

// D3DDISPLAYMODE::Flags
#define D3DPRESENTFLAG_WIDESCREEN 0x00000010
#define D3DPRESENTFLAG_INTERLACED 0x00000020
#define D3DPRESENTFLAG_PROGRESSIVE 0x00000040
#define D3DPRESENTFLAG_10X11PIXELASPECTRATIO 0x00000100

// D3DDevice_GetVisibilityTestResult: no result yet
#define D3DERR_TESTINCOMPLETE ((HRESULT)0x88760828L)

typedef enum _D3DZBUFFERTYPE {
    D3DZB_FALSE = 0,
    D3DZB_TRUE = 1,
    D3DZB_FORCE_DWORD = 0x7fffffff
} D3DZBUFFERTYPE;

typedef enum _D3DPRIMITIVETYPE {
    D3DPT_LINELIST = 2,
    D3DPT_TRIANGLELIST = 5,
    D3DPT_TRIANGLESTRIP = 6,
    D3DPT_QUADLIST = 8,
    D3DPT_FORCE_DWORD = 0x7fffffff
} D3DPRIMITIVETYPE;

typedef enum _D3DTRANSFORMSTATETYPE {
    D3DTS_VIEW = 0,
    D3DTS_PROJECTION = 1,
    D3DTS_WORLD = 6,
    D3DTS_FORCE_DWORD = 0x7fffffff
} D3DTRANSFORMSTATETYPE;

typedef enum _D3DRESOURCETYPE {
    D3DRTYPE_TEXTURE = 3,
    D3DRTYPE_CUBETEXTURE = 5,
    D3DRTYPE_FORCE_DWORD = 0x7fffffff
} D3DRESOURCETYPE;

typedef enum _D3DMULTISAMPLE_TYPE { D3DMULTISAMPLE_NONE = 0x11, D3DMULTISAMPLE_FORCE_DWORD = 0x7fffffff } D3DMULTISAMPLE_TYPE;
typedef DWORD D3DPOOL;
#define D3DPOOL_DEFAULT 0

#define D3DFVF_XYZ 0x002
#define D3DFVF_XYZRHW 0x004
#define D3DFVF_DIFFUSE 0x040
#define D3DFVF_TEX1 0x100
#define D3DFVF_TEX4 0x400

#define D3DVSDE_POSITION 0
#define D3DVSDE_DIFFUSE 3
#define D3DVSDE_TEXCOORD0 9

typedef enum _D3DCUBEMAP_FACES {
    D3DCUBEMAP_FACE_POSITIVE_X = 0,
    D3DCUBEMAP_FACE_NEGATIVE_X = 1,
    D3DCUBEMAP_FACE_POSITIVE_Y = 2,
    D3DCUBEMAP_FACE_NEGATIVE_Y = 3,
    D3DCUBEMAP_FACE_POSITIVE_Z = 4,
    D3DCUBEMAP_FACE_NEGATIVE_Z = 5,
    D3DCUBEMAP_FACE_FORCE_DWORD = 0x7fffffff
} D3DCUBEMAP_FACES;

// A lock through the write-combined alias (the library ORs 0xF0000000 into pBits; InitCubeProbe 0x40B90). The port
// ignores it: both aliases map the same memory (port/contiguous.h).
#define D3DLOCK_TILED 0x00000040L
#define D3DUSAGE_RENDERTARGET 0x00000001L
#define D3DUSAGE_DEPTHSTENCIL 0x00000002L
#define D3DCOMMON_TYPE_MASK 0x00070000
#define D3DCOMMON_TYPE_PUSHBUFFER 0x00020000
#define D3DTILE_ALIGNMENT 0x4000

// ---- plain structs ----
typedef struct _D3DMATRIX {
    union {
        struct {
            float _11, _12, _13, _14;
            float _21, _22, _23, _24;
            float _31, _32, _33, _34;
            float _41, _42, _43, _44;
        };
        float m[4][4];
    };
} D3DMATRIX;

typedef struct _D3DRECT { LONG x1, y1, x2, y2; } D3DRECT;
typedef struct _D3DGAMMARAMP { BYTE red[256], green[256], blue[256]; } D3DGAMMARAMP;
#define D3DSGR_NO_CALIBRATION 0x00000000L
typedef struct _D3DVIEWPORT8 { DWORD X, Y, Width, Height; float MinZ, MaxZ; } D3DVIEWPORT8;
typedef struct _D3DLOCKED_RECT { INT Pitch; void *pBits; } D3DLOCKED_RECT;
typedef struct _D3DTILE { DWORD Flags; void *pMemory; DWORD Size, Pitch, ZStartTag, ZOffset; } D3DTILE;

typedef struct _D3DSURFACE_DESC {
    D3DFORMAT Format;
    D3DRESOURCETYPE Type;
    DWORD Usage;
    UINT Size;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    UINT Width, Height;
} D3DSURFACE_DESC;

// Register-combiner pixel shader (translated to HLSL by port/xd3d).
typedef struct _D3DPIXELSHADERDEF {
    DWORD PSAlphaInputs[8];
    DWORD PSFinalCombinerInputsABCD;
    DWORD PSFinalCombinerInputsEFG;
    DWORD PSConstant0[8];
    DWORD PSConstant1[8];
    DWORD PSAlphaOutputs[8];
    DWORD PSRGBInputs[8];
    DWORD PSCompareMode;
    DWORD PSFinalCombinerConstant0;
    DWORD PSFinalCombinerConstant1;
    DWORD PSRGBOutputs[8];
    DWORD PSCombinerCount;
    DWORD PSTextureModes;
    DWORD PSDotMapping;
    DWORD PSInputTexture;
    DWORD PSC0Mapping;
    DWORD PSC1Mapping;
    DWORD PSFinalCombinerConstants;
} D3DPIXELSHADERDEF;

// ---- resources: the Xbox headers' layouts (Common / Data / Lock, then Format / Size) ----
struct D3DDevice;

struct D3DResource {
    ULONG WINAPI AddRef();
    ULONG WINAPI Release();
    BOOL WINAPI IsBusy();
    void WINAPI BlockUntilNotBusy();
    void WINAPI Register(void *pBase);

    DWORD Common;
    DWORD Data;
    DWORD Lock;
};

struct D3DPixelContainer : public D3DResource {
    DWORD Format;
    DWORD Size;
};

struct D3DBaseTexture : public D3DPixelContainer {
    DWORD WINAPI GetLevelCount();
};

struct D3DSurface;

struct D3DTexture : public D3DBaseTexture {
    HRESULT WINAPI GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc);
    HRESULT WINAPI GetSurfaceLevel(UINT Level, D3DSurface **ppSurfaceLevel);
    HRESULT WINAPI LockRect(UINT Level, D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags);
    HRESULT WINAPI UnlockRect(UINT Level);
};

struct D3DCubeTexture : public D3DBaseTexture {};

struct D3DSurface : public D3DPixelContainer {
    D3DBaseTexture *Parent;
    HRESULT WINAPI GetDesc(D3DSURFACE_DESC *pDesc);
    HRESULT WINAPI LockRect(D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags);
    HRESULT WINAPI UnlockRect();
};

struct D3DVertexBuffer : public D3DResource {
    HRESULT WINAPI Lock(UINT OffsetToLock, UINT UnusedSizeToLock, BYTE **ppbData, DWORD Flags);
    HRESULT WINAPI Unlock();
};

struct D3DPalette : public D3DResource {
    HRESULT WINAPI Lock(D3DCOLOR **ppColors, DWORD Flags);
    HRESULT WINAPI Unlock();
};

extern "C" D3DDevice *D3D__pDevice;
extern "C" DWORD D3D__DirtyFlags;
extern "C" DWORD D3D__RenderState[];         // D3D's own copy of every render state (D3DRS_MAX)
extern "C" DWORD D3D__TextureState[4][32];   // and of the deferred texture-stage states

// ---- the Direct3D object and device creation ----
typedef struct _D3DDISPLAYMODE {
    UINT Width, Height, RefreshRate;
    DWORD Flags;                     // D3DPRESENTFLAG_*
    D3DFORMAT Format;
} D3DDISPLAYMODE;

typedef struct _D3DPRESENT_PARAMETERS_ {
    UINT BackBufferWidth, BackBufferHeight;
    D3DFORMAT BackBufferFormat;
    UINT BackBufferCount;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    DWORD SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    D3DFORMAT AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT FullScreen_PresentationInterval;
    struct D3DSurface *BufferSurfaces[3];
    struct D3DSurface *DepthStencilSurface;
} D3DPRESENT_PARAMETERS;

extern "C" {
void *WINAPI Direct3DCreate8(UINT SDKVersion);
void WINAPI Direct3D_SetPushBufferSize(DWORD PushBufferSize, DWORD KickOffSize);
UINT WINAPI Direct3D_GetAdapterModeCount(UINT Adapter);
HRESULT WINAPI Direct3D_EnumAdapterModes(UINT Adapter, UINT Mode, D3DDISPLAYMODE *pMode);
HRESULT WINAPI Direct3D_CreateDevice(UINT Adapter, DWORD DeviceType, void *pUnused, DWORD BehaviorFlags,
                                     D3DPRESENT_PARAMETERS *pPresentationParameters, D3DDevice **ppDevice);
ULONG WINAPI D3DDevice_Release();
D3DSurface *WINAPI D3DDevice_GetRenderTarget2();
void WINAPI D3DDevice_DeleteVertexShader(DWORD Handle);
void WINAPI D3DDevice_SetRenderStateNotInline(D3DRENDERSTATETYPE State, DWORD Value);
void WINAPI D3DDevice_SetTextureStageStateNotInline(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value);
}

// ---- device functions (extern "C", as in the XDK) ----
extern "C" {
void WINAPI D3DDevice_SetRenderState(D3DRENDERSTATETYPE State, DWORD Value);
void WINAPI D3DDevice_SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value);
void __fastcall D3DDevice_SetVertexShaderConstant1(INT Register, CONST void *pConstantData);
void __fastcall D3DDevice_SetVertexShaderConstant4(INT Register, CONST void *pConstantData);
void __fastcall D3DDevice_SetVertexShaderConstantNotInlineFast(INT Register, CONST void *pConstantData, DWORD ConstantCount);
void WINAPI D3DDevice_SetVertexShaderConstant(INT Register, CONST void *pConstantData, DWORD ConstantCount);
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD Register, CONST void *pConstantData, DWORD ConstantCount);
void WINAPI D3DDevice_SetRenderTarget(D3DSurface *pRenderTarget, D3DSurface *pNewZStencil);
void WINAPI D3DDevice_SetRenderTargetFast(D3DSurface *pRenderTarget, D3DSurface *pNewZStencil, DWORD Flags);
void WINAPI D3DDevice_SetGammaRamp(DWORD Flags, CONST D3DGAMMARAMP *pRamp);
void WINAPI D3DDevice_GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix);
HRESULT WINAPI D3DDevice_GetRenderTarget(D3DSurface **ppRenderTarget);
HRESULT WINAPI D3DDevice_GetDepthStencilSurface(D3DSurface **ppZStencilSurface);
D3DSurface *WINAPI D3DDevice_GetDepthStencilSurface2();
D3DSurface *WINAPI D3DDevice_GetBackBuffer2(INT BackBuffer);
void WINAPI D3DDevice_Clear(DWORD Count, CONST D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil);
void WINAPI D3DDevice_SetTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix);
void WINAPI D3DDevice_SetStreamSource(UINT StreamNumber, D3DVertexBuffer *pStreamData, UINT Stride);
HRESULT WINAPI D3DDevice_CreateVertexShader(CONST DWORD *pDeclaration, CONST DWORD *pFunction, DWORD *pHandle, DWORD Usage);
void WINAPI D3DDevice_CreatePixelShader(CONST D3DPIXELSHADERDEF *pPSDef, DWORD *pHandle);
void WINAPI D3DDevice_SetVertexShader(DWORD Handle);
void WINAPI D3DDevice_SetPixelShader(DWORD Handle);
void WINAPI D3DDevice_Begin(D3DPRIMITIVETYPE PrimitiveType);
void WINAPI D3DDevice_End();
void WINAPI D3DDevice_SetVertexData2f(INT Register, float a, float b);
void WINAPI D3DDevice_SetVertexData4f(INT Register, float a, float b, float c, float d);
void WINAPI D3DDevice_SetVertexDataColor(INT Register, D3DCOLOR Color);
void WINAPI D3DDevice_GetViewport(D3DVIEWPORT8 *pViewport);
void WINAPI D3DDevice_SetViewport(CONST D3DVIEWPORT8 *pViewport);
void WINAPI D3DDevice_SetScissors(DWORD Count, BOOL Exclusive, CONST D3DRECT *pRects);
void WINAPI D3DDevice_SetTile(DWORD Index, CONST D3DTILE *pTile);
DWORD WINAPI D3DDevice_Swap(DWORD Flags);
D3DVertexBuffer *WINAPI D3DDevice_CreateVertexBuffer2(UINT Length);
D3DSurface *WINAPI D3DDevice_CreateSurface2(DWORD Width, DWORD Height, DWORD Usage, D3DFORMAT Format);
HRESULT WINAPI D3DDevice_CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format,
                                       D3DPOOL UnusedPool, D3DTexture **ppTexture);
D3DTexture *WINAPI D3DDevice_CreateTexture2(DWORD Width, DWORD Height, DWORD Depth, DWORD Levels, DWORD Usage,
                                            D3DFORMAT Format, D3DRESOURCETYPE D3DType);
void WINAPI D3DDevice_SetTexture(DWORD Stage, D3DBaseTexture *pTexture);
void WINAPI D3DDevice_SetPalette(DWORD Stage, D3DPalette *pPalette);
void WINAPI D3DDevice_BeginVisibilityTest();
HRESULT WINAPI D3DDevice_EndVisibilityTest(DWORD Index);
HRESULT WINAPI D3DDevice_GetVisibilityTestResult(DWORD Index, UINT *pResult, ULONGLONG *pTimeStamp);
void WINAPI D3DDevice_DrawVertices(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT VertexCount);
void WINAPI D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE PrimitiveType, UINT VertexCount, CONST WORD *pIndexData);
void WINAPI D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE PrimitiveType, UINT VertexCount,
                                     CONST void *pVertexStreamZeroData, UINT VertexStreamZeroStride);
DWORD *WINAPI D3DDevice_BeginPush(DWORD Count);
void WINAPI D3DDevice_EndPush(DWORD *pPush);

ULONG WINAPI D3DResource_AddRef(D3DResource *pThis);
ULONG WINAPI D3DResource_Release(D3DResource *pThis);
void WINAPI D3DResource_Register(D3DResource *pThis, void *pBase);
HRESULT WINAPI D3DVertexBuffer_Lock(D3DVertexBuffer *pThis, UINT OffsetToLock, UINT UnusedSizeToLock, BYTE **ppbData, DWORD Flags);
HRESULT WINAPI D3DTexture_GetLevelDesc(D3DTexture *pThis, UINT Level, D3DSURFACE_DESC *pDesc);
HRESULT WINAPI D3DTexture_GetSurfaceLevel(D3DTexture *pThis, UINT Level, D3DSurface **ppSurfaceLevel);
HRESULT WINAPI D3DTexture_LockRect(D3DTexture *pThis, UINT Level, D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags);
D3DSurface *WINAPI D3DCubeTexture_GetCubeMapSurface2(D3DCubeTexture *pThis, D3DCUBEMAP_FACES FaceType, UINT Level);
// The out-parameter forms the XDK's D3D8.h defines inline over the functions above (InitCubeProbe 0x40B90).
inline HRESULT WINAPI D3DDevice_CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format,
                                                  D3DPOOL, D3DCubeTexture **ppCubeTexture)
{
    *ppCubeTexture = (D3DCubeTexture *)D3DDevice_CreateTexture2(EdgeLength, EdgeLength, 1, Levels, Usage, Format,
                                                                D3DRTYPE_CUBETEXTURE);
    return *ppCubeTexture ? S_OK : E_OUTOFMEMORY;
}
inline HRESULT WINAPI D3DCubeTexture_GetCubeMapSurface(D3DCubeTexture *pThis, D3DCUBEMAP_FACES FaceType, UINT Level,
                                                       D3DSurface **ppCubeMapSurface)
{
    *ppCubeMapSurface = D3DCubeTexture_GetCubeMapSurface2(pThis, FaceType, Level);
    return S_OK;
}
void WINAPI D3DSurface_LockRect(D3DSurface *pThis, D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags);
void WINAPI D3DDevice_GetScreenSpaceOffset(float *pX, float *pY);
void WINAPI D3DDevice_SetScreenSpaceOffset(float x, float y);
}
