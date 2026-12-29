/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/xbpixelshader.c: a material's own pixel shader.
 *
 * Written from the game's code; no source of this file is known. The names are descriptions.
 */
#include "renderware/rpworld.h"
#include "renderware/rwxbox.h"

// GLOBAL: 0x0036D810
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/xbpixelshader.c#1 $";

/* texture times colour, alpha from both; the function that made a shader from it is not in the game */
// GLOBAL: 0x0036D868
static const D3DPIXELSHADERDEF defaultPixelShaderDef = {
    {0xD8D41010},                               /* PSAlphaInputs */
    0, 0,                                       /* PSFinalCombinerInputs: ABCD, EFG */
    {0}, {0},                                   /* PSConstant0, PSConstant1 */
    {0xC0},                                     /* PSAlphaOutputs */
    {0xC8C40000},                               /* PSRGBInputs */
    0, 0, 0,                                    /* PSCompareMode, PSFinalCombinerConstant0, 1 */
    {0xC0},                                     /* PSRGBOutputs */
    0x00011101,                                 /* PSCombinerCount */
    1, 0, 0,                                    /* PSTextureModes, PSDotMapping, PSInputTexture */
    0xFFFFFFFF, 0xFFFFFFFF, 0x000001FF          /* PSC0Mapping, PSC1Mapping, PSFinalCombinerConstants */
};

/* a D3D pixel shader from the free list below, with plugin data behind it */
typedef struct RpXbPixelShader RpXbPixelShader;

// GLOBAL: 0x0041B3D4
static RwFreeList *pixelShaderFreeList = NULL;
/* eight bytes no code of the game reads: another variable or two of the functions that are not in it */
// GLOBAL: 0x0041B3D8
static RwInt32 unreferenced[2] = {0, 0};
/* of the reference count in a pixel shader; the function that set it is not in the game */
// GLOBAL: 0x0041B3E0
static RwInt32 pixelShaderRefCountOffset = 0;
// GLOBAL: 0x0041B3E4
static DWORD defaultPixelShader = 0;
/* of the pixel shader in a material; the render callback reads it */
// GLOBAL: 0x0041B3E8
RwInt32 _rpXbMaterialPixelShaderOffset = 0;

#define PIXELSHADERREFCOUNT(shader) (*RWPLUGINOFFSET(RwInt32, shader, pixelShaderRefCountOffset))
#define MATERIALPIXELSHADER(material) (*RWPLUGINOFFSET(RpXbPixelShader *, material, _rpXbMaterialPixelShaderOffset))

static __forceinline void pixelShaderRelease(RpXbPixelShader *shader)
{
    if (--PIXELSHADERREFCOUNT(shader) <= 0) {
        RwFreeListFree(pixelShaderFreeList, shader);
    }
}

// FUNCTION: 0x001F3920
static void *materialPixelShaderConstructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    if (object != NULL) {
        MATERIALPIXELSHADER(object) = NULL;
        return object;
    }
    return NULL;
}

// FUNCTION: 0x001F3940
void _rpXbPixelShaderClose(void)
{
    if (pixelShaderFreeList != NULL) {
        RwFreeListDestroy(pixelShaderFreeList);
        pixelShaderFreeList = NULL;
    }
    if (defaultPixelShader != 0) {
        D3DDevice_DeletePixelShader(defaultPixelShader);
        defaultPixelShader = 0;
    }
}

// FUNCTION: 0x001F3980
void RpXbMaterialSetPixelShader(RpMaterial *material, RpXbPixelShader *pixelShader)
{
    RpXbPixelShader **shader = &MATERIALPIXELSHADER(material);

    if (*shader != pixelShader) {
        if (*shader != NULL) {
            pixelShaderRelease(*shader);
            *shader = NULL;
        }
        if (pixelShader != NULL) {
            PIXELSHADERREFCOUNT(pixelShader)++;
            *shader = pixelShader;
        }
    }
}

// FUNCTION: 0x001F39E0
static void *materialPixelShaderDestructor(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    if (object != NULL) {
        RpXbPixelShader **shader = &MATERIALPIXELSHADER(object);

        if (*shader != NULL) {
            pixelShaderRelease(*shader);
            *shader = NULL;
        }
    }
    return object;
}

// FUNCTION: 0x001F3A30
static void *materialPixelShaderCopy(void *dstObject, const void *srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    if (dstObject != NULL && srcObject != NULL) {
        RpXbMaterialSetPixelShader((RpMaterial *)dstObject, MATERIALPIXELSHADER(srcObject));
    }
    return dstObject;
}

/* a pointer to a pixel shader in every material, under the plugin id 0x0501, which is also that of the engine's materials (baworld.c).
   Returns the pointer's offset, -1 for a failure; the only caller ignores it */
// FUNCTION: 0x001F3A60
RwBool _rpXbPixelShaderPluginAttach(void)
{
    _rpXbMaterialPixelShaderOffset = RpMaterialRegisterPlugin(sizeof(RpXbPixelShader *), 0x0501, materialPixelShaderConstructor,
                                                              materialPixelShaderDestructor, materialPixelShaderCopy);
    return _rpXbMaterialPixelShaderOffset;
}
