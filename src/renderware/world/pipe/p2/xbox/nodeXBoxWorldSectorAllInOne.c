/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/nodeXBoxWorldSectorAllInOne.c: the one node of the platform's
 * world sector pipeline: instances the sector, sets its lights and draws it.
 *
 * Written from the game's code. The names of the callbacks follow the PC version's (rxD3D8WorldSectorAllInOne..).
 */
#include "renderware/rpxbox.h"

static RwBool _rxXbWorldSectorAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params);
static RwBool _rxXbWorldSectorAllInOnePipelineInit(RxPipelineNode *self);

// GLOBAL: 0x003C0EC8
static RxNodeDefinition nodeXboxWorldSectorAllInOne = {
    "XboxWorldSectorAllInOne.csl",
    { _rxXbWorldSectorAllInOneNode, NULL, NULL, _rxXbWorldSectorAllInOnePipelineInit, NULL, NULL, NULL },
    { 0, NULL, NULL, 0, NULL },
    sizeof(RxXboxAllInOneData),
    FALSE,
    0
};

// GLOBAL: 0x0036D978
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/nodeXBoxWorldSectorAllInOne.c#1 $";

/* a sector's vertices are in world space */
// GLOBAL: 0x0036D9D8
static const D3DMATRIX identityMatrix = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

#define CURWORLD ((RpWorld *)RWSRCGLOBAL(curWorld))

/* the world's ambient and directional lights and the lights near the sector */
// FUNCTION: 0x001F3A90
void _rxXbWorldSectorDefaultLightingCallback(void *object)
{
    RwUInt32 flags = CURWORLD->flags;

    if (flags & rpGEOMETRYLIGHT) {
        RwInt32 numLights = 0;
        RwBool  lit = _rpXbLightsSetGlobal(&numLights, rpLIGHTLIGHTWORLD, (flags & rpGEOMETRYNORMALS) != 0);

        if (flags & rpGEOMETRYNORMALS) {
            RpWorldSector *sector = (RpWorldSector *)object;
            RwLLLink *cur, *end;

            RWSRCGLOBAL(lightFrame)++;
            cur = rwLinkListGetFirstLLLink(&sector->lightsInWorldSector);
            end = rwLinkListGetTerminator(&sector->lightsInWorldSector);
            while (cur != end) {
                RpLight *light = rwLLLinkGetData(cur, RpLightTie, lightInWorldSector)->light;

                if (light != NULL && (light->object.object.flags & rpLIGHTLIGHTWORLD)) {
                    lit |= _rpXbLightSetLocal(light, &numLights);
                }
                cur = rwLLLinkGetNext(cur);
            }
        }
        _rwXbLightsEnable(numLights, lit);
    } else {
        _rwXbLightsEnable(0, FALSE);
    }
}

#define HASTEXCOORDS(flags) (((flags) & rpGEOMETRYTEXTURED) || ((flags) & rpGEOMETRYTEXTURED2))

// FUNCTION: 0x001F3B30
RwBool _rxXbWorldSectorDefaultInstanceCallback(void *object, RxXboxResEntryHeader *header, RwBool reinstance)
{
    RpWorldSector *sector = (RpWorldSector *)object;
    RwUInt32       flags = CURWORLD->flags;

    return _rpXbInstanceVertices(RpXbWorldGetVertexFormat(CURWORLD), flags, header, sector->vertices, NULL,
                                 (flags & rpGEOMETRYNORMALS) ? sector->normals : NULL,
                                 (flags & rpGEOMETRYPRELIT) ? sector->preLitLum : NULL,
                                 HASTEXCOORDS(flags) ? CURWORLD->numTexCoordSets : 0,
                                 HASTEXCOORDS(flags) ? sector->texCoords : NULL,
                                 rpGEOMETRYLOCKALL);
}

/* instances the sector if it has no entry or its meshes are other ones, then sets the lights and draws it */
// FUNCTION: 0x001F3BB0
static RwBool _rxXbWorldSectorAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params)
{
    RpWorldSector      *sector = *(RpWorldSector **)params;
    RxXboxAllInOneData *data = (RxXboxAllInOneData *)self->privateData;
    RwUInt32            flags = CURWORLD->flags;
    RwResEntry         *repEntry = sector->repEntry;

    if (!(flags & rpGEOMETRYNATIVE)) {
        RpMeshHeader *mesh;

        if (sector->numVertices <= 0) {
            return TRUE;
        }
        mesh = sector->mesh;
        if ((RwInt16)mesh->numMeshes <= 0) {
            return TRUE;
        }
        if (repEntry != NULL) {
            if (((RxXboxResEntry *)repEntry)->header.serialNumber != mesh->serialNum) {
                RwResourcesFreeResEntry(repEntry);
                repEntry = NULL;
            } else {
                RwResourcesUseResEntryMacro(repEntry);
            }
        }
        if (repEntry == NULL) {
            repEntry = (RwResEntry *)_rxXbInstance(sector, sector, &sector->repEntry, mesh, sector->numVertices, data->instance,
                                                   (flags & rpGEOMETRYNATIVEINSTANCE) != 0);
            if (repEntry == NULL) {
                return FALSE;
            }
        }
    }
    if (data->lighting != NULL) {
        data->lighting(sector);
    }
    D3DDevice_SetTransform(D3DTS_WORLD, &identityMatrix);
    RwXbSetRenderStateMacro(D3DRS_NORMALIZENORMALS, FALSE);
    if (data->render != NULL) {
        data->render(&((RxXboxResEntry *)repEntry)->header, sector, 0xFF, flags);
    }
    return TRUE;
}

// FUNCTION: 0x001F3D00
static RwBool _rxXbWorldSectorAllInOnePipelineInit(RxPipelineNode *self)
{
    RxXboxAllInOneData *data = (RxXboxAllInOneData *)self->privateData;

    data->instance = _rxXbWorldSectorDefaultInstanceCallback;
    data->reinstance = NULL;
    data->lighting = _rxXbWorldSectorDefaultLightingCallback;
    data->render = _rxXbDefaultRender;
    return TRUE;
}

// FUNCTION: 0x001F3D30
RxNodeDefinition *RxNodeDefinitionGetXboxWorldSectorAllInOne(void)
{
    return &nodeXboxWorldSectorAllInOne;
}
