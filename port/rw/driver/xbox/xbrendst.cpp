// PC port: RenderWare driver/xbox/xbrendst.c -- RenderWare-level render states (RwRenderStateSet's view) and the
// driver's current shader handles, set to their defaults when the device starts.
#include "xbdriver.h"

#include <xtl.h>

void _rwXbCacheOpen();   // xbcache.cpp

// RW 0x0041AA70..0x0041AAC4: RenderWare's own render-state copy. The RwRenderState meaning of each slot is not
// identified yet; the values are the driver's defaults.
static RwUInt32 s_rwRenderState[0x16];
RwUInt32 _rwXbCurrentVertexShader;   // RW 0x0041AAB8 (RwXbSetVertexShader compares against it)
RwUInt32 _rwXbCurrentPixelShader;    // RW 0x0041AABC

// RW 0x001D9640 _rwXbRenderStateOpen
void _rwXbRenderStateOpen()
{
    static const RwUInt32 defaults[0x12] = {   // 0x41AA70 .. 0x41AAB4
        1, 1, 1, 1, 1, 8, 0, 0, 2, 1, 2, 0, 2, 1, 1, 1, 5, 6,
    };
    memcpy(s_rwRenderState, defaults, sizeof(defaults));
    _rwXbCurrentVertexShader = 0;
    D3DDevice_SetVertexShader(0);
    _rwXbCurrentPixelShader = 0;
    D3DDevice_SetPixelShader(0);
    s_rwRenderState[0x14] = 5;   // 0x41AAC0
    s_rwRenderState[0x15] = 1;   // 0x41AAC4
    _rwXbCacheOpen();
}
