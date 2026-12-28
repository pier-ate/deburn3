/*
 * RenderWare Graphics 3.6 (RW36Active), the Xbox driver (rwsdk/driver/xbox): what its files share.
 *
 * Written from the game's code. No source or header of this driver is known, so the names here are descriptive unless they are
 * RenderWare's public ones. What the pipelines use as well is in rwxbox.h. D3D's types, states and functions come from the XDK's
 * d3d8.h: the driver calls the plain D3DDevice_* functions of d3d8.lib.
 */
#ifndef RENDERWARE_XBDRIVER_H
#define RENDERWARE_XBDRIVER_H

#include "rwrender.h"
#include "rwxbox.h"

/* the driver's module number, in memory hints; the name is a guess */
#define rwID_DRIVERMODULE 0x0411

/* ---- the device (xbdevice.c) -------------------------------------------------------------------------------------- */

/* the display mode: the application gives RwEngineOpen the address of a pointer to one, or to NULL for the default */
typedef struct RwXbVideoMode {
    RwUInt32  width;                    /* +0x00 */
    RwUInt32  height;                   /* +0x04 */
    D3DFORMAT format;                   /* +0x08, of the back buffer */
    RwUInt32  backBufferCount;          /* +0x0C */
    D3DMULTISAMPLE_TYPE multiSampleType; /* +0x10 */
    D3DSWAPEFFECT swapEffect;           /* +0x14 */
    D3DFORMAT depthFormat;              /* +0x18 */
    RwUInt32  flags;                    /* +0x1C, D3DPRESENTFLAG_* */
    RwUInt32  refreshRate;              /* +0x20 */
    RwUInt32  presentationInterval;     /* +0x24 */
} RwXbVideoMode;                        /* 0x28 */

typedef struct RwXbDeviceGlobals {
    LPDIRECT3D8    d3d;                 /* +0x00 */
    D3DDevice     *device;              /* +0x04 */
    D3DSurface    *renderTarget;        /* +0x08, the back buffer */
    D3DSurface    *depthStencil;        /* +0x0C */
    RwXbVideoMode  mode;                /* +0x10 */
    RwInt32        numModes;            /* +0x38 */
    RwInt32        depth;               /* +0x3C, bits per pixel of the back buffer */
    RwUInt32       stencilClear;        /* +0x40, the value a clear writes; the driver leaves it 0 */
    RwInt32        currentMode;         /* +0x44 */
    RwInt32        zBufferDepth;        /* +0x48, bits per pixel */
    RwChar         subSystemName[80];   /* +0x4C */
} RwXbDeviceGlobals;                    /* 0x9C */

/* GLOBAL: 0x007591E0 */
extern RwXbDeviceGlobals _RwXbDevice;
/* the camera between begin and end update */
/* GLOBAL: 0x00759280 */
extern RwCamera *_RwXbCurrentCamera;
/* the application's memory functions, from the engine's start */
/* GLOBAL: 0x00759284 */
extern RwMemoryFunctions *_RwXbMemoryFunctions;

void   _rwXbSetRenderTarget(D3DSurface *renderTarget, D3DSurface *depthStencil);
void   _rwXbReleaseRenderTarget(void);
RwBool _rwXbCameraBeginUpdate(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbCameraEndUpdate(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbCameraClear(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterShowRaster(void *pOut, void *pInOut, RwInt32 nIn);

/* ---- D3D's states behind a cache (xbcache.c) ---------------------------------------------------------------------- */

/* the render states' and stage states' own part is in rwxbox.h; the texture each stage gets with the next flush: */
/* GLOBAL: 0x0075DB70 */
extern D3DBaseTexture *g_rwXbStageTexture[D3DTSS_MAXSTAGES];

void RwXbSetRenderStateNow(D3DRENDERSTATETYPE state, DWORD value);
void RwXbSetTextureStageStateNow(RwUInt32 stage, D3DTEXTURESTAGESTATETYPE type, DWORD value);
void _rwXbCacheOpen(void);
void RwXbDrawIndexedPrimitive(D3DPRIMITIVETYPE primType, RwUInt32 numVertices, const RwUInt16 *indices);
void RwXbDrawPrimitive(D3DPRIMITIVETYPE primType, RwUInt32 startVertex, RwUInt32 numVertices);
void RwXbDrawPrimitiveUP(D3DPRIMITIVETYPE primType, RwUInt32 numVertices, const void *vertices, RwUInt32 stride);
void RwXbSetRenderTarget(D3DSurface *renderTarget, D3DSurface *depthStencil);

/* ---- render states (xbrendst.c) ----------------------------------------------------------------------------------- */

void     _rwXbRenderStateOpen(void);
RwBool   _rwXbRenderStateGet(RwInt32 state, void *value);
RwBool   _rwXbRenderStateSet(RwInt32 state, void *value);
RwBool   _rwXbRenderStateSetTextureRaster(RwRaster *raster);
void     _rwXbRenderStateRasterDestroyed(const RwRaster *raster);

/* ---- rasters (xbraster.c) ----------------------------------------------------------------------------------------- */

/* the driver's part of a raster */
typedef struct RwXbRasterExt {
    union {
        D3DBaseTexture *texture;        /* normal rasters, textures, camera textures */
        D3DSurface     *surface;        /* camera rasters and z buffers */
    } d3d;                              /* +0x00 */
    D3DPalette *palette;                /* +0x04 */
    RwUInt8    *unswizzled;             /* +0x08, while locked: the copy in rows that the application gets */
    RwUInt8    *lockedPixels;           /* +0x0C, while locked: D3D's memory */
    RwUInt8     lockedLevel;            /* +0x10, 0xFF: not locked (locking a camera raster or z buffer does not set it) */
    RwUInt8     compressed;             /* +0x11, 0 or D3DFMT_DXT1 / DXT3 / DXT5 */
    RwUInt8     alpha;                  /* +0x12, the format has alpha */
    RwUInt8     numLevels;              /* +0x13 */
    RwUInt8     cube;                   /* +0x14, a cube map .. */
    RwUInt8     face;                   /* +0x15, .. and the face that is drawn to or locked */
} RwXbRasterExt;                        /* 0x18 */

/* where it lies in a raster */
/* GLOBAL: 0x00759288 */
extern RwInt32 _RwXbRasterExtOffset;
#define RWXBRASTEREXT(raster) RWPLUGINOFFSET(RwXbRasterExt, raster, _RwXbRasterExtOffset)

/* the number of the highest bit, -1 for 0 (xbconvrt.c) */
RwInt32  _rwXbFindHighestBit(RwInt32 value);
RwBool   _rwXbRasterSetFormat(RwRaster *raster, RwInt32 flags);
RwBool   _rwXbRasterCreateTexture(RwRaster *raster, D3DFORMAT format, RwInt32 numLevels);
RwBool   _rwXbRasterCreateCubeTexture(RwRaster *raster, D3DFORMAT format, RwInt32 numLevels);
RwUInt32 _rwXbRasterGetLevelSize(RwRaster *raster, RwUInt8 level);
RwBool _rwXbRasterPluginAttach(void);
RwBool _rwXbRasterOpen(void);
void   _rwXbRasterClose(void);
RwBool _rwXbRasterLock(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterUnlock(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterLockPalette(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterUnlockPalette(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterCreate(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterDestroy(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterGetMipLevels(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbTextureSetRaster(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterSubRaster(void *pOut, void *pInOut, RwInt32 nIn);

/* ---- memory the hardware reads (xbmemory.c) ------------------------------------------------------------------------ */

RwBool _rwXbMemoryOpen(void);
void   _rwXbMemoryClose(void);
void  *_rwXbMemoryAlloc(RwUInt32 size, RwUInt32 alignment);
void   _rwXbMemoryFree(void *mem);
void     _rwXbVertexBuffersClose(void);
RwUInt32 _rwXbVertexBuffersFree(RwUInt32 size, RwBool force);
void     _rwXbVertexBufferAppend(D3DVertexBuffer *vertexBuffer, RwUInt32 size);
/* for the vertices of one drawing call: memory, then the vertex buffer as stream 0 */
BYTE    *RwXbVertexBufferLockDynamic(RwUInt32 size);
void     RwXbVertexBufferSetStreamSource(RwUInt32 stride);

/* ---- drawing in two dimensions (xb2drend.c, xbsprite.c) ------------------------------------------------------------ */

/* a vertex in pixels */
typedef struct RwIm2DVertex {
    RwReal   x, y, z;
    RwReal   rhw;                       /* +0x0C */
    RwUInt32 color;                     /* +0x10 */
    RwReal   u, v;                      /* +0x14 */
} RwIm2DVertex;                         /* 0x1C */

RwBool _rwXbIm2DOpen(void);
void   _rwXbIm2DClose(void);
void   _rwXbIm2DSetVertexShader(RwBool hasColor, RwBool hasTexture);
RwBool _rwXbIm2DRenderLine(RwIm2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2);
RwBool _rwXbIm2DRenderTriangle(RwIm2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
RwBool _rwXbIm2DRenderPrimitive(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices);
RwBool _rwXbIm2DRenderIndexedPrimitive(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices,
                                       RwUInt16 *indices, RwInt32 numIndices);

RwBool _rwXbRasterRender(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterRenderFast(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterRenderScaled(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterClearRect(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterClear(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbSetRasterContext(void *pOut, void *pInOut, RwInt32 nIn);

/* ---- pixels and images (xbconvrt.c), native textures (xbtexdic.c) --------------------------------------------------- */

/* a pixel or a palette's entry in memory (D3DCOLOR as bytes) */
typedef struct RwXbColor {
    RwUInt8 blue, green, red, alpha;
} RwXbColor;

RwBool _rwXbRGBToPixel(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbPixelToRGB(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbRasterSetFromImage(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbImageGetFromRaster(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbImageFindRasterFormat(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbNativeTextureGetSize(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbNativeTextureWrite(void *pOut, void *pInOut, RwInt32 nIn);
RwBool _rwXbNativeTextureRead(void *pOut, void *pInOut, RwInt32 nIn);

#endif
