/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/bameshop.c: meshes of triangle strips. The triangles are sorted by material, and each
 * material's are joined into strips: start at a triangle with few free neighbours, go on over free edges. With `longest` the best of
 * several tries is taken; the only method in the game, the default one (0x001EF710), does not ask for that.
 *
 * The choice of a method and the triangle lists are not linked into the game.
 * Nothing in the game refers to MeshopStatic, which holds the method: no strips are built in it.
 */
#include <stdlib.h>
#include <string.h>

#include "renderware/rpworld.h"
#include "renderware/rwrender.h"

#define rwID_MESHMODULE 0x0502

/* memory for this file's own work, and what outlives a call */
#define MESHTEMPHINT  (rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE)
#define MESHSTRIPHINT (rwMEMHINTDUR_EVENT | rwID_MESHMODULE)

/* the triangles of a mesh that is being built */
typedef struct RpBuildMeshTriangle {
    RwUInt16    vertIndex[3];
    RpMaterial *material;                           /* +0x08 */
    RwUInt16    matIndex;                           /* +0x0C */
    RwUInt16    textureIndex;
    RwUInt16    rasterIndex;                        /* +0x10 */
    RwUInt16    pipelineIndex;
} RpBuildMeshTriangle;                              /* 0x14 */

typedef struct RpBuildMesh {
    RwUInt32             triangleBufferSize;
    RwUInt32             numTriangles;
    RpBuildMeshTriangle *meshTriangles;
} RpBuildMesh;

/* a strip: its vertices, and the next one in the list */
typedef struct TriStripListEntry TriStripListEntry;
struct TriStripListEntry {
    RxVertexIndex     *strip;
    RwUInt32           stripLen;
    RwUInt32           stripSize;
    TriStripListEntry *next;                        /* +0x0C */
};                                                  /* 0x10 */

typedef struct TriStripList {
    TriStripListEntry *head;
} TriStripList;

typedef struct TriStripBinEntry TriStripBinEntry;

/* an edge and the one or two triangles at it */
typedef struct TriStripEdge TriStripEdge;
struct TriStripEdge {
    RwUInt16          vert1;
    RwUInt16          vert2;
    TriStripBinEntry *tri1;                         /* +0x04 */
    TriStripBinEntry *tri2;                         /* +0x08 */
    TriStripEdge     *next;                         /* +0x0C */
};                                                  /* 0x10 */

/* a triangle, in the list ("bin") of those with the same number of free neighbours */
struct TriStripBinEntry {
    RwUInt32          tri;
    TriStripEdge     *edges[3];                     /* +0x04 */
    TriStripBinEntry *next;                         /* +0x10 */
    TriStripBinEntry *prev;                         /* +0x14 */
    RwBool            used;                         /* +0x18, in a strip */
    RwBool            tested;                       /* +0x1C, in the strip of the present try */
    RwUInt8           numNeighbours;                /* +0x20 */
};                                                  /* 0x24 */

/* tries are numbered 0 to 2; from 4 on (the counter has gone on by then) the strip is the final one */
#define FINALTRY 4

#define TriFree(entry, flag) ((entry) != NULL && !(entry)->flag)
#define EdgeNumFree(edge, flag) (TriFree((edge)->tri1, flag) + TriFree((edge)->tri2, flag))

static RpMeshHeader *RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh *mesh, void *data);

typedef RpMeshHeader *(*RpTriStripMeshCallBack)(RpBuildMesh *mesh, void *data);

typedef struct RpMeshopStatic {
    RpMeshHeader           nullMeshHeader;          /* of a mesh without triangles */
    RpTriStripMeshCallBack meshTristripMethod;      /* +0x10 */
    void                  *data;
} RpMeshopStatic;

// GLOBAL: 0x0036D4B8
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/bameshop.c#1 $";

/* ---- the order of the triangles ----------------------------------------------------------------------------------- */

#define rwRASTERFORMAT(raster) (((raster)->cFormat & 0x0F) << 8)
#define RasterHasAlpha(raster)                                                                                      \
    (rwRASTERFORMAT(raster) == rwRASTERFORMAT1555 || rwRASTERFORMAT(raster) == rwRASTERFORMAT4444 ||                \
     rwRASTERFORMAT(raster) == rwRASTERFORMAT8888)

/*
 * for qsort: opaque before transparent, then by raster, pipeline, texture and material.
 * The bits are constant locals, not literals or macros: with those the compiler puts the comparisons in another order.
 */
// FUNCTION: 0x001EE0D0
static int SortPolygons(const void *a, const void *b)
{
    const RwInt32 transparentBit = 0x10, rasterBit = 8, pipelineBit = 4, textureBit = 2, materialBit = 1;
    const RpBuildMeshTriangle *triA = *(const RpBuildMeshTriangle *const *)a;
    const RpBuildMeshTriangle *triB = *(const RpBuildMeshTriangle *const *)b;
    RwInt32 orderA = 0;
    RwInt32 orderB = 0;

    if (triA->material == triB->material) {
        return 0;
    }
    if (triA->material != NULL) {
        if (triA->material->texture != NULL) {
            const RwRaster *raster = triA->material->texture->raster;

            if (RasterHasAlpha(raster)) {
                orderA |= transparentBit;
            }
        }
        if (triA->material->color.alpha != 0xFF) {
            orderA |= transparentBit;
        }
    }
    if (triB->material != NULL) {
        if (triB->material->texture != NULL) {
            const RwRaster *raster = triB->material->texture->raster;

            if (RasterHasAlpha(raster)) {
                orderB |= transparentBit;
            }
        }
        if (triB->material->color.alpha != 0xFF) {
            orderB |= transparentBit;
        }
    }
    orderA |= (triA->rasterIndex > triB->rasterIndex) ? rasterBit : 0;
    orderB |= (triA->rasterIndex < triB->rasterIndex) ? rasterBit : 0;
    orderA |= (triA->pipelineIndex > triB->pipelineIndex) ? pipelineBit : 0;
    orderB |= (triA->pipelineIndex < triB->pipelineIndex) ? pipelineBit : 0;
    orderA |= (triA->textureIndex > triB->textureIndex) ? textureBit : 0;
    orderB |= (triA->textureIndex < triB->textureIndex) ? textureBit : 0;
    orderA |= (triA->matIndex > triB->matIndex) ? materialBit : 0;
    orderB |= (triA->matIndex < triB->matIndex) ? materialBit : 0;
    return orderA - orderB;
}

/* ---- triangles and edges ------------------------------------------------------------------------------------------ */

/* the edge of a triangle: that of a neighbour, which runs the other way and has room for a second triangle, or a new one */
// FUNCTION: 0x001EE230
static TriStripEdge *AddEdge(RwFreeList *edgeFreeList, TriStripEdge **edgeList, RwUInt16 vert1, RwUInt16 vert2, RwUInt32 i,
                             TriStripBinEntry **entries)
{
    TriStripEdge *edge;

    for (edge = *edgeList; edge != NULL; edge = edge->next) {
        if (vert1 == edge->vert2 && vert2 == edge->vert1 && edge->tri2 == NULL) {
            edge->tri1->numNeighbours++;
            entries[i]->numNeighbours++;
            edge->tri2 = entries[i];
            return edge;
        }
    }
    edge = (TriStripEdge *)RwFreeListAlloc(edgeFreeList, MESHSTRIPHINT);
    edge->vert1 = vert1;
    edge->vert2 = vert2;
    edge->tri1 = entries[i];
    edge->tri2 = NULL;
    edge->next = *edgeList;
    *edgeList = edge;
    return edge;
}

// FUNCTION: 0x001EE2B0
static TriStripBinEntry **TriStripBinEntryArrayDestroy(RwUInt32 numTriangles, RwFreeList **freeLists, TriStripEdge *edgeList,
                                                       TriStripBinEntry **entries)
{
    RwUInt32 i;

    while (edgeList != NULL) {
        TriStripEdge *next = edgeList->next;

        RwFreeListFree(freeLists[1], edgeList);
        edgeList = next;
    }
    RwFreeListDestroy(freeLists[1]);
    freeLists[1] = NULL;
    for (i = 0; i < numTriangles; i++) {
        RwFreeListFree(freeLists[0], entries[i]);
        entries[i] = NULL;
    }
    RwFreeListDestroy(freeLists[0]);
    freeLists[0] = NULL;
    RwFree(entries);
    return NULL;
}

// FUNCTION: 0x001EE330
static TriStripBinEntry **TriStripBinEntryArrayCreate(RwUInt32 numTriangles, RwFreeList **freeLists, TriStripEdge **edgeList,
                                                      const RpBuildMeshTriangle *triangles)
{
    TriStripBinEntry **entries;
    RwUInt32 i;

    entries = (TriStripBinEntry **)RwMalloc(numTriangles * sizeof(TriStripBinEntry *), MESHSTRIPHINT);
    freeLists[0] = RwFreeListCreate(sizeof(TriStripBinEntry), numTriangles, 4, MESHSTRIPHINT);
    freeLists[1] = RwFreeListCreate(sizeof(TriStripEdge), (numTriangles >> 1) + 1, 4, MESHSTRIPHINT);
    for (i = 0; i < numTriangles; i++) {
        entries[i] = (TriStripBinEntry *)RwFreeListAlloc(freeLists[0], MESHSTRIPHINT);
        entries[i]->numNeighbours = 0;
        entries[i]->tri = i;
        entries[i]->prev = NULL;
        entries[i]->next = NULL;
        entries[i]->used = FALSE;
        entries[i]->edges[0] = AddEdge(freeLists[1], edgeList, triangles[i].vertIndex[0], triangles[i].vertIndex[1], i, entries);
        entries[i]->edges[1] = AddEdge(freeLists[1], edgeList, triangles[i].vertIndex[1], triangles[i].vertIndex[2], i, entries);
        entries[i]->edges[2] = AddEdge(freeLists[1], edgeList, triangles[i].vertIndex[2], triangles[i].vertIndex[0], i, entries);
    }
    return entries;
}

/* a triangle out of its bin */
#define BinRemove(bins, entry)                                      \
    if ((bins)[(entry)->numNeighbours] == (entry)) {                \
        (bins)[(entry)->numNeighbours] = (bins)[(entry)->numNeighbours]->next; \
        if ((bins)[(entry)->numNeighbours] != NULL) {               \
            (bins)[(entry)->numNeighbours]->prev = NULL;            \
        }                                                           \
    } else {                                                        \
        if ((entry)->next != NULL) {                                \
            (entry)->next->prev = (entry)->prev;                    \
        }                                                           \
        if ((entry)->prev != NULL) {                                \
            (entry)->prev->next = (entry)->next;                    \
        }                                                           \
    }

/* a triangle is in the strip: in a try a mark is enough, at the end its neighbours have one free neighbour less */
// FUNCTION: 0x001EE440
static void TriStripMarkTriUsed(TriStripBinEntry *entry, TriStripBinEntry **bins, RwInt32 test)
{
    RwInt32 i;

    if (test < FINALTRY) {
        entry->tested = TRUE;
        return;
    }
    entry->used = TRUE;
    BinRemove(bins, entry);
    for (i = 0; i < 3; i++) {
        TriStripEdge *edge = entry->edges[i];
        TriStripBinEntry *other = NULL;

        if (edge->tri1 != NULL && edge->tri1 != entry && !edge->tri1->used) {
            other = edge->tri1;
        } else if (edge->tri2 != NULL && !edge->tri2->used) {
            other = edge->tri2;
        }
        if (other != NULL) {
            BinRemove(bins, other);
            other->numNeighbours--;
            other->next = bins[other->numNeighbours];
            if (other->next != NULL) {
                other->next->prev = other;
            }
            bins[other->numNeighbours] = other;
            other->prev = NULL;
        }
    }
}

/* ---- strips ------------------------------------------------------------------------------------------------------- */

#define EdgeIs(edge, a, b) (((edge)->vert1 == (a) && (edge)->vert2 == (b)) || ((edge)->vert1 == (b) && (edge)->vert2 == (a)))

static __inline TriStripEdge *TriFindEdge(TriStripBinEntry *entry, RwUInt16 vert1, RwUInt16 vert2)
{
    if (EdgeIs(entry->edges[0], vert1, vert2)) {
        return entry->edges[0];
    }
    if (EdgeIs(entry->edges[1], vert1, vert2)) {
        return entry->edges[1];
    }
    if (EdgeIs(entry->edges[2], vert1, vert2)) {
        return entry->edges[2];
    }
    return NULL;
}

#define EdgeIsFree(edge, test) \
    ((test) < FINALTRY ? ((edge) != NULL && EdgeNumFree(edge, tested)) : ((edge) != NULL && EdgeNumFree(edge, used)))

/* goes on over an edge as long as there are free triangles, and gives their number; the vertices are added to the strip */
// FUNCTION: 0x001EE540
static RwInt32 TriStripFollow(TriStripListEntry *strip, TriStripEdge *edge, TriStripBinEntry **bins, RwInt32 test)
{
    RwInt32 numTriangles = 0;
    TriStripEdge *other = NULL;

    while (edge != NULL) {
        TriStripBinEntry *entry = NULL;
        TriStripEdge *last;
        TriStripEdge *nextEdge;
        const RxVertexIndex *end;
        RwInt32 side = -1;
        RwUInt16 vert;

        if (test < FINALTRY) {
            if (TriFree(edge->tri1, tested)) {
                entry = edge->tri1;
            } else if (TriFree(edge->tri2, tested)) {
                entry = edge->tri2;
            }
        } else {
            if (TriFree(edge->tri1, used)) {
                entry = edge->tri1;
            } else if (TriFree(edge->tri2, used)) {
                entry = edge->tri2;
            }
        }
        if (entry == NULL) {
            return numTriangles;
        }
        numTriangles++;
        TriStripMarkTriUsed(entry, bins, test);
        if (edge == entry->edges[0]) {
            side = 0;
        } else if (edge == entry->edges[1]) {
            side = 1;
        } else if (edge == entry->edges[2]) {
            side = 2;
        }

        /* the vertex that is not on the edge we came over */
        nextEdge = entry->edges[(side + 1) % 3];
        vert = (nextEdge->tri1 == entry) ? nextEdge->vert2 : nextEdge->vert1;
        end = &strip->strip[strip->stripLen];
        last = edge;
        edge = TriFindEdge(entry, end[-1], vert);
        if (!EdgeIsFree(edge, test)) {
            /* no way on over the next edge: turn to the third one with a vertex twice */
            if (entry->edges[0] != last && entry->edges[0] != edge) {
                other = entry->edges[0];
            } else if (entry->edges[1] != last && entry->edges[1] != edge) {
                other = entry->edges[1];
            } else if (entry->edges[2] != last && entry->edges[2] != edge) {
                other = entry->edges[2];
            }
            if (EdgeIsFree(other, test)) {
                if (!(strip->stripLen & 1)) {
                    strip->strip[strip->stripLen] = strip->strip[strip->stripLen - 2];
                    strip->stripLen++;
                    strip->strip[strip->stripLen] = vert;
                    strip->stripLen++;
                    edge = other;
                } else {
                    strip->strip[strip->stripLen] = vert;
                    strip->stripLen++;
                    edge = NULL;
                }
            } else {
                strip->strip[strip->stripLen] = vert;
                strip->stripLen++;
                edge = NULL;
            }
        } else {
            strip->strip[strip->stripLen] = vert;
            strip->stripLen++;
        }
    }
    return numTriangles;
}

/* all triangles into strips; longest: try the three sides of each first triangle and take the best */
// FUNCTION: 0x001EE830
static RwBool TriStripStripTris(const RpBuildMeshTriangle *triangles, RwUInt32 numTriangles, TriStripList *strips, RwBool longest)
{
    TriStripBinEntry **entries;
    TriStripListEntry *forward;
    TriStripListEntry *backward;
    TriStripListEntry *strip;
    TriStripEdge *edgeList = NULL;
    RwUInt32 numDone = 0;
    TriStripEdge *forwardEdge = NULL;
    TriStripEdge *backwardEdge = NULL;
    TriStripBinEntry *bins[4] = { NULL, NULL, NULL, NULL };
    RwFreeList *freeLists[2] = { NULL, NULL };
    RwUInt32 numBefore;
    RwUInt32 start;
    RwUInt32 best;
    RwUInt32 bestSide;
    RwUInt32 side;
    RwUInt32 bin;
    RwInt32 test;
    RwUInt32 i;

    entries = TriStripBinEntryArrayCreate(numTriangles, freeLists, &edgeList, triangles);
    for (i = 0; i < numTriangles; i++) {
        entries[i]->next = bins[entries[i]->numNeighbours];
        if (entries[i]->next != NULL) {
            entries[i]->next->prev = entries[i];
        }
        bins[entries[i]->numNeighbours] = entries[i];
        entries[i]->prev = NULL;
    }

    /* the strip from the first triangle on, and that from its other side */
    forward = (TriStripListEntry *)RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList), MESHTEMPHINT);
    forward->stripSize = numTriangles * 2 + 2;
    forward->stripLen = 0;
    forward->strip = (RxVertexIndex *)RwMalloc(forward->stripSize * sizeof(RwUInt32), MESHTEMPHINT);
    backward = (TriStripListEntry *)RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList), MESHTEMPHINT);
    backward->stripSize = numTriangles * 2 + 2;
    backward->stripLen = 0;
    backward->strip = (RxVertexIndex *)RwMalloc(backward->stripSize * sizeof(RwUInt32), MESHTEMPHINT);

    while (numDone < numTriangles) {
        best = 0;
        if (longest) {
            test = 0;
        } else {
            test = 3;
        }
        if (bins[0] != NULL) {
            /* a triangle alone */
            RwUInt32 tri = bins[0]->tri;

            strip = (TriStripListEntry *)RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList), MESHSTRIPHINT);
            strip->next = strips->head;
            strips->head = strip;
            strip->stripSize = 3;
            strip->stripLen = 3;
            strip->strip = (RxVertexIndex *)RwMalloc(3 * sizeof(RwUInt32), MESHSTRIPHINT);
            strip->strip[0] = triangles[tri].vertIndex[0];
            strip->strip[1] = triangles[tri].vertIndex[1];
            strip->strip[2] = triangles[tri].vertIndex[2];
            bins[0]->used = TRUE;
            bins[0]->tested = TRUE;
            bins[0] = bins[0]->next;
            if (bins[0] != NULL) {
                bins[0]->prev = NULL;
            }
            numDone++;
        } else {
            for (bin = 1; bins[bin] == NULL; bin++) {
            }

            /* begin so that the strip can go on to both sides */
            if (EdgeNumFree(bins[bin]->edges[2], used) >= 2 && EdgeNumFree(bins[bin]->edges[1], used) >= 2) {
                side = 1;
            } else if (EdgeNumFree(bins[bin]->edges[0], used) >= 2 && EdgeNumFree(bins[bin]->edges[2], used) >= 2) {
                side = 2;
            } else if (EdgeNumFree(bins[bin]->edges[1], used) >= 2 && EdgeNumFree(bins[bin]->edges[0], used) >= 2) {
                side = 0;
            } else if (EdgeNumFree(bins[bin]->edges[0], used) > EdgeNumFree(bins[bin]->edges[1], used)) {
                if (EdgeNumFree(bins[bin]->edges[0], used) > EdgeNumFree(bins[bin]->edges[2], used)) {
                    side = 2;
                } else {
                    side = 1;
                }
            } else {
                if (EdgeNumFree(bins[bin]->edges[1], used) > EdgeNumFree(bins[bin]->edges[2], used)) {
                    side = 0;
                } else {
                    side = 1;
                }
            }
            numBefore = numDone;
            start = side;
            bestSide = side;
            for (;;) {
                const RwUInt16 *vertIndex;
                RwBool goesBack;

                for (i = 0; i < numTriangles; i++) {
                    entries[i]->tested = entries[i]->used;
                }
                switch (test++) {
                case 0:
                    side = start % 3;
                    break;
                case 1:
                    side = (start + 1) % 3;
                    break;
                case 2:
                    side = (start + 2) % 3;
                    break;
                default:
                    side = bestSide;
                    break;
                }
                switch (side) {
                case 0:
                    forwardEdge = bins[bin]->edges[1];
                    backwardEdge = bins[bin]->edges[0];
                    break;
                case 1:
                    forwardEdge = bins[bin]->edges[2];
                    backwardEdge = bins[bin]->edges[1];
                    break;
                case 2:
                    forwardEdge = bins[bin]->edges[0];
                    backwardEdge = bins[bin]->edges[2];
                    break;
                }
                vertIndex = triangles[bins[bin]->tri].vertIndex;
                forward->strip[0] = vertIndex[side % 3];
                forward->strip[1] = vertIndex[(side + 1) % 3];
                forward->strip[2] = vertIndex[(side + 2) % 3];
                forward->stripLen = 3;
                TriStripMarkTriUsed(bins[bin], bins, test);
                numDone = numBefore;
                numDone++;
                numDone += TriStripFollow(forward, forwardEdge, bins, test);
                if (test < FINALTRY) {
                    goesBack = EdgeNumFree(backwardEdge, tested) > 0;
                } else {
                    goesBack = EdgeNumFree(backwardEdge, used) > 0;
                }
                if (goesBack) {
                    backward->strip[0] = forward->strip[1];
                    backward->strip[1] = forward->strip[0];
                    backward->stripLen = 2;
                    numDone += TriStripFollow(backward, backwardEdge, bins, test);
                    if (backward->stripLen & 1) {
                        backward->strip[backward->stripLen] = backward->strip[backward->stripLen - 2];
                        backward->stripLen++;
                    }
                    if (numDone > best) {
                        best = numDone;
                        bestSide = side;
                    }
                    if (test >= FINALTRY) {
                        /* the backward strip from its end, then the forward one */
                        strip = (TriStripListEntry *)RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList), MESHSTRIPHINT);
                        strip->next = strips->head;
                        strips->head = strip;
                        strip->stripSize = forward->stripLen + backward->stripLen - 2;
                        strip->stripLen = 0;
                        strip->strip = (RxVertexIndex *)RwMalloc(strip->stripSize * sizeof(RwUInt32), MESHSTRIPHINT);
                        while (backward->stripLen > 2) {
                            strip->strip[strip->stripLen] = backward->strip[backward->stripLen - 1];
                            strip->stripLen++;
                            backward->stripLen--;
                        }
                        memcpy(&strip->strip[strip->stripLen], forward->strip, forward->stripLen * sizeof(RwUInt32));
                        strip->stripLen = strip->stripSize;
                        break;
                    }
                } else {
                    if (numDone > best) {
                        best = numDone;
                        bestSide = side;
                    }
                    if (test >= FINALTRY) {
                        strip = (TriStripListEntry *)RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList), MESHSTRIPHINT);
                        strip->next = strips->head;
                        strips->head = strip;
                        strip->stripSize = forward->stripLen;
                        strip->stripLen = forward->stripLen;
                        strip->strip = (RxVertexIndex *)RwMalloc(forward->stripLen * sizeof(RwUInt32), MESHSTRIPHINT);
                        memcpy(strip->strip, forward->strip, forward->stripLen * sizeof(RwUInt32));
                        break;
                    }
                }
            }
        }
    }

    RwFree(backward->strip);
    backward->strip = NULL;
    RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), backward);
    RwFree(forward->strip);
    forward->strip = NULL;
    RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), forward);
    TriStripBinEntryArrayDestroy(numTriangles, freeLists, edgeList, entries);
    return TRUE;
}

/* one strip out of all: one after the other, those first that begin with the last vertex or the one before it; the others are joined
 * with vertices that are there twice. maintainWinding: a strip begins at an even place, so that its triangles keep their front */
// FUNCTION: 0x001EF060
static RwBool TriStripJoin(TriStripList *strips, RwBool maintainWinding)
{
    TriStripListEntry *joined;
    TriStripListEntry *strip;
    TriStripListEntry *rest;
    RwUInt32 i;

    if (strips->head == NULL) {
        return FALSE;
    }
    joined = (TriStripListEntry *)RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList), MESHSTRIPHINT);
    joined->stripLen = 0;
    joined->stripSize = 0;
    for (strip = strips->head; strip != NULL; strip = strip->next) {
        joined->stripSize += strip->stripLen + 6;
    }
    joined->strip = (RxVertexIndex *)RwMalloc(joined->stripSize * sizeof(RwUInt32), MESHSTRIPHINT);

    strip = strips->head;
    for (i = 0; i < strip->stripLen; i++) {
        joined->strip[joined->stripLen] = strip->strip[i];
        joined->stripLen++;
    }
    RwFree(strip->strip);
    strip->strip = NULL;
    rest = strip->next;
    RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), strip);

    while (rest != NULL) {
        for (strip = rest; strip != NULL; strip = strip->next) {
            if (joined->strip[joined->stripLen - 1] == strip->strip[0]) {
                if ((joined->stripLen & 1) && maintainWinding) {
                    joined->strip[joined->stripLen] = strip->strip[0];
                    joined->stripLen++;
                }
                break;
            }
        }
        if (strip == NULL) {
            for (strip = rest; strip != NULL; strip = strip->next) {
                if (joined->strip[joined->stripLen - 2] == strip->strip[0]) {
                    if (!(joined->stripLen & 1) && maintainWinding) {
                        joined->strip[joined->stripLen] = strip->strip[0];
                        joined->strip[joined->stripLen + 1] = strip->strip[0];
                        joined->stripLen += 2;
                    } else {
                        joined->strip[joined->stripLen] = strip->strip[0];
                        joined->stripLen++;
                    }
                    break;
                }
            }
        }
        if (strip == NULL) {
            strip = rest;
            if ((joined->stripLen & 1) && maintainWinding) {
                joined->strip[joined->stripLen] = joined->strip[joined->stripLen - 1];
                joined->strip[joined->stripLen + 1] = rest->strip[0];
                joined->strip[joined->stripLen + 2] = rest->strip[0];
                joined->stripLen += 3;
            } else {
                joined->strip[joined->stripLen] = joined->strip[joined->stripLen - 1];
                joined->strip[joined->stripLen + 1] = rest->strip[0];
                joined->stripLen += 2;
            }
        }
        for (i = 0; i < strip->stripLen; i++) {
            joined->strip[joined->stripLen] = strip->strip[i];
            joined->stripLen++;
        }
        RwFree(strip->strip);
        strip->strip = NULL;
        if (rest == strip) {
            rest = rest->next;
            RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), strip);
        } else {
            TriStripListEntry *prev = rest;

            while (prev->next != strip) {
                prev = prev->next;
            }
            prev->next = strip->next;
            RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), strip);
        }
    }
    strips->head = joined;
    joined->next = NULL;
    return TRUE;
}

/* ---- the meshes --------------------------------------------------------------------------------------------------- */

/* one mesh for each material: sorts the triangles by material, makes strips of each group and joins them, and copies all meshes
 * into one block */
// FUNCTION: 0x001EF2D0
static RpMeshHeader *TriStripMeshGenerate(RpBuildMesh *mesh, RwBool longest, RwBool maintainWinding)
{
    RpMeshHeader *header;
    RpMesh *result;
    RxVertexIndex *indices;
    RpBuildMeshTriangle **sorted;
    RpBuildMeshTriangle **source;
    RpMesh **output;
    RpMesh *runs;                   /* the triangles of one material each; numIndices is first where they begin, then their number */
    RpMesh *run;
    RwUInt32 numMaterials;
    RwUInt32 numRuns;
    RwUInt32 group;
    RwUInt32 numIndices;
    RwUInt32 size;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt16 numMeshes = 0;
    TriStripList strips;

    sorted = (RpBuildMeshTriangle **)RwMalloc(mesh->numTriangles * sizeof(RpBuildMeshTriangle *), MESHTEMPHINT);
    if (sorted == NULL) {
        return NULL;
    }
    for (i = 0; i < mesh->numTriangles; i++) {
        sorted[i] = &mesh->meshTriangles[i];
    }
    qsort(sorted, mesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

    numMaterials = 1;
    if (mesh->numTriangles >= 2) {
        RpMaterial *material = sorted[0]->material;

        for (i = 1; i < mesh->numTriangles; i++) {
            if (sorted[i]->material != material) {
                material = sorted[i]->material;
                numMaterials++;
            }
        }
    }
    output = (RpMesh **)RwMalloc(numMaterials * sizeof(RpMesh *), rwMEMHINTFLAG_RESIZABLE | MESHTEMPHINT);
    runs = (RpMesh *)RwMalloc(numMaterials * sizeof(RpMesh), MESHTEMPHINT);
    numRuns = 1;
    runs[0].material = sorted[0]->material;
    runs[0].numIndices = 0;
    runs[0].indices = NULL;
    if (mesh->numTriangles >= 2) {
        for (i = 0; i < mesh->numTriangles - 1; i++) {
            if (sorted[i]->material != sorted[i + 1]->material) {
                runs[numRuns].material = sorted[i + 1]->material;
                runs[numRuns].numIndices = i + 1;
                runs[numRuns].indices = NULL;
                runs[numRuns - 1].numIndices = i + 1 - runs[numRuns - 1].numIndices;
                numRuns++;
            }
        }
    }
    runs[numRuns - 1].numIndices = mesh->numTriangles - runs[numRuns - 1].numIndices;

    RPMESHGLOBAL(triStripListEntryFreeList) =
        RwFreeListCreate(sizeof(TriStripListEntry), mesh->numTriangles / 10 + 5, 4, MESHTEMPHINT);
    source = sorted;
    strips.head = NULL;
    run = runs;
    for (group = 0; group < numRuns; group++, run++) {
        RpBuildMeshTriangle *triangles;
        TriStripListEntry *strip;

        triangles = (RpBuildMeshTriangle *)RwMalloc(run->numIndices * sizeof(RpBuildMeshTriangle), MESHTEMPHINT);
        for (j = 0; j < run->numIndices; j++) {
            triangles[j] = **source;
            source++;
        }
        TriStripStripTris(triangles, run->numIndices, &strips, longest);
        TriStripJoin(&strips, maintainWinding);
        for (strip = strips.head; strip != NULL; strip = strip->next) {
            RwUInt32 entrySize = strip->stripLen * sizeof(RxVertexIndex) + sizeof(RpMesh);
            RpMesh *entry = (RpMesh *)RwMalloc(entrySize, MESHTEMPHINT);
            RxVertexIndex *entryIndices = (RxVertexIndex *)(entry + 1);

            entry->material = run->material;
            entry->numIndices = strip->stripLen;
            entry->indices = entryIndices;
            for (i = 0; i < entry->numIndices; i++) {
                entry->indices[i] = strip->strip[i];
            }
            output[numMeshes++] = entry;
        }
        while (strips.head != NULL) {
            strip = strips.head;
            strips.head = strip->next;
            RwFree(strip->strip);
            strip->strip = NULL;
            RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), strip);
        }
        RwFree(triangles);
    }
    RwFreeListDestroy(RPMESHGLOBAL(triStripListEntryFreeList));
    RPMESHGLOBAL(triStripListEntryFreeList) = NULL;

    /* one block: the header, the meshes, their indices */
    size = sizeof(RpMeshHeader);
    numIndices = 0;
    for (i = 0; i < numMeshes; i++) {
        size += output[i]->numIndices * sizeof(RxVertexIndex) + sizeof(RpMesh);
        numIndices += output[i]->numIndices;
    }
    header = _rpMeshHeaderCreate(size);
    header->flags = rpMESHHEADERTRISTRIP;
    header->numMeshes = numMeshes;
    header->serialNum = RPMESHGLOBAL(nextSerialNum);
    header->totalIndicesInMesh = numIndices;
    header->firstMeshOffset = 0;
    RPMESHGLOBAL(nextSerialNum)++;
    result = (RpMesh *)(header + 1);
    indices = (RxVertexIndex *)(result + numMeshes);
    for (i = 0; i < numMeshes; i++) {
        result->indices = indices;
        result->numIndices = output[i]->numIndices;
        result->material = output[i]->material;
        memcpy(indices, output[i]->indices, output[i]->numIndices * sizeof(RxVertexIndex));
        indices += result->numIndices;
        result++;
        RwFree(output[i]);
        output[i] = NULL;
    }
    RwFree(sorted);
    RwFree(output);
    RwFree(runs);
    return header;
}

// FUNCTION: 0x001EF710
static RpMeshHeader *RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh *mesh, void *data)
{
    return TriStripMeshGenerate(mesh, FALSE, TRUE);
}

// GLOBAL: 0x003C0E30
static RpMeshopStatic MeshopStatic = { { 0 }, RpBuildMeshGenerateDefaultTriStrip, NULL };
