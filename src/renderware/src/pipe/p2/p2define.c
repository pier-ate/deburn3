/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/p2define.c: building pipelines. A locked pipeline is edited in a block with
 * room for the largest number of nodes; unlocking sorts its nodes, works out which clusters they hand on (p2dep.c) and packs it. The
 * file's name is a guess: the game has no $Id string for it.
 */
/*
 * With /O2 alone RxLockedPipeAddFragment has RxLockedPipeAddPath as a call; the game has that expanded and PipelineNode2Index in it as a
 * call. /Ob1 (only what is marked inline is expanded) gives both.
 */
// RWMATCH-FLAGS: /O2 /Ob1 /G6 /arch:SSE
#include <stdarg.h>
#include <string.h>

#include "renderware/rxpipe.h"

#define rwID_PIPEMODULE 0x0409

/* Values from the game, names guessed after the conditions. */
#define E_RX_CYCLE            0x1C          /* the nodes' outputs form a circle */
#define E_RX_NOINPUT          0x22          /* a node that no output leads to */
#define E_RX_BADENTRYPOINT    0x24
#define E_RX_TOOMANYCLUSTERS  0x28
#define E_RX_TOOMANYOUTPUTS   0x29
#define E_RX_TOOMANYNODES     0x2A
#define E_RX_NOTLOCKED        0x34

/* While a pipeline is unlocked its block is filled from both ends. */
typedef struct RxMemoryLimits {
    RwUInt8 *stalactite;                    /* the end of the free part: what is used only during the unlock hangs from the top */
    RwUInt8 *stalagmite;                    /* the start: what stays grows from below */
} RxMemoryLimits;

// GLOBAL: 0x0041B208
static RxMemoryLimits gMemoryLimits = {NULL, NULL};

/* the block of a locked pipeline: maxNodesPerPipe nodes, their outputs, their sorting data */
typedef struct RxNodeOutputs {
    RwUInt32 outputs[RXNODEMAXOUTPUTS];
} RxNodeOutputs;

#define RXPIPELINEOUTPUTS(pipeline) ((RxNodeOutputs *)((pipeline)->nodes + RXPIPELINEGLOBAL(maxNodesPerPipe)))
#define RXPIPELINELOCKEDSIZE                                                      \
    (RXPIPELINEGLOBAL(maxNodesPerPipe) * sizeof(RxPipelineNodeTopSortData) +      \
     (RXPIPELINEGLOBAL(maxNodesPerPipe) * sizeof(RxPipelineNode) + RXPIPELINEGLOBAL(maxNodesPerPipe) * sizeof(RxNodeOutputs)))

// FUNCTION: 0x001EAA00
void *StalacTiteAlloc(RwInt32 size)
{
    size = (size + 3) & ~3;
    gMemoryLimits.stalactite -= size;
    if (gMemoryLimits.stalactite < gMemoryLimits.stalagmite) {
        gMemoryLimits.stalactite += size;
        RWERROR((E_RW_NOMEM, size));
        return NULL;
    }
    return gMemoryLimits.stalactite;
}

// FUNCTION: 0x001EAA60
void *StalacMiteAlloc(RwInt32 size)
{
    size = (size + 3) & ~3;
    gMemoryLimits.stalagmite += size;
    if (gMemoryLimits.stalagmite > gMemoryLimits.stalactite) {
        gMemoryLimits.stalagmite -= size;
        RWERROR((E_RW_NOMEM, size));
        return NULL;
    }
    return gMemoryLimits.stalagmite - size;
}

/* goes through the definitions in the order of their addresses */
// FUNCTION: 0x001EAAC0
RwUInt32 PipelineCalcNumUniqueClusters(RxPipeline *pipeline)
{
    RwUInt32 count = 0;
    RxClusterDefinition *next = NULL;

    for (;;) {
        RxClusterDefinition *previous = next;
        RwUInt32 i, j;

        next = (RxClusterDefinition *)-1;
        for (i = 0; i < pipeline->numNodes; i++) {
            RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;

            for (j = 0; j < nodeDef->io.numClustersOfInterest; j++) {
                RxClusterDefinition *cluster = nodeDef->io.clustersOfInterest[j].clusterDef;

                if (cluster > previous && cluster < next) {
                    next = cluster;
                }
            }
        }
        if (next == (RxClusterDefinition *)-1) {
            break;
        }
        count++;
    }
    return count;
}

#define MOVEPOINTER(type, ptr, displacement)                    \
    if ((ptr) != NULL) {                                        \
        (ptr) = (type)((RwUInt8 *)(ptr) + (displacement));      \
    }

/* a new size for the block, and all pointers into it set right */
// FUNCTION: 0x001EAB30
static RwBool ReallocAndFixupSuperBlock(RxPipeline *pipeline, RwUInt32 newSize)
{
    RwUInt8 *oldBlock = (RwUInt8 *)pipeline->superBlock;
    RwUInt8 *newBlock = (RwUInt8 *)RwRealloc(oldBlock, newSize, rwMEMHINTDUR_GLOBAL | rwMEMHINTFLAG_RESIZABLE | rwID_PIPEMODULE);

    if (newBlock != NULL) {
        RwUInt32 numNodes = pipeline->numNodes;
        RwInt32 displacement = newBlock - oldBlock;
        RwUInt32 i;

        pipeline->superBlock = newBlock;
        pipeline->superBlockSize = newSize;
        pipeline->nodes = (RxPipelineNode *)pipeline->superBlock;
        MOVEPOINTER(RxPacket *, pipeline->embeddedPacket, displacement);
        MOVEPOINTER(RxPipelineRequiresCluster *, pipeline->inputRequirements, displacement);
        for (i = 0; i < numNodes; i++) {
            MOVEPOINTER(RwUInt32 *, pipeline->nodes[i].outputs, displacement);
            MOVEPOINTER(RxPipelineCluster **, pipeline->nodes[i].slotClusterRefs, displacement);
            MOVEPOINTER(RwUInt32 *, pipeline->nodes[i].slotsContinue, displacement);
            MOVEPOINTER(void *, pipeline->nodes[i].privateData, displacement);
            MOVEPOINTER(RwUInt32 *, pipeline->nodes[i].inputToClusterSlot, displacement);
            MOVEPOINTER(RxPipelineNodeTopSortData *, pipeline->nodes[i].topSortData, displacement);
        }
    } else {
        RWERROR((E_RW_NOMEM, newSize));
        return FALSE;
    }
    return TRUE;
}

/* Spreads the nodes, outputs and sorting data to their places in the large block; from the last node down, as the two may overlap. */
// FUNCTION: 0x001EAC40
RwBool LockPipelineExpandData(RxPipeline *dst, RxPipeline *src)
{
    RxNodeOutputs *outputs;
    RxPipelineNodeTopSortData *topSortData;
    RwInt32 i;

    if (dst != src) {
        for (i = (RwInt32)src->numNodes - 1; i >= 0; i--) {
            memcpy(&dst->nodes[i], &src->nodes[i], sizeof(RxPipelineNode));
            dst->nodes[i].slotClusterRefs = NULL;
            dst->nodes[i].slotsContinue = NULL;
            dst->nodes[i].privateData = NULL;
            dst->nodes[i].inputToClusterSlot = NULL;
            if (dst->nodes[i].initializationDataSize > 0) {
                dst->nodes[i].initializationData =
                    RwMalloc(dst->nodes[i].initializationDataSize, rwMEMHINTDUR_EVENT | rwID_PIPEMODULE);
                if (dst->nodes[i].initializationData == NULL) {
                    RWERROR((E_RW_NOMEM, dst->nodes[i].initializationDataSize));
                    return FALSE;
                }
                memcpy(dst->nodes[i].initializationData, src->nodes[i].initializationData, dst->nodes[i].initializationDataSize);
            }
        }
        dst->numNodes = src->numNodes;
    }

    outputs = RXPIPELINEOUTPUTS(dst);
    for (i = (RwInt32)src->numNodes - 1; i >= 0; i--) {
        dst->nodes[i].outputs = outputs[i].outputs;
        if (src->nodes[i].outputs != NULL) {
            memcpy(dst->nodes[i].outputs, src->nodes[i].outputs, sizeof(RxNodeOutputs));
        }
    }

    topSortData = (RxPipelineNodeTopSortData *)(outputs + RXPIPELINEGLOBAL(maxNodesPerPipe));
    for (i = 0; (RwUInt32)i < src->numNodes; i++) {
        topSortData[i].numIns = 0;
        topSortData[i].numInsVisited = 0;
        topSortData[i].req = NULL;
        dst->nodes[i].topSortData = &topSortData[i];
    }
    return TRUE;
}

/* what stays of an unlocked pipeline behind its nodes and outputs: see _ForAllNodesWriteClusterAllocations in p2dep.c */
// FUNCTION: 0x001EAE10
static RwUInt32 CalcUnlockPersistentMemSize(RxPipeline *pipeline, RwUInt32 numClusters)
{
    RwUInt32 size = 0;
    RwUInt32 i;

    size += numClusters * sizeof(RxPipelineCluster);
    size += numClusters * sizeof(RxPipelineRequiresCluster);
    size += pipeline->numNodes * numClusters * sizeof(RxPipelineCluster *);
    size += pipeline->numNodes * (numClusters + 1) * sizeof(RwUInt32);
    for (i = 0; i < pipeline->numNodes; i++) {
        const RxPipelineNode *node = &pipeline->nodes[i];

        if (node->nodeDef->pipelineNodePrivateDataSize != 0) {
            size += node->nodeDef->pipelineNodePrivateDataSize;
        }
        size += node->nodeDef->io.numClustersOfInterest * sizeof(RwUInt32);
    }
    size = (numClusters - 1) * sizeof(RxCluster) + sizeof(RxPacket) + size;
    return size;
}

// FUNCTION: 0x001EAE60
static RwBool _NodeCreate(RxPipeline *pipeline, RxPipelineNode *node, RxNodeDefinition *nodeDef)
{
    RwBool result = TRUE;
    RwUInt32 n = nodeDef->io.numOutputs;

    memset(node, 0, sizeof(RxPipelineNode));
    if (n > RXNODEMAXOUTPUTS) {
        RWERROR((E_RX_TOOMANYOUTPUTS));
        result = FALSE;
    }
    if (nodeDef->io.numClustersOfInterest > 32) {
        RWERROR((E_RX_TOOMANYCLUSTERS));
        result = FALSE;
    }
    if (n >= RXPIPELINEGLOBAL(maxNodesPerPipe)) {
        RWERROR((E_RX_TOOMANYNODES));
        result = FALSE;
    }
    if (result) {
        RwUInt32 *outputs;
        RxPipelineNodeTopSortData *topSortData;

        outputs = RXPIPELINEOUTPUTS(pipeline)[pipeline->numNodes].outputs;
        node->outputs = outputs;
        node->numOutputs = n;
        for (n = 0; n < node->numOutputs; n++) {
            *outputs = (RwUInt32)-1;
            outputs++;
        }
        topSortData = (RxPipelineNodeTopSortData *)(RXPIPELINEOUTPUTS(pipeline) + RXPIPELINEGLOBAL(maxNodesPerPipe));
        topSortData += pipeline->numNodes;
        topSortData->numIns = 0;
        topSortData->numInsVisited = 0;
        topSortData->req = NULL;
        node->topSortData = topSortData;
        node->initializationData = NULL;
        node->initializationDataSize = 0;
        node->nodeDef = nodeDef;
        pipeline->numNodes++;
    }
    return result;
}

/* counts for every node how many outputs lead to it */
// FUNCTION: 0x001EAF90
static void PipelineTallyInputs(RxPipeline *pipeline)
{
    RxPipelineNode *node = pipeline->nodes;
    RwUInt32 i, j;

    for (i = 0; i < pipeline->numNodes; i++) {
        if (node->nodeDef != NULL) {
            node->topSortData->numInsVisited = 0;
            node->topSortData->numIns = 0;
        }
        node++;
    }
    node = pipeline->nodes;
    for (i = 0; i < pipeline->numNodes; i++) {
        if (node->nodeDef != NULL && node->numOutputs != 0) {
            RwUInt32 *output = node->outputs;

            j = node->numOutputs;
            do {
                if (*output != (RwUInt32)-1) {
                    pipeline->nodes[*output].topSortData->numIns++;
                }
                output++;
            } while (--j != 0);
        }
        node++;
    }
}

typedef struct RxTopSortState {
    RxPipeline *pipeline;
    RwUInt32    sortedCount;
} RxTopSortState;

/* Puts the node at the end of the sorted ones, then every node behind it whose other inputs are all sorted already. */
// FUNCTION: 0x001EB000
static void PipelineTopSort(RxTopSortState *state, RwUInt32 nodeIndex)
{
    RxPipelineNode *node;
    RwUInt32 i = state->sortedCount;
    RwUInt32 j = nodeIndex;

    if (i != j) {
        RwUInt32 *outputsI, *outputsJ;
        RxPipelineNodeTopSortData *topSortDataI, *topSortDataJ, tempData;
        RxPipelineNode tempNode;
        RwUInt32 k, l;

        /* The outputs and the sorting data have their fixed places: swap the contents, keep the pointers. */
        outputsI = state->pipeline->nodes[i].outputs;
        outputsJ = state->pipeline->nodes[j].outputs;
        for (k = 0; k < RXNODEMAXOUTPUTS; k++) {
            RwUInt32 temp = outputsI[k];

            outputsI[k] = outputsJ[k];
            outputsJ[k] = temp;
        }
        state->pipeline->nodes[i].outputs = outputsJ;
        state->pipeline->nodes[j].outputs = outputsI;

        topSortDataI = state->pipeline->nodes[i].topSortData;
        topSortDataJ = state->pipeline->nodes[j].topSortData;
        tempData = *topSortDataI;
        *topSortDataI = *topSortDataJ;
        *topSortDataJ = tempData;
        state->pipeline->nodes[i].topSortData = topSortDataJ;
        state->pipeline->nodes[j].topSortData = topSortDataI;

        tempNode = state->pipeline->nodes[i];
        state->pipeline->nodes[i] = state->pipeline->nodes[j];
        state->pipeline->nodes[j] = tempNode;

        for (k = 0; k < state->pipeline->numNodes; k++) {
            node = &state->pipeline->nodes[k];
            for (l = 0; l < node->numOutputs; l++) {
                if (node->outputs[l] == i) {
                    node->outputs[l] = j;
                } else if (node->outputs[l] == j) {
                    node->outputs[l] = i;
                }
            }
        }
    }

    node = &state->pipeline->nodes[state->sortedCount];
    state->sortedCount++;
    if (node->numOutputs != 0) {
        for (i = 0; i < node->numOutputs; i++) {
            RwUInt32 next = node->outputs[i];

            if (next != (RwUInt32)-1) {
                RxPipelineNode *nextNode = &state->pipeline->nodes[next];

                nextNode->topSortData->numInsVisited++;
                if (nextNode->topSortData->numIns == nextNode->topSortData->numInsVisited) {
                    PipelineTopSort(state, next);
                }
            }
        }
    }
}

// FUNCTION: 0x001EB1E0
static RwUInt32 PipelineNode2Index(RxPipeline *pipeline, RxPipelineNode *node)
{
    RwUInt32 index = node - pipeline->nodes;

    if (&pipeline->nodes[index] == node && index < pipeline->numNodes) {
        return index;
    }
    return (RwUInt32)-1;
}

// FUNCTION: 0x001EB210
static RxPipeline *PipelineUnlockTopSort(RxPipeline *pipeline)
{
    RxTopSortState state;
    RwUInt32 i;

    state.pipeline = pipeline;
    state.sortedCount = 0;
    PipelineTallyInputs(pipeline);
    if (pipeline->nodes[pipeline->entryPoint].topSortData->numIns != 0) {
        RWERROR((E_RX_BADENTRYPOINT));
        return NULL;
    }
    for (i = 0; i < pipeline->numNodes; i++) {
        if (i != pipeline->entryPoint && pipeline->nodes[i].topSortData->numIns == 0) {
            RWERROR((E_RX_NOINPUT));
            return NULL;
        }
    }
    PipelineTopSort(&state, pipeline->entryPoint);
    for (i = 0; i < pipeline->numNodes; i++) {
        if (pipeline->nodes[i].topSortData->numIns != pipeline->nodes[i].topSortData->numInsVisited) {
            RWERROR((E_RX_CYCLE));
            return NULL;
        }
    }
    pipeline->entryPoint = 0;
    return pipeline;
}

/* (the name is 3.7's) */
static __inline RwUInt32 CalcNodesOutputsCompactedMemSize(RxPipeline *pipeline)
{
    RwUInt32 size = pipeline->numNodes * sizeof(RxPipelineNode);
    RwUInt32 i;

    for (i = 0; i < pipeline->numNodes; i++) {
        size += pipeline->nodes->numOutputs * sizeof(RwUInt32);     /* the first node's each time: so in the original */
    }
    return size;
}

/* makes the pipeline ready to run: sorts the nodes, packs their data, finds the clusters' slots (p2dep.c), shrinks the block and
   calls the nodes' init and config functions. On a failure the pipeline stays locked and the result is NULL */
// FUNCTION: 0x001EB320
RxPipeline *RxLockedPipeUnlock(RxLockedPipe *pipeline)
{
    if (pipeline != NULL && pipeline->locked) {
        if (pipeline->numNodes != 0) {
            RwUInt32 numUniqueClusters, startSize, topSortSize, chaseSize, endSize;
            RwUInt32 totalOutputs = 0;
            RwUInt32 doneNodes = 0;
            RwBool error = FALSE;
            RxNodeOutputs *outputs;
            RwUInt32 *newOutputs;
            RxPipelineNodeTopSortData *topSortData, *newTopSortData;
            RwInt32 i;

            if (pipeline->entryPoint >= pipeline->numNodes || pipeline->nodes[pipeline->entryPoint].nodeDef == NULL) {
                RWERROR((E_RX_BADENTRYPOINT));
                return NULL;
            }

            numUniqueClusters = PipelineCalcNumUniqueClusters(pipeline);
            topSortSize = RXPIPELINELOCKEDSIZE;
            chaseSize = RXPIPELINEGLOBAL(maxNodesPerPipe) * sizeof(RxPipelineNodeTopSortData);
            chaseSize += CalcNodesOutputsCompactedMemSize(pipeline);
            /* a requirement list for each node, with an entry of 0x24 and a scope of 0x10 bytes for each cluster (p2dep.c) */
            chaseSize = pipeline->numNodes * 0x14 +
                        pipeline->numNodes * numUniqueClusters * 0x24 +
                        pipeline->numNodes * numUniqueClusters * 0x10 +
                        chaseSize;
            chaseSize += CalcUnlockPersistentMemSize(pipeline, numUniqueClusters);
            startSize = topSortSize;
            if (chaseSize > startSize) {
                startSize = chaseSize;
            }
            if (startSize > pipeline->superBlockSize && !ReallocAndFixupSuperBlock(pipeline, startSize)) {
                return NULL;
            }

            gMemoryLimits.stalactite = (RwUInt8 *)pipeline->superBlock + startSize;
            gMemoryLimits.stalagmite = NULL;
            pipeline = PipelineUnlockTopSort(pipeline);
            if (pipeline == NULL) {
                return NULL;
            }

            /* the sorting data up to the end of the block, the outputs down to the nodes */
            outputs = RXPIPELINEOUTPUTS(pipeline);
            topSortData = (RxPipelineNodeTopSortData *)(outputs + RXPIPELINEGLOBAL(maxNodesPerPipe));
            topSortData += pipeline->numNodes - 1;
            newTopSortData = (RxPipelineNodeTopSortData *)((RwUInt8 *)pipeline->superBlock + startSize);
            newTopSortData--;
            for (i = pipeline->numNodes - 1; i >= 0; i--) {
                memcpy(newTopSortData, topSortData, sizeof(RxPipelineNodeTopSortData));
                pipeline->nodes[i].topSortData = newTopSortData;
                topSortData--;
                newTopSortData--;
            }
            newOutputs = (RwUInt32 *)&pipeline->nodes[pipeline->numNodes];
            for (i = 0; (RwUInt32)i < pipeline->numNodes; i++) {
                if (pipeline->nodes[i].numOutputs == 0) {
                    pipeline->nodes[i].outputs = NULL;
                } else {
                    memcpy(newOutputs, outputs, pipeline->nodes[i].numOutputs * sizeof(RwUInt32));
                    pipeline->nodes[i].outputs = newOutputs;
                }
                outputs++;
                newOutputs += pipeline->nodes[i].numOutputs;
                totalOutputs += pipeline->nodes[i].numOutputs;
            }
            /* from the old place of the outputs on, not from the new one: so in the original */
            gMemoryLimits.stalagmite = (RwUInt8 *)((RwUInt32 *)outputs + totalOutputs);
            gMemoryLimits.stalactite = (RwUInt8 *)topSortData;

            if (_rxChaseDependencies(pipeline) != 0) {
                return NULL;
            }
            endSize = gMemoryLimits.stalagmite - (RwUInt8 *)pipeline->superBlock;
            if (!ReallocAndFixupSuperBlock(pipeline, endSize)) {
                goto relock;
            }
            for (i = 0; (RwUInt32)i < pipeline->numNodes; i++) {
                pipeline->nodes[i].topSortData = NULL;
            }

            for (i = (RwInt32)pipeline->numNodes - 1; i >= 0; i--) {
                RxPipelineNode *node = &pipeline->nodes[i];
                RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;

                if (nodeDef->InputPipesCnt++ == 0) {
                    if (nodeDef->nodeMethods.nodeInit != NULL) {
                        if (!nodeDef->nodeMethods.nodeInit(nodeDef)) {
                            doneNodes = (pipeline->numNodes - 1) - (RwUInt32)i;
                            error = TRUE;
                            break;
                        }
                    }
                }
                if (nodeDef->nodeMethods.pipelineNodeInit != NULL) {
                    if (!nodeDef->nodeMethods.pipelineNodeInit(node)) {
                        nodeDef->InputPipesCnt--;
                        if (nodeDef->InputPipesCnt == 0) {
                            if (nodeDef->nodeMethods.nodeTerm != NULL) {
                                nodeDef->nodeMethods.nodeTerm(nodeDef);
                            }
                        }
                        doneNodes = (pipeline->numNodes - 1) - (RwUInt32)i;
                        error = TRUE;
                        break;
                    }
                }
            }

            if (!error) {
                for (i = (RwInt32)pipeline->numNodes - 1; i >= 0; i--) {
                    RxPipelineNode *node = &pipeline->nodes[i];
                    RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;

                    if (nodeDef->nodeMethods.pipelineNodeConfig != NULL) {
                        if (!nodeDef->nodeMethods.pipelineNodeConfig(node, pipeline)) {
                            doneNodes = pipeline->numNodes;
                            error = TRUE;
                            break;
                        }
                    }
                }
            }

            if (error) {
                for (i = (pipeline->numNodes - 1) - (doneNodes - 1); (RwUInt32)i < pipeline->numNodes; i++) {
                    RxPipelineNode *node = &pipeline->nodes[i];
                    RxNodeDefinition *nodeDef = pipeline->nodes[i].nodeDef;

                    if (nodeDef->nodeMethods.pipelineNodeTerm != NULL) {
                        nodeDef->nodeMethods.pipelineNodeTerm(node);
                    }
                    nodeDef->InputPipesCnt--;
                    if (nodeDef->InputPipesCnt == 0) {
                        if (nodeDef->nodeMethods.nodeTerm != NULL) {
                            nodeDef->nodeMethods.nodeTerm(nodeDef);
                        }
                    }
                }
                goto relock;
            }
        }

        pipeline->locked = FALSE;
        return pipeline;
    }
    if (pipeline == NULL) {
        RWERROR((E_RW_NULLP));
    } else {
        RWERROR((E_RX_NOTLOCKED));
    }
    return NULL;

relock:
    LockPipelineExpandData(pipeline, pipeline);
    return NULL;
}

/* makes the pipeline editable: gives it a block with room for the most nodes and calls the term functions of the nodes it has */
// FUNCTION: 0x001EB6F0
RxLockedPipe *RxPipelineLock(RxPipeline *pipeline)
{
    if (!pipeline->locked) {
        RwUInt32 size = RXPIPELINELOCKEDSIZE;
        RwUInt32 i;

        if (pipeline->nodes != NULL) {
            if (size > pipeline->superBlockSize && !ReallocAndFixupSuperBlock(pipeline, size)) {
                return NULL;
            }
            if (!LockPipelineExpandData(pipeline, pipeline)) {
                return NULL;
            }
        } else {
            pipeline->superBlock = RwMalloc(size, rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rwID_PIPEMODULE);
            if (pipeline->superBlock == NULL) {
                RWERROR((E_RW_NOMEM, size));
                return NULL;
            }
            pipeline->superBlockSize = size;
            pipeline->nodes = (RxPipelineNode *)pipeline->superBlock;
        }
        pipeline->locked = TRUE;
        if (pipeline->nodes != NULL) {
            for (i = 0; i < pipeline->numNodes; i++) {
                RxNodeMethods *methods = &pipeline->nodes[i].nodeDef->nodeMethods;

                if (methods->pipelineNodeTerm != NULL) {
                    methods->pipelineNodeTerm(&pipeline->nodes[i]);
                }
                pipeline->nodes[i].nodeDef->InputPipesCnt--;
                if (pipeline->nodes[i].nodeDef->InputPipesCnt == 0 && methods->nodeTerm != NULL) {
                    methods->nodeTerm(pipeline->nodes[i].nodeDef);
                }
                pipeline->nodes[i].slotClusterRefs = NULL;
            }
        }
    }
    return pipeline;
}

/* The next three are public functions in RenderWare; the game has them only expanded in the one below. */
static __inline RwUInt32 *RxPipelineNodeFindOutputByIndex(RxPipelineNode *node, RwUInt32 outputIndex)
{
    if (node != NULL && node->nodeDef != NULL && outputIndex < node->numOutputs) {
        return &node->outputs[outputIndex];
    }
    return NULL;
}

static __inline RxPipelineNode *RxPipelineNodeFindInput(RxPipelineNode *node)
{
    if (node != NULL && node->nodeDef != NULL) {
        return node;
    }
    return NULL;
}

static __inline RxPipeline *RxLockedPipeAddPath(RxLockedPipe *pipeline, RwUInt32 *output, RxPipelineNode *input)
{
    if (pipeline != NULL && pipeline->locked && output != NULL && *output == (RwUInt32)-1 && input != NULL &&
        input->nodeDef != NULL) {
        RwUInt32 inputIndex = PipelineNode2Index(pipeline, input);

        if (inputIndex != (RwUInt32)-1) {
            *output = inputIndex;
            return pipeline;
        }
    }
    return NULL;
}

/* adds the nodes (the list ends with NULL), each connected to the first output of the one before; all or none */
// FUNCTION: 0x001EB800
RxLockedPipe *RxLockedPipeAddFragment(RxLockedPipe *pipeline, RwUInt32 *firstIndex, RxNodeDefinition *nodeDef0, ...)
{
    if (pipeline != NULL && pipeline->locked) {
        va_list args;
        RxNodeDefinition *nodeDef;
        RwUInt32 count = 0;

        va_start(args, nodeDef0);
        nodeDef = nodeDef0;
        while (nodeDef != NULL) {
            count++;
            nodeDef = va_arg(args, RxNodeDefinition *);
        }
        va_end(args);
        if (count != 0) {
            RxPipelineNode *previous = NULL;
            RwUInt32 firstNode, created;

            if (pipeline->numNodes + count > RXPIPELINEGLOBAL(maxNodesPerPipe)) {
                RWERROR((E_RX_TOOMANYNODES));
                return NULL;
            }

            firstNode = pipeline->numNodes;
            created = 0;
            va_start(args, nodeDef0);
            nodeDef = nodeDef0;
            while (nodeDef != NULL) {
                RxPipelineNode *node = &pipeline->nodes[firstNode + created];

                if (!_NodeCreate(pipeline, node, nodeDef)) {
                    break;
                }
                if (previous != NULL &&
                    RxLockedPipeAddPath(pipeline, RxPipelineNodeFindOutputByIndex(previous, 0),
                                        RxPipelineNodeFindInput(node)) == NULL) {
                    PipelineNodeDestroy(node, pipeline);
                    break;
                }
                previous = node;
                created++;
                nodeDef = va_arg(args, RxNodeDefinition *);
            }
            va_end(args);

            if (created == count) {
                if (firstIndex != NULL) {
                    *firstIndex = firstNode;
                }
                return pipeline;
            }
            while (created-- != 0) {
                PipelineNodeDestroy(&pipeline->nodes[created + firstNode], pipeline);
            }
        }
    } else {
        if (pipeline == NULL) {
            RWERROR((E_RW_NULLP));
        } else {
            RWERROR((E_RX_NOTLOCKED));
        }
    }
    return NULL;
}
