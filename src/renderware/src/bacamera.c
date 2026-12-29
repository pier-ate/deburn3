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

/* the frustum in the world: its corners (0..3 near, 4..7 far) and its six planes, the normals pointing out */
// FUNCTION: 0x001D7D90
// ONLY-MATCHING: the number of brackets in the statements for x, y and z that are written out below. Each pair adds one to the count that
// decides the order of the float operands behind it (docs/research/renderware-matching.md). The original probably had something else
// there that counts the same
static void CameraBuildPerspClipPlanes(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwV3d *corners = camera->frustumCorners;
    RwFrustumPlane *planes = camera->frustumPlanes;
    RwV3d right, up, offset, dir, v;
    RwReal offsetX, recip;
    RwUInt32 i;

    /* the view window's corners at distance 1, relative to the camera's position; offset: the shifted eye the rays start from */
    offsetX = -camera->viewOffset.x;
    RwV3dScaleMacro(&offset, &ltm->right, offsetX);
    RwV3dIncrementScaledMacro(&offset, &ltm->up, camera->viewOffset.y);
    RwV3dScaleMacro(&right, &ltm->right, camera->viewWindow.x);
    RwV3dAddMacro(&dir, &ltm->at, &right);
    RwV3dScaleMacro(&up, &ltm->up, camera->viewWindow.y);
    RwV3dAddMacro(&dir, &dir, &up);
    RwV3dScaleMacro(&right, &right, 2.0f);
    RwV3dScaleMacro(&up, &up, 2.0f);
    corners[0] = dir;
    RwV3dSubMacro(&dir, &dir, &right);
    corners[1] = dir;
    dir.x = (((dir.x - up.x)));
    dir.y = (((dir.y - up.y)));
    dir.z = (((dir.z - up.z)));
    corners[2] = dir;
    dir.x = (((dir.x + right.x)));
    dir.y = (((dir.y + right.y)));
    dir.z = (((dir.z + right.z)));
    corners[3] = dir;

    /* from the direction in corners[i] to the corner on the near plane and the one on the far plane */
    for (i = 0; i < 4; i++) {
        RwV3d *nearCorner = &corners[i];
        RwV3d *farCorner = &corners[i + 4];

        dir.x = nearCorner->x - offset.x;
        dir.y = nearCorner->y - offset.y;
        dir.z = nearCorner->z - offset.z;
        RwV3dAddMacro(nearCorner, &offset, &ltm->pos);
        nearCorner->x += (((dir.x * camera->nearPlane)));
        nearCorner->y += (((dir.y * camera->nearPlane)));
        nearCorner->z += (((dir.z * camera->nearPlane)));
        farCorner->x = (((offset.x + ltm->pos.x)));
        farCorner->y = (((offset.y + ltm->pos.y)));
        farCorner->z = (((offset.z + ltm->pos.z)));
        farCorner->x += dir.x * camera->farPlane;
        farCorner->y += dir.y * camera->farPlane;
        farCorner->z += dir.z * camera->farPlane;
    }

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
    rwInvSqrt(&recip, RwV3dDotProductMacro(&planes[2].plane.normal, &planes[2].plane.normal));
    RwV3dScaleMacro(&planes[2].plane.normal, &planes[2].plane.normal, recip);
    planes[2].plane.distance = RwV3dDotProductMacro(&corners[1], &planes[2].plane.normal);
    RwFrustumPlaneSetClosest(&planes[2]);
    RwV3dSubMacro(&v, &corners[4], &corners[5]);
    RwV3dCrossProductMacro(&planes[3].plane.normal, &v, &dir);
    rwInvSqrt(&recip,RwV3dDotProductMacro(&planes[3].plane.normal, &planes[3].plane.normal));
    RwV3dScaleMacro(&planes[3].plane.normal, &planes[3].plane.normal, recip);
    planes[3].plane.distance = RwV3dDotProductMacro(&corners[1], &planes[3].plane.normal);
    RwFrustumPlaneSetClosest(&planes[3]);

    /* the sides through corner 3 */
    RwV3dSubMacro(&dir, &corners[3], &corners[7]);
    RwV3dSubMacro(&v, &corners[4], &corners[7]);
    RwV3dCrossProductMacro(&planes[4].plane.normal, &dir, &v);
    rwInvSqrt(&recip, RwV3dDotProductMacro(&planes[4].plane.normal, &planes[4].plane.normal));
    RwV3dScaleMacro(&planes[4].plane.normal, &planes[4].plane.normal, recip);
    planes[4].plane.distance = RwV3dDotProductMacro(&corners[3], &planes[4].plane.normal);
    RwFrustumPlaneSetClosest(&planes[4]);
    RwV3dSubMacro(&v, &corners[6], &corners[7]);
    RwV3dCrossProductMacro(&planes[5].plane.normal, &v, &dir);
    rwInvSqrt(&recip,RwV3dDotProductMacro(&planes[5].plane.normal, &planes[5].plane.normal));
    RwV3dScaleMacro(&planes[5].plane.normal, &planes[5].plane.normal, recip);
    planes[5].plane.distance = RwV3dDotProductMacro(&corners[3], &planes[5].plane.normal);
    RwFrustumPlaneSetClosest(&planes[5]);
}

/* world space to the view window: x and y from 0 to 1 after the division by z */
// FUNCTION: 0x001D88E0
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

/* the same corners and planes for a parallel projection */
/* (the brackets around some sums and products and not around others are the compiler's: see the vector macros in rwplcore.h) */
// FUNCTION: 0x001D8A80
static void CameraBuildParallelClipPlanes(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwV3d *corners = camera->frustumCorners;
    RwFrustumPlane *planes = camera->frustumPlanes;
    RwReal x = camera->viewWindow.x;
    RwReal y = camera->viewWindow.y;
    RwReal offsetX = -camera->viewOffset.x;
    RwReal offsetY = camera->viewOffset.y;
    RwReal nearZ = camera->nearPlane;
    RwReal farZ = camera->farPlane;
    RwReal nearScale, farScale, nearX, nearY, farX, farY;
    RwV3d a, b;

    corners[0].z = corners[1].z = corners[2].z = corners[3].z = nearZ;
    corners[4].z = corners[5].z = corners[6].z = corners[7].z = farZ;
    nearScale = 1.0f - nearZ;
    nearX = nearScale * offsetX;
    corners[0].x = corners[3].x = (nearX + x);
    corners[1].x = corners[2].x = nearX - x;
    farScale = 1.0f - farZ;
    farX = farScale * offsetX;
    corners[4].x = corners[7].x = (farX + x);
    corners[5].x = corners[6].x = farX - x;
    nearY = (nearScale * offsetY);
    corners[0].y = corners[1].y = (nearY + y);
    corners[2].y = corners[3].y = nearY - y;
    farY = farScale * offsetY;
    corners[4].y = corners[5].y = farY + y;
    corners[6].y = corners[7].y = (farY - y);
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

/* the same for a parallel projection: x and y are from 0 to 1 at once, without a division by z */
// FUNCTION: 0x001D8FA0
static RwCamera *CameraBuildParallelViewMatrix(RwCamera *camera)
{
    const RwMatrix *ltm = &((RwFrame *)rwObjectGetParent(camera))->ltm;
    RwMatrix *view = &camera->viewMatrix;
    RwV3d vector;
    RwReal scale;

    scale = (camera->recipViewWindow.x * -0.5f);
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

/* the frame moved, or the view window or a clip plane changed (the setters mark the frame for that) */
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
