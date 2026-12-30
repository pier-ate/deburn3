/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xbdevice.c: the device: the display modes, D3D's start and end, the
 * camera and the table of functions the engine calls.
 *
 * Written from the game's code; no other source of this file is known. Names are descriptive unless they are RenderWare's public
 * ones.
 */
#include "renderware/xbdriver.h"

#include <xmmintrin.h>

// GLOBAL: 0x0036C788
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xbdevice.c#1 $";

/* what an application learns about a display mode (rwDEVICESYSTEMGETMODEINFO) */
typedef struct RwVideoMode {
    RwInt32  width;                     /* +0x00 */
    RwInt32  height;                    /* +0x04 */
    RwInt32  depth;                     /* +0x08 */
    RwUInt32 flags;                     /* +0x0C, rwVIDEOMODE* */
    RwInt32  refRate;                   /* +0x10 */
    RwInt32  format;                    /* +0x14, rwRASTERFORMAT* */
} RwVideoMode;                          /* 0x18 */

#define rwVIDEOMODEEXCLUSIVE               0x0001
#define rwVIDEOMODEINTERLACE               0x0002
#define rwVIDEOMODE_XBOX_WIDESCREEN        0x0100
#define rwVIDEOMODE_XBOX_PROGRESSIVE       0x0200
#define rwVIDEOMODE_XBOX_FIELD             0x0400
#define rwVIDEOMODE_XBOX_10X11PIXELASPECT  0x0800

#define rwRASTERSHOWVSYNC 0x0001        /* RwRasterShowRaster: wait for the display */

#define RWXBSUBSYSTEMNAME "Xbox"

// GLOBAL: 0x007591E0
RwXbDeviceGlobals _RwXbDevice;
// GLOBAL: 0x00759280
RwCamera *_RwXbCurrentCamera;
// GLOBAL: 0x00759284
RwMemoryFunctions *_RwXbMemoryFunctions;

// GLOBAL: 0x0041AB10
static D3DPRESENT_PARAMETERS presentParams = {0};
/* what is drawn to now */
// GLOBAL: 0x0041AB54
static D3DSurface *currentRenderTarget = NULL;
// GLOBAL: 0x0041AB58
static D3DSurface *currentDepthStencil = NULL;

// GLOBAL: 0x003C0A90
static D3DMATRIX projectionMatrix = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

static RwBool _rwXbDeviceSystem(RwInt32 nOption, void *pOut, void *pInOut, RwInt32 nIn);

// GLOBAL: 0x003C0AD0
static RwDevice xboxDevice = {
    1.0f,
    _rwXbDeviceSystem,
    0.0f, 1.0f,
    _rwXbRenderStateSet,
    _rwXbRenderStateGet,
    (RwIm2DRenderLineFunction)_rwXbIm2DRenderLine,
    (RwIm2DRenderTriangleFunction)_rwXbIm2DRenderTriangle,
    (RwIm2DRenderPrimitiveFunction)_rwXbIm2DRenderPrimitive,
    (RwIm2DRenderIndexedPrimitiveFunction)_rwXbIm2DRenderIndexedPrimitive,
    NULL, NULL, NULL, NULL
};

/* RwCameraClear's flags, plus 4 for the stencil, as D3D's; colour: all four channels */
// GLOBAL: 0x0036C7D0
static const DWORD clearFlags[] = {
    0,
    D3DCLEAR_TARGET,
    D3DCLEAR_ZBUFFER,
    D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
    D3DCLEAR_STENCIL,
    D3DCLEAR_TARGET | D3DCLEAR_STENCIL,
    D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL,
    D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL
};

/* bits per pixel of a display mode's format */
// FUNCTION: 0x001DD3D0
static RwInt32 getFormatDepth(D3DFORMAT format)
{
    switch (format) {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_LIN_A8R8G8B8:
    case D3DFMT_LIN_X8R8G8B8:
        return 32;
    case D3DFMT_X1R5G5B5:
    case D3DFMT_R5G6B5:
    case D3DFMT_LIN_R5G6B5:
    case D3DFMT_LIN_X1R5G5B5:
        return 16;
    default:
        return 0;
    }
}

// FUNCTION: 0x001DD420
static RwInt32 getRasterFormat(D3DFORMAT format)
{
    switch (format) {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_LIN_A8R8G8B8:
        return rwRASTERFORMAT8888;
    case D3DFMT_X8R8G8B8:
    case D3DFMT_LIN_X8R8G8B8:
        return rwRASTERFORMAT888;
    case D3DFMT_R5G6B5:
    case D3DFMT_LIN_R5G6B5:
        return rwRASTERFORMAT565;
    case D3DFMT_X1R5G5B5:
    case D3DFMT_LIN_X1R5G5B5:
        return rwRASTERFORMAT555;
    case D3DFMT_A1R5G5B5:
    case D3DFMT_LIN_A1R5G5B5:
        return rwRASTERFORMAT1555;
    default:
        return rwRASTERFORMATDEFAULT;
    }
}

/* The first mode of the console's settings, for an application that asks for none. The game asks for it too, and then puts its own values
   in most of the members */
// FUNCTION: 0x001DD490
void _rwXbGetDefaultVideoMode(RwXbVideoMode *mode)
{
    D3DDISPLAYMODE displayMode;

    Direct3D_EnumAdapterModes(0, 0, &displayMode);

    mode->width = displayMode.Width;
    mode->height = displayMode.Height;
    mode->format = displayMode.Format;
    mode->backBufferCount = 1;
    mode->multiSampleType = D3DMULTISAMPLE_NONE;
    mode->swapEffect = D3DSWAPEFFECT_DISCARD;
    mode->depthFormat = D3DFMT_D24S8;
    mode->flags = displayMode.Flags;
    mode->refreshRate = displayMode.RefreshRate;
    mode->presentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
}

/* the flags a display mode has to agree in */
#define PRESENTFLAGS_MODE                                                                                               \
    (D3DPRESENTFLAG_WIDESCREEN | D3DPRESENTFLAG_INTERLACED | D3DPRESENTFLAG_PROGRESSIVE | D3DPRESENTFLAG_FIELD |        \
     D3DPRESENTFLAG_10X11PIXELASPECTRATIO)

/* `initParams`: what the application hands to RwEngineOpen; its first word is the display mode, or NULL */
// FUNCTION: 0x001DD4F0
static RwBool openDevice(void **initParams)
{
    const RwXbVideoMode *mode = (const RwXbVideoMode *)*initParams;

    memset(&_RwXbDevice, 0, sizeof(_RwXbDevice));

    _RwXbDevice.d3d = Direct3DCreate8(D3D_SDK_VERSION);
    if (!_RwXbDevice.d3d) {
        return FALSE;
    }

    RWSRCGLOBAL(stringFuncs).vecStrcpy(_RwXbDevice.subSystemName, RWXBSUBSYSTEMNAME);
    _RwXbDevice.numModes = Direct3D_GetAdapterModeCount(0);
    _RwXbDevice.currentMode = 0;

    if (mode) {
        RwInt32 i;

        _RwXbDevice.mode = *mode;

        for (i = 0; i < _RwXbDevice.numModes; i++) {
            D3DDISPLAYMODE displayMode;

            Direct3D_EnumAdapterModes(0, i, &displayMode);
            if (displayMode.Width == mode->width && displayMode.Height == mode->height &&
                getRasterFormat(displayMode.Format) == getRasterFormat(mode->format) &&
                (mode->refreshRate == 0 || displayMode.RefreshRate == mode->refreshRate) &&
                displayMode.Flags == (mode->flags & PRESENTFLAGS_MODE)) {
                _RwXbDevice.currentMode = i;
                break;
            }
        }

        if (i >= _RwXbDevice.numModes) {
            _RwXbDevice.d3d = NULL;
            return FALSE;
        }
    } else {
        _rwXbGetDefaultVideoMode(&_RwXbDevice.mode);
    }

    _RwXbDevice.depth = getFormatDepth(_RwXbDevice.mode.format);
    if (_RwXbDevice.mode.depthFormat == D3DFMT_D24S8 || _RwXbDevice.mode.depthFormat == D3DFMT_F24S8 ||
        _RwXbDevice.mode.depthFormat == D3DFMT_LIN_D24S8 || _RwXbDevice.mode.depthFormat == D3DFMT_LIN_F24S8) {
        _RwXbDevice.zBufferDepth = 32;
    } else {
        _RwXbDevice.zBufferDepth = 16;
    }

    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    return TRUE;
}

// FUNCTION: 0x001DD670
static RwBool startDevice(void)
{
    memset(&presentParams, 0, sizeof(presentParams));

    presentParams.SwapEffect = _RwXbDevice.mode.swapEffect;
    presentParams.BackBufferCount = _RwXbDevice.mode.backBufferCount;
    presentParams.BackBufferWidth = _RwXbDevice.mode.width;
    presentParams.BackBufferHeight = _RwXbDevice.mode.height;
    presentParams.BackBufferFormat = _RwXbDevice.mode.format;
    presentParams.EnableAutoDepthStencil = TRUE;
    presentParams.AutoDepthStencilFormat = _RwXbDevice.mode.depthFormat;
    presentParams.MultiSampleType = _RwXbDevice.mode.multiSampleType;
    presentParams.FullScreen_RefreshRateInHz = _RwXbDevice.mode.refreshRate;
    presentParams.Flags = _RwXbDevice.mode.flags;
    presentParams.FullScreen_PresentationInterval = _RwXbDevice.mode.presentationInterval;

    if (Direct3D_CreateDevice(0, D3DDEVTYPE_HAL, NULL, D3DCREATE_HARDWARE_VERTEXPROCESSING, &presentParams,
                              &_RwXbDevice.device) != D3D_OK) {
        return FALSE;
    }

    /* the device keeps them, so the references are given back */
    IDirect3DDevice8_GetRenderTarget(_RwXbDevice.device, &_RwXbDevice.renderTarget);
    D3DResource_Release((D3DResource *)_RwXbDevice.renderTarget);
    IDirect3DDevice8_GetDepthStencilSurface(_RwXbDevice.device, &_RwXbDevice.depthStencil);
    D3DResource_Release((D3DResource *)_RwXbDevice.depthStencil);

    _rwXbRenderStateOpen();
    _rwXbMemoryOpen();
    _rwXbRasterOpen();
    _rwXbIm2DOpen();
    return TRUE;
}

// FUNCTION: 0x001DD760
RwBool _rwDeviceRegisterPlugin(void)
{
    return _rwXbRasterPluginAttach();
}

// FUNCTION: 0x001DD770
void _rwXbSetRenderTarget(D3DSurface *renderTarget, D3DSurface *depthStencil)
{
    if (renderTarget != currentRenderTarget || depthStencil != currentDepthStencil) {
        currentRenderTarget = renderTarget;
        currentDepthStencil = depthStencil;
        RwXbSetRenderTarget(renderTarget, depthStencil);
    }
}

// FUNCTION: 0x001DD7B0
void _rwXbReleaseRenderTarget(void)
{
    _rwXbSetRenderTarget(_RwXbDevice.renderTarget, _RwXbDevice.depthStencil);
}

/*
 * D3D draws into the camera's rasters, within its part of them.
 *
 * ONLY-MATCHING form: the surface stored into itself in the last branch. The compiler drops the store, but it has used one more
 * scratch register by then (they go round: EAX, ECX, EDX), and the last call gets &viewport in EAX as in the game instead of EDX.
 * What the original had there is not known; about 16,000 spellings without such a dropped store keep EDX.
 */
// FUNCTION: 0x001DD7F0
static RwBool setCameraTarget(RwCamera *camera)
{
    RwRaster *raster;
    RwRaster *zBuffer = camera->zBuffer;
    D3DSurface *depthStencil;
    RwBool isDepthReferenced = FALSE;
    D3DVIEWPORT8 viewport;

    if (zBuffer) {
        RwRaster *top = zBuffer->parent;
        RwInt32 extOffset = _RwXbRasterExtOffset;

        if ((zBuffer->cType & rwRASTERTYPEMASK) == rwRASTERTYPEZBUFFER) {
            depthStencil = RWPLUGINOFFSET(RwXbRasterExt, top, extOffset)->d3d.surface;
        } else {
            IDirect3DTexture8_GetSurfaceLevel((D3DTexture *)RWPLUGINOFFSET(RwXbRasterExt, top, extOffset)->d3d.texture, 0,
                                              &depthStencil);
            isDepthReferenced = TRUE;
        }
    } else {
        depthStencil = NULL;
    }

    raster = camera->frameBuffer;
    viewport.X = raster->nOffsetX;
    viewport.Y = raster->nOffsetY;
    viewport.Width = raster->width;
    viewport.Height = raster->height;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;

    if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
        D3DSurface *surface;

        raster = raster->parent;
        if (RWXBRASTEREXT(raster)->cube) {
            IDirect3DCubeTexture8_GetCubeMapSurface((D3DCubeTexture *)RWXBRASTEREXT(raster)->d3d.texture,
                                                    (D3DCUBEMAP_FACES)RWXBRASTEREXT(raster)->face, 0, &surface);
        } else {
            IDirect3DTexture8_GetSurfaceLevel((D3DTexture *)RWXBRASTEREXT(raster)->d3d.texture, 0, &surface);
        }
        _rwXbSetRenderTarget(surface, depthStencil);
        D3DResource_Release((D3DResource *)surface);
    } else {
        raster = raster->parent;
        RWXBRASTEREXT(raster)->d3d.surface = RWXBRASTEREXT(raster)->d3d.surface;
        _rwXbSetRenderTarget(RWXBRASTEREXT(raster)->d3d.surface, depthStencil);
    }

    if (isDepthReferenced) {
        D3DResource_Release((D3DResource *)depthStencil);
    }

    D3DDevice_SetViewport(&viewport);
    return TRUE;
}

/* RenderWare's camera looks along +z with x to the left; D3D's x points to the right, so x is mirrored */
// FUNCTION: 0x001DD910
RwBool _rwXbCameraBeginUpdate(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwCamera *camera = (RwCamera *)pInOut;
    __declspec(align(16)) D3DMATRIX view;

    _RwXbCurrentCamera = camera;

    RwMatrixInvert((RwMatrix *)&view, RwFrameGetLTM((RwFrame *)rwObjectGetParent(camera)));
    view._11 = -view._11;
    view._14 = 0.0f;
    view._21 = -view._21;
    view._24 = 0.0f;
    view._31 = -view._31;
    view._34 = 0.0f;
    view._41 = -view._41;
    view._44 = 1.0f;
    D3DDevice_SetTransform(D3DTS_VIEW, &view);

    projectionMatrix._11 = camera->recipViewWindow.x;
    projectionMatrix._22 = camera->recipViewWindow.y;
    projectionMatrix._31 = camera->recipViewWindow.x * camera->viewOffset.x;
    projectionMatrix._32 = camera->recipViewWindow.y * camera->viewOffset.y;
    projectionMatrix._41 = 0.0f - camera->recipViewWindow.x * camera->viewOffset.x;
    projectionMatrix._42 = 0.0f - camera->recipViewWindow.y * camera->viewOffset.y;
    if (camera->projectionType == rwPARALLEL) {
        projectionMatrix._33 = 1.0f / (camera->farPlane - camera->nearPlane);
        projectionMatrix._34 = 0.0f;
        projectionMatrix._44 = 1.0f;
    } else {
        projectionMatrix._33 = camera->farPlane / (camera->farPlane - camera->nearPlane);
        projectionMatrix._34 = 1.0f;
        projectionMatrix._44 = 0.0f;
    }
    projectionMatrix._43 = -(camera->nearPlane * projectionMatrix._33);
    D3DDevice_SetTransform(D3DTS_PROJECTION, &projectionMatrix);

    setCameraTarget(camera);

    RwXbSetTextureStageStateNow(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    RwXbSetTextureStageStateNow(0, D3DTSS_TEXCOORDINDEX, 0);
    return TRUE;
}

// FUNCTION: 0x001DDAE0
RwBool _rwXbCameraEndUpdate(void *pOut, void *pInOut, RwInt32 nIn)
{
    _RwXbCurrentCamera = NULL;
    return TRUE;
}

/* shows the device's back buffer, whichever raster the caller names */
// FUNCTION: 0x001DDAF0
RwBool _rwXbRasterShowRaster(void *pOut, void *pInOut, RwInt32 nIn)
{
    if (nIn & rwRASTERSHOWVSYNC) {
        if (presentParams.FullScreen_PresentationInterval == D3DPRESENT_INTERVAL_IMMEDIATE) {
            presentParams.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
            RwXbSetRenderStateNow(D3DRS_PRESENTATIONINTERVAL, D3DPRESENT_INTERVAL_ONE);
        }
    } else {
        if (presentParams.FullScreen_PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE) {
            presentParams.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
            RwXbSetRenderStateNow(D3DRS_PRESENTATIONINTERVAL, D3DPRESENT_INTERVAL_IMMEDIATE);
        }
    }
    D3DDevice_Swap(D3DSWAP_DEFAULT);
    return TRUE;
}

/* a corner of the raster, in the push buffer */
typedef struct ClearVertex {
    RwReal x, y, z, w;
} ClearVertex;

/* the corners' w, probably without effect here; the depth of the rectangle is z = 1, the far plane */
#define CLEARDEPTH 1000000.0f

/* A part of a camera texture: D3D's clear takes no part of a swizzled texture, so a rectangle is drawn. */
// FUNCTION: 0x001DDB40
static void clearWithRectangle(RwInt32 clearMode, RwRaster *raster, D3DCOLOR color)
{
    RwRaster *textureRaster;
    RwBool zWriteEnable;
    RwBool zTestEnable;
    RwBool vertexAlpha;
    RwBool fogEnable;
    RwCullMode cullMode;
    DWORD stencilEnable;
    DWORD stencilFail;
    DWORD stencilZFail;
    DWORD stencilPass;
    DWORD stencilFunc;
    DWORD stencilRef;
    DWORD stencilMask;
    DWORD stencilWriteMask;
    DWORD *push;

    RwXbSetVertexShader(D3DFVF_XYZRHW);
    RwXbSetPixelShader(0);

    _rwXbRenderStateGet(rwRENDERSTATETEXTURERASTER, &textureRaster);
    _rwXbRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTestEnable);
    _rwXbRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWriteEnable);
    _rwXbRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    _rwXbRenderStateGet(rwRENDERSTATEFOGENABLE, &fogEnable);
    _rwXbRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);

    _rwXbRenderStateSetTextureRaster(NULL);
    _rwXbRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    _rwXbRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    _rwXbRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    _rwXbRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

    if (clearMode & rwCAMERACLEARSTENCIL) {
        stencilEnable = g_rwXbRenderState[D3DRS_STENCILENABLE];
        stencilFail = g_rwXbRenderState[D3DRS_STENCILFAIL];
        stencilZFail = g_rwXbRenderState[D3DRS_STENCILZFAIL];
        stencilPass = g_rwXbRenderState[D3DRS_STENCILPASS];
        stencilFunc = g_rwXbRenderState[D3DRS_STENCILFUNC];
        stencilRef = g_rwXbRenderState[D3DRS_STENCILREF];
        stencilMask = g_rwXbRenderState[D3DRS_STENCILMASK];
        stencilWriteMask = g_rwXbRenderState[D3DRS_STENCILWRITEMASK];

        RwXbSetRenderStateMacro(D3DRS_STENCILENABLE, TRUE);
        RwXbSetRenderStateMacro(D3DRS_STENCILFAIL, D3DSTENCILOP_REPLACE);
        RwXbSetRenderStateMacro(D3DRS_STENCILZFAIL, D3DSTENCILOP_REPLACE);
        RwXbSetRenderStateMacro(D3DRS_STENCILPASS, D3DSTENCILOP_REPLACE);
        RwXbSetRenderStateMacro(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
        RwXbSetRenderStateMacro(D3DRS_STENCILREF, _RwXbDevice.stencilClear);
        RwXbSetRenderStateMacro(D3DRS_STENCILMASK, 0xFFFFFFFF);
        RwXbSetRenderStateMacro(D3DRS_STENCILWRITEMASK, 0xFFFFFFFF);
    }

    if (clearMode & rwCAMERACLEARZ) {
        _rwXbRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    } else {
        _rwXbRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    }
    if (!(clearMode & rwCAMERACLEARIMAGE)) {
        RwXbSetRenderStateMacro(D3DRS_COLORWRITEENABLE, 0);
    }

    RwXbSetRenderStateMacro(D3DRS_TEXTUREFACTOR, color);
    RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    RwXbSetStageStateMacro(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    RwXbFlushRenderStates();

    push = D3DDevice_BeginPush(3 + 4 * sizeof(ClearVertex) / sizeof(DWORD) + 2);
    *push++ = D3DPUSH_ENCODE(D3DPUSH_SET_BEGIN_END, 1);
    *push++ = D3DPT_QUADLIST;
    *push++ = D3DPUSH_ENCODE(D3DPUSH_NOINCREMENT_FLAG | D3DPUSH_INLINE_ARRAY, 4 * sizeof(ClearVertex) / sizeof(DWORD));

#define vertex ((ClearVertex *)push)
    vertex[0].x = (RwReal)raster->nOffsetX;
    vertex[0].y = (RwReal)raster->nOffsetY;
    vertex[0].z = 1.0f;
    vertex[0].w = CLEARDEPTH;
    vertex[1].x = (RwReal)raster->nOffsetX;
    vertex[1].y = (RwReal)(raster->nOffsetY + raster->height);
    vertex[1].z = 1.0f;
    vertex[1].w = CLEARDEPTH;
    vertex[2].x = (RwReal)(raster->nOffsetX + raster->width);
    vertex[2].y = (RwReal)(raster->nOffsetY + raster->height);
    vertex[2].z = 1.0f;
    vertex[2].w = CLEARDEPTH;
    vertex[3].x = (RwReal)(raster->nOffsetX + raster->width);
    vertex[3].y = (RwReal)raster->nOffsetY;
    vertex[3].z = 1.0f;
    vertex[3].w = CLEARDEPTH;
#undef vertex
    push += 4 * sizeof(ClearVertex) / sizeof(DWORD);

    *push++ = D3DPUSH_ENCODE(D3DPUSH_SET_BEGIN_END, 1);
    *push++ = 0;
    D3DDevice_EndPush(push);

    if (clearMode & rwCAMERACLEARSTENCIL) {
        RwXbQueueRenderStateMacro(D3DRS_STENCILENABLE, stencilEnable);
        RwXbQueueRenderStateMacro(D3DRS_STENCILFAIL, stencilFail);
        RwXbQueueRenderStateMacro(D3DRS_STENCILZFAIL, stencilZFail);
        RwXbQueueRenderStateMacro(D3DRS_STENCILPASS, stencilPass);
        RwXbQueueRenderStateMacro(D3DRS_STENCILFUNC, stencilFunc);
        RwXbQueueRenderStateMacro(D3DRS_STENCILREF, stencilRef);
        RwXbQueueRenderStateMacro(D3DRS_STENCILMASK, stencilMask);
        RwXbQueueRenderStateMacro(D3DRS_STENCILWRITEMASK, stencilWriteMask);
    }
    if (!(clearMode & rwCAMERACLEARIMAGE)) {
        RwXbQueueRenderStateMacro(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
    }

    _rwXbRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)zTestEnable);
    _rwXbRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)zWriteEnable);
    _rwXbRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlpha);
    _rwXbRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)fogEnable);
    _rwXbRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
    _rwXbRenderStateSetTextureRaster(textureRaster);
}

// FUNCTION: 0x001DE0F0
RwBool _rwXbCameraClear(void *pOut, void *pInOut, RwInt32 nIn)
{
    RwCamera *camera = (RwCamera *)pOut;
    const RwRGBA *color = (const RwRGBA *)pInOut;
    RwRaster *raster;
    D3DCOLOR packedColor = 0;

    if (!setCameraTarget(camera)) {
        return FALSE;
    }

    if (nIn & rwCAMERACLEARIMAGE) {
        packedColor = D3DCOLOR_ARGB(color->alpha, color->red, color->green, color->blue);
    }

    raster = camera->frameBuffer;
    if (raster->cType == rwRASTERTYPECAMERATEXTURE && raster != raster->parent) {
        clearWithRectangle(nIn, raster, packedColor);
    } else {
        /* depth and stencil share their words: both together are faster to clear */
        if ((nIn & rwCAMERACLEARZ) && _RwXbDevice.zBufferDepth == 32) {
            nIn |= rwCAMERACLEARSTENCIL;
        }
        D3DDevice_Clear(0, NULL, clearFlags[nIn], packedColor, 1.0f, _RwXbDevice.stencilClear);
    }
    return TRUE;
}

/* for what this driver does not do; the linker folded it with the game's functions that return FALSE */
// EXTERN: 0x00024B90
static RwBool standardNotSupported(void *pOut, void *pInOut, RwInt32 nIn)
{
    return FALSE;
}

typedef struct RwStandard {
    RwInt32        nStandard;
    RwStandardFunc fpStandard;
} RwStandard;

/* `functions` gets the driver's function for each of the engine's `numFunctions` numbers */
// FUNCTION: 0x001DE190
static RwBool getStandards(RwStandardFunc *functions, RwInt32 numFunctions)
{
    RwStandard standards[] = {
        { rwSTANDARDCAMERABEGINUPDATE, _rwXbCameraBeginUpdate },
        { rwSTANDARDCAMERAENDUPDATE, _rwXbCameraEndUpdate },
        { rwSTANDARDCAMERACLEAR, _rwXbCameraClear },
        { rwSTANDARDRASTERSHOWRASTER, _rwXbRasterShowRaster },
        { rwSTANDARDRGBTOPIXEL, _rwXbRGBToPixel },
        { rwSTANDARDPIXELTORGB, _rwXbPixelToRGB },
        { rwSTANDARDRASTERSETIMAGE, _rwXbRasterSetFromImage },
        { rwSTANDARDIMAGEGETRASTER, _rwXbImageGetFromRaster },
        { rwSTANDARDRASTERDESTROY, _rwXbRasterDestroy },
        { rwSTANDARDRASTERCREATE, _rwXbRasterCreate },
        { rwSTANDARDIMAGEFINDRASTERFORMAT, _rwXbImageFindRasterFormat },
        { rwSTANDARDTEXTURESETRASTER, _rwXbTextureSetRaster },
        { rwSTANDARDRASTERLOCK, _rwXbRasterLock },
        { rwSTANDARDRASTERUNLOCK, _rwXbRasterUnlock },
        { rwSTANDARDRASTERLOCKPALETTE, _rwXbRasterLockPalette },
        { rwSTANDARDRASTERUNLOCKPALETTE, _rwXbRasterUnlockPalette },
        { rwSTANDARDRASTERCLEAR, _rwXbRasterClear },
        { rwSTANDARDRASTERCLEARRECT, _rwXbRasterClearRect },
        { rwSTANDARDRASTERRENDER, _rwXbRasterRender },
        { rwSTANDARDRASTERRENDERSCALED, _rwXbRasterRenderScaled },
        { rwSTANDARDRASTERRENDERFAST, _rwXbRasterRenderFast },
        { rwSTANDARDSETRASTERCONTEXT, _rwXbSetRasterContext },
        { rwSTANDARDRASTERSUBRASTER, _rwXbRasterSubRaster },
        { rwSTANDARDNATIVETEXTUREGETSIZE, _rwXbNativeTextureGetSize },
        { rwSTANDARDNATIVETEXTUREWRITE, _rwXbNativeTextureWrite },
        { rwSTANDARDNATIVETEXTUREREAD, _rwXbNativeTextureRead },
        { rwSTANDARDRASTERGETMIPLEVELS, _rwXbRasterGetMipLevels }
    };
    RwInt32 numStandards = sizeof(standards) / sizeof(standards[0]);
    RwInt32 i;

    for (i = 0; i < numFunctions; i++) {
        functions[i] = standardNotSupported;
    }
    while (numStandards--) {
        /* the original's slip: it tests the table's first number, not this one's */
        if (standards->nStandard < numFunctions) {
            functions[standards[numStandards].nStandard] = standards[numStandards].fpStandard;
        }
    }
    return TRUE;
}

// FUNCTION: 0x001DE3C0
static RwBool _rwXbDeviceSystem(RwInt32 nOption, void *pOut, void *pInOut, RwInt32 nIn)
{
    switch (nOption) {
    case rwDEVICESYSTEMUSEMODE:
        if (nIn >= 0 && nIn < _RwXbDevice.numModes) {
            D3DDISPLAYMODE displayMode;

            Direct3D_EnumAdapterModes(0, nIn, &displayMode);
            _RwXbDevice.mode.width = displayMode.Width;
            _RwXbDevice.mode.height = displayMode.Height;
            _RwXbDevice.mode.format = displayMode.Format;
            _RwXbDevice.mode.flags = displayMode.Flags;
            _RwXbDevice.mode.refreshRate = displayMode.RefreshRate;
            _RwXbDevice.depth = getFormatDepth(displayMode.Format);
            _RwXbDevice.currentMode = nIn;
            return TRUE;
        }
        return FALSE;

    case rwDEVICESYSTEMGETNUMMODES:
        *(RwInt32 *)pOut = _RwXbDevice.numModes;
        return TRUE;

    case rwDEVICESYSTEMGETMODEINFO:
        if (nIn >= 0 && nIn < _RwXbDevice.numModes) {
            RwVideoMode *videoMode = (RwVideoMode *)pOut;
            D3DDISPLAYMODE displayMode;

            Direct3D_EnumAdapterModes(0, nIn, &displayMode);
            videoMode->width = displayMode.Width;
            videoMode->height = displayMode.Height;
            videoMode->depth = getFormatDepth(displayMode.Format);
            videoMode->refRate = displayMode.RefreshRate;
            videoMode->flags = rwVIDEOMODEEXCLUSIVE;
            videoMode->format = getRasterFormat(displayMode.Format);
            if (displayMode.Flags & D3DPRESENTFLAG_INTERLACED) {
                videoMode->flags |= rwVIDEOMODEINTERLACE;
            }
            if (displayMode.Flags & D3DPRESENTFLAG_PROGRESSIVE) {
                videoMode->flags |= rwVIDEOMODE_XBOX_PROGRESSIVE;
            }
            if (displayMode.Flags & D3DPRESENTFLAG_WIDESCREEN) {
                videoMode->flags |= rwVIDEOMODE_XBOX_WIDESCREEN;
            }
            if (displayMode.Flags & D3DPRESENTFLAG_FIELD) {
                videoMode->flags |= rwVIDEOMODE_XBOX_FIELD;
            }
            if (displayMode.Flags & D3DPRESENTFLAG_10X11PIXELASPECTRATIO) {
                videoMode->flags |= rwVIDEOMODE_XBOX_10X11PIXELASPECT;
            }
            break;
        }
        return FALSE;

    case rwDEVICESYSTEMGETMODE:
        *(RwInt32 *)pOut = _RwXbDevice.currentMode;
        return TRUE;

    case rwDEVICESYSTEMREGISTER:
        *(RwDevice *)pOut = xboxDevice;
        _RwXbMemoryFunctions = (RwMemoryFunctions *)pInOut;
        return TRUE;

    case rwDEVICESYSTEMOPEN:
        return openDevice((void **)pInOut);

    case rwDEVICESYSTEMGETNUMSUBSYSTEMS:
        *(RwInt32 *)pOut = 1;
        return TRUE;

    case rwDEVICESYSTEMGETSUBSYSTEMINFO:
        if (nIn == 0) {
            RWSRCGLOBAL(stringFuncs).vecStrcpy((RwChar *)pOut, _RwXbDevice.subSystemName);
            return TRUE;
        }
        RWERROR((2, "Invalid subsystem number"));
        return FALSE;

    case rwDEVICESYSTEMGETCURRENTSUBSYSTEM:
        *(RwInt32 *)pOut = 0;
        return TRUE;

    case rwDEVICESYSTEMSETSUBSYSTEM:
        return nIn == 0;

    case rwDEVICESYSTEMSTART:
        return startDevice();

    case rwDEVICESYSTEMSTOP:
        _rwXbIm2DClose();
        _rwXbRasterClose();
        _rwXbMemoryClose();
        D3DDevice_Release();
        _RwXbDevice.device = NULL;
        return TRUE;

    case rwDEVICESYSTEMSTANDARDS:
        return getStandards((RwStandardFunc *)pOut, nIn);

    case rwDEVICESYSTEMINITIATESTOP:
        D3DDevice_SetVertexShader(0);
        D3DDevice_SetPixelShader(0);
        return FALSE;

    case rwDEVICESYSTEMGETMAXTEXTURESIZE:
        *(RwInt32 *)pOut = 4096;
        return TRUE;

    /* past the known requests; probably asks for the platform, and 8 is the Xbox. Nothing in the game makes this request */
    case rwDEVICESYSTEMGETMETRICBLOCK + 1:
        *(RwInt16 *)pOut = 8;
        break;

    case rwDEVICESYSTEMCLOSE:
    case rwDEVICESYSTEMFOCUS:
        break;

    default:
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001DE6C0
RwDevice *_rwDeviceGetHandle(void)
{
    return &xboxDevice;
}
