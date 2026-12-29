/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/xbox/xb2drend.c: lines, triangles and primitives in screen coordinates.
 *
 * Written from the game's code; no other source of this file is known. Names of functions and variables are descriptive.
 */
#include "renderware/xbdriver.h"

// GLOBAL: 0x0036CEC0
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/xbox/xb2drend.c#1 $";

/* D3D's primitive types, by RwPrimitiveType */
// GLOBAL: 0x0036CF08
static const D3DPRIMITIVETYPE primTypeConv[] = {
    (D3DPRIMITIVETYPE)0,
    D3DPT_LINELIST,
    D3DPT_LINESTRIP,
    D3DPT_TRIANGLELIST,
    D3DPT_TRIANGLESTRIP,
    D3DPT_TRIANGLEFAN,
    D3DPT_POINTLIST
};

// GLOBAL: 0x0036CF24
static const DWORD colorTextureDeclaration[] = {
    D3DVSD_STREAM(0),
    D3DVSD_REG(0, D3DVSDT_FLOAT4),
    D3DVSD_REG(1, D3DVSDT_D3DCOLOR),
    D3DVSD_REG(2, D3DVSDT_FLOAT2),
    D3DVSD_END()
};
// GLOBAL: 0x0036CF38
static const DWORD colorDeclaration[] = {
    D3DVSD_STREAM(0),
    D3DVSD_REG(0, D3DVSDT_FLOAT4),
    D3DVSD_REG(1, D3DVSDT_D3DCOLOR),
    D3DVSD_END()
};
// GLOBAL: 0x0036CF48
static const DWORD textureDeclaration[] = {
    D3DVSD_STREAM(0),
    D3DVSD_REG(0, D3DVSDT_FLOAT4),
    D3DVSD_REG(1, D3DVSDT_FLOAT2),
    D3DVSD_END()
};

// GLOBAL: 0x0041ADC8
static DWORD colorTextureShader = 0;
// GLOBAL: 0x0041ADCC
static DWORD colorShader = 0;
// GLOBAL: 0x0041ADD0
static DWORD textureShader = 0;

/*
 * The vertex shaders' code for the hardware. Constant 0 (set by SETSCREENOFFSET below) is added to the pixels x and y and multiplied
 * with z and 1/rhw; the colour and the texture coordinates go through as they are. The game's words; their source is not known.
 */
// GLOBAL: 0x003C0BD8
static DWORD colorTextureFunction[] = {
    0x00062078,
    0x00000000, 0x0020001A, 0x0836106C, 0x2E100FF8,
    0x00000000, 0x0400001B, 0x083613FC, 0x20110FF8,
    0x00000000, 0x0020021B, 0x0836106C, 0x2070F818,
    0x00000000, 0x006C001B, 0x1436106C, 0x3070C800,
    0x00000000, 0x004C001B, 0x1436186C, 0x20703800,
    0x00000000, 0x0020041B, 0x0836106C, 0x2070F849
};
// GLOBAL: 0x003C0C40
static DWORD colorFunction[] = {
    0x00052078,
    0x00000000, 0x0020001A, 0x0836106C, 0x2E100FF8,
    0x00000000, 0x0400001B, 0x083613FC, 0x20110FF8,
    0x00000000, 0x0020021B, 0x0836106C, 0x2070F818,
    0x00000000, 0x006C001B, 0x1436106C, 0x3070C800,
    0x00000000, 0x004C001B, 0x1436186C, 0x20703801
};
// GLOBAL: 0x003C0C98
static DWORD textureFunction[] = {
    0x00052078,
    0x00000000, 0x0020001A, 0x0836106C, 0x2E100FF8,
    0x00000000, 0x0400001B, 0x083613FC, 0x20110FF8,
    0x00000000, 0x0020021B, 0x0836106C, 0x2070F848,
    0x00000000, 0x006C001B, 0x1436106C, 0x3070C800,
    0x00000000, 0x004C001B, 0x1436186C, 0x20703801
};

/* what the shaders apply to a position: in x and y the viewport's corner, in z the scale of the depth, in w 1. Constant 0 for D3D is the
   hardware's 96 */
#define SETSCREENOFFSET()                                           \
    do {                                                            \
        __declspec(align(16)) D3DVECTOR4 offset;                    \
        __declspec(align(16)) D3DVECTOR4 scale;                     \
                                                                    \
        D3DDevice_GetViewportOffsetAndScale(&offset, &scale);       \
        offset.x -= scale.x;                                        \
        offset.y += scale.y;                                        \
        offset.z = scale.z;                                         \
        offset.w = 1.0f;                                            \
        D3DDevice_SetVertexShaderConstant1Fast(96, &offset);        \
    } while (0)

// FUNCTION: 0x001E5C20
RwBool _rwXbIm2DOpen(void)
{
    if (D3DDevice_CreateVertexShader(colorTextureDeclaration, colorTextureFunction, &colorTextureShader, 0) != D3D_OK) {
        return FALSE;
    }
    if (D3DDevice_CreateVertexShader(colorDeclaration, colorFunction, &colorShader, 0) != D3D_OK) {
        return FALSE;
    }
    if (D3DDevice_CreateVertexShader(textureDeclaration, textureFunction, &textureShader, 0) != D3D_OK) {
        return FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001E5C80
void _rwXbIm2DClose(void)
{
    if (textureShader) {
        D3DDevice_DeleteVertexShader(textureShader);
        textureShader = 0;
    }
    if (colorShader) {
        D3DDevice_DeleteVertexShader(colorShader);
        colorShader = 0;
    }
    if (colorTextureShader) {
        D3DDevice_DeleteVertexShader(colorTextureShader);
        colorTextureShader = 0;
    }
}

/* the shader for vertices with a colour, texture coordinates or both */
// FUNCTION: 0x001E5CD0
void _rwXbIm2DSetVertexShader(RwBool hasColor, RwBool hasTexture)
{
    if (hasTexture) {
        if (hasColor) {
            RwXbSetVertexShader(colorTextureShader);
        } else {
            RwXbSetVertexShader(textureShader);
        }
    } else {
        RwXbSetVertexShader(colorShader);
    }
    SETSCREENOFFSET();
}

/* the vertex colour alone, or times the current texture */
// FUNCTION: 0x001E5D70
static void setShaders(void)
{
    RwRaster *raster;

    RwXbSetPixelShader(0);
    _rwXbRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);
    if (raster) {
        RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        RwXbSetStageStateMacro(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        RwXbSetStageStateMacro(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
        RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
        RwXbSetVertexShader(colorTextureShader);
    } else {
        RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        RwXbSetStageStateMacro(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        RwXbSetVertexShader(colorShader);
    }
    SETSCREENOFFSET();
}

/* the vertex moved to where the camera's raster lies in its parent */
#define COPYVERTEX(dst, src, offsetX, offsetY)      \
    do {                                            \
        (dst)->x = (src)->x + (offsetX);            \
        (dst)->y = (src)->y + (offsetY);            \
        (dst)->z = (src)->z;                        \
        (dst)->rhw = (src)->rhw;                    \
        (dst)->color = (src)->color;                \
        (dst)->u = (src)->u;                        \
        (dst)->v = (src)->v;                        \
    } while (0)

// FUNCTION: 0x001E5F80
RwBool _rwXbIm2DRenderLine(RwIm2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2)
{
    const RwRaster *raster = _RwXbCurrentCamera->frameBuffer;
    RwIm2DVertex line[2];

    if (raster->nOffsetX == 0 && raster->nOffsetY == 0) {
        line[0] = vertices[vert1];
        line[1] = vertices[vert2];
    } else {
        RwReal offsetX = (RwReal)raster->nOffsetX;
        RwReal offsetY = (RwReal)raster->nOffsetY;

        COPYVERTEX(&line[0], &vertices[vert1], offsetX, offsetY);
        COPYVERTEX(&line[1], &vertices[vert2], offsetX, offsetY);
    }
    setShaders();
    RwXbDrawPrimitiveUP(D3DPT_LINELIST, 2, line, sizeof(RwIm2DVertex));
    return TRUE;
}

// FUNCTION: 0x001E60B0
RwBool _rwXbIm2DRenderTriangle(RwIm2DVertex *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3)
{
    const RwRaster *raster = _RwXbCurrentCamera->frameBuffer;
    RwIm2DVertex triangle[3];

    if (raster->nOffsetX == 0 && raster->nOffsetY == 0) {
        triangle[0] = vertices[vert1];
        triangle[1] = vertices[vert2];
        triangle[2] = vertices[vert3];
    } else {
        RwReal offsetX = (RwReal)raster->nOffsetX;
        RwReal offsetY = (RwReal)raster->nOffsetY;

        COPYVERTEX(&triangle[0], &vertices[vert1], offsetX, offsetY);
        COPYVERTEX(&triangle[1], &vertices[vert2], offsetX, offsetY);
        COPYVERTEX(&triangle[2], &vertices[vert3], offsetX, offsetY);
    }
    setShaders();
    RwXbDrawPrimitiveUP(D3DPT_TRIANGLELIST, 3, triangle, sizeof(RwIm2DVertex));
    return TRUE;
}

// FUNCTION: 0x001E6250
RwBool _rwXbIm2DRenderPrimitive(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices)
{
    const RwRaster *raster = _RwXbCurrentCamera->frameBuffer;

    setShaders();
    RwXbFlushRenderStates();

    if (raster->nOffsetX == 0 && raster->nOffsetY == 0) {
        D3DDevice_DrawVerticesUP(primTypeConv[primType], numVertices, vertices, sizeof(RwIm2DVertex));
    } else {
        RwReal offsetX = (RwReal)raster->nOffsetX;
        RwReal offsetY = (RwReal)raster->nOffsetY;
        RwIm2DVertex *moved = (RwIm2DVertex *)RwXbVertexBufferLockDynamic(numVertices * sizeof(RwIm2DVertex));
        RwInt32 i;

        for (i = 0; i < numVertices; i++) {
            COPYVERTEX(&moved[i], &vertices[i], offsetX, offsetY);
        }
        RwXbVertexBufferSetStreamSource(sizeof(RwIm2DVertex));
        D3DDevice_DrawVertices(primTypeConv[primType], 0, numVertices);
    }
    return TRUE;
}

// FUNCTION: 0x001E6490
RwBool _rwXbIm2DRenderIndexedPrimitive(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices,
                                       RwUInt16 *indices, RwInt32 numIndices)
{
    const RwRaster *raster = _RwXbCurrentCamera->frameBuffer;
    RwIm2DVertex *moved = (RwIm2DVertex *)RwXbVertexBufferLockDynamic(numVertices * sizeof(RwIm2DVertex));

    if (raster->nOffsetX == 0 && raster->nOffsetY == 0) {
        /* two vertices at a time, past the cache: the memory is write combined */
        __asm {
            mov     eax, numVertices
            mov     esi, vertices
            mov     ecx, eax
            mov     edi, moved
            shr     ecx, 1
            jz      lastVertex
        twoVertices:
            prefetchnta [esi + 40h]
            prefetchnta [esi + 60h]
            movq    mm0, [esi]
            movq    mm1, [esi + 08h]
            movq    mm2, [esi + 10h]
            movq    mm3, [esi + 18h]
            movq    mm4, [esi + 20h]
            movq    mm5, [esi + 28h]
            movq    mm6, [esi + 30h]
            movntq  [edi], mm0
            movntq  [edi + 08h], mm1
            movntq  [edi + 10h], mm2
            movntq  [edi + 18h], mm3
            movntq  [edi + 20h], mm4
            movntq  [edi + 28h], mm5
            movntq  [edi + 30h], mm6
            add     esi, 38h
            add     edi, 38h
            dec     ecx
            jnz     twoVertices
        lastVertex:
            and     eax, 1
            jz      done
            movq    mm0, [esi]
            movq    mm1, [esi + 08h]
            movq    mm2, [esi + 10h]
            mov     eax, [esi + 18h]
            movntq  [edi], mm0
            movntq  [edi + 08h], mm1
            movntq  [edi + 10h], mm2
            mov     [edi + 18h], eax
        done:
            emms
        }
    } else {
        RwReal offsetX = (RwReal)raster->nOffsetX;
        RwReal offsetY = (RwReal)raster->nOffsetY;
        RwInt32 i;

        for (i = 0; i < numVertices; i++) {
            COPYVERTEX(&moved[i], &vertices[i], offsetX, offsetY);
        }
    }
    RwXbVertexBufferSetStreamSource(sizeof(RwIm2DVertex));
    setShaders();
    RwXbFlushRenderStates();
    D3DDevice_DrawIndexedVertices(primTypeConv[primType], numIndices, indices);
    return TRUE;
}
