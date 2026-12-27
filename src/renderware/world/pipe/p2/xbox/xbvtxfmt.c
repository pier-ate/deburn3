/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/xbvtxfmt.c: vertex formats. A geometry or a world chooses how its
 * vertices are packed; this file writes them that way and has a vertex shader (only a declaration) for every format in use.
 *
 * Written from the game's code; no source of this file is known. The names are descriptions.
 */
#include <math.h>

#include "renderware/rpxbox.h"
#include "renderware/rwmath.h"
#include "renderware/rwstream.h"

#define rwID_VERTEXFORMATPLUGIN 0x0511
#define rwID_WORLDPIPEMODULE    0x050D          /* (guess) the low half of the memory hint */

#define VERTEXSHADERTABLESTEP 128

/* a format and its vertex shader; the table is sorted by the format */
typedef struct RpXbVertexShaderEntry {
    RwUInt32 format;
    DWORD    shader;
} RpXbVertexShaderEntry;

// GLOBAL: 0x0036D790
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/xbvtxfmt.c#1 $";

// GLOBAL: 0x0041B390
static RwInt32 numEngineInstances = 0;
/* of the plugin data in a geometry and in a world */
// GLOBAL: 0x0041B394
static RwInt32 geometryFormatOffset = 0;
// GLOBAL: 0x0041B398
static RwInt32 worldFormatOffset = 0;
// GLOBAL: 0x0041B39C
static RpXbVertexShaderEntry *shaderTable = NULL;
// GLOBAL: 0x0041B3A0
static RwInt32 shaderTableSize = 0;
// GLOBAL: 0x0041B3A4
static RwInt32 numShaders = 0;
// GLOBAL: 0x0041B3A8
static RwBool shaderTableOpen = FALSE;

/* the bytes of one number, by RpXbVertexComponent; packed ones have one size for all three */
// GLOBAL: 0x0036D7DC
static const RwInt32 componentSizes[] = {0, 1, 2, 2, 4, 4};

/* the vertex shader input registers of the texture coordinates */
// GLOBAL: 0x0036D7F4
static const DWORD texCoordRegisters[rpXBMAXTEXCOORDS] = {9, 10, 11, 12};

/* the value of a signed byte of a packed normal */
#define NORMALTOREAL(value) ((RwReal)(value) * 0.0078125f)

#define PACKNORMAL(x, y, z) ((((((RwUInt32)(z)) << 11) | ((y) & 0x7FF)) << 11) | ((x) & 0x7FF))

// FUNCTION: 0x001F15C0
static void shaderTableCreate(void)
{
    if (!shaderTableOpen) {
        RwInt32 i;

        shaderTableSize = VERTEXSHADERTABLESTEP;
        shaderTable = (RpXbVertexShaderEntry *)RwMalloc(VERTEXSHADERTABLESTEP * sizeof(RpXbVertexShaderEntry),
                                                        rwMEMHINTDUR_GLOBAL | rwMEMHINTFLAG_RESIZABLE | rwID_WORLDPIPEMODULE);
        for (i = 0; i < shaderTableSize; i++) {
            shaderTable[i].shader = 0;
        }
        numShaders = 0;
        shaderTableOpen = TRUE;
    }
}

// FUNCTION: 0x001F1630
static void shaderTableDestroy(void)
{
    if (shaderTableOpen) {
        RwInt32 i;

        for (i = 0; i < numShaders; i++) {
            if (shaderTable[i].shader != 0) {
                D3DDevice_DeleteVertexShader(shaderTable[i].shader);
                shaderTable[i].shader = 0;
            }
        }
        RwFree(shaderTable);
        shaderTable = NULL;
        shaderTableSize = 0;
        numShaders = 0;
        shaderTableOpen = FALSE;
    }
}

// FUNCTION: 0x001F16A0
RwInt32 _rpXbVertexComponentSize(RwUInt32 component, RwInt32 number)
{
    if (component == rpXBCOMPONENTNORMPACKED) {
        return 4;
    }
    return componentSizes[component] * number;
}

#define ADDCOMPONENTSIZE(stride, component, number)                                                 \
    do {                                                                                            \
        if ((component) == rpXBCOMPONENTNORMPACKED) {                                               \
            (stride) += 4;                                                                          \
        } else {                                                                                    \
            (stride) += componentSizes[component] * (number);                                       \
        }                                                                                           \
    } while (0)

/* the bytes of a vertex */
// FUNCTION: 0x001F16C0
RwInt32 _rpXbVertexFormatGetStride(const RpXbVertexFormat *format)
{
    RwInt32 stride = 0;

    if (format->part.position != rpXBCOMPONENTNONE) {
        ADDCOMPONENTSIZE(stride, format->part.position, 3);
    }
    if (format->part.normal != rpXBCOMPONENTNONE) {
        ADDCOMPONENTSIZE(stride, format->part.normal, 3);
    }
    if (format->part.preLit) {
        stride += sizeof(D3DCOLOR);
    }
    if (format->part.tangents) {
        stride += 2 * sizeof(DWORD);
    }
    if (format->part.texCoords != 0) {
        RwInt32 i;

        for (i = 0; i < rpXBMAXTEXCOORDS; i++) {
            RwUInt32 component = RpXbVertexFormatTexCoord(format, (RwUInt8)i);

            if (component == rpXBCOMPONENTNONE) {
                break;
            }
            ADDCOMPONENTSIZE(stride, component, 2);
        }
    }
    return stride;
}

// FUNCTION: 0x001F1770
RwInt32 _rpXbInstanceV3d(RwUInt32 component, void *mem, const RwV3d *source, RwInt32 numVertices, RwInt32 stride)
{
    switch (component) {
        case rpXBCOMPONENTBYTE: {
            RwUInt8 *dest = (RwUInt8 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwUInt8)rwInt32FromReal(source->x * 255.0f);
                dest[1] = (RwUInt8)rwInt32FromReal(source->y * 255.0f);
                dest[2] = (RwUInt8)rwInt32FromReal(source->z * 255.0f);
                source++;
                dest += stride;
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwInt16)rwInt32FromReal(source->x);
                dest[1] = (RwInt16)rwInt32FromReal(source->y);
                dest[2] = (RwInt16)rwInt32FromReal(source->z);
                source++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwInt16)rwInt32FromReal(source->x * 32767.0f);
                dest[1] = (RwInt16)rwInt32FromReal(source->y * 32767.0f);
                dest[2] = (RwInt16)rwInt32FromReal(source->z * 32767.0f);
                source++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMPACKED: {
            RwUInt32 *dest = (RwUInt32 *)mem;

            while (numVertices > 0) {
                RwInt32 x = rwInt32FromReal(source->x * 1023.0f);
                RwInt32 y = rwInt32FromReal(source->y * 1023.0f);
                RwInt32 z = rwInt32FromReal(source->z * 511.0f);

                *dest = PACKNORMAL(x, y, z);
                source++;
                dest = (RwUInt32 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTFLOAT:
            if (stride == sizeof(RwV3d)) {
                /* nothing in between: eight bytes at a time, past the cache (assembly in the original, too: the frame pointer) */
                __asm {
                    mov     eax, numVertices
                    lea     eax, [eax + eax * 2]
                    mov     esi, source
                    mov     ecx, eax
                    mov     edi, mem
                    shr     ecx, 1
                copy:
                    movq    mm0, [esi]
                    movntq  [edi], mm0
                    add     esi, 8
                    add     edi, 8
                    dec     ecx
                    jnz     copy
                    and     eax, 1
                    jz      done
                    mov     eax, [esi]
                    mov     [edi], eax
                done:
                    emms
                }
            } else {
                RwUInt8 *dest = (RwUInt8 *)mem;

                while (numVertices > 0) {
                    *(RwV3d *)dest = *source;
                    source++;
                    dest += stride;
                    numVertices--;
                }
            }
            break;
    }
    return _rpXbVertexComponentSize(component, 3);
}

/* the same from the packed normals of a world sector */
// FUNCTION: 0x001F19F0
RwInt32 _rpXbInstanceVertexNormals(RwUInt32 component, void *mem, const RpVertexNormal *source, RwInt32 numVertices, RwInt32 stride)
{
    switch (component) {
        case rpXBCOMPONENTBYTE: {
            RwUInt8 *dest = (RwUInt8 *)mem;

            while (numVertices > 0) {
                RwV3d normal;

                normal.x = NORMALTOREAL(source->x);
                normal.y = NORMALTOREAL(source->y);
                normal.z = NORMALTOREAL(source->z);
                dest[0] = (RwUInt8)rwInt32FromReal(normal.x * 255.0f);
                dest[1] = (RwUInt8)rwInt32FromReal(normal.y * 255.0f);
                dest[2] = (RwUInt8)rwInt32FromReal(normal.z * 255.0f);
                source++;
                dest += stride;
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                RwV3d normal;

                normal.x = NORMALTOREAL(source->x);
                normal.y = NORMALTOREAL(source->y);
                normal.z = NORMALTOREAL(source->z);
                dest[0] = (RwInt16)rwInt32FromReal(normal.x);
                dest[1] = (RwInt16)rwInt32FromReal(normal.y);
                dest[2] = (RwInt16)rwInt32FromReal(normal.z);
                source++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                RwV3d normal;

                normal.x = NORMALTOREAL(source->x);
                normal.y = NORMALTOREAL(source->y);
                normal.z = NORMALTOREAL(source->z);
                dest[0] = (RwInt16)rwInt32FromReal(normal.x * 32767.0f);
                dest[1] = (RwInt16)rwInt32FromReal(normal.y * 32767.0f);
                dest[2] = (RwInt16)rwInt32FromReal(normal.z * 32767.0f);
                source++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMPACKED: {
            RwUInt32 *dest = (RwUInt32 *)mem;

            while (numVertices > 0) {
                RwV3d   normal;
                RwInt32 x, y, z;

                normal.x = NORMALTOREAL(source->x);
                normal.y = NORMALTOREAL(source->y);
                normal.z = NORMALTOREAL(source->z);
                x = rwInt32FromReal(normal.x * 1023.0f);
                y = rwInt32FromReal(normal.y * 1023.0f);
                z = rwInt32FromReal(normal.z * 511.0f);
                *dest = PACKNORMAL(x, y, z);
                source++;
                dest = (RwUInt32 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTFLOAT: {
            RwV3d  *dest = (RwV3d *)mem;
            RwInt32 i;

            for (i = 0; i < numVertices; i++) {
                dest->x = NORMALTOREAL(source->x);
                dest->y = NORMALTOREAL(source->y);
                dest->z = NORMALTOREAL(source->z);
                dest = (RwV3d *)((RwUInt8 *)dest + stride);
                source++;
            }
            break;
        }
    }
    return _rpXbVertexComponentSize(component, 3);
}

// FUNCTION: 0x001F1E00
RwInt32 _rpXbInstanceMorphedV3d(RwUInt32 component, void *mem, const RwV3d *start, const RwV3d *end, RwReal scale,
                                RwInt32 numVertices, RwInt32 stride)
{
    switch (component) {
        case rpXBCOMPONENTBYTE: {
            RwUInt8 *dest = (RwUInt8 *)mem;
            RwReal   startScale = (1.0f - scale) * 255.0f;
            RwReal   endScale = scale * 255.0f;

            while (numVertices > 0) {
                dest[0] = (RwUInt8)rwInt32FromReal((start->x * startScale) + end->x * endScale);
                dest[1] = (RwUInt8)rwInt32FromReal((start->y * startScale) + end->y * endScale);
                dest[2] = (RwUInt8)rwInt32FromReal((start->z * startScale) + end->z * endScale);
                start++;
                end++;
                dest += stride;
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwInt16)rwInt32FromReal((end->x - start->x) * scale + start->x);
                dest[1] = (RwInt16)rwInt32FromReal((end->y - start->y) * scale + start->y);
                dest[2] = (RwInt16)rwInt32FromReal((end->z - start->z) * scale + start->z);
                start++;
                end++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;
            RwReal   startScale = (1.0f - scale) * 32767.0f;
            RwReal   endScale = scale * 32767.0f;

            while (numVertices > 0) {
                dest[0] = (RwInt16)rwInt32FromReal((start->x * startScale) + end->x * endScale);
                dest[1] = (RwInt16)rwInt32FromReal((start->y * startScale) + end->y * endScale);
                dest[2] = (RwInt16)rwInt32FromReal((start->z * startScale) + end->z * endScale);
                start++;
                end++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMPACKED: {
            RwUInt32 *dest = (RwUInt32 *)mem;
            RwReal    startScale = (1.0f - scale) * 1023.0f;
            RwReal    endScale = scale * 1023.0f;
            RwReal    startScaleZ = (1.0f - scale) * 511.0f;
            RwReal    endScaleZ = scale * 511.0f;

            while (numVertices > 0) {
                RwInt32 x = rwInt32FromReal(start->x * startScale + end->x * endScale);
                RwInt32 y = rwInt32FromReal(start->y * startScale + end->y * endScale);
                RwInt32 z = rwInt32FromReal(start->z * startScaleZ + end->z * endScaleZ);

                *dest = PACKNORMAL(x, y, z);
                start++;
                end++;
                dest = (RwUInt32 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTFLOAT: {
            RwV3d  *dest = (RwV3d *)mem;
            RwInt32 i;

            for (i = 0; i < numVertices; i++) {
                dest->x = (end->x - start->x) * scale + start->x;
                dest->y = (end->y - start->y) * scale + start->y;
                dest->z = (end->z - start->z) * scale + start->z;
                dest = (RwV3d *)((RwUInt8 *)dest + stride);
                start++;
                end++;
            }
            break;
        }
    }
    return _rpXbVertexComponentSize(component, 3);
}

// FUNCTION: 0x001F2340
RwInt32 _rpXbInstanceTexCoords(RwUInt32 component, void *mem, const RwTexCoords *source, RwInt32 numVertices, RwInt32 stride)
{
    switch (component) {
        case rpXBCOMPONENTBYTE: {
            RwUInt8 *dest = (RwUInt8 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwUInt8)rwInt32FromReal(source->u * 255.0f);
                dest[1] = (RwUInt8)rwInt32FromReal(source->v * 255.0f);
                source++;
                dest += stride;
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwInt16)rwInt32FromReal(source->u);
                dest[1] = (RwInt16)rwInt32FromReal(source->v);
                source++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMSHORT: {
            RwInt16 *dest = (RwInt16 *)mem;

            while (numVertices > 0) {
                dest[0] = (RwInt16)rwInt32FromReal(source->u * 32767.0f);
                dest[1] = (RwInt16)rwInt32FromReal(source->v * 32767.0f);
                source++;
                dest = (RwInt16 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTNORMPACKED: {
            RwUInt32 *dest = (RwUInt32 *)mem;

            while (numVertices > 0) {
                RwInt32 u = rwInt32FromReal(source->u * 1023.0f);
                RwInt32 v = rwInt32FromReal(source->v * 1023.0f);

                *dest = ((v & 0x7FF) << 11) | (u & 0x7FF);
                source++;
                dest = (RwUInt32 *)((RwUInt8 *)dest + stride);
                numVertices--;
            }
            break;
        }

        case rpXBCOMPONENTFLOAT: {
            RwUInt8 *dest = (RwUInt8 *)mem;

            while (numVertices > 0) {
                *(RwTexCoords *)dest = *source;
                source++;
                dest += stride;
                numVertices--;
            }
            break;
        }
    }
    return _rpXbVertexComponentSize(component, 2);
}

// FUNCTION: 0x001F2540
RwBool _rpXbInstanceColors(void *mem, const RwRGBA *source, RwInt32 numVertices, RwInt32 stride)
{
    RwUInt8  alpha = 0xFF;
    RwUInt8 *dest = (RwUInt8 *)mem;
    RwInt32  i;

    for (i = 0; i < numVertices; i++) {
        const RwRGBA *rgba = &source[i];
        D3DCOLOR      color;

        color = (rgba->alpha << 8) | rgba->red;
        color = (color << 8) | rgba->green;
        color = (color << 8) | rgba->blue;
        *(D3DCOLOR *)dest = color;
        alpha &= source[i].alpha;           /* not rgba->alpha: one more `lea` */
        dest += stride;
    }
    return alpha != 0xFF;
}

/* rwInvSqrt with the comparison the other way round: another instruction sequence */
static __inline void invSqrt(RwReal *recip, RwReal in)
{
    __m128 x = _mm_set_ss(in);
    __m128 positive = _mm_cmpgt_ss(x, _mm_setzero_ps());

    _mm_store_ss(recip, _mm_and_ps(_mm_rsqrt_ss(x), positive));
}

#define NORMALIZE(v, recip)                                                                         \
    do {                                                                                            \
        const RwV3d *in = (v);                                                                      \
                                                                                                    \
        invSqrt(&(recip), RwV3dDotProductMacro(in, in));                                            \
        RwV3dScaleMacro(v, in, recip);                                                              \
    } while (0)

/* RwV3dCrossProductMacro with the brackets of the last line around the difference: another order of the loads */
#define CROSSPRODUCT(o, a, b)                                                                       \
    do {                                                                                            \
        (o)->x = (((a)->y) * ((b)->z)) - (((a)->z) * ((b)->y));                                     \
        (o)->y = (((a)->z) * ((b)->x)) - (((a)->x) * ((b)->z));                                     \
        (o)->z = (((a)->x * (b)->y) - ((a)->y * (b)->x));                                           \
    } while (0)

/*
 * Adds a triangle's part to the tangents of its corners: the direction in which u grows along one axis. The edges are vectors of a
 * coordinate, u and v; the normal of their plane has the two derivatives in it.
 */
#define TANGENTADD(axis, epsilonTest)                                                                  \
    do {                                                                                            \
        RwV3dCrossProductMacro(&normalOfPlane, &edge1, &edge2);                                     \
        if (epsilonTest) {                                                                          \
            RwReal recip = 1.0f / normalOfPlane.x;                                                  \
            RwReal part = (recip * normalOfPlane.y);                                                \
            RwV3d *tangent;                                                                         \
                                                                                                    \
            tangent = &tangents[index0];                                                            \
            tangent->axis -= part;                                                                  \
            tangent = &tangents[index1];                                                            \
            tangent->axis -= part;                                                                  \
            tangent = &tangents[index2];                                                            \
            tangent->axis -= part;                                                                  \
        }                                                                                           \
    } while (0)

/* tangents[] from all triangles of the object, not yet of length 1; the test keeps the division from areas of (almost) 0 */
#define TANGENTSCOLLECT(epsilonTest)                                                                   \
    for (inst = header->begin; inst != header->end; inst++) {                                       \
        const RxVertexIndex *indices = inst->indexBuffer;                                           \
        RwInt32 numIndices = inst->numIndices;                                                      \
                                                                                    \
        if (header->primType == D3DPT_TRIANGLESTRIP) {                                              \
            numIndices -= 2;                                                                        \
        }                                                                                           \
                                                                                                    \
        i = 0;                                                                                      \
        while (i < numIndices) {                                                                    \
            RwInt32 index0, index1, index2;                                                         \
            RwV3d   edge1, edge2, normalOfPlane;                                                    \
            const RwV3d *corner0, *corner1, *corner2;                                               \
                                                                                                    \
            if (header->primType == D3DPT_TRIANGLELIST) {                                           \
                index0 = indices[i];                                                                \
                index1 = indices[i + 1];                                                            \
                index2 = indices[i + 2];                                                            \
                i += 3;                                                                             \
            } else {                                                                                \
                if (i & 1) {                                                                        \
                    index0 = indices[i + 2];                                                        \
                    index1 = indices[i + 1];                                                        \
                    index2 = indices[i];                                                            \
                } else {                                                                            \
                    index0 = indices[i];                                                            \
                    index1 = indices[i + 1];                                                        \
                    index2 = indices[i + 2];                                                        \
                }                                                                                   \
                i++;                                                                                \
                if (index0 == index1 || index0 == index2 || index1 == index2) {                     \
                    continue;                                                                       \
                }                                                                                   \
            }                                                                                       \
                                                                                                    \
            corner0 = &positions[index0];                                                           \
            corner1 = &positions[index1];                                                           \
            corner2 = &positions[index2];                                                           \
            edge1.x = corner1->x - corner0->x;                                                      \
            edge1.y = texCoords[index1].u - texCoords[index0].u;                                    \
            edge1.z = texCoords[index1].v - texCoords[index0].v;                                    \
            edge2.x = corner2->x - corner0->x;                                                      \
            edge2.y = texCoords[index2].u - texCoords[index0].u;                                    \
            edge2.z = texCoords[index2].v - texCoords[index0].v;                                    \
            TANGENTADD(x, epsilonTest);                                                             \
            edge1.x = corner1->y - corner0->y;                                                      \
            edge2.x = corner2->y - corner0->y;                                                      \
            TANGENTADD(y, epsilonTest);                                                             \
            edge1.x = corner1->z - corner0->z;                                                      \
            edge2.x = corner2->z - corner0->z;                                                      \
            TANGENTADD(z, epsilonTest);                                                             \
        }                                                                                           \
    }

/* tangent and binormal of every vertex, packed; returns their size */
// FUNCTION: 0x001F25A0
RwInt32 _rpXbInstanceTangents(RwUInt8 *mem, const RwV3d *positions, const RwV3d *normals, const RwTexCoords *texCoords,
                              const RxXboxResEntryHeader *header, RwInt32 numVertices, RwInt32 stride)
{
    RwV3d *tangents, *binormals;
    const RxXboxInstanceData *inst;
    RwInt32 i;

    tangents = (RwV3d *)RwMalloc(header->numVertices * sizeof(RwV3d), rwMEMHINTDUR_FUNCTION | rwID_WORLDPIPEMODULE);
    memset(tangents, 0, header->numVertices * sizeof(RwV3d));
    binormals = (RwV3d *)RwMalloc(header->numVertices * sizeof(RwV3d), rwMEMHINTDUR_FUNCTION | rwID_WORLDPIPEMODULE);

    TANGENTSCOLLECT((RwReal)fabs(normalOfPlane.x) > 1e-12f)

    for (i = 0; i < header->numVertices; i++) {
        RwV3d  *vector = &tangents[i];
        RwReal  recip;
        RwV3d  *binormal = &binormals[i];

        NORMALIZE(vector, recip);
        CROSSPRODUCT(binormal, vector, &normals[i]);
        NORMALIZE(binormal, recip);
    }

    _rpXbInstanceV3d(rpXBCOMPONENTNORMPACKED, mem, tangents, numVertices, stride);
    _rpXbInstanceV3d(rpXBCOMPONENTNORMPACKED, mem + sizeof(DWORD), binormals, numVertices, stride);
    RwFree(binormals);
    RwFree(tangents);
    return 2 * sizeof(DWORD);
}

/* the same with the packed normals of a world sector */
// FUNCTION: 0x001F2B00
RwInt32 _rpXbInstanceTangentsPacked(RwUInt8 *mem, const RwV3d *positions, const RpVertexNormal *normals,
                                    const RwTexCoords *texCoords, const RxXboxResEntryHeader *header, RwInt32 numVertices,
                                    RwInt32 stride)
{
    RwV3d *tangents, *binormals;
    const RxXboxInstanceData *inst;
    RwInt32 i;

    tangents = (RwV3d *)RwMalloc(header->numVertices * sizeof(RwV3d), rwMEMHINTDUR_FUNCTION | rwID_WORLDPIPEMODULE);
    memset(tangents, 0, header->numVertices * sizeof(RwV3d));
    binormals = (RwV3d *)RwMalloc(header->numVertices * sizeof(RwV3d), rwMEMHINTDUR_FUNCTION | rwID_WORLDPIPEMODULE);

    TANGENTSCOLLECT(fabs(normalOfPlane.x) > 1e-12f)

    for (i = 0; i < header->numVertices; i++) {
        RwV3d   normal;
        RwV3d  *vector = &tangents[i];
        RwReal  recip;
        RwV3d  *binormal = &binormals[i];

        NORMALIZE(vector, recip);
        normal.x = NORMALTOREAL(normals[i].x);
        normal.y = NORMALTOREAL(normals[i].y);
        normal.z = NORMALTOREAL(normals[i].z);
        RwV3dCrossProductMacro(binormal, vector, &normal);
        NORMALIZE(binormal, recip);
    }

    _rpXbInstanceV3d(rpXBCOMPONENTNORMPACKED, mem, tangents, numVertices, stride);
    _rpXbInstanceV3d(rpXBCOMPONENTNORMPACKED, mem + sizeof(DWORD), binormals, numVertices, stride);
    RwFree(binormals);
    RwFree(tangents);
    return 2 * sizeof(DWORD);
}

/* the plugin data of a geometry or a world */
#define VERTEXFORMAT(object, offset) RWPLUGINOFFSET(RpXbVertexFormat, object, offset)

// FUNCTION: 0x001F3060
static void *formatConstructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    VERTEXFORMAT(object, offsetInObject)->all = 0;
    return object;
}

// FUNCTION: 0x001F3070
static void *formatCopy(void *dstObject, const void *srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    VERTEXFORMAT(dstObject, offsetInObject)->all = VERTEXFORMAT(srcObject, offsetInObject)->all;
    return dstObject;
}

// FUNCTION: 0x001F3090
static void *engineConstructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    if (++numEngineInstances == 1) {
        shaderTableCreate();
    }
    return object;
}

// FUNCTION: 0x001F30B0
static void *engineDestructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    if (--numEngineInstances == 0) {
        shaderTableDestroy();
    }
    return object;
}

// FUNCTION: 0x001F30D0
static RwInt32 formatStreamGetSize(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return sizeof(RpXbVertexFormat);
}

// FUNCTION: 0x001F30E0
static RwStream *formatStreamWrite(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offsetInObject,
                                   RwInt32 sizeInObject)
{
    return RwStreamWriteInt32(stream, (const RwInt32 *)&VERTEXFORMAT(object, offsetInObject)->all, sizeof(RwInt32));
}

/* floats for the positions and texture coordinates there are, packed normals, no tangents */
// FUNCTION: 0x001F3100
void _rpXbVertexFormatSetDefault(RpXbVertexFormat *format, RwUInt32 flags, RwUInt32 numTexCoordSets)
{
    format->part.position = rpXBCOMPONENTFLOAT;
    if (flags & rpGEOMETRYNORMALS) {
        format->part.normal = rpXBCOMPONENTNORMPACKED;
    } else {
        format->part.normal = rpXBCOMPONENTNONE;
    }
    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        RwUInt32 i;

        for (i = 0; i < numTexCoordSets; i++) {
            RpXbVertexFormatSetTexCoordMacro(format, i, rpXBCOMPONENTFLOAT);
        }
        for (; i < rpXBMAXTEXCOORDS; i++) {
            RpXbVertexFormatSetTexCoordMacro(format, i, rpXBCOMPONENTNONE);
        }
    } else {
        format->part.texCoords = 0;
    }
    if (flags & rpGEOMETRYPRELIT) {
        format->part.preLit = TRUE;
    } else {
        format->part.preLit = FALSE;
    }
    format->part.tangents = 0;
    format->part.unused = 0;
}

// FUNCTION: 0x001F31D0
RpXbVertexFormat *RpXbGeometryGetVertexFormat(RpGeometry *geometry)
{
    return VERTEXFORMAT(geometry, geometryFormatOffset);
}

// FUNCTION: 0x001F31E0
RpXbVertexFormat *RpXbWorldGetVertexFormat(RpWorld *world)
{
    return VERTEXFORMAT(world, worldFormatOffset);
}

/* the place of a format in the sorted table; -1 - n: it is not there and belongs at n */
// FUNCTION: 0x001F31F0
static RwInt32 shaderTableFind(const RwUInt32 *format, const RpXbVertexShaderEntry *table, RwInt32 numEntries)
{
    RwInt32 low = 0;

    if (numEntries > 0) {
        RwInt32 high = numEntries - 1;
        RwInt32 count = numEntries;

        do {
            if (count > 1) {
                RwInt32 middle = low + count / 2 + (count & 1) - 1;

                if (*format == table[middle].format) {
                    return middle;
                }
                if (*format < table[middle].format) {
                    high = middle - 1;
                } else {
                    low = middle + 1;
                }
            } else {
                if (*format == table[low].format) {
                    return low;
                }
                if (*format < table[low].format) {
                    break;
                }
                return -2 - low;
            }
            count = high - low + 1;
        } while (count > 0);
    }
    return -1 - low;
}

/* the vertex shader of a format: made when it is first asked for; 0: it could not be */
// FUNCTION: 0x001F3260
DWORD _rpXbVertexFormatGetShader(const RpXbVertexFormat *format)
{
    DWORD    declaration[256];
    RwUInt32 num;
    RwUInt32 numTexCoordSets;
    RwInt32  index = shaderTableFind(&format->all, shaderTable, numShaders);

    if (index >= 0) {
        return shaderTable[index].shader;
    }

    declaration[0] = D3DVSD_STREAM(0);
    num = 1;
    switch (format->part.position) {
        case rpXBCOMPONENTBYTE:
            declaration[num++] = D3DVSD_REG(0, D3DVSDT_PBYTE3);
            break;
        case rpXBCOMPONENTSHORT:
            declaration[num++] = D3DVSD_REG(0, D3DVSDT_SHORT3);
            break;
        case rpXBCOMPONENTNORMSHORT:
            declaration[num++] = D3DVSD_REG(0, D3DVSDT_NORMSHORT3);
            break;
        case rpXBCOMPONENTNORMPACKED:
            declaration[num++] = D3DVSD_REG(0, D3DVSDT_NORMPACKED3);
            break;
        case rpXBCOMPONENTFLOAT:
            declaration[num++] = D3DVSD_REG(0, D3DVSDT_FLOAT3);
            break;
    }
    switch (format->part.normal) {
        case rpXBCOMPONENTBYTE:
            declaration[num++] = D3DVSD_REG(2, D3DVSDT_PBYTE3);
            break;
        case rpXBCOMPONENTSHORT:
            declaration[num++] = D3DVSD_REG(2, D3DVSDT_SHORT3);
            break;
        case rpXBCOMPONENTNORMSHORT:
            declaration[num++] = D3DVSD_REG(2, D3DVSDT_NORMSHORT3);
            break;
        case rpXBCOMPONENTNORMPACKED:
            declaration[num++] = D3DVSD_REG(2, D3DVSDT_NORMPACKED3);
            break;
        case rpXBCOMPONENTFLOAT:
            declaration[num++] = D3DVSD_REG(2, D3DVSDT_FLOAT3);
            break;
    }
    if (format->part.preLit) {
        declaration[num++] = D3DVSD_REG(3, D3DVSDT_D3DCOLOR);
    }
    numTexCoordSets = 0;
    if (format->part.texCoords != 0) {
        RwUInt32 i;

        for (i = 0; i < rpXBMAXTEXCOORDS; i++) {
            RwUInt32 component = RpXbVertexFormatTexCoord(format, i);

            if (component == rpXBCOMPONENTNONE) {
                break;
            }
            switch (component) {
                case rpXBCOMPONENTBYTE:
                    declaration[num++] = D3DVSD_REG(texCoordRegisters[i], D3DVSDT_PBYTE2);
                    break;
                case rpXBCOMPONENTSHORT:
                    declaration[num++] = D3DVSD_REG(texCoordRegisters[i], D3DVSDT_SHORT2);
                    break;
                case rpXBCOMPONENTNORMSHORT:
                    declaration[num++] = D3DVSD_REG(texCoordRegisters[i], D3DVSDT_NORMSHORT2);
                    break;
                case rpXBCOMPONENTNORMPACKED:
                    declaration[num++] = D3DVSD_REG(texCoordRegisters[i], D3DVSDT_NORMPACKED3);
                    break;
                case rpXBCOMPONENTFLOAT:
                    declaration[num++] = D3DVSD_REG(texCoordRegisters[i], D3DVSDT_FLOAT2);
                    break;
            }
        }
        numTexCoordSets = i;
    }
    if (format->part.tangents) {
        /* behind the texture coordinates */
        declaration[num++] = D3DVSD_REG(numTexCoordSets + 9, D3DVSDT_NORMPACKED3);
        declaration[num++] = D3DVSD_REG(numTexCoordSets + 10, D3DVSDT_NORMPACKED3);
    }
    declaration[num] = D3DVSD_END();

    /* the entries behind are not moved when the table grows (as in the game) */
    index = -1 - index;
    if (numShaders >= shaderTableSize) {
        shaderTableSize += VERTEXSHADERTABLESTEP;
        shaderTable = (RpXbVertexShaderEntry *)RwRealloc(shaderTable, shaderTableSize * sizeof(RpXbVertexShaderEntry),
                                                         rwMEMHINTDUR_FUNCTION | rwMEMHINTFLAG_RESIZABLE | rwID_WORLDPIPEMODULE);
        if (index > numShaders) {
            index = numShaders;
        }
    } else if (index < numShaders) {
        memmove(&shaderTable[index + 1], &shaderTable[index], (numShaders - index) * sizeof(RpXbVertexShaderEntry));
    }
    numShaders++;
    shaderTable[index].format = format->all;
    if (D3DDevice_CreateVertexShader(declaration, NULL, &shaderTable[index].shader, 0) != D3D_OK) {
        return 0;
    }
    return shaderTable[index].shader;
}

/* writes the parts of the vertices that have changed; makes the vertex buffer when the entry has none */
// FUNCTION: 0x001F34F0
// NONMATCHING: 652 of 669 bytes, 35 rows. The game keeps header->vertexBuffer in EBP up to the lock and then loads `format` into EBP again;
// ours keeps `format` there and reads header->vertexBuffer each time. With vertexBuffer in a local (the likely original) `format` still
// stays in EBP and numVertices moves instead (138 rows). Tried: types, order, the lock as an inline function (432 forms, 3 different codes).
// Nearest (16 rows, 669 bytes): the local set behind the format test, a dead `fence = vertexBuffer->Lock;` in front of the fence test, and
// `vertexBuffer = header->vertexBuffer;` and a dead `mem = NULL;` around RwXbVertexBufferLockDiscard. The registers are the game's then;
// left are `format` loaded once per path in the position block, the reload and the xor. Not used: nobody writes it so.
RwBool _rpXbInstanceVertices(RpXbVertexFormat *format, RwUInt32 flags, RxXboxResEntryHeader *header, const RwV3d *positions,
                             const RwV3d *normals, const RpVertexNormal *packedNormals, const RwRGBA *preLitLum,
                             RwInt32 numTexCoordSets, RwTexCoords **texCoords, RwUInt32 changed)
{
    RwInt32  numVertices = header->numVertices;
    RwUInt8 *mem;
    RwInt32  i;

    if (numTexCoordSets > rpXBMAXTEXCOORDS) {
        numTexCoordSets = rpXBMAXTEXCOORDS;
    }
    if (format->all == 0) {
        _rpXbVertexFormatSetDefault(format, flags, numTexCoordSets);
    }

    if (header->vertexBuffer == NULL) {
        RxXboxInstanceData *inst;
        DWORD shader;

        header->stride = _rpXbVertexFormatGetStride(format);
        shader = _rpXbVertexFormatGetShader(format);
        for (inst = header->begin; inst != header->end; inst++) {
            inst->vertexShader = shader;
        }
        header->vertexBuffer = RwXbVertexBufferCreate(header->stride * numVertices);
        if (header->vertexBuffer == NULL) {
            return FALSE;
        }
        mem = D3DVertexBuffer_Lock2(header->vertexBuffer, 0);
    } else {
        RwUInt32 size = header->stride * numVertices;

        if (header->vertexBuffer->Lock != 0 && D3DDevice_IsFencePending(header->vertexBuffer->Lock)) {
            /* the device still reads the old vertices: all of them again into other memory */
            mem = RwXbVertexBufferLockDiscard(header->vertexBuffer, size);
            changed = rpGEOMETRYLOCKALL;
        } else {
            mem = D3DVertexBuffer_Lock2(header->vertexBuffer, 0);
        }
    }

    if (positions != NULL) {
        if (changed & rpGEOMETRYLOCKVERTICES) {
            mem += _rpXbInstanceV3d(format->part.position, mem, positions, numVertices, header->stride);
        } else {
            mem += _rpXbVertexComponentSize(format->part.position, 3);
        }
    }
    if (normals != NULL) {
        if (changed & rpGEOMETRYLOCKNORMALS) {
            mem += _rpXbInstanceV3d(format->part.normal, mem, normals, numVertices, header->stride);
        } else {
            mem += _rpXbVertexComponentSize(format->part.normal, 3);
        }
    }
    if (packedNormals != NULL) {
        if (changed & rpGEOMETRYLOCKNORMALS) {
            mem += _rpXbInstanceVertexNormals(format->part.normal, mem, packedNormals, numVertices, header->stride);
        } else {
            mem += _rpXbVertexComponentSize(format->part.normal, 3);
        }
    }
    if (preLitLum != NULL) {
        if (changed & rpGEOMETRYLOCKPRELIGHT) {
            header->vertexAlpha = _rpXbInstanceColors(mem, preLitLum, numVertices, header->stride);
        }
        mem += sizeof(D3DCOLOR);
    }
    for (i = 0; i < numTexCoordSets; i++) {
        RwUInt32 component = RpXbVertexFormatTexCoord(format, i);

        if (changed & (rpGEOMETRYLOCKTEXCOORDS1 << i)) {
            mem += _rpXbInstanceTexCoords(component, mem, texCoords[i], numVertices, header->stride);
        } else {
            mem += _rpXbVertexComponentSize(component, 2);
        }
    }
    if (format->part.tangents && (changed & (rpGEOMETRYLOCKPOLYGONS | rpGEOMETRYLOCKVERTICES | rpGEOMETRYLOCKNORMALS))) {
        if (normals != NULL) {
            _rpXbInstanceTangents(mem, positions, normals, texCoords[format->part.tangents - 1], header, numVertices,
                                  header->stride);
        } else {
            _rpXbInstanceTangentsPacked(mem, positions, packedNormals, texCoords[format->part.tangents - 1], header, numVertices,
                                        header->stride);
        }
    }
    return TRUE;
}

/* an instanced object's vertex shader follows its format */
static __forceinline void setInstanceShaders(RwResEntry *repEntry, const RpXbVertexFormat *format)
{
    if (repEntry != NULL) {
        RxXboxResEntryHeader *header = &((RxXboxResEntry *)repEntry)->header;
        DWORD shader = _rpXbVertexFormatGetShader(format);
        RxXboxInstanceData *inst;

        for (inst = header->begin; inst != header->end; inst++) {
            inst->vertexShader = shader;
        }
    }
}

// FUNCTION: 0x001F3790
static RwStream *geometryFormatStreamRead(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                          RwInt32 sizeInObject)
{
    RpXbVertexFormat *format = VERTEXFORMAT(object, geometryFormatOffset);
    RwStream *result = RwStreamReadInt32(stream, (RwInt32 *)&format->all, sizeof(RwInt32));

    if (result != NULL) {
        setInstanceShaders(((RpGeometry *)object)->repEntry, format);
    }
    return result;
}

// FUNCTION: 0x001F37F0
static RpWorldSector *sectorSetInstanceShaders(RpWorldSector *sector, void *data)
{
    setInstanceShaders(sector->repEntry, (const RpXbVertexFormat *)data);
    return sector;
}

// FUNCTION: 0x001F3830
static RwStream *worldFormatStreamRead(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                       RwInt32 sizeInObject)
{
    RpXbVertexFormat *format = VERTEXFORMAT(object, worldFormatOffset);
    RwStream *result = RwStreamReadInt32(stream, (RwInt32 *)&format->all, sizeof(RwInt32));

    if (result != NULL) {
        RpWorldForAllWorldSectors((RpWorld *)object, sectorSetInstanceShaders, format);
    }
    return result;
}

// FUNCTION: 0x001F3870
RwBool _rpXbVertexFormatPluginAttach(void)
{
    if (RwEngineRegisterPlugin(0, rwID_VERTEXFORMATPLUGIN, engineConstructor, engineDestructor) < 0) {
        return FALSE;
    }
    geometryFormatOffset = RpGeometryRegisterPlugin(sizeof(RpXbVertexFormat), rwID_VERTEXFORMATPLUGIN, formatConstructor,
                                                    formatConstructor, formatCopy);
    if (geometryFormatOffset < 0) {
        return FALSE;
    }
    RpGeometryRegisterPluginStream(rwID_VERTEXFORMATPLUGIN, geometryFormatStreamRead, formatStreamWrite, formatStreamGetSize);
    worldFormatOffset = RpWorldRegisterPlugin(sizeof(RpXbVertexFormat), rwID_VERTEXFORMATPLUGIN, formatConstructor,
                                              formatConstructor, formatCopy);
    if (worldFormatOffset < 0) {
        return FALSE;
    }
    RpWorldRegisterPluginStream(rwID_VERTEXFORMATPLUGIN, worldFormatStreamRead, formatStreamWrite, formatStreamGetSize);
    return TRUE;
}
