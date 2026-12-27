/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/xbox: the two nodes of the immediate mode pipelines. The object file has
 * no $Id; this file is named after the second node, and the first may come from a file of its own.
 *
 * Written from the game's code. Names are descriptive.
 */
#include "renderware/rxpipe.h"
#include "renderware/xbdriver.h"

/* the vertices of RwIm3DTransform, as the game's code fills them */
typedef struct RwIm3DVertex {
    RwV3d    objVertex;
    RwV3d    objNormal;                     /* +0x0C */
    RwUInt32 color;                         /* +0x18, a D3DCOLOR */
    RwReal   u, v;                          /* +0x1C */
} RwIm3DVertex;                             /* 0x24 */

#define rwIM3D_VERTEXUV 1

/* the same data as RwIm3DPool in baim3d.c, split where this file splits it */
typedef struct NoLightState {
    RwUInt32        flags;                  /* rwIM3D_* */
    const RwMatrix *ltm;                    /* +0x04, NULL: identity */
    RwUInt32        unknown08[6];
    RxPipeline     *pipeline;               /* +0x20 */
    RwPrimitiveType primType;               /* +0x24 */
    const RwUInt16 *indices;                /* +0x28, NULL: the vertices in their order */
    RwUInt32        numIndices;             /* +0x2C */
} NoLightState;                             /* 0x30 */

typedef struct NoLightPool {
    RwUInt16            numVertices;
    const RwIm3DVertex *vertices;           /* +0x04 */
    RwUInt32            stride;
    NoLightState        state;              /* +0x0C */
} NoLightPool;                              /* 0x3C */

struct RxPipelineNodeParam {
    void *dataParam;                        /* what RxPipelineExecute was given */
};

static RwBool _rxXbSubmitNoLightNode(RxPipelineNode *self, const RxPipelineNodeParam *params);
static RwBool _rxXbImmInstanceNode(RxPipelineNode *self, const RxPipelineNodeParam *params);

/* by RwPrimitiveType */
// GLOBAL: 0x003C0D00
static D3DPRIMITIVETYPE primTypes[] = {
    (D3DPRIMITIVETYPE)0, D3DPT_LINELIST, D3DPT_LINESTRIP, D3DPT_TRIANGLELIST, D3DPT_TRIANGLESTRIP, D3DPT_TRIANGLEFAN,
};

// GLOBAL: 0x003C0D18
static RwChar immInstanceName[] = "ImmInstance.csl";
// GLOBAL: 0x003C0D28
static RxNodeDefinition nodeImmInstance = {
    immInstanceName,
    { _rxXbImmInstanceNode, NULL, NULL, NULL, NULL, NULL, NULL },
    { 0, NULL, NULL, 0, NULL },
    0, FALSE, 0
};

// GLOBAL: 0x003C0D68
static RwChar submitNoLightName[] = "XboxSubmitNoLight.csl";
// GLOBAL: 0x003C0D80
static RxNodeDefinition nodeSubmitNoLight = {
    submitNoLightName,
    { _rxXbSubmitNoLightNode, NULL, NULL, NULL, NULL, NULL, NULL },
    { 0, NULL, NULL, 0, NULL },
    0, FALSE, 0
};

/* from RwIm3DTransform to the drawing calls */
// GLOBAL: 0x0041B210
static const NoLightPool *pool = NULL;

/* the device's vertices, without and with texture coordinates; the floats are copied as whole numbers */
typedef struct NoLightVertex {
    DWORD x, y, z, color;
} NoLightVertex;

typedef struct NoLightVertexUV {
    DWORD x, y, z, color, u, v;
} NoLightVertexUV;

/* more vertices than this many bytes go through a vertex buffer instead of the push buffer */
#define NOLIGHTMAXPUSHSIZE 0x2000

// FUNCTION: 0x001EB9F0
// NONMATCHING: right size; in the two loops that fill the vertex buffer the counter goes up behind both pointers in the game, between them
// in ours. Tried: about 100 forms of the loops (counter up and down, order of the three increments, comma expressions, while and for).
static RwBool _rxXbSubmitNoLightNode(RxPipelineNode *self, const RxPipelineNodeParam *params)
{
    const NoLightState *state = &pool->state;
    const RwMatrix     *ltm = state->ltm;
    D3DMATRIX world;
    RwUInt32  stride, size, i;
    DWORD     vertexShader;
    RwBool    indexed;

    if (ltm != NULL && !(ltm->flags & rwMATRIXINTERNALIDENTITY)) {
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
    } else {
        world._11 = 1.0f;
        world._12 = 0.0f;
        world._13 = 0.0f;
        world._14 = 0.0f;
        world._21 = 0.0f;
        world._22 = 1.0f;
        world._23 = 0.0f;
        world._24 = 0.0f;
        world._31 = 0.0f;
        world._32 = 0.0f;
        world._33 = 1.0f;
        world._34 = 0.0f;
        world._41 = 0.0f;
        world._42 = 0.0f;
        world._43 = 0.0f;
        world._44 = 1.0f;
    }
    D3DDevice_SetTransform(D3DTS_WORLD, &world);

    RwXbSetRenderStateMacro(D3DRS_LIGHTING, FALSE);
    RwXbSetPixelShader(0);
    RwXbSetStageStateMacro(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    RwXbSetStageStateMacro(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    RwXbSetStageStateMacro(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetStageStateMacro(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);

    if (state->flags & rwIM3D_VERTEXUV) {
        vertexShader = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;
        stride = sizeof(RwV3d) + sizeof(D3DCOLOR) + 2 * sizeof(RwReal);
    } else {
        vertexShader = D3DFVF_XYZ | D3DFVF_DIFFUSE;
        stride = sizeof(RwV3d) + sizeof(D3DCOLOR);
    }
    RwXbSetVertexShader(vertexShader);

    if (state->indices != NULL && state->numIndices > 0) {
        indexed = TRUE;
    } else {
        indexed = FALSE;
    }
    size = pool->numVertices * stride;

    if (!indexed && size < NOLIGHTMAXPUSHSIZE) {
        DWORD              *push;
        const RwIm3DVertex *vertex;

        size /= sizeof(DWORD);
        RwXbFlushRenderStates();
        push = D3DDevice_BeginPush(3 + size + 2);
        *push++ = D3DPUSH_ENCODE(D3DPUSH_SET_BEGIN_END, 1);
        *push++ = primTypes[state->primType];
        *push++ = D3DPUSH_ENCODE(D3DPUSH_NOINCREMENT_FLAG | D3DPUSH_INLINE_ARRAY, size);

        if (state->flags & rwIM3D_VERTEXUV) {
            vertex = pool->vertices;
            for (i = 0; i < pool->numVertices; i++) {
                push[0] = *(const DWORD *)&vertex->objVertex.x;
                push[1] = *(const DWORD *)&vertex->objVertex.y;
                push[2] = *(const DWORD *)&vertex->objVertex.z;
                push[3] = vertex->color;
                push[4] = *(const DWORD *)&vertex->u;
                push[5] = *(const DWORD *)&vertex->v;
                vertex++;
                push += 6;
            }
        } else {
            vertex = pool->vertices;
            for (i = 0; i < pool->numVertices; i++) {
                push[0] = *(const DWORD *)&vertex->objVertex.x;
                push[1] = *(const DWORD *)&vertex->objVertex.y;
                push[2] = *(const DWORD *)&vertex->objVertex.z;
                push[3] = vertex->color;
                vertex++;
                push += 4;
            }
        }

        *push++ = D3DPUSH_ENCODE(D3DPUSH_SET_BEGIN_END, 1);
        *push++ = 0;
        D3DDevice_EndPush(push);
    } else {
        void               *mem = RwXbVertexBufferLockDynamic(size);
        const RwIm3DVertex *vertex;

        if (state->flags & rwIM3D_VERTEXUV) {
            NoLightVertexUV *dest = (NoLightVertexUV *)mem;

            vertex = pool->vertices;
            for (i = 0; i < pool->numVertices; i++) {
                dest[i].x = *(const DWORD *)&vertex->objVertex.x;
                dest[i].y = *(const DWORD *)&vertex->objVertex.y;
                dest[i].z = *(const DWORD *)&vertex->objVertex.z;
                dest[i].color = vertex->color;
                dest[i].u = *(const DWORD *)&vertex->u;
                dest[i].v = *(const DWORD *)&vertex->v;
                vertex++;
            }
        } else {
            NoLightVertex *dest = (NoLightVertex *)mem;

            vertex = pool->vertices;
            for (i = 0; i < pool->numVertices; i++) {
                dest[i].x = *(const DWORD *)&vertex->objVertex.x;
                dest[i].y = *(const DWORD *)&vertex->objVertex.y;
                dest[i].z = *(const DWORD *)&vertex->objVertex.z;
                dest[i].color = vertex->color;
                vertex++;
            }
        }

        RwXbVertexBufferSetStreamSource(stride);
        if (indexed) {
            RwXbDrawIndexedPrimitive(primTypes[state->primType], state->numIndices, state->indices);
        } else {
            RwXbDrawPrimitive(primTypes[state->primType], 0, pool->numVertices);
        }
    }
    return TRUE;
}

// FUNCTION: 0x001EBE60
static RwBool _rxXbImmInstanceNode(RxPipelineNode *self, const RxPipelineNodeParam *params)
{
    pool = (const NoLightPool *)params->dataParam;
    return TRUE;
}

// FUNCTION: 0x001EBE80
RxNodeDefinition *RxNodeDefinitionGetXboxImmInstance(void)
{
    return &nodeImmInstance;
}

// FUNCTION: 0x001EBE90
RxNodeDefinition *RxNodeDefinitionGetXboxSubmitNoLight(void)
{
    return &nodeSubmitNoLight;
}
