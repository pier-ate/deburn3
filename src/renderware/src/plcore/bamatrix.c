/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/bamatrix.c: products and inverses of matrices, and how far a matrix is
 * from being orthonormal.
 */
#include "renderware/rwmath.h"
#include "renderware/rwmodule.h"

// GLOBAL: 0x0036C958
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/bamatrix.c#1 $";

typedef void (*rwMatrixMultFn)(RwMatrix *dstMat, const RwMatrix *matA, const RwMatrix *matB);

typedef struct rwMatrixGlobals {
    RwFreeList       *matrixFreeList;       /* +0x00 */
    RwUInt32          matrixOptimizations;  /* +0x04, which flags of a matrix are believed */
    rwMatrixMultFn    multMatrix;           /* +0x08, nothing calls it any more: _rwMatrixMultiply is used directly */
    RwMatrixTolerance matrixTolerance;      /* +0x0C */
} rwMatrixGlobals;                          /* 0x18 */

// GLOBAL: 0x003C0B58
static RwInt32 matrixFreeListBlockSize = 256;
// GLOBAL: 0x003C0B5C
static RwInt32 matrixFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041AC04
static RwModuleInfo matrixModule = {0};
// GLOBAL: 0x0041AC0C
static RwFreeList matrixFreeListStorage = {0};

#define RWMATRIXGLOBAL(variable) (RWPLUGINOFFSET(rwMatrixGlobals, RwEngineInstance, matrixModule.globalsOffset)->variable)

/* the sum starts with z: the compiler makes other code of the usual order */
#define MatrixVectorDot(a, b) ((a)->z * (b)->z + ((a)->x * (b)->x + (a)->y * (b)->y))

/* all brackets count: without them the compiler makes the products and sums in another order */
// FUNCTION: 0x001DFF10
static void MatrixMultiply(RwMatrix *dstMat, const RwMatrix *matA, const RwMatrix *matB)
{
    dstMat->right.x = ((matA->right.x * matB->right.x) + (matA->right.y * matB->up.x) + (matA->right.z * matB->at.x));
    dstMat->right.y = ((matA->right.x * matB->right.y) + (matA->right.y * matB->up.y) + (matA->right.z * matB->at.y));
    dstMat->right.z = ((matA->right.x * matB->right.z) + (matA->right.y * matB->up.z) + (matA->right.z * matB->at.z));
    dstMat->up.x = ((matA->up.x * matB->right.x) + (matA->up.y * matB->up.x) + (matA->up.z * matB->at.x));
    dstMat->up.y = ((matA->up.x * matB->right.y) + (matA->up.y * matB->up.y) + (matA->up.z * matB->at.y));
    dstMat->up.z = ((matA->up.x * matB->right.z) + (matA->up.y * matB->up.z) + (matA->up.z * matB->at.z));
    dstMat->at.x = ((matA->at.x * matB->right.x) + (matA->at.y * matB->up.x) + (matA->at.z * matB->at.x));
    dstMat->at.y = ((matA->at.x * matB->right.y) + (matA->at.y * matB->up.y) + (matA->at.z * matB->at.y));
    dstMat->at.z = ((matA->at.x * matB->right.z) + (matA->at.y * matB->up.z) + (matA->at.z * matB->at.z));
    dstMat->pos.x = (matA->pos.x * matB->right.x) + (matA->pos.y * matB->up.x) + (matA->pos.z * matB->at.x) + matB->pos.x;
    dstMat->pos.y = (matA->pos.x * matB->right.y) + (matA->pos.y * matB->up.y) + (matA->pos.z * matB->at.y) + matB->pos.y;
    dstMat->pos.z = (matA->pos.x * matB->right.z) + (matA->pos.y * matB->up.z) + (matA->pos.z * matB->at.z) + matB->pos.z;
}

/*
 * the cofactors through the determinant; a determinant of zero counts as one. The brackets are the best of about 80,000 spellings of
 * factors, sums and brackets in seven searches with tools/rwbatch.py (rw2a); some of the spellings were in more than one search.
 */
// FUNCTION: 0x001E0130
// NONMATCHING: 5 rows, 561 bytes for 560: two products with right.y (by up.x, and by recip) take their factors in the other order. Exchanging
// the factors in the source changes nothing
static RwMatrix *MatrixInvertGeneric(RwMatrix *matrixOut, const RwMatrix *matrixIn)
{
    RwSplitBits determinant;
    RwReal      recip;

    matrixOut->right.x = (matrixIn->up.y * matrixIn->at.z - (matrixIn->at.y * matrixIn->up.z));
    matrixOut->right.y = -((matrixIn->right.y * matrixIn->at.z - (matrixIn->at.y * matrixIn->right.z)));
    matrixOut->right.z = (matrixIn->right.y * matrixIn->up.z - (matrixIn->up.y * matrixIn->right.z));
    determinant.nReal = (matrixOut->right.x * matrixIn->right.x) + matrixOut->right.y * matrixIn->up.x +
                        (matrixOut->right.z * matrixIn->at.x);
    recip = 1.0f;
    if (determinant.nInt != 0) {
        recip = 1.0f / determinant.nReal;
    }
    matrixOut->right.x *= recip;
    matrixOut->right.y *= recip;
    matrixOut->right.z *= recip;
    matrixOut->up.x = -((((matrixIn->up.x * matrixIn->at.z) - (matrixIn->at.x * matrixIn->up.z))) * recip);
    matrixOut->up.y = ((((matrixIn->right.x * matrixIn->at.z) - (matrixIn->at.x * matrixIn->right.z))) * recip);
    matrixOut->up.z = -((((matrixIn->right.x * matrixIn->up.z) - (matrixIn->up.x * matrixIn->right.z))) * recip);
    matrixOut->at.x = ((((matrixIn->up.x * matrixIn->at.y) - (matrixIn->at.x * matrixIn->up.y))) * recip);
    matrixOut->at.y = -((((matrixIn->right.x * matrixIn->at.y) - (matrixIn->at.x * matrixIn->right.y))) * recip);
    matrixOut->at.z = ((((matrixIn->right.x * matrixIn->up.y) - (matrixIn->up.x * matrixIn->right.y))) * recip);
    matrixOut->pos.x = -(matrixIn->pos.x * matrixOut->right.x + matrixIn->pos.y * matrixOut->up.x +
                         matrixIn->pos.z * matrixOut->at.x);
    matrixOut->pos.y = -((matrixIn->pos.x * matrixOut->right.y) + (matrixIn->pos.y * matrixOut->up.y) +
                         (matrixIn->pos.z * matrixOut->at.y));
    matrixOut->pos.z = -((matrixIn->pos.x * matrixOut->right.z) + matrixIn->pos.y * matrixOut->up.z +
                         (matrixIn->pos.z * matrixOut->at.z));
    matrixOut->flags = 0;
    return matrixOut;
}

/* sum of the squares of the products between two different axes */
// FUNCTION: 0x001E0360
RwReal _rwMatrixOrthogonalError(const RwMatrix *matrix)
{
    const RwV3d *right = &matrix->right;
    const RwV3d *up = &matrix->up;
    const RwV3d *at = &matrix->at;
    RwReal       dotX = MatrixVectorDot(up, at);
    RwReal       dotY = MatrixVectorDot(at, right);
    RwReal       dotZ = MatrixVectorDot(right, up);

    return dotZ * dotZ + (dotX * dotX + dotY * dotY);
}

/* the same for how much the squared lengths differ from 1 */
static __inline RwReal _rwMatrixNormalError(const RwMatrix *matrix)
{
    const RwV3d *right = &matrix->right;
    const RwV3d *up = &matrix->up;
    const RwV3d *at = &matrix->at;
    RwReal       errorX = MatrixVectorDot(right, right) - 1.0f;
    RwReal       errorY = MatrixVectorDot(up, up) - 1.0f;
    RwReal       errorZ = MatrixVectorDot(at, at) - 1.0f;

    return errorZ * errorZ + (errorX * errorX + errorY * errorY);
}

/* sum of the squares of all differences from the identity (the brackets around the differences move an instruction) */
// FUNCTION: 0x001E03C0
RwReal _rwMatrixIdentityError(const RwMatrix *matrix)
{
    const RwV3d *right = &matrix->right;
    const RwV3d *up = &matrix->up;
    const RwV3d *at = &matrix->at;
    const RwV3d *pos = &matrix->pos;
    RwReal       rightX = (right->x - 1.0f);
    RwReal       upY = (up->y - 1.0f);
    RwReal       atZ = (at->z - 1.0f);

    return (rightX * rightX + right->y * right->y + right->z * right->z) + (up->x * up->x + upY * upY + up->z * up->z) +
           (at->x * at->x + at->y * at->y + atZ * atZ) + RwV3dDotProductMacro(pos, pos);
}

// FUNCTION: 0x001E04A0
void *_rwMatrixClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWMATRIXGLOBAL(matrixFreeList)) {
        RwFreeListDestroy(RWMATRIXGLOBAL(matrixFreeList));
        RWMATRIXGLOBAL(matrixFreeList) = NULL;
    }
    matrixModule.numInstances--;
    return instance;
}

/* sets the flags that are true within the tolerance (NULL: the engine's own) */
// FUNCTION: 0x001E04E0
RwMatrix *RwMatrixOptimize(RwMatrix *matrix, const RwMatrixTolerance *tolerance)
{
    RwBool   isNormal, isOrthogonal, isIdentity;
    RwUInt32 flags;

    if (!tolerance) {
        tolerance = &RWMATRIXGLOBAL(matrixTolerance);
    }
    isNormal = tolerance->Normal >= _rwMatrixNormalError(matrix);
    isOrthogonal = tolerance->Orthogonal >= _rwMatrixOrthogonalError(matrix);
    isIdentity = isNormal && isOrthogonal && tolerance->Identity >= _rwMatrixIdentityError(matrix);
    flags = rwMatrixGetFlags(matrix);
    if (isNormal) {
        flags |= rwMATRIXTYPENORMAL;
    } else {
        flags &= ~rwMATRIXTYPENORMAL;
    }
    if (isOrthogonal) {
        flags |= rwMATRIXTYPEORTHOGONAL;
    } else {
        flags &= ~rwMATRIXTYPEORTHOGONAL;
    }
    if (isIdentity) {
        flags |= rwMATRIXINTERNALIDENTITY;
    } else {
        flags &= ~rwMATRIXINTERNALIDENTITY;
    }
    rwMatrixSetFlags(matrix, flags);
    return matrix;
}

// FUNCTION: 0x001E0640
RwMatrix *RwMatrixUpdate(RwMatrix *matrix)
{
    matrix->flags &= ~(rwMATRIXTYPEMASK | rwMATRIXINTERNALIDENTITY);
    return matrix;
}

/*
 * dstMat = matA * matB, both on 16 byte borders. Written by hand in the original too: matA is turned into its columns (XMM4, XMM3, XMM1),
 * each column of the result is a sum of those times one column of matB, and the result is turned back on the way out.
 */
// FUNCTION: 0x001E0650
RwMatrix *_rwMatrixMultiply(RwMatrix *dstMat, const RwMatrix *matA, const RwMatrix *matB)
{
    __asm {
        mov      ecx, matB
        mov      ebx, matA
        mov      eax, dstMat

        movaps   xmm0, [ebx]
        movaps   xmm2, [ebx + 0x10]
        movaps   xmm3, [ebx + 0x20]
        movaps   xmm5, [ebx + 0x30]
        movaps   xmm1, xmm0
        movaps   xmm4, xmm3
        unpcklps xmm0, xmm2
        unpckhps xmm1, xmm2
        unpcklps xmm3, xmm5
        unpckhps xmm4, xmm5
        movlhps  xmm1, xmm4
        movaps   xmm4, xmm0
        movlhps  xmm4, xmm3
        movhlps  xmm3, xmm0

        movaps   xmm0, [ecx]
        shufps   xmm0, xmm0, 0x00
        mulps    xmm0, xmm4
        movaps   xmm2, [ecx + 0x10]
        shufps   xmm2, xmm2, 0x00
        mulps    xmm2, xmm3
        movaps   xmm5, [ecx + 0x20]
        shufps   xmm5, xmm5, 0x00
        mulps    xmm5, xmm1
        addps    xmm0, xmm2

        movaps   xmm2, [ecx]
        shufps   xmm2, xmm2, 0x55
        mulps    xmm2, xmm4
        addps    xmm0, xmm5
        movaps   xmm5, [ecx + 0x10]
        shufps   xmm5, xmm5, 0x55
        mulps    xmm5, xmm3
        movaps   xmm6, [ecx + 0x20]
        shufps   xmm6, xmm6, 0x55
        mulps    xmm6, xmm1
        addps    xmm2, xmm5

        movaps   xmm5, [ecx]
        shufps   xmm5, xmm5, 0xAA
        mulps    xmm5, xmm4
        addps    xmm2, xmm6
        movaps   xmm6, [ecx + 0x10]
        shufps   xmm6, xmm6, 0xAA
        mulps    xmm6, xmm3
        movaps   xmm7, [ecx + 0x20]
        shufps   xmm7, xmm7, 0xAA
        mulps    xmm7, xmm1

        mov      edx, [ebx + 0x0C]          /* the flags both have */
        addps    xmm5, xmm6
        and      edx, [ecx + 0x0C]
        movaps   xmm1, xmm0
        unpcklps xmm0, xmm2
        unpckhps xmm1, xmm2
        addps    xmm5, xmm7

        movlps   qword ptr [eax], xmm0
        movss    dword ptr [eax + 0x08], xmm5
        mov      [eax + 0x0C], edx
        shufps   xmm0, xmm5, 0x1E
        movaps   xmm2, [ecx + 0x30]
        movaps   [eax + 0x10], xmm0
        shufps   xmm2, xmm2, 0xA4
        movlps   qword ptr [eax + 0x20], xmm1
        movhps   qword ptr [eax + 0x28], xmm5
        shufps   xmm1, xmm5, 0x3E
        addps    xmm1, xmm2
        movaps   [eax + 0x30], xmm1
    }
    return dstMat;
}

/* the brackets in the three sums decide the order of the products, and so does the place of posOut behind the other nine elements */
// FUNCTION: 0x001E0740
RwMatrix *RwMatrixInvert(RwMatrix *matrixOut, const RwMatrix *matrixIn)
{
    RwUInt32 flags = rwMatrixGetFlags(matrixIn);

    if (flags & (RWMATRIXGLOBAL(matrixOptimizations) & rwMATRIXINTERNALIDENTITY)) {
        *matrixOut = *matrixIn;
    } else if ((flags & rwMATRIXTYPEMASK) == rwMATRIXTYPEORTHONORMAL) {
        matrixOut->right.x = matrixIn->right.x;
        matrixOut->right.y = matrixIn->up.x;
        matrixOut->right.z = matrixIn->at.x;
        matrixOut->up.x = matrixIn->right.y;
        matrixOut->up.y = matrixIn->up.y;
        matrixOut->up.z = matrixIn->at.y;
        matrixOut->at.x = matrixIn->right.z;
        matrixOut->at.y = matrixIn->up.z;
        matrixOut->at.z = matrixIn->at.z;
        {
            RwV3d *posOut = &matrixOut->pos;

            posOut->x = -((matrixIn->pos.x * matrixIn->right.x + matrixIn->pos.y * matrixIn->right.y) +
                          (matrixIn->pos.z * matrixIn->right.z));
            posOut->y = -(((matrixIn->pos.x * matrixIn->up.x) + (matrixIn->pos.y * matrixIn->up.y)) +
                          (matrixIn->pos.z * matrixIn->up.z));
            posOut->z = -((matrixIn->at.x * matrixIn->pos.x + (matrixIn->at.y * matrixIn->pos.y)) +
                          matrixIn->pos.z * matrixIn->at.z);
        }
        matrixOut->flags = rwMATRIXTYPEORTHONORMAL;
    } else {
        MatrixInvertGeneric(matrixOut, matrixIn);
    }
    return matrixOut;
}

static __inline RwBool RwEngineSetMatrixTolerances(const RwMatrixTolerance *tolerance)
{
    RWMATRIXGLOBAL(matrixTolerance) = *tolerance;
    return TRUE;
}

// FUNCTION: 0x001E0860
void *_rwMatrixOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    RwMatrixTolerance tolerance;

    matrixModule.globalsOffset = offset;
    RWMATRIXGLOBAL(matrixFreeList) = RwFreeListCreateAndPreallocateSpace(sizeof(RwMatrix), matrixFreeListBlockSize, 16,
                                                                         matrixFreeListPreallocBlocks, &matrixFreeListStorage,
                                                                         rwMEMHINTDUR_GLOBAL | rwID_MATRIX);
    if (!RWMATRIXGLOBAL(matrixFreeList)) {
        return NULL;
    }
    RWMATRIXGLOBAL(matrixOptimizations) = rwMATRIXINTERNALIDENTITY;
    RWMATRIXGLOBAL(multMatrix) = MatrixMultiply;
    tolerance.Normal = 0.01f;
    tolerance.Orthogonal = 0.01f;
    tolerance.Identity = 0.01f;
    RwEngineSetMatrixTolerances(&tolerance);
    matrixModule.numInstances++;
    return instance;
}
