/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/xbpipe.c: the resource entry of an instanced object: index buffers
 * and the list of the pieces to draw. The vertices are the instance callback's work.
 *
 * Written from the game's code; no source of this file is known. The names are descriptions.
 */
#include <stdlib.h>
#include <string.h>

#include "renderware/rpxbox.h"

// GLOBAL: 0x0036DAE0
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/xbpipe.c#1 $";

/* by RwPrimitiveType */
// GLOBAL: 0x0036DB2C
static const D3DPRIMITIVETYPE primitiveTypes[] = {
    (D3DPRIMITIVETYPE)0, D3DPT_LINELIST, D3DPT_LINESTRIP, D3DPT_TRIANGLELIST, D3DPT_TRIANGLESTRIP, D3DPT_TRIANGLEFAN, D3DPT_POINTLIST
};

#define ALIGN16(value) (((value) + 15) & ~15)

#define rwID_WORLDPIPEMODULE 0x050D             /* (guess) the low half of the memory hint */

/* the smallest vertex number of a mesh and how many there are from it to the largest */
// FUNCTION: 0x001F4A50
void _rxXbMeshGetVertexRange(const RxVertexIndex *indices, RwUInt32 numIndices, RwInt32 *numVertices, RwUInt32 *minVert)
{
    if (numIndices != 0) {
        RwUInt32 min = 0xFFFFFFFF;
        RwUInt32 max = 0;

        do {
            RxVertexIndex index = *indices;

            min = (min < index) ? min : index;
            max = (max > index) ? max : index;
            indices++;
        } while (--numIndices);
        *numVertices = max - min + 1;
        *minVert = min;
    } else {
        *numVertices = 0;
        *minVert = 0;
    }
}

// FUNCTION: 0x001F4AA0
void _rxXbResEntryDestroyNotify(RwResEntry *repEntry)
{
    RxXboxResEntryHeader *header = &((RxXboxResEntry *)repEntry)->header;

    if (header->vertexBuffer != NULL) {
        RwXbVertexBufferDestroy(header->vertexBuffer);
        header->vertexBuffer = NULL;
    }
}

#define SWAPIFGREATER(a, b)                                                     \
    do {                                                                        \
        if ((a) > (b)) {                                                        \
            RwUInt32 _t = (a);                                                  \
                                                                                \
            (a) = (b);                                                          \
            (b) = _t;                                                           \
        }                                                                       \
    } while (0)

/* for qsort: triangles by their smallest vertex number, then the middle, then the largest */
// FUNCTION: 0x001F4AC0
static int __cdecl compareTriangles(const void *a, const void *b)
{
    const RxVertexIndex *triA = (const RxVertexIndex *)a;
    const RxVertexIndex *triB = (const RxVertexIndex *)b;
    RwUInt32 lowA = triA[0], midA = triA[1], highA = triA[2];
    RwUInt32 lowB, midB, highB;

    SWAPIFGREATER(lowA, midA);
    if (midA > highA) {
        RwUInt32 t = midA;

        midA = highA;
        highA = t;
        SWAPIFGREATER(lowA, midA);
    }

    lowB = triB[0];
    midB = triB[1];
    highB = triB[2];
    SWAPIFGREATER(lowB, midB);
    if (midB > highB) {
        RwUInt32 t = midB;

        midB = highB;
        highB = t;
        SWAPIFGREATER(lowB, midB);
    }

    if (lowA == lowB) {
        if (midA == midB) {
            return highA - highB;
        }
        return midA - midB;
    }
    return lowA - lowB;
}

/* makes the resource entry for the meshes, in the arena or (ownMemory) from the heap: a piece with its own copy of the indices for
   each mesh, triangle lists sorted by vertex numbers (probably for the vertex cache); the callback then makes the vertex buffer.
   NULL if the callback fails */
// FUNCTION: 0x001F4B40
RxXboxResEntry *_rxXbInstance(void *object, void *owner, RwResEntry **ownerRef, RpMeshHeader *mesh, RwInt32 numVertices,
                              RxXboxAllInOneInstanceCallBack instance, RwBool ownMemory)
{
    RpMesh   *meshes, *countMesh;
    RwUInt32  size = sizeof(RxXboxResEntryHeader) + mesh->numMeshes * sizeof(RxXboxInstanceData);
    RwUInt32  headerSize = size;
    RwUInt32  totalIndices;
    RwBool    stripToList;
    RwResEntry *repEntry;
    RxXboxResEntryHeader *header;
    RxXboxInstanceData *inst;
    RxVertexIndex *indexBuffer;
    RwUInt32  padding;
    RwUInt32  primType;
    RwUInt16  i;

    size += 16;
    totalIndices = 0;
    countMesh = (RpMesh *)(mesh + 1);
    for (i = mesh->numMeshes; i != 0; i--) {
        totalIndices += countMesh->numIndices;
        size += ALIGN16(countMesh->numIndices * sizeof(RxVertexIndex));
        countMesh++;
    }

    if (ownMemory) {
        repEntry = (RwResEntry *)RwMalloc(sizeof(RwResEntry) + size, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
        *ownerRef = repEntry;
        repEntry->link.next = NULL;
        repEntry->link.prev = NULL;
        repEntry->size = size;
        repEntry->owner = NULL;
        repEntry->ownerRef = NULL;
        repEntry->destroyNotify = _rxXbResEntryDestroyNotify;
    } else {
        repEntry = RwResourcesAllocateResEntry(owner, ownerRef, size, _rxXbResEntryDestroyNotify);
    }

    /* the index buffers start on 16 bytes */
    header = (RxXboxResEntryHeader *)(repEntry + 1);
    headerSize += sizeof(RwResEntry);
    padding = ALIGN16((RwUInt32)repEntry + headerSize) - (RwUInt32)repEntry - headerSize;
    memset(header, 0, sizeof(RxXboxResEntryHeader) + mesh->numMeshes * sizeof(RxXboxInstanceData));
    header->size = size;
    header->serialNumber = mesh->serialNum;
    header->numMeshes = mesh->numMeshes;
    header->stride = 0;
    header->vertexBuffer = NULL;
    header->numVertices = numVertices;

    /* a triangle strip that takes more indices than the triangles do in a list becomes a list. 0x55555555 is a third of the largest
       number, for an owner of another type; there is none */
    primType = RPMESHGLOBAL(meshFlagsToPrimType[mesh->flags & rpMESHHEADERPRIMMASK]);
    stripToList = FALSE;
    if (primType == rwPRIMTYPETRISTRIP) {
        RwUInt8  type = ((RwObject *)owner)->type;
        RwUInt32 numTriangles = 0x55555555;

        if (type != rpGEOMETRY && type != rpATOMIC) {
            if (type == 0xFF) {
                numTriangles = ((RpWorldSector *)object)->numPolygons;
            }
        } else {
            numTriangles = ((RpAtomic *)object)->geometry->numTriangles;
        }
        if (totalIndices > numTriangles * 3 + 3) {
            stripToList = TRUE;
            primType = rwPRIMTYPETRILIST;
        }
    }
    header->primType = primitiveTypes[primType];
    header->vertexAlpha = FALSE;
    header->begin = inst = (RxXboxInstanceData *)(header + 1);
    indexBuffer = (RxVertexIndex *)((RwUInt8 *)(inst + mesh->numMeshes) + padding);

    meshes = (RpMesh *)(mesh + 1);
    for (i = mesh->numMeshes; i != 0; i--) {
        _rxXbMeshGetVertexRange(meshes->indices, meshes->numIndices, &inst->numVertices, &inst->minVert);
        inst->material = meshes->material;
        inst->vertexShader = 0;
        inst->indexBuffer = indexBuffer;
        if (stripToList) {
            const RxVertexIndex *source = meshes->indices;
            RxVertexIndex *dest = indexBuffer;
            RwUInt32 numTriangles = meshes->numIndices - 2;
            RwInt32  numIndices = 0;
            RwUInt32 j;

            for (j = 0; j < numTriangles; j++) {
                if (source[0] != source[1] && source[0] != source[2] && source[1] != source[2]) {
                    if (j & 1) {
                        dest[2] = source[0];
                        dest[1] = source[1];
                        dest[0] = source[2];
                    } else {
                        dest[0] = source[0];
                        dest[1] = source[1];
                        dest[2] = source[2];
                    }
                    dest += 3;
                    numIndices += 3;
                }
                source++;
            }
            inst->numIndices = numIndices;
            indexBuffer += numIndices;
        } else {
            inst->numIndices = meshes->numIndices;
            memcpy(indexBuffer, meshes->indices, meshes->numIndices * sizeof(RxVertexIndex));
            indexBuffer += meshes->numIndices;
        }
        if (header->primType == D3DPT_TRIANGLELIST) {
            qsort(inst->indexBuffer, inst->numIndices / 3, 3 * sizeof(RxVertexIndex), compareTriangles);
        }
        indexBuffer = (RxVertexIndex *)ALIGN16((RwUInt32)indexBuffer);
        inst++;
        meshes++;
    }
    header->end = inst;

    if (instance != NULL && !instance(object, header, FALSE)) {
        if (ownMemory) {
            RwFree(repEntry);
        } else {
            RwResourcesFreeResEntry(repEntry);
        }
        return NULL;
    }
    return (RxXboxResEntry *)repEntry;
}
