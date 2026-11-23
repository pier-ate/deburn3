// PC port: RenderWare src/bacamera.c -- cameras: the camera module, RwCameraCreate, begin / end update.
#include "rwport.h"

#include <stdio.h>

// cameraTKList (RW 0x003C0810): rwport.h

extern RwModuleInfo cameraModule;          // RW 0x0041AA68
extern RwFreeList s_cameraFreeListSpace;   // RW 0x0041AA44
// RwCameraSetFreeListCreateParams' values (.data): entries per block, blocks to preallocate
extern RwInt32 s_cameraFreeListBlockSize;  // RW 0x003C0828
extern RwInt32 s_cameraFreeListPrealloc;   // RW 0x003C082C

// The game reads the current camera (RwEngineInstance->curCamera) as g_glowViewBlock (0x007592A0,
// src/render/render_016.cpp): the same memory, nothing to mirror.

static RwFreeList *&CameraFreeList() { return *RwEngineGlobal<RwFreeList *>(cameraModule.globalsOffset); }

typedef RwCamera *(*RwCameraUpdateFn)(RwCamera *camera);

// RwCamera as RenderWare declares it (include/rw/rwcore.h has frameBuffer / zBuffer).
struct RwCameraFull {                   // 0x190 (cameraTKList.origSizeOfStruct)
    RwObjectHasFrame object;            // +0x00 (sync = the frustum update)
    RwInt32 projectionType;             // +0x14 rwPERSPECTIVE = 1
    RwCameraUpdateFn beginUpdate;       // +0x18
    RwCameraUpdateFn endUpdate;         // +0x1C
    RwMatrix viewMatrix;                // +0x20
    RwRaster *frameBuffer;              // +0x60
    RwRaster *zBuffer;                  // +0x64
    RwV2d viewWindow;                   // +0x68
    RwV2d recipViewWindow;              // +0x70
    RwV2d viewOffset;                   // +0x78
    RwReal nearPlane;                   // +0x80
    RwReal farPlane;                    // +0x84
    RwReal fogPlane;                    // +0x88
    RwReal zScale, zShift;              // +0x8C
    RwUInt8 frustum[0x190 - 0x94];      // +0x94 frustum planes, bounding box, corners
};
static_assert(sizeof(RwCameraFull) == 0x190, "RwCamera size");
static_assert(offsetof(RwCameraFull, frameBuffer) == 0x60, "RwCamera.frameBuffer");

// RW 0x001D9230 _rwCameraOpen
void *_rwCameraOpen(void *instance, RwInt32 offset, RwInt32)
{
    cameraModule.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(cameraTKList.sizeOfStruct, s_cameraFreeListBlockSize, 16,
                                                         s_cameraFreeListPrealloc,
                                                         &s_cameraFreeListSpace, rwMEMHINTDUR_GLOBAL | 5);
    CameraFreeList() = fl;
    if (!fl)
        return 0;
    cameraModule.numInstances++;
    return instance;
}

// RW 0x001D91F0 _rwCameraClose
void *_rwCameraClose(void *instance, RwInt32, RwInt32)
{
    if (CameraFreeList()) {
        RwFreeListDestroy(CameraFreeList());
        CameraFreeList() = 0;
    }
    cameraModule.numInstances--;
    return instance;
}

static void SetCurrentCamera(void *camera) { RWSRCGLOBAL(curCamera) = camera; }

// RW 0x001D9130: the camera's frame sync -- recompute the view frustum planes and corners (perspective
// 0x1D88E0 / 0x1D7D90, parallel 0x1D8FA0 / 0x1D8A80, bounding box 0x1E1370). Not ported yet: the frustum stays as
// it is (headless rendering draws nothing; culling tests see stale planes). Reported once.
static void *CameraSync(void *camera)
{
    static bool warned;
    if (!warned) {
        warned = true;
        fprintf(stderr, "b3port: PORT-GAP: RenderWare camera frustum sync (0x001D9130) not ported; frustum left unset\n");
    }
    return camera;
}

extern "C" RwBool _rwFrameSyncDirty(void);   // baframe.cpp

// RW 0x001D91B0: the default beginUpdate
static RwCamera *CameraBeginUpdate(RwCamera *camera)
{
    SetCurrentCamera(camera);
    _rwFrameSyncDirty();
    if (!RWSRCGLOBAL(stdFunc)[rwSTANDARDCAMERABEGINUPDATE](0, camera, 0))
        return 0;
    return camera;
}

// RW 0x001D9180: the default endUpdate
static RwCamera *CameraEndUpdate(RwCamera *camera)
{
    if (!RWSRCGLOBAL(stdFunc)[rwSTANDARDCAMERAENDUPDATE](0, camera, 0))
        return 0;
    SetCurrentCamera(0);
    return camera;
}

// RW 0x001D9510 RwCameraCreate
extern "C" RwCamera *RwCameraCreate(void)
{
    RwCameraFull *c = (RwCameraFull *)RwFreeListAlloc(CameraFreeList(), rwMEMHINTDUR_EVENT | 5);
    if (!c)
        return 0;
    c->viewWindow.x = c->viewWindow.y = 1.0f;
    c->recipViewWindow.x = c->recipViewWindow.y = 1.0f;
    c->viewOffset.x = c->viewOffset.y = 0.0f;
    c->nearPlane = 0.05f;
    c->farPlane = 10.0f;
    c->fogPlane = 5.0f;
    c->object.object.type = 4;   // rwCAMERA
    c->object.object.subType = c->object.object.flags = c->object.object.privateFlags = 0;
    c->object.object.parent = 0;
    c->object.sync = CameraSync;
    c->beginUpdate = CameraBeginUpdate;
    c->endUpdate = CameraEndUpdate;
    c->frameBuffer = 0;
    c->zBuffer = 0;
    c->projectionType = 1;   // rwPERSPECTIVE
    // z scale / shift: map [near, far] (shrunk by 1/10000 of the device's z range at each end) onto the device's
    RwReal zNear = RWSRCGLOBAL(dOpenDevice).zBufferNear, zFar = RWSRCGLOBAL(dOpenDevice).zBufferFar;
    RwReal border = (zFar - zNear) * 0.0001f;
    RwReal hi = zFar - border, lo = zNear + border;
    c->zScale = (hi - lo) * -0.050251257f;
    c->zShift = ((hi + lo) - c->zScale * 20.1f) * 0.5f;
    *(RwUInt32 *)((RwUInt8 *)c + 0x2C) = 0;   // viewMatrix.flags
    _rwPluginRegistryInitObject(&cameraTKList, c);
    return (RwCamera *)c;
}

// RW 0x001D9290 RwCameraBeginUpdate / 0x001D9280 RwCameraEndUpdate
extern "C" RwCamera *RwCameraBeginUpdate(RwCamera *camera) { return ((RwCameraFull *)camera)->beginUpdate(camera); }
extern "C" RwCamera *RwCameraEndUpdate(RwCamera *camera) { return ((RwCameraFull *)camera)->endUpdate(camera); }

// The game's name for RwCameraEndUpdate (include/frontend/feview.h: "RwObjectRelease", 0x001D9280).
void RwObjectRelease(int camera) { RwCameraEndUpdate((RwCamera *)(size_t)camera); }

// z scale / shift for the clip planes (inlined into RwCameraSetNearClipPlane / RwCameraSetFarClipPlane):
// map [near, far] (1/z for perspective cameras), shrunk by 1/10000 of the device's z range at each end, onto it.
static void CameraUpdateZScaleShift(RwCameraFull *c)
{
    RwReal n = c->nearPlane, f = c->farPlane;
    if (c->projectionType != 2) {   // not rwPARALLEL
        n = 1.0f / n;
        f = 1.0f / f;
    }
    RwReal zNear = RWSRCGLOBAL(dOpenDevice).zBufferNear, zFar = RWSRCGLOBAL(dOpenDevice).zBufferFar;
    RwReal border = (zFar - zNear) * 0.0001f;
    RwReal hi = zFar - border, lo = zNear + border;
    c->zScale = (hi - lo) / (f - n);
    c->zShift = ((hi + lo) - (n + f) * c->zScale) * 0.5f;
    if (c->object.object.parent)
        RwFrameUpdateObjects((RwFrame *)c->object.object.parent);
}

// RW 0x001D92A0 RwCameraSetNearClipPlane
extern "C" RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    c->nearPlane = nearClip;
    CameraUpdateZScaleShift(c);
    return camera;
}

// RW 0x001D9360 RwCameraSetFarClipPlane
extern "C" RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    c->farPlane = farClip;
    CameraUpdateZScaleShift(c);
    return camera;
}

// RW 0x001D9450 RwCameraSetViewWindow
extern "C" RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    c->viewWindow = *viewWindow;
    c->recipViewWindow.x = 1.0f / c->viewWindow.x;
    c->recipViewWindow.y = 1.0f / c->viewWindow.y;
    if (c->object.object.parent)
        RwFrameUpdateObjects((RwFrame *)c->object.object.parent);
    return camera;
}

extern "C" RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags);   // baraster.cpp

// RW 0x001D9420 RwCameraShowRaster: present the camera's frame buffer
extern "C" RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags)
{
    return RwRasterShowRaster(((RwCameraFull *)camera)->frameBuffer, dev, flags) ? camera : 0;
}
// The game's other names for it (src/app/discerror.cpp "RwCameraSetup", src/assets/assets_001.cpp).
void RwCameraSetup(int camera, int dev, int flags)
{
    RwCameraShowRaster((RwCamera *)(size_t)camera, (void *)(size_t)dev, (RwUInt32)flags);
}

// RW 0x001E0950 _rwObjectHasFrameReleaseFrame: off its frame's object list
static void ObjectHasFrameReleaseFrame(RwObjectHasFrame *o)
{
    if (o->object.parent)
        rwLLLinkRemove(&o->lFrame);
}

// RW 0x001D94D0 RwCameraDestroy
extern "C" RwInt32 RwCameraDestroy(RwCamera *camera)
{
    _rwPluginRegistryDeInitObject(&cameraTKList, camera);
    ObjectHasFrameReleaseFrame((RwObjectHasFrame *)camera);
    RwFreeListFree(CameraFreeList(), camera);
    return 1;
}
