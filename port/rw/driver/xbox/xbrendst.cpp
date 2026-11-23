// PC port: RenderWare driver/xbox/xbrendst.c -- RenderWare-level render states (RwRenderStateSet's view) and the
// driver's current shader handles, set to their defaults when the device starts.
#include "xbdriver.h"

#include <xtl.h>

void _rwXbCacheOpen();   // xbcache.cpp

// RW 0x0041AA70..0x0041AAC4: RenderWare's own render-state copy. The RwRenderState meaning of each slot is not
// identified yet; the values are the driver's defaults.
extern RwUInt32 _rwXbRenderStateCopy[0x12];   // RW 0x0041AA70
extern RwUInt32 _rwXbCurrentVertexShader;     // RW 0x0041AAB8 (RwXbSetVertexShader compares against it)
extern RwUInt32 _rwXbCurrentPixelShader;      // RW 0x0041AABC
extern RwUInt32 _rwXbRenderStateCopy14;       // RW 0x0041AAC0
extern RwUInt32 _rwXbRenderStateCopy15;       // RW 0x0041AAC4

// RW 0x001DA160: a raster is being destroyed -- if it is the current texture raster (copy slot 0xB), unbind it
// from stage 0 and, when texture alpha had turned blending on (slot 7) without the vertex-alpha state (slot 6),
// turn D3D states 0x3B / 0x3C (alpha blend / alpha test) back off.
void _rwXbRenderStateRasterDestroyed(void *raster)
{
    if (_rwXbRenderStateCopy[0xB] != (RwUInt32)(size_t)raster || !raster)
        return;
    g_rwXbStageTexture[0] = 0;
    if (_rwXbRenderStateCopy[7]) {
        if (!_rwXbRenderStateCopy[6]) {
            RwXbSetRenderState(0x3B, 0);
            RwXbSetRenderState(0x3C, 0);
        }
        _rwXbRenderStateCopy[7] = 0;
    }
    _rwXbRenderStateCopy[0xB] = 0;
}

// RW 0x001DABA0 RwXbSetVertexShader (cached)
extern "C" void RwXbSetVertexShader(RwUInt32 handle)
{
    if (_rwXbCurrentVertexShader != handle) {
        _rwXbCurrentVertexShader = handle;
        D3DDevice_SetVertexShader(handle);
    }
}

// RW 0x001DABC0: the current vertex shader
extern "C" RwUInt32 RwXbGetCurrentVertexShader() { return _rwXbCurrentVertexShader; }

// RW 0x001DABD0 RwXbSetPixelShader (cached). Setting a pixel shader makes D3D recompute its texture modes; the
// cache takes D3D's value of that render state (0x88) so a later flush does not undo it.
extern "C" void RwXbSetPixelShader(RwUInt32 handle)
{
    if (_rwXbCurrentPixelShader != handle) {
        _rwXbCurrentPixelShader = handle;
        D3DDevice_SetPixelShader(handle);
        g_rwXbRenderState[0x88] = D3D__RenderState[0x88];   // D3DRS_PSTEXTUREMODES
    }
}

// RW 0x001D9640 _rwXbRenderStateOpen
void _rwXbRenderStateOpen()
{
    static const RwUInt32 defaults[0x12] = {   // 0x41AA70 .. 0x41AAB4
        1, 1, 1, 1, 1, 8, 0, 0, 2, 1, 2, 0, 2, 1, 1, 1, 5, 6,
    };
    memcpy(_rwXbRenderStateCopy, defaults, sizeof(defaults));
    _rwXbCurrentVertexShader = 0;
    D3DDevice_SetVertexShader(0);
    _rwXbCurrentPixelShader = 0;
    D3DDevice_SetPixelShader(0);
    _rwXbRenderStateCopy14 = 5;
    _rwXbRenderStateCopy15 = 1;
    _rwXbCacheOpen();
}
