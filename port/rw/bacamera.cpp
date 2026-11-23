// PC port: RenderWare src/bacamera.c -- cameras: the camera module, RwCameraCreate, begin / end update.
#include "rwport.h"

RwPluginRegistry cameraTKList = {0x190, 0x190, 0, 0, 0, 0};   // RW 0x003C0810

static RwModuleInfo cameraModule;          // RW 0x0041AA68
static RwFreeList s_cameraFreeListSpace;   // RW 0x0041AA44

// The game reads the current camera (RwEngineInstance->curCamera) under this name (src/render/render_016.cpp).
struct SGlowViewBlock;
extern SGlowViewBlock *g_glowViewBlock;   // 0x007592A0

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
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(cameraTKList.sizeOfStruct, 4, 16, 1,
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

static void SetCurrentCamera(void *camera)
{
    RWSRCGLOBAL(curCamera) = camera;
    g_glowViewBlock = (SGlowViewBlock *)camera;   // port: the game's alias of the same slot
}

// RW 0x001D9130: the camera's frame sync -- recompute the view frustum (not ported yet)
static void *CameraSync(void *camera)
{
    _rwPortStdTrap("camera frustum sync (0x001D9130)");
    return camera;
}

// RW 0x001D91B0: the default beginUpdate
static RwCamera *CameraBeginUpdate(RwCamera *camera)
{
    SetCurrentCamera(camera);
    _rwPortStdTrap("_rwFrameSyncDirty (0x001E15E0)");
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
