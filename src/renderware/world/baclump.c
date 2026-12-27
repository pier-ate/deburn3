/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/baclump.c: atomics (a geometry on a frame) and clumps (models of atomics, lights
 * and cameras).
 *
 * Creating, cloning and rendering clumps is not linked into the game.
 */
#include "renderware/rpworld.h"
#include "renderware/rprights.h"
#include "renderware/rwmath.h"

typedef struct RpClumpGlobals {
    RwFreeList *atomicFreeList;
    RwFreeList *clumpFreeList;
} RpClumpGlobals;

/* what the clump module adds to each camera and light: the clump it belongs to */
typedef struct RpClumpObjectExt {
    RpClump *clump;
    RwLLLink inClumpLink;
} RpClumpObjectExt;

// GLOBAL: 0x0036D400
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/baclump.c#1 $";

// GLOBAL: 0x003C0DD8
RwPluginRegistry atomicTKList = {sizeof(RpAtomic), sizeof(RpAtomic), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0DF0
RwPluginRegistry clumpTKList = {sizeof(RpClump), sizeof(RpClump), 0, 0, NULL, NULL};
// GLOBAL: 0x003C0E08
static RwInt32 atomicFreeListBlockSize = 128;
// GLOBAL: 0x003C0E0C
static RwInt32 atomicFreeListPreallocBlocks = 1;
// GLOBAL: 0x003C0E10
static RwInt32 clumpFreeListBlockSize = 128;
// GLOBAL: 0x003C0E14
static RwInt32 clumpFreeListPreallocBlocks = 1;

// GLOBAL: 0x0041B240
static RwUInt32 lastSeenRightsPluginId = 0;
// GLOBAL: 0x0041B244
static RwFreeList atomicFreeListStorage = {0};
// GLOBAL: 0x0041B268
static RwFreeList clumpFreeListStorage = {0};
// GLOBAL: 0x0041B28C
static RwModuleInfo clumpModule = {0, 0};
// GLOBAL: 0x0041B294
static RwUInt32 lastSeenExtraData = 0;
// GLOBAL: 0x0041B298
static RwInt32 cameraExtOffset = 0;
// GLOBAL: 0x0041B29C
static RwInt32 lightExtOffset = 0;

#define RPCLUMPGLOBAL(variable) (RWPLUGINOFFSET(RpClumpGlobals, RwEngineInstance, clumpModule.globalsOffset)->variable)
#define CAMERAEXT(camera)       RWPLUGINOFFSET(RpClumpObjectExt, camera, cameraExtOffset)
#define LIGHTEXT(light)         RWPLUGINOFFSET(RpClumpObjectExt, light, lightExtOffset)

/* the camera or light whose extension at `extOffset` has the link */
#define ObjectFromClumpLink(type, link, extOffset) \
    ((type *)((RwUInt8 *)(link) - (extOffset) - offsetof(RpClumpObjectExt, inClumpLink)))

#define RemoveFromClump(ext)                            \
    do {                                                \
        rwLinkListRemoveLLLink(&(ext)->inClumpLink);    \
        rwLLLinkInitialize(&(ext)->inClumpLink);        \
        (ext)->clump = NULL;                            \
    } while (0)

/* the cameras' and lights' destructor returns the object; the linker folded it with the functions that return their argument */
// EXTERN: 0x002087B0
extern void *ClumpDeInitObjectExt(void *object, RwInt32 offset, RwInt32 size);

// FUNCTION: 0x001ED370
RwStream *_rpReadAtomicRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    RpRightsRead(stream, binaryLength, lastSeenRightsPluginId, lastSeenExtraData);
}

// FUNCTION: 0x001ED3B0
RwInt32 _rpSizeAtomicRights(const void *object, RwInt32 offset, RwInt32 size)
{
    const RxPipeline *pipe = ((const RpAtomic *)object)->pipeline;

    RpRightsSize(pipe);
}

// FUNCTION: 0x001ED3D0
static void *ClumpInitCameraExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpClumpObjectExt *ext = CAMERAEXT(object);

    rwLLLinkInitialize(&ext->inClumpLink);
    ext->clump = NULL;
    return object;
}

// FUNCTION: 0x001ED3F0
static void *ClumpInitLightExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpClumpObjectExt *ext = LIGHTEXT(object);

    rwLLLinkInitialize(&ext->inClumpLink);
    ext->clump = NULL;
    return object;
}

/*
 * The sphere of an atomic whose geometry moves between two morph targets.
 *
 * ONLY-MATCHING form: the store of center.x into itself. The compiler drops it, but it moves the centre's x and z to the game's
 * registers (XMM2, XMM3) and the last sum to XMM0. What the original had there is not known; about 8,000 spellings of the
 * three steps without such a dropped store do not match.
 */
// FUNCTION: 0x001ED410
void _rpAtomicResyncInterpolatedSphere(RpAtomic *atomic)
{
    RpGeometry *geometry = atomic->geometry;

    if (geometry != NULL) {
        RpInterpolator *interpolator = &atomic->interpolator;
        RwInt16 start = interpolator->startMorphTarget;
        RwInt16 end = interpolator->endMorphTarget;

        if (start != end && start < geometry->numMorphTargets && end < geometry->numMorphTargets) {
            const RpMorphTarget *startTarget = &geometry->morphTarget[start];
            const RpMorphTarget *endTarget = &geometry->morphTarget[end];
            RwReal scale = interpolator->position * interpolator->recipTime;
            RwReal radius = endTarget->boundingSphere.radius - startTarget->boundingSphere.radius;

            radius *= scale;
            radius += startTarget->boundingSphere.radius;
            atomic->boundingSphere.radius = radius;
            atomic->boundingSphere.center.x = atomic->boundingSphere.center.x;
            RwV3dSubMacro(&atomic->boundingSphere.center, &endTarget->boundingSphere.center, &startTarget->boundingSphere.center);
            RwV3dScaleMacro(&atomic->boundingSphere.center, &atomic->boundingSphere.center, scale);
            RwV3dAddMacro(&atomic->boundingSphere.center, &startTarget->boundingSphere.center, &atomic->boundingSphere.center);
        } else if (start < geometry->numMorphTargets && end < geometry->numMorphTargets) {
            atomic->boundingSphere = geometry->morphTarget[start].boundingSphere;
        } else {
            atomic->boundingSphere = geometry->morphTarget[0].boundingSphere;
        }
        interpolator->flags &= ~rpINTERPOLATORDIRTYSPHERE;
        rwObjectSetPrivateFlags(atomic, rwObjectGetPrivateFlags(atomic) | rpATOMICPRIVATEWORLDBOUNDDIRTY);
    }
}

#define RwMaxMacro(a, b) ((a) >= (b) ? (a) : (b))

// FUNCTION: 0x001ED570
const RwSphere *RpAtomicGetWorldBoundingSphere(RpAtomic *atomic)
{
    RwFrame *frame = (RwFrame *)rwObjectGetParent(atomic);

    if (atomic->interpolator.flags & rpINTERPOLATORDIRTYSPHERE) {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }
    if (RwFrameDirty(frame) || rwObjectTestPrivateFlags(atomic, rpATOMICPRIVATEWORLDBOUNDDIRTY)) {
        const RwMatrix *matrix = RwFrameGetLTM(frame);

        RwV3dTransformPoint(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center, matrix);
        if ((rwMatrixGetFlags(matrix) & rwMATRIXTYPEMASK) != rwMATRIXTYPEORTHONORMAL) {
            RwReal scale, right, up, at;

            right = matrix->right.x * matrix->right.x;
            right += matrix->right.y * matrix->right.y;
            right += matrix->right.z * matrix->right.z;
            up = matrix->up.x * matrix->up.x;
            up += matrix->up.y * matrix->up.y;
            up += matrix->up.z * matrix->up.z;
            at = matrix->at.x * matrix->at.x;
            at += matrix->at.y * matrix->at.y;
            at += matrix->at.z * matrix->at.z;
            rwSqrt(&scale, RwMaxMacro(right, RwMaxMacro(up, at)));
            atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius * scale;
        } else {
            atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius;
        }
        rwObjectSetPrivateFlags(atomic, rwObjectGetPrivateFlags(atomic) & ~rpATOMICPRIVATEWORLDBOUNDDIRTY);
    }
    return &atomic->worldBoundingSphere;
}

// FUNCTION: 0x001ED6C0
void *_rpClumpOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    clumpModule.globalsOffset = offset;
    RPCLUMPGLOBAL(atomicFreeList) = RwFreeListCreateAndPreallocateSpace(
        atomicTKList.sizeOfStruct, atomicFreeListBlockSize, 16, atomicFreeListPreallocBlocks, &atomicFreeListStorage,
        rwMEMHINTDUR_GLOBAL | rwID_CLUMP);      /* the ids of the two are exchanged, as in 3.7 */
    if (RPCLUMPGLOBAL(atomicFreeList)) {
        RPCLUMPGLOBAL(clumpFreeList) = RwFreeListCreateAndPreallocateSpace(
            clumpTKList.sizeOfStruct, clumpFreeListBlockSize, 16, clumpFreeListPreallocBlocks, &clumpFreeListStorage,
            rwMEMHINTDUR_GLOBAL | rwID_ATOMIC);
        if (RPCLUMPGLOBAL(clumpFreeList)) {
            clumpModule.numInstances++;
            return instance;
        }
        RwFreeListDestroy(RPCLUMPGLOBAL(atomicFreeList));
        RPCLUMPGLOBAL(atomicFreeList) = NULL;
    }
    return NULL;
}

// FUNCTION: 0x001ED770
RwBool _rpClumpRegisterExtensions(void)
{
    cameraExtOffset =
        RwCameraRegisterPlugin(sizeof(RpClumpObjectExt), rwID_CLUMP,ClumpInitCameraExt, ClumpDeInitObjectExt, NULL);
    if (cameraExtOffset < 0) {
        return FALSE;
    }
    lightExtOffset =
        RpLightRegisterPlugin(sizeof(RpClumpObjectExt), rwID_CLUMP,ClumpInitLightExt, ClumpDeInitObjectExt, NULL);
    if (lightExtOffset < 0) {
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001ED7C0
RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callback, void *pData)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&clump->atomicList);
    RwLLLink *end = rwLinkListGetTerminator(&clump->atomicList);

    while (cur != end) {
        RpAtomic *atomic = rwLLLinkGetData(cur, RpAtomic, inClumpLink);
        RwLLLink *next = rwLLLinkGetNext(cur);

        if (!callback(atomic, pData)) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

// FUNCTION: 0x001ED800
RpClump *RpClumpForAllCameras(RpClump *clump, RwCameraCallBack callback, void *pData)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&clump->cameraList);
    RwLLLink *end = rwLinkListGetTerminator(&clump->cameraList);

    while (cur != end) {
        RwCamera *camera = ObjectFromClumpLink(RwCamera, cur, cameraExtOffset);
        RwLLLink *next = rwLLLinkGetNext(cur);

        if (!callback(camera, pData)) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

// FUNCTION: 0x001ED850
RpClump *RpClumpForAllLights(RpClump *clump, RpLightCallBack callback, void *pData)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&clump->lightList);
    RwLLLink *end = rwLinkListGetTerminator(&clump->lightList);

    while (cur != end) {
        RpLight *light = ObjectFromClumpLink(RpLight, cur, lightExtOffset);
        RwLLLink *next = rwLLLinkGetNext(cur);

        if (!callback(light, pData)) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

// FUNCTION: 0x001ED8A0
RwBool RpAtomicDestroy(RpAtomic *atomic)
{
    _rwPluginRegistryDeInitObject(&atomicTKList, atomic);
    if (atomic->repEntry != NULL) {
        RwResourcesFreeResEntry(atomic->repEntry);
    }
    if (atomic->geometry != NULL) {     /* 3.7: RpAtomicSetGeometry(atomic, NULL, 0), inlined */
        RwFrame *frame;

        RpGeometryDestroy(atomic->geometry);
        atomic->geometry = NULL;
        frame = (RwFrame *)rwObjectGetParent(atomic);
        if (frame != NULL && RpAtomicGetWorld(atomic) != NULL) {
            RwFrameUpdateObjects(frame);
        }
    }
    _rwObjectHasFrameReleaseFrame(atomic);
    RwFreeListFree(RPCLUMPGLOBAL(atomicFreeList), atomic);
    return TRUE;
}

// FUNCTION: 0x001ED920
RwInt32 RpAtomicRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&atomicTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001ED950
RwInt32 RpClumpRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&clumpTKList, size, pluginID, constructCB, destructCB, copyCB);
}

// FUNCTION: 0x001ED980
RwInt32 RpAtomicRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                     RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    return _rwPluginRegistryAddPluginStream(&atomicTKList, pluginID, readCB, writeCB, getSizeCB);
}

// FUNCTION: 0x001ED9B0
static void ClumpTidyDestroyAtomic(void *atomic, void *data)
{
    RpAtomicDestroy((RpAtomic *)atomic);
}

// FUNCTION: 0x001ED9C0
static RpLight *DestroyClumpLight(RpLight *light, void *data)
{
    RpClumpObjectExt *ext = LIGHTEXT(light);

    RemoveFromClump(ext);
    RpLightDestroy(light);
    return light;
}

// FUNCTION: 0x001EDA10
static RwCamera *DestroyClumpCamera(RwCamera *camera, void *data)
{
    RpClumpObjectExt *ext = CAMERAEXT(camera);

    RemoveFromClump(ext);
    RwCameraDestroy(camera);
    return camera;
}

// FUNCTION: 0x001EDA60
static RpAtomic *DestroyClumpAtomic(RpAtomic *atomic, void *data)
{
    RpAtomicDestroy(atomic);
    return atomic;
}

// FUNCTION: 0x001EDA80
RwBool RpClumpDestroy(RpClump *clump)
{
    RwFrame *frame;

    _rwPluginRegistryDeInitObject(&clumpTKList, clump);
    RpClumpForAllAtomics(clump, DestroyClumpAtomic, NULL);
    RpClumpForAllLights(clump, DestroyClumpLight, NULL);
    RpClumpForAllCameras(clump, DestroyClumpCamera, NULL);
    frame = (RwFrame *)rwObjectGetParent(clump);
    if (frame != NULL) {
        RwFrameDestroyHierarchy(frame);
    }
    RwFreeListFree(RPCLUMPGLOBAL(clumpFreeList), clump);
    return TRUE;
}

// FUNCTION: 0x001EDAF0
static void ClumpTidyDestroyClump(void *clump, void *data)
{
    RpClumpDestroy((RpClump *)clump);
}

// FUNCTION: 0x001EDB00
void *_rpClumpClose(void *instance, RwInt32 offset, RwInt32 size)
{
    RwFreeListForAllUsed(RPCLUMPGLOBAL(clumpFreeList), ClumpTidyDestroyClump, NULL);
    RwFreeListForAllUsed(RPCLUMPGLOBAL(atomicFreeList), ClumpTidyDestroyAtomic, NULL);
    RwFreeListDestroy(RPCLUMPGLOBAL(atomicFreeList));
    RwFreeListDestroy(RPCLUMPGLOBAL(clumpFreeList));
    RPCLUMPGLOBAL(atomicFreeList) = NULL;
    RPCLUMPGLOBAL(clumpFreeList) = NULL;
    clumpModule.numInstances--;
    return instance;
}
