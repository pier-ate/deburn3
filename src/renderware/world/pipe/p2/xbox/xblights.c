/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/xblights.c: the world's lights as lights of the device.
 *
 * Written from the game's code; no source of this file is known. The names are descriptions.
 */
#include "renderware/rpworld.h"
#include "renderware/rwxbox.h"
#include "renderware/rpxbox.h"
#include "renderware/rwmath.h"

// GLOBAL: 0x0036DA18
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/xblights.c#1 $";

/* what does not change from light to light; the rest is filled in per light */
// GLOBAL: 0x003C0F08
static D3DLIGHT8 directionalLight = {
    D3DLIGHT_DIRECTIONAL,
    {0.0f, 0.0f, 0.0f, 1.0f},                   /* Diffuse */
    {0.0f, 0.0f, 0.0f, 1.0f},                   /* Specular */
    {0.0f, 0.0f, 0.0f, 1.0f},                   /* Ambient */
    {0.0f, 0.0f, 0.0f},                         /* Position */
    {0.0f, 0.0f, 1.0f},                         /* Direction */
    0.0f, 0.0f,                                 /* Range, Falloff */
    0.0f, 0.0f, 0.0f,                           /* Attenuation0 .. 2 */
    0.0f, 0.0f                                  /* Theta, Phi */
};

// GLOBAL: 0x003C0F70
static D3DLIGHT8 localLight = {
    (D3DLIGHTTYPE)0,
    {0.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    0.0f, 1.0f,
    1.0f, 0.0f, 0.0f,
    0.0f, 0.0f
};

/* how many of the device's lights are on: the first ones */
// GLOBAL: 0x0041B3EC
static RwInt32 numLightsEnabled = 0;

/* A float that is not negative is ordered like its bits, and as unsigned number a negative one is above all of them. */
#define CLAMPTO255(value)                                                       \
    do {                                                                        \
        if (*(RwUInt32 *)&(value) > *(RwUInt32 *)&maximum) {                    \
            *(RwInt32 *)&(value) = (*(RwInt32 *)&(value) < 0) ? 0 : *(RwInt32 *)&maximum; \
        }                                                                       \
    } while (0)

/*
 * The world's lights without a place. The device's ambient light becomes the sum of the ambient ones; the directional ones become
 * lights of the device, but only if `directional` is TRUE (the callers pass whether the vertices have normals).
 * Each branch has a pointer of its own to the light's colour: that decides in which order the compiler reads the sum back.
 */
// FUNCTION: 0x001F3D40
RwBool _rpXbLightsSetGlobal(RwInt32 *numLights, RwUInt32 lightFlags, RwBool directional)
{
    RwReal     maximum = 255.0f;
    RwRGBAReal ambient = {0.0f, 0.0f, 0.0f, 0.0f};
    RpWorld   *world = (RpWorld *)RWSRCGLOBAL(curWorld);
    RwLLLink  *link = rwLinkListGetFirstLLLink(&world->directionalLightList);
    RwLLLink  *end = rwLinkListGetTerminator(&world->directionalLightList);
    RwBool     anyLight = FALSE;
    D3DCOLOR   color;

    while (link != end) {
        RpLight *light = rwLLLinkGetData(link, RpLight, inWorld);

        if (light != NULL && (light->object.object.flags & (RwUInt8)lightFlags)) {
            if (light->object.object.subType == rpLIGHTDIRECTIONAL) {
                if (directional) {
                    const RwRGBAReal *lightColor = &light->color;
                    const RwV3d *at;

                    directionalLight.Diffuse.r = lightColor->red;
                    directionalLight.Diffuse.g = lightColor->green;
                    directionalLight.Diffuse.b = lightColor->blue;
                    directionalLight.Diffuse.a = lightColor->alpha;
                    at = &RwFrameGetLTM((RwFrame *)rwObjectGetParent(light))->at;
                    directionalLight.Direction.x = at->x;
                    directionalLight.Direction.y = at->y;
                    directionalLight.Direction.z = at->z;
                    D3DDevice_SetLight(*numLights, &directionalLight);
                    (*numLights)++;
                    anyLight = TRUE;
                }
            } else {
                const RwRGBAReal *lightColor = &light->color;

                ambient.red += lightColor->red;
                ambient.green += lightColor->green;
                ambient.blue += lightColor->blue;
                ambient.alpha += lightColor->alpha;
                anyLight = TRUE;
            }
        }
        link = rwLLLinkGetNext(link);
    }

    ambient.red *= 255.0f;
    ambient.green *= 255.0f;
    ambient.blue *= 255.0f;
    ambient.alpha *= 255.0f;
    CLAMPTO255(ambient.red);
    CLAMPTO255(ambient.green);
    CLAMPTO255(ambient.blue);
    CLAMPTO255(ambient.alpha);
    color = (((((rwInt32FromReal(ambient.alpha) << 8) | rwInt32FromReal(ambient.red)) << 8) |
              rwInt32FromReal(ambient.green)) << 8) | rwInt32FromReal(ambient.blue);
    RwXbSetRenderStateMacro(D3DRS_AMBIENT, color);
    return anyLight;
}

/* Fades with the square of the distance: at the radius a sixth is left, beyond it D3D cuts the light off. RenderWare's cone angle is
   half of D3D's Theta and Phi. FALSE: no kind that this driver knows */
// FUNCTION: 0x001F3FC0
RwBool _rpXbLightSetLocal(RpLight *light, RwInt32 *numLights)
{
    RwMatrix *matrix;
    RwReal    radius;

    localLight.Diffuse.r = light->color.red;
    localLight.Diffuse.g = light->color.green;
    localLight.Diffuse.b = light->color.blue;
    localLight.Diffuse.a = light->color.alpha;
    matrix = RwFrameGetLTM((RwFrame *)rwObjectGetParent(light));
    localLight.Position.x = matrix->pos.x;
    localLight.Position.y = matrix->pos.y;
    localLight.Position.z = matrix->pos.z;
    radius = light->radius;
    localLight.Range = radius;
    localLight.Attenuation0 = 1.0f;
    localLight.Attenuation1 = 0.0f;
    localLight.Attenuation2 = 5.0f / (radius * radius);

    switch (light->object.object.subType) {
        case rpLIGHTPOINT:
            localLight.Type = D3DLIGHT_POINT;
            break;
        case rpLIGHTSPOT:
            localLight.Type = D3DLIGHT_SPOT;
            localLight.Direction.x = matrix->at.x;
            localLight.Direction.y = matrix->at.y;
            localLight.Direction.z = matrix->at.z;
            localLight.Phi = localLight.Theta = 2.0f * RpLightGetConeAngle(light);
            break;
        case rpLIGHTSPOTSOFT:
            localLight.Type = D3DLIGHT_SPOT;
            localLight.Direction.x = matrix->at.x;
            localLight.Direction.y = matrix->at.y;
            localLight.Direction.z = matrix->at.z;
            localLight.Theta = 0.0f;
            localLight.Phi = 2.0f * RpLightGetConeAngle(light);
            break;
        default:
            return FALSE;
    }
    D3DDevice_SetLight(*numLights, &localLight);
    (*numLights)++;
    return TRUE;
}

// FUNCTION: 0x001F4150
void _rwXbLightsEnable(RwInt32 numLights, RwBool enable)
{
    if (enable) {
        while (numLights > numLightsEnabled) {
            D3DDevice_LightEnable(numLightsEnabled, TRUE);
            numLightsEnabled++;
        }
        while (numLights < numLightsEnabled) {
            numLightsEnabled--;
            D3DDevice_LightEnable(numLightsEnabled, FALSE);
        }
        RwXbSetRenderStateMacro(D3DRS_LIGHTING, TRUE);
    } else {
        while (numLightsEnabled > 0) {
            numLightsEnabled--;
            D3DDevice_LightEnable(numLightsEnabled, FALSE);
        }
        RwXbSetRenderStateMacro(D3DRS_LIGHTING, FALSE);
    }
}
