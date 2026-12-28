/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/baim3d.c: immediate mode in 3D. The game links the module and the choice of
 * the pipelines; it never draws through it, so transform, draw and end are not in the image.
 */
#include <string.h>

#include "renderware/rxpipe.h"

// GLOBAL: 0x0036CBF0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/baim3d.c#1 $";

#define E_RW_INVIMMEDIATETYPE 0x25          /* (the value is the game's, the name a guess) */

typedef struct RwIm3DTransformData {
    RwUInt16 numVertices;
    RwUInt16 pad;
    void    *vertices;                      /* RwIm3DVertex */
    RwUInt32 stride;
} RwIm3DTransformData;

typedef struct RwIm3DRenderData {
    RxPipeline     *pipeline;
    RwPrimitiveType primType;
    RwUInt16       *indices;
    RwUInt32        numIndices;
} RwIm3DRenderData;

/* between transform and end; the game only clears it (the layout is 3.7's, the size is the same) */
typedef struct RwIm3DPool {
    RwIm3DTransformData transformData;
    RwUInt32            flags;              /* +0x0C */
    RwMatrix           *ltm;
    RwUInt32            unknown14[6];
    RwIm3DRenderData    renderData;         /* +0x2C */
} RwIm3DPool;                               /* 0x3C */

/* the module's part of the engine block */
typedef struct RwIm3DGlobals {
    RxPipeline           *transformPipeline;
    RwIm3DRenderPipelines renderPipelines;          /* +0x04 */
    RxPipeline           *defaultTransformPipeline; /* +0x1C */
    RwIm3DRenderPipelines defaultRenderPipelines;   /* +0x20 */
    RwIm3DPool            pool;                     /* +0x38 */
} RwIm3DGlobals;                                    /* 0x74 */

// GLOBAL: 0x007591C8
RwModuleInfo _rwIm3DModule;
// GLOBAL: 0x0041AC9C
static RwIm3DGlobals *_rwIm3DGlobals = NULL;

#define RWIM3DGLOBAL(var) (RWPLUGINOFFSET(RwIm3DGlobals, RwEngineInstance, _rwIm3DModule.globalsOffset)->var)

/* NULL: the default */
// FUNCTION: 0x001E1FB0
RxPipeline *RwIm3DSetTransformPipeline(RxPipeline *pipeline)
{
    if (pipeline != NULL) {
        RWIM3DGLOBAL(transformPipeline) = pipeline;
    } else if (RWIM3DGLOBAL(defaultTransformPipeline) != NULL) {
        RWIM3DGLOBAL(transformPipeline) = RWIM3DGLOBAL(defaultTransformPipeline);
    } else {
        RWIM3DGLOBAL(transformPipeline) = NULL;
    }
    return RWIM3DGLOBAL(transformPipeline);
}

/* pipeline NULL: back to the default one for the type; the result is the pipeline now set, or NULL for an unknown type */
// FUNCTION: 0x001E1FF0
RxPipeline *RwIm3DSetRenderPipeline(RxPipeline *pipeline, RwPrimitiveType primType)
{
    if (pipeline != NULL) {
        switch (primType) {
        case rwPRIMTYPETRILIST:
            RWIM3DGLOBAL(renderPipelines).triList = pipeline;
            return pipeline;
        case rwPRIMTYPETRIFAN:
            RWIM3DGLOBAL(renderPipelines).triFan = pipeline;
            return pipeline;
        case rwPRIMTYPETRISTRIP:
            RWIM3DGLOBAL(renderPipelines).triStrip = pipeline;
            return pipeline;
        case rwPRIMTYPELINELIST:
            RWIM3DGLOBAL(renderPipelines).lineList = pipeline;
            return pipeline;
        case rwPRIMTYPEPOLYLINE:
            RWIM3DGLOBAL(renderPipelines).polyLine = pipeline;
            return pipeline;
        case rwPRIMTYPEPOINTLIST:
            RWIM3DGLOBAL(renderPipelines).pointList = pipeline;
            return pipeline;
        default:
            RWERROR((E_RW_INVIMMEDIATETYPE, primType));
            break;
        }
    } else {
        switch (primType) {
        case rwPRIMTYPETRILIST:
            if (RWIM3DGLOBAL(defaultRenderPipelines).triList != NULL) {
                RWIM3DGLOBAL(renderPipelines).triList = RWIM3DGLOBAL(defaultRenderPipelines).triList;
            } else {
                RWIM3DGLOBAL(renderPipelines).triList = NULL;
            }
            return RWIM3DGLOBAL(renderPipelines).triList;
        case rwPRIMTYPETRIFAN:
            if (RWIM3DGLOBAL(defaultRenderPipelines).triFan != NULL) {
                RWIM3DGLOBAL(renderPipelines).triFan = RWIM3DGLOBAL(defaultRenderPipelines).triFan;
            } else {
                RWIM3DGLOBAL(renderPipelines).triFan = NULL;
            }
            return RWIM3DGLOBAL(renderPipelines).triFan;
        case rwPRIMTYPETRISTRIP:
            if (RWIM3DGLOBAL(defaultRenderPipelines).triStrip != NULL) {
                RWIM3DGLOBAL(renderPipelines).triStrip = RWIM3DGLOBAL(defaultRenderPipelines).triStrip;
            } else {
                RWIM3DGLOBAL(renderPipelines).triStrip = NULL;
            }
            return RWIM3DGLOBAL(defaultRenderPipelines).triStrip;
        case rwPRIMTYPELINELIST:
            if (RWIM3DGLOBAL(defaultRenderPipelines).lineList != NULL) {
                RWIM3DGLOBAL(renderPipelines).lineList = RWIM3DGLOBAL(defaultRenderPipelines).lineList;
            } else {
                RWIM3DGLOBAL(renderPipelines).lineList = NULL;
            }
            return RWIM3DGLOBAL(defaultRenderPipelines).lineList;
        case rwPRIMTYPEPOLYLINE:
            if (RWIM3DGLOBAL(defaultRenderPipelines).polyLine != NULL) {
                RWIM3DGLOBAL(renderPipelines).polyLine = RWIM3DGLOBAL(defaultRenderPipelines).polyLine;
            } else {
                RWIM3DGLOBAL(renderPipelines).polyLine = NULL;
            }
            return RWIM3DGLOBAL(defaultRenderPipelines).polyLine;
        case rwPRIMTYPEPOINTLIST:
            if (RWIM3DGLOBAL(defaultRenderPipelines).pointList != NULL) {
                RWIM3DGLOBAL(renderPipelines).pointList = RWIM3DGLOBAL(defaultRenderPipelines).pointList;
            } else {
                RWIM3DGLOBAL(renderPipelines).pointList = NULL;
            }
            return RWIM3DGLOBAL(defaultRenderPipelines).pointList;
        default:
            RWERROR((E_RW_INVIMMEDIATETYPE, primType));
            break;
        }
    }
    return NULL;
}

// FUNCTION: 0x001E21D0
void *_rwIm3DClose(void *instance, RwInt32 offset, RwInt32 size)
{
    _rwIm3DDestroyPlatformRenderPipelines(&RWIM3DGLOBAL(defaultRenderPipelines));
    _rwIm3DDestroyPlatformTransformPipeline(&RWIM3DGLOBAL(defaultTransformPipeline));
    _rwIm3DModule.numInstances--;
    return instance;
}

// FUNCTION: 0x001E2210
void *_rwIm3DOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    RwBool ok;

    _rwIm3DModule.globalsOffset = offset;
    _rwIm3DGlobals = RWPLUGINOFFSET(RwIm3DGlobals, RwEngineInstance, _rwIm3DModule.globalsOffset);
    _rwIm3DModule.numInstances++;
    memset(_rwIm3DGlobals, 0, sizeof(RwIm3DGlobals));
    ok = _rwIm3DCreatePlatformTransformPipeline(&RWIM3DGLOBAL(defaultTransformPipeline));
    if (ok) {
        ok = _rwIm3DCreatePlatformRenderPipelines(&RWIM3DGLOBAL(defaultRenderPipelines));
    }
    if (ok) {
        return instance;
    }
    _rwIm3DClose(instance, offset, size);
    return NULL;
}
