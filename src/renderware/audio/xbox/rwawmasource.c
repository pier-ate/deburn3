/*
 * RenderWare Audio, Xbox: the WMA source, a node that reads a WMA file and decodes it.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 *
 * DirectSound's WMA decoder reads the file and decodes it. One thread for all sources keeps the buffers of each source full; the node
 * behind the source takes them out of the ring. The node has the stream source's interface (stream/rwaifstreamsource.c).
 *
 * The stream engine takes this source for files of the type "wma". The game never opens one: what it streams through RenderWare is .rws, and
 * for its songs and the player's own soundtracks, which are WMA, it uses the decoder itself (src/cg1/audio/audiostream.cpp,
 * src/audio/musicstream.cpp).
 */
#include "renderware/audio/rwathread.h"
#include "renderware/audio/rwaconvert.h"
#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwauuid.h"

/* what the decoder fills. filled is one of rwaWMAPACKET* */
typedef struct RwaWmaPacket {
    XMEDIAPACKET media;                 /* +0x00 */
    DWORD        status;                /* +0x18, media.pdwStatus points here */
    DWORD        completedSize;         /* +0x1C, media.pdwCompletedSize points here */
    RwUInt32     filled;                /* +0x20 */
    RwUInt32     position;              /* +0x24, bytes of decoded samples in front of it; nobody reads it */
} RwaWmaPacket;                         /* 0x28 */

#define rwaWMAPACKETEMPTY 0
#define rwaWMAPACKETFULL  1
#define rwaWMAPACKETLAST  2

/* the position of a buffer, and the packet with its data behind it */
typedef struct RwaWmaPosition {
    RwaBufferPosition position;         /* +0x00 */
    RwaWmaPacket     *packet;           /* +0x10 */
} RwaWmaPosition;                       /* 0x14 */

typedef struct RwaWmaSource {
    RwaNodeData          node;          /* +0x000 */
    RwaImplementation   *implementation;/* +0x030, of the stream source's interface */
    RwaStreamHeader      header;        /* +0x034, made up from what the decoder tells: one segment, one substream */
    RwaSubstream         substream;     /* +0x060 */
    RwaWaveFormat        format;        /* +0x088, of the decoded samples */
    RwaStreamSegment     segment;       /* +0x0A4 */
    XWmaFileMediaObject *decoder;       /* +0x0C4 */
    RwaBufferRing        ring;          /* +0x0C8 */
    RwaBufferDesc       *buffers;       /* +0x0D0, the block of memory; positions, packets, the samples and the segment's size follow */
    RwUInt32             minEmpty;      /* +0x0D4, the thread should wait until more than this many are empty; see WmaThreadRun */
    RwUInt32             numBuffers;    /* +0x0D8 */
    RwUInt32             bufferSize;    /* +0x0DC, bytes */
    RwaBufferRelease     release;       /* +0x0E0 */
    RwUInt32             flags;         /* +0x0E8, rwaWMASOURCEFLAG* */
    RwChar               title[128];    /* +0x0EC */
    RwChar               author[128];   /* +0x16C */
    RwChar               description[128];  /* +0x1EC */
    DWORD                seekTime;      /* +0x26C, milliseconds */
    RwUInt32             position;      /* +0x270, bytes, of what is decoded next */
    DWORD                length;        /* +0x274, IXFileMediaObject::GetLength */
    DWORD                duration;      /* +0x278, milliseconds */
    DWORD                bitRate;       /* +0x27C */
    HANDLE               lock;          /* +0x280, semaphore for the packets */
    RwaWmaPacket        *packets;       /* +0x284 */
    RwUInt32             writePacket;   /* +0x288, the next for the decoder */
    RwUInt32             readPacket;    /* +0x28C, the next for the node behind */
    RwLLLink             link;          /* +0x290, in wmaSources */
    RwUInt8             *samples;       /* +0x298 */
    RwUInt32             pad29C;        /* +0x29C */
} RwaWmaSource;                         /* 0x2A0 */

#define rwaWMASOURCEFLAGLOOPED 1
#define rwaWMASOURCEFLAGSEEK   2        /* the thread shall go to seekTime */
#define rwaWMASOURCEFLAGLOCKED 4        /* the flush keeps the lock */

typedef struct RwaWmaSourceNode {
    RwaObject    object;                /* +0x000 */
    RwaWmaSource source;                /* +0x028 */
} RwaWmaSourceNode;                     /* 0x2C8 */

typedef struct RwaWmaSourceParams {
    RwaNodeParams node;                 /* +0x00 */
    RwUInt32      pad1C[4];             /* +0x1C, W 0 */
    union {
        RwChar *name;
        HANDLE  handle;
    } file;                             /* +0x2C */
    RwUInt32      fileKind;             /* +0x30, rwaWMAFILE* */
    RwUInt32      pad34[2];             /* +0x34, W 0 */
    RwUInt32      minEmpty;             /* +0x3C */
    RwUInt32      numBuffers;           /* +0x40 */
    RwUInt32      bufferSize;           /* +0x44, bytes of all buffers; 0 = 15 KB for each */
    RwUInt32      pad48[2];             /* +0x48, the first W 0 */
    RwUInt32      pad50[3];             /* +0x50, W 0 */
    RwUInt32      pad5C;                /* +0x5C */
    DWORD         yieldRate;            /* +0x60, of the decoder */
} RwaWmaSourceParams;                   /* 0x64 */

#define rwaWMAFILENAME   1
#define rwaWMAFILEHANDLE 2

static void *WmaSourceAttrSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrGetPosition(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrSetLooped(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrGetLooped(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrGetHeader(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrSetState(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrSetOutput(RwaObject *object, RwInt32 index, void *value);
static void *WmaSourceAttrReset(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x0036EC58
const RwUUID rwaUUIDWmaSourceClass = {0x34ACA67B, 0x156C, 0x43D6, {0x82, 0xF3, 0x10, 0xB1, 0x9A, 0x61, 0xDA, 0x47}};

// GLOBAL: 0x003C3EE8
static RwaAttribute wmaSourceSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDStreamSourceSetPosition, rwaUUIDTypePointer, WmaSourceAttrSetPosition),
    RWAATTRIBUTEROW(rwaUUIDStreamSourceSetLooped, rwaUUIDTypeBool, WmaSourceAttrSetLooped),
    RWAATTRIBUTEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32, WmaSourceAttrSetState),
    RWAATTRIBUTEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer, WmaSourceAttrSetOutput),
    RWAATTRIBUTEROW(rwaUUIDNodeReset, rwaUUIDTypeBool, WmaSourceAttrReset),
};

// GLOBAL: 0x003C3F60
static RwaAttribute wmaSourceGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDStreamSourceGetPosition, rwaUUIDTypePointer, WmaSourceAttrGetPosition),
    RWAATTRIBUTEROW(rwaUUIDStreamSourceGetLooped, rwaUUIDTypeBool, WmaSourceAttrGetLooped),
    RWAATTRIBUTEROW(rwaUUIDStreamSourceGetHeader, rwaUUIDTypePointer, WmaSourceAttrGetHeader),
    RWAATTRIBUTEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32, _rwaNodeGetState),
    RWAATTRIBUTEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer, _rwaNodeGetOutput),
};

// GLOBAL: 0x003C3FD8
static RwChar *wmaSourceFileTypes[] = {"wma"};
// GLOBAL: 0x003C3FDC
static const RwaWaveFormatRange *wmaSourceFormats[] = {&rwaFormatsWMAMono, &rwaFormatsWMAStereo};
// GLOBAL: 0x003C3FE4
static RwaNodePins wmaSourcePins = {3, {(struct RwaWaveFormatRange **)wmaSourceFileTypes}, 1, (RwUInt32)wmaSourceFormats, 2};

/* the thread runs as long as this is TRUE */
// GLOBAL: 0x0041CBA8
static RwBool wmaThreadRuns = FALSE;
// GLOBAL: 0x0041CBB0
static RwaClass wmaSourceClass = {0};
// GLOBAL: 0x0041CC0C
static RwaAttributeSet wmaSourceAttributes = {0};
/* the thread sets it free when it ends */
// GLOBAL: 0x0041CC24
static HANDLE wmaThreadEnd = NULL;
/* for wmaSources */
// GLOBAL: 0x0041CC28
static HANDLE wmaSourcesLock = NULL;
// GLOBAL: 0x0041CC2C
static RwaThread wmaThread = {0};
// GLOBAL: 0x0041CC40
static RwLinkList wmaSourcePinList = {0};
// GLOBAL: 0x0041CC48
static RwLinkList wmaSources = {0};
// GLOBAL: 0x0041CC50
static RwInt32 wmaNumSources = 0;

/* 0, and nothing in the game writes it; not in any of the files found so far */
// GLOBAL: 0x0041B740
extern RwInt32 _rwaThreadPriority;

/* the game gives _rwaBufferRingInitialize a whole word here, not the byte that it declares */
typedef RwaBufferRing *(*RingInitializeFn)(RwaBufferRing *ring, RwaBufferDesc *entries, RwUInt32 size);

#define LOCK(semaphore)  WaitForSingleObject((semaphore), INFINITE)
#define UNLOCK(semaphore) ReleaseSemaphore((semaphore), 1, NULL)

// FUNCTION: 0x0020E4B0
RwBool _rwaWmaSourceClassClose(void)
{
    return RwaClassDestroy(&wmaSourceClass);
}

/* the last source ends the thread */
// FUNCTION: 0x0020E4C0
static __inline void WmaThreadClose(void)
{
    wmaNumSources--;
    if (!wmaNumSources) {
        wmaThreadRuns = FALSE;
        LOCK(wmaThreadEnd);
        CloseHandle(wmaSourcesLock);
        CloseHandle(wmaThreadEnd);
    }
}

// FUNCTION: 0x0020E500
static void WmaSourceDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

    LOCK(wmaSourcesLock);
    if (rwLLLinkAttached(&source->link)) {
        rwLinkListRemoveLLLink(&source->link);
    }
    UNLOCK(wmaSourcesLock);
    XWmaFileMediaObject_Release(source->decoder);
    CloseHandle(source->lock);
    RwaFree(source->buffers);
    WmaThreadClose();
    RwaImplementationRelease(source->implementation);
    _rwaNodeDeinitialize(object, callBack, data);
}

// FUNCTION: 0x0020E5D0
static void *WmaSourceDefaultParams(void *unused, void *params)
{
    RwaWmaSourceParams *sourceParams = (RwaWmaSourceParams *)params;

    _rwaNodeDefaultParams(unused, &sourceParams->node);
    sourceParams->node.numInputs = 0;
    sourceParams->node.numOutputs = 1;
    sourceParams->pad34[0] = 0;
    sourceParams->pad34[1] = 0;
    sourceParams->pad1C[2] = 0;
    sourceParams->pad1C[0] = 0;
    sourceParams->pad1C[1] = 0;
    sourceParams->file.name = NULL;
    sourceParams->pad1C[3] = 0;
    sourceParams->fileKind = rwaWMAFILENAME;
    sourceParams->minEmpty = 2;
    sourceParams->numBuffers = 4;
    sourceParams->bufferSize = 4 * 15 * 1024;
    sourceParams->pad50[0] = 0;
    sourceParams->pad50[2] = 0;
    sourceParams->pad50[1] = 0;
    sourceParams->pad48[0] = 0;
    sourceParams->yieldRate = 0;
    return unused;
}

/* the RwaNodeOutputFn */
// FUNCTION: 0x0020E640
static void *WmaSourceGetBuffer(RwaObject *object, void *data)
{
    RwaWmaSource  *source = RwaObjectGetData(object, RwaWmaSource);
    RwaWmaPacket  *packet = &source->packets[source->readPacket];
    RwaBufferDesc *buffer;

    if (packet->filled) {
        LOCK(source->lock);
        buffer = _rwaBufferRingAdd(&source->ring);
        if (buffer) {
            RwUInt32 size = *packet->media.pdwCompletedSize;

            if (packet->filled == rwaWMAPACKETLAST) {
                buffer->flags |= rwaBUFFERFLAGLAST;
            }
            if (size < source->bufferSize) {
                /* the game's bug: the rest of the buffer that was there before is cleared */
                memset((RwUInt8 *)buffer->data + size, 0, source->bufferSize - size);
                size = source->bufferSize;
            }
            buffer->data = packet->media.pvBuffer;
            buffer->size = size;
            buffer->position->offset.samples =
                (RwUInt32)((unsigned __int64)(source->format.sampleRate * 8) / source->bitRate * source->position / 8);
            ((RwaWmaPosition *)buffer->position)->packet = packet;
            source->readPacket++;
            if (source->readPacket == source->numBuffers) {
                source->readPacket = 0;
            }
        }
        UNLOCK(source->lock);
        return buffer;
    }
    return NULL;
}

/* This function and three below cannot be static: the compiler would give a static one a calling convention of its own. */

/* position is counted in bytes, and here taken for milliseconds */
// FUNCTION: 0x0020E750
void WmaSourceGetPosition(RwaObject *object, RwaBufferPosition *position)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

    position->segmentKind = rwaPOSITIONSEGMENTINDEX;
    position->segment.index = 0;
    position->offset.seconds = (RwReal)source->position * 0.001f;
    switch (position->offsetKind) {
    case rwaPOSITIONOFFSETSAMPLES:
        position->offset.samples = (RwUInt32)((RwReal)source->format.sampleRate * position->offset.seconds);
        break;
    }
}

// FUNCTION: 0x0020E7C0
void WmaSourceSetState(RwaObject *object, RwUInt32 request)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);
    RwUInt32      value = request;

    _rwaNodeSetState(object, 0, &value);
    LOCK(wmaSourcesLock);
    if (rwLLLinkAttached(&source->link)) {
        rwLinkListRemoveLLLink(&source->link);
    }
    if (rwLLLinkAttached(&object->link) && (request != rwaNODEREQUESTSTOP || source->node.state != rwaNODESTATESTOPPED)) {
        rwLinkListAddLLLink(&wmaSources, &source->link);
    }
    UNLOCK(wmaSourcesLock);
    if (rwLLLinkAttached(&object->sibling)) {
        rwLinkListRemoveLLLink(&object->sibling);
        rwLLLinkInitialize(&object->sibling);
    }
}

/* empties the packets */
// FUNCTION: 0x0020E880
void WmaSourceFlush(RwaObject *object, RwBool flush)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

    LOCK(source->lock);
    XWmaFileMediaObject_Flush(source->decoder);
    while (source->readPacket != source->writePacket) {
        source->packets[source->readPacket].filled = rwaWMAPACKETEMPTY;
        source->readPacket++;
        if (source->readPacket == source->numBuffers) {
            source->readPacket = 0;
        }
    }
    if (!(source->flags & rwaWMASOURCEFLAGLOCKED)) {
        UNLOCK(source->lock);
    }
}

// FUNCTION: 0x0020E920
static void *WmaSourceAttrGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    WmaSourceGetPosition(object, (RwaBufferPosition *)value);
    return object;
}

// FUNCTION: 0x0020E940
static void *WmaSourceAttrSetLooped(RwaObject *object, RwInt32 index, void *value)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

    if (*(RwBool *)value) {
        source->flags |= rwaWMASOURCEFLAGLOOPED;
    } else {
        source->flags &= ~rwaWMASOURCEFLAGLOOPED;
    }
    return object;
}

// FUNCTION: 0x0020E970
static void *WmaSourceAttrGetLooped(RwaObject *object, RwInt32 index, void *value)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

    *(RwBool *)value = source->flags & rwaWMASOURCEFLAGLOOPED;
    return object;
}

// FUNCTION: 0x0020E990
static void *WmaSourceAttrSetState(RwaObject *object, RwInt32 index, void *value)
{
    WmaSourceSetState(object, *(RwUInt32 *)value);
    return object;
}

// FUNCTION: 0x0020E9B0
static void *WmaSourceAttrGetHeader(RwaObject *object, RwInt32 index, void *value)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

    *(RwaStreamHeader **)value = &source->header;
    return object;
}

// FUNCTION: 0x0020E9D0
static void *WmaSourceAttrSetOutput(RwaObject *object, RwInt32 index, void *value)
{
    RwaNodeConnection *connection = (RwaNodeConnection *)value;

    _rwaNodeSetOutput(object, 0, connection);
    connection->output->function = WmaSourceGetBuffer;
    connection->output->data = object;
    return object;
}

// FUNCTION: 0x0020EA00
static void *WmaSourceAttrReset(RwaObject *object, RwInt32 index, void *value)
{
    WmaSourceFlush(object, *(RwBool *)value);
    return object;
}

/* the function of an RwaBufferRelease */
// FUNCTION: 0x0020EA20
static void WmaSourceReleaseBuffer(RwaBufferDesc *buffer, void *data)
{
    RwaObject    *object = (RwaObject *)data;
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);
    RwaWmaPacket *packet = ((RwaWmaPosition *)buffer->position)->packet;

    if (packet->filled == rwaWMAPACKETLAST) {
        WmaSourceSetState(object, rwaNODEREQUESTSTOP);
    }
    LOCK(source->lock);
    _rwaBufferRingRemove(&source->ring, buffer);
    UNLOCK(source->lock);
    packet->filled = rwaWMAPACKETEMPTY;
}

// FUNCTION: 0x0020EA80
void WmaSourceSetPosition(RwaObject *object, const RwaStreamSourceSeek *seek)
{
    RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);
    RwReal        seconds;

    if (seek->flush) {
        source->flags |= rwaWMASOURCEFLAGLOCKED;
        WmaSourceFlush(object, TRUE);
    }
    switch (seek->position->offsetKind) {
    case rwaPOSITIONOFFSETSECONDS:
        seconds = seek->position->offset.seconds;
        break;
    case rwaPOSITIONOFFSETSAMPLES:
        seconds = (RwReal)seek->position->offset.samples / (RwReal)source->format.sampleRate;
        break;
    default:
        seconds = 0.0f;
        break;
    }
    source->seekTime = (DWORD)(seconds * 1000.0f);
    source->flags |= rwaWMASOURCEFLAGSEEK;
    if (source->flags & rwaWMASOURCEFLAGLOCKED) {
        source->flags &= ~rwaWMASOURCEFLAGLOCKED;
        UNLOCK(source->lock);
    }
}

// FUNCTION: 0x0020EB40
static void *WmaSourceAttrSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    WmaSourceSetPosition(object, (const RwaStreamSourceSeek *)value);
    return object;
}

/* The RwaThreadFn: some 30 times a second, for every source that plays or pauses: seeks if asked to, and fills the next empty packet. At the end
   of the file a looped source goes on from the beginning in the same packet; any other marks the packet as the last. */
// FUNCTION: 0x0020EB60
static HANDLE *WmaThreadRun(void *data)
{
    while (wmaThreadRuns) {
        RwLLLink *next;

        LOCK(wmaSourcesLock);
        next = rwLinkListGetFirstLLLink(&wmaSources);
        while (next != rwLinkListGetTerminator(&wmaSources)) {
            RwLLLink     *link = next;
            RwaObject    *object = &rwLLLinkGetData(link, RwaWmaSourceNode, source.link)->object;
            RwaWmaSource *source = RwaObjectGetData(object, RwaWmaSource);

            next = link->next;
            if (source->flags & rwaWMASOURCEFLAGSEEK) {
                DWORD actual;

                source->flags &= ~rwaWMASOURCEFLAGSEEK;
                if (SUCCEEDED(XWmaFileMediaObject_SeekToTime(source->decoder, source->seekTime, &actual))) {
                    source->position = *source->segment.substreamSizes * actual / source->duration;
                }
            }
            switch ((RwaNodeRequest)source->node.request) {
            case rwaNODEREQUESTSTOP:
                if (source->node.state != rwaNODESTATESTOPPED) {
                    _rwaNodeReset(object);
                    rwLinkListRemoveLLLink(&source->link);
                }
                break;
            case rwaNODEREQUESTPLAY:
            case rwaNODEREQUESTPAUSE: {
                RwaWmaPacket *packet;
                RwBool        decode;
                DWORD         status;

                LOCK(source->lock);
                packet = &source->packets[source->writePacket];
                if (source->node.request == rwaNODEREQUESTPAUSE) {
                    decode = TRUE;
                    if (source->node.state != rwaNODESTATEPAUSED && source->writePacket == source->readPacket &&
                        source->packets[source->readPacket].filled) {
                        _rwaNodeReset(object);
                    }
                } else {
                    /* the game's bug: it takes this for the number of empty packets, but from readPacket to writePacket they are full. So it
                       decodes when none is full, or when more than minEmpty are */
                    RwUInt32 numFull;

                    if (source->writePacket == source->readPacket) {
                        numFull = packet->filled ? 0 : source->numBuffers;
                    } else if (source->writePacket > source->readPacket) {
                        numFull = source->writePacket - source->readPacket;
                    } else {
                        numFull = source->numBuffers - source->readPacket + source->writePacket;
                    }
                    decode = source->minEmpty < numFull;
                    if (source->node.state != rwaNODESTATEPLAYING && source->packets[source->readPacket].filled) {
                        _rwaNodeReset(object);
                    }
                }
                UNLOCK(source->lock);
                if (!packet->filled && decode && SUCCEEDED(XWmaFileMediaObject_GetStatus(source->decoder, &status)) &&
                    (status & XMO_STATUSF_ACCEPT_OUTPUT_DATA)) {
                    RwUInt32 filled = rwaWMAPACKETFULL;
                    RwUInt32 size = 0;
                    RwBool   good = TRUE;
                    RwBool   looped = FALSE;
                    RwUInt32 loopSize = 0;
                    RwUInt32 loopPosition = 0;

                    do {
                        packet->media.dwMaxSize = source->bufferSize - size;
                        packet->media.pvBuffer = source->samples + source->writePacket * source->bufferSize + size;
                        *packet->media.pdwCompletedSize = 0;
                        *packet->media.pdwStatus = 0;
                        if (FAILED(XWmaFileMediaObject_Process(source->decoder, NULL, &packet->media))) {
                            good = FALSE;
                            break;
                        }
                        size += *packet->media.pdwCompletedSize;
                        if (size < source->bufferSize) {
                            /* the end of the file */
                            if (source->flags & rwaWMASOURCEFLAGLOOPED) {
                                DWORD actual = 0;

                                if (SUCCEEDED(XWmaFileMediaObject_SeekToTime(source->decoder, 0, &actual))) {
                                    looped = TRUE;
                                    loopPosition = *source->segment.substreamSizes * actual / source->duration;
                                    loopSize = size;
                                }
                            } else {
                                RwaStreamSourceSeek seek;
                                RwaBufferPosition   position;

                                position.segment.index = 0;
                                position.offset.samples = 0;
                                position.segmentKind = rwaPOSITIONSEGMENTINDEX;
                                position.offsetKind = rwaPOSITIONOFFSETSAMPLES;
                                seek.position = &position;
                                seek.flush = FALSE;
                                WmaSourceSetPosition(object, &seek);
                                filled = rwaWMAPACKETLAST;
                                goto done;
                            }
                        }
                    } while (size < source->bufferSize);
                    packet->media.pvBuffer = source->samples + source->writePacket * source->bufferSize;
                    *packet->media.pdwCompletedSize = size;
                done:
                    packet->position = source->position;
                    if (looped) {
                        source->position = loopPosition - loopSize + size;
                    } else {
                        source->position += size;
                    }
                    if (good && !*packet->media.pdwStatus) {
                        LOCK(source->lock);
                        source->writePacket++;
                        if (source->writePacket == source->numBuffers) {
                            source->writePacket = 0;
                        }
                        packet->filled = filled;
                        UNLOCK(source->lock);
                    }
                }
                if (source->node.state == rwaNODESTATEPLAYING && source->writePacket == source->readPacket &&
                    !source->packets[source->writePacket].filled) {
                    source->node.state = rwaNODESTATESTARVED;
                }
                break;
            }
            }
        }
        UNLOCK(wmaSourcesLock);
        Sleep(34);
    }
    UNLOCK(wmaThreadEnd);
    return NULL;
}

/* the first source starts the thread */
// FUNCTION: 0x0020EF80
static RwBool WmaThreadOpen(void)
{
    if (!wmaNumSources) {
        wmaThreadRuns = TRUE;
        rwLinkListInitialize(&wmaSources);
        if (_rwaSemaphoreCreate(&wmaSourcesLock, 1, 1)) {
            if (_rwaSemaphoreCreate(&wmaThreadEnd, 0, 1)) {
                if (_rwaThreadInitialize(&wmaThread, WmaThreadRun, _rwaThreadPriority, 0) && _rwaThreadStart(&wmaThread, NULL)) {
                    goto running;
                }
                CloseHandle(wmaThreadEnd);
            }
            CloseHandle(wmaSourcesLock);
        }
        return FALSE;
    }
running:
    wmaNumSources++;
    return TRUE;
}

/* starts the thread if this is the first source, allocates the buffers, opens the decoder on the file, and makes up a stream header with one
   segment and one substream from what the file says of itself */
// FUNCTION: 0x0020F030
static RwaObject *WmaSourceConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaWmaSource       *source = RwaObjectGetData(object, RwaWmaSource);
    RwaWmaSourceParams *sourceParams = (RwaWmaSourceParams *)params;
    RwaWmaPosition     *positions;
    RwaWmaPacket       *packets;
    RwaBufferRelease   *release;
    RwaSubstream       *substream;
    RwUInt32            i;
    RwChar             *name;
    HANDLE              handle;
    WAVEFORMATEX        waveFormat;

    if (!_rwaNodeConstruct(object, parent, params, alloc, data)) {
        return NULL;
    }
    ((RwaWmaSourceNode *)object)->source.implementation =
        RwaImplementationCreate(RwaInterfaceFind(&rwaUUIDStreamSourceInterface), object->cls, sourceParams->node.mallocFn,
                                sourceParams->node.hint);
    source->numBuffers = sourceParams->numBuffers;
    source->flags = 0;
    if (!sourceParams->bufferSize) {
        sourceParams->bufferSize = sourceParams->numBuffers * (15 * 1024);
    }
    if (!WmaThreadOpen()) {
        RwaImplementationRelease(((RwaWmaSourceNode *)object)->source.implementation);
        _rwaNodeDeinitialize(object, NULL, NULL);
        return NULL;
    }
    source->bufferSize = sourceParams->bufferSize / sourceParams->numBuffers;
    source->minEmpty = sourceParams->minEmpty;
    source->buffers = (RwaBufferDesc *)RwaMalloc(
        source->numBuffers * (sizeof(RwaBufferDesc) + sizeof(RwaWmaPosition) + sizeof(RwaWmaPacket) + source->bufferSize) + sizeof(RwUInt32),
        rwMEMHINTDUR_EVENT | rwaID_OBJECT);
    if (!source->buffers) {
        WmaThreadClose();
        RwaImplementationRelease(source->implementation);
        _rwaNodeDeinitialize(object, NULL, NULL);
        return NULL;
    }
    positions = (RwaWmaPosition *)(source->buffers + source->numBuffers);
    packets = (RwaWmaPacket *)(positions + source->numBuffers);
    source->samples = (RwUInt8 *)(packets + source->numBuffers);
    source->segment.substreamSizes = (RwUInt32 *)(source->samples + source->numBuffers * source->bufferSize);
    source->packets = packets;
    source->writePacket = 0;
    source->readPacket = 0;
    memset(source->packets, 0, source->numBuffers * sizeof(RwaWmaPacket));
    release = &source->release;
    release->function = WmaSourceReleaseBuffer;
    release->data = object;
    for (i = 0; i < source->numBuffers; i++) {
        source->buffers[i].flags = 0;
        source->buffers[i].data = object;
        source->buffers[i].release = &source->release;
        source->buffers[i].size = source->bufferSize;
        source->buffers[i].position = &positions[i].position;
        positions[i].position.segment.index = 0;
        positions[i].position.segmentKind = rwaPOSITIONSEGMENTINDEX;
        positions[i].position.offsetKind = rwaPOSITIONOFFSETSAMPLES;
        positions[i].position.offset.samples = 0;
        source->packets[i].media.pdwStatus = &source->packets[i].status;
        source->packets[i].media.pdwCompletedSize = &source->packets[i].completedSize;
    }
    ((RingInitializeFn)_rwaBufferRingInitialize)(&source->ring, source->buffers, source->numBuffers);
    name = NULL;
    handle = NULL;
    if (!_rwaSemaphoreCreate(&source->lock, 1, 1)) {
        RwaFree(source->buffers);
        WmaThreadClose();
        RwaImplementationRelease(source->implementation);
        _rwaNodeDeinitialize(object, NULL, NULL);
        return NULL;
    }
    switch (sourceParams->fileKind) {
    case rwaWMAFILENAME:
        name = sourceParams->file.name;
        break;
    case rwaWMAFILEHANDLE:
        handle = sourceParams->file.handle;
        break;
    }
    if (FAILED(WmaCreateDecoderEx(name, handle, FALSE, sourceParams->bufferSize * sourceParams->numBuffers, sourceParams->numBuffers,
                                  sourceParams->yieldRate, &waveFormat, &source->decoder))) {
        CloseHandle(source->lock);
        RwaFree(source->buffers);
        WmaThreadClose();
        RwaImplementationRelease(source->implementation);
        _rwaNodeDeinitialize(object, NULL, NULL);
        return NULL;
    }
    /* these are the locals of a block: declared at the top of the function, the compiler takes them for something that source may point to, and
     * keeps the order of the stores to both */
    {
        WMAXMOFileHeader   fileHeader;
        WMAXMOFileContDesc texts;
        struct {
            WCHAR title[128];
            WCHAR author[128];
            WCHAR description[128];
        } strings;                          /* one structure: it gives the game's order in the frame */

        source->title[0] = 0;
        source->author[0] = 0;
        source->description[0] = 0;
        texts.pTitle = strings.title;
        texts.wTitleLength = 128;
        texts.pAuthor = strings.author;
        texts.wAuthorLength = 128;
        texts.pCopyright = NULL;
        texts.wCopyrightLength = 0;
        texts.pDescription = strings.description;
        texts.wDescriptionLength = 128;
        texts.pRating = NULL;
        texts.wRatingLength = 0;
        if (SUCCEEDED(XWmaFileMediaObject_GetFileContentDescription(source->decoder, &texts))) {
            WideCharToMultiByte(CP_ACP, 0, texts.pTitle, texts.wTitleLength, source->title, 128, NULL, NULL);
            WideCharToMultiByte(CP_ACP, 0, texts.pAuthor, texts.wAuthorLength, source->author, 128, NULL, NULL);
            /* the game's bug: the author's length */
            WideCharToMultiByte(CP_ACP, 0, texts.pDescription, texts.wAuthorLength, source->description, 128, NULL, NULL);
        }
        if (FAILED(XWmaFileMediaObject_GetFileHeader(source->decoder, &fileHeader))) {
            XWmaFileMediaObject_Release(source->decoder);
            CloseHandle(source->lock);
            RwaFree(source->buffers);
            WmaThreadClose();
            RwaImplementationRelease(source->implementation);
            _rwaNodeDeinitialize(object, NULL, NULL);
            return NULL;
        }
        source->duration = fileHeader.dwDuration;
        source->bitRate = fileHeader.dwBitrate;
    }
    source->position = 0;
    source->seekTime = 0;
    if (SUCCEEDED(XWmaFileMediaObject_GetLength(source->decoder, &source->length))) {
        _rwaStreamHeaderInitialize(&source->header);
        substream = &source->substream;
        _rwaSubstreamInitialize(substream);
        _rwaStreamSegmentInitialize(&source->segment);
        source->header.segments = &source->segment;
        source->header.numSegments = 1;
        source->header.numSubstreams = 1;
        source->header.bufferSize = source->bufferSize;
        source->header.substreams = substream;
        source->header.dataOffset = 0;
        source->header.pad1C = 0x800;
        RwaUniqueIDSetName(&source->header.id, source->title);
        RwaUniqueIDSetName(&source->segment.id, source->author);

        RwaWaveFormatInitialize(&source->format);
        source->format.bitDepth = (RwUInt8)waveFormat.wBitsPerSample;
        source->format.codec = &rwaUUIDCodecPCM;
        source->format.dataSize = source->length;
        source->format.numChannels = (RwUInt8)waveFormat.nChannels;
        source->format.sampleRate = waveFormat.nSamplesPerSec;
        RwaUniqueIDSetName(&substream->id, source->description);
        substream->format = &source->format;
        substream->bytesPerBlock = (RwUInt16)RwaWaveFormatGetBlockSize(&source->format);
        substream->pieceSize = source->substream.bytesPerBlock;
        substream->bufferSize = source->header.bufferSize;
        substream->interleave = (RwUInt16)(source->substream.bufferSize / source->substream.pieceSize);
        substream->samplesPerBlock = RwaWaveFormatGetSamplesPerBlock(&source->format);
        substream->pad10 = source->substream.bufferSize;
        *source->segment.substreamSizes = waveFormat.nChannels * source->duration * waveFormat.nSamplesPerSec / substream->samplesPerBlock *
                                          substream->bytesPerBlock / 1000;
        _rwaNodeUpdate(object);
        if (rwLLLinkAttached(&object->sibling)) {
            rwLinkListRemoveLLLink(&object->sibling);
            rwLLLinkInitialize(&object->sibling);
        }
        rwLLLinkInitialize(&source->link);
        return object;
    }
    XWmaFileMediaObject_Release(source->decoder);
    CloseHandle(source->lock);
    RwaFree(source->buffers);
    WmaThreadClose();
    RwaImplementationRelease(source->implementation);
    _rwaNodeDeinitialize(object, NULL, NULL);
    return NULL;
}

// FUNCTION: 0x0020F690
static void WmaSourceClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDWmaSourceClass, NULL);
    cls->size = sizeof(RwaWmaSource);
    RwaClassSetAlignment(cls);
    cls->construct = WmaSourceConstruct;
    cls->destruct = WmaSourceDestruct;
    cls->defaultParams = WmaSourceDefaultParams;
    cls->paramsSize = sizeof(RwaWmaSourceParams);
    cls->pinTable = &wmaSourcePins;
}

// FUNCTION: 0x0020F8D0
RwaClass *_rwaWmaSourceClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *streamInterface;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &wmaSourceClass, &wmaSourceAttributes,
                         &wmaSourcePinList, rwMEMHINTDUR_EVENT | rwaID_OBJECT);
    if (!cls) {
        return NULL;
    }
    WmaSourceClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, wmaSourceSetTable, 5, wmaSourceGetTable, 5)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    streamInterface = RwaInterfaceFind(&rwaUUIDStreamSourceInterface);
    if (!streamInterface) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, streamInterface);
    return cls;
}
