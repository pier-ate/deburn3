// PC port: RenderWare driver/xbox/xbdevice.c -- the Xbox device: its RwDevice table, the system function
// (open / start / stop, video modes, the standard-function table) and the D3D device it creates.
// D3D calls go to port/xd3d (headless for now).
#include "../../rwport.h"
#include "xbdriver.h"

#include <xtl.h>
#include <xmmintrin.h>

// _RwXbDevice (RW 0x007591E0): xbdriver.h
extern const RwMemoryFunctions *s_driverMemFuncs;   // RW 0x00759284
extern D3DPRESENT_PARAMETERS s_presentParams;       // RW 0x0041AB10

// The render target and depth surface last set through the driver (RW 0x0041AB54 / 0x0041AB58).
extern D3DSurface *s_currentRenderTarget;   // RW 0x0041AB54
extern D3DSurface *s_currentDepthStencil;   // RW 0x0041AB58

// RW 0x001D7D70: flush the state caches, then set the render target
void _rwXbSetRenderTarget(D3DSurface *target, D3DSurface *depth)
{
    RwXbFlushRenderStates();
    D3DDevice_SetRenderTarget(target, depth);
}

// RW 0x001DD7B0: back to the device's own back buffer and depth buffer
void _rwXbRestoreRenderTarget()
{
    if (_RwXbDevice.renderTarget != s_currentRenderTarget || _RwXbDevice.depthStencil != s_currentDepthStencil) {
        s_currentRenderTarget = _RwXbDevice.renderTarget;
        s_currentDepthStencil = _RwXbDevice.depthStencil;
        _rwXbSetRenderTarget(_RwXbDevice.renderTarget, _RwXbDevice.depthStencil);
    }
}

// The raster formats (rwRASTERFORMAT*) and bit depths of the display formats (RW 0x001DD420 / 0x001DD3D0).
RwInt32 _rwXbFormatToRasterFormat(RwInt32 d3dFormat)
{
    switch (d3dFormat) {
    case D3DFMT_A1R5G5B5: case D3DFMT_LIN_A1R5G5B5: return 0x100;   // rwRASTERFORMAT1555
    case D3DFMT_X1R5G5B5: case D3DFMT_LIN_X1R5G5B5: return 0xA00;   // rwRASTERFORMAT555
    case D3DFMT_R5G6B5: case D3DFMT_LIN_R5G6B5: return 0x200;       // rwRASTERFORMAT565
    case D3DFMT_A8R8G8B8: case D3DFMT_LIN_A8R8G8B8: return 0x500;   // rwRASTERFORMAT8888
    case D3DFMT_X8R8G8B8: case D3DFMT_LIN_X8R8G8B8: return 0x600;   // rwRASTERFORMAT888
    default: return 0;
    }
}
RwInt32 _rwXbFormatDepth(RwInt32 d3dFormat)
{
    switch (d3dFormat) {
    case D3DFMT_X1R5G5B5: case D3DFMT_R5G6B5: case D3DFMT_LIN_R5G6B5: case D3DFMT_LIN_X1R5G5B5: return 16;
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: case D3DFMT_LIN_A8R8G8B8: case D3DFMT_LIN_X8R8G8B8: return 32;
    default: return 0;
    }
}

// RW 0x001DD490: the display's first mode as a video mode with RenderWare's defaults (one back buffer, no
// multisampling, 24-bit depth with stencil, immediate presentation). The game's name: _rwXbGetDefaultVideoMode.
void _rwXbVideoModeDefault(void *out)
{
    RwXbVideoMode *mode = (RwXbVideoMode *)out;
    D3DDISPLAYMODE dm;
    Direct3D_EnumAdapterModes(0, 0, &dm);
    mode->width = dm.Width;
    mode->height = dm.Height;
    mode->format = dm.Format;
    mode->backBufferCount = 1;
    mode->multiSampleType = D3DMULTISAMPLE_NONE;
    mode->swapEffect = 1;                       // D3DSWAPEFFECT_DISCARD
    mode->depthFormat = D3DFMT_D24S8;
    mode->flags = dm.Flags;
    mode->refreshRate = dm.RefreshRate;
    mode->presentationInterval = 0x80000000;    // D3DPRESENT_INTERVAL_IMMEDIATE
}

// RW 0x001DD4F0: rwDEVICESYSTEMOPEN. openParams->displayID is the wanted RwXbVideoMode (NULL: the default).
static RwBool DeviceSystemOpen(void *openParams)
{
    const RwXbVideoMode *want = *(RwXbVideoMode **)openParams;
    memset(&_RwXbDevice, 0, sizeof(_RwXbDevice));
    _RwXbDevice.d3d = Direct3DCreate8(0);
    if (!_RwXbDevice.d3d)
        return 0;
    strcpy(_RwXbDevice.subSystemName, "Xbox");
    _RwXbDevice.numModes = Direct3D_GetAdapterModeCount(0);
    _RwXbDevice.currentMode = 0;
    if (!want) {
        _rwXbVideoModeDefault(&_RwXbDevice.mode);
    } else {
        _RwXbDevice.mode = *want;
        RwInt32 i = 0;
        for (; i < _RwXbDevice.numModes; i++) {
            D3DDISPLAYMODE dm;
            Direct3D_EnumAdapterModes(0, i, &dm);
            if ((RwInt32)dm.Width == want->width && (RwInt32)dm.Height == want->height &&
                _rwXbFormatToRasterFormat(dm.Format) == _rwXbFormatToRasterFormat(want->format) &&
                (want->refreshRate == 0 || (RwInt32)dm.RefreshRate == want->refreshRate) &&
                dm.Flags == (want->flags & 0x1F0))
                break;
        }
        if (i >= _RwXbDevice.numModes) {
            _RwXbDevice.d3d = 0;
            return 0;
        }
        _RwXbDevice.currentMode = i;
    }
    _RwXbDevice.depth = _rwXbFormatDepth(_RwXbDevice.mode.format);
    RwInt32 z = _RwXbDevice.mode.depthFormat;
    _RwXbDevice.zBufferDepth = (z == D3DFMT_D24S8 || z == D3DFMT_F24S8 || z == D3DFMT_LIN_D24S8 ||
                                z == D3DFMT_LIN_F24S8) ? 32 : 16;
    _mm_setcsr(_mm_getcsr() | 0x8000);   // SSE flush-to-zero, as the Xbox driver sets it
    return 1;
}

// RW 0x001DD670: rwDEVICESYSTEMSTART -- create the D3D device for the chosen mode
static RwBool DeviceSystemStart()
{
    const RwXbVideoMode &m = _RwXbDevice.mode;
    memset(&s_presentParams, 0, sizeof(s_presentParams));
    s_presentParams.BackBufferWidth = m.width;
    s_presentParams.BackBufferHeight = m.height;
    s_presentParams.BackBufferFormat = (D3DFORMAT)m.format;
    s_presentParams.BackBufferCount = m.backBufferCount;
    s_presentParams.MultiSampleType = (D3DMULTISAMPLE_TYPE)m.multiSampleType;
    s_presentParams.SwapEffect = m.swapEffect;
    s_presentParams.EnableAutoDepthStencil = 1;
    s_presentParams.AutoDepthStencilFormat = (D3DFORMAT)m.depthFormat;
    s_presentParams.Flags = m.flags;
    s_presentParams.FullScreen_RefreshRateInHz = m.refreshRate;
    s_presentParams.FullScreen_PresentationInterval = m.presentationInterval;
    if (Direct3D_CreateDevice(0, 1 /*D3DDEVTYPE_HAL*/, 0, 0x40 /*D3DCREATE_HARDWARE_VERTEXPROCESSING*/,
                              &s_presentParams, &_RwXbDevice.device) != 0)
        return 0;
    _RwXbDevice.renderTarget = D3DDevice_GetRenderTarget2();
    D3DResource_Release(_RwXbDevice.renderTarget);   // the device keeps its own reference
    _RwXbDevice.depthStencil = D3DDevice_GetDepthStencilSurface2();
    D3DResource_Release(_RwXbDevice.depthStencil);
    _rwXbRenderStateOpen();
    _rwXbMemoryOpen();
    _rwXbRasterOpen();
    _rwXbIm2DOpen();
    return 1;
}

// RW 0x001DE190: rwDEVICESYSTEMSTANDARDS -- fill the standard-function table
static RwBool DeviceSystemStandards(RwStandardFuncPtr *fns, RwInt32 count)
{
    struct Std { RwInt32 index; RwStandardFuncPtr fn; };
    static const Std table[] = {
        {rwSTANDARDCAMERABEGINUPDATE, _rwXbCameraBeginUpdate},     // RW 0x001DD910
        {rwSTANDARDCAMERAENDUPDATE, _rwXbCameraEndUpdate},         // RW 0x001DDAE0
        {rwSTANDARDCAMERACLEAR, _rwXbCameraClear},                 // RW 0x001DE0F0
        {rwSTANDARDRASTERSHOWRASTER, _rwXbRasterShowRaster},       // RW 0x001DDAF0
        {rwSTANDARDRGBTOPIXEL, _rwXbRGBToPixel},                   // RW 0x001E48E0
        {rwSTANDARDPIXELTORGB, _rwXbPixelToRGB},                   // RW 0x001E4BE0
        {rwSTANDARDRASTERSETIMAGE, _rwXbRasterSetImage},           // RW 0x001E5870
        {rwSTANDARDIMAGEGETRASTER, _rwXbImageGetRaster},           // RW 0x001E52C0
        {rwSTANDARDRASTERDESTROY, _rwXbRasterDestroy},             // RW 0x001DCDC0
        {rwSTANDARDRASTERCREATE, _rwXbRasterCreate},               // RW 0x001DCB70
        {rwSTANDARDIMAGEFINDRASTERFORMAT, _rwXbImageFindRasterFormat},   // RW 0x001E5AE0
        {rwSTANDARDTEXTURESETRASTER, _rwXbTextureSetRaster},       // RW 0x001DCF40
        {rwSTANDARDRASTERLOCK, _rwXbRasterLock},                   // RW 0x001DBDE0
        {rwSTANDARDRASTERUNLOCK, _rwXbRasterUnlock},               // RW 0x001DC150
        {rwSTANDARDRASTERLOCKPALETTE, _rwXbRasterLockPalette},     // RW 0x001DC2D0
        {rwSTANDARDRASTERUNLOCKPALETTE, _rwXbRasterUnlockPalette}, // RW 0x001DC360
        {rwSTANDARDRASTERCLEAR, _rwXbRasterClear},                 // RW 0x001E7AD0
        {rwSTANDARDRASTERCLEARRECT, _rwXbRasterClearRect},         // RW 0x001E7AB0
        {rwSTANDARDRASTERRENDER, _rwXbRasterRender},               // RW 0x001E7730
        {rwSTANDARDRASTERRENDERSCALED, _rwXbRasterRenderScaled},   // RW 0x001E7770
        {rwSTANDARDRASTERRENDERFAST, _rwXbRasterRenderFast},       // RW 0x001E7750
        {rwSTANDARDSETRASTERCONTEXT, _rwXbSetRasterContext},       // RW 0x001E7B10
        {rwSTANDARDRASTERSUBRASTER, _rwXbRasterSubRaster},         // RW 0x001DCF50
        {rwSTANDARDNATIVETEXTUREGETSIZE, _rwXbNativeTextureGetSize},   // RW 0x001E6710
        {rwSTANDARDNATIVETEXTUREWRITE, _rwXbNativeTextureWrite},   // RW 0x001E67B0
        {rwSTANDARDNATIVETEXTUREREAD, _rwXbNativeTextureRead},     // RW 0x001E6A60
        {rwSTANDARDRASTERGETMIPLEVELS, _rwXbRasterGetMipLevels},   // RW 0x001DCEB0
    };
    for (RwInt32 i = 0; i < count; i++)
        fns[i] = _rwXbStandardNull;
    for (const Std &s : table)
        if (s.index < count)
            fns[s.index] = s.fn;
    return 1;
}

// The RwVideoMode RenderWare reports (rwDEVICESYSTEMGETMODEINFO).
struct RwVideoMode { RwInt32 width, height, depth, flags, refRate, format; };

// RW 0x001DE3C0: the device's system function
static RwBool XbDeviceSystem(RwInt32 option, void *pOut, void *pInOut, RwInt32 nIn)
{
    switch (option) {
    case rwDEVICESYSTEMOPEN:
        return DeviceSystemOpen(pInOut);
    case rwDEVICESYSTEMCLOSE:
    case rwDEVICESYSTEMFOCUS:
        return 1;
    case rwDEVICESYSTEMSTART:
        return DeviceSystemStart();
    case rwDEVICESYSTEMSTOP:
        _rwXbIm2DClose();
        _rwXbRasterClose();
        _rwXbMemoryClose();
        D3DDevice_Release();
        _RwXbDevice.device = 0;
        return 1;
    case rwDEVICESYSTEMREGISTER:
        *(RwDevice *)pOut = *_rwDeviceGetHandle();
        s_driverMemFuncs = (const RwMemoryFunctions *)pInOut;
        return 1;
    case rwDEVICESYSTEMGETNUMMODES:
        *(RwInt32 *)pOut = _RwXbDevice.numModes;
        return 1;
    case rwDEVICESYSTEMGETMODEINFO: {
        if (nIn < 0 || nIn >= _RwXbDevice.numModes)
            return 0;
        D3DDISPLAYMODE dm;
        Direct3D_EnumAdapterModes(0, nIn, &dm);
        RwVideoMode *vm = (RwVideoMode *)pOut;
        vm->width = dm.Width;
        vm->height = dm.Height;
        vm->depth = _rwXbFormatDepth(dm.Format);
        vm->refRate = dm.RefreshRate;
        vm->flags = 1;                                  // rwVIDEOMODEEXCLUSIVE
        vm->format = _rwXbFormatToRasterFormat(dm.Format);
        if (dm.Flags & 0x20) vm->flags = 3;             // interlaced
        if (dm.Flags & 0x40) vm->flags |= 0x200;        // progressive
        if (dm.Flags & 0x10) vm->flags |= 0x100;        // widescreen
        if (dm.Flags & 0x80) vm->flags |= 0x400;        // field
        if (dm.Flags & 0x100) vm->flags |= 0x800;       // 10x11 pixel aspect
        return 1;
    }
    case rwDEVICESYSTEMUSEMODE: {
        if (nIn < 0 || nIn >= _RwXbDevice.numModes)
            return 0;
        D3DDISPLAYMODE dm;
        Direct3D_EnumAdapterModes(0, nIn, &dm);
        _RwXbDevice.mode.width = dm.Width;
        _RwXbDevice.mode.height = dm.Height;
        _RwXbDevice.mode.format = dm.Format;
        _RwXbDevice.mode.flags = dm.Flags;
        _RwXbDevice.mode.refreshRate = dm.RefreshRate;
        _RwXbDevice.depth = _rwXbFormatDepth(dm.Format);
        _RwXbDevice.currentMode = nIn;
        return 1;
    }
    case rwDEVICESYSTEMGETMODE:
        *(RwInt32 *)pOut = _RwXbDevice.currentMode;
        return 1;
    case rwDEVICESYSTEMSTANDARDS:
        return DeviceSystemStandards((RwStandardFuncPtr *)pOut, nIn);
    case rwDEVICESYSTEMGETNUMSUBSYSTEMS:
        *(RwInt32 *)pOut = 1;
        return 1;
    case rwDEVICESYSTEMGETSUBSYSTEMINFO:
        if (nIn != 0) {
            RWERROR(2);   // "Invalid subsystem number"
            return 0;
        }
        RWSRCGLOBAL(stringFuncs).vecStrcpy((char *)pOut, _RwXbDevice.subSystemName);
        return 1;
    case rwDEVICESYSTEMGETCURRENTSUBSYSTEM:
        *(RwInt32 *)pOut = 0;
        return 1;
    case rwDEVICESYSTEMSETSUBSYSTEM:
        return nIn == 0;
    case rwDEVICESYSTEMINITIATESTOP:
        D3DDevice_SetVertexShader(0);
        D3DDevice_SetPixelShader(0);
        return 0;
    case rwDEVICESYSTEMGETMAXTEXTURESIZE:
        *(RwInt32 *)pOut = 4096;
        return 1;
    case rwDEVICESYSTEMGETID:
        *(RwUInt16 *)pOut = 8;   // rwDEVICE_XBOX
        return 1;
    case rwDEVICESYSTEMINITPIPELINE:
    case rwDEVICESYSTEMGETTEXMEMSIZE:
    case rwDEVICESYSTEMRXPIPELINEREQUESTPIPE:
    case rwDEVICESYSTEMGETMETRICBLOCK:
        return 1;
    default:
        return 0;   // rwDEVICESYSTEMFINALIZESTART included
    }
}

// The device table (RW 0x003C0AD0): gamma 1, z range 0..1, the render-state and Im2D entry points; no Im3D.
static RwDevice s_xbDevice = {
    1.0f, XbDeviceSystem, 0.0f, 1.0f,
    _rwXbRenderStateSet,           // RW 0x001DA760
    _rwXbRenderStateGet,           // RW 0x001D9700
    (void *)_rwXbIm2DRenderLine,               // RW 0x001E5F80
    (void *)_rwXbIm2DRenderTriangle,           // RW 0x001E60B0
    (void *)_rwXbIm2DRenderPrimitive,          // RW 0x001E6250
    (void *)_rwXbIm2DRenderIndexedPrimitive,   // RW 0x001E6490
    0, 0, 0, 0,
};

// RW 0x001DE6C0 _rwDeviceGetHandle
RwDevice *_rwDeviceGetHandle() { return &s_xbDevice; }
