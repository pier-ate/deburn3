// PC port: RenderWare driver/xbox camera standard functions -- begin / end update (view and projection
// transforms, render target and viewport from the camera's rasters) and clear. D3D calls go to port/xd3d.
#include "../../rwport.h"
#include "xbdriver.h"

#include <xtl.h>

// the camera as the driver reads it (port/rw/bacamera.cpp's RwCameraFull)
struct XbCamera {
    RwObjectHasFrame object;            // +0x00
    RwInt32 projectionType;             // +0x14 rwPARALLEL = 2
    void *beginUpdate, *endUpdate;      // +0x18
    RwMatrix viewMatrix;                // +0x20
    RwRasterFull *frameBuffer;          // +0x60
    RwRasterFull *zBuffer;              // +0x64
    RwV2d viewWindow;                   // +0x68
    RwV2d recipViewWindow;              // +0x70
    RwV2d viewOffset;                   // +0x78
    RwReal nearPlane, farPlane;         // +0x80
};

extern void *s_rwXbCurrentCamera;            // RW 0x00759280 the camera between begin and end update
extern D3DMATRIX s_rwXbProjection;           // RW 0x003C0A90 the projection matrix the driver keeps (.data)
extern const DWORD s_rwXbClearFlags[];       // RW 0x0036C7D0 rwCAMERACLEAR* -> D3DCLEAR_* (.rdata)
extern D3DSurface *s_currentRenderTarget;    // RW 0x0041AB54
extern D3DSurface *s_currentDepthStencil;    // RW 0x0041AB58

enum { rwPARALLEL = 2 };

// the XDK's D3DTexture_GetSurfaceLevel2: the level's surface with a reference added
static D3DSurface *D3DTexture_GetSurfaceLevel2(D3DTexture *t, UINT level)
{
    D3DSurface *s = 0;
    D3DTexture_GetSurfaceLevel(t, level, &s);
    return s;
}
enum { rwFRAMEPRIVATEHIERARCHYSYNCLTM = 1, rwFRAMEPRIVATESUBTREESYNCLTM = 4 };

extern "C" RwMatrix *_rwMatrixMultiply(RwMatrix *dst, const RwMatrix *a, const RwMatrix *b);   // bamatrix.cpp

// RW 0x001E1630: the LTMs of a sibling chain and its subtrees (no object sync)
static void FrameLTMChildren(RwFrameFull *f, RwUInt32 dirty)
{
    for (; f; f = f->next) {
        RwUInt32 d = f->object.privateFlags | dirty;
        if (d & rwFRAMEPRIVATESUBTREESYNCLTM)
            _rwMatrixMultiply(&f->ltm, &f->modelling, &((RwFrameFull *)f->object.parent)->ltm);
        f->object.privateFlags &= ~rwFRAMEPRIVATESUBTREESYNCLTM;
        FrameLTMChildren(f->child, d);
    }
}

// RW 0x001DD280 RwFrameGetLTM (the hierarchy's LTMs brought up to date first: 0x1E1690)
extern "C" RwMatrix *RwFrameGetLTM(RwFrame *frame)
{
    RwFrameFull *f = (RwFrameFull *)frame;
    RwFrameFull *root = f->root;
    RwUInt8 flags = root->object.privateFlags;
    if (flags & rwFRAMEPRIVATEHIERARCHYSYNCLTM) {
        if (flags & rwFRAMEPRIVATESUBTREESYNCLTM)
            root->ltm = root->modelling;
        FrameLTMChildren(root->child, flags);
        root->object.privateFlags = flags & 0xFA;
    }
    return &f->ltm;
}

// RW 0x001E0740 RwMatrixInvert (identity: a copy; orthonormal: the transpose; else the general inverse 0x1E0130)
extern "C" RwMatrix *RwMatrixInvert(RwMatrix *dst, const RwMatrix *m)
{
    if (m->flags & 0x20000) {
        *dst = *m;
        return dst;
    }
    if ((m->flags & 3) == 3) {
        dst->right.x = m->right.x; dst->right.y = m->up.x; dst->right.z = m->at.x;
        dst->up.x = m->right.y; dst->up.y = m->up.y; dst->up.z = m->at.y;
        dst->at.x = m->right.z; dst->at.y = m->up.z; dst->at.z = m->at.z;
        dst->pos.x = -(m->pos.x * m->right.x + m->pos.y * m->right.y + m->pos.z * m->right.z);
        dst->pos.y = -(m->pos.x * m->up.x + m->pos.y * m->up.y + m->pos.z * m->up.z);
        dst->pos.z = -(m->pos.x * m->at.x + m->pos.y * m->at.y + m->pos.z * m->at.z);
        dst->flags = 3;
        return dst;
    }
    // general 3x3 inverse by cofactors (row vectors), then the translation
    const RwV3d &a = m->right, &b = m->up, &c = m->at;
    RwReal c00 = b.y * c.z - b.z * c.y, c01 = b.z * c.x - b.x * c.z, c02 = b.x * c.y - b.y * c.x;
    RwReal det = a.x * c00 + a.y * c01 + a.z * c02;
    RwReal r = det != 0.0f ? 1.0f / det : 0.0f;
    RwMatrix o;
    o.right.x = c00 * r;                       o.right.y = (a.z * c.y - a.y * c.z) * r; o.right.z = (a.y * b.z - a.z * b.y) * r;
    o.up.x = c01 * r;                          o.up.y = (a.x * c.z - a.z * c.x) * r;    o.up.z = (a.z * b.x - a.x * b.z) * r;
    o.at.x = c02 * r;                          o.at.y = (a.y * c.x - a.x * c.y) * r;    o.at.z = (a.x * b.y - a.y * b.x) * r;
    const RwV3d &p = m->pos;
    o.pos.x = -(p.x * o.right.x + p.y * o.up.x + p.z * o.at.x);
    o.pos.y = -(p.x * o.right.y + p.y * o.up.y + p.z * o.at.y);
    o.pos.z = -(p.x * o.right.z + p.y * o.up.z + p.z * o.at.z);
    o.flags = 0;
    o.pad1 = o.pad2 = 0;
    *dst = o;
    return dst;
}

static void SetTextureStageState(DWORD stage, DWORD state, DWORD value)   // RW 0x001D7150
{
    g_rwXbStageState[state][stage] = value;
    D3DDevice_SetTextureStageStateNotInline(stage, (D3DTEXTURESTAGESTATETYPE)state, value);
}

static void SetRenderState(DWORD state, DWORD value)   // RW 0x001D7130
{
    g_rwXbRenderState[state] = value;
    D3DDevice_SetRenderStateNotInline((D3DRENDERSTATETYPE)state, value);
}

extern D3DPRESENT_PARAMETERS s_presentParams;       // RW 0x0041AB10

// RW 0x001DDAF0 rwSTANDARDRASTERSHOWRASTER: nIn bit 0 = wait for the vertical blank (presentation interval one,
// else immediate; render state 0x7F = D3DRS_PRESENTATIONINTERVAL), then swap
RWXB_STD(_rwXbRasterShowRaster)
{
    (void)pOut; (void)pInOut;
    UINT &interval = s_presentParams.FullScreen_PresentationInterval;
    if (nIn & 1) {
        if (interval == 0x80000000u) {
            interval = 1;
            SetRenderState(0x7F, 1);
        }
    } else if (interval != 0x80000000u) {
        interval = 0x80000000u;
        SetRenderState(0x7F, 0x80000000u);
    }
    D3DDevice_Swap(0);
    return 1;
}

// RW 0x001DD7F0: render target and depth surface from the camera's rasters, then the viewport
static RwBool SetCameraTargets(XbCamera *cam)
{
    RwRasterFull *zr = cam->zBuffer;
    D3DSurface *depth = 0;
    bool releaseDepth = false;
    if (zr) {
        RwXboxRasterExt *ze = RASTEREXTFROMRASTER(zr->parent);
        if ((zr->cType & rwRASTERTYPEMASK) == rwRASTERTYPEZBUFFER) {
            depth = (D3DSurface *)ze->texture;
        } else {
            depth = D3DTexture_GetSurfaceLevel2((D3DTexture *)ze->texture, 0);
            releaseDepth = true;
        }
    }
    RwRasterFull *fb = cam->frameBuffer;
    D3DVIEWPORT8 vp = {(DWORD)fb->nOffsetX, (DWORD)fb->nOffsetY, (DWORD)fb->width, (DWORD)fb->height, 0.0f, 1.0f};
    RwXboxRasterExt *fe = RASTEREXTFROMRASTER(fb->parent);
    D3DSurface *target;
    if (fb->cType == rwRASTERTYPECAMERATEXTURE) {
        RwUInt8 *raw = (RwUInt8 *)fe;     // +0x14 cube map, +0x15 its face (the extension as the driver uses it here)
        if (!raw[0x14])
            target = D3DTexture_GetSurfaceLevel2((D3DTexture *)fe->texture, 0);
        else
            target = D3DCubeTexture_GetCubeMapSurface2((D3DCubeTexture *)fe->texture, (D3DCUBEMAP_FACES)raw[0x15], 0);
        if (target != s_currentRenderTarget || depth != s_currentDepthStencil) {
            s_currentRenderTarget = target;
            s_currentDepthStencil = depth;
            _rwXbSetRenderTarget(target, depth);
        }
        D3DResource_Release((D3DResource *)target);
    } else {
        target = (D3DSurface *)fe->texture;
        if (target != s_currentRenderTarget || depth != s_currentDepthStencil) {
            s_currentRenderTarget = target;
            s_currentDepthStencil = depth;
            _rwXbSetRenderTarget(target, depth);
        }
    }
    if (releaseDepth)
        D3DResource_Release((D3DResource *)depth);
    D3DDevice_SetViewport(&vp);
    return 1;
}

// RW 0x001DD910 rwSTANDARDCAMERABEGINUPDATE: view = the inverse of the camera frame's LTM with x negated (RenderWare
// is right-handed, D3D left-handed), the projection from the view window / offset / clip planes
RWXB_STD(_rwXbCameraBeginUpdate)
{
    XbCamera *cam = (XbCamera *)pInOut;
    s_rwXbCurrentCamera = cam;
    RwMatrix inv;
    RwMatrixInvert(&inv, RwFrameGetLTM((RwFrame *)cam->object.object.parent));
    D3DMATRIX view;
    view._11 = -inv.right.x; view._12 = inv.right.y; view._13 = inv.right.z; view._14 = 0.0f;
    view._21 = -inv.up.x;    view._22 = inv.up.y;    view._23 = inv.up.z;    view._24 = 0.0f;
    view._31 = -inv.at.x;    view._32 = inv.at.y;    view._33 = inv.at.z;    view._34 = 0.0f;
    view._41 = -inv.pos.x;   view._42 = inv.pos.y;   view._43 = inv.pos.z;   view._44 = 1.0f;
    D3DDevice_SetTransform((D3DTRANSFORMSTATETYPE)0, &view);

    D3DMATRIX &p = s_rwXbProjection;
    p._11 = cam->recipViewWindow.x;
    p._22 = cam->recipViewWindow.y;
    p._31 = cam->viewOffset.x * cam->recipViewWindow.x;
    p._32 = cam->viewOffset.y * cam->recipViewWindow.y;
    p._41 = -(cam->viewOffset.x * cam->recipViewWindow.x);
    p._42 = -(cam->viewOffset.y * cam->recipViewWindow.y);
    if (cam->projectionType == rwPARALLEL) {
        p._33 = 1.0f / (cam->farPlane - cam->nearPlane);
        p._34 = 0.0f;
        p._44 = 1.0f;
    } else {
        p._33 = cam->farPlane / (cam->farPlane - cam->nearPlane);
        p._34 = 1.0f;
        p._44 = 0.0f;
    }
    p._43 = -(cam->nearPlane * p._33);
    D3DDevice_SetTransform((D3DTRANSFORMSTATETYPE)1, &p);
    SetCameraTargets(cam);
    SetTextureStageState(0, 0x15, 0);
    SetTextureStageState(0, 0x1C, 0);
    (void)pOut; (void)nIn;
    return 1;
}

// RW 0x001DDAE0 rwSTANDARDCAMERAENDUPDATE
RWXB_STD(_rwXbCameraEndUpdate)
{
    (void)pOut; (void)pInOut; (void)nIn;
    s_rwXbCurrentCamera = 0;
    return 1;
}

// RW 0x001DE0F0 rwSTANDARDCAMERACLEAR: pOut = the camera, pInOut = the RwRGBA, nIn = rwCAMERACLEAR* flags
RWXB_STD(_rwXbCameraClear)
{
    XbCamera *cam = (XbCamera *)pOut;
    if (!SetCameraTargets(cam))
        return 0;
    RwUInt32 flags = (RwUInt32)nIn;
    D3DCOLOR color = 0;
    if (flags & 1) {
        const RwUInt8 *c = (const RwUInt8 *)pInOut;     // RwRGBA: red, green, blue, alpha
        color = ((DWORD)c[3] << 24) | ((DWORD)c[0] << 16) | ((DWORD)c[1] << 8) | c[2];
    }
    RwRasterFull *fb = cam->frameBuffer;
    if (fb->cType == rwRASTERTYPECAMERATEXTURE && fb->parent != fb)
        return _rwPortStdTrap("camera clear of a sub-raster camera texture (0x001DDB40)");
    if ((flags & 2) && _RwXbDevice.zBufferDepth == 32)
        flags |= 4;                                     // a stencil buffer is cleared with the depth
    D3DDevice_Clear(0, 0, s_rwXbClearFlags[flags], color, 1.0f, (DWORD)_RwXbDevice.unused40);
    return 1;
}
