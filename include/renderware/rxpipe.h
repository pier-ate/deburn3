/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: the pipelines (rwsdk/src/pipe/p2). Only what the linked files need.
 */
#ifndef RENDERWARE_RXPIPE_H
#define RENDERWARE_RXPIPE_H

#include "rwcore.h"
#include "rwrender.h"

extern RwInt32 _rxPipelineGlobalsOffset;    /* of the pipelines' globals in the engine block */

typedef struct RxPipelineNode RxPipelineNode;
typedef struct RxPipelineNodeParam RxPipelineNodeParam;
typedef struct RxPipelineRequiresCluster RxPipelineRequiresCluster;
typedef struct RxPacket RxPacket;
typedef struct RxNodeDefinition RxNodeDefinition;
typedef struct RxPipeline RxPipeline;

#define RXNODEMAXOUTPUTS 32

typedef struct RxNodeMethods {
    RwBool   (*nodeBody)(RxPipelineNode *self, const RxPipelineNodeParam *params);
    RwBool   (*nodeInit)(RxNodeDefinition *self);
    void     (*nodeTerm)(RxNodeDefinition *self);
    RwBool   (*pipelineNodeInit)(RxPipelineNode *self);
    void     (*pipelineNodeTerm)(RxPipelineNode *self);
    RwBool   (*pipelineNodeConfig)(RxPipelineNode *self, RxPipeline *pipeline);
    RwUInt32 (*configMsgHandler)(RxPipelineNode *self, RwUInt32 msg, RwUInt32 intparam, void *ptrparam);
} RxNodeMethods;

/* what a node needs of a cluster */
typedef enum RxClusterValidityReq {
    rxCLREQ_DONTWANT = 0, rxCLREQ_REQUIRED = 1, rxCLREQ_OPTIONAL = 2,
    rxCLUSTERVALIDITYREQFORCEENUMSIZEINT = 0x7FFFFFFF
} RxClusterValidityReq;

/* what a node leaves of a cluster at an output */
typedef enum RxClusterValid {
    rxCLVALID_NOCHANGE = 0, rxCLVALID_VALID = 1, rxCLVALID_INVALID = 2,
    rxCLUSTERVALIDFORCEENUMSIZEINT = 0x7FFFFFFF
} RxClusterValid;

/* a kind of data that packets carry through a pipeline, one array per cluster */
typedef struct RxClusterDefinition {
    RwChar       *name;
    RwUInt32      defaultStride;
    RwUInt32      defaultAttributes;                    /* +0x08 */
    const RwChar *attributeSet;
} RxClusterDefinition;                                  /* 0x10 */

typedef struct RxClusterRef {
    RxClusterDefinition *clusterDef;
    RwInt32              forcePresent;
    RwUInt32             reserved;
} RxClusterRef;                                         /* 0x0C */

typedef struct RxOutputSpec {
    RwChar         *name;
    RxClusterValid *outputClusters;                     /* one for each cluster of interest */
    RxClusterValid  allOtherClusters;
} RxOutputSpec;                                         /* 0x0C */

/* a cluster as one pipeline uses it */
typedef struct RxPipelineCluster {
    RxClusterDefinition *clusterRef;
    RwUInt32             creationAttributes;
} RxPipelineCluster;                                    /* 0x08 */

/* a cluster that has to be in a packet that enters the pipeline */
struct RxPipelineRequiresCluster {
    RxClusterDefinition *clusterDef;
    RxClusterValidityReq rqdOrOpt;
    RwUInt32             slotIndex;
};                                                      /* 0x0C */

typedef struct RxCluster {
    RwUInt16           flags;
    RwUInt16           stride;
    void              *data;
    void              *currentData;
    RwUInt32           numAlloced;
    RwUInt32           numUsed;                         /* +0x10 */
    RxPipelineCluster *clusterRef;
    RwUInt32           attributes;
} RxCluster;                                            /* 0x1C */

struct RxPacket {
    RwUInt16            flags;
    RwUInt16            numClusters;
    RxPipeline         *pipeline;
    RwUInt32           *inputToClusterSlot;             /* +0x08 */
    RwUInt32           *slotsContinue;
    RxPipelineCluster **slotClusterRefs;                /* +0x10 */
    RxCluster           clusters[1];                    /* +0x14, one for each slot */
};                                                      /* 0x30 */

typedef struct RxIoSpec {
    RwUInt32              numClustersOfInterest;
    RxClusterRef         *clustersOfInterest;
    RxClusterValidityReq *inputRequirements;            /* one for each cluster of interest */
    RwUInt32              numOutputs;
    RxOutputSpec         *outputs;
} RxIoSpec;

struct RxNodeDefinition {
    RwChar       *name;
    RxNodeMethods nodeMethods;                          /* +0x04 */
    RxIoSpec      io;                                   /* +0x20 */
    RwUInt32      pipelineNodePrivateDataSize;          /* +0x34 */
    RwInt32       editable;                             /* +0x38, made at run time: freed with its last pipeline */
    RwInt32       InputPipesCnt;                        /* +0x3C, how many nodes of unlocked pipelines are made from it */
};                                                      /* 0x40 */

typedef struct RxPipelineNodeTopSortData {
    RwUInt32 numIns, numInsVisited;
    struct rxReq *req;                                  /* the clusters the node needs (p2dep.c) */
} RxPipelineNodeTopSortData;

struct RxPipelineNode {
    RxNodeDefinition *nodeDef;
    RwUInt32          numOutputs;
    RwUInt32         *outputs;                          /* +0x08, the numbers of the nodes behind, -1: none */
    RxPipelineCluster **slotClusterRefs;                /* +0x0C, one for each slot of a packet */
    RwUInt32         *slotsContinue;                    /* +0x10, one per slot after one for all; bit n: goes on through output n */
    void             *privateData;
    RwUInt32         *inputToClusterSlot;               /* +0x18 */
    RxPipelineNodeTopSortData *topSortData;             /* +0x1C */
    void             *initializationData;               /* +0x20 */
    RwUInt32          initializationDataSize;
};                                                      /* 0x28 */

struct RxPipeline {
    RwBool         locked;
    RwUInt32        numNodes;
    RxPipelineNode *nodes;
    RwUInt32        packetNumClusterSlots;              /* +0x0C */
    RwInt32         embeddedPacketState;                /* +0x10 */
    RxPacket       *embeddedPacket;
    RwUInt32        numInputRequirements;               /* +0x18 */
    RxPipelineRequiresCluster *inputRequirements;
    void           *superBlock;                         /* +0x20 */
    RwUInt32        superBlockSize;
    RwUInt32        entryPoint;
    RwUInt32        pluginId;                           /* +0x2C, which plugin instances for it: the "rights" in streams */
    RwUInt32        pluginData;                         /* +0x30 */
};                                                      /* 0x34 */

typedef RxPipeline RxLockedPipe;

/* ---- render state of a packet (p2renderstate.c) ------------------------------------------------------------------- */

/* RwShadeMode, RwBlendFunction, RwTextureAddressMode, RwTextureFilterMode, RwFogType: rwrender.h */

typedef enum RxRenderStateFlag {
    rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE = 1, rxRENDERSTATEFLAG_ZTESTENABLE = 2, rxRENDERSTATEFLAG_ZWRITEENABLE = 4
} RxRenderStateFlag;

typedef struct RxRenderStateVector {
    RwUInt32             Flags;
    RwShadeMode          ShadeMode;
    RwBlendFunction      SrcBlend;              /* +0x08 */
    RwBlendFunction      DestBlend;
    RwRaster            *TextureRaster;         /* +0x10 */
    RwTextureAddressMode AddressModeU;
    RwTextureAddressMode AddressModeV;          /* +0x18 */
    RwTextureFilterMode  FilterMode;
    RwRGBA               BorderColor;           /* +0x20 */
    RwFogType            FogType;
    RwRGBA               FogColor;              /* +0x28 */
} RxRenderStateVector;                          /* 0x2C */

RxRenderStateVector *RxRenderStateVectorSetDefaultRenderStateVector(RxRenderStateVector *rsvp);

/* the pipelines' part of the engine block, from _rxPipelineGlobalsOffset on */
typedef struct RxPipelineGlobals {
    RwFreeList *pipesFreeList;
    RxRenderStateVector defaultRenderState;             /* +0x04 */
    RwUInt32    unknown30, unknown34;                   /* +0x30, set to 0 when the pipelines open */
    RwUInt32    maxNodesPerPipe;                        /* +0x38 */
    RxPipeline *currentAtomicPipeline;                  /* +0x3C */
    RxPipeline *currentWorldSectorPipeline;             /* +0x40 */
    RxPipeline *currentMaterialPipeline;                /* +0x44 */
    RxPipeline *genericAtomicPipeline;                  /* +0x48 */
    RxPipeline *genericWorldSectorPipeline;             /* +0x4C */
    RxPipeline *genericMaterialPipeline;                /* +0x50 */
    RxPipeline *platformAtomicPipeline;                 /* +0x54 */
    RxPipeline *platformWorldSectorPipeline;            /* +0x58 */
    RxPipeline *platformMaterialPipeline;               /* +0x5C */
} RxPipelineGlobals;

#define RXPIPELINEGLOBAL(var) (RWPLUGINOFFSET(RxPipelineGlobals, RwEngineInstance, _rxPipelineGlobalsOffset)->var)

RwBool _rxPipelineOpen(void);
RwBool _rxPipelineClose(void);

RxPipeline   *RxPipelineCreate(void);
void          _rxPipelineDestroy(RxPipeline *pipeline);
RxLockedPipe *RxPipelineLock(RxPipeline *pipeline);
RxLockedPipe *RxLockedPipeAddFragment(RxLockedPipe *pipeline, RwUInt32 *firstIndex, RxNodeDefinition *nodeDef0, ...);
RxPipeline   *RxLockedPipeUnlock(RxLockedPipe *pipeline);

/* between p2core.c, p2define.c, p2dep.c and p2resort.c */
RxPipelineNode *PipelineNodeDestroy(RxPipelineNode *node, RxPipeline *pipeline);
void    *StalacTiteAlloc(RwInt32 size);
void    *StalacMiteAlloc(RwInt32 size);
RwUInt32 PipelineCalcNumUniqueClusters(RxPipeline *pipeline);
RwInt32  _rxChaseDependencies(RxPipeline *pipeline);
void     _rx_rxRadixExchangeSort(RwUInt8 *base, RwUInt32 numEntries, RwUInt32 entrySize, RwUInt32 keyOffset,
                                 RwUInt32 keyLowerBound, RwUInt32 keyUpperBound);

/* ---- immediate mode (baim3d.c, xbox/im3dpipe.c) ------------------------------------------------------------------- */

typedef struct RwIm3DRenderPipelines {
    RxPipeline *triList, *triFan, *triStrip, *lineList, *polyLine, *pointList;
} RwIm3DRenderPipelines;

RxPipeline *RwIm3DSetTransformPipeline(RxPipeline *pipeline);
RxPipeline *RwIm3DSetRenderPipeline(RxPipeline *pipeline, RwPrimitiveType primType);

RwBool _rwIm3DCreatePlatformTransformPipeline(RxPipeline **globalPipe);
void   _rwIm3DDestroyPlatformTransformPipeline(RxPipeline **globalPipe);
RwBool _rwIm3DCreatePlatformRenderPipelines(RwIm3DRenderPipelines *globalPipes);
void   _rwIm3DDestroyPlatformRenderPipelines(RwIm3DRenderPipelines *globalPipes);

/* ---- node definitions (xbox/node*.c) ------------------------------------------------------------------------------ */

/* "ImmInstance.csl"; the function's name is a guess */
// EXTERN: 0x001EBE80
RxNodeDefinition *RxNodeDefinitionGetXboxImmInstance(void);
/* "XboxSubmitNoLight.csl" */
// EXTERN: 0x001EBE90
RxNodeDefinition *RxNodeDefinitionGetXboxSubmitNoLight(void);

#endif
