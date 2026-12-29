/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/nodeXBoxAtomicAllInOne.c: the one node of the platform's atomic
 * pipeline: instances the geometry (or, between morph targets, the atomic), sets the lights and draws it.
 *
 * Written from the game's code. The names of the callbacks follow the PC version's (rxD3D8AtomicAllInOne..).
 */
#include "renderware/rpxbox.h"

static RwBool _rxXbAtomicAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params);
static RwBool _rxXbAtomicAllInOnePipelineInit(RxPipelineNode *self);

// GLOBAL: 0x003C0FD8
static RxNodeDefinition nodeXboxAtomicAllInOne = {
    "XboxAtomicAllInOne.csl",
    { _rxXbAtomicAllInOneNode, NULL, NULL, _rxXbAtomicAllInOnePipelineInit, NULL, NULL, NULL },
    { 0, NULL, NULL, 0, NULL },
    sizeof(RxXboxAllInOneData),
    FALSE,
    0
};

// GLOBAL: 0x0036DA80
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/nodeXBoxAtomicAllInOne.c#1 $";

#define HASTEXCOORDS(flags) (((flags) & rpGEOMETRYTEXTURED) || ((flags) & rpGEOMETRYTEXTURED2))

/* the world's ambient and directional lights and the lights near the atomic, each once per atomic (lightFrame) */
// FUNCTION: 0x001F4220
void _rxXbAtomicDefaultLightingCallback(void *object)
{
    RpAtomic *atomic = (RpAtomic *)object;
    RwUInt32  flags = atomic->geometry->flags;

    if ((flags & rpGEOMETRYLIGHT) && RWSRCGLOBAL(curWorld) != NULL) {
        RwInt32 numLights = 0;
        RwBool  lit = _rpXbLightsSetGlobal(&numLights, rpLIGHTLIGHTATOMICS, (flags & rpGEOMETRYNORMALS) != 0);

        if (flags & rpGEOMETRYNORMALS) {
            RwLLLink *curSector, *endSector;

            RWSRCGLOBAL(lightFrame)++;
            curSector = rwLinkListGetFirstLLLink(&atomic->llWorldSectorsInAtomic);
            endSector = rwLinkListGetTerminator(&atomic->llWorldSectorsInAtomic);
            while (curSector != endSector) {
                RpWorldSector *sector = rwLLLinkGetData(curSector, RpTie, lWorldSectorInAtomic)->worldSector;
                RwLLLink *cur = rwLinkListGetFirstLLLink(&sector->lightsInWorldSector);
                RwLLLink *end = rwLinkListGetTerminator(&sector->lightsInWorldSector);

                while (cur != end) {
                    RpLight *light = rwLLLinkGetData(cur, RpLightTie, lightInWorldSector)->light;

                    if (light != NULL && light->lightFrame != RWSRCGLOBAL(lightFrame) &&
                        (light->object.object.flags & rpLIGHTLIGHTATOMICS)) {
                        const RwV3d    *pos;
                        const RwSphere *sphere;
                        RwV3d  distance;
                        RwReal reach;

                        light->lightFrame = RWSRCGLOBAL(lightFrame);
                        pos = &RwFrameGetLTM((RwFrame *)light->object.object.parent)->pos;
                        sphere = RpAtomicGetWorldBoundingSphere(atomic);
                        distance.x = sphere->center.x - pos->x;
                        distance.y = sphere->center.y - pos->y;
                        distance.z = sphere->center.z - pos->z;
                        reach = sphere->radius + light->radius;
                        if (distance.z * distance.z + (distance.x * distance.x + distance.y * distance.y) < reach * reach) {
                            lit |= _rpXbLightSetLocal(light, &numLights);
                        }
                    }
                    cur = rwLLLinkGetNext(cur);
                }
                curSector = rwLLLinkGetNext(curSector);
            }
        }
        _rwXbLightsEnable(numLights, lit);
    } else {
        _rwXbLightsEnable(0, FALSE);
    }
}

/* brings the vertices up to date: those between two morph targets, and what the application has changed */
// FUNCTION: 0x001F43B0
static void _rxXbAtomicReinstanceMorphed(RpGeometry *geometry, RxXboxResEntryHeader *header, const RpInterpolator *interpolator)
{
    RpXbVertexFormat *format = RpXbGeometryGetVertexFormat(geometry);
    RwInt32  start = interpolator->startMorphTarget;
    RwInt32  end = interpolator->endMorphTarget;
    RwUInt32 changed;
    RwUInt32 size;
    D3DVertexBuffer *vertexBuffer;
    RwUInt8 *mem;
    RwReal   scale;
    RwInt32  offset;

    if (start >= geometry->numMorphTargets || end >= geometry->numMorphTargets) {
        end = 0;
        start = 0;
    }

    size = geometry->numVertices * header->stride;
    vertexBuffer = header->vertexBuffer;
    if (vertexBuffer->Lock != 0 && D3DDevice_IsFencePending(vertexBuffer->Lock)) {
        /* the device still reads the old vertices: all of them again into other memory */
        mem = RwXbVertexBufferLockDiscard(vertexBuffer, size);
        changed = rpGEOMETRYLOCKALL;
    } else {
        mem = D3DVertexBuffer_Lock2(vertexBuffer, 0);
        changed = geometry->lockedSinceLastInst;
    }

    scale = interpolator->position * interpolator->recipTime;
    if (start != end && scale != 0.0f) {
        const RwV3d *startVerts = geometry->morphTarget[start].verts;
        const RwV3d *endVerts = geometry->morphTarget[end].verts;
        RwInt32      numVertices = geometry->numVertices;

        offset = _rpXbInstanceMorphedV3d(format->part.position, mem, startVerts, endVerts, scale, numVertices, header->stride);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            _rpXbInstanceMorphedV3d(format->part.normal, mem + offset, geometry->morphTarget[start].normals,
                                    geometry->morphTarget[end].normals, scale, numVertices, header->stride);
        }
    } else {
        RwInt32 numVertices = geometry->numVertices;
        const RpMorphTarget *target = &geometry->morphTarget[start];
        const RwV3d *verts = target->verts;

        offset = _rpXbInstanceV3d(format->part.position, mem, verts, numVertices, header->stride);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            _rpXbInstanceV3d(format->part.normal, mem + offset, target->normals, numVertices, header->stride);
        }
    }

    if (changed != 0) {
        RwInt32 numVertices = geometry->numVertices;

        offset = _rpXbVertexComponentSize(format->part.position, 3);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            offset += _rpXbVertexComponentSize(format->part.normal, 3);
        }
        if (geometry->flags & rpGEOMETRYPRELIT) {
            if (changed & rpGEOMETRYLOCKPRELIGHT) {
                const RwRGBA *preLitLum = geometry->preLitLum;

                header->vertexAlpha = _rpXbInstanceColors(mem + offset, preLitLum, numVertices, header->stride);
            }
            offset += sizeof(D3DCOLOR);
        }
        if ((geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) && (changed & rpGEOMETRYLOCKTEXCOORDSALL)) {
            RwInt32 numTexCoordSets = geometry->numTexCoordSets;
            RwTexCoords **texCoords = geometry->texCoords;
            RwInt32 i;

            for (i = 0; i < numTexCoordSets; i++) {
                RwUInt32 component = RpXbVertexFormatTexCoord(format, i);

                offset += _rpXbInstanceTexCoords(component, mem + offset, texCoords[i], numVertices, header->stride);
            }
        }
    }
}

// FUNCTION: 0x001F4620
RwBool _rxXbAtomicDefaultInstanceCallback(void *object, RxXboxResEntryHeader *header, RwBool reinstance)
{
    RpGeometry *geometry = ((RpAtomic *)object)->geometry;
    RwUInt32    flags = geometry->flags;
    RwUInt32    changed = reinstance ? geometry->lockedSinceLastInst : rpGEOMETRYLOCKALL;

    return _rpXbInstanceVertices(RpXbGeometryGetVertexFormat(geometry), flags, header, geometry->morphTarget->verts,
                                 (flags & rpGEOMETRYNORMALS) ? geometry->morphTarget->normals : NULL, NULL,
                                 (flags & rpGEOMETRYPRELIT) ? geometry->preLitLum : NULL,
                                 HASTEXCOORDS(flags) ? geometry->numTexCoordSets : 0,
                                 HASTEXCOORDS(flags) ? geometry->texCoords : NULL,
                                 changed);
}

// FUNCTION: 0x001F46B0
RwBool _rxXbAtomicDefaultReinstanceCallback(void *object, RxXboxResEntryHeader *header)
{
    RpAtomic   *atomic = (RpAtomic *)object;
    RpGeometry *geometry = atomic->geometry;

    if (geometry->numMorphTargets != 1) {
        const RpInterpolator *interpolator = &atomic->interpolator;

        if ((interpolator->flags & rpINTERPOLATORDIRTYINSTANCE) || geometry->lockedSinceLastInst != 0) {
            _rxXbAtomicReinstanceMorphed(geometry, header, interpolator);
        }
    } else if (geometry->lockedSinceLastInst != 0) {
        if (!_rxXbAtomicDefaultInstanceCallback(atomic, header, TRUE)) {
            return FALSE;
        }
    }
    return TRUE;
}

/* instances the geometry, or brings the entry up to date after a lock, then sets the lights and the matrix and draws it. With more
   than one morph target the entry is the atomic's own, and the reinstance callback is asked each time; the default one fills it again
   only when the interpolator or the geometry has changed */
// FUNCTION: 0x001F4710
static RwBool _rxXbAtomicAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params)
{
    RpAtomic           *atomic = *(RpAtomic **)params;
    RpGeometry         *geometry = atomic->geometry;
    RwUInt32            flags = geometry->flags; /* before `self` is read: else it gets the stack place of `self` */
    RxXboxAllInOneData *data = (RxXboxAllInOneData *)self->privateData;
    RwResEntry         *repEntry;

    if (!(flags & rpGEOMETRYNATIVE)) {
        if (geometry->numVertices <= 0 || geometry->mesh->numMeshes <= 0) {
            return TRUE;
        }
        repEntry = (geometry->numMorphTargets != 1) ? atomic->repEntry : geometry->repEntry;
        if (repEntry != NULL) {
            if (((RxXboxResEntry *)repEntry)->header.serialNumber != geometry->mesh->serialNum) {
                RwResourcesFreeResEntry(repEntry);
                repEntry = NULL;
            } else {
                if (geometry->lockedSinceLastInst != 0 || geometry->numMorphTargets != 1) {
                    if (data->reinstance != NULL) {
                        data->reinstance(atomic, &((RxXboxResEntry *)repEntry)->header);
                    }
                    atomic->interpolator.flags &= ~rpINTERPOLATORDIRTYINSTANCE;
                    geometry->lockedSinceLastInst = 0;
                }
                RwResourcesUseResEntryMacro(repEntry);
            }
        }
        if (repEntry == NULL) {
            void         *owner;
            RwResEntry  **ownerRef;
            RpMeshHeader *mesh = geometry->mesh;
            RwBool        ownMemory;

            if (geometry->numMorphTargets != 1) {
                owner = atomic;
                ownerRef = &atomic->repEntry;
            } else {
                owner = geometry;
                ownerRef = &geometry->repEntry;
            }
            ownMemory = (geometry->flags & rpGEOMETRYNATIVEINSTANCE) != 0;
            repEntry = (RwResEntry *)_rxXbInstance(atomic, owner, ownerRef, mesh, geometry->numVertices, data->instance,
                                                   ownMemory);
            if (repEntry == NULL) {
                return FALSE;
            }
            geometry->lockedSinceLastInst = 0;
            if (geometry->numMorphTargets != 1 && data->reinstance != NULL) {
                data->reinstance(atomic, &((RxXboxResEntry *)repEntry)->header);
            }
        }
    } else {
        repEntry = geometry->repEntry;
    }

    /* an entry of the application's own is only made here, not drawn */
    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        return TRUE;
    }

    if (data->lighting != NULL) {
        data->lighting(atomic);
    }

    {
        RwBool          normalize = FALSE;
        const RwMatrix *ltm = RwFrameGetLTM((RwFrame *)atomic->object.object.parent);
        D3DMATRIX       world;

        world._11 = ltm->right.x;
        world._12 = ltm->right.y;
        world._13 = ltm->right.z;
        world._14 = 0.0f;
        world._21 = ltm->up.x;
        world._22 = ltm->up.y;
        world._23 = ltm->up.z;
        world._24 = 0.0f;
        world._31 = ltm->at.x;
        world._32 = ltm->at.y;
        world._33 = ltm->at.z;
        world._34 = 0.0f;
        world._41 = ltm->pos.x;
        world._42 = ltm->pos.y;
        world._43 = ltm->pos.z;
        world._44 = 1.0f;
        D3DDevice_SetTransform(D3DTS_WORLD, &world);

        /* a scaled atomic needs its normals normalised */
        if ((flags & rpGEOMETRYNORMALS) && !(rwMatrixGetFlags(ltm) & (rwMATRIXINTERNALIDENTITY | rwMATRIXTYPENORMAL))) {
            const RwV3d *axis[3];
            RwUInt32 i;

            axis[0] = &ltm->right;
            axis[1] = &ltm->up;
            axis[2] = &ltm->at;
            for (i = 0; i < 3; i++) {
                RwReal length = axis[i]->z * axis[i]->z + (axis[i]->x * axis[i]->x + axis[i]->y * axis[i]->y);

                if (length > 1.05f || length < 0.95f) {
                    normalize = TRUE;
                    break;
                }
            }
        }
        RwXbSetRenderStateMacro(D3DRS_NORMALIZENORMALS, normalize);
    }

    if (data->render != NULL) {
        data->render(&((RxXboxResEntry *)repEntry)->header, atomic, rpATOMIC, flags);
    }
    return TRUE;
}

// FUNCTION: 0x001F4A10
static RwBool _rxXbAtomicAllInOnePipelineInit(RxPipelineNode *self)
{
    RxXboxAllInOneData *data = (RxXboxAllInOneData *)self->privateData;

    data->instance = _rxXbAtomicDefaultInstanceCallback;
    data->reinstance = _rxXbAtomicDefaultReinstanceCallback;
    data->lighting = _rxXbAtomicDefaultLightingCallback;
    data->render = _rxXbDefaultRender;
    return TRUE;
}

// FUNCTION: 0x001F4A40
RxNodeDefinition *RxNodeDefinitionGetXboxAtomicAllInOne(void)
{
    return &nodeXboxAtomicAllInOne;
}
