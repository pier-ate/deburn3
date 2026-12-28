/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/p2dep.c: which clusters a pipeline's nodes hand to each other. Going from the
 * last node to the first each node gets the list of the clusters that it and the nodes behind it need; the parts of the pipeline that
 * use the same data of one cluster are joined to a scope, and every scope gets a slot in the packets.
 */
#include <string.h>

#include "renderware/rxpipe.h"

// GLOBAL: 0x0036D340
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/p2dep.c#1 $";

/* Values from the game, names guessed after the conditions; the functions return them as well. */
#define E_RX_MISSINGCLUSTER   0x1D          /* (cluster, node that needs it, node, output's number and name) */
#define E_RX_DUPLICATECLUSTER 0x1E          /* (node, cluster) */
#define E_RX_NULLCLUSTER      0x1F          /* (node, number of the cluster of interest) */
#define E_RX_DEPENDENCIES     0x20          /* no memory */

typedef struct rxReq rxReq;
typedef struct rxReqEntry rxReqEntry;
typedef struct rxScopeTrace rxScopeTrace;

/* the clusters that a node and those behind it need */
struct rxReq {
    RwUInt32        numEntries;
    RwUInt32        maxEntries;
    RwUInt32        assignedSlots;          /* +0x08, a bit for each */
    rxReqEntry     *entries;
    RxPipelineNode *node;                   /* +0x10 */
};                                          /* 0x14 */

struct rxReqEntry {
    RxClusterDefinition *clusterDef;
    RxClusterValidityReq requirement;
    RwUInt32        dependencyCount;        /* +0x08, how many paths into the node bring it */
    rxScopeTrace   *scope;
    rxReqEntry     *scopeNext;              /* +0x10 */
    rxReq          *owner;
    RwUInt32        continuityMask;         /* +0x18, a bit for each output over which it goes on, unchanged or made here */
    RwUInt32        slotIndex;
    RxPipelineNode *originatingNode;        /* +0x20 */
};                                          /* 0x24 */

/* entries that share one cluster's data; a scope that was joined with another hangs on that one's child list */
struct rxScopeTrace {
    rxReqEntry   *entries;
    rxScopeTrace *child;
    rxScopeTrace *next;                     /* +0x08 */
    rxScopeTrace *parent;
};                                          /* 0x10 */

typedef void (*RxPipelineClusterCallBack)(RxClusterDefinition *clusterDef, RwUInt32 index, void *data);

static __inline rxReq *_ReqCreate(RxPipelineNode *node, RwUInt32 maxEntries)
{
    rxReq *req = (rxReq *)StalacTiteAlloc(sizeof(rxReq));

    if (req != NULL) {
        req->entries = (rxReqEntry *)StalacTiteAlloc(maxEntries * sizeof(rxReqEntry));
        if (req->entries != NULL) {
            req->maxEntries = maxEntries;
            req->numEntries = 0;
            req->node = node;
            req->assignedSlots = 0;
            return req;
        }
    }
    return NULL;
}

/* (the name is a guess) */
#define _ReqGetEntry(req, index) (((index) < (req)->numEntries) ? &(req)->entries[(index)] : NULL)

static __inline rxReqEntry *_ReqSearch4Cluster(rxReq *req, RxClusterDefinition *clusterDef)
{
    if (req->numEntries != 0) {
        rxReqEntry *entry = req->entries;
        RwUInt32 i;

        for (i = 0; i < req->numEntries; i++) {
            if (entry->clusterDef == clusterDef) {
                return entry;
            }
            entry++;
        }
    }
    return NULL;
}

// FUNCTION: 0x001EBEA0
static rxReqEntry *_ReqAddEntry(rxReq *req, RxClusterDefinition *clusterDef, RxClusterValidityReq requirement,
                                RwUInt32 dependencyCount, RxPipelineNode *originatingNode)
{
    rxReqEntry *entry = _ReqSearch4Cluster(req, clusterDef);

    if (entry != NULL) {
        if (requirement == rxCLREQ_REQUIRED) {
            entry->requirement = rxCLREQ_REQUIRED;
            entry->originatingNode = originatingNode;
        }
        return entry;
    }

    entry = &req->entries[req->numEntries];
    req->numEntries++;
    entry->clusterDef = clusterDef;
    entry->requirement = requirement;
    entry->dependencyCount = dependencyCount;
    entry->scopeNext = NULL;
    entry->owner = req;
    entry->scope = NULL;
    entry->continuityMask = 0;
    entry->slotIndex = (RwUInt32)-1;
    entry->originatingNode = originatingNode;
    return entry;
}

/* the last one takes its place */
static __inline void _ReqDeleteEntry(rxReq *req, rxReqEntry *entry)
{
    if (entry != &req->entries[req->numEntries - 1]) {
        *entry = req->entries[req->numEntries - 1];
    }
    req->numEntries--;
}

static __inline RwUInt32 _IoSpecSearch4Cluster(RxIoSpec *io, RxClusterDefinition *clusterDef)
{
    RwUInt32 i;

    for (i = 0; i < io->numClustersOfInterest; i++) {
        if (io->clustersOfInterest[i].clusterDef == clusterDef) {
            return i;
        }
    }
    return (RwUInt32)-1;
}

/* what the node does with the cluster at this output (the name is a guess) */
static __inline RxClusterValid _IoSpecGetValidity(RxIoSpec *io, RxOutputSpec *outputSpec, RxClusterDefinition *clusterDef)
{
    RwUInt32 i = _IoSpecSearch4Cluster(io, clusterDef);

    return (i == (RwUInt32)-1) ? outputSpec->allOtherClusters : outputSpec->outputClusters[i];
}

/* a path that brought the cluster is gone; without any left the node and those behind it do not get the cluster */
// FUNCTION: 0x001EBF20
static void _PropDownElimPath(RxPipeline *pipeline, RxPipelineNode *node, RxClusterDefinition *clusterDef)
{
    RxIoSpec *io = &node->nodeDef->io;
    rxReqEntry *entry = _ReqSearch4Cluster(node->topSortData->req, clusterDef);
    RwUInt32 i;

    if (entry != NULL && --entry->dependencyCount == 0) {
        _ReqDeleteEntry(node->topSortData->req, entry);
        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxOutputSpec *outputSpec = &node->nodeDef->io.outputs[i];

                if (_IoSpecGetValidity(io, outputSpec, clusterDef) == rxCLVALID_NOCHANGE) {
                    _PropDownElimPath(pipeline, &pipeline->nodes[node->outputs[i]], clusterDef);
                }
            }
        }
    }
}

/* (the name is a guess) */
static __inline rxScopeTrace *_ScopeTraceGetRoot(rxScopeTrace *scope)
{
    while (scope->parent != NULL) {
        scope = scope->parent;
    }
    return scope;
}

/* joins two scopes; the second one leaves the list (the name is a guess) */
// FUNCTION: 0x001EC040
static void _ScopeTraceMerge(rxScopeTrace **scopes, rxScopeTrace *scope, rxScopeTrace *other)
{
    scope = _ScopeTraceGetRoot(scope);
    other = _ScopeTraceGetRoot(other);
    if (scope != other) {
        rxScopeTrace *tail = scope;

        while (tail->child != NULL) {
            tail = tail->child;
        }
        tail->child = other;
        other->parent = scope;
        while (*scopes != other) {
            scopes = &(*scopes)->next;
        }
        *scopes = (*scopes)->next;
    }
}

/* from the last node to the first: a node's list holds what the nodes behind it need and it hands on, and what it needs itself.
   An optional cluster that an output makes invalid is taken out of the nodes behind it; a required one is an error */
// FUNCTION: 0x001EC0B0
static RwInt32 _PropagateDependenciesAndKillDeadPaths(RxPipeline *pipeline)
{
    RwUInt32 numNodes = pipeline->numNodes;
    RxPipelineNode *node = &pipeline->nodes[pipeline->numNodes - 1];

    do {
        RxNodeDefinition *nodeDef = node->nodeDef;
        RxIoSpec *io = &nodeDef->io;
        RwUInt32 i, j;

        for (i = 0; i < node->nodeDef->io.numClustersOfInterest; i++) {
            RxClusterDefinition *cluster = node->nodeDef->io.clustersOfInterest[i].clusterDef;

            if (cluster == NULL) {
                RWERROR((E_RX_NULLCLUSTER, node->nodeDef->name, i));
                return E_RX_NULLCLUSTER;
            }
            for (j = i + 1; j < node->nodeDef->io.numClustersOfInterest; j++) {
                RxClusterDefinition *other = node->nodeDef->io.clustersOfInterest[j].clusterDef;

                if (cluster == other) {
                    RWERROR((E_RX_DUPLICATECLUSTER, node->nodeDef->name, other->name));
                    return E_RX_DUPLICATECLUSTER;
                }
            }
        }

        node->topSortData->req = _ReqCreate(node, PipelineCalcNumUniqueClusters(pipeline));
        if (node->topSortData->req == NULL) {
            RWERROR((E_RX_DEPENDENCIES));
            return E_RX_DEPENDENCIES;
        }

        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxPipelineNode *outputNode = &pipeline->nodes[node->outputs[i]];
                RxOutputSpec *outputSpec = &node->nodeDef->io.outputs[i];

                for (j = 0; j < outputNode->topSortData->req->numEntries; j++) {
                    rxReqEntry *entry = _ReqGetEntry(outputNode->topSortData->req, j);
                    RxClusterValid validity = _IoSpecGetValidity(io, outputSpec, entry->clusterDef);

                    if (validity == rxCLVALID_NOCHANGE) {
                        if (_ReqAddEntry(node->topSortData->req, entry->clusterDef, entry->requirement, node->topSortData->numIns,
                                         entry->originatingNode) == NULL) {
                            RWERROR((E_RX_DEPENDENCIES));
                            return E_RX_DEPENDENCIES;
                        }
                    } else if (entry->requirement == rxCLREQ_REQUIRED) {
                        if (validity != rxCLVALID_VALID) {
                            RWERROR((E_RX_MISSINGCLUSTER, entry->clusterDef->name, entry->originatingNode->nodeDef->name,
                                     node->nodeDef->name, i, outputSpec->name));
                            return E_RX_MISSINGCLUSTER;
                        }
                    } else if (validity == rxCLVALID_INVALID) {
                        _PropDownElimPath(pipeline, outputNode, entry->clusterDef);
                    }
                }
            }
        }

        for (i = 0; i < io->numClustersOfInterest; i++) {
            if (io->inputRequirements[i] != rxCLREQ_DONTWANT &&
                _ReqAddEntry(node->topSortData->req, io->clustersOfInterest[i].clusterDef, io->inputRequirements[i],
                             node->topSortData->numIns, node) == NULL) {
                RWERROR((E_RX_DEPENDENCIES));
                return E_RX_DEPENDENCIES;
            }
        }

        node--;
    } while (--numNodes != 0);
    return 0;
}

/* adds to each node's list the clusters that it makes for the nodes behind it or always wants present, and fills continuityMask */
// FUNCTION: 0x001EC460
static RwInt32 _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(RxPipeline *pipeline)
{
    RwUInt32 numNodes = pipeline->numNodes;
    RxPipelineNode *node = pipeline->nodes;

    do {
        RxIoSpec *io = &node->nodeDef->io;
        RwUInt32 i, j;

        for (i = 0; i < io->numClustersOfInterest; i++) {
            if (io->clustersOfInterest[i].forcePresent != 0 &&
                _ReqAddEntry(node->topSortData->req, io->clustersOfInterest[i].clusterDef, rxCLREQ_DONTWANT, 1, node) == NULL) {
                RWERROR((E_RX_DEPENDENCIES));
                return E_RX_DEPENDENCIES;
            }
        }

        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxPipelineNode *outputNode = &pipeline->nodes[node->outputs[i]];
                RxOutputSpec *outputSpec = &node->nodeDef->io.outputs[i];

                for (j = 0; j < outputNode->topSortData->req->numEntries; j++) {
                    rxReqEntry *outputEntry = _ReqGetEntry(outputNode->topSortData->req, j);
                    RxClusterValid validity = _IoSpecGetValidity(io, outputSpec, outputEntry->clusterDef);
                    rxReqEntry *entry;

                    if (validity == rxCLVALID_INVALID) {
                        continue;
                    }
                    if (validity != rxCLVALID_NOCHANGE) {
                        entry = _ReqAddEntry(node->topSortData->req, outputEntry->clusterDef, rxCLREQ_DONTWANT, 1, node);
                        if (entry == NULL) {
                            RWERROR((E_RX_DEPENDENCIES));
                            return E_RX_DEPENDENCIES;
                        }
                    } else {
                        entry = _ReqSearch4Cluster(node->topSortData->req, outputEntry->clusterDef);
                    }
                    if (entry != NULL) {
                        entry->continuityMask |= 1 << i;
                    }
                }
            }
        }
        node++;
    } while (--numNodes != 0);
    return 0;
}

static __inline rxScopeTrace *_ScopeTraceCreate(rxScopeTrace **scopes)
{
    rxScopeTrace *scope = (rxScopeTrace *)StalacTiteAlloc(sizeof(rxScopeTrace));

    if (scope != NULL) {
        scope->child = NULL;
        scope->entries = NULL;
        scope->parent = NULL;
        scope->next = *scopes;
        *scopes = scope;
        return scope;
    }
    return NULL;
}

static __inline void _ScopeTraceAddEntry(rxScopeTrace *scope, rxReqEntry *entry)
{
    entry->scopeNext = scope->entries;
    scope->entries = entry;
}

/* joins the entries of one cluster that are connected over outputs to a scope */
// FUNCTION: 0x001EC750
static RwInt32 _TraceClusterScopes(RxPipeline *pipeline, rxScopeTrace **scopes)
{
    RwUInt32 numNodes = pipeline->numNodes;
    RxPipelineNode *node = pipeline->nodes;

    do {
        RwUInt32 i, j;

        /* what does not come from a node in front starts a scope */
        for (i = 0; i < node->topSortData->req->numEntries; i++) {
            rxReqEntry *entry = _ReqGetEntry(node->topSortData->req, i);

            if (entry->scope == NULL) {
                entry->scope = _ScopeTraceCreate(scopes);
                if (entry->scope == NULL) {
                    RWERROR((E_RX_DEPENDENCIES));
                    return E_RX_DEPENDENCIES;
                }
                _ScopeTraceAddEntry(entry->scope, entry);
            }
        }
        for (i = 0; i < node->numOutputs; i++) {
            if (node->outputs[i] != (RwUInt32)-1) {
                RxPipelineNode *outputNode = &pipeline->nodes[node->outputs[i]];

                for (j = 0; j < outputNode->topSortData->req->numEntries; j++) {
                    rxReqEntry *outputEntry = _ReqGetEntry(outputNode->topSortData->req, j);

                    if (outputEntry->requirement != rxCLREQ_DONTWANT) {
                        rxReqEntry *entry = _ReqSearch4Cluster(node->topSortData->req, outputEntry->clusterDef);

                        if (entry != NULL && (entry->continuityMask & (1 << i))) {
                            if (outputEntry->scope == NULL) {
                                _ScopeTraceAddEntry(entry->scope, outputEntry);
                                outputEntry->scope = entry->scope;
                            } else {
                                _ScopeTraceMerge(scopes, outputEntry->scope, entry->scope);
                            }
                        }
                    }
                }
            }
        }
        node++;
    } while (--numNodes != 0);
    return 0;
}

/* each scope gets the first slot after the unbroken row of taken ones in the nodes it goes through */
// FUNCTION: 0x001EC920
static RwInt32 _AssignClusterSlots(RxPipeline *pipeline, rxScopeTrace **scopes)
{
    RwUInt32 numSlots = 0;
    rxScopeTrace *scope;

    for (scope = *scopes; scope != NULL; scope = scope->next) {
        RwUInt32 taken = 0;
        RwUInt32 slot;
        rxScopeTrace *part;
        rxReqEntry *entry;

        part = scope;
        do {
            for (entry = part->entries; entry != NULL; entry = entry->scopeNext) {
                taken |= entry->owner->assignedSlots;
            }
            part = part->child;
        } while (part != NULL);
        slot = 0;
        while (taken & 1) {
            taken >>= 1;
            slot++;
        }
        if (slot >= numSlots) {
            numSlots = slot + 1;
        }
        part = scope;
        do {
            for (entry = part->entries; entry != NULL; entry = entry->scopeNext) {
                entry->slotIndex = slot;
                entry->owner->assignedSlots |= 1 << slot;
            }
            part = part->child;
        } while (part != NULL);
    }
    pipeline->packetNumClusterSlots = numSlots;
    return 0;
}

/* once for each cluster that the scopes use, or only the count (the name is a guess) */
// FUNCTION: 0x001EC9C0
static RwUInt32 _ForAllPipelineClusters(rxScopeTrace *scopes, RxPipelineClusterCallBack callBack, void *data)
{
    RwUInt32 count = 0;
    rxScopeTrace *scope;

    for (scope = scopes; scope != NULL; scope = scope->next) {
        rxScopeTrace *earlier;

        for (earlier = scopes; earlier != scope; earlier = earlier->next) {
            if (earlier->entries->clusterDef == scope->entries->clusterDef) {
                break;
            }
        }
        if (earlier == scope) {
            if (callBack != NULL) {
                callBack(scope->entries->clusterDef, count, data);
            }
            count++;
        }
    }
    return count;
}

/* (the name is a guess, as the next one's) */
// FUNCTION: 0x001ECA20
static RwUInt32 _CountInputRequirements(RxPipeline *pipeline)
{
    RxPipelineNode *node = pipeline->nodes;
    RwUInt32 count = 0;
    RwUInt32 i;

    for (i = 0; i < node->topSortData->req->numEntries; i++) {
        rxReqEntry *entry = _ReqGetEntry(node->topSortData->req, i);

        if (entry->requirement == rxCLREQ_REQUIRED || entry->requirement == rxCLREQ_OPTIONAL) {
            count++;
        }
    }
    return count;
}

/* what the first node needs is what the pipeline needs; sorted by the definition's address */
// FUNCTION: 0x001ECA60
static void _WriteInputRequirements(RxPipeline *pipeline)
{
    RxPipelineNode *node = pipeline->nodes;
    RwUInt32 count = 0;
    RwUInt32 i;

    for (i = 0; i < node->topSortData->req->numEntries; i++) {
        rxReqEntry *entry = _ReqGetEntry(node->topSortData->req, i);

        if (entry->requirement == rxCLREQ_REQUIRED || entry->requirement == rxCLREQ_OPTIONAL) {
            RxPipelineRequiresCluster *required = &pipeline->inputRequirements[count++];

            required->clusterDef = entry->clusterDef;
            required->rqdOrOpt = entry->requirement;
            required->slotIndex = entry->slotIndex;
        }
    }
    pipeline->numInputRequirements = count;
    _rx_rxRadixExchangeSort((RwUInt8 *)pipeline->inputRequirements, count, sizeof(RxPipelineRequiresCluster),
                            offsetof(RxPipelineRequiresCluster, clusterDef), 0, (RwUInt32)-1);
}

/* data: the first of them */
// FUNCTION: 0x001ECAF0
static void _MyEnumPipelineClustersCallBack(RxClusterDefinition *clusterDef, RwUInt32 index, void *data)
{
    RxPipelineCluster *cluster = (RxPipelineCluster *)StalacMiteAlloc(sizeof(RxPipelineCluster));
    RxPipelineCluster **first = (RxPipelineCluster **)data;

    if (*first == NULL) {
        *first = cluster;
    }
    cluster->clusterRef = clusterDef;
    cluster->creationAttributes = clusterDef->defaultAttributes;
}

/* what is left of all this in the unlocked pipeline: see CalcUnlockPersistentMemSize in p2define.c */
// FUNCTION: 0x001ECB20
static RwInt32 _ForAllNodesWriteClusterAllocations(RxPipeline *pipeline, rxScopeTrace *scopes)
{
    RwUInt32 numInputRequirements = _CountInputRequirements(pipeline);
    RwUInt32 numClusters = _ForAllPipelineClusters(scopes, NULL, NULL);
    RxPipelineCluster *clusters;
    RwUInt32 i, j, k, size;
    RwUInt8 *end = (RwUInt8 *)StalacTiteAlloc(0);
    RwUInt8 *start = (RwUInt8 *)StalacMiteAlloc(0);

    memset(start, 0, end - start);

    /* a variable, or the compiler adds up the constants */
    size = (pipeline->packetNumClusterSlots - 1) * sizeof(RxCluster);
    pipeline->embeddedPacket = (RxPacket *)StalacMiteAlloc(size + sizeof(RxPacket));
    pipeline->embeddedPacket->numClusters = (RwUInt16)pipeline->packetNumClusterSlots;
    pipeline->embeddedPacket->pipeline = pipeline;
    pipeline->embeddedPacketState = 0;

    clusters = NULL;
    _ForAllPipelineClusters(scopes, _MyEnumPipelineClustersCallBack, &clusters);

    for (i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNode *node = &pipeline->nodes[i];
        RwUInt32 throughAll;

        if (pipeline->packetNumClusterSlots > 0) {
            node->slotClusterRefs =
                (RxPipelineCluster **)StalacMiteAlloc(pipeline->packetNumClusterSlots * sizeof(RxPipelineCluster *));
        }
        node->slotsContinue = (RwUInt32 *)StalacMiteAlloc((pipeline->packetNumClusterSlots + 1) * sizeof(RwUInt32));
        if (node->nodeDef->io.numClustersOfInterest > 0) {
            node->inputToClusterSlot = (RwUInt32 *)StalacMiteAlloc(node->nodeDef->io.numClustersOfInterest * sizeof(RwUInt32));
        }
        if (node->nodeDef->pipelineNodePrivateDataSize != 0) {
            node->privateData = StalacMiteAlloc((node->nodeDef->pipelineNodePrivateDataSize + 3) & ~3);
        }

        throughAll = (RwUInt32)-1;
        for (j = 0; j < node->topSortData->req->numEntries; j++) {
            RxPipelineCluster *cluster = NULL;
            rxReqEntry *entry = _ReqGetEntry(node->topSortData->req, j);

            for (k = 0; k < numClusters; k++) {
                if (clusters[k].clusterRef == entry->clusterDef) {
                    cluster = &clusters[k];
                    break;
                }
            }
            node->slotClusterRefs[entry->slotIndex] = cluster;
            {
                RwUInt32 slot = entry->slotIndex;

                /* ONLY-MATCHING: both branches are the same and the test leaves no code. It is a second use of `entry` and `j`, which takes EBX
                   away from `pipeline` (rank 66 against 60 of the last loop's `j`). What the original had here is not known. */
                if ((RwUInt32)entry < j) {
                    node->slotsContinue[slot + 1] = entry->continuityMask;
                } else {
                    node->slotsContinue[slot + 1] = entry->continuityMask;
                }
            }
            throughAll &= entry->continuityMask;
        }
        node->slotsContinue[0] = throughAll;

        for (j = 0; j < node->nodeDef->io.numClustersOfInterest; j++) {
            node->inputToClusterSlot[j] = (RwUInt32)-1;
            for (k = 0; k < pipeline->packetNumClusterSlots; k++) {
                if (node->slotClusterRefs[k] != NULL &&
                    node->slotClusterRefs[k]->clusterRef == node->nodeDef->io.clustersOfInterest[j].clusterDef) {
                    node->inputToClusterSlot[j] = k;
                    break;
                }
            }
        }
    }

    if (numInputRequirements > 0) {
        pipeline->inputRequirements =
            (RxPipelineRequiresCluster *)StalacMiteAlloc(numInputRequirements * sizeof(RxPipelineRequiresCluster));
    }
    _WriteInputRequirements(pipeline);
    return 0;
}

/* 0, or the number of an error */
// FUNCTION: 0x001ECD90
RwInt32 _rxChaseDependencies(RxPipeline *pipeline)
{
    rxScopeTrace *scopes = NULL;
    RwInt32 result = _PropagateDependenciesAndKillDeadPaths(pipeline);

    if (result != 0) {
        return result;
    }
    result = _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(pipeline);
    if (result != 0) {
        return result;
    }
    result = _TraceClusterScopes(pipeline, &scopes);
    if (result != 0) {
        return result;
    }
    result = _AssignClusterSlots(pipeline, &scopes);
    if (result != 0) {
        return result;
    }
    return _ForAllNodesWriteClusterAllocations(pipeline, scopes);
}
