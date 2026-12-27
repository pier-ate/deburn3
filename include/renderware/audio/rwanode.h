/*
 * RenderWare Audio: the nodes of a stream's graph.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * A node is an object that makes, changes or plays buffers: a stream source (reads the file), a WMA source (decodes), a wave source, a
 * mixer. Each has an RwaNodeData as the first private data, which the functions of rwanode.c work on, and implements the node interface
 * (state, output). Two nodes are connected by giving the one the address of the other's RwaNodeOutput.
 */
#ifndef RENDERWARE_AUDIO_RWANODE_H
#define RENDERWARE_AUDIO_RWANODE_H

#include "renderware/audio/rwaobject.h"

/* what a node calls to pass a buffer on */
typedef void *(*RwaNodeOutputFn)(RwaObject *object, void *data);

typedef struct RwaNodeOutput {
    RwaObject      *object;             /* +0x00 */
    RwaNodeOutputFn function;           /* +0x04, one that returns 0 while nothing is connected */
    void           *data;               /* +0x08 */
} RwaNodeOutput;                        /* 0x0C */

/* the value of the node interface's attribute "output" */
typedef struct RwaNodeConnection {
    void          *data;                /* +0x00 */
    RwaNodeOutput *output;              /* +0x04 */
} RwaNodeConnection;                    /* 0x08 */

typedef void (*RwaNodeCallBackFn)(RwaObject *object, void *data);

typedef struct RwaNodeCallBack {
    RwaNodeCallBackFn function;         /* +0x00 */
    void             *data;             /* +0x04 */
} RwaNodeCallBack;                      /* 0x08 */

typedef enum RwaNodeRequest {
    rwaNODEREQUESTSTOP = 1,             /* the value after construction */
    rwaNODEREQUESTPAUSE = 2,
    rwaNODEREQUESTPLAY = 3
} RwaNodeRequest;

typedef enum RwaNodeState {
    rwaNODESTATEDEAD = 1,               /* _rwaNodeUpdate leaves it alone */
    rwaNODESTATEIDLE = 2,               /* after construction */
    rwaNODESTATESTOPPED = 3,
    rwaNODESTATESTARTING = 4,
    rwaNODESTATEPLAYING = 5,
    rwaNODESTATEPAUSED = 6,
    rwaNODESTATESTOPPING = 8
} RwaNodeState;

typedef struct RwaNodeData {
    RwaImplementation *implementation;  /* +0x00, of the node interface; W _rwaNodeInitialize */
    RwUInt32           pad04;           /* +0x04, W 0 */
    RwUInt32           pad08;           /* +0x08, W 0 */
    RwInt32            numInputs;       /* +0x0C, 1 if the parameter is negative; meaning not checked */
    RwaNodeOutput      output;          /* +0x10 */
    RwInt32            numOutputs;      /* +0x1C, the same */
    RwUInt32           request;         /* +0x20, RwaNodeRequest */
    RwUInt32           frame;           /* +0x24, W ++ _rwaNodeUpdate */
    RwUInt32           state;           /* +0x28, RwaNodeState */
    RwaNodeCallBack   *callBack;        /* +0x2C, called at the end of _rwaNodeUpdate */
} RwaNodeData;                          /* 0x30 */

/* what all node classes begin with */
typedef struct RwaNode {
    RwaObject   object;                 /* +0x00 */
    RwaNodeData node;                   /* +0x28, object.data points here */
} RwaNode;                              /* 0x58 */

typedef struct RwaNodeParams {
    RwInt32          numInputs;         /* +0x00, -1 = 1 */
    RwInt32          numOutputs;        /* +0x04, -1 = 1 */
    RwUInt32         param08;           /* +0x08, 0 by default */
    RwUInt32         param0C;           /* +0x0C, 1 by default */
    RwaNodeCallBack *callBack;          /* +0x10 */
    RwaMallocFn      mallocFn;          /* +0x14, R _rwaNodeInitialize for the implementation */
    RwUInt32         hint;              /* +0x18, second argument of mallocFn */
} RwaNodeParams;                        /* 0x1C, node classes have their own behind it */

/* rows of the node interface */
#define rwaNODESETSTATE  0
#define rwaNODESETOUTPUT 1
#define rwaNODERESET     2
#define rwaNODEGETSTATE  0
#define rwaNODEGETOUTPUT 1

/* a ring of buffer descriptions between two nodes; R W wave source (2090D0..209590), WMA source (20E640..20F030) */
typedef struct RwaBufferDesc {
    RwUInt32 flags;                     /* +0x00, 8 is cleared when it is given out */
    RwUInt32 pad04[4];                  /* +0x04, meanings not known yet */
} RwaBufferDesc;                        /* 0x14 */

typedef struct RwaBufferRing {
    RwUInt8        first;               /* +0x00 */
    RwUInt8        count;               /* +0x01 */
    RwUInt8        pad02;               /* +0x02, W 0 */
    RwUInt8        size;                /* +0x03 */
    RwaBufferDesc *entries;             /* +0x04 */
} RwaBufferRing;                        /* 0x08 */

// EXTERN: 0x00201FB0
void          *_rwaNodeMalloc(size_t size, RwUInt32 hint);
// EXTERN: 0x00201FC0
void           _rwaNodeFree(void *mem, void *data);
// EXTERN: 0x00201FD0
RwaObject     *_rwaNodeInitialize(RwaObject *object, RwaObject *parent, const RwaNodeParams *params);
// EXTERN: 0x00202050
void           _rwaNodeUpdate(RwaObject *object);
// EXTERN: 0x002020A0
void           _rwaNodeReset(RwaObject *object);
// EXTERN: 0x002020F0
void          *_rwaNodeDefaultParams(void *unused, RwaNodeParams *params);
// EXTERN: 0x00202120
void           _rwaNodeDeinitialize(RwaObject *object, void *callBack, void *data);
// EXTERN: 0x00202130
void          *_rwaNodeGetState(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x00202150
void          *_rwaNodeSetState(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x002021C0
void          *_rwaNodeSetOutput(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x002021E0
void          *_rwaNodeGetOutput(RwaObject *object, RwInt32 index, void *value);
// EXTERN: 0x002021F0
void          *_rwaNodeOutputCall(const RwaNodeOutput *output);
// EXTERN: 0x00202210
void          *_rwaImplementationSet(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot, void *value);
// EXTERN: 0x00202240
void          *_rwaImplementationGet(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot, void *value);
// EXTERN: 0x00202270
RwUInt32       _rwaImplementationGetWord(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot);
// EXTERN: 0x002022A0
void          *_rwaImplementationSetWord(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot, RwUInt32 value);
// EXTERN: 0x002022C0
RwUInt32       _rwaImplementationGetWordCall(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot);
// EXTERN: 0x002022F0
RwaBufferRing *_rwaBufferRingInitialize(RwaBufferRing *ring, RwaBufferDesc *entries, RwUInt8 size);
// EXTERN: 0x00202310
RwaBufferDesc *_rwaBufferRingAdd(RwaBufferRing *ring);
// EXTERN: 0x00202350
void           _rwaBufferRingRemove(RwaBufferRing *ring);
// EXTERN: 0x00202370
RwUInt32       _rwaNodeGetStateWord(const RwaObject *object);
/* node's output := target's */
// EXTERN: 0x00202380
void          *_rwaNodeConnect(RwaNode *node, void *data, RwaNode *target, void *targetData);

// EXTERN: 0x002099E0
RwaInterface  *_rwaNodeInterfaceOpen(void);
// EXTERN: 0x00209A30
RwBool         _rwaNodeInterfaceClose(void);

#endif /* RENDERWARE_AUDIO_RWANODE_H */
