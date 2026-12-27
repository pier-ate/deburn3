/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/bacamera.c: cameras.
 */
#include "renderware/rwcore.h"
#include "renderware/rwmath.h"

// GLOBAL: 0x0036C3D4
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/bacamera.c#2 $";

// GLOBAL: 0x003C0810
RwPluginRegistry cameraTKList = {sizeof(RwCamera), sizeof(RwCamera), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0828
static RwInt32 cameraFreeListBlockSize = 4;
// GLOBAL: 0x003C082C
static RwInt32 cameraFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041AA44
static RwFreeList cameraFreeListStorage;
// GLOBAL: 0x0041AA68
static RwModuleInfo cameraModule;

#define CAMERAFREELIST (*RWPLUGINOFFSET(RwFreeList *, RwEngineInstance, cameraModule.globalsOffset))

/* which corner of a box is the closest one to the plane: 0 or 1 per axis, from the signs of the normal */
#define RwFrustumPlaneSetClosest(p)                                     \
    do {                                                                \
        (p)->closestX = (RwUInt8)((*(RwInt32 *)&(p)->plane.normal.x >> 31) + 1); \
        (p)->closestY = (RwUInt8)((*(RwInt32 *)&(p)->plane.normal.y >> 31) + 1); \
        (p)->closestZ = (RwUInt8)((*(RwInt32 *)&(p)->plane.normal.z >> 31) + 1); \
    } while (0)

/* screen depth = zScale * z' + zShift, with z' = 1 / z in perspective, over the device's range less a small margin */
#define CameraUpdateZShiftScale(camera)                                                         \
    do {                                                                                        \
        RwReal nearScreenZ = RWSRCGLOBAL(dOpenDevice).zBufferNear;                              \
        RwReal farScreenZ = RWSRCGLOBAL(dOpenDevice).zBufferFar;                                \
        RwReal nearPlane, farPlane, margin, zScale, zShift;                                     \
                                                                                                \
        switch ((camera)->projectionType) {                                                     \
        case rwPARALLEL:                                                                        \
            farPlane = (camera)->farPlane;                                                      \
            nearPlane = (camera)->nearPlane;                                                    \
            break;                                                                              \
        case rwPERSPECTIVE:                                                                     \
        default:                                                                                \
            farPlane = 1.0f / (camera)->farPlane;                                               \
            nearPlane = 1.0f / (camera)->nearPlane;                                             \
            break;                                                                              \
        }                                                                                       \
        margin = (farScreenZ - nearScreenZ) * 0.0001f;                                          \
        farScreenZ -= margin;                                                                   \
        nearScreenZ += margin;                                                                  \
        zScale = (farScreenZ - nearScreenZ) / (farPlane - nearPlane);                           \
        zShift = ((farScreenZ + nearScreenZ) - zScale * (nearPlane + farPlane)) * 0.5f;         \
        (camera)->zScale = zScale;                                                              \
        (camera)->zShift = zShift;                                                              \
    } while (0)

// FUNCTION: 0x001D7D90
// NONMATCHING: 2761 bytes for 2887; same calculation, the order of the float operations differs all over (rw1)
static void CameraBuildPerspClipPlanes(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwV3d *corners = camera->frustumCorners;
    RwFrustumPlane *planes = camera->frustumPlanes;
    RwV3d right, up, offset, dir, v, w;

    /* the view window's corners at distance 1, relative to the shifted eye */
    RwV3dScaleMacro(&offset, &ltm->right, -camera->viewOffset.x);
    RwV3dIncrementScaledMacro(&offset, &ltm->up, camera->viewOffset.y);
    RwV3dScaleMacro(&right, &ltm->right, camera->viewWindow.x);
    RwV3dAddMacro(&dir, &ltm->at, &right);
    RwV3dScaleMacro(&right, &right, 2.0f);
    RwV3dScaleMacro(&up, &ltm->up, camera->viewWindow.y);
    RwV3dAddMacro(&dir, &dir, &up);
    RwV3dScaleMacro(&up, &up, 2.0f);
    corners[0] = dir;
    RwV3dSubMacro(&dir, &dir, &right);
    corners[1] = dir;
    RwV3dSubMacro(&dir, &dir, &up);
    corners[2] = dir;
    RwV3dAddMacro(&dir, &dir, &right);
    corners[3] = dir;

/* from the direction in corners[i] to the corner on the near plane and the one on the far plane */
#define CameraCorner(i)                                                         \
    RwV3dSubMacro(&dir, &corners[i], &offset);                                  \
    RwV3dAddMacro(&corners[i], &ltm->pos, &offset);                             \
    RwV3dIncrementScaledMacro(&corners[i], &dir, camera->nearPlane);            \
    RwV3dAddMacro(&corners[(i) + 4], &ltm->pos, &offset);                       \
    RwV3dIncrementScaledMacro(&corners[(i) + 4], &dir, camera->farPlane)

    CameraCorner(0);
    CameraCorner(1);
    CameraCorner(2);
    CameraCorner(3);

    /* far, near */
    planes[0].plane.normal = ltm->at;
    planes[0].plane.distance = RwV3dDotProductMacro(&corners[4], &ltm->at);
    RwFrustumPlaneSetClosest(&planes[0]);
    RwV3dNegateMacro(&planes[1].plane.normal, &planes[0].plane.normal);
    planes[1].plane.distance = RwV3dDotProductMacro(&corners[0], &planes[1].plane.normal);
    RwFrustumPlaneSetClosest(&planes[1]);

    /* the sides through corner 1 */
    RwV3dSubMacro(&dir, &corners[1], &corners[5]);
    RwV3dSubMacro(&v, &corners[6], &corners[5]);
    RwV3dCrossProductMacro(&planes[2].plane.normal, &dir, &v);
    RwV3dNormalizeMacro(&planes[2].plane.normal, &planes[2].plane.normal);
    planes[2].plane.distance = RwV3dDotProductMacro(&corners[1], &planes[2].plane.normal);
    RwFrustumPlaneSetClosest(&planes[2]);
    RwV3dSubMacro(&w, &corners[4], &corners[5]);
    RwV3dCrossProductMacro(&planes[3].plane.normal, &w, &dir);
    RwV3dNormalizeMacro(&planes[3].plane.normal, &planes[3].plane.normal);
    planes[3].plane.distance = RwV3dDotProductMacro(&corners[1], &planes[3].plane.normal);
    RwFrustumPlaneSetClosest(&planes[3]);

    /* the sides through corner 3 */
    RwV3dSubMacro(&dir, &corners[3], &corners[7]);
    RwV3dSubMacro(&v, &corners[4], &corners[7]);
    RwV3dCrossProductMacro(&planes[4].plane.normal, &dir, &v);
    RwV3dNormalizeMacro(&planes[4].plane.normal, &planes[4].plane.normal);
    planes[4].plane.distance = RwV3dDotProductMacro(&corners[3], &planes[4].plane.normal);
    RwFrustumPlaneSetClosest(&planes[4]);
    RwV3dSubMacro(&w, &corners[6], &corners[7]);
    RwV3dCrossProductMacro(&planes[5].plane.normal, &w, &dir);
    RwV3dNormalizeMacro(&planes[5].plane.normal, &planes[5].plane.normal);
    planes[5].plane.distance = RwV3dDotProductMacro(&corners[3], &planes[5].plane.normal);
    RwFrustumPlaneSetClosest(&planes[5]);
}

/* world space to the view window: x and y from 0 to 1 after the division by z */
// FUNCTION: 0x001D88E0
// NONMATCHING: 414 bytes for 410; order of the products and XMM registers, as in CameraBuildParallelViewMatrix (rw1)
static RwCamera *CameraBuildPerspViewMatrix(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwMatrix *view = &camera->viewMatrix;
    RwV3d vector;
    RwReal scale;

    scale = camera->recipViewWindow.x * -0.5f;
    RwV3dScaleMacro(&vector, &ltm->right, scale);
    scale = 0.5f - scale * camera->viewOffset.x;
    RwV3dIncrementScaledMacro(&vector, &ltm->at, scale);
    view->right.x = vector.x;
    view->up.x = vector.y;
    view->at.x = vector.z;
    view->pos.x = 0.5f - (scale + RwV3dDotProductMacro(&ltm->pos, &vector));

    scale = camera->recipViewWindow.y * -0.5f;
    RwV3dScaleMacro(&vector, &ltm->up, scale);
    scale = scale * camera->viewOffset.y + 0.5f;
    RwV3dIncrementScaledMacro(&vector, &ltm->at, scale);
    view->right.y = vector.x;
    view->up.y = vector.y;
    view->at.y = vector.z;
    view->pos.y = 0.5f - (scale + RwV3dDotProductMacro(&ltm->pos, &vector));

    view->right.z = ltm->at.x;
    view->up.z = ltm->at.y;
    view->at.z = ltm->at.z;
    view->pos.z = -RwV3dDotProductMacro(&ltm->pos, &ltm->at);
    RwMatrixOptimize(view, NULL);
    return camera;
}

// FUNCTION: 0x001D8A80
// NONMATCHING: 1262 bytes for 1306, 202 rows; the frame is 16 bytes smaller (offsetY lives on the stack in the game) (rw1)
static void CameraBuildParallelClipPlanes(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwV3d *corners = camera->frustumCorners;
    RwFrustumPlane *planes = camera->frustumPlanes;
    RwReal x = camera->viewWindow.x;
    RwReal y = camera->viewWindow.y;
    RwReal nearZ = camera->nearPlane;
    RwReal farZ = camera->farPlane;
    RwReal offsetX = -camera->viewOffset.x;
    RwReal offsetY = camera->viewOffset.y;
    RwReal nearX, nearY, farX, farY;
    RwV3d a, b;

    corners[0].z = corners[1].z = corners[2].z = corners[3].z = nearZ;
    corners[4].z = corners[5].z = corners[6].z = corners[7].z = farZ;
    nearX = (1.0f - nearZ) * offsetX;
    nearY = (1.0f - nearZ) * offsetY;
    farX = (1.0f - farZ) * offsetX;
    farY = (1.0f - farZ) * offsetY;
    corners[0].x = corners[3].x = nearX + x;
    corners[1].x = corners[2].x = nearX - x;
    corners[4].x = corners[7].x = farX + x;
    corners[5].x = corners[6].x = farX - x;
    corners[0].y = corners[1].y = nearY + y;
    corners[2].y = corners[3].y = nearY - y;
    corners[4].y = corners[5].y = farY + y;
    corners[6].y = corners[7].y = farY - y;
    RwV3dTransformPoints(corners, corners, 8, ltm);

    planes[0].plane.normal = ltm->at;
    planes[0].plane.distance = RwV3dDotProductMacro(&corners[4], &planes[0].plane.normal);
    RwFrustumPlaneSetClosest(&planes[0]);
    RwV3dNegateMacro(&planes[1].plane.normal, &planes[0].plane.normal);
    planes[1].plane.distance = RwV3dDotProductMacro(&corners[0], &planes[1].plane.normal);
    RwFrustumPlaneSetClosest(&planes[1]);

    RwV3dSubMacro(&a, &corners[1], &corners[5]);
    RwV3dSubMacro(&b, &corners[6], &corners[5]);
    RwV3dCrossProductMacro(&planes[2].plane.normal, &a, &b);
    RwV3dNormalizeMacro(&planes[2].plane.normal, &planes[2].plane.normal);
    planes[2].plane.distance = RwV3dDotProductMacro(&corners[1], &planes[2].plane.normal);
    RwFrustumPlaneSetClosest(&planes[2]);
    RwV3dSubMacro(&b, &corners[4], &corners[5]);
    RwV3dCrossProductMacro(&planes[3].plane.normal, &b, &a);
    RwV3dNormalizeMacro(&planes[3].plane.normal, &planes[3].plane.normal);
    planes[3].plane.distance = RwV3dDotProductMacro(&corners[1], &planes[3].plane.normal);
    RwFrustumPlaneSetClosest(&planes[3]);

    /* the opposite sides are parallel to them */
    RwV3dNegateMacro(&planes[4].plane.normal, &planes[2].plane.normal);
    planes[4].plane.distance = RwV3dDotProductMacro(&corners[3], &planes[4].plane.normal);
    RwFrustumPlaneSetClosest(&planes[4]);
    RwV3dNegateMacro(&planes[5].plane.normal, &planes[3].plane.normal);
    planes[5].plane.distance = RwV3dDotProductMacro(&corners[3], &planes[5].plane.normal);
    RwFrustumPlaneSetClosest(&planes[5]);
}

// FUNCTION: 0x001D8FA0
// NONMATCHING: 59 rows; 46 when the dot product is summed in a local, term by term. About 4000 spellings tried (rw1)
static RwCamera *CameraBuildParallelViewMatrix(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwMatrix *view = &camera->viewMatrix;
    RwV3d vector;
    RwReal scale;

    scale = camera->recipViewWindow.x * -0.5f;
    RwV3dScaleMacro(&vector, &ltm->right, scale);
    scale = -(scale * camera->viewOffset.x);
    RwV3dIncrementScaledMacro(&vector, &ltm->at, scale);
    view->right.x = vector.x;
    view->up.x = vector.y;
    view->at.x = vector.z;
    view->pos.x = 0.5f - (scale + RwV3dDotProductMacro(&ltm->pos, &vector));

    scale = camera->recipViewWindow.y * -0.5f;
    RwV3dScaleMacro(&vector, &ltm->up, scale);
    scale = scale * camera->viewOffset.y;
    RwV3dIncrementScaledMacro(&vector, &ltm->at, scale);
    view->right.y = vector.x;
    view->up.y = vector.y;
    view->at.y = vector.z;
    view->pos.y = 0.5f - (scale + RwV3dDotProductMacro(&ltm->pos, &vector));

    view->right.z = ltm->at.x;
    view->up.z = ltm->at.y;
    view->at.z = ltm->at.z;
    view->pos.z = -RwV3dDotProductMacro(&ltm->pos, &ltm->at);
    RwMatrixOptimize(view, NULL);
    return camera;
}

/* the frame moved */
// FUNCTION: 0x001D9130
static RwObjectHasFrame *CameraSync(RwObjectHasFrame *object)
{
    RwCamera *camera = (RwCamera *)object;

    if (camera->projectionType == rwPERSPECTIVE) {
        CameraBuildPerspViewMatrix(camera);
        CameraBuildPerspClipPlanes(camera);
    } else {
        CameraBuildParallelViewMatrix(camera);
        CameraBuildParallelClipPlanes(camera);
    }
    RwBBoxCalculate(&camera->frustumBoundBox, camera->frustumCorners, 8);
    return object;
}

// FUNCTION: 0x001D9180
static RwCamera *CameraEndUpdate(RwCamera *camera)
{
    RwStandardFunc fpCameraEndUpdate = RWSRCGLOBAL(stdFunc[rwSTANDARDCAMERAENDUPDATE]);

    if (fpCameraEndUpdate(NULL, camera, 0)) {
        RWSRCGLOBAL(curCamera) = NULL;
        return camera;
    }
    return NULL;
}

/* empty on the Xbox; the linker folded it with the game's empty functions */
// EXTERN: 0x00020CD0
void _rwPipeInitForCamera(const RwCamera *camera);

// FUNCTION: 0x001D91B0
static RwCamera *CameraBeginUpdate(RwCamera *camera)
{
    RwStandardFunc fpCameraBeginUpdate;

    RWSRCGLOBAL(curCamera) = camera;
    _rwFrameSyncDirty();
    fpCameraBeginUpdate = RWSRCGLOBAL(stdFunc[rwSTANDARDCAMERABEGINUPDATE]);
    if (fpCameraBeginUpdate(NULL, camera, 0)) {
        _rwPipeInitForCamera(camera);
        return camera;
    }
    return NULL;
}

// FUNCTION: 0x001D91F0
void *_rwCameraClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (CAMERAFREELIST) {
        RwFreeListDestroy(CAMERAFREELIST);
        CAMERAFREELIST = NULL;
    }
    cameraModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001D9230
void *_rwCameraOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    cameraModule.globalsOffset = offset;
    CAMERAFREELIST = RwFreeListCreateAndPreallocateSpace(cameraTKList.sizeOfStruct, cameraFreeListBlockSize, 16,
                                                         cameraFreeListPreallocBlocks, &cameraFreeListStorage,
                                                         rwMEMHINTDUR_GLOBAL | rwID_CAMERAMODULE);
    if (!CAMERAFREELIST) {
        return NULL;
    }
    cameraModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001D9280
RwCamera *RwCameraEndUpdate(RwCamera *camera)
{
    return camera->endUpdate(camera);
}

// FUNCTION: 0x001D9290
RwCamera *RwCameraBeginUpdate(RwCamera *camera)
{
    return camera->beginUpdate(camera);
}

// FUNCTION: 0x001D92A0
RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip)
{
    camera->nearPlane = nearClip;
    CameraUpdateZShiftScale(camera);
    if (rwObjectGetParent(camera)) {
        RwFrameUpdateObjects((RwFrame *)rwObjectGetParent(camera));
    }
    return camera;
}

// FUNCTION: 0x001D9360
RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip)
{
    camera->farPlane = farClip;
    CameraUpdateZShiftScale(camera);
    if (rwObjectGetParent(camera)) {
        RwFrameUpdateObjects((RwFrame *)rwObjectGetParent(camera));
    }
    return camera;
}

// FUNCTION: 0x001D9420
RwCamera *RwCameraShowRaster(RwCamera *camera, void *pDev, RwUInt32 flags)
{
    if (RwRasterShowRaster(camera->frameBuffer, pDev, flags)) {
        return camera;
    }
    return NULL;
}

// FUNCTION: 0x001D9450
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow)
{
    RwFrame *frame;

    camera->viewWindow = *viewWindow;
    camera->recipViewWindow.x = 1.0f / camera->viewWindow.x;
    camera->recipViewWindow.y = 1.0f / camera->viewWindow.y;
    frame = (RwFrame *)rwObjectGetParent(camera);
    if (frame) {
        RwFrameUpdateObjects(frame);
    }
    return camera;
}

// FUNCTION: 0x001D94A0
RwInt32 RwCameraRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&cameraTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001D94D0
RwBool RwCameraDestroy(RwCamera *camera)
{
    _rwPluginRegistryDeInitObject(&cameraTKList, camera);
    _rwObjectHasFrameReleaseFrame(camera);
    RwFreeListFree(CAMERAFREELIST, camera);
    return TRUE;
}

// FUNCTION: 0x001D9510
RwCamera *RwCameraCreate(void)
{
    RwCamera *camera = (RwCamera *)RwFreeListAlloc(CAMERAFREELIST, rwMEMHINTDUR_EVENT | rwID_CAMERAMODULE);

    if (!camera) {
        return NULL;
    }
    rwObjectInitialize(camera, rwCAMERA, 0);
    camera->object.sync = CameraSync;
    camera->beginUpdate = CameraBeginUpdate;
    camera->endUpdate = CameraEndUpdate;
    camera->viewWindow.x = camera->viewWindow.y = 1.0f;
    camera->recipViewWindow.x = camera->recipViewWindow.y = 1.0f;
    camera->viewOffset.x = camera->viewOffset.y = 0.0f;
    camera->nearPlane = 0.05f;
    camera->farPlane = 10.0f;
    camera->fogPlane = 5.0f;
    camera->frameBuffer = NULL;
    camera->zBuffer = NULL;
    camera->projectionType = rwPERSPECTIVE;
    CameraUpdateZShiftScale(camera);
    rwMatrixSetFlags(&camera->viewMatrix, 0);
    _rwPluginRegistryInitObject(&cameraTKList, camera);
    return camera;
}
