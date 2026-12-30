/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/p2core.c: pipelines.
 */
#include <string.h>

#include "renderware/rxheap.h"
#include "renderware/rxpipe.h"

// GLOBAL: 0x0036D120
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/p2core.c#1 $";

#define rwID_PIPEMODULE 0x0409

// GLOBAL: 0x003C0CEC
static RwUInt32 _rxHeapInitialSize = 0x1000;
// GLOBAL: 0x003C0CF0
static RwUInt32 _rxPipelineMaxNodes = 64;
// GLOBAL: 0x003C0CF4
static RwInt32 _rxPipelineFreeListBlockSize = 64;
// GLOBAL: 0x003C0CF8
static RwInt32 _rxPipelineFreeListPreallocBlocks = 1;
// GLOBAL: 0x0041ADD8
static RwFreeList _rxPipelineFreeList = {0};
// GLOBAL: 0x0041ADFC
static RwBool _rxPipelinesOpen = FALSE;
// GLOBAL: 0x0041AE00
static RxHeap *_rxHeapGlobal = NULL;

/* A locked pipeline's nodes, their outputs and their sorting data are three arrays of maxNodesPerPipe elements in one block. */
typedef struct RxNodeOutputs {
    RwUInt32 outputs[RXNODEMAXOUTPUTS];
} RxNodeOutputs;

#define RXPIPELINEOUTPUTS(pipeline)     ((RxNodeOutputs *)((pipeline)->nodes + RXPIPELINEGLOBAL(maxNodesPerPipe)))
#define RXPIPELINETOPSORTDATA(pipeline) ((RxPipelineNodeTopSortData *)(RXPIPELINEOUTPUTS(pipeline) + RXPIPELINEGLOBAL(maxNodesPerPipe)))

// FUNCTION: 0x001E8290
RwBool _rxPipelineClose(void)
{
    if (_rxPipelinesOpen) {
        RwFreeListDestroy(RXPIPELINEGLOBAL(pipesFreeList));
        RXPIPELINEGLOBAL(pipesFreeList) = NULL;
        RxHeapDestroy(_rxHeapGlobal);
        _rxHeapGlobal = NULL;
        _rxPipelinesOpen = FALSE;
    }
    return TRUE;
}

// FUNCTION: 0x001E82F0
RwBool _rxPipelineOpen(void)
{
    if (!_rxPipelinesOpen) {
        _rxHeapGlobal = RxHeapCreate(_rxHeapInitialSize);
        if (_rxHeapGlobal == NULL) {
            return FALSE;
        }
        RXPIPELINEGLOBAL(pipesFreeList) = RwFreeListCreateAndPreallocateSpace(sizeof(RxPipeline), _rxPipelineFreeListBlockSize, 4,
                                                                              _rxPipelineFreeListPreallocBlocks, &_rxPipelineFreeList,
                                                                              rwMEMHINTDUR_GLOBAL | rwID_PIPEMODULE);
        if (RXPIPELINEGLOBAL(pipesFreeList) == NULL) {
            RxHeapDestroy(_rxHeapGlobal);
            _rxHeapGlobal = NULL;
            return FALSE;
        }
        RXPIPELINEGLOBAL(maxNodesPerPipe) = _rxPipelineMaxNodes;
        RxRenderStateVectorSetDefaultRenderStateVector(&RXPIPELINEGLOBAL(defaultRenderState));
        RXPIPELINEGLOBAL(unknown34) = 0;
        RXPIPELINEGLOBAL(unknown30) = 0;
        _rxPipelinesOpen = TRUE;
        return TRUE;
    }
    return FALSE;
}

/* While the pipeline is locked the nodes behind this one move up. */
// FUNCTION: 0x001E83A0
RxPipelineNode *PipelineNodeDestroy(RxPipelineNode *node, RxPipeline *pipeline)
{
    if (!pipeline->locked) {
        if (node->nodeDef->nodeMethods.pipelineNodeTerm) {
            node->nodeDef->nodeMethods.pipelineNodeTerm(node);
        }
        node->nodeDef->InputPipesCnt--;
        if (node->nodeDef->InputPipesCnt == 0) {
            if (node->nodeDef->nodeMethods.nodeTerm) {
                node->nodeDef->nodeMethods.nodeTerm(node->nodeDef);
            }
            if (node->nodeDef->editable) {
                RwFree(node->nodeDef);
                node->nodeDef = NULL;
            }
        }
        if (node->initializationData) {
            RwFree(node->initializationData);
            node->initializationData = NULL;
            node->initializationDataSize = 0;
        }
        memset(node, 0, sizeof(RxPipelineNode));
    } else {
        RwUInt32 nodeNum, i, j;

        if (node->initializationData) {
            RwFree(node->initializationData);
            node->initializationData = NULL;
            node->initializationDataSize = 0;
        }
        if (node->nodeDef->InputPipesCnt == 0 && node->nodeDef->editable) {
            RwFree(node->nodeDef);
            node->nodeDef = NULL;
        }

        nodeNum = node - pipeline->nodes;
        if (nodeNum < pipeline->numNodes - 1) {
            {
                RxNodeOutputs *dst = RXPIPELINEOUTPUTS(pipeline) + nodeNum;
                RxNodeOutputs *src = dst + 1;

                for (i = nodeNum; i < pipeline->numNodes - 1; i++) {
                    memcpy(dst, src, sizeof(RxNodeOutputs));
                    dst = src;
                    src++;
                }
            }
            {
                /* from the first node on, not from nodeNum: so in the original */
                RxPipelineNodeTopSortData *dst = RXPIPELINETOPSORTDATA(pipeline);
                RxPipelineNodeTopSortData *src = dst + 1;

                for (i = nodeNum; i < pipeline->numNodes - 1; i++) {
                    memcpy(dst, src, sizeof(RxPipelineNodeTopSortData));
                    dst = src;
                    src++;
                }
            }
            for (i = nodeNum; i < pipeline->numNodes - 1; i++) {
                memcpy(&pipeline->nodes[i], &pipeline->nodes[i + 1], sizeof(RxPipelineNode));
                pipeline->nodes[i].outputs -= RXNODEMAXOUTPUTS;
                pipeline->nodes[i].topSortData -= 1;
            }
            /* outputs name nodes by number */
            for (i = 0; i < pipeline->numNodes - 1; i++) {
                for (j = 0; j < pipeline->nodes[i].numOutputs; j++) {
                    if (pipeline->nodes[i].outputs[j] >= nodeNum) {
                        if (pipeline->nodes[i].outputs[j] == nodeNum) {
                            pipeline->nodes[i].outputs[j] = (RwUInt32)-1;
                        } else {
                            pipeline->nodes[i].outputs[j]--;
                        }
                    }
                }
            }
        }
    }
    pipeline->numNodes--;
    return node;
}

// FUNCTION: 0x001E85D0
RxPipeline *RxPipelineCreate(void)
{
    RxPipeline *pipeline = (RxPipeline *)RwFreeListAlloc(RXPIPELINEGLOBAL(pipesFreeList), rwMEMHINTDUR_EVENT | rwID_PIPEMODULE);

    if (pipeline != NULL) {
        memset(pipeline, 0, sizeof(RxPipeline));
        pipeline->locked = FALSE;
        return pipeline;
    }
    RWERROR((E_RW_NOMEM, sizeof(RxPipeline)));
    return NULL;
}

// FUNCTION: 0x001E8640
void _rxPipelineDestroy(RxPipeline *pipeline)
{
    if (pipeline != NULL) {
        RxPipelineNode *node = pipeline->nodes;
        RwUInt32 numNodes = pipeline->numNodes;
        RwUInt32 i;

        for (i = 0; i < numNodes; i++) {
            PipelineNodeDestroy(node, pipeline);
            node++;
        }
        pipeline->nodes = NULL;
        if (pipeline->superBlock) {
            RwFree(pipeline->superBlock);
            pipeline->superBlock = NULL;
            pipeline->superBlockSize = 0;
        }
        RwFreeListFree(RXPIPELINEGLOBAL(pipesFreeList), pipeline);
    }
}
