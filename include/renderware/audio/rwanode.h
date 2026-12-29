/*
 * RenderWare Audio: the nodes of a stream's graph.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 *
 * A node is an object that makes, changes or plays buffers: a stream source (reads the file), a WMA source (decodes), a wave source, a
 * fan-out (one output for each substream). Each has an RwaNodeData as the first private data, which the functions of rwanode.c work on, and
 * implements the node interface (state, output, reset). The node that needs data asks the one in front of it: two nodes are connected by
 * giving the front one the address of the other's RwaNodeOutput, and it writes there which function of its gives a buffer.
 */
#ifndef RENDERWARE_AUDIO_RWANODE_H
#define RENDERWARE_AUDIO_RWANODE_H

#include "renderware/audio/rwaobject.h"

/* a place in a stream: which segment, and where in it */
typedef struct RwaBufferPosition {
    union {
        const RwUUID *uuid;
        RwChar       *name;
        RwUInt32      index;
    } segment;                          /* +0x00 */
    RwUInt32 segmentKind;               /* +0x04, rwaPOSITIONSEGMENT* */
    union {
        RwReal   seconds;
        RwUInt32 samples;
    } offset;                           /* +0x08 */
    RwUInt32 offsetKind;                /* +0x0C, rwaPOSITIONOFFSET* */
} RwaBufferPosition;                    /* 0x10 */

#define rwaPOSITIONSEGMENTNAME   1
#define rwaPOSITIONSEGMENTUUID   2
#define rwaPOSITIONSEGMENTINDEX  3
#define rwaPOSITIONOFFSETSECONDS 1
#define rwaPOSITIONOFFSETSAMPLES 2

struct RwaBufferDesc;

/* a buffer goes back to the node that gave it */
typedef struct RwaBufferRelease {
    void (*function)(struct RwaBufferDesc *buffer, void *data);     /* +0x00 */
    void  *data;                        /* +0x04 */
} RwaBufferRelease;                     /* 0x08 */

/* what one node gives the next */
typedef struct RwaBufferDesc {
    RwUInt32                flags;      /* +0x00, rwaBUFFERFLAG* */
    void                   *data;       /* +0x04 */
    RwUInt32                size;       /* +0x08, bytes; the wave source does not look at it */
    RwaBufferPosition      *position;   /* +0x0C, of its first sample */
    const RwaBufferRelease *release;    /* +0x10 */
} RwaBufferDesc;                        /* 0x14 */

#define rwaBUFFERFLAGLAST 8             /* nothing follows */

#define RwaBufferDescRelease(buffer) ((buffer)->release->function((buffer), (buffer)->release->data))

/* how a node asks the one in front of it for the next buffer; NULL if none is ready */
typedef void *(*RwaNodeOutputFn)(RwaObject *object, void *data);

/* the connected output of the node in front */
typedef struct RwaNodeOutput {
    RwaObject      *object;             /* +0x00, that node */
    RwaNodeOutputFn function;           /* +0x04, NULL after construction; a class that gives buffers sets its own when it is connected */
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
    rwaNODEREQUESTPLAY = 2,
    rwaNODEREQUESTPAUSE = 3
} RwaNodeRequest;

/* The wave source shows what the numbers mean (WaveSourceEndFrame, 0x207F70) */
typedef enum RwaNodeState {
    rwaNODESTATEDEAD = 1,               /* _rwaNodeUpdate leaves it alone */
    rwaNODESTATEIDLE = 2,               /* after construction */
    rwaNODESTATESTOPPED = 3,
    rwaNODESTATEFILLING = 4,            /* silent, but takes buffers: before the start and in a pause */
    rwaNODESTATEPAUSED = 5,             /* and all buffers are full */
    rwaNODESTATEPLAYING = 6,
    rwaNODESTATESTARVED = 7,            /* plays on, but the node in front has no buffer */
    rwaNODESTATESTOPPING = 8,
    rwaNODESTATEENDING = 9              /* the last buffer has been taken and still plays */
} RwaNodeState;

typedef struct RwaNodeData {
    RwaImplementation *implementation;  /* +0x00, of the node interface; W _rwaNodeConstruct */
    RwLLLink           link;            /* +0x04, in a list of the engine that made the node; W 0 */
    RwInt32            numInputs;       /* +0x0C, 1 if the parameter is negative; nobody reads it. A stream source gives 0 */
    RwaNodeOutput      output;          /* +0x10, that of the node in front: where this one gets its buffers */
    RwInt32            numOutputs;      /* +0x1C, the same; a wave source gives 0 */
    RwUInt32           request;         /* +0x20, RwaNodeRequest */
    RwInt32            frame;           /* +0x24, W ++ _rwaNodeUpdate; the fan-out does nothing while it is 0. While the engine
                                           builds the graph: the number of the substream; then it sets 1 */
    RwUInt32           state;           /* +0x28, RwaNodeState */
    RwaNodeCallBack   *callBack;        /* +0x2C, called at the end of _rwaNodeUpdate */
} RwaNodeData;                          /* 0x30 */

/* what all node classes begin with */
typedef struct RwaNode {
    RwaObject   object;                 /* +0x00 */
    RwaNodeData node;                   /* +0x28, object.data points here */
} RwaNode;                              /* 0x58 */

struct RwaStreamHeader;                 /* rwastream.h */

typedef struct RwaNodeParams {
    RwInt32          numInputs;         /* +0x00, -1 = 1 */
    RwInt32          numOutputs;        /* +0x04, -1 = 1 */
    struct RwaStreamHeader *header;     /* +0x08, NULL by default; the splitter of stream/rwastreamfanout.c needs it */
    RwUInt32         numBuffers;        /* +0x0C, 1 by default */
    RwaNodeCallBack *callBack;          /* +0x10 */
    RwaMallocFn      mallocFn;          /* +0x14, R _rwaNodeConstruct for the implementation */
    RwUInt32         hint;              /* +0x18, second argument of mallocFn */
} RwaNodeParams;                        /* 0x1C, node classes have their own behind it */

/* rows of the node interface */
#define rwaNODESETSTATE  0
#define rwaNODESETOUTPUT 1
#define rwaNODERESET     2
#define rwaNODEGETSTATE  0
#define rwaNODEGETOUTPUT 1

/* what a node class takes (RwaClass.pinTable). The last two members mean something else for a source (kind 3): the formats it gives
   (const RwaWaveFormatRange **) and their number; the engine compares those in 0x2006E0 */
struct RwaWaveFormatRange;
typedef struct RwaNodePins {
    RwUInt32                        kind;       /* +0x00, 1: formats, 3 (the stream source): names of file types */
    union {
        struct RwaWaveFormatRange **formats;
        RwChar                    **fileTypes;
    } list;                                     /* +0x04 */
    RwUInt32                        numFormats; /* +0x08 */
    RwUInt32                        rateBits;   /* +0x0C, how exactly the class can set a voice's sample rate, 32 for the wave source; 0: not at all */
    RwUInt32                        cost;       /* +0x10, of a class of wave sources: when a converter is needed, the engine means to take the
                                                   cheapest class (0x2011B0) */
} RwaNodePins;                                  /* 0x14 */

/* where a node's own memory comes from; the nodes that need more than their private data have a pointer to one in the parameters */
typedef struct RwaNodeAllocator {
    void   *(*mallocFn)(size_t size, RwUInt32 hint);    /* +0x00 */
    void    (*freeFn)(void *mem, void *data);           /* +0x04 */
    void     *data;                     /* +0x08, second argument of both */
    RwUInt32  pad0C;                    /* +0x0C, 0 */
} RwaNodeAllocator;                     /* 0x10 */

/* {_rwaNodeMalloc, _rwaNodeFree}, the default */
// GLOBAL: 0x003C29B8
extern RwaNodeAllocator _rwaNodeAllocator;

/* ---- the stream source's interface (stream/rwaifstreamsource.c) and the wave source's (stream/rwaifwavesource.c) ------------------- */

// GLOBAL: 0x0036E8B8
extern const RwUUID rwaUUIDStreamSourceInterface;
// GLOBAL: 0x0036E8C8
extern const RwUUID rwaUUIDStreamSourceSetPosition;     /* RwaStreamSourceSeek */
// GLOBAL: 0x0036E8D8
extern const RwUUID rwaUUIDStreamSourceGetPosition;
// GLOBAL: 0x0036E8E8
extern const RwUUID rwaUUIDStreamSourceSetLooped;
// GLOBAL: 0x0036E8F8
extern const RwUUID rwaUUIDStreamSourceGetLooped;
// GLOBAL: 0x0036E908
extern const RwUUID rwaUUIDStreamSourceGetHeader;       /* RwaStreamHeader * */
// GLOBAL: 0x0036E918
extern const RwUUID rwaUUIDStreamSourceClass;

// GLOBAL: 0x0036E958
extern const RwUUID rwaUUIDWaveSourceInterface;
// GLOBAL: 0x0036E968
extern const RwUUID rwaUUIDWaveSourceSetFrequency;
// GLOBAL: 0x0036E978
extern const RwUUID rwaUUIDWaveSourceGetFrequency;
// GLOBAL: 0x0036E988
extern const RwUUID rwaUUIDWaveSourceSetVolume;
// GLOBAL: 0x0036E998
extern const RwUUID rwaUUIDWaveSourceGetVolume;
// GLOBAL: 0x0036E9A8
extern const RwUUID rwaUUIDWaveSourceGetVoice;          /* RwaStreamGetVoiceParams (rwastream.h) */
// GLOBAL: 0x0036E9B8
extern const RwUUID rwaUUIDWaveSourceGetPosition;       /* RwaBufferPosition * */

/* the value of rwaUUIDStreamSourceSetPosition */
typedef struct RwaStreamSourceSeek {
    RwaBufferPosition *position;        /* +0x00 */
    RwBool             flush;           /* +0x04, throw away what has been read */
} RwaStreamSourceSeek;                  /* 0x08 */

/* rows of the two interfaces; the node's own follow */
#define rwaSTREAMSOURCESETPOSITION  0
#define rwaSTREAMSOURCESETLOOPED    1
#define rwaSTREAMSOURCEGETPOSITION  0
#define rwaSTREAMSOURCEGETLOOPED    1
#define rwaSTREAMSOURCEGETHEADER    2
#define rwaWAVESOURCESETFREQUENCY   0
#define rwaWAVESOURCESETVOLUME      1
#define rwaWAVESOURCEGETFREQUENCY   0
#define rwaWAVESOURCEGETVOLUME      1
#define rwaWAVESOURCEGETVOICE       2
#define rwaWAVESOURCEGETPOSITION    3

// GLOBAL: 0x0036E898
extern const RwUUID rwaUUIDWaveSourceClass;
// GLOBAL: 0x0036E8A8
extern const RwUUID rwaUUIDStreamFanOutClass;

// EXTERN: 0x00208EA0
RwaInterface *_rwaStreamSourceInterfaceOpen(void);
// EXTERN: 0x00208EF0
RwBool        _rwaStreamSourceInterfaceClose(void);
// EXTERN: 0x00209980
RwaInterface *_rwaWaveSourceInterfaceOpen(void);
// EXTERN: 0x002099D0
RwBool        _rwaWaveSourceInterfaceClose(void);

/* a ring of buffer descriptions that a node hands out; R W stream source (2090D0..209590), WMA source (20E640..20F030) */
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
RwaObject     *_rwaNodeConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data);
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
/* the same through _rwaNodeGetStateWord; stands in rwastreamfanout.c (0x208990..) and is also in the wave source's table */
// EXTERN: 0x002089F0
void          *_rwaNodeAttrGetState(RwaObject *object, RwInt32 index, void *value);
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
/* the oldest one; the caller also gives the buffer (0x20910A), which is not looked at */
// EXTERN: 0x00202350
void           _rwaBufferRingRemove(RwaBufferRing *ring, RwaBufferDesc *buffer);
// EXTERN: 0x00202370
RwUInt32       _rwaNodeGetStateWord(const RwaObject *object);
/* target gets its buffers from node: node fills in target's RwaNodeOutput. data is for node's function there */
// EXTERN: 0x00202380
void          *_rwaNodeConnect(RwaNode *node, void *data, RwaNode *target, void *targetData);

/* the classes of nodes that have no header of their own */
// EXTERN: 0x002086D0
RwBool         _rwaStreamFanOutClassClose(void);
// EXTERN: 0x00208E40
RwaClass      *_rwaStreamFanOutClassOpen(void);
// EXTERN: 0x00208F00
RwBool         _rwaStreamSourceClassClose(void);
// EXTERN: 0x00209910
RwaClass      *_rwaStreamSourceClassOpen(void);
/* xbox/rwawmasource.c */
// EXTERN: 0x0020E4B0
RwBool         _rwaWmaSourceClassClose(void);
// EXTERN: 0x0020F8D0
RwaClass      *_rwaWmaSourceClassOpen(void);

// EXTERN: 0x002099E0
RwaInterface  *_rwaNodeInterfaceOpen(void);
// EXTERN: 0x00209A30
RwBool         _rwaNodeInterfaceClose(void);

#endif /* RENDERWARE_AUDIO_RWANODE_H */
