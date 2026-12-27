/*
 * RenderWare Audio, core: the class of waves that lie in ordinary memory and no device plays.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwawave.h"

static RwaWave *NullWaveCreate(RwaWave *wave, void *params);
static void     NullWaveDestroy(RwaWave *wave);
static RwaWave *NullWaveWrite(RwaWave *wave, RwUInt32 offset, const void *data, RwUInt32 size);
static RwaWave *NullWaveRead(RwaWave *wave, const RwaWaveFormat *format, RwUInt32 offset, void *data);

// GLOBAL: 0x0036DC9C
const RwUUID rwaUUIDNullWaveClass = {0xCA5E5BE6, 0xB366, 0x4739, {0x8F, 0xA5, 0xF3, 0xC8, 0xBB, 0xD5, 0xE5, 0x29}};

// GLOBAL: 0x0041B888
static RwaWaveClass nullWaveClass = {0};

// FUNCTION: 0x001FC6D0
RwBool _rwaNullWaveClassClose(void)
{
    return RwaWaveClassDestroy(&nullWaveClass) != FALSE;
}

// FUNCTION: 0x001FC6F0
static RwaWave *NullWaveCreate(RwaWave *wave, void *params)
{
    wave->classData = NULL;
    wave->data = RwaMalloc(wave->targetFormat.dataSize, rwMEMHINTDUR_EVENT | rwaID_NULLWAVE);
    if (!wave->data) {
        return NULL;
    }
    if (!wave->targetFormat.codec) {
        wave->targetFormat = wave->format;
    }
    return wave;
}

// FUNCTION: 0x001FC740
static void NullWaveDestroy(RwaWave *wave)
{
    if (wave->data) {
        RwaFree(wave->data);
    }
}

// FUNCTION: 0x001FC760
static RwaWave *NullWaveWrite(RwaWave *wave, RwUInt32 offset, const void *data, RwUInt32 size)
{
    memcpy((RwUInt8 *)wave->data + offset, data, size);
    return wave;
}

// FUNCTION: 0x001FC790
static RwaWave *NullWaveRead(RwaWave *wave, const RwaWaveFormat *format, RwUInt32 offset, void *data)
{
    memcpy(data, (RwUInt8 *)wave->data + offset, format->dataSize);
    return wave;
}

// FUNCTION: 0x001FC7C0
RwaWaveClass *_rwaNullWaveClassOpen(void)
{
    RwaWaveClass *waveClass = RwaWaveClassCreate(NULL, &nullWaveClass);

    if (!waveClass) {
        return NULL;
    }
    RwaWaveClassSetID(waveClass, &rwaUUIDNullWaveClass, NULL);
    waveClass->create = NullWaveCreate;
    waveClass->destroy = NullWaveDestroy;
    waveClass->write = NullWaveWrite;
    waveClass->read = NullWaveRead;
    return waveClass;
}
