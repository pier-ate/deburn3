/*
 * RenderWare Audio, streams: the voices and buffers of a wave source (stream/rwawavesource.c).
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <string.h>

#include "renderware/audio/rwawavesource.h"
#include "renderware/audio/rwauuid.h"


typedef struct WaveQueuePlayAnswer {
    RwBool   canPlay;                   /* +0x00 */
    RwUInt32 frame;                     /* +0x04 */
} WaveQueuePlayAnswer;                  /* 0x08 */

typedef struct WaveQueueSync {
    RwUInt32 used;                      /* +0x00 */
    RwUInt32 frame;                     /* +0x04 */
    RwBool   inSync;                    /* +0x08 */
} WaveQueueSync;                        /* 0x0C */

/* the voice objects are part of the source's own memory; what the caller gave is asked first */
typedef struct WaveQueueAlloc {
    RwaObjectAllocFn alloc;             /* +0x00 */
    void            *data;              /* +0x04 */
    RwaVoice        *voice;             /* +0x08 */
} WaveQueueAlloc;                       /* 0x0C */

typedef struct WaveQueueFree {
    RwaObjectFreeFn freeFn;             /* +0x00 */
    void           *data;               /* +0x04 */
    RwaVoice       *voice;              /* +0x08 */
} WaveQueueFree;                        /* 0x0C */

/* used by stream/rwawavesource.c only; it is defined here because it lies between the data of core/rwatype.c and core/rwalength.c, as this file does */
// GLOBAL: 0x003C202C
RwaNodePins _rwaWaveSourcePins = {1, NULL, 0, 0x20, 0};

// GLOBAL: 0x0041C5C0
static void *silenceData = NULL;
// GLOBAL: 0x0041C5C4
static RwUInt32 silenceSize = 0;

/* only the first call counts */
// FUNCTION: 0x001FEEB0
void _rwaWaveQueueSetSilenceSize(RwUInt32 size)
{
    if (!silenceData) {
        silenceSize = size;
        silenceData = RwaMallocAligned(size, rwMEMHINTDUR_EVENT | rwaID_WAVEQUEUE);
        memset(silenceData, 0, silenceSize);
    }
}

// FUNCTION: 0x001FEF00
void _rwaWaveQueueForAllInGroup(RwaWaveSource *source, RwaWaveSourceCallBack callBack, void *data)
{
    RwLinkList *group = source->group;
    RwLLLink   *link = rwLinkListGetFirstLLLink(group);

    while (link != rwLinkListGetTerminator(group)) {
        if (!callBack(rwLLLinkGetData(link, RwaWaveSource, link), data)) {
            break;
        }
        link = rwLLLinkGetNext(link);
    }
}

// FUNCTION: 0x001FEF40
static void *WaveQueueCanPlay(RwaWaveSource *source, void *data)
{
    if (source->samplesFilled) {
        *(RwBool *)data = TRUE;
        return source;
    }
    *(RwBool *)data = FALSE;
    return NULL;
}

// FUNCTION: 0x001FEF70
static void *WaveQueueSetCanPlay(RwaWaveSource *source, void *data)
{
    const WaveQueuePlayAnswer *answer = (const WaveQueuePlayAnswer *)data;

    source->playFrame = answer->frame;
    source->canPlay = answer->canPlay;
    return source;
}

/* TRUE when every source of the group has a buffer; the group is asked once in a frame */
// FUNCTION: 0x001FEF90
RwBool _rwaWaveQueueGroupCanPlay(RwaWaveSource *source, RwUInt32 frame)
{
    if (source->playFrame < frame) {
        WaveQueuePlayAnswer answer;
        RwBool              canPlay;

        _rwaWaveQueueForAllInGroup(source, WaveQueueCanPlay, &canPlay);
        answer.canPlay = canPlay;
        answer.frame = frame;
        _rwaWaveQueueForAllInGroup(source, WaveQueueSetCanPlay, &answer);
    }
    return source->canPlay;
}

// FUNCTION: 0x001FEFF0
static void *WaveQueueCheckSync(RwaWaveSource *source, void *data)
{
    WaveQueueSync *sync = (WaveQueueSync *)data;

    if (sync->used != source->numUsed) {
        sync->inSync = FALSE;
        if (sync->used < source->numUsed) {
            sync->used = source->numUsed;
        }
    }
    return source;
}

// FUNCTION: 0x001FF020
static void *WaveQueueSetSync(RwaWaveSource *source, void *data)
{
    const WaveQueueSync *sync = (const WaveQueueSync *)data;

    source->inSync = sync->inSync;
    source->syncFrame = sync->frame;
    source->syncUsed = sync->used;
    return source;
}

/* FALSE while another source of the group has taken fewer buffers than this one */
// FUNCTION: 0x001FF050
RwBool _rwaWaveQueueMayTakeInput(RwaWaveSource *source, RwUInt32 frame)
{
    if (source->syncFrame < frame) {
        WaveQueueSync sync;

        sync.used = source->numUsed;
        sync.inSync = TRUE;
        sync.frame = frame;
        _rwaWaveQueueForAllInGroup(source, WaveQueueCheckSync, &sync);
        _rwaWaveQueueForAllInGroup(source, WaveQueueSetSync, &sync);
    }
    if (source->inSync || source->numUsed < source->syncUsed) {
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FF0C0
static RwaObject *WaveQueueVoiceAlloc(RwaClass *cls, void *data, void *params, RwUInt32 size)
{
    WaveQueueAlloc *alloc = (WaveQueueAlloc *)data;
    RwaVoiceParams *voiceParams = (RwaVoiceParams *)params;
    RwaObject      *result = NULL;
    RwaObject      *object;

    if (cls == RwaClassFindByUUID(NULL, &rwaUUIDXboxVoiceClass, NULL)) {
        result = &alloc->voice->object;
    }
    voiceParams->headroom = 1.0f;
    voiceParams->flags |= rwaVOICEFLAGHEADROOM;
    if (alloc->alloc) {
        object = alloc->alloc(cls, alloc->data, params, size);
        if (object) {
            return object;
        }
    }
    return result;
}

// FUNCTION: 0x001FF120
static void WaveQueueVoiceFree(void *memory, void *data)
{
    WaveQueueFree *freeData = (WaveQueueFree *)data;
    RwaObject     *object = (RwaObject *)memory;

    if (freeData->freeFn) {
        freeData->freeFn(memory, freeData->data);
        return;
    }
    if (object->cls == RwaClassFindByUUID(NULL, &rwaUUIDXboxVoiceClass, NULL)) {
        memset(freeData->voice, 0xCD, sizeof(RwaVoice));
        return;
    }
    _rwaClassFreeObject(object, freeData->freeFn, freeData->data);
}

// FUNCTION: 0x001FF180
RwUInt32 _rwaWaveQueueGetPlayingBuffer(RwaWaveSource *source)
{
    RwaVoice *voice = &source->voices->voice;

    if (RwaVoiceIsPlaying(voice)) {
        return RwaVoiceGetPlayPosition(voice) / source->voiceSamples;
    }
    return source->playPosition / source->voiceSamples;
}

/* the sample of the ring that is heard now */
static __inline RwUInt32 WaveQueueGetPlayPosition(RwaWaveSource *source)
{
    RwaVoice *voice = &source->voices->voice;

    return RwaVoiceIsPlaying(voice) ? RwaVoiceGetPlayPosition(voice) : source->playPosition;
}

/* the buffers between the next one to fill and the one that is heard are free again; the latter's number */
// FUNCTION: 0x001FF1C0
RwUInt32 _rwaWaveQueueUpdatePlayed(RwaWaveSource *source)
{
    RwUInt32 playing = WaveQueueGetPlayPosition(source) / source->voiceSamples;
    RwUInt32 next = source->nextBuffer;
    RwUInt32 i;

    if (next < playing) {
        for (i = next; i < playing; i++) {
            source->buffers[i].filled = FALSE;
        }
    } else if (next > playing) {
        for (i = next; i < source->numBuffers; i++) {
            source->buffers[i].filled = FALSE;
        }
        for (i = 0; i < playing; i++) {
            source->buffers[i].filled = FALSE;
        }
    }
    return playing;
}

// FUNCTION: 0x001FF270
void _rwaWaveQueueCreate(RwaWaveSource *source)
{
    source->buffers = (RwaWaveSourceBuffer *)RwaMalloc(source->numBuffers * sizeof(RwaWaveSourceBuffer),
                                                       rwMEMHINTDUR_EVENT | rwaID_WAVEQUEUE);
}

// FUNCTION: 0x001FF2A0
void _rwaWaveQueueDestroy(RwaWaveSource *source)
{
    RwaFree(source->buffers);
}

// FUNCTION: 0x001FF2B0
void _rwaWaveQueueInitSilence(RwaWaveSource *source, RwBool unused)
{
    source->silence.flags = 0;
    source->silence.size = silenceSize;
    source->silence.data = silenceData;
    source->silence.release = NULL;
    source->silence.position = &source->buffers[0].position;
    source->flags |= rwaWAVESOURCEFLAGCANBESILENT;
}

/* the number of buffers that can be filled */
// FUNCTION: 0x001FF2F0
RwUInt32 _rwaWaveQueueGetNumFree(RwaWaveSource *source)
{
    RwUInt32 next = source->nextBuffer;
    RwUInt32 playing = WaveQueueGetPlayPosition(source) / source->voiceSamples;

    RwUInt32 count = 0;

    if (source->samplesFilled == 0) {
        return source->numBuffers;
    }
    if (next < playing) {
        count = playing - next;
    } else if (next > playing) {
        count = source->numBuffers - next + playing;
    } else {
        count = 0;
    }
    return count;
}

/* a voice has not finished its last copy */
// FUNCTION: 0x001FF360
RwBool _rwaWaveQueueIsCopying(RwaWaveSource *source)
{
    RwaWaveSourceVoice *voice = source->voices;
    RwUInt32            i;

    for (i = 0; i < source->numVoices; i++, voice++) {
        if (_rwaWaveIsBusy(&voice->wave)) {
            return TRUE;
        }
    }
    return FALSE;
}

// FUNCTION: 0x001FF3B0
void _rwaWaveQueueForAllVoices(RwaWaveSource *source, RwaWaveSourceVoiceCallBack callBack, void *data)
{
    RwaWaveSourceVoice *voice = source->voices;
    RwUInt32            i;

    for (i = 0; i < source->numVoices; i++, voice++) {
        if (!callBack(voice, data)) {
            break;
        }
    }
}

// FUNCTION: 0x001FF400
void *_rwaWaveQueueVoiceSetFrequency(RwaWaveSourceVoice *voice, void *data)
{
    RwaVoiceSetFrequency(&voice->voice, *(const RwReal *)data);
    return voice;
}

// FUNCTION: 0x001FF420
void *_rwaWaveQueueVoiceSetVolume(RwaWaveSourceVoice *voice, void *data)
{
    RwaVoiceSetVolume(&voice->voice, *(const RwReal *)data);
    return voice;
}

// FUNCTION: 0x001FF440
static void *WaveQueueVoiceSetPosition(RwaWaveSourceVoice *voice, void *data)
{
    RwaVoiceSetPlayPosition(&voice->voice, *(const RwUInt32 *)data);
    RwaVoiceSetLooped(&voice->voice, TRUE);
    return voice;
}

// FUNCTION: 0x001FF470
static void *WaveQueueVoicePlay(RwaWaveSourceVoice *voice, void *data)
{
    RwaVoicePlay(&voice->voice, *(const RwBool *)data);
    return voice;
}

/* gives the input back when all voices have copied their part of it */
// FUNCTION: 0x001FF490
RwBool _rwaWaveQueueReleaseInput(RwaWaveSource *source)
{
    if (source->numCopied == source->numVoices && source->input) {
        if (!_rwaWaveQueueIsCopying(source)) {
            RwaBufferDescRelease(source->input);
            source->input = NULL;
            source->flags &= ~rwaWAVESOURCEFLAGCOPYING;
            source->numUsed++;
            return TRUE;
        }
        source->flags |= rwaWAVESOURCEFLAGCOPYING;
    }
    return FALSE;
}

// FUNCTION: 0x001FF500
void _rwaWaveQueueGetInput(RwaWaveSource *source)
{
    _rwaWaveQueueReleaseInput(source);
    if (!source->input) {
        if (_rwaWaveQueueMayTakeInput(source, _rwaGetFrameCount())) {
            source->input = (RwaBufferDesc *)_rwaNodeOutputCall(&source->node.output);
            if (source->input) {
                source->numCopied = 0;
            }
            source->flags &= ~rwaWAVESOURCEFLAGNOTINSYNC;
        } else {
            source->flags |= rwaWAVESOURCEFLAGNOTINSYNC;
        }
    }
}

// FUNCTION: 0x001FF560
RwBool _rwaWaveQueueLastSeen(RwaWaveSource *source)
{
    return (RwUInt8)(source->flags & rwaWAVESOURCEFLAGLASTSEEN);
}

// FUNCTION: 0x001FF570
RwBool _rwaWaveQueueLastPlayed(RwaWaveSource *source)
{
    if (!source->buffers[source->lastBuffer].filled &&
        !source->buffers[(source->lastBuffer + source->numBuffers - 1) % source->numBuffers].filled) {
        return TRUE;
    }
    return FALSE;
}

/* the silence is being heard */
// FUNCTION: 0x001FF5B0
RwBool _rwaWaveQueueIsStarved(RwaWaveSource *source)
{
    if (source->flags & rwaWAVESOURCEFLAGSILENT) {
        return !source->buffers[source->silentBuffer].filled;
    }
    return FALSE;
}

// FUNCTION: 0x001FF5E0
void _rwaWaveQueueReset(RwaWaveSource *source)
{
    RwUInt32 i;

    source->flags = 0;
    source->lastBuffer = 0;
    source->silentBuffer = 0;
    source->playPosition = 0;
    source->nextBuffer = 0;
    source->samplesFilled = 0;
    source->position.segment.index = 0;
    source->position.segmentKind = rwaPOSITIONSEGMENTINDEX;
    source->position.offset.samples = 0;
    source->position.offsetKind = rwaPOSITIONOFFSETSAMPLES;
    source->nextVoice = 0;
    source->volume = 1.0f;
    source->canPlay = FALSE;
    source->playFrame = 0;
    source->inputBuffer = 0;
    source->numCopied = 0;
    source->numUsed = 0;
    source->syncUsed = 0;
    source->syncFrame = 0;
    for (i = 0; i < source->numBuffers; i++) {
        source->buffers[i].position.segment.index = 0;
        source->buffers[i].position.segmentKind = rwaPOSITIONSEGMENTINDEX;
        source->buffers[i].position.offset.samples = 0;
        source->buffers[i].position.offsetKind = rwaPOSITIONOFFSETSAMPLES;
        source->buffers[i].pad10 = 0;
        source->buffers[i].filled = FALSE;
    }
}

// FUNCTION: 0x001FF6A0
void _rwaWaveQueuePlay(RwaNode *node)
{
    RwaWaveSource *source = RwaObjectGetData(&node->object, RwaWaveSource);
    RwBool         play = TRUE;

    if (!RwaVoiceIsPlaying(&source->voices->voice) || (source->flags & rwaWAVESOURCEFLAGRESTART)) {
        if (_rwaWaveQueueGroupCanPlay(source, _rwaGetFrameCount())) {
            _rwaWaveQueueForAllVoices(source, WaveQueueVoiceSetPosition, &source->playPosition);
            _rwaWaveQueueForAllVoices(source, WaveQueueVoicePlay, &play);
            source->flags &= ~rwaWAVESOURCEFLAGRESTART;
        } else {
            node->node.state = rwaNODESTATEFILLING;
            return;
        }
    }
    node->node.state = rwaNODESTATEPLAYING;
}

// FUNCTION: 0x001FF730
void _rwaWaveQueuePause(RwaNode *node)
{
    RwaWaveSource *source = RwaObjectGetData(&node->object, RwaWaveSource);
    RwBool         play = FALSE;

    if (RwaVoiceIsPlaying(&source->voices->voice)) {
        source->playPosition = RwaVoiceGetPlayPosition(&source->voices->voice);
        _rwaWaveQueueForAllVoices(source, WaveQueueVoicePlay, &play);
    }
    node->node.state = rwaNODESTATEFILLING;
}

// FUNCTION: 0x001FF790
void _rwaWaveQueueStop(RwaNode *node)
{
    RwaWaveSource *source = RwaObjectGetData(&node->object, RwaWaveSource);
    RwBool         play = FALSE;

    source->playPosition = 0;
    _rwaWaveQueueForAllVoices(source, WaveQueueVoicePlay, &play);
    source->flags |= rwaWAVESOURCEFLAGRESTART;
    node->node.state = rwaNODESTATESTOPPING;
}

/* the format of one voice for data of this format: with fewer channels if the voices cannot have all of them; NULL = cannot be played.
   (The pointer into the list of formats is not set back for the next number of channels.) */
// FUNCTION: 0x001FF7D0
RwaWaveFormat *_rwaWaveQueueFindFormat(const RwaWaveFormat *source, RwaWaveFormat *format)
{
    RwaNodePins         *pins;
    RwaWaveFormatRange **range;
    RwUInt32             i;

    *format = *source;
    pins = (RwaNodePins *)RwaClassFindByUUID(NULL, &rwaUUIDWaveSourceClass, NULL)->pinTable;
    range = pins->list.formats;
    do {
        for (i = 0; i < pins->numFormats; i++, range++) {
            if (RwaWaveFormatIsInRange(*range, format)) {
                return format;
            }
        }
    } while (--format->numChannels);
    return NULL;
}

/* Makes the voices, each with a wave as long as all buffers together: one with one channel for every channel if the data comes that way
   (interleave 1), else one voice for all channels. Two voices are left and right. */
// FUNCTION: 0x001FF840
RwUInt32 _rwaWaveQueueCreateVoices(RwaNode *node, RwaObject *parent, RwaWaveSourceParams *params, RwaObjectAllocFn alloc,
                                   void *data)
{
    RwaWaveSource  *source = RwaObjectGetData(&node->object, RwaWaveSource);
    RwaSubstream   *substream = params->substream;
    RwUInt32        numVoices;
    RwUInt32        i;
    RwUInt32        objectFlags;
    WaveQueueAlloc  allocData;
    RwaWaveFormat   format;

    if (!_rwaWaveQueueFindFormat(substream->format, &format)) {
        return 0;
    }
    numVoices = 1;
    if (substream->interleave == 1) {
        format.numChannels = 1;
        numVoices = substream->format->numChannels;
    }
    source->voices = (RwaWaveSourceVoice *)RwaMalloc(numVoices * sizeof(RwaWaveSourceVoice), rwMEMHINTDUR_EVENT | rwaID_WAVEQUEUE);
    objectFlags = _rwaClassGetObjectFlags(RwaClassFindByUUID(NULL, &rwaUUIDXboxVoiceClass, NULL));
    allocData.data = data;
    allocData.alloc = alloc;
    source->voiceBytes = source->bufferSize / numVoices;
    format.dataSize = source->numBuffers * source->voiceBytes;
    format.pad19[0] = 1;
    source->numChannels = substream->format->numChannels;
    source->ringSamples = RwaWaveGetSamplesFromBytes(&format, format.dataSize);
    source->bufferSamples = RwaWaveGetSamplesFromBytes(&format, source->bufferSize);
    source->voiceSamples = source->bufferSamples / numVoices;
    for (i = 0; i < numVoices; i++) {
        RwaWaveSourceVoice *voice = &source->voices[i];

        if (!RwaXboxWaveCreate(parent, &format, &format, params->positional, &voice->wave)) {
            return 0;
        }
        voice->wave.flags |= 0x20;
        if (params->waveFlag40) {
            voice->wave.flags |= 0x40;
        } else {
            voice->wave.flags &= ~0x40;
        }
        allocData.voice = &voice->voice;
        if (!RwaVoiceCreate(parent, NULL, objectFlags, WaveQueueVoiceAlloc, &allocData)) {
            return 0;
        }
        RwaVoiceSetWave(&voice->voice, &voice->wave);
        RwaVoiceSetReverbLevel(&voice->voice, 0.0f);
    }
    if (numVoices == 2) {
        RwaVoiceSetPan(&source->voices[0].voice, -1.0f);
        RwaVoiceSetPan(&source->voices[1].voice, 1.0f);
    } else if (numVoices == 1) {
        RwaVoiceSetPan(&source->voices[0].voice, 0.0f);
    }
    source->numVoices = numVoices;
    return numVoices;
}

// FUNCTION: 0x001FFA60
void _rwaWaveQueueDestroyVoices(RwaNode *node, RwaObjectFreeFn freeFn, void *data)
{
    RwaWaveSource *source = RwaObjectGetData(&node->object, RwaWaveSource);
    WaveQueueFree  freeData;
    RwUInt32       i;

    freeData.data = data;
    freeData.freeFn = freeFn;
    for (i = 0; i < source->numVoices; i++) {
        RwaWaveSourceVoice *voice = &source->voices[i];

        RwaVoicePlay(&voice->voice, FALSE);
        RwaVoiceSetWave(&voice->voice, NULL);
        freeData.voice = &voice->voice;
        RwaObjectDestroy(&voice->voice.object, WaveQueueVoiceFree, &freeData);
        RwaXboxWaveDestroy(&voice->wave);
    }
    RwaFree(source->voices);
    source->voices = NULL;
}

/* Copies the input buffer into the ring, each voice's part into its wave, or silence if there is no input. It stops at a wave that is still
   busy and goes on with that voice in the next call. TRUE when a buffer has got all its parts; with silence only for the one behind the last. */
// FUNCTION: 0x001FFB10
RwBool _rwaWaveQueueFill(RwaWaveSource *source)
{
    RwBool result = FALSE;

    if (!(source->flags & (rwaWAVESOURCEFLAGCOPYING | rwaWAVESOURCEFLAGNOTINSYNC))) {
        RwaBufferDesc *input = source->input;
        RwBool         silent;
        RwUInt32       index;
        RwUInt32       before;
        RwUInt32       next;
        RwUInt32       position;
        RwUInt32       i;

        if (input) {
            silent = FALSE;
            index = source->inputBuffer;
            if (input->flags & rwaBUFFERFLAGLAST) {
                source->flags |= rwaWAVESOURCEFLAGLASTSEEN;
                source->lastBuffer = index;
            }
            if (source->flags & rwaWAVESOURCEFLAGSILENT) {
                source->flags &= ~rwaWAVESOURCEFLAGSILENT;
            }
        } else {
            silent = TRUE;
            input = &source->silence;
            if ((source->flags & rwaWAVESOURCEFLAGLASTSEEN) && !(source->flags & rwaWAVESOURCEFLAGSILENCEDONE)) {
                index = source->inputBuffer;
            } else {
                index = source->nextBuffer;
            }
            before = index;
            if (before == 0) {
                before = source->numBuffers;
            }
            before--;
            input->position = &source->buffers[before].position;
            source->silentBuffer = before;
            /* ONLY-MATCHING: both branches are the same, and the code is that of one test with ||. But the compiler counts two stores of 0,
               and only with both does the 0 keep its register across the loop below, as in the game */
            if (!(source->flags & rwaWAVESOURCEFLAGSILENT)) {
                source->numCopied = 0;
            } else if (source->numCopied == source->numVoices) {
                source->numCopied = 0;
            }
            result = FALSE;
            source->flags |= rwaWAVESOURCEFLAGSILENT;
        }
        position = source->voiceBytes * index;
        for (i = source->nextVoice; i < source->numVoices; i++) {
            RwaWave *wave = &source->voices[i].wave;

            if (_rwaWaveIsBusy(wave)) {
                result = FALSE;
                break;
            }
            RwaWaveConvert(wave, position, (RwUInt8 *)input->data + source->voiceBytes * i, source->voiceBytes);
            if (source->numCopied >= source->numVoices) {
                break;
            }
            source->numCopied++;
        }
        if (i == source->numVoices) {
            i = 0;
        }
        if (source->numCopied == source->numVoices) {
            source->buffers[index].position = *input->position;
            next = index + 1;
            if (next == source->numBuffers) {
                next = 0;
            }
            source->nextBuffer = next;
            if (!silent) {
                source->buffers[index].filled = TRUE;
                source->samplesFilled += source->bufferSamples;
                source->inputBuffer = source->nextBuffer;
                result = TRUE;
            } else if ((source->flags & rwaWAVESOURCEFLAGLASTSEEN) && !(source->flags & rwaWAVESOURCEFLAGSILENCEDONE)) {
                source->buffers[index].filled = TRUE;
                source->flags |= rwaWAVESOURCEFLAGSILENCEDONE;
                result = TRUE;
            }
        }
        source->nextVoice = i;
        return result;
    }
    return FALSE;
}
