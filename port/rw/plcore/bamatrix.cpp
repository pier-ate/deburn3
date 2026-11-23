// PC port: RenderWare src/plcore/bamatrix.c -- matrix module: the matrix free list, the multiply routine the
// engine calls through its globals, and the tolerances RwMatrixUpdate / the orthonormal tests use.
#include "../rwport.h"

typedef void (*RwMatrixMultFn)(RwMatrix *dst, const RwMatrix *a, const RwMatrix *b);

struct RwMatrixGlobals {          // 0x18
    RwFreeList *matrixFreeList;   // +0x00
    RwUInt32 optimizations;       // +0x04 rwMATRIXOPTIMIZE_IDENTITY
    RwMatrixMultFn multMatrix;    // +0x08
    RwReal normalTolerance;       // +0x0C
    RwReal orthogonalTolerance;   // +0x10
    RwReal identityTolerance;     // +0x14
};
extern RwModuleInfo matrixModule;            // RW 0x0041AC04
extern RwFreeList s_matrixFreeListSpace;     // RW 0x0041AC0C
// RwMatrixSetFreeListCreateParams' values (.data): entries per block, blocks to preallocate
extern RwInt32 s_matrixFreeListBlockSize;    // RW 0x003C0B58
extern RwInt32 s_matrixFreeListPrealloc;     // RW 0x003C0B5C

static RwMatrixGlobals *Globals() { return RwEngineGlobal<RwMatrixGlobals>(matrixModule.globalsOffset); }

// RW 0x001DFF10: dst = a * b (row vectors: right / up / at / pos of a transformed by b)
static void MatrixMultiply(RwMatrix *dst, const RwMatrix *a, const RwMatrix *b)
{
    const RwV3d *rows[4] = {&a->right, &a->up, &a->at, &a->pos};
    RwV3d *out[4] = {&dst->right, &dst->up, &dst->at, &dst->pos};
    for (int i = 0; i < 4; i++) {
        RwReal x = rows[i]->x, y = rows[i]->y, z = rows[i]->z;
        RwV3d r;
        r.x = x * b->right.x + y * b->up.x + z * b->at.x;
        r.y = x * b->right.y + y * b->up.y + z * b->at.y;
        r.z = x * b->right.z + y * b->up.z + z * b->at.z;
        if (i == 3) {
            r.x += b->pos.x;
            r.y += b->pos.y;
            r.z += b->pos.z;
        }
        *out[i] = r;
    }
    // (flags are the caller's business: RwMatrixMultiply sets them)
}

// RW 0x001E0650 _rwMatrixMultiply: dst = a * b, flags = a's & b's (the frame hierarchy's LTM update)
extern "C" RwMatrix *_rwMatrixMultiply(RwMatrix *dst, const RwMatrix *a, const RwMatrix *b)
{
    RwUInt32 flags = a->flags & b->flags;
    MatrixMultiply(dst, a, b);
    dst->flags = flags;
    return dst;
}

// RW 0x001E0860 _rwMatrixOpen
void *_rwMatrixOpen(void *instance, RwInt32 offset, RwInt32)
{
    matrixModule.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(sizeof(RwMatrix), s_matrixFreeListBlockSize, 16,
                                                         s_matrixFreeListPrealloc, &s_matrixFreeListSpace,
                                                         rwMEMHINTDUR_GLOBAL | 0x40D);
    RwMatrixGlobals *g = Globals();
    g->matrixFreeList = fl;
    if (!fl)
        return 0;
    g->optimizations = 0x20000;
    g->multMatrix = MatrixMultiply;
    g->normalTolerance = 0.01f;
    g->orthogonalTolerance = 0.01f;
    g->identityTolerance = 0.01f;
    matrixModule.numInstances++;
    return instance;
}

// RW 0x001E0640 RwMatrixUpdate: the matrix was changed by hand -- no longer known orthonormal / identity
extern "C" RwMatrix *RwMatrixUpdate(RwMatrix *matrix)
{
    matrix->flags &= ~(RwUInt32)0x00020003;   // rwMATRIXTYPEMASK | rwMATRIXINTERNALIDENTITY
    return matrix;
}

// RW 0x001E04A0 _rwMatrixClose
void *_rwMatrixClose(void *instance, RwInt32, RwInt32)
{
    RwMatrixGlobals *g = Globals();
    if (g->matrixFreeList) {
        RwFreeListDestroy(g->matrixFreeList);
        g->matrixFreeList = 0;
    }
    matrixModule.numInstances--;
    return instance;
}
