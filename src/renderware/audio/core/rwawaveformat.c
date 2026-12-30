/*
 * RenderWare Audio, core: wave formats and the classes of waves.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /G6
#include "renderware/audio/rwawave.h"

typedef struct WaveClassQuery {
    const RwUUID *uuid;
    RwaWaveClass *waveClass;
} WaveClassQuery;

#define NUMCODECS 9

// GLOBAL: 0x0036DBD8
const RwUUID rwaUUIDCodecVAG = {0xD9EA9798, 0xBBBC, 0x447B, {0x96, 0xB2, 0x65, 0x47, 0x59, 0x10, 0x2E, 0x16}};
// GLOBAL: 0x0036DBE8
const RwUUID rwaUUIDCodecPCM = {0xD01BD217, 0x3587, 0x4EED, {0xB9, 0xD9, 0xB8, 0xE8, 0x6E, 0xA9, 0xB9, 0x95}};
// GLOBAL: 0x0036DBF8
const RwUUID rwaUUIDCodecFloat = {0xDA1E4382, 0x2C99, 0x4C61, {0xAD, 0x99, 0x7F, 0x36, 0x4B, 0x21, 0x15, 0x37}};
// GLOBAL: 0x0036DC08
const RwUUID rwaUUIDCodecGameCubeADPCM = {0xF86215B0, 0x31D5, 0x4C29, {0xBD, 0x37, 0xCD, 0xBF, 0x9B, 0xD1, 0x0C, 0x53}};
// GLOBAL: 0x0036DC18
const RwUUID rwaUUIDCodecXboxADPCM = {0x632FA22B, 0x11DD, 0x458F, {0xAA, 0x27, 0xA5, 0xC3, 0x46, 0xE9, 0x79, 0x0E}};
// GLOBAL: 0x0036DC28
const RwUUID rwaUUIDCodecWMA = {0x3F1D8147, 0xB7C4, 0x41E6, {0xA6, 0x9B, 0x3C, 0xC0, 0x02, 0x5B, 0x33, 0xC7}};
// GLOBAL: 0x0036DC38
const RwUUID rwaUUIDCodecMP3 = {0xBACFB36E, 0x529D, 0x4692, {0xBF, 0x53, 0x32, 0x42, 0x56, 0xB0, 0x73, 0x4F}};
// GLOBAL: 0x0036DC48
const RwUUID rwaUUIDCodecMPEG2 = {0x34D09A54, 0x57D3, 0x409E, {0xA6, 0xAD, 0x2B, 0xC8, 0x45, 0xAE, 0xC3, 0x39}};
// GLOBAL: 0x0036DC58
const RwUUID rwaUUIDCodec36DC58 = {0x04C15BA7, 0xF907, 0x40AB, {0xA4, 0x9F, 0xEE, 0xFE, 0xF8, 0xC4, 0xD2, 0x96}};
// GLOBAL: 0x0036DC68
const RwUUID rwaUUIDCodecAC3 = {0xA30DB390, 0x58A9, 0x43C4, {0xB9, 0xD2, 0x55, 0xD8, 0x4D, 0x3A, 0xE7, 0x54}};
// GLOBAL: 0x0036DC78
const RwUUID rwaUUIDCodecIMAADPCM = {0xEF386593, 0xB611, 0x432D, {0x95, 0x7F, 0xA7, 0x1A, 0xDE, 0x44, 0x22, 0x7A}};

// GLOBAL: 0x0041B744
static RwaFreeList waveClassFreeList = {0};
// GLOBAL: 0x0041B768
static RwBool waveClassesOpen = 0;

/* the order is the number of the codec in files */
// GLOBAL: 0x003C1584
static const RwUUID *codecs[NUMCODECS] = {
    &rwaUUIDCodecVAG, &rwaUUIDCodecPCM, &rwaUUIDCodecFloat, &rwaUUIDCodecGameCubeADPCM, &rwaUUIDCodecXboxADPCM,
    &rwaUUIDCodecAC3, &rwaUUIDCodecWMA, &rwaUUIDCodecMP3, &rwaUUIDCodecIMAADPCM,
};

#define CodecIs(format, theUUID) (RwaUUIDCompare((format)->codec, &(theUUID)) == 0)

// FUNCTION: 0x001F9CC0
RwBool _rwaWaveClassOpen(void)
{
    waveClassesOpen = TRUE;
    if (RwaFreeListCreate(0x6C, 8, 8, 0, &waveClassFreeList, rwMEMHINTDUR_GLOBAL | rwaID_WAVECLASS)) {
        return TRUE;
    }
    waveClassesOpen = FALSE;
    return FALSE;
}

// FUNCTION: 0x001F9D00
const RwUUID *_rwaWaveClassForAllWaves(const RwUUID *uuid, RwaWaveCallBack callBack, void *data)
{
    RwUInt32 num = _rwaWaveDictGetCount();
    RwUInt32 i;

    for (i = 0; i < num; i++) {
        RwaWaveDict *dict = _rwaWaveDictGetByIndex(i);
        RwaListNode *node = dict->waves.next;

        while (node != &dict->waves) {
            RwaWave *wave = (RwaWave *)node->data;

            node = node->next;
            if (RwaUUIDCompare(wave->waveClass->id.uuid, uuid) == 0) {
                if (!callBack(wave, data)) {
                    break;
                }
            }
        }
    }
    return uuid;
}

// FUNCTION: 0x001F9D80
RwBool RwaWaveFormatEquals(const RwaWaveFormat *a, const RwaWaveFormat *b)
{
    return RwaUUIDCompare(a->codec, b->codec) == 0 && a->sampleRate == b->sampleRate && a->bitDepth == b->bitDepth
           && a->numChannels == b->numChannels && !((a->flags ^ b->flags) & ~rwaWAVEFORMATFLAGSTATICEXTRA);
}

// FUNCTION: 0x001F9DE0
RwUInt32 RwaWaveFormatGetBlockSize(const RwaWaveFormat *format)
{
    if (CodecIs(format, rwaUUIDCodecPCM)) {
        return format->bitDepth >> 3;
    }
    if (CodecIs(format, rwaUUIDCodecVAG)) {
        return 16;
    }
    if (CodecIs(format, rwaUUIDCodecFloat)) {
        return 4;
    }
    if (CodecIs(format, rwaUUIDCodecGameCubeADPCM)) {
        return 8;
    }
    if (CodecIs(format, rwaUUIDCodecXboxADPCM) || CodecIs(format, rwaUUIDCodecIMAADPCM)) {
        return format->numChannels == 1 ? 36 : 4;
    }
    if (CodecIs(format, rwaUUIDCodecMP3)) {
        RwUInt32 bitRate = format->extra ? *(const RwUInt32 *)format->extra : 128000;
        RwUInt32 sampleRate = format->sampleRate ? format->sampleRate : 48000;

        return bitRate * 144 / sampleRate;
    }
    return 0;
}

// FUNCTION: 0x001F9EE0
void RwaWaveFormatDestroy(RwaWaveFormat *format)
{
    if (!(format->flags & rwaWAVEFORMATFLAGSTATICEXTRA) && format->extra) {
        RwaFree(format->extra);
    }
    format->extra = NULL;
    format->extraSize = 0;
}

// FUNCTION: 0x001F9F10
RwaWaveClass *RwaWaveClassSetID(RwaWaveClass *waveClass, const RwUUID *uuid, RwChar *name)
{
    if (!RwaUniqueIDSetUUID(&waveClass->id, uuid)) {
        return NULL;
    }
    return RwaUniqueIDSetName(&waveClass->id, name) ? waveClass : NULL;
}

// FUNCTION: 0x001F9F40
RwBool RwaWaveClassDestroy(RwaWaveClass *waveClass)
{
    if (_rwaWaveClassIsUsed(waveClass, TRUE)) {
        return FALSE;
    }
    if (waveClass->destroyClass) {
        waveClass->destroyClass(waveClass);
    }
    if (waveClass->waveFreeList) {
        RwaFreeListDestroy(waveClass->waveFreeList);
    }
    if (waveClass->flags & rwaWAVECLASSFLAGOWNSFORMATS) {
        RwaFree((void *)waveClass->formats);
    }
    rwLinkListRemoveLLLink(&waveClass->link);
    RwaUniqueIDDeinitialize(&waveClass->id);
    if (waveClass->flags & rwaWAVECLASSFLAGFREELIST) {
        RwaFreeListFree(&waveClassFreeList, waveClass);
    }
    return TRUE;
}

// FUNCTION: 0x001F9FC0
static RwBool WaveClassFindCallBack(RwaClass *parent, RwaClass *cls, void *data)
{
    WaveClassQuery *query = (WaveClassQuery *)data;
    RwLLLink       *cur = rwLinkListGetFirstLLLink(&cls->list);

    while (cur != rwLinkListGetTerminator(&cls->list)) {
        RwaWaveClass *waveClass = rwLLLinkGetData(cur, RwaWaveClass, link);

        if (RwaUUIDCompare(waveClass->id.uuid, query->uuid) == 0) {
            query->waveClass = waveClass;
            return TRUE;
        }
        cur = rwLLLinkGetNext(cur);
    }
    return FALSE;
}

// FUNCTION: 0x001FA010
void _rwaWaveFormatFromRange(const RwaWaveFormatRange *range, RwaWaveFormat *format, RwBool initialize)
{
    if (initialize) {
        RwaWaveFormatInitialize(format);
    }
    format->bitDepth = range->bitDepth;
    format->codec = range->codec;
    format->numChannels = range->numChannels;
    format->flags = 0;
    if (range->flags & rwaWAVEFORMATFLAGUNSIGNED) {
        format->flags = rwaWAVEFORMATFLAGUNSIGNED;
    }
    if (range->flags & rwaWAVEFORMATFLAG4) {
        format->flags |= rwaWAVEFORMATFLAG4;
    }
}

// FUNCTION: 0x001FA070
RwBool RwaWaveFormatIsInRange(const RwaWaveFormatRange *range, const RwaWaveFormat *format)
{
    if (format->numChannels == range->numChannels && format->bitDepth == range->bitDepth
        && format->sampleRate >= range->minSampleRate && format->sampleRate <= range->maxSampleRate
        && RwaUUIDCompare(format->codec, range->codec) == 0 && !((range->flags ^ format->flags) & rwaWAVEFORMATFLAGUNSIGNED)) {
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: 0x001FA0D0
void RwaWaveClassSetFormats(RwaWaveClass *waveClass, const RwaWaveFormatRange **formats, RwUInt32 numFormats)
{
    if (waveClass->flags & rwaWAVECLASSFLAGOWNSFORMATS) {
        if (waveClass->formats) {
            RwaFree((void *)waveClass->formats);
        }
        waveClass->flags &= ~rwaWAVECLASSFLAGOWNSFORMATS;
    }
    waveClass->formats = formats;
    waveClass->numFormats = numFormats;
    waveClass->defaultFormat = 0;
}

// FUNCTION: 0x001FA110
RwUInt32 _rwaWaveFormatGetStreamSize(const RwaWaveFormat *format)
{
    RwUInt32 size = sizeof(RwaWaveFormat);

    if (format->codec) {
        size += sizeof(RwUUID);
    }
    if (format->extra) {
        size += format->extraSize;
    }
    return size;
}

// FUNCTION: 0x001FA130
RwBool RwaWaveClassSupportsFormat(const RwaWaveClass *waveClass, const RwaWaveFormat *format)
{
    RwUInt32                   num = waveClass->numFormats;
    const RwaWaveFormatRange **formats;
    RwBool                     supported = FALSE;
    RwUInt32                   i;

    if (num != 0) {
        formats = waveClass->formats;
        for (i = 0; i < num; i++) {
            if (RwaWaveFormatIsInRange(formats[i], format)) {
                supported = TRUE;
                break;
            }
        }
    } else {
        supported = TRUE;
    }
    return supported;
}

// FUNCTION: 0x001FA1C0
const RwUUID *_rwaWaveCodecFind(const RwUUID *uuid)
{
    RwUInt32 i;

    for (i = 0; i < NUMCODECS; i++) {
        if (RwaUUIDCompare(codecs[i], uuid) == 0) {
            return codecs[i];
        }
    }
    return NULL;
}

// FUNCTION: 0x001FA200
const RwUUID *_rwaWaveCodecGet(RwUInt32 index)
{
    return codecs[index];
}

// FUNCTION: 0x001FA210
RwUInt32 RwaWaveFormatGetSamplesPerBlock(const RwaWaveFormat *format)
{
    if (CodecIs(format, rwaUUIDCodecPCM)) {
        return 1;
    }
    if (CodecIs(format, rwaUUIDCodecVAG)) {
        return 28;
    }
    if (CodecIs(format, rwaUUIDCodecFloat)) {
        return 1;
    }
    if (CodecIs(format, rwaUUIDCodecAC3)) {
        return 1536;
    }
    if (CodecIs(format, rwaUUIDCodecGameCubeADPCM)) {
        return 14;
    }
    if (CodecIs(format, rwaUUIDCodecXboxADPCM) || CodecIs(format, rwaUUIDCodecIMAADPCM)) {
        RwaWaveFormat mono;

        if (format->numChannels == 1) {
            return 64;
        }
        mono = *format;
        mono.numChannels = 1;
        return RwaWaveFormatGetSamplesPerBlock(&mono) / (RwaWaveFormatGetBlockSize(&mono) / RwaWaveFormatGetBlockSize(format));
    }
    if (CodecIs(format, rwaUUIDCodecMP3) || CodecIs(format, rwaUUIDCodecMPEG2)) {
        return 1152;
    }
    if (CodecIs(format, rwaUUIDCodec36DC58)) {
        return 0;
    }
    return 384;
}

// FUNCTION: 0x001FA380
void _rwaWaveFormatSwapEndian(RwaWaveFormat *format)
{
    RwaWaveFormat swapped;
    RwUInt8      *dst = (RwUInt8 *)&swapped;

    _rwaSwapEndian(&dst, &format->sampleRate, sizeof(format->sampleRate));
    _rwaSwapEndian(&dst, &format->codec, sizeof(format->codec));
    _rwaSwapEndian(&dst, &format->dataSize, sizeof(format->dataSize));
    *dst = format->bitDepth;
    dst++;
    *dst = format->numChannels;
    dst++;
    *dst = format->pad0E[0];
    dst++;
    *dst = format->pad0E[1];
    dst++;
    _rwaSwapEndian(&dst, &format->extra, sizeof(format->extra));
    _rwaSwapEndian(&dst, &format->extraSize, sizeof(format->extraSize));
    *dst = format->flags;
    *format = swapped;
    format->pad19[0] = 0;
}

// FUNCTION: 0x001FA440
static RwBool WaveClassDestroyCallBack(RwaClass *parent, RwaClass *cls, void *data)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&cls->list);

    while (cur != rwLinkListGetTerminator(&cls->list)) {
        RwLLLink *next = rwLLLinkGetNext(cur);

        RwaWaveClassDestroy(rwLLLinkGetData(cur, RwaWaveClass, link));
        cur = next;
    }
    return FALSE;
}

// FUNCTION: 0x001FA470
RwaWaveClass *RwaWaveClassCreate(RwaClass *parent, RwaWaveClass *waveClass)
{
    if (!waveClass) {
        waveClass = (RwaWaveClass *)RwaFreeListAlloc(&waveClassFreeList, rwMEMHINTDUR_EVENT | rwaID_WAVECLASS);
        if (!waveClass) {
            return NULL;
        }
        waveClass->flags = rwaWAVECLASSFLAGFREELIST;
    } else {
        waveClass->flags = 0;
    }
    RwaUniqueIDInitialize(&waveClass->id);
    waveClass->create = NULL;
    waveClass->destroy = NULL;
    waveClass->write = NULL;
    waveClass->isBusy = NULL;
    waveClass->allocBlock = NULL;
    waveClass->freeBlock = NULL;
    waveClass->read = NULL;
    waveClass->destroyClass = NULL;
    waveClass->waveDataSize = 0;
    waveClass->pad48 = 8;
    waveClass->waveFreeList = NULL;
    RwaWaveClassSetFormats(waveClass, NULL, 0);
    rwLLLinkInitialize(&waveClass->link);
    if (!parent) {
        parent = _rwaRootClass;
    }
    waveClass->parent = parent;
    rwLinkListAddLLLink(&parent->list, &waveClass->link);
    return waveClass;
}

// FUNCTION: 0x001FA530
RwaWaveClass *RwaWaveClassFind(const RwUUID *uuid)
{
    WaveClassQuery query;

    query.uuid = uuid;
    query.waveClass = NULL;
    _rwaClassFind(NULL, NULL, WaveClassFindCallBack, &query, TRUE);
    return query.waveClass;
}

/* The format, then its codec's UUID, then its extra data: written to buffer, or read from it. After reading, extra points into the buffer. NULL if
   the codec is unknown. */
// FUNCTION: 0x001FA560
RwaWaveFormat *_rwaWaveFormatStream(RwaWaveFormat *format, void *buffer, RwBool write, RwBool swapEndian)
{
    if (write) {
        RwUInt8 *dst = (RwUInt8 *)buffer;

        if (swapEndian) {
            RwUInt32 hasCodec = format->codec != NULL;

            _rwaSwapEndian(&dst, &format->sampleRate, sizeof(format->sampleRate));
            _rwaSwapEndian(&dst, &hasCodec, sizeof(hasCodec));
            _rwaSwapEndian(&dst, &format->dataSize, sizeof(format->dataSize));
            _rwaSwapEndian(&dst, &format->bitDepth, sizeof(format->bitDepth));
            _rwaSwapEndian(&dst, &format->numChannels, sizeof(format->numChannels));
            *(RwUInt16 *)dst = 0;
            dst += sizeof(RwUInt16);
            _rwaSwapEndian(&dst, &format->extra, sizeof(format->extra));
            _rwaSwapEndian(&dst, &format->extraSize, sizeof(format->extraSize));
            _rwaSwapEndian(&dst, &format->flags, sizeof(format->flags));
            _rwaSwapEndian(&dst, &format->pad19[0], sizeof(format->pad19[0]));
            *(RwUInt16 *)dst = 0;
            dst += sizeof(RwUInt16);
        } else {
            *(RwaWaveFormat *)dst = *format;
            dst += sizeof(RwaWaveFormat);
        }
        if (format->codec) {
            _rwaUUIDCopy(format->codec, (RwUUID *)dst, swapEndian);
            dst += sizeof(RwUUID);
        }
        if (format->extra) {
            memcpy(dst, format->extra, format->extraSize);
            format->flags |= rwaWAVEFORMATFLAGSTATICEXTRA;      /* of the format that was written, not of the copy */
        }
    } else {
        RwUInt8 *src = (RwUInt8 *)buffer;

        if (swapEndian) {
            RwUInt8 *dst = (RwUInt8 *)format;

            _rwaSwapEndian(&dst, src, sizeof(format->sampleRate));
            src += sizeof(format->sampleRate);
            _rwaSwapEndian(&dst, src, sizeof(format->codec));
            src += sizeof(format->codec);
            _rwaSwapEndian(&dst, src, sizeof(format->dataSize));
            src += sizeof(format->dataSize);
            _rwaSwapEndian(&dst, src, sizeof(format->bitDepth));
            src += sizeof(format->bitDepth);
            _rwaSwapEndian(&dst, src, sizeof(format->numChannels));
            src += sizeof(format->numChannels);
            *(RwUInt16 *)dst = 0;
            src += sizeof(RwUInt16);
            dst += sizeof(RwUInt16);
            _rwaSwapEndian(&dst, src, sizeof(format->extra));
            src += sizeof(format->extra);
            _rwaSwapEndian(&dst, src, sizeof(format->extraSize));
            src += sizeof(format->extraSize);
            _rwaSwapEndian(&dst, src, sizeof(format->flags));
            src += sizeof(format->flags);
            _rwaSwapEndian(&dst, src, sizeof(format->pad19[0]));
            src += sizeof(format->pad19[0]);
            *(RwUInt16 *)dst = 0;
            src += sizeof(RwUInt16);
        } else {
            *format = *(const RwaWaveFormat *)src;
            src += sizeof(RwaWaveFormat);
        }
        if (format->codec) {
            _rwaUUIDCopy((const RwUUID *)src, (RwUUID *)src, swapEndian);
            format->codec = _rwaWaveCodecFind((const RwUUID *)src);
            if (!format->codec) {
                return NULL;
            }
            src += sizeof(RwUUID);
        }
        if (format->extra) {
            format->extra = src;
        }
    }
    return format;
}

// FUNCTION: 0x001FA7D0
RwUInt32 RwaWaveGetSamplesFromBytes(const RwaWaveFormat *format, RwUInt32 numBytes)
{
    RwUInt32 samplesPerBlock = RwaWaveFormatGetSamplesPerBlock(format);
    RwUInt32 blockSize = RwaWaveFormatGetBlockSize(format);
    RwUInt32 numSamples;

    if ((CodecIs(format, rwaUUIDCodecXboxADPCM) || CodecIs(format, rwaUUIDCodecIMAADPCM)) && format->numChannels == 2) {
        /* the 4 bytes of a block are a ninth of a real one, whose 64 samples do not divide by 9 */
        numSamples = (RwUInt32)((RwReal)numBytes / (RwReal)blockSize * (64.0f / 9.0f));
    } else {
        numSamples = numBytes / blockSize * samplesPerBlock;
    }
    return numSamples / ((format->flags & rwaWAVEFORMATFLAG4) ? 1 : format->numChannels);
}

// FUNCTION: 0x001FA870
void _rwaWaveClassClose(void)
{
    _rwaClassFind(NULL, NULL, WaveClassDestroyCallBack, NULL, TRUE);
    RwaFreeListDestroy(&waveClassFreeList);
    waveClassesOpen = FALSE;
}
