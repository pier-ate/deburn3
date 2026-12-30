/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/bamesh.c: meshes, a geometry's or sector's polygons sorted by material.
 *
 * Building meshes from triangles is not linked into the game.
 */
#include "renderware/rpworld.h"
#include "renderware/rwrender.h"
#include "renderware/rwstream.h"

#define rwID_MESHMODULE 0x0502

/* the triangles of a mesh that is being built (the game never makes one) */
typedef struct RpBuildMesh {
    RwUInt32 triangleBufferSize;
    RwUInt32 numTriangles;
    void    *meshTriangles;
} RpBuildMesh;

/* what the owners of meshes, RpGeometry and RpWorld, begin with */
typedef struct RpMeshOwner {
    RwObject object;
    RwUInt32 flags;
} RpMeshOwner;

/* a mesh header and a mesh in a stream */
typedef struct RpBinMeshHeader {
    RwInt32 flags;
    RwInt32 numMeshes;
    RwInt32 totalIndicesInMesh;
} RpBinMeshHeader;

typedef struct RpBinMesh {
    RwInt32 numIndices;
    RwInt32 matIndex;
} RpBinMesh;

#define MESHINDEXBUFFERSIZE 256

/* native geometry has its indices in the platform's own data */
#define OwnerHasIndices(owner)                                                                              \
    (((owner)->object.type == rpGEOMETRY && !((owner)->flags & rpGEOMETRYNATIVE)) ||                        \
     ((owner)->object.type == rpWORLD && !((owner)->flags & rpGEOMETRYNATIVE)))
#define OwnerIsNative(owner)                                                                                \
    (((owner)->object.type == rpGEOMETRY && ((owner)->flags & rpGEOMETRYNATIVE)) ||                         \
     ((owner)->object.type == rpWORLD && ((owner)->flags & rpGEOMETRYNATIVE)))

// GLOBAL: 0x0036D47C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/bamesh.c#1 $";

// GLOBAL: 0x0075E0B8
RwModuleInfo meshModule;
// GLOBAL: 0x0041B2A8
static RwFreeList *buildMeshFreeList = NULL;

// FUNCTION: 0x001EDC00
RpMeshHeader *_rpMeshHeaderCreate(RwUInt32 size)
{
    return (RpMeshHeader *)RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
}

// FUNCTION: 0x001EDC20
void *_rpMeshClose(void *instance, RwInt32 offset, RwInt32 size)
{
    meshModule.numInstances--;
    if (meshModule.numInstances == 0) {
        if (buildMeshFreeList != NULL) {
            RwFreeListDestroy(buildMeshFreeList);
            buildMeshFreeList = NULL;
        }
    }
    return instance;
}

// FUNCTION: 0x001EDC50
void *_rpMeshOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    meshModule.globalsOffset = offset;
    if (meshModule.numInstances == 0) {
        buildMeshFreeList = RwFreeListCreate(sizeof(RpBuildMesh), 50, 4, rwMEMHINTDUR_GLOBAL | rwID_MESHMODULE);
        if (buildMeshFreeList == NULL) {
            return NULL;
        }
    }
    RPMESHGLOBAL(nextSerialNum) = 1;
    meshModule.numInstances++;

    RPMESHGLOBAL(meshFlagsToPrimType)[0] = rwPRIMTYPETRILIST;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERTRISTRIP] = rwPRIMTYPETRISTRIP;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERTRIFAN] = rwPRIMTYPETRIFAN;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERLINELIST] = rwPRIMTYPELINELIST;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERPOLYLINE] = rwPRIMTYPEPOLYLINE;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERPOINTLIST] = rwPRIMTYPEPOINTLIST;

    RPMESHGLOBAL(primTypeToMeshFlags)[0] = rpMESHHEADERLINELIST;
    RPMESHGLOBAL(primTypeToMeshFlags)[1] = rpMESHHEADERPOLYLINE;
    RPMESHGLOBAL(primTypeToMeshFlags)[2] = 0;
    RPMESHGLOBAL(primTypeToMeshFlags)[3] = rpMESHHEADERTRISTRIP;
    RPMESHGLOBAL(primTypeToMeshFlags)[4] = rpMESHHEADERTRIFAN;
    RPMESHGLOBAL(primTypeToMeshFlags)[5] = rpMESHHEADERPOINTLIST;
    return instance;
}

/* a header that is all zero is not from the heap: probably nullMeshHeader (bameshop.c) */
// FUNCTION: 0x001EDD00
RwBool _rpMeshDestroy(RpMeshHeader *mesh)
{
    if (mesh->flags != 0 || mesh->numMeshes != 0 || mesh->serialNum != 0 || mesh->totalIndicesInMesh != 0 ||
        mesh->firstMeshOffset != 0) {
        RwFree(mesh);
    }
    return TRUE;
}

/* for each mesh its number of indices and its material's place in matList, then the indices as 32 bit numbers unless the owner is
   native; a material that is not in the list is written as the first */
// FUNCTION: 0x001EDD40
RwStream *_rpMeshWrite(const RpMeshHeader *meshHeader, const void *object, RwStream *stream, const RpMaterialList *matList)
{
    const RpMeshOwner *owner = (const RpMeshOwner *)object;
    RpBinMeshHeader binHeader;
    const RpMesh *mesh;
    RwUInt32 numMeshes;

    binHeader.flags = meshHeader->flags;
    binHeader.numMeshes = meshHeader->numMeshes;
    binHeader.totalIndicesInMesh = meshHeader->totalIndicesInMesh;
    if (!RwStreamWriteInt32(stream, (const RwInt32 *)&binHeader, sizeof(binHeader))) {
        return NULL;
    }

    mesh = (const RpMesh *)(meshHeader + 1);
    numMeshes = meshHeader->numMeshes;
    while (numMeshes--) {
        RpBinMesh binMesh;

        binMesh.numIndices = mesh->numIndices;
        binMesh.matIndex = _rpMaterialListFindMaterialIndex(matList, mesh->material);
        if (binMesh.matIndex < 0) {
            binMesh.matIndex = 0;
        }
        if (!RwStreamWriteInt32(stream, (const RwInt32 *)&binMesh, sizeof(binMesh))) {
            return NULL;
        }
        if (OwnerHasIndices(owner)) {
            RwUInt32 remaining = mesh->numIndices;
            const RxVertexIndex *index = mesh->indices;

            while (remaining > 0) {
                RwInt32 buffer[MESHINDEXBUFFERSIZE];
                RwUInt32 count = remaining < MESHINDEXBUFFERSIZE ? remaining : MESHINDEXBUFFERSIZE;
                RwUInt32 i;

                for (i = 0; i < count; i++) {
                    buffer[i] = *index++;
                }
                if (!RwStreamWriteInt32(stream, buffer, count * sizeof(RwInt32))) {
                    return NULL;
                }
                remaining -= count;
            }
        }
        mesh++;
    }
    return stream;
}

/* what _rpMeshWrite wrote, in one block: the header, the meshes, their indices */
// FUNCTION: 0x001EDEA0
RpMeshHeader *_rpMeshRead(RwStream *stream, const void *object, const RpMaterialList *matList)
{
    const RpMeshOwner *owner = (const RpMeshOwner *)object;
    RpBinMeshHeader binHeader;
    RpMeshHeader *meshHeader;
    RwInt32 size;

    if (!RwStreamReadInt32(stream, (RwInt32 *)&binHeader, sizeof(binHeader))) {
        return NULL;
    }

    size = binHeader.numMeshes * 16 + sizeof(RpMeshHeader);     /* 16: a mesh and four more bytes */
    if (OwnerHasIndices(owner)) {
        size += binHeader.totalIndicesInMesh * sizeof(RxVertexIndex);
    }
    meshHeader = _rpMeshHeaderCreate(size);
    if (meshHeader != NULL) {
        RpMesh *mesh = (RpMesh *)(meshHeader + 1);
        RxVertexIndex *indices = (RxVertexIndex *)&mesh[binHeader.numMeshes];
        RwUInt32 numMeshes;

        meshHeader->flags = binHeader.flags;
        meshHeader->numMeshes = (RwUInt16)binHeader.numMeshes;
        meshHeader->serialNum = RPMESHGLOBAL(nextSerialNum);
        meshHeader->totalIndicesInMesh = binHeader.totalIndicesInMesh;
        meshHeader->firstMeshOffset = 0;
        RPMESHGLOBAL(nextSerialNum)++;

        numMeshes = meshHeader->numMeshes;
        while (numMeshes-- > 0) {
            RpBinMesh binMesh;

            if (!RwStreamReadInt32(stream, (RwInt32 *)&binMesh, sizeof(binMesh))) {
                return NULL;
            }
            mesh->numIndices = binMesh.numIndices;
            mesh->material = _rpMaterialListGetMaterial(matList, binMesh.matIndex);
            mesh->indices = indices;
            if (OwnerHasIndices(owner)) {
                RwUInt32 remaining = mesh->numIndices;

                while (remaining > 0) {
                    RwInt32 buffer[MESHINDEXBUFFERSIZE];
                    RwInt32 *source = buffer;
                    RwUInt32 count = remaining < MESHINDEXBUFFERSIZE ? remaining : MESHINDEXBUFFERSIZE;

                    if (!RwStreamReadInt32(stream, buffer, count * sizeof(RwInt32))) {
                        return NULL;
                    }
                    remaining -= count;
                    while (count-- > 0) {
                        *indices++ = (RxVertexIndex)*source++;
                    }
                }
            }
            mesh++;
        }
    }
    return meshHeader;
}

// FUNCTION: 0x001EE080
RwInt32 _rpMeshSize(const RpMeshHeader *meshHeader, const void *object)
{
    const RpMeshOwner *owner = (const RpMeshOwner *)object;
    RwInt32 size;

    if (OwnerIsNative(owner)) {
        size = sizeof(RpBinMeshHeader) + meshHeader->numMeshes * sizeof(RpBinMesh);
    } else {
        size = sizeof(RpBinMeshHeader) + meshHeader->numMeshes * sizeof(RpBinMesh) +
               meshHeader->totalIndicesInMesh * sizeof(RwInt32);
    }
    return size;
}
