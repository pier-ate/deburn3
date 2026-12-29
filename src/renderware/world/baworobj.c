/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/baworobj.c: cameras, atomics, clumps and lights in a world. Each atomic, and each
 * light with a place, is tied to every world sector that the box around its sphere touches, and a camera keeps the list of the sectors
 * in its frustum. The file also hangs the mesh, native data and rights chunks on the world plugin's objects.
 */
#include "renderware/rpworld.h"
#include "renderware/rwmath.h"
#include "renderware/rwmodule.h"
#include "renderware/rwstream.h"

#define rwID_WORLDOBJMODULE 0x0507          /* of the ties' memory */
#define rwID_WORLDOBJPLUGIN 0x0509          /* of the extensions of camera, atomic, clump and light */
#define rwID_BINMESHPLUGIN  0x050E
#define rwID_NATIVEDATAPLUGIN 0x0510
#define rwID_RIGHTTORENDER  0x001F

#define rpWORLDMAXBSPDEPTH 64
#define rpFRUSTUMSECTORSGROW 50             /* so many more places when a camera's list is full */

#define rpWORLDRENDERBACK2FRONT 2           /* RpWorld.renderOrder */
#define rpWORLDRENDERFRONT2BACK 1

typedef struct RpWorldObjGlobals {
    RwFreeList *tieFreeList;
    RwFreeList *lightTieFreeList;
    RwUInt32    clumpsInFrustumID;          /* always 0: what counts it up is not in the game */
} RpWorldObjGlobals;

typedef struct RpWorldCameraExt {
    RpWorldSector **frustumSectors;
    RwInt32         space;                  /* +0x04 */
    RwInt32         numSectors;             /* +0x08 */
    RpWorld        *world;                  /* +0x0C */
    RwCameraBeginUpdateFunc oldBeginUpdate; /* +0x10 */
    RwCameraEndUpdateFunc   oldEndUpdate;
    RwObjectHasFrameSyncFunction oldSync;   /* +0x18 */
} RpWorldCameraExt;                         /* 0x1C */

typedef struct RpWorldAtomicExt {
    RpWorld *world;
    RwObjectHasFrameSyncFunction oldSync;
} RpWorldAtomicExt;

typedef struct RpWorldClumpExt {
    RpWorld *world;
    RwUInt32 inFrustumID;
} RpWorldClumpExt;

typedef struct RpWorldLightExt {
    RpWorld *world;
    RwObjectHasFrameSyncFunction oldSync;
} RpWorldLightExt;

// GLOBAL: 0x0036D4F8
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/baworobj.c#1 $";

// GLOBAL: 0x003C0E4C
static RwInt32 tieFreeListBlockSize = 256;
// GLOBAL: 0x003C0E50
static RwInt32 tieFreeListPreallocBlocks = 1;
// GLOBAL: 0x003C0E54
static RwInt32 lightTieFreeListBlockSize = 32;
// GLOBAL: 0x003C0E58
static RwInt32 lightTieFreeListPreallocBlocks = 1;

// GLOBAL: 0x0041B2AC
static RwFreeList lightTieFreeListStorage = {0};
// GLOBAL: 0x0041B2D0
static RwModuleInfo worldObjModule = {0, 0};
// GLOBAL: 0x0041B2D8
static RwFreeList tieFreeListStorage = {0};
// GLOBAL: 0x0041B2FC
static RwInt32 cameraExtOffset = 0;
// GLOBAL: 0x0041B300
static RwInt32 atomicExtOffset = 0;
// GLOBAL: 0x0041B304
static RwInt32 clumpExtOffset = 0;
// GLOBAL: 0x0041B308
static RwInt32 lightExtOffset = 0;

#define RPWORLDOBJGLOBAL(variable) \
    (RWPLUGINOFFSET(RpWorldObjGlobals, RwEngineInstance, worldObjModule.globalsOffset)->variable)
#define CAMERAEXT(camera) RWPLUGINOFFSET(RpWorldCameraExt, camera, cameraExtOffset)
#define ATOMICEXT(atomic) RWPLUGINOFFSET(RpWorldAtomicExt, atomic, atomicExtOffset)
#define CLUMPEXT(clump)   RWPLUGINOFFSET(RpWorldClumpExt, clump, clumpExtOffset)
#define LIGHTEXT(light)   RWPLUGINOFFSET(RpWorldLightExt, light, lightExtOffset)

/* the coordinate of a vector that a dividing plane's type stands for: 0, 4 or 8, the offset in RwV3d */
#define VectorAxis(vector, axis) (*(const RwReal *)((const RwUInt8 *)(vector) + (axis)))

RwStream *_rpReadAtomicRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size);
RwInt32   _rpSizeAtomicRights(const void *object, RwInt32 offset, RwInt32 size);
RwStream *_rpReadWorldRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size);
RwStream *_rpWriteWorldRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size);
RwStream *_rpReadSectRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size);
RwStream *_rpWriteSectRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size);
RwInt32   _rpSizeSectRights(const void *object, RwInt32 offset, RwInt32 size);
RwStream *_rpReadMaterialRights(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size);
RwStream *_rpWriteMaterialRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size);
RwInt32   _rpSizeMaterialRights(const void *object, RwInt32 offset, RwInt32 size);
/* atomics and worlds have the pipeline at the same place, so the linker folded these two with their twins */
// EXTERN: 0x001F09B0
RwStream *_rpWriteAtomicRights(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size);
// EXTERN: 0x001ED3B0
RwInt32   _rpSizeWorldRights(const void *object, RwInt32 offset, RwInt32 size);

/* world/pipe/p2/xbox/native.c */
// EXTERN: 0x001F14A0
RwStream *_rpGeometryNativeWrite(RwStream *stream, const RpGeometry *geometry);
// EXTERN: 0x001F14C0
RpGeometry *_rpGeometryNativeRead(RwStream *stream, RpGeometry *geometry);
// EXTERN: 0x001F14F0
RwInt32 _rpGeometryNativeSize(const RpGeometry *geometry);
// EXTERN: 0x001F1520
RwStream *_rpWorldSectorNativeWrite(RwStream *stream, const RpWorldSector *sector);
// EXTERN: 0x001F1550
RpWorldSector *_rpWorldSectorNativeRead(RwStream *stream, RpWorldSector *sector);
// EXTERN: 0x001F1580
RwInt32 _rpWorldSectorNativeSize(const RpWorldSector *sector);

RwInt32 RpWorldSectorRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                    RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 RpWorldSectorRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                          RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);

/* these two do nothing: the linker folded them with the functions that return their argument */
// EXTERN: 0x002087B0
extern void *WorldCopyAtomicExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size);
// EXTERN: 0x002087B0
extern void *WorldDeInitClumpExt(void *object, RwInt32 offset, RwInt32 size);

static RwObjectHasFrame *WorldCameraSync(RwObjectHasFrame *object);
RpWorld *RpWorldAddCamera(RpWorld *world, RwCamera *camera);
RpWorld *RpWorldAddClump(RpWorld *world, RpClump *clump);
RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light);

// FUNCTION: 0x001EF730
static void *WorldObjectOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    worldObjModule.globalsOffset = offset;
    RPWORLDOBJGLOBAL(tieFreeList) =
        RwFreeListCreateAndPreallocateSpace(sizeof(RpTie), tieFreeListBlockSize, 4, tieFreeListPreallocBlocks,
                                            &tieFreeListStorage, rwMEMHINTDUR_GLOBAL | rwID_WORLDOBJMODULE);
    if (!RPWORLDOBJGLOBAL(tieFreeList)) {
        return NULL;
    }
    RPWORLDOBJGLOBAL(lightTieFreeList) =
        RwFreeListCreateAndPreallocateSpace(sizeof(RpLightTie), lightTieFreeListBlockSize, 4, lightTieFreeListPreallocBlocks,
                                            &lightTieFreeListStorage, rwMEMHINTDUR_GLOBAL | rwID_WORLDOBJMODULE);
    if (!RPWORLDOBJGLOBAL(lightTieFreeList)) {
        RwFreeListDestroy(RPWORLDOBJGLOBAL(tieFreeList));
        RPWORLDOBJGLOBAL(tieFreeList) = NULL;
        return NULL;
    }
    RWSRCGLOBAL(renderFrame) = 1;
    RPWORLDOBJGLOBAL(clumpsInFrustumID) = 0;
    worldObjModule.numInstances++;
    return instance;
}

// FUNCTION: 0x001EF7F0
static void *WorldObjectClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RPWORLDOBJGLOBAL(lightTieFreeList)) {
        RwFreeListDestroy(RPWORLDOBJGLOBAL(lightTieFreeList));
        RPWORLDOBJGLOBAL(lightTieFreeList) = NULL;
    }
    if (RPWORLDOBJGLOBAL(tieFreeList)) {
        RwFreeListDestroy(RPWORLDOBJGLOBAL(tieFreeList));
        RPWORLDOBJGLOBAL(tieFreeList) = NULL;
    }
    worldObjModule.numInstances--;
    return instance;
}

/* ---- cameras ------------------------------------------------------------------------------------------------------ */

// FUNCTION: 0x001EF850
static RwCamera *WorldCameraBeginUpdate(RwCamera *camera)
{
    RpWorldCameraExt *ext = CAMERAEXT(camera);

    RWSRCGLOBAL(curWorld) = ext->world;
    RWSRCGLOBAL(renderFrame)++;
    return ext->oldBeginUpdate(camera);
}

// FUNCTION: 0x001EF880
static RwCamera *WorldCameraEndUpdate(RwCamera *camera)
{
    RpWorldCameraExt *ext = CAMERAEXT(camera);

    RWSRCGLOBAL(curWorld) = NULL;
    return ext->oldEndUpdate(camera);
}

// FUNCTION: 0x001EF8A0
static void *WorldDeInitCameraExt(void *object, RwInt32 offset, RwInt32 size)
{
    RwCamera *camera = (RwCamera *)object;
    RpWorldCameraExt *ext = CAMERAEXT(camera);

    if (ext->frustumSectors != NULL) {
        RwFree(ext->frustumSectors);
    }
    ext->frustumSectors = NULL;
    ext->space = 0;
    ext->numSectors = 0;
    camera->beginUpdate = ext->oldBeginUpdate;
    camera->endUpdate = ext->oldEndUpdate;
    camera->object.sync = ext->oldSync;
    return object;
}

/* ---- atomics ------------------------------------------------------------------------------------------------------ */

/* take the atomic out of all sectors (3.7: _rpTieDestroy for each tie) */
// FUNCTION: 0x001EF8F0
static void WorldDetachAtomic(RpAtomic *atomic)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&atomic->llWorldSectorsInAtomic);
    RwLLLink *end = rwLinkListGetTerminator(&atomic->llWorldSectorsInAtomic);

    while (cur != end) {
        RpTie *tie = rwLLLinkGetData(cur, RpTie, lWorldSectorInAtomic);

        cur = rwLLLinkGetNext(cur);
        if (tie->apAtom != NULL && tie->worldSector != NULL) {
            rwLinkListRemoveLLLink(&tie->lWorldSectorInAtomic);
            rwLinkListRemoveLLLink(&tie->lAtomicInWorldSector);
            RwFreeListFree(RPWORLDOBJGLOBAL(tieFreeList), tie);
        }
    }
}

/* into every sector that the box around the atomic's sphere touches. As in all walks through the tree here, stack[0] is never filled:
   taking it makes sp -1, and with that the loop ends */
// FUNCTION: 0x001EF950
static void WorldAttachAtomicSphere(RpWorld *world, RpAtomic *atomic)
{
    RpSector *stack[rpWORLDMAXBSPDEPTH];
    RwInt32 sp = 0;
    RpSector *sector;
    const RwSphere *sphere = RpAtomicGetWorldBoundingSphere(atomic);
    RwBBox box;

    box.inf = sphere->center;
    box.inf.x -= sphere->radius;
    box.inf.y -= sphere->radius;
    box.inf.z -= sphere->radius;
    box.sup = sphere->center;
    box.sup.x += sphere->radius;
    box.sup.y += sphere->radius;
    box.sup.z += sphere->radius;

    sector = world->rootSector;
    do {
        if (sector->type < 0) {
            RpWorldSector *worldSector = (RpWorldSector *)sector;
            RpTie *tie = (RpTie *)RwFreeListAlloc(RPWORLDOBJGLOBAL(tieFreeList), rwMEMHINTDUR_EVENT | rwID_WORLDOBJMODULE);

            tie->worldSector = worldSector;
            tie->apAtom = atomic;
            rwLinkListAddLLLink(&worldSector->collAtomicsInWorldSector, &tie->lAtomicInWorldSector);
            rwLinkListAddLLLink(&atomic->llWorldSectorsInAtomic, &tie->lWorldSectorInAtomic);
            sector = stack[sp--];
        } else {
            RpPlaneSector *plane = (RpPlaneSector *)sector;

            if (VectorAxis(&box.inf, plane->type) < plane->leftValue) {
                sector = plane->leftSubTree;
                if (VectorAxis(&box.sup, plane->type) > plane->rightValue) {
                    stack[++sp] = plane->rightSubTree;
                }
            } else if (VectorAxis(&box.sup, plane->type) > plane->rightValue) {
                sector = plane->rightSubTree;
            } else {
                sector = stack[sp--];
            }
        }
    } while (sp >= 0);
}

// FUNCTION: 0x001EFAA0
static RwObjectHasFrame *WorldAtomicSync(RwObjectHasFrame *object)
{
    RpAtomic *atomic = (RpAtomic *)object;
    RpWorldAtomicExt *ext = ATOMICEXT(atomic);

    if (ext->oldSync(object)) {
        RpWorld *world = ext->world;

        if (world != NULL) {
            WorldDetachAtomic(atomic);
            WorldAttachAtomicSphere(world, atomic);
        }
        return object;
    }
    return NULL;
}

// FUNCTION: 0x001EFAE0
static void *WorldInitAtomicExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpAtomic *atomic = (RpAtomic *)object;
    RpWorldAtomicExt *ext = ATOMICEXT(atomic);

    ext->world = NULL;
    atomic->renderFrame = (RwUInt16)(RWSRCGLOBAL(renderFrame) - 1);
    ext->oldSync = atomic->object.sync;
    atomic->object.sync = WorldAtomicSync;
    return object;
}

// FUNCTION: 0x001EFB10
static void *WorldDeInitAtomicExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpAtomic *atomic = (RpAtomic *)object;
    RpWorldAtomicExt *ext = ATOMICEXT(atomic);

    WorldDetachAtomic(atomic);
    atomic->object.sync = ext->oldSync;
    return object;
}

/* ---- clumps ------------------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001EFB30
static void *WorldInitClumpExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpWorldClumpExt *ext = CLUMPEXT(object);

    ext->world = NULL;
    ext->inFrustumID = RPWORLDOBJGLOBAL(clumpsInFrustumID);
    return object;
}

/* ---- lights ------------------------------------------------------------------------------------------------------- */

/* take the light out of all sectors */
// FUNCTION: 0x001EFB60
static void WorldDetachLight(RpLight *light)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&light->WorldSectorsInLight);
    RwLLLink *end = rwLinkListGetTerminator(&light->WorldSectorsInLight);

    while (cur != end) {
        RpLightTie *tie = rwLLLinkGetData(cur, RpLightTie, WorldSectorInLight);

        cur = rwLLLinkGetNext(cur);
        rwLinkListRemoveLLLink(&tie->WorldSectorInLight);
        rwLinkListRemoveLLLink(&tie->lightInWorldSector);
        RwFreeListFree(RPWORLDOBJGLOBAL(lightTieFreeList), tie);
    }
}

/* the light's frame moved: a point or spot light is tied anew to the sectors that the box around its sphere touches */
// FUNCTION: 0x001EFBC0
static RwObjectHasFrame *WorldLightSync(RwObjectHasFrame *object)
{
    RpLight *light = (RpLight *)object;
    RpWorldLightExt *ext = LIGHTEXT(light);

    if (ext->oldSync(object)) {
        RpWorld *world;
        RwFrame *frame;

        if (light->object.object.subType >= rpLIGHTPOINT) {
            world = ext->world;
            frame = (RwFrame *)rwObjectGetParent(light);
            if (world != NULL && frame != NULL) {
                RpSector *stack[rpWORLDMAXBSPDEPTH];
                RwInt32 sp = 0;
                RpSector *sector;
                RwReal radius = light->radius;
                const RwV3d *pos;
                RwBBox box;

                WorldDetachLight(light);
                pos = &RwFrameGetLTM(frame)->pos;
                sector = world->rootSector;
                box.inf = *pos;
                box.sup = *pos;
                box.sup.x += radius;
                box.sup.y += radius;
                box.sup.z += radius;
                box.inf.x -= radius;
                box.inf.y -= radius;
                box.inf.z -= radius;

                do {
                    if (sector->type < 0) {
                        RpWorldSector *worldSector = (RpWorldSector *)sector;
                        RpLightTie *tie = (RpLightTie *)RwFreeListAlloc(RPWORLDOBJGLOBAL(lightTieFreeList),
                                                                        rwMEMHINTDUR_EVENT | rwID_WORLDOBJMODULE);

                        tie->sect = worldSector;
                        tie->light = light;
                        rwLinkListAddLLLink(&worldSector->lightsInWorldSector, &tie->lightInWorldSector);
                        rwLinkListAddLLLink(&light->WorldSectorsInLight, &tie->WorldSectorInLight);
                        sector = stack[sp--];
                    } else {
                        RpPlaneSector *plane = (RpPlaneSector *)sector;

                        if (VectorAxis(&box.inf, plane->type) < plane->leftValue) {
                            sector = plane->leftSubTree;
                            if (VectorAxis(&box.sup, plane->type) > plane->rightValue) {
                                stack[++sp] = plane->rightSubTree;
                            }
                        } else if (VectorAxis(&box.sup, plane->type) > plane->rightValue) {
                            sector = plane->rightSubTree;
                        } else {
                            sector = stack[sp--];
                        }
                    }
                } while (sp >= 0);
                return object;
            }
        }
    } else {
        RwError error;

        error.pluginID = rwID_WORLDPLUGIN;
        error.errorCode = _rwerror(E_RW_NULLP);
        RwErrorSet(&error);
    }
    return object;
}

// FUNCTION: 0x001EFD90
static void *WorldInitLightExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpLight *light = (RpLight *)object;
    RpWorldLightExt *ext = LIGHTEXT(light);

    ext->world = NULL;
    ext->oldSync = light->object.sync;
    light->object.sync = WorldLightSync;
    return object;
}

// FUNCTION: 0x001EFDB0
static void *WorldDeInitLightExt(void *object, RwInt32 offset, RwInt32 size)
{
    WorldDetachLight((RpLight *)object);
    return object;
}

/* ---- the sectors in a camera's frustum ---------------------------------------------------------------------------- */

/* the camera's list anew: the sectors of the world whose boxes are not wholly behind one of the frustum's planes, in render order */
// FUNCTION: 0x001EFDC0
static RpWorld *WorldSyncCamera(RpWorld *world, RwCamera *camera)
{
    RpSector *stack[rpWORLDMAXBSPDEPTH];
    RwInt32 sp = 0;
    RwInt32 numSectors = 0;
    RpWorldCameraExt *ext = CAMERAEXT(camera);
    RwV3d pos = RwFrameGetLTM((RwFrame *)rwObjectGetParent(camera))->pos;
    RwV3d inf = camera->frustumBoundBox.inf;
    RwV3d sup = camera->frustumBoundBox.sup;
    RwBool backToFront = (world->renderOrder == rpWORLDRENDERBACK2FRONT);
    RpSector *sector = ext->world->rootSector;

    do {
        if (sector->type < 0) {
            RpWorldSector *worldSector = (RpWorldSector *)sector;
            const RwFrustumPlane *planes = camera->frustumPlanes;
            const RwV3d *corners = (const RwV3d *)&worldSector->boundingBox;
            RwBool outside = FALSE;
            RwInt32 i;

            for (i = 0; i < 6; i++) {
                RwSplitBits distance;
                RwV3d corner;

                corner.x = corners[planes[i].closestX].x;
                corner.y = corners[planes[i].closestY].y;
                corner.z = corners[planes[i].closestZ].z;
                distance.nReal = corner.x * planes[i].plane.normal.x + corner.y * planes[i].plane.normal.y;
                distance.nReal += corner.z * planes[i].plane.normal.z;
                distance.nReal -= planes[i].plane.distance;
                outside = distance.nInt > 0;
                if (outside) {
                    break;
                }
            }
            if (!outside) {
                if (numSectors >= ext->space) {
                    RwInt32 size = (ext->space + rpFRUSTUMSECTORSGROW) * sizeof(RpWorldSector *);
                    void *mem;

                    if (ext->frustumSectors != NULL) {
                        mem = RwRealloc(ext->frustumSectors, size,
                                        rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rwID_WORLDOBJMODULE);
                    } else {
                        mem = RwMalloc(size, rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rwID_WORLDOBJMODULE);
                    }
                    if (mem == NULL) {
                        RwError error;

                        error.pluginID = rwID_WORLDPLUGIN;
                        error.errorCode = _rwerror(E_RW_NOMEM, size);
                        RwErrorSet(&error);
                        ext->numSectors = numSectors;
                        return world;
                    }
                    ext->frustumSectors = (RpWorldSector **)mem;
                    ext->space += rpFRUSTUMSECTORSGROW;
                }
                ext->frustumSectors[numSectors++] = worldSector;
            }
            sector = stack[sp--];
        } else {
            RpPlaneSector *plane = (RpPlaneSector *)sector;
            RwReal left, right;
            const RwInt32 no = FALSE;

            left = VectorAxis(&inf, plane->type) - plane->leftValue;
            right = plane->rightValue - VectorAxis(&sup, plane->type);
            if (*(RwInt32 *)&left < 0 && *(RwInt32 *)&right < 0) {
                RwBool onRight = VectorAxis(&pos, plane->type) > plane->value;

                if ((backToFront && onRight) || (!backToFront && !onRight)) {
                    sector = plane->leftSubTree;
                    stack[++sp] = plane->rightSubTree;
                } else {
                    sector = plane->rightSubTree;
                    stack[++sp] = plane->leftSubTree;
                }
            } else if ((((RwSplitBits *)&left)->nInt < 0) != no) {
                /* ONLY-MATCHING: the game reads and tests this sign a second time. The compiler does that when the two reads have
                   different types (integer, union) and the test holds a constant that it folds late. */
                sector = plane->leftSubTree;
            } else {
                sector = plane->rightSubTree;
            }
        }
    } while (sp >= 0);
    ext->numSectors = numSectors;
    return world;
}

/* ---- chunks in streams -------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001F0010
static RwStream *writeGeometryMesh(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    const RpGeometry *geometry = (const RpGeometry *)object;

    return _rpMeshWrite(geometry->mesh, geometry, stream, &geometry->matList);
}

// FUNCTION: 0x001F0030
static RwStream *readGeometryMesh(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    RpGeometry *geometry = (RpGeometry *)object;

    geometry->mesh = _rpMeshRead(stream, geometry, &geometry->matList);
    return geometry->mesh != NULL ? stream : NULL;
}

// FUNCTION: 0x001F0060
static RwInt32 sizeGeometryMesh(const void *object, RwInt32 offset, RwInt32 size)
{
    const RpGeometry *geometry = (const RpGeometry *)object;

    return _rpMeshSize(geometry->mesh, geometry);
}

// FUNCTION: 0x001F0080
static RwStream *writeGeometryNative(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    return _rpGeometryNativeWrite(stream, (const RpGeometry *)object);
}

// FUNCTION: 0x001F00A0
static RwStream *readGeometryNative(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    return _rpGeometryNativeRead(stream, (RpGeometry *)object) != NULL ? stream : NULL;
}

// FUNCTION: 0x001F00C0
static RwInt32 sizeGeometryNative(const void *object, RwInt32 offset, RwInt32 size)
{
    return _rpGeometryNativeSize((const RpGeometry *)object);
}

// FUNCTION: 0x001F00D0
static RwStream *writeWorldSectorNative(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    return _rpWorldSectorNativeWrite(stream, (const RpWorldSector *)object);
}

// FUNCTION: 0x001F00F0
static RwStream *readWorldSectorNative(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    return _rpWorldSectorNativeRead(stream, (RpWorldSector *)object) != NULL ? stream : NULL;
}

// FUNCTION: 0x001F0110
static RwInt32 sizeWorldSectorNative(const void *object, RwInt32 offset, RwInt32 size)
{
    return _rpWorldSectorNativeSize((const RpWorldSector *)object);
}

// FUNCTION: 0x001F0120
static RwStream *writeSectorMesh(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offset, RwInt32 size)
{
    const RpWorldSector *sector = (const RpWorldSector *)object;
    const RpWorld *world = RpWorldSectorGetWorld(sector);

    return _rpMeshWrite(sector->mesh, world, stream, &world->matList);
}

// FUNCTION: 0x001F0150
static RwStream *readSectorMesh(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offset, RwInt32 size)
{
    RpWorldSector *sector = (RpWorldSector *)object;
    const RpWorld *world = RpWorldSectorGetWorld(sector);

    sector->mesh = _rpMeshRead(stream, world, &world->matList);
    return sector->mesh != NULL ? stream : NULL;
}

// FUNCTION: 0x001F0180
static RwInt32 sizeSectorMesh(const void *object, RwInt32 offset, RwInt32 size)
{
    const RpWorldSector *sector = (const RpWorldSector *)object;

    return _rpMeshSize(sector->mesh, RpWorldSectorGetWorld(sector));
}

/* ---- the world's objects ------------------------------------------------------------------------------------------- */

// FUNCTION: 0x001F01A0
RpWorld *RpAtomicGetWorld(const RpAtomic *atomic)
{
    return RWPLUGINOFFSET(const RpWorldAtomicExt, atomic, atomicExtOffset)->world;
}

/* The world has two lists, one for lights without a place and one for those with a place; these also find their sectors when their
   frame is synchronised */
// FUNCTION: 0x001F01B0
RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light)
{
    RpWorldLightExt *ext = LIGHTEXT(light);

    ext->world = world;
    if (light->object.object.subType < rpLIGHTPOINT) {
        rwLinkListAddLLLink(&world->directionalLightList, &light->inWorld);
    } else {
        RwFrame *frame = (RwFrame *)rwObjectGetParent(light);

        if (frame != NULL) {
            RwFrameUpdateObjects(frame);
        }
        rwLinkListAddLLLink(&world->lightList, &light->inWorld);
    }
    return world;
}

/* a camera that has moved: its list of sectors anew. The Xbox driver has no function for the hint; the one in its place returns FALSE */
// FUNCTION: 0x001F0200
static RwObjectHasFrame *WorldCameraSync(RwObjectHasFrame *object)
{
    RwCamera *camera = (RwCamera *)object;
    RpWorldCameraExt *ext = CAMERAEXT(camera);

    if (ext->oldSync(object)) {
        RpWorld *world = ext->world;

        if (world != NULL) {
            RwStandardFunc hintRenderF2B = RWSRCGLOBAL(stdFunc)[rwSTANDARDHINTRENDERF2B];

            WorldSyncCamera(world, camera);
            hintRenderF2B(NULL, NULL, world->renderOrder == rpWORLDRENDERFRONT2BACK);
        }
        return object;
    }
    return NULL;
}

// FUNCTION: 0x001F0250
static void *WorldInitCameraExt(void *object, RwInt32 offset, RwInt32 size)
{
    RwCamera *camera = (RwCamera *)object;
    RpWorldCameraExt *ext = CAMERAEXT(camera);

    ext->frustumSectors = NULL;
    ext->space = 0;
    ext->numSectors = 0;
    ext->oldBeginUpdate = camera->beginUpdate;
    ext->oldEndUpdate = camera->endUpdate;
    ext->oldSync = camera->object.sync;
    camera->object.sync = WorldCameraSync;
    camera->beginUpdate = WorldCameraBeginUpdate;
    camera->endUpdate = WorldCameraEndUpdate;
    ext->world = NULL;
    return object;
}

/* RpWorldAddCamera, inlined in the copy callback and in the one for clumps */
static __inline RpWorld *WorldAddCamera(RpWorld *world, RwCamera *camera)
{
    RpWorldCameraExt *ext = CAMERAEXT(camera);
    RwFrame *frame = (RwFrame *)rwObjectGetParent(camera);

    if (frame != NULL) {
        RwFrameUpdateObjects(frame);
    }
    ext->world = world;
    return world;
}

// FUNCTION: 0x001F02A0
static void *WorldCopyCameraExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    RpWorldCameraExt *dstExt = CAMERAEXT(dstObject);
    const RpWorldCameraExt *srcExt = RWPLUGINOFFSET(const RpWorldCameraExt, srcObject, cameraExtOffset);

    dstExt->frustumSectors = NULL;
    dstExt->space = 0;
    dstExt->numSectors = 0;
    if (srcExt->world != NULL) {
        WorldAddCamera(srcExt->world, (RwCamera *)dstObject);
    }
    return dstObject;
}

// FUNCTION: 0x001F02E0
static void *WorldCopyLightExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    const RpWorldLightExt *srcExt = RWPLUGINOFFSET(const RpWorldLightExt, srcObject, lightExtOffset);

    if (srcExt->world != NULL) {
        RpWorldAddLight(srcExt->world, (RpLight *)dstObject);
    }
    return dstObject;
}

/* the three callbacks that add a clump's objects have the functions for single objects inlined */
// FUNCTION: 0x001F0310
static RpAtomic *WorldAddClumpAtomic(RpAtomic *atomic, void *data)
{
    RpWorldAtomicExt *ext = ATOMICEXT(atomic);
    RwFrame *frame = (RwFrame *)rwObjectGetParent(atomic);

    if (frame != NULL) {
        RwFrameUpdateObjects(frame);
    }
    ext->world = (RpWorld *)data;
    return atomic;
}

// FUNCTION: 0x001F0350
static RpLight *WorldAddClumpLight(RpLight *light, void *data)
{
    RpWorldAddLight((RpWorld *)data, light);
    return light;
}

// FUNCTION: 0x001F03A0
static RwCamera *WorldAddClumpCamera(RwCamera *camera, void *data)
{
    WorldAddCamera((RpWorld *)data, camera);
    return camera;
}

// FUNCTION: 0x001F03E0
RpWorld *RpWorldAddClump(RpWorld *world, RpClump *clump)
{
    RpWorldClumpExt *ext = CLUMPEXT(clump);
    RwFrame *frame = (RwFrame *)rwObjectGetParent(clump);

    rwLinkListAddLLLink(&world->clumpList, &clump->inWorldLink);
    world->numClumpsInWorld++;
    ext->world = world;
    RpClumpForAllAtomics(clump, WorldAddClumpAtomic, world);
    RpClumpForAllLights(clump, WorldAddClumpLight, world);
    RpClumpForAllCameras(clump, WorldAddClumpCamera, world);
    if (frame != NULL) {
        RwMatrixOptimize(RwFrameGetMatrix(frame), NULL);
        RwFrameUpdateObjects(frame);
    }
    ext->inFrustumID = RPWORLDOBJGLOBAL(clumpsInFrustumID);
    return world;
}

// FUNCTION: 0x001F0470
static void *WorldCopyClumpExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    const RpWorldClumpExt *srcExt = RWPLUGINOFFSET(const RpWorldClumpExt, srcObject, clumpExtOffset);

    if (srcExt->world != NULL) {
        RpWorldAddClump(srcExt->world, (RpClump *)dstObject);
    }
    return dstObject;
}

/* the world's data in cameras, atomics, clumps and lights, then the mesh, native data and rights chunks (plugins without data);
   an offset is negative when a registration failed */
// FUNCTION: 0x001F04A0
RwBool _rpWorldObjRegisterExtensions(void)
{
    RwInt32 result;

    result = RwEngineRegisterPlugin(sizeof(RpWorldObjGlobals), rwID_WORLDOBJPLUGIN, WorldObjectOpen, WorldObjectClose);

    cameraExtOffset = RwCameraRegisterPlugin(sizeof(RpWorldCameraExt), rwID_WORLDOBJPLUGIN, WorldInitCameraExt,
                                             WorldDeInitCameraExt, WorldCopyCameraExt);
    result |= cameraExtOffset;
    atomicExtOffset = RpAtomicRegisterPlugin(sizeof(RpWorldAtomicExt), rwID_WORLDOBJPLUGIN, WorldInitAtomicExt,
                                             WorldDeInitAtomicExt, WorldCopyAtomicExt);
    result |= atomicExtOffset;
    clumpExtOffset = RpClumpRegisterPlugin(sizeof(RpWorldClumpExt), rwID_WORLDOBJPLUGIN, WorldInitClumpExt, WorldDeInitClumpExt,
                                           WorldCopyClumpExt);
    result |= clumpExtOffset;
    lightExtOffset = RpLightRegisterPlugin(sizeof(RpWorldLightExt), rwID_WORLDOBJPLUGIN, WorldInitLightExt, WorldDeInitLightExt,
                                           WorldCopyLightExt);
    result |= lightExtOffset;

    result |= RpGeometryRegisterPlugin(0, rwID_BINMESHPLUGIN, NULL, NULL, NULL);
    result |= RpWorldSectorRegisterPlugin(0, rwID_BINMESHPLUGIN, NULL, NULL, NULL);
    result |= RpGeometryRegisterPluginStream(rwID_BINMESHPLUGIN, readGeometryMesh, writeGeometryMesh, sizeGeometryMesh);
    result |= RpWorldSectorRegisterPluginStream(rwID_BINMESHPLUGIN, readSectorMesh, writeSectorMesh, sizeSectorMesh);

    result |= RpGeometryRegisterPlugin(0, rwID_NATIVEDATAPLUGIN, NULL, NULL, NULL);
    result |= RpWorldSectorRegisterPlugin(0, rwID_NATIVEDATAPLUGIN, NULL, NULL, NULL);
    result |= RpGeometryRegisterPluginStream(rwID_NATIVEDATAPLUGIN, readGeometryNative, writeGeometryNative, sizeGeometryNative);
    result |= RpWorldSectorRegisterPluginStream(rwID_NATIVEDATAPLUGIN, readWorldSectorNative, writeWorldSectorNative,
                                                sizeWorldSectorNative);

    result |= RpAtomicRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    result |= RpAtomicRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadAtomicRights, _rpWriteAtomicRights, _rpSizeAtomicRights);
    result |= RpWorldRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    result |= RpWorldRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadWorldRights, _rpWriteWorldRights, _rpSizeWorldRights);
    result |= RpWorldSectorRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    result |= RpWorldSectorRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadSectRights, _rpWriteSectRights, _rpSizeSectRights);
    result |= RpMaterialRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    result |= RpMaterialRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadMaterialRights, _rpWriteMaterialRights,
                                             _rpSizeMaterialRights);
    if (result < 0) {
        return FALSE;
    }
    return _rwPipeAttach() != FALSE;
}
