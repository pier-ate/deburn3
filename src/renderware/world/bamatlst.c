/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/bamatlst.c: lists of materials.
 */
#include "renderware/rpworld.h"

// GLOBAL: 0x0036D57C
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/bamatlst.c#1 $";

// FUNCTION: 0x001F0760
RpMaterialList *_rpMaterialListDeinitialize(RpMaterialList *matList)
{
    RpMaterial **materials = matList->materials;

    if (materials != NULL) {
        RwInt32 numMaterials = matList->numMaterials;
        RwInt32 i;

        for (i = 0; i < numMaterials; i++) {
            RpMaterialDestroy(materials[i]);
            materials[i] = NULL;
        }
        RwFree(materials);
        matList->materials = NULL;
    }
    matList->numMaterials = 0;
    matList->space = 0;
    return matList;
}

// FUNCTION: 0x001F07C0
RpMaterial *_rpMaterialListGetMaterial(const RpMaterialList *matList, RwInt32 matIndex)
{
    return matList->materials[matIndex];
}

/* -1 when the material is not in the list */
// FUNCTION: 0x001F07D0
RwInt32 _rpMaterialListFindMaterialIndex(const RpMaterialList *matList, const RpMaterial *material)
{
    RwInt32 matIndex = matList->numMaterials;

    while (matIndex-- > 0) {
        if (matList->materials[matIndex] == material) {
            break;
        }
    }
    return matIndex;
}
