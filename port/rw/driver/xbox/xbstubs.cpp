// PC port: Xbox driver entry points that are not ported yet. Each prints its name and stops, like the port's
// generated traps (tools/portbuild.py), so the first one start-up reaches is the next function to port.
#include "xbdriver.h"

#include <stdio.h>
#include <stdlib.h>

RwBool _rwPortStdTrap(const char *name)
{
    fprintf(stderr, "b3port: TRAP: RenderWare %s is not ported yet\n", name);
    fflush(stderr);
    abort();
}

// RW 0x00024B90 (ICF-folded `return FALSE`): every standard function the driver does not provide
RWXB_STD(_rwXbStandardNull) { return 0; }

#define RWXB_STD_TRAP(name, va) RWXB_STD(name) { return _rwPortStdTrap(#name " (" #va ")"); }
RWXB_STD_TRAP(_rwXbCameraBeginUpdate, 0x001DD910)
RWXB_STD_TRAP(_rwXbCameraEndUpdate, 0x001DDAE0)
RWXB_STD_TRAP(_rwXbCameraClear, 0x001DE0F0)
RWXB_STD_TRAP(_rwXbRasterShowRaster, 0x001DDAF0)
RWXB_STD_TRAP(_rwXbRGBToPixel, 0x001E48E0)
RWXB_STD_TRAP(_rwXbPixelToRGB, 0x001E4BE0)
RWXB_STD_TRAP(_rwXbRasterSetImage, 0x001E5870)
RWXB_STD_TRAP(_rwXbImageGetRaster, 0x001E52C0)
RWXB_STD_TRAP(_rwXbRasterDestroy, 0x001DCDC0)
RWXB_STD_TRAP(_rwXbImageFindRasterFormat, 0x001E5AE0)
RWXB_STD_TRAP(_rwXbTextureSetRaster, 0x001DCF40)
RWXB_STD_TRAP(_rwXbRasterLock, 0x001DBDE0)
RWXB_STD_TRAP(_rwXbRasterUnlock, 0x001DC150)
RWXB_STD_TRAP(_rwXbRasterLockPalette, 0x001DC2D0)
RWXB_STD_TRAP(_rwXbRasterUnlockPalette, 0x001DC360)
RWXB_STD_TRAP(_rwXbRasterClear, 0x001E7AD0)
RWXB_STD_TRAP(_rwXbRasterClearRect, 0x001E7AB0)
RWXB_STD_TRAP(_rwXbRasterRender, 0x001E7730)
RWXB_STD_TRAP(_rwXbRasterRenderScaled, 0x001E7770)
RWXB_STD_TRAP(_rwXbRasterRenderFast, 0x001E7750)
RWXB_STD_TRAP(_rwXbSetRasterContext, 0x001E7B10)
RWXB_STD_TRAP(_rwXbRasterSubRaster, 0x001DCF50)
RWXB_STD_TRAP(_rwXbNativeTextureGetSize, 0x001E6710)
RWXB_STD_TRAP(_rwXbNativeTextureWrite, 0x001E67B0)
RWXB_STD_TRAP(_rwXbNativeTextureRead, 0x001E6A60)
RWXB_STD_TRAP(_rwXbRasterGetMipLevels, 0x001DCEB0)

RwBool _rwXbRenderStateSet(RwInt32, void *) { return _rwPortStdTrap("_rwXbRenderStateSet (0x001DA760)"); }
RwBool _rwXbRenderStateGet(RwInt32, void *) { return _rwPortStdTrap("_rwXbRenderStateGet (0x001D9700)"); }
RwBool _rwXbIm2DRenderLine(void *, RwInt32, RwInt32, RwInt32)
{
    return _rwPortStdTrap("_rwXbIm2DRenderLine (0x001E5F80)");
}
RwBool _rwXbIm2DRenderTriangle(void *, RwInt32, RwInt32, RwInt32, RwInt32)
{
    return _rwPortStdTrap("_rwXbIm2DRenderTriangle (0x001E60B0)");
}
RwBool _rwXbIm2DRenderPrimitive(RwInt32, void *, RwInt32)
{
    return _rwPortStdTrap("_rwXbIm2DRenderPrimitive (0x001E6250)");
}
RwBool _rwXbIm2DRenderIndexedPrimitive(RwInt32, void *, RwInt32, void *, RwInt32)
{
    return _rwPortStdTrap("_rwXbIm2DRenderIndexedPrimitive (0x001E6490)");
}
