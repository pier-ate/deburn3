/*
 * RenderWare Audio, streams: the engine of a stream. It opens the file with a stream source, builds the graph of nodes behind it when the
 * header is there, and carries out the commands of the object (stream/rwastream.c) once a frame.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <stddef.h>
#include "renderware/rwcore.h"
#include "renderware/audio/rwathread.h"
#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwawavesource.h"
#include "renderware/audio/rwauuid.h"

/* the interface of the nodes that make one format of another */
// GLOBAL: 0x0036E928
extern const RwUUID rwaUUIDConverterInterface;

/* the lists of the engine go through the two words behind a node's implementation */
#define NodeGetLink(theNode)    ((RwLLLink *)&(theNode)->node.pad04)
#define NodeFromLink(theLink)   ((RwaNode *)((RwUInt8 *)(theLink) - offsetof(RwaNode, node.pad04)))
/* while the graph is built, a wave source has the number of its substream there */
#define NodeSubstream(theNode)  ((theNode)->node.frame)

/* what stream source and wave source begin with */
typedef struct EngineNode {
    RwaNode            node;            /* +0x00 */
    RwaImplementation *implementation;  /* +0x58, of the class's own interface */
} EngineNode;

typedef struct EngineSource {
    EngineNode    base;                 /* +0x00 */
    RwaFileStream file;                 /* +0x5C */
} EngineSource;

#define NodeGetImplementation(node) (((EngineNode *)(node))->implementation)

/* the stream source's parameters (stream/rwastreamsource.c) */
typedef struct EngineSourceParams {
    RwaNodeParams       node;           /* +0x00 */
    void             *(*mallocFn)(size_t size, void *data);     /* +0x1C */
    void              (*freeFn)(void *mem, void *data);         /* +0x20 */
    void               *memoryData;     /* +0x24 */
    RwaWaveFormat      *format;         /* +0x28 */
    RwChar             *fileName;       /* +0x2C */
    RwUInt32            kind;           /* +0x30 */
    const RwUUID       *uuid;           /* +0x34 */
    RwChar             *name;           /* +0x38 */
    RwUInt32            minFree;        /* +0x3C */
    RwUInt32            maxRead;        /* +0x40 */
    RwUInt32            memorySize;     /* +0x44 */
    void               *memory;         /* +0x48 */
    RwaFileStreamEntry *entries;        /* +0x4C */
    RwUInt32            numBuffers2;    /* +0x50 */
    RwUInt32            memorySize2;    /* +0x54 */
    void               *memory2;        /* +0x58 */
    RwUInt32            memoryKind;     /* +0x5C */
} EngineSourceParams;                   /* 0x60 */

/* RwaClass.pinTable of a stream source class */
typedef struct EngineSourcePins {
    RwUInt32             kind;          /* +0x00, 3 */
    RwChar             **fileTypes;     /* +0x04, the extensions of the files it reads */
    RwUInt32             numFileTypes;  /* +0x08 */
    RwaWaveFormatRange **formats;       /* +0x0C, what it gives */
    RwUInt32             numFormats;    /* +0x10 */
} EngineSourcePins;                     /* 0x14 */

/* a list of classes; its beginning is a whole RwaListNode */
#define ClassListInitialize(list) ((list)->prev = (list), (list)->next = (list), (list)->data = NULL)

/* a converter's */
typedef struct EngineConverterParams {
    RwaNodeParams node;                 /* +0x00 */
    RwaWaveFormat from;                 /* +0x1C */
    RwaWaveFormat to;                   /* +0x38 */
    RwUInt32      bufferSize;           /* +0x54 */
    RwUInt32      numBuffers;           /* +0x58 */
    RwUInt32      pad5C;                /* +0x5C */
} EngineConverterParams;                /* 0x60 */

/* what a converter takes and what it makes of it: RwaNodePins.list of its class points to pointers to these */
typedef struct EngineConversion {
    RwaWaveFormatRange *from;           /* +0x00 */
    RwaWaveFormatRange *to;             /* +0x04 */
} EngineConversion;

/* a node that is to be made. They form chains: from a wave source by way of converters to the stream source or the mixer. */
typedef struct EngineGraphNode {
    RwaNode                *node;       /* +0x00, NULL = not made yet */
    RwaClass               *cls;        /* +0x04 */
    RwaInterface           *interfaceDef;   /* +0x08, by which cls was found */
    RwaWaveFormat           from;       /* +0x0C */
    RwaWaveFormat           to;         /* +0x28 */
    struct EngineGraphNode *source;     /* +0x44, the one that gives it the data */
    RwUInt32                substream;  /* +0x48 */
    RwLLLink                link;       /* +0x4C */
} EngineGraphNode;                      /* 0x54 */

#define GraphNodeFromLink(theLink) rwLLLinkGetData(theLink, EngineGraphNode, link)

/* rows of the two interfaces that their own names do not cover: the node's follow the class's own */
#define ENGINESOURCEGETSTATE 3

/* RwaNodeCallBack.function of all nodes but the wave sources: the node is ready, or dead */
// FUNCTION: 0x002001D0
static void EngineNodeCallBack(RwaObject *object, void *data)
{
    RwaStreamEngine *engine = (RwaStreamEngine *)data;

    if (_rwaImplementationGetWordCall(object, ((RwaNode *)object)->node.implementation, rwaNODEGETSTATE) == rwaNODESTATEDEAD) {
        InterlockedIncrement((LONG *)&engine->failed);
    }
    InterlockedDecrement((LONG *)&engine->pending);
}

/* From each wave source to the front, as far as the nodes belong to it alone. Returns the first that they share: the mixer, or the stream
   source. Without a callback only that is looked for. */
// FUNCTION: 0x00200200
RwaNode *_rwaStreamEngineForAllVoiceNodes(RwaStreamEngine *engine, RwaNodeCallBackFn callBack, void *data)
{
    RwaNode  *shared = NULL;
    RwLLLink *link = rwLinkListGetFirstLLLink(&engine->voices);

    while (link != rwLinkListGetTerminator(&engine->voices)) {
        RwaNode *node = NodeFromLink(link);

        link = rwLLLinkGetNext(link);
        do {
            RwaNode  *source = (RwaNode *)node->node.output.object;
            RwaClass *cls = node->object.cls;

            if ((RwaNode *)engine->source == node || RwaUUIDCompare(cls->id.uuid, &rwaUUIDMixerClass) == 0) {
                shared = node;
                break;
            }
            if (callBack) {
                callBack(&node->object, data);
            }
            node = source;
        } while (node);
        if (!callBack) {
            break;
        }
    }
    return shared;
}

// FUNCTION: 0x00200280
void _rwaStreamEngineForAllNodes(RwaStreamEngine *engine, RwaNodeCallBackFn callBack, void *data)
{
    RwLLLink *link = rwLinkListGetFirstLLLink(&engine->nodes);

    while (link != rwLinkListGetTerminator(&engine->nodes)) {
        RwaNode *node = NodeFromLink(link);

        link = rwLLLinkGetNext(link);
        callBack(&node->object, data);
    }
}

// FUNCTION: 0x002002C0
static void EngineDestroyNode(RwaObject *object, void *data)
{
    RwaStreamEngine *engine = (RwaStreamEngine *)data;

    rwLinkListRemoveLLLink(NodeGetLink((RwaNode *)object));
    RwaObjectDestroy(object, engine->freeFn, engine->memoryData);
}

// FUNCTION: 0x002002F0
static void EngineDestroyGraph(RwaStreamEngine *engine)
{
    RwaNode *node = _rwaStreamEngineForAllVoiceNodes(engine, EngineDestroyNode, engine);

    while (node) {
        RwaNode *source = (RwaNode *)node->node.output.object;

        rwLinkListRemoveLLLink(NodeGetLink(node));
        RwaObjectDestroy(&node->object, engine->freeFn, engine->memoryData);
        node = source;
    }
    _rwaStreamEngineForAllNodes(engine, EngineDestroyNode, engine);
}

/* all wave sources together, seen from what they were told */
// FUNCTION: 0x00200340
static RwUInt32 EngineGetVoiceState(RwaStreamEngine *engine)
{
    RwUInt32 state;

    switch (engine->stage) {
    case rwaSTREAMSTAGEOPEN:
    case rwaSTREAMSTAGESOURCE:
    case rwaSTREAMSTAGEGRAPH:
        state = rwaSTREAMSTATEOPENING;
        break;
    case rwaSTREAMSTAGEREADY: {
        RwLLLink *link = rwLinkListGetFirstLLLink(&engine->voices);
        RwLLLink *end = rwLinkListGetTerminator(&engine->voices);

        switch (engine->playState) {
        case rwaNODEREQUESTSTOP:
            state = rwaNODESTATESTOPPED;
            for (; link != end; link = rwLLLinkGetNext(link)) {
                RwaNode *node = NodeFromLink(link);

                if (_rwaImplementationGetWordCall(&node->object, node->node.implementation, rwaNODEGETSTATE) != rwaNODESTATESTOPPED) {
                    state = rwaNODESTATESTOPPING;
                    break;
                }
            }
            break;
        case rwaNODEREQUESTPLAY: {
            RwBool stopped = TRUE;

            state = rwaNODESTATEPLAYING;
            for (; link != end; link = rwLLLinkGetNext(link)) {
                RwaNode *node = NodeFromLink(link);
                RwUInt32 nodeState = _rwaImplementationGetWordCall(&node->object, node->node.implementation, rwaNODEGETSTATE);

                if (nodeState == rwaNODESTATESTARVED) {
                    state = rwaNODESTATESTARVED;
                    stopped = FALSE;
                    break;
                }
                if (nodeState != rwaNODESTATESTOPPED) {
                    stopped = FALSE;
                }
            }
            if (stopped == TRUE) {
                state = rwaNODESTATESTOPPED;
            }
            break;
        }
        case rwaNODEREQUESTPAUSE:
            state = rwaNODESTATEPAUSED;
            for (; link != end; link = rwLLLinkGetNext(link)) {
                RwaNode *node = NodeFromLink(link);

                if (_rwaImplementationGetWordCall(&node->object, node->node.implementation, rwaNODEGETSTATE) != rwaNODESTATEPAUSED) {
                    state = rwaNODESTATEFILLING;
                    break;
                }
            }
            break;
        default:
            state = 0;
            break;
        }
        break;
    }
    case rwaSTREAMSTAGEIDLE:
        state = 0;
        break;
    default:
        state = 0;
        break;
    }
    return state;
}

// FUNCTION: 0x00200470
static __inline RwUInt32 EngineGetSourceState(RwaStreamEngine *engine)
{
    switch (engine->stage) {
    case rwaSTREAMSTAGEOPEN:
    case rwaSTREAMSTAGEIDLE:
        return 0;
    case rwaSTREAMSTAGESOURCE:
    case rwaSTREAMSTAGEGRAPH:
    case rwaSTREAMSTAGEREADY:
        return _rwaImplementationGetWordCall(engine->source, NodeGetImplementation(engine->source), ENGINESOURCEGETSTATE);
    default:
        return 0;
    }
}

// FUNCTION: 0x002004B0
static RwUInt32 EngineGetState(RwaStreamEngine *engine)
{
    RwUInt32 voiceState;
    RwUInt32 sourceState;

    switch (engine->stage) {
    case rwaSTREAMSTAGEIDLE:
        return rwaSTREAMSTATEIDLE;
    case rwaSTREAMSTAGEOPEN:
    case rwaSTREAMSTAGESOURCE:
    case rwaSTREAMSTAGEGRAPH:
        return rwaSTREAMSTATEOPENING;
    case rwaSTREAMSTAGEREADY:
        voiceState = EngineGetVoiceState(engine);
        sourceState = EngineGetSourceState(engine);
        switch (engine->playState) {
        case rwaNODEREQUESTPAUSE:
            if ((sourceState == rwaNODESTATEPAUSED || sourceState == rwaNODESTATESTOPPED) && voiceState == rwaNODESTATEPAUSED) {
                return rwaNODESTATEPAUSED;
            }
            return rwaNODESTATEFILLING;
        case rwaNODEREQUESTPLAY:
            return voiceState;
        case rwaNODEREQUESTSTOP:
            if (sourceState == rwaNODESTATESTOPPED && voiceState == rwaNODESTATESTOPPED) {
                return rwaNODESTATESTOPPED;
            }
            return rwaNODESTATESTOPPING;
        }
    }
    return 0;
}

/* graph is not used */
// FUNCTION: 0x00200540
void _rwaStreamEngineGetStatus(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, RwaStreamStatus *status)
{
    status->state = EngineGetState(engine);
    status->sourceState = EngineGetSourceState(engine);
    status->voiceState = EngineGetVoiceState(engine);
}

// FUNCTION: 0x002005B0
static void EngineResetNode(RwaObject *object, void *data)
{
    _rwaImplementationSetWord(object, ((RwaNode *)object)->node.implementation, rwaNODERESET, (RwUInt32)data);
}

// FUNCTION: 0x002005D0
static void EngineSetSubstreamVolumes(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, RwaStreamCommand *command)
{
    RwLLLink *link = rwLinkListGetFirstLLLink(&engine->voices);
    RwUInt32  i;

    for (i = 0; i < graph->numSubstreams; i++) {
        _rwaImplementationSetWord(&NodeFromLink(link)->object, NodeGetImplementation(NodeFromLink(link)), rwaWAVESOURCESETVOLUME,
                                  *(RwUInt32 *)&command->substreamVolumes[i]);
        link = rwLLLinkGetNext(link);
    }
}

// FUNCTION: 0x00200620
static void EngineSetNodeState(RwaObject *object, void *data)
{
    _rwaImplementationSetWord(object, ((RwaNode *)object)->node.implementation, rwaNODESETSTATE, (RwUInt32)data);
}

// FUNCTION: 0x00200640
static void EngineSetPlayState(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, RwUInt32 playState)
{
    RwaNode *node;

    if (playState == rwaNODEREQUESTPLAY) {
        InterlockedExchange((LONG *)&engine->numPlaying, graph->numSubstreams);
    }
    node = _rwaStreamEngineForAllVoiceNodes(engine, EngineSetNodeState, (void *)playState);
    do {
        RwaNode *source = (RwaNode *)node->node.output.object;

        _rwaImplementationSetWord(&node->object, node->node.implementation, rwaNODESETSTATE, playState);
        node = source;
    } while (node);
}

/* The stream's volume is really a factor for its sample rate (rwastream.h) */
// FUNCTION: 0x00200680
static void EngineSetVolume(RwaStreamEngine *engine, RwaStreamCommand *command)
{
    RwLLLink     *link;
    RwaSubstream *substream;

    engine->volume = command->volume;
    substream = engine->header->substreams;
    for (link = rwLinkListGetFirstLLLink(&engine->voices); link != rwLinkListGetTerminator(&engine->voices);
         link = rwLLLinkGetNext(link)) {
        RwReal   rate = (RwReal)(substream++)->format->sampleRate * engine->volume;
        RwaNode *node = NodeFromLink(link);

        _rwaImplementationSetWord(&node->object, NodeGetImplementation(node), rwaWAVESOURCESETFREQUENCY, (RwUInt32)rate);
    }
}

/* finds the class for the file and makes the stream source, which opens it */
// FUNCTION: 0x002006E0
static RwBool EngineCreateSource(RwaStreamEngine *engine, RwaStreamFile *file)
{
    RwaClass            *cls = NULL;
    RwaListNode          classes;
    RwaClass            *parent;
    EngineSourceParams  *params;
    RwaObject           *object;

    switch (file->kind) {
    case rwaSTREAMFILENAME: {
        const RwChar *fileName;
        const RwChar *extension;
        RwaListNode  *item;

        ClassListInitialize(&classes);
        if (!RwaClassFindByInterface(NULL, RwaInterfaceFind(&rwaUUIDStreamSourceInterface), (RwaList *)&classes)) {
            return FALSE;
        }
        fileName = file->file;
        extension = _rwaFindExtension(fileName);
        if (extension == fileName) {
            RwaListDestroy((RwaList *)&classes);
            return FALSE;
        }
        for (item = classes.next; item != &classes && !cls; item = item->next) {
            RwaClass         *candidate = (RwaClass *)item->data;
            EngineSourcePins *pins = (EngineSourcePins *)candidate->pinTable;
            RwUInt32          i;

            for (i = 0; i < pins->numFileTypes; i++) {
                if (_rwaStrnicmp(pins->fileTypes[i], extension, RWSRCGLOBAL(stringFuncs).vecStrlen(pins->fileTypes[i])) == 0) {
                    cls = candidate;
                    break;
                }
            }
        }
        RwaListDestroy((RwaList *)&classes);
        break;
    }
    case rwaSTREAMFILEFORMAT: {
        RwaListNode *item;

        if (!file->format) {
            return FALSE;
        }
        ClassListInitialize(&classes);
        if (!RwaClassFindByInterface(NULL, RwaInterfaceFind(&rwaUUIDStreamSourceInterface), (RwaList *)&classes)) {
            return FALSE;
        }
        for (item = classes.next; item != &classes; item = item->next) {
            RwaClass         *candidate = (RwaClass *)item->data;
            EngineSourcePins *pins = (EngineSourcePins *)candidate->pinTable;
            RwUInt32          i;

            for (i = 0; i < pins->numFormats; i++) {
                if (RwaWaveFormatIsSame(pins->formats[i], file->format)) {
                    cls = candidate;
                    break;
                }
            }
        }
        RwaListDestroy((RwaList *)&classes);
        break;
    }
    case rwaSTREAMFILE3:
        cls = RwaClassFindByUUID(NULL, &rwaUUIDStreamSourceClass, &parent);
        break;
    default:
        return FALSE;
    }

    if (!cls) {
        return FALSE;
    }
    params = (EngineSourceParams *)RwaMalloc(cls->paramsSize, rwaID_STREAM | 0x10000);
    if (!params) {
        return FALSE;
    }
    if (!RwaClassInitParams(cls, params)) {
        RwaFree(params);
        return FALSE;
    }
    params->node.numInputs = 0;
    params->node.numOutputs = 1;
    params->node.header = NULL;
    params->node.callBack = &engine->callBack;
    params->fileName = file->file;
    params->kind = file->kind;
    params->format = file->format;
    params->uuid = file->uuid;
    params->name = file->name;
    params->maxRead = file->maxRead;
    params->memorySize = file->memorySize;
    params->memoryKind = file->memoryKind;
    engine->numBuffers = file->numBuffers;
    if (file->secondRing) {
        params->numBuffers2 = file->numBuffers;
    } else {
        params->numBuffers2 = 0;
    }
    params->minFree = 0;
    params->memory = file->memory;
    params->entries = file->entries;
    params->memory2 = NULL;
    params->memorySize2 = 0;
    object = RwaObjectCreate(cls, NULL, 0, params, engine->allocFn, engine->memoryData);
    if (!object) {
        RwaFree(params);
        return FALSE;
    }
    rwLinkListAddLLLink(&engine->nodes, NodeGetLink((RwaNode *)object));
    engine->source = object;
    RwaFree(params);
    return TRUE;
}

/* the first class of the list that plays the format as it is */
// FUNCTION: 0x002009B0
static RwaClass *EngineFindVoiceClass(RwaList *classes, const RwaWaveFormat *format)
{
    RwaListNode *item;

    for (item = classes->first; item != RwaListGetTerminator(classes); item = item->next) {
        RwaClass    *cls = (RwaClass *)item->data;
        RwaNodePins *pins = (RwaNodePins *)cls->pinTable;
        RwUInt32     i;

        for (i = 0; i < pins->numFormats; i++) {
            const RwaWaveFormatRange *range = pins->list.formats[i];
            RwBool                    rangeFlag = range->flags & rwaWAVEFORMATFLAG1;
            RwBool                    formatFlag = format->flags & rwaWAVEFORMATFLAG1;

            if (RwaUUIDCompare(format->codec, range->codec) == 0 && format->bitDepth == range->bitDepth && rangeFlag == formatFlag
                && format->numChannels == range->numChannels && format->sampleRate <= range->maxSampleRate
                && format->sampleRate >= range->minSampleRate) {
                return cls;
            }
        }
    }
    return NULL;
}

// FUNCTION: 0x00200A70
RwaObject *_rwaStreamEngineCreateConverter(RwaClass *cls, const RwaWaveFormat *from, const RwaWaveFormat *to, RwUInt32 substream,
                                           RwaStreamEngine *engine)
{
    EngineConverterParams params;

    RwaClassInitParams(cls, &params);
    params.node.header = engine->header;
    params.numBuffers = engine->numBuffers;
    params.bufferSize = engine->header->substreams[substream].bufferSize;
    params.from = *from;
    params.to = *to;
    return RwaObjectCreate(cls, NULL, rwaOBJECTFLAG4, &params, engine->allocFn, engine->memoryData);
}

/* Gives the wave sources their sample rates, rounded to what their voices can do if the substreams have different ones: they would not stay
   together otherwise. */
// FUNCTION: 0x00200B00
static void EngineSetRates(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph)
{
    RwLLLink *link;
    RwUInt32  i = 0;

    for (link = rwLinkListGetFirstLLLink(&engine->voices); link != rwLinkListGetTerminator(&engine->voices);
         link = rwLLLinkGetNext(link)) {
        RwaNode *node = NodeFromLink(link);

        if (((RwaNodePins *)node->object.cls->pinTable)->pad0C) {
            RwUInt32 rate = engine->header->substreams[i].format->sampleRate;

            if ((graph->flags & rwaSTREAMGRAPHMIXEDRATES) && !(engine->rateBits >= 32)) {
                RwUInt32 maxRate = engine->maxRate;
                RwInt32  spareBits = 2;

                /* The game's own mistake: it goes on while the rate is the highest one, not while it is lower, so there are only two answers:
                   1 for the highest, 2 for all others. */
                while (rate == maxRate && maxRate) {
                    maxRate >>= 1;
                    spareBits--;
                }
                rate = ((rate << (engine->rateBits - spareBits)) / engine->rateUnit * engine->rateUnit) >> (engine->rateBits - spareBits);
            }
            _rwaImplementationSetWord(&node->object, NodeGetImplementation(node), rwaWAVESOURCESETFREQUENCY, rate);
        }
        i++;
    }
}

/* a wave source has come to its end */
// FUNCTION: 0x00200BB0
static void EngineVoiceEnded(RwaObject *object, void *data)
{
    RwaStreamEngine *engine = (RwaStreamEngine *)data;

    InterlockedDecrement((LONG *)&engine->numPlaying);
    if (engine->numPlaying == 0) {
        engine->playState = rwaNODEREQUESTSTOP;
    }
}

/* a node that is no converter */
static __forceinline EngineGraphNode *GraphEndNodeCreate(RwLinkList *list, const RwaWaveFormat *format, RwaClass *cls,
                                                    RwaInterface *interfaceDef, RwUInt32 substream, EngineGraphNode *source)
{
    EngineGraphNode *node = (EngineGraphNode *)RwaMalloc(sizeof(EngineGraphNode), rwaID_STREAM | 0x30000);

    if (node) {
        rwLinkListAddLLLink(list, &node->link);
        if (format) {
            node->from = *format;
        }
        node->cls = cls;
        node->interfaceDef = interfaceDef;
        node->substream = substream;
        node->source = source;
        node->node = NULL;
    }
    return node;
}

// FUNCTION: 0x00200BD0
static EngineGraphNode *GraphNodeCreate(RwLinkList *list, const RwaWaveFormat *from, const RwaWaveFormat *to, RwaClass *cls,
                                                 RwaInterface *interfaceDef, RwUInt32 substream, EngineGraphNode *source)
{
    EngineGraphNode *node = (EngineGraphNode *)RwaMalloc(sizeof(EngineGraphNode), rwaID_STREAM | 0x30000);

    if (node) {
        rwLinkListAddLLLink(list, &node->link);
        if (from) {
            node->from = *from;
        }
        if (to) {
            node->to = *to;
        }
        node->cls = cls;
        node->interfaceDef = interfaceDef;
        node->substream = substream;
        node->source = source;
        node->node = NULL;
    }
    return node;
}

static __inline void GraphNodeDestroy(EngineGraphNode *node)
{
    if (rwLLLinkAttached(&node->link)) {
        rwLinkListRemoveLLLink(&node->link);
    }
    RwaFree(node);
}

static __forceinline void GraphEmpty(RwLinkList *list)
{
    while (!rwLinkListEmpty(list)) {
        GraphNodeDestroy(GraphNodeFromLink(rwLinkListGetFirstLLLink(list)));
    }
}

// FUNCTION: 0x00200C40
static void GraphDestroy(RwLinkList *list)
{
    GraphEmpty(list);
}

/* the wave source of a substream, searched for from the nearer end */
static __inline RwaNode *EngineGetVoiceNode(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, RwUInt32 substream)
{
    RwLLLink *link;
    RwUInt32  i;

    if (substream < graph->numSubstreams / 2) {
        link = rwLinkListGetFirstLLLink(&engine->voices);
        for (i = 0; i != substream; i++) {
            link = link->next;
        }
    } else {
        link = rwLinkListGetLastLLLink(&engine->voices);
        for (i = graph->numSubstreams - 1; i != substream; i--) {
            link = link->prev;
        }
    }
    return NodeFromLink(link);
}

// FUNCTION: 0x00200C70
RwaBufferPosition *_rwaStreamEngineGetPosition(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph)
{
    RwaNode *node;

    if (engine->stage != rwaSTREAMSTAGEREADY) {
        return NULL;
    }
    node = EngineGetVoiceNode(engine, graph, 0);
    return (RwaBufferPosition *)_rwaImplementationGetWord(&node->object, NodeGetImplementation(node), rwaWAVESOURCEGETPOSITION);
}

// FUNCTION: 0x00200CD0
void _rwaStreamEngineGetVoice(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, RwaStreamGetVoiceParams *params)
{
    RwaNode *node = EngineGetVoiceNode(engine, graph, params->substream);

    _rwaImplementationGet(&node->object, NodeGetImplementation(node), rwaWAVESOURCEGETVOICE, params);
}

// FUNCTION: 0x00200D30
RwaStreamEngine *_rwaStreamEngineSetUp(RwaStreamEngine *engine, RwaStreamGraphInfo *graph, RwaStreamCommand *command, RwaObject *device,
                                       RwUInt32 rateUnit, RwaObjectAllocFn allocFn, RwaObjectFreeFn freeFn, void *memoryData)
{
    if (!_rwaCounterInitialize(&engine->failed, 0) || !_rwaCounterInitialize(&engine->pending, 0)
        || !_rwaCounterInitialize(&engine->numPlaying, 0)) {
        return NULL;
    }
    graph->flags = 0;
    graph->numSubstreams = 0;
    _rwaStreamCommandInitialize(command);
    rwLinkListInitialize(&engine->nodes);
    rwLinkListInitialize(&engine->voices);
    engine->callBack.function = EngineNodeCallBack;
    engine->callBack.data = engine;
    engine->looped = FALSE;
    engine->playState = rwaNODEREQUESTSTOP;
    engine->volume = 1.0f;
    engine->stage = rwaSTREAMSTAGEIDLE;
    engine->header = NULL;
    engine->source = NULL;
    engine->maxRate = 0;
    engine->rateBits = 32;
    engine->numBuffers = 0;
    engine->device = device;
    engine->rateUnit = rateUnit;
    engine->flags = 0;
    engine->allocFn = allocFn;
    engine->freeFn = freeFn;
    engine->memoryData = memoryData;
    return engine;
}

// FUNCTION: 0x00200E00
void _rwaStreamEngineClose(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph)
{
    EngineDestroyGraph(engine);
}

// FUNCTION: 0x00200E10
static void EngineSeek(RwaStreamEngine *engine, const RwaStreamGraphInfo *graph, RwaStreamCommand *command)
{
    if (command->seek->flush || engine->playState != rwaNODEREQUESTSTOP) {
        RwaNode *node = _rwaStreamEngineForAllVoiceNodes(engine, EngineResetNode, (void *)command->seek->flush);
        RwBool   flush = command->seek->flush;

        do {
            RwaNode *source = (RwaNode *)node->node.output.object;

            _rwaImplementationSetWord(&node->object, node->node.implementation, rwaNODERESET, flush);
            node = source;
        } while (node);
    }
    EngineSetPlayState(engine, graph, engine->playState);
    command->seek->flush = FALSE;
    _rwaImplementationSet(engine->source, NodeGetImplementation(engine->source), rwaSTREAMSOURCESETPOSITION, command->seek);
}

/* Looks for a converter that makes `to` of `from`, or for several one behind the other, and puts them into list; *last gets the one that
   gives `to`. Every class is used once for a substream, so the search ends. */
// FUNCTION: 0x00200E90
RwBool _rwaStreamEngineFindConverters(const RwaWaveFormat *from, const RwaWaveFormat *to, RwUInt32 substream, RwaInterface *interfaceDef,
                                      RwaList *classes, RwLinkList *list, RwaStreamEngine *engine, EngineGraphNode **last)
{
    RwaListNode *item;

    for (item = classes->first; item != RwaListGetTerminator(classes); item = item->next) {
        RwaClass        *cls = (RwaClass *)item->data;
        RwaNodePins     *pins = (RwaNodePins *)cls->pinTable;
        EngineGraphNode *node;
        RwLLLink        *link;
        RwUInt32         i;

        for (link = rwLinkListGetFirstLLLink(list); link != rwLinkListGetTerminator(list); link = rwLLLinkGetNext(link)) {
            node = GraphNodeFromLink(link);
            if (node->cls == cls && node->substream == substream) {
                goto next;
            }
        }
        if (!pins->list.formats) {
            /* it does not say what it can do, so it is tried */
            RwaObject *object = _rwaStreamEngineCreateConverter(cls, from, to, substream, engine);

            if (object) {
                RwaObjectDestroy(object, engine->freeFn, engine->memoryData);
                return GraphNodeCreate(list, from, to, cls, interfaceDef, substream, NULL) != NULL;
            }
        } else {
            for (i = 0; i < pins->numFormats; i++) {
                if (RwaWaveFormatIsSame(((EngineConversion **)pins->list.formats)[i]->from, from)) {
                    if (RwaWaveFormatIsSame(((EngineConversion **)pins->list.formats)[i]->to, to)) {
                        node = GraphNodeCreate(list, from, to, cls, interfaceDef, substream, NULL);
                        if (!node) {
                            return FALSE;
                        }
                        if (last) {
                            *last = node;
                        }
                        return TRUE;
                    } else {
                        RwaWaveFormat    between;
                        EngineGraphNode *source;

                        RwaWaveFormatInitialize(&between);
                        between.sampleRate = from->sampleRate;
                        _rwaWaveFormatFromRange(((EngineConversion **)pins->list.formats)[i]->to, &between, TRUE);
                        if (_rwaStreamEngineFindConverters(&between, to, substream, interfaceDef, classes, list, engine, &source)) {
                            node = GraphNodeCreate(list, from, to, cls, interfaceDef, substream, source);
                            if (!node) {
                                link = rwLinkListGetFirstLLLink(list);
                                while (link != rwLinkListGetTerminator(list)) {
                                    node = GraphNodeFromLink(link);
                                    link = rwLLLinkGetNext(link);
                                    if (substream == node->substream) {
                                        GraphNodeDestroy(node);
                                    }
                                }
                                return FALSE;
                            }
                            if (last) {
                                *last = node;
                            }
                            return TRUE;
                        }
                    }
                }
            }
        }
next:;
    }
    return FALSE;
}

/* a wave source for every substream whose format one of the classes can play */
// FUNCTION: 0x002010E0
// NONMATCHING: 34 rows, registers. The game keeps i in EBP and list on the stack, this code the other way round, so it needs a second stack
//   slot. Tried: format / substream locals, the node written out, about 200 forms and 400 s of rwperm.py; its forms that use i more often
//   (`i & 0xFFFF`) come down to 7 and 18 rows, so the original probably has another use of i.
RwBool _rwaStreamEngineAddVoices(RwaStreamEngine *engine, RwaInterface *interfaceDef, EngineGraphNode *source, RwLinkList *list,
                                 RwaList *classes)
{
    RwUInt32 i;

    for (i = 0; i < engine->header->numSubstreams; i++) {
        RwaWaveFormat *format = engine->header->substreams[i].format;
        RwaClass      *cls = EngineFindVoiceClass(classes, format);

        if (cls) {
            if (!GraphEndNodeCreate(list, engine->header->substreams[i].format, cls, interfaceDef, i, source)) {
                goto failed;
            }
        }
    }
    return TRUE;

failed:
    GraphDestroy(list);
    return FALSE;
}

/* The class with the lowest number that is not below cost. The game's own mistake: it compares cost with the lowest one so far, not the
   class's number, so it is the last class that is not below cost. */
static __inline RwaClass *EngineFindNextVoiceClass(RwaList *classes, RwUInt32 cost)
{
    RwaClass    *found = NULL;
    RwUInt32     lowest = 0xFFFFFFFF;
    RwaListNode *item;

    for (item = classes->first; item != RwaListGetTerminator(classes); item = item->next) {
        RwaClass *cls = (RwaClass *)item->data;
        RwUInt32  number = ((RwaNodePins *)cls->pinTable)->pad10;

        if (number >= cost && cost <= lowest) {
            found = cls;
            lowest = number;
        }
    }
    return found;
}

static __inline RwBool GraphHasVoice(RwLinkList *list, RwUInt32 substream)
{
    RwLLLink *link;

    for (link = rwLinkListGetFirstLLLink(list); link != rwLinkListGetTerminator(list); link = rwLLLinkGetNext(link)) {
        if (GraphNodeFromLink(link)->substream == substream) {
            return TRUE;
        }
    }
    return FALSE;
}

/* converters from the substream's format to one that the class can play */
static __forceinline RwBool EngineConvertForClass(RwaStreamEngine *engine, RwaClass *cls, RwaWaveFormat *format, RwaWaveFormat *voiceFormat,
                                             RwUInt32 substream, RwaInterface *converterInterface, RwaList *converters, RwLinkList *chain)
{
    RwaNodePins *pins = (RwaNodePins *)cls->pinTable;
    RwBool       found;
    RwUInt32     i;

    for (i = 0; i < pins->numFormats; i++) {
        RwaWaveFormatInitialize(voiceFormat);
        voiceFormat->sampleRate = format->sampleRate;
        _rwaWaveFormatFromRange(pins->list.formats[i], voiceFormat, FALSE);
        found = _rwaStreamEngineFindConverters(format, voiceFormat, substream, converterInterface, converters, chain, engine, NULL);
        if (found) {
            return found;
        }
    }
    return FALSE;
}

/* the same for the first class with which it works */
static __forceinline RwBool EngineConvertForVoice(RwaStreamEngine *engine, RwaList *classes, RwaWaveFormat *voiceFormat, RwUInt32 substream,
                                             RwaInterface *converterInterface, RwaList *converters, RwLinkList *chain, RwaClass **found)
{
    RwUInt32       cost = 0;
    RwaWaveFormat *format = engine->header->substreams[substream].format;
    RwaClass      *cls;
    RwBool         done;

    while ((cls = EngineFindNextVoiceClass(classes, cost)) != NULL) {
        *found = cls;
        cost = ((RwaNodePins *)cls->pinTable)->pad10 + 1;
        done = EngineConvertForClass(engine, cls, format, voiceFormat, substream, converterInterface, converters, chain);
        if (done) {
            return done;
        }
    }
    return FALSE;
}

/* a wave source with converters for the substreams that have none yet. The list of the converters' classes is not freed when everything goes
   well: the game's own mistake. */
// FUNCTION: 0x002011B0
// NONMATCHING: 70 rows, 729 bytes for 752. The game tests the FALSE results of the two inlined functions again (`xor eax,eax; cmp eax,ebx;
//   je` at 0x201336 and 0x201342), this compiler run jumps straight past the tests; the registers of the last loop follow. Tried: about 600
//   forms of result types, result variables, early returns, flags and pointers in both inline functions, 200 s of rwperm.py.
RwBool _rwaStreamEngineAddConverters(RwaStreamEngine *engine, RwaInterface *voiceInterface, RwaInterface *converterInterface,
                                     EngineGraphNode *source, RwLinkList *list, RwaList *classes)
{
    RwaListNode   converters;
    RwBool        haveConverters = FALSE;
    RwLinkList    chain;
    RwLLLink     *link;
    RwLLLink     *next;
    RwUInt32      i;

    for (i = 0; i < engine->header->numSubstreams; i++) {
        if (!GraphHasVoice(list, i)) {
            RwaWaveFormat    voiceFormat;
            RwaClass        *cls;
            EngineGraphNode *last;

            if (!converterInterface) {
                return FALSE;
            }
            if (!haveConverters) {
                ClassListInitialize(&converters);
                if (!RwaClassFindByInterface(NULL, converterInterface, (RwaList *)&converters)) {
                    return FALSE;
                }
                haveConverters = TRUE;
            }
            rwLinkListInitialize(&chain);
            if (!EngineConvertForVoice(engine, classes, &voiceFormat, i, converterInterface, (RwaList *)&converters, &chain, &cls)) {
                RwaListDestroy((RwaList *)&converters);
                return FALSE;
            }

            GraphNodeFromLink(rwLinkListGetFirstLLLink(&chain))->source = source;
            last = GraphNodeFromLink(rwLinkListGetLastLLLink(&chain));
            if (!GraphEndNodeCreate(&chain, &voiceFormat, cls, voiceInterface, i, last)) {
                RwaListDestroy((RwaList *)&converters);
                GraphEmpty(&chain);
                return FALSE;
            }
            for (link = rwLinkListGetFirstLLLink(&chain); link != rwLinkListGetTerminator(&chain); link = next) {
                EngineGraphNode *node;

                next = rwLLLinkGetNext(link);
                rwLinkListRemoveLLLink(link);
                node = GraphNodeFromLink(link);
                rwLLLinkInitialize(&node->link);
                rwLinkListAddLLLink(list, &node->link);
            }
        }
    }
    return TRUE;
}

// FUNCTION: 0x002014A0
static RwaObject *EngineCreateVoice(RwaStreamEngine *engine, RwaWaveSourceParams *params, EngineGraphNode *node, RwaSubstream *substream)
{
    params->group = &engine->group;
    params->substream = substream;
    params->node.numBuffers = engine->numBuffers;
    params->pad24[1] = (RwUInt32)engine;
    params->pad24[0] = (RwUInt32)EngineVoiceEnded;
    params->waveFlag40 = TRUE;
    InterlockedIncrement((LONG *)&engine->pending);
    return RwaObjectCreate(node->cls, engine->device, rwaOBJECTFLAG4, params, engine->allocFn, engine->memoryData);
}

// FUNCTION: 0x00201500
RwBool _rwaStreamEngineBuildGraph(RwaStreamEngine *engine, RwaStreamGraphInfo *graph)
{
    RwLinkList       list;
    EngineGraphNode *source;
    EngineGraphNode  streamSource;
    EngineGraphNode *node;
    EngineGraphNode *voice;
    RwaInterface    *voiceInterface;
    RwaInterface    *converterInterface;
    RwaListNode      classes;
    RwaSubstream    *substreams;
    RwLLLink        *link;
    RwaNodeParams   *params;
    RwUInt32         maxRate;
    RwUInt32         rateBits;
    RwUInt32         rate;
    RwUInt32         paramsSize;

    engine->maxRate = 0;
    engine->rateBits = 32;
    if (!engine->header) {
        return FALSE;
    }
    graph->numSubstreams = engine->header->numSubstreams;
    rwLinkListInitialize(&list);

    /* where the substreams come from */
    if (graph->numSubstreams > 1) {
        RwaInterface *nodeInterface = RwaInterfaceFind(&rwaUUIDNodeInterface);
        RwaClass     *mixerClass = RwaClassFindByUUID(NULL, &rwaUUIDMixerClass, NULL);

        node = (EngineGraphNode *)RwaMalloc(sizeof(EngineGraphNode), rwaID_STREAM | 0x30000);
        if (!node) {
            return FALSE;
        }
        rwLinkListAddLLLink(&list, &node->link);
        node->cls = mixerClass;
        node->interfaceDef = nodeInterface;
        node->substream = (RwUInt32)-1;
        node->source = NULL;
        node->node = NULL;
        source = node;
    } else {
        streamSource.source = NULL;
        streamSource.interfaceDef = RwaInterfaceFind(&rwaUUIDStreamSourceInterface);
        streamSource.node = (RwaNode *)engine->source;
        streamSource.cls = engine->source->cls;
        streamSource.substream = (RwUInt32)-1;
        RwaWaveFormatInitialize(&streamSource.from);
        RwaWaveFormatInitialize(&streamSource.to);
        rwLLLinkInitialize(&streamSource.link);
        source = &streamSource;
    }

    /* the wave sources, and what must stand in front of them */
    voiceInterface = RwaInterfaceFind(&rwaUUIDWaveSourceInterface);
    converterInterface = RwaInterfaceFind(&rwaUUIDConverterInterface);
    ClassListInitialize(&classes);
    if (!RwaClassFindByInterface(NULL, voiceInterface, (RwaList *)&classes)) {
        return FALSE;
    }
    if (!_rwaStreamEngineAddVoices(engine, voiceInterface, source, &list, (RwaList *)&classes)) {
        RwaListDestroy((RwaList *)&classes);
        return FALSE;
    }
    if (!_rwaStreamEngineAddConverters(engine, voiceInterface, converterInterface, source, &list, (RwaList *)&classes)) {
        GraphDestroy(&list);
        RwaListDestroy((RwaList *)&classes);
        return FALSE;
    }
    RwaListDestroy((RwaList *)&classes);

    /* how exactly the voices can play the sample rates */
    substreams = engine->header->substreams;
    paramsSize = 0;
    rateBits = 0xFFFFFFFF;
    rate = 0;
    maxRate = 0;
    for (link = rwLinkListGetFirstLLLink(&list); link != rwLinkListGetTerminator(&list); link = rwLLLinkGetNext(link)) {
        node = GraphNodeFromLink(link);
        if (node->interfaceDef == voiceInterface) {
            RwaNodePins *pins = (RwaNodePins *)node->cls->pinTable;

            if (!pins->pad0C) {
                graph->flags |= rwaSTREAMGRAPHFIXEDRATE;
            } else {
                if (substreams[node->substream].format->sampleRate > maxRate) {
                    maxRate = substreams[node->substream].format->sampleRate;
                }
                if (pins->pad0C < rateBits) {
                    rateBits = pins->pad0C;
                }
            }
            if (substreams[node->substream].format->sampleRate > rate) {
                if (rate) {
                    graph->flags |= rwaSTREAMGRAPHFIXEDRATE | rwaSTREAMGRAPHMIXEDRATES;
                }
                rate = engine->header->substreams[node->substream].format->sampleRate;
            }
        }
        if (node->cls->paramsSize > paramsSize) {
            paramsSize = node->cls->paramsSize;
        }
    }
    engine->rateBits = rateBits;
    engine->maxRate = maxRate;

    params = (RwaNodeParams *)RwaMalloc(paramsSize, rwaID_STREAM | 0x10000);
    if (!params) {
        goto failed;
    }
    if (source != &streamSource) {
        if (!RwaClassInitParams(source->cls, params)) {
            goto failedParams;
        }
        InterlockedIncrement((LONG *)&engine->pending);
        params->header = engine->header;
        params->numBuffers = engine->numBuffers;
        params->callBack = &engine->callBack;
        source->node = (RwaNode *)RwaObjectCreate(source->cls, NULL, rwaOBJECTFLAG4, params, engine->allocFn, engine->memoryData);
        if (!source->node) {
            goto failedParams;
        }
        rwLinkListAddLLLink(&engine->nodes, NodeGetLink(source->node));
        _rwaNodeConnect((RwaNode *)engine->source, NULL, source->node, NULL);
    }
    rwLinkListInitialize(&engine->group);

    /* one chain after the other, each from the front */
    for (;;) {
        EngineGraphNode *last = NULL;
        RwBool           found = FALSE;

        for (link = rwLinkListGetFirstLLLink(&list); link != rwLinkListGetTerminator(&list); link = rwLLLinkGetNext(link)) {
            voice = GraphNodeFromLink(link);
            if (voice->interfaceDef == voiceInterface) {
                found = TRUE;
                break;
            }
        }
        if (!found) {
            for (link = rwLinkListGetFirstLLLink(&engine->voices); link != rwLinkListGetTerminator(&engine->voices);
                 link = rwLLLinkGetNext(link)) {
                NodeSubstream(NodeFromLink(link)) = 1;
            }
            RwaFree(params);
            GraphDestroy(&list);
            return TRUE;
        }

        do {
            node = voice;
            do {
                if (node->node) {
                    node = last;
                    break;
                }
                last = node;
                node = node->source;
            } while (node);
            if (!RwaClassInitParams(node->cls, params)) {
                goto failedParams;
            }
            params->header = engine->header;
            params->callBack = &engine->callBack;
            if (node->interfaceDef == voiceInterface) {
                RwaSubstream  *substream = &engine->header->substreams[node->substream];
                RwaWaveFormat *format = NULL;
                RwLLLink      *previous = NULL;
                RwUInt32       samplesPerBlock = 0;
                RwUInt32       bytesPerBlock = 0;

                /* behind a converter it plays another format than the file has */
                if (node->source->interfaceDef == converterInterface) {
                    format = substream->format;
                    samplesPerBlock = substream->samplesPerBlock;
                    bytesPerBlock = substream->bytesPerBlock;
                    substream->format = &node->from;
                    substream->samplesPerBlock = RwaWaveFormatGetSamplesPerBlock(&node->from);
                    substream->bytesPerBlock = (RwUInt16)RwaWaveFormatGetBlockSize(substream->format);
                }
                node->node = (RwaNode *)EngineCreateVoice(engine, (RwaWaveSourceParams *)params, node, substream);
                if (node->source->interfaceDef == converterInterface) {
                    substream->format = format;
                    substream->bytesPerBlock = (RwUInt16)bytesPerBlock;
                    substream->samplesPerBlock = samplesPerBlock;
                }
                if (!node->node) {
                    RwaFree(params);
                    goto failed;
                }
                /* in the order of the substreams */
                NodeSubstream(node->node) = node->substream;
                for (link = rwLinkListGetFirstLLLink(&engine->voices); link != rwLinkListGetTerminator(&engine->voices);
                     link = rwLLLinkGetNext(link)) {
                    if ((RwUInt32)NodeSubstream(NodeFromLink(link)) > node->substream) {
                        break;
                    }
                    previous = link;
                }
                if (previous) {
                    NodeGetLink(node->node)->next = previous->next;
                    NodeGetLink(node->node)->prev = previous;
                    previous->next->prev = NodeGetLink(node->node);
                    previous->next = NodeGetLink(node->node);
                } else {
                    rwLinkListAddLLLink(&engine->voices, NodeGetLink(node->node));
                }
            } else {
                node->node = (RwaNode *)_rwaStreamEngineCreateConverter(node->cls, &node->from, &node->to, node->substream, engine);
                if (!node->node) {
                    goto failedParams;
                }
                rwLinkListAddLLLink(&engine->nodes, NodeGetLink(node->node));
            }
            _rwaNodeConnect(node->source->node, node->source == source ? (void *)node->substream : NULL, node->node, NULL);
        } while (node != voice);

        node = voice;
        while (node != source) {
            EngineGraphNode *done = node;

            node = node->source;
            GraphNodeDestroy(done);
        }
    }

failedParams:
    RwaFree(params);
failed:
    GraphDestroy(&list);
    return FALSE;
}

/* one step of opening a file */
// FUNCTION: 0x00201B60
// NONMATCHING: 4 rows, the exits. The game's early returns jump behind the last store of the stage, this code's to the equal exit of the
//   default case, and one `pop edi` stands on the other side of the store there. The store written once behind the switch brought command into
//   EBP (19 rows before). Tried: return, break and goto in every place, 700 forms.
static void EngineOpen(RwaStreamEngine *engine, RwaStreamGraphInfo *graph, RwaStreamCommand *command)
{
    RwBool failed = FALSE;

    switch (engine->stage) {
    case rwaSTREAMSTAGEOPEN:
        if (command->file) {
            InterlockedExchange((LONG *)&engine->failed, 0);
            InterlockedExchange((LONG *)&engine->pending, 1);
            engine->playState = rwaNODEREQUESTSTOP;
            if (EngineCreateSource(engine, command->file)) {
                engine->stage = rwaSTREAMSTAGESOURCE;
                return;
            }
            EngineDestroyGraph(engine);
        }
        break;
    case rwaSTREAMSTAGESOURCE:
        if ((RwUInt32)engine->failed > 0) {
            EngineDestroyGraph(engine);
            break;
        }
        if ((RwUInt32)engine->pending > 0) {
            return;
        }
        engine->header = (RwaStreamHeader *)_rwaImplementationGetWord(engine->source, NodeGetImplementation(engine->source),
                                                                      rwaSTREAMSOURCEGETHEADER);
        if (!_rwaStreamEngineBuildGraph(engine, graph)) {
            EngineDestroyGraph(engine);
            break;
        }
        engine->stage = rwaSTREAMSTAGEGRAPH;
        /* no break: they may all be ready */
    case rwaSTREAMSTAGEGRAPH:
        if ((RwUInt32)engine->failed > 0) {
            failed = TRUE;
            engine->stage = rwaSTREAMSTAGEIDLE;
        }
        if (!((RwUInt32)engine->pending > 0)) {
            _rwaStreamCommandResetVolumes(command, graph);
            EngineSetRates(engine, graph);
            engine->stage = rwaSTREAMSTAGEREADY;
        }
        if (!failed) {
            return;
        }
        EngineDestroyGraph(engine);
        break;
    default:
        EngineDestroyGraph(engine);
        break;
    }
    engine->stage = rwaSTREAMSTAGEIDLE;
}

// FUNCTION: 0x00201C50
RwaStreamEngine *_rwaStreamEngineInitialize(RwaStreamEngine *engine, RwaObject *device, RwUInt32 rateUnit, RwaObjectAllocFn allocFn,
                                            RwaObjectFreeFn freeFn, void *memoryData)
{
    engine = _rwaStreamEngineSetUp(engine, &engine->graph, &engine->command, device, rateUnit, allocFn, freeFn, memoryData);
    if (engine) {
        engine->status.sourceState = 0;
        engine->status.voiceState = 0;
        engine->status.state = 0;
    }
    return engine;
}

// FUNCTION: 0x00201CA0
RwBool _rwaStreamEngineDoCommand(RwaStreamEngine *engine, RwaStreamGraphInfo *graph, RwaStreamCommand *command)
{
    RwBool ready = FALSE;

    if ((command->flags & rwaSTREAMCOMMANDOPEN) && engine->pending == 0) {
        if (engine->source) {
            void *handle = ((EngineSource *)engine->source)->file.request.file->handle;

            if (handle) {
                RwBool state = _rwaFileIsReady(handle, 0);

                if (state == 2 || state == 3) {
                    engine->flags |= rwaSTREAMENGINEFLAGWAITING;
                    return FALSE;
                }
            }
        }
        engine->flags &= ~rwaSTREAMENGINEFLAGWAITING;
        EngineDestroyGraph(engine);
        engine->source = NULL;
        engine->stage = rwaSTREAMSTAGEOPEN;
        command->flags &= ~rwaSTREAMCOMMANDOPEN;
    }
    if (engine->stage < rwaSTREAMSTAGEREADY) {
        EngineOpen(engine, graph, command);
        if (engine->stage < rwaSTREAMSTAGEREADY) {
            return FALSE;
        }
        ready = TRUE;
    }
    if (engine->stage != rwaSTREAMSTAGEIDLE) {
        if (command->flags & rwaSTREAMCOMMANDSEEK) {
            EngineSeek(engine, graph, command);
            command->flags &= ~rwaSTREAMCOMMANDSEEK;
        }
        if (command->flags & rwaSTREAMCOMMANDVOLUME) {
            EngineSetVolume(engine, command);
            command->flags &= ~rwaSTREAMCOMMANDVOLUME;
        }
        if (command->flags & rwaSTREAMCOMMANDSUBSTREAMVOLUMES) {
            EngineSetSubstreamVolumes(engine, graph, command);
            command->flags &= ~rwaSTREAMCOMMANDSUBSTREAMVOLUMES;
        }
        if (command->flags & rwaSTREAMCOMMANDLOOPED) {
            engine->looped = command->looped;
            _rwaImplementationSetWord(engine->source, NodeGetImplementation(engine->source), rwaSTREAMSOURCESETLOOPED, command->looped);
            command->flags &= ~rwaSTREAMCOMMANDLOOPED;
        }
        if (command->flags & rwaSTREAMCOMMANDPLAYSTATE) {
            if (engine->playState != command->playState) {
                EngineSetPlayState(engine, graph, command->playState);
                engine->playState = command->playState;
            }
            command->flags &= ~rwaSTREAMCOMMANDPLAYSTATE;
        }
    }
    return ready;
}

// FUNCTION: 0x00201DF0
RwBool _rwaStreamEngineUpdate(RwaStreamEngine *engine)
{
    RwBool ready = _rwaStreamEngineDoCommand(engine, &engine->graph, &engine->command);

    if (!(engine->flags & rwaSTREAMENGINEFLAGWAITING)) {
        if (engine->source) {
            RwaFileStream *file = &((EngineSource *)engine->source)->file;

            if (engine->status.state == rwaSTREAMSTATEOPENING) {
                _rwaFileRequestPoll(&file->request);
            }
            if (file->flags & rwaFILESTREAMFLAGPREPARED) {
                _rwaFileStreamCallBack(NULL, 0, rwaFILESTATUSOK, rwaFILEEVENT5, file);
            }
        }
        _rwaStreamEngineGetStatus(engine, &engine->graph, &engine->status);
    }
    return ready;
}
