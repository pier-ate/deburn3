/*
 * RenderWare Audio, core: waves.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /G6
#include "renderware/audio/rwawave.h"

/* what _rwaObjectFindByClassCallBack takes */
typedef struct ObjectQuery {
    RwaObject *object;
    RwaClass  *cls;
} ObjectQuery;

/* the class of the waves in the sound memory of the Xbox, which a wave gets if none is named (xbox/rwaxboxwave.c) */
// GLOBAL: 0x0036EC04
extern const RwUUID rwaUUIDXboxWaveClass;

/* the conversion of the data between formats (convert/rwaconvert.c) */
/* where the sample at offset in data of format stands in data of target */
// EXTERN: 0x00204B60
RwUInt32 _rwaConvertGetOffset(RwaWaveFormat *format, void *data, RwUInt32 offset, RwaWaveFormat *target);
/* bytes that format->dataSize bytes will have in target */
// EXTERN: 0x00204B90
RwUInt32 _rwaConvertGetSize(RwaWaveFormat *format, void *data, RwaWaveFormat *target);
// EXTERN: 0x00204BB0
RwBool   _rwaConvert(RwaWaveFormat *format, void *data, void *unknown, RwaWaveFormat *target, void *targetData);

// GLOBAL: 0x0041B76C
static RwaFreeList waveFreeList = {0};
// GLOBAL: 0x0041B790
static RwBool wavesOpen = 0;
/* the last RwaWaveConvert; read by nobody */
// GLOBAL: 0x0041B794
static RwaWave *lastWave = 0;
// GLOBAL: 0x0041B798
static RwUInt32 lastPosition = 0;

// FUNCTION: 0x001FA8A0
RwBool _rwaWaveOpen(void)
{
    if (RwaFreeListCreate(sizeof(RwaWave), 16, 8, 0, &waveFreeList, rwMEMHINTDUR_GLOBAL | rwaID_WAVE)) {
        wavesOpen = TRUE;
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FA8D0
void _rwaWaveClose(void)
{
    RwaFreeListDestroy(&waveFreeList);
    wavesOpen = FALSE;
}

/* a copy with memory of its own for the extra data; FALSE = no memory */
#define WaveFormatCopy(dst, src, failed)                                                                                 \
    do {                                                                                                                 \
        RwaWaveFormatInitialize(dst);                                                                                    \
        *(dst) = *(src);                                                                                                 \
        if ((src)->extra && (src)->extraSize > 0) {                                                                      \
            (dst)->extra = RwaMalloc((src)->extraSize, rwMEMHINTDUR_EVENT | rwaID_WAVE);                                 \
            if (!(dst)->extra) {                                                                                         \
                failed;                                                                                                  \
            }                                                                                                            \
            memcpy((dst)->extra, (src)->extra, (src)->extraSize);                                                        \
        }                                                                                                                \
    } while (0)

// FUNCTION: 0x001FA8F0
static void WaveFree(RwaWave *wave)
{
    if (wave->flags & rwaWAVEFLAGCLASSDATA) {
        RwaFree(wave->classData);
    }
    if (wave->flags & rwaWAVEFLAGFREELIST) {
        if (wave->waveClass->waveFreeList) {
            RwaFreeListFree(wave->waveClass->waveFreeList, wave);
        } else {
            RwaFreeListFree(&waveFreeList, wave);
        }
    } else if (!(wave->flags & rwaWAVEFLAGUSERMEMORY)) {
        RwaFree(wave);
    }
}

/* what the wave is played as: target if the class can do that, else the class's own choice, else as it is */
// FUNCTION: 0x001FA940
static void WaveSetTargetFormat(RwaWave *wave, RwaWaveFormat *format, RwaWaveFormat *target)
{
    RwaWaveClass *waveClass = wave->waveClass;
    RwaWaveFormat own;

    if (target && target->codec && waveClass->numFormats > 0) {
        if (!RwaWaveClassSupportsFormat(waveClass, target)) {
            return;
        }
    } else {
        const RwaWaveFormatRange *range = NULL;

        if (waveClass->formats) {
            range = waveClass->formats[waveClass->defaultFormat];
        }
        if (!range) {
            if (!target) {
                target = format;
            }
        } else {
            _rwaWaveFormatFromRange(range, &own, TRUE);
            own.sampleRate = format->sampleRate;
            own.extra = format->extra;
            own.extraSize = format->extraSize;
            target = &own;
        }
    }
    if (RwaWaveFormatEquals(format, target)) {
        target->extra = format->extra;
        target->extraSize = format->extraSize;
    }
    target->dataSize = _rwaConvertGetSize(format, NULL, target);
    WaveFormatCopy(&wave->targetFormat, target, return);
}

// FUNCTION: 0x001FAA50
RwaWave *_rwaWaveInstance(RwaWaveClass *waveClass, void *params, void *unused3, void *unused4, RwBool positional, RwaWave *wave)
{
    if (!waveClass) {
        waveClass = RwaWaveClassFind(&rwaUUIDXboxWaveClass);
    }
    if (!params) {
        ObjectQuery query;

        query.object = NULL;
        query.cls = waveClass->parent;
        RwaObjectForAll(_rwaObjectFindByClassCallBack, &query);
        params = query.object;
    }
    if (waveClass->waveDataSize && !wave->classData) {
        wave->classData = RwaMalloc(waveClass->waveDataSize, rwMEMHINTDUR_EVENT | rwaID_WAVE);
        wave->flags |= rwaWAVEFLAGCLASSDATA;
    }
    wave->waveClass = waveClass;
    wave->params = params;
    if (!RwaWaveClassSupportsFormat(waveClass, &wave->targetFormat)) {
        WaveSetTargetFormat(wave, &wave->format, NULL);
    }
    if (positional && wave->targetFormat.numChannels == 1) {
        wave->flags |= rwaWAVEFLAGPOSITIONAL;
    }
    return wave;
}

// FUNCTION: 0x001FAB00
void RwaWaveDestroy(RwaWave *wave)
{
    if (wave->waveClass->destroy) {
        wave->waveClass->destroy(wave);
    }
    RwaWaveFormatDestroy(&wave->format);
    RwaWaveFormatDestroy(&wave->targetFormat);
    _rwaWaveDictRemoveWave(wave);
    RwaUniqueIDDeinitialize(&wave->id);
    WaveFree(wave);
}

// FUNCTION: 0x001FAB90
void _rwaWaveSetHasData(RwaWave *wave, RwBool hasData)
{
    if (hasData) {
        wave->flags |= rwaWAVEFLAGHASDATA;
    } else {
        wave->flags &= ~rwaWAVEFLAGHASDATA;
    }
}

// FUNCTION: 0x001FABB0
RwBool _rwaWaveIsBusy(RwaWave *wave)
{
    if (!wave->waveClass->isBusy) {
        return FALSE;
    }
    return wave->waveClass->isBusy();
}

// FUNCTION: 0x001FABD0
void _rwaWaveSwapEndian(RwaWave *wave)
{
    RwaWave  swapped;
    RwUInt8 *dst = (RwUInt8 *)&swapped;

    _rwaChunkHeaderSwapEndian((RwaChunkHeader *)&wave->id);
    *(RwaUniqueID *)dst = wave->id;
    dst += sizeof(RwaUniqueID);
    *(RwaWaveClass **)dst = wave->waveClass;
    dst += sizeof(RwaWaveClass *);
    _rwaWaveFormatSwapEndian(&wave->format);
    *(RwaWaveFormat *)dst = wave->format;
    dst += sizeof(RwaWaveFormat);
    _rwaWaveFormatSwapEndian(&wave->targetFormat);
    *(RwaWaveFormat *)dst = wave->targetFormat;
    dst += sizeof(RwaWaveFormat);
    _rwaSwapEndian(&dst, &wave->pad48, sizeof(wave->pad48));
    _rwaSwapEndian(&dst, &wave->data, sizeof(wave->data));
    _rwaSwapEndian(&dst, &wave->classData, sizeof(wave->classData));
    _rwaSwapEndian(&dst, &wave->flags, sizeof(wave->flags));
    *(void **)dst = wave->params;
    *wave = swapped;
}

// FUNCTION: 0x001FACB0
void RwaWaveSetFlag80(RwaWave *wave, RwBool set)
{
    if (set) {
        wave->flags |= rwaWAVEFLAG80;
    } else {
        wave->flags &= ~rwaWAVEFLAG80;
    }
}

// FUNCTION: 0x001FACE0
RwBool RwaWaveGetFlag80(const RwaWave *wave)
{
    return (RwUInt8)(wave->flags & rwaWAVEFLAG80) != 0;
}

// FUNCTION: 0x001FACF0
RwaWave *RwaWaveCreate(RwaWaveClass *waveClass, void *params, const RwaWaveFormat *format, RwaWaveFormat *target, RwBool positional,
                       RwaWave *wave)
{
    if (wave) {
        wave->flags = rwaWAVEFLAGUSERMEMORY;
    } else {
        RwaWave *allocated;

        if (!waveClass->waveDataSize) {
            allocated = (RwaWave *)RwaFreeListAlloc(&waveFreeList, rwMEMHINTDUR_EVENT | rwaID_WAVE);
        } else {
            if (!waveClass->waveFreeList) {
                waveClass->waveFreeList =
                    RwaFreeListCreate(sizeof(RwaWave), 8, 1, 1, NULL, rwMEMHINTDUR_EVENT | rwaID_WAVE);
                if (!waveClass->waveFreeList) {
                    return NULL;
                }
            }
            allocated = (RwaWave *)RwaFreeListAlloc(waveClass->waveFreeList, rwMEMHINTDUR_EVENT | rwaID_WAVE);
        }
        if (allocated) {
            allocated->flags = rwaWAVEFLAGFREELIST;
            wave = allocated;
        } else {
            return NULL;
        }
    }
    RwaUniqueIDInitialize(&wave->id);
    wave->data = NULL;
    wave->pad48 = 0;
    wave->waveClass = waveClass;
    wave->params = params;
    WaveFormatCopy(&wave->format, format, return NULL);
    WaveSetTargetFormat(wave, (RwaWaveFormat *)format, target);
    if (wave->targetFormat.numChannels == 1) {
        wave->flags |= positional ? rwaWAVEFLAGPOSITIONAL : 0;
    }
    if (wave->waveClass->waveDataSize) {
        wave->classData = RwaMalloc(waveClass->waveDataSize, rwMEMHINTDUR_EVENT | rwaID_WAVE);
        wave->flags |= rwaWAVEFLAGCLASSDATA;
    } else {
        wave->classData = NULL;
    }
    if (wave->waveClass->create && !wave->waveClass->create(wave, params)) {
        WaveFree(wave);
        return NULL;
    }
    RwaWaveDictAddWave(_rwaWaveDictGetCurrent(), wave);
    return wave;
}

// FUNCTION: 0x001FAE90
// NONMATCHING: 7 rows: data and size stand in ecx and eax for the call of write, here the other way round; one more register further on.
// In the game size has eax before data gets a register, so size had a register of its own there; here it is only a temporary (rwtrace.py).
// Tried: copies of the parameters, a result of its own, names for class, size, data and flags, write as an inline function, the forms of the
// waiting loop, rwperm.py twice; write declared last: 9 to 7 (rwaA).
RwaWave *RwaWaveConvert(RwaWave *wave, RwUInt32 position, void *data, RwUInt32 size)
{
    RwaWaveFormat *format = &wave->format;
    RwaWaveFormat *target = &wave->targetFormat;
    RwaWaveFormat  piece;
    void          *converted = NULL;
    RwaWave *(*write)(RwaWave *, RwUInt32, const void *, RwUInt32) = wave->waveClass->write;

    if (!write) {
        return NULL;
    }
    if (!RwaWaveFormatEquals(format, target)) {
        piece = *format;
        position = _rwaConvertGetOffset(&piece, data, position, target);
        piece.dataSize = size;
        size = _rwaConvertGetSize(&piece, data, target);
        converted = RwaMallocAligned(size, rwMEMHINTDUR_EVENT | rwaID_WAVE);
        if (!converted) {
            return NULL;
        }
        if (!_rwaConvert(&piece, data, NULL, target, converted)) {
            RwaFreeAligned(converted);
            return NULL;
        }
        data = converted;
    }
    lastWave = wave;
    lastPosition = position;
    wave = write(wave, position, data, size);
    wave->flags |= rwaWAVEFLAGHASDATA;
    if (converted) {
        while (_rwaWaveIsBusy(wave)) {
        }
        RwaFreeAligned(converted);
    }
    return wave;
}
