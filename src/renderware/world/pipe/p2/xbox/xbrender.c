/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox: draws an instanced atomic or world sector, the default render
 * callback of the "all in one" nodes. The object file has no $Id, so the file's name is a guess, as are the functions'.
 *
 * Written from the game's code; no other source of this file is known.
 */
#include "renderware/rpxbox.h"
#include "renderware/xbdriver.h"
#include "renderware/rwrender.h"

#define RwRealMAXVAL 3.402823466e+38f

/* what _rxXbSetColorSources found for the object that is drawn */
// GLOBAL: 0x0041B3F0
static RwBool useMaterial = FALSE;          /* the device's lights use a material */
// GLOBAL: 0x0041B3F4
static RwBool useMaterialColor = FALSE;     /* .. with the material's colour */
// GLOBAL: 0x0041B3F8
static RwBool useTextureFactor = FALSE;     /* the material's colour comes in through the second texture stage */
// GLOBAL: 0x0041B3FC
static RwBool lighting = FALSE;

/* the last material of _rxXbSetMaterial */
// GLOBAL: 0x0041B400
static RwUInt32 lastColor = 0;
// GLOBAL: 0x003C1018
static RwReal lastAmbient = RwRealMAXVAL;
// GLOBAL: 0x003C101C
static RwReal lastDiffuse = RwRealMAXVAL;
// GLOBAL: 0x003C1020
static D3DMATERIAL8 d3dMaterial = {
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    0.0f
};

#define COLORASINT(color) (*(const RwUInt32 *)(color))
#define MATERIALPIXELSHADER(material) (*RWPLUGINOFFSET(DWORD, material, _rpXbMaterialPixelShaderOffset))

/* where the device's lights take the colours from */
// FUNCTION: 0x001F4EA0
void _rxXbSetColorSources(const RxXboxResEntryHeader *header, void *object, RwUInt8 type, RwUInt32 flags)
{
    lighting = g_rwXbRenderState[D3DRS_LIGHTING];
    if (lighting && (flags & rpGEOMETRYLIGHT)) {
        useMaterial = TRUE;
        if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            if (flags & rpGEOMETRYPRELIT) {
                useTextureFactor = TRUE;
                useMaterialColor = FALSE;
            } else {
                useMaterialColor = TRUE;
                useTextureFactor = FALSE;
            }
        } else {
            useTextureFactor = FALSE;
            useMaterialColor = FALSE;
        }
        lastColor = 0;
        lastAmbient = RwRealMAXVAL;
        lastDiffuse = RwRealMAXVAL;
    } else {
        useMaterial = FALSE;
        useMaterialColor = FALSE;
        useTextureFactor = TRUE;
    }

    if (lighting) {
        if (flags & rpGEOMETRYPRELIT) {
            RwXbSetRenderStateMacro(D3DRS_COLORVERTEX, TRUE);
            RwXbSetRenderStateMacro(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_COLOR1);
        } else {
            RwXbSetRenderStateMacro(D3DRS_COLORVERTEX, FALSE);
            RwXbSetRenderStateMacro(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
        }
        if (header->vertexAlpha) {
            RwXbSetRenderStateMacro(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
        } else {
            RwXbSetRenderStateMacro(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
        }
    }
}

/* the instance's material for the device's lights, if they use one */
// FUNCTION: 0x001F5000
void _rxXbSetMaterial(const RxXboxInstanceData *instance)
{
    if (useMaterial) {
        const RpMaterial          *material = instance->material;
        const RwRGBA              *color = &material->color;
        const RwSurfaceProperties *surface = &material->surfaceProps;
        RwUInt32                   white;

        if (lastColor != COLORASINT(color) ||
            COLORASINT(&lastAmbient) != COLORASINT(&surface->ambient) ||
            COLORASINT(&lastDiffuse) != COLORASINT(&surface->diffuse)) {
            lastAmbient = surface->ambient;
            lastDiffuse = surface->diffuse;
            white = 0xFFFFFFFF;
            if (useMaterialColor && COLORASINT(color) != white) {
                RwReal diffuse = lastDiffuse * (1.0f / 255.0f);
                RwReal ambient;

                lastColor = COLORASINT(&material->color);
                d3dMaterial.Diffuse.r = color->red * diffuse;
                d3dMaterial.Diffuse.g = color->green * diffuse;
                d3dMaterial.Diffuse.b = color->blue * diffuse;
                d3dMaterial.Diffuse.a = color->alpha * (1.0f / 255.0f);
                ambient = lastAmbient * (1.0f / 255.0f);
                d3dMaterial.Ambient.r = color->red * ambient;
                d3dMaterial.Ambient.g = color->green * ambient;
                d3dMaterial.Ambient.b = color->blue * ambient;
                d3dMaterial.Ambient.a = color->alpha * (1.0f / 255.0f);
            } else {
                lastColor = 0xFFFFFFFF;
                d3dMaterial.Diffuse.r = lastDiffuse;
                d3dMaterial.Diffuse.g = lastDiffuse;
                d3dMaterial.Diffuse.b = lastDiffuse;
                d3dMaterial.Diffuse.a = 1.0f;
                d3dMaterial.Ambient.r = lastAmbient;
                d3dMaterial.Ambient.g = lastAmbient;
                d3dMaterial.Ambient.b = lastAmbient;
                d3dMaterial.Ambient.a = 1.0f;
            }
            D3DDevice_SetMaterial(&d3dMaterial);
        }
    }
}

// FUNCTION: 0x001F5190
// NONMATCHING: 1235 of 1240 bytes, 12 real rows: the game uses EDX, EAX, ECX, EDX behind the call of _rxXbSetMaterial where ours uses ECX,
// EDX, EAX, ECX; `mov esi, 0x800` stands earlier; it loads 1 into EAX once more in the block that turns the first stage off. Tried: the
// orders of the initialisers, six forms of the vertex shader test, four of the flags test.
void _rxXbDefaultRender(RxXboxResEntryHeader *header, void *object, RwUInt8 type, RwUInt32 flags)
{
    DWORD    pixelShader = 0xFFFFFFFF;
    D3DCOLOR lastFactor = 0xFFFFFFFF;
    D3DCOLOR factor = 0xFFFFFFFF;
    DWORD    vertexShader = RwXbGetVertexShader();
    const RxXboxInstanceData *instance;

    D3DDevice_SetStreamSource(0, header->vertexBuffer, header->stride);
    _rxXbSetColorSources(header, object, type, flags);

    for (instance = header->begin; instance != header->end; instance++) {
        DWORD materialPixelShader;

        _rxXbSetMaterial(instance);
        if (vertexShader != instance->vertexShader) {
            vertexShader = instance->vertexShader;
            RwXbSetVertexShader(vertexShader);
        }
        if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
            RwXbSetTexture(instance->material->texture, 0);
        } else {
            RwXbSetTexture(NULL, 0);
        }
        if (header->vertexAlpha || instance->material->color.alpha != 0xFF) {
            RWSRCGLOBAL(dOpenDevice).fpRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        } else {
            RWSRCGLOBAL(dOpenDevice).fpRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
        }

        if (useTextureFactor) {
            const RwRGBA *color = &instance->material->color;

            if (!lighting && (flags & rpGEOMETRYLIGHT) && !(flags & rpGEOMETRYPRELIT)) {
                /* lights, but none of them on: black */
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    factor = color->alpha << 24;
                } else {
                    factor = 0xFF000000;
                }
            } else if ((flags & rpGEOMETRYMODULATEMATERIALCOLOR) && COLORASINT(color) != 0xFFFFFFFF) {
                factor = (((((color->alpha << 8) | color->red) << 8) | color->green) << 8) | color->blue;
            } else {
                factor = 0xFFFFFFFF;
            }
        }

        materialPixelShader = MATERIALPIXELSHADER(instance->material);
        if (pixelShader != materialPixelShader) {
            pixelShader = materialPixelShader;
            RwXbSetPixelShader(pixelShader);
            if (pixelShader == 0) {
                if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
                    RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
                    RwXbSetStageStateMacro(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
                    RwXbSetStageStateMacro(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
                    RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
                    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
                    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
                } else {
                    RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
                    RwXbSetStageStateMacro(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
                    RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
                    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
                }
                lastFactor = ~factor;       /* the second stage has to be set again */
            }
        }

        if (lastFactor != factor) {
            lastFactor = factor;
            if (factor != 0xFFFFFFFF) {
                RwXbSetRenderStateMacro(D3DRS_TEXTUREFACTOR, factor);
                RwXbSetStageStateMacro(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
                RwXbSetStageStateMacro(1, D3DTSS_COLORARG1, D3DTA_TFACTOR);
                RwXbSetStageStateMacro(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
                RwXbSetStageStateMacro(1, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
                RwXbSetStageStateMacro(1, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
                RwXbSetStageStateMacro(1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
            } else {
                RwXbSetStageStateMacro(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
                RwXbSetStageStateMacro(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            }
        }

        RwXbFlushRenderStates();
        D3DDevice_DrawIndexedVertices(header->primType, instance->numIndices, instance->indexBuffer);
    }

    if (lastFactor != 0xFFFFFFFF) {
        RwXbQueueStageStateMacro(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        RwXbQueueStageStateMacro(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    }
}
