/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/bavector.c: lengths of vectors, and vectors times matrices.
 *
 * The transformations are written from the disassembly.
 *
 * Square roots are SSE instructions, so the tables of 3.7 are gone. The module's globals hold the four transformations the
 * platform could replace; the public functions for one point and for lists of vectors do not go through them any more.
 */
#include "renderware/rwmath.h"
#include "renderware/rwmodule.h"

// GLOBAL: 0x0036C600
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/bavector.c#1 $";

typedef RwV3d *(*rwVectorMultFn)(RwV3d *out, const RwV3d *in, const RwMatrix *matrix);
typedef RwV3d *(*rwVectorsMultFn)(RwV3d *out, const RwV3d *in, RwInt32 num, const RwMatrix *matrix);

/* the part of the engine block the module asks for is 0x18 bytes; the first two members are not used by this file */
typedef struct rwVectorGlobals {
    void           *unused[2];      /* +0x00, 3.7: the tables for square roots */
    rwVectorMultFn  multPoint;      /* +0x08 */
    rwVectorsMultFn multPoints;     /* +0x0C */
    rwVectorMultFn  multVector;     /* +0x10 */
    rwVectorsMultFn multVectors;    /* +0x14 */
} rwVectorGlobals;                  /* 0x18 */

// GLOBAL: 0x0041AAD0
static RwModuleInfo vectorModule;

#define RWVECTORGLOBAL(variable) (RWPLUGINOFFSET(rwVectorGlobals, RwEngineInstance, vectorModule.globalsOffset)->variable)

/* z first: that decides which registers y and z get */
#define VectorLengthSq(v) ((v)->z * (v)->z + ((v)->x * (v)->x + (v)->y * (v)->y))

/* one local for the three coordinates in turn: with one each the compiler reads them all at the start */
#define VectorMultPointMacro(out, in, matrix)                       \
    do {                                                            \
        RwV3d  _sum;                                                \
        RwReal _scale, _x, _y, _z;                                  \
                                                                    \
        _scale = (in)->x;                                           \
        RwV3dScaleMacro(&_sum, &(matrix)->right, _scale);           \
        _scale = (in)->y;                                           \
        RwV3dIncrementScaledMacro(&_sum, &(matrix)->up, _scale);    \
        _scale = (in)->z;                                           \
        _x = (matrix)->at.x * _scale + _sum.x;                      \
        _y = (matrix)->at.y * _scale + _sum.y;                      \
        _z = (matrix)->at.z * _scale + _sum.z;                      \
        (out)->x = _x + (matrix)->pos.x;                            \
        (out)->y = _y + (matrix)->pos.y;                            \
        (out)->z = _z + (matrix)->pos.z;                            \
    } while (0)

#define VectorMultVectorMacro(out, in, matrix)                      \
    do {                                                            \
        RwV3d  _sum;                                                \
        RwReal _scale;                                              \
                                                                    \
        _scale = (in)->x;                                           \
        RwV3dScaleMacro(&_sum, &(matrix)->right, _scale);           \
        _scale = (in)->y;                                           \
        RwV3dIncrementScaledMacro(&_sum, &(matrix)->up, _scale);    \
        _scale = (in)->z;                                           \
        (out)->x = (matrix)->at.x * _scale + _sum.x;                \
        (out)->y = (matrix)->at.y * _scale + _sum.y;                \
        (out)->z = (matrix)->at.z * _scale + _sum.z;                \
    } while (0)

/* the steps of the loops below; as functions with the scale by value, which gives other code than the macros above */
static __inline void VectorScale(RwV3d *out, const RwV3d *in, RwReal scale)
{
    out->x = in->x * scale;
    out->y = in->y * scale;
    out->z = in->z * scale;
}

static __inline void VectorIncrementScaled(RwV3d *out, const RwV3d *in, RwReal scale)
{
    out->x += in->x * scale;
    out->y += in->y * scale;
    out->z += in->z * scale;
}

static __inline void VectorLastPoint(RwV3d *out, const RwV3d *at, RwReal scale, const RwV3d *sum, const RwV3d *pos)
{
    RwReal x = at->x * scale + sum->x;
    RwReal y = at->y * scale + sum->y;
    RwReal z = at->z * scale + sum->z;

    out->x = x + pos->x;
    out->y = y + pos->y;
    out->z = z + pos->z;
}

static __inline void VectorLastVector(RwV3d *out, const RwV3d *at, RwReal scale, const RwV3d *sum)
{
    out->x = at->x * scale + sum->x;
    out->y = at->y * scale + sum->y;
    out->z = at->z * scale + sum->z;
}

static __inline void MultPoint(RwV3d *out, const RwV3d *in, const RwMatrix *matrix)
{
    RwV3d sum;

    VectorScale(&sum, &matrix->right, in->x);
    VectorIncrementScaled(&sum, &matrix->up, in->y);
    VectorLastPoint(out, &matrix->at, in->z, &sum, &matrix->pos);
}

static __inline void MultVector(RwV3d *out, const RwV3d *in, const RwMatrix *matrix)
{
    RwV3d sum;

    VectorScale(&sum, &matrix->right, in->x);
    VectorIncrementScaled(&sum, &matrix->up, in->y);
    VectorLastVector(out, &matrix->at, in->z, &sum);
}

// FUNCTION: 0x001DB2C0
// NONMATCHING: 9 rows, the loop's control: four points a turn and a loop for the rest are the same, the counter is prepared otherwise.
// `while (--numPoints >= 0)` gives the game's control, but then the sums take other registers (81 rows at best in 12,549 variants of brackets
// and orders, tools/rwbatch.py, rw2a)
static RwV3d *VectorMultPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints, const RwMatrix *matrix)
{
    RwV3d *result = pointsOut;

    while (numPoints-- >= 1) {
        MultPoint(pointsOut, pointsIn, matrix);
        pointsOut++;
        pointsIn++;
    }
    return result;
}

// FUNCTION: 0x001DB620
static RwV3d *VectorMultPoint(RwV3d *pointOut, const RwV3d *pointIn, const RwMatrix *matrix)
{
    VectorMultPointMacro(pointOut, pointIn, matrix);
    return pointOut;
}

// FUNCTION: 0x001DB6D0
// NONMATCHING: 22 rows, 736 bytes for 753: the loop's control as in VectorMultPoints, and products with other operand roles. 13 rows were
// reached in tools/rwbatch.py with `numVectors-- > 0` and brackets in the last sum only (rw2a)
static RwV3d *VectorMultVectors(RwV3d *vectorsOut, const RwV3d *vectorsIn, RwInt32 numVectors, const RwMatrix *matrix)
{
    RwV3d *result = vectorsOut;

    while (numVectors-- >= 1) {
        MultVector(vectorsOut, vectorsIn, matrix);
        vectorsOut++;
        vectorsIn++;
    }
    return result;
}

// FUNCTION: 0x001DB9D0
static RwV3d *VectorMultVector(RwV3d *vectorOut, const RwV3d *vectorIn, const RwMatrix *matrix)
{
    VectorMultVectorMacro(vectorOut, vectorIn, matrix);
    return vectorOut;
}

// FUNCTION: 0x001DBA70
RwReal RwV3dNormalize(RwV3d *out, const RwV3d *in)
{
    RwReal length = 0.0f;
    RwReal recip;

    rwSqrtInvSqrt(&length, &recip, VectorLengthSq(in));
    RwV3dScaleMacro(out, in, recip);
    if (length <= 0.0f) {
        RWERROR((E_RW_INVNORMALISE));
    }
    return length;
}

// FUNCTION: 0x001DBB70
RwReal RwV3dLength(const RwV3d *in)
{
    RwReal length = VectorLengthSq(in);

    rwSqrt(&length, length);
    return length;
}

// FUNCTION: 0x001DBBD0
RwV3d *RwV3dTransformPoint(RwV3d *pointOut, const RwV3d *pointIn, const RwMatrix *matrix)
{
    __asm {
        mov     eax, matrix
        movaps  xmm3, [eax]
        movaps  xmm4, [eax + 0x10]
        movaps  xmm5, [eax + 0x20]
        movaps  xmm6, [eax + 0x30]
        shufps  xmm3, xmm3, 0xa4
        mov     esi, pointIn
        shufps  xmm4, xmm4, 0xa4
        shufps  xmm5, xmm5, 0xa4
        shufps  xmm6, xmm6, 0xa4
        movss   xmm0, [esi]
        movss   xmm1, [esi + 4]
        movss   xmm2, [esi + 8]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        shufps  xmm2, xmm2, 0
        mulps   xmm0, xmm3
        mulps   xmm1, xmm4
        mulps   xmm2, xmm5
        addps   xmm0, xmm6
        addps   xmm2, xmm1
        addps   xmm2, xmm0
        mov     edi, pointOut
        movhlps xmm0, xmm2
        movlps  [edi], xmm2
        movss   [edi + 8], xmm0
    }
    return pointOut;
}

// FUNCTION: 0x001DBC40
RwV3d *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints, const RwMatrix *matrix)
{
    RWVECTORGLOBAL(multPoints)(pointsOut, pointsIn, numPoints, matrix);
    return pointsOut;
}

// FUNCTION: 0x001DBC70
void *_rwVectorClose(void *instance, RwInt32 offset, RwInt32 size)
{
    vectorModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001DBC80
void *_rwVectorOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    vectorModule.globalsOffset = offset;
    RWVECTORGLOBAL(multPoint) = VectorMultPoint;
    RWVECTORGLOBAL(multPoints) = VectorMultPoints;
    RWVECTORGLOBAL(multVector) = VectorMultVector;
    RWVECTORGLOBAL(multVectors) = VectorMultVectors;
    vectorModule.numInstances++;
    return instance;
}
