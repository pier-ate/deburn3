// PC port: shared declarations of RenderWare's Xbox driver (port/rw/driver/xbox/*.cpp).
#pragma once
#include "../../rwport.h"

struct D3DDevice;
struct D3DSurface;

// The video mode the game hands RwEngineOpen (its RwXbVideoMode in src/render/graphicsmgr.cpp): the fields of
// D3DPRESENT_PARAMETERS the driver fills from it.
struct RwXbVideoMode {                 // 0x28
    RwInt32 width, height;
    RwInt32 format;                    // D3DFORMAT of the back buffer
    RwInt32 backBufferCount;
    RwInt32 multiSampleType;
    RwInt32 swapEffect;
    RwInt32 depthFormat;
    RwUInt32 flags;                    // D3DPRESENTFLAG_*
    RwInt32 refreshRate;
    RwUInt32 presentationInterval;
};

struct XbDeviceGlobals {               // RW 0x007591E0 (0x9C bytes, cleared by the device open)
    void *d3d;                         // +0x00 Direct3DCreate8
    D3DDevice *device;                 // +0x04
    D3DSurface *renderTarget;          // +0x08 the back buffer
    D3DSurface *depthStencil;          // +0x0C
    RwXbVideoMode mode;                // +0x10
    RwInt32 numModes;                  // +0x38
    RwInt32 depth;                     // +0x3C bits per pixel of the display format
    RwInt32 unused40;
    RwInt32 currentMode;               // +0x44
    RwInt32 zBufferDepth;              // +0x48
    char subSystemName[80];            // +0x4C
};
static_assert(sizeof(XbDeviceGlobals) == 0x9C, "XbDeviceGlobals size");
extern XbDeviceGlobals _RwXbDevice;   // RW 0x007591E0

void _rwXbSetRenderTarget(D3DSurface *target, D3DSurface *depth);   // xbdevice.cpp
void _rwXbRestoreRenderTarget();
void _rwXbRenderStateRasterDestroyed(void *raster);                 // xbrendst.cpp
RwUInt32 _rwXbVideoMemoryAlloc(RwUInt32 size, RwUInt32 alignment); // xbmemory.cpp: physical address, 0 = none
void _rwXbVideoMemoryFree(RwUInt32 physical);
RwInt32 _rwXbFormatToRasterFormat(RwInt32 d3dFormat);
RwInt32 _rwXbFormatDepth(RwInt32 d3dFormat);

// Sub-systems the device start / stop opens and closes.
void _rwXbRenderStateOpen();          // xbrendst.cpp  RW 0x001D9640
RwBool _rwXbMemoryOpen();             // xbmemory.cpp  RW 0x001E3B40
void _rwXbMemoryClose();              //               RW 0x001E4120
RwBool _rwXbRasterOpen();             // xbraster.cpp  RW 0x001DBCF0
void _rwXbRasterClose();              //               RW 0x001DBD50
RwBool _rwXbIm2DOpen();               // xb2drend.cpp  RW 0x001E5C20
void _rwXbIm2DClose();                //               RW 0x001E5C80

RwBool _rwXbRenderStateSet(RwInt32 state, void *value);
RwBool _rwXbRenderStateGet(RwInt32 state, void *value);
RwBool _rwXbIm2DRenderLine(void *verts, RwInt32 numVerts, RwInt32 vert1, RwInt32 vert2);
RwBool _rwXbIm2DRenderTriangle(void *verts, RwInt32 numVerts, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
RwBool _rwXbIm2DRenderPrimitive(RwInt32 primType, void *verts, RwInt32 numVerts);
RwBool _rwXbIm2DRenderIndexedPrimitive(RwInt32 primType, void *verts, RwInt32 numVerts, void *indices,
                                       RwInt32 numIndices);

// The standard functions (rwSTANDARD*: pOut, pInOut, nIn).
#define RWXB_STD(name) RwBool name(void *pOut, void *pInOut, RwInt32 nIn)
RWXB_STD(_rwXbStandardNull);
RWXB_STD(_rwXbCameraBeginUpdate);
RWXB_STD(_rwXbCameraEndUpdate);
RWXB_STD(_rwXbCameraClear);
RWXB_STD(_rwXbRasterShowRaster);
RWXB_STD(_rwXbRGBToPixel);
RWXB_STD(_rwXbPixelToRGB);
RWXB_STD(_rwXbRasterSetImage);
RWXB_STD(_rwXbImageGetRaster);
RWXB_STD(_rwXbRasterDestroy);
RWXB_STD(_rwXbRasterCreate);
RWXB_STD(_rwXbImageFindRasterFormat);
RWXB_STD(_rwXbTextureSetRaster);
RWXB_STD(_rwXbRasterLock);
RWXB_STD(_rwXbRasterUnlock);
RWXB_STD(_rwXbRasterLockPalette);
RWXB_STD(_rwXbRasterUnlockPalette);
RWXB_STD(_rwXbRasterClear);
RWXB_STD(_rwXbRasterClearRect);
RWXB_STD(_rwXbRasterRender);
RWXB_STD(_rwXbRasterRenderScaled);
RWXB_STD(_rwXbRasterRenderFast);
RWXB_STD(_rwXbSetRasterContext);
RWXB_STD(_rwXbRasterSubRaster);
RWXB_STD(_rwXbNativeTextureGetSize);
RWXB_STD(_rwXbNativeTextureWrite);
RWXB_STD(_rwXbNativeTextureRead);
RWXB_STD(_rwXbRasterGetMipLevels);
