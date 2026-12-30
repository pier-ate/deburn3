/*
 * RenderWare Audio, core: reading dictionaries of waves from files.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses. That it is a file apart from
 * rwawavedict.c is one too: RwaWaveDictDestroy calls _rwaWaveDictFreeData, and with both in one file CL puts it behind all the others.
 */
#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwawave.h"

#define SECTORSIZE 2048
#define ROUNDTOSECTOR(size) (((size) + SECTORSIZE - 1) / SECTORSIZE * SECTORSIZE)

/* the start of a file; its pointers are offsets from the start */
typedef struct WaveDictHeader {
    RwUInt32 type;                      /* +0x00, not looked at */
    RwUInt8  otherEndian;               /* +0x04, the numbers have the other byte order */
    RwUInt8  pad05[3];                  /* +0x05 */
    RwUInt32 dictEnd;                   /* +0x08, bytes from the start to the end of the dictionary's structures */
    RwUInt32 dictOffset;                /* +0x0C */
    RwUInt32 pad10;                     /* +0x10 */
    RwUInt32 dataSize;                  /* +0x14, of all waves' data, which begin at the next sector */
    RwUUID   uuid;                      /* +0x18, of the version? compared, but the result is not used */
    RwUInt32 pad28;                     /* +0x28 */
} WaveDictHeader;                       /* 0x2C */

typedef struct WaveInstanceParams {
    RwBool   keepClassData;             /* FALSE: RwaWave.classData is none of ours */
    RwUInt32 flags;                     /* RwaWaveDictRead.flags; with 1 set, 2 also makes the waves positional; else as they are */
} WaveInstanceParams;

/* used by nobody; they could also be the end of rwawavedict.c */
// GLOBAL: 0x0036DB58
const RwUUID rwaUUID36DB58 = {0xAAEAC9AC, 0xFC38, 0x4917, {0xAE, 0x81, 0x64, 0xEA, 0xDB, 0xC7, 0x93, 0x53}};
// GLOBAL: 0x0036DB68
const RwUUID rwaUUID36DB68 = {0x44E50A10, 0x08BA, 0x4250, {0xB9, 0x71, 0x69, 0xE9, 0x21, 0xB9, 0xCF, 0x4F}};
/* of the files this version reads */
// GLOBAL: 0x0036DB78
const RwUUID rwaUUIDWaveDictFile = {0x453A2D04, 0xE45F, 0x4BC8, {0x81, 0xF0, 0xDF, 0x75, 0x8B, 0x01, 0xF2, 0x73}};
/* used by nobody */
// GLOBAL: 0x0036DB88
const RwUUID rwaUUID36DB88 = {0xFD9D32D3, 0xE179, 0x426A, {0x84, 0x24, 0x14, 0x72, 0x0A, 0xC7, 0xF6, 0x48}};

// GLOBAL: 0x003C1150
static const RwUUID *waveDictFileUUID = &rwaUUIDWaveDictFile;

#define READINITIALIZE(read)                                                                                             \
    ((read)->state = rwaWAVEDICTREADIDLE, (read)->dataSize = 0, (read)->dictSize = 0, (read)->dict = NULL,               \
     (read)->file = NULL, (read)->blockOffset = 0, (read)->bytesRead = 0, (read)->buffer = NULL,                         \
     (read)->waveBlock = NULL, (read)->bufferSize = 0, (read)->waveBlockSize = 0, (read)->flags = 0, (read)->chunkSize = 0)

// FUNCTION: 0x001F6890
void RwaWaveDictReadInitialize(RwaWaveDictRead *read)
{
    READINITIALIZE(read);
}

// FUNCTION: 0x001F68D0
void RwaWaveDictReadDestroy(RwaWaveDictRead *read)
{
    if (read->flags & rwaWAVEDICTREADFLAGALLOCATED) {
        RwaFree(read);
    }
}

// FUNCTION: 0x001F68F0
static RwaWave *WaveInstanceCallBack(RwaWave *wave, void *data)
{
    WaveInstanceParams *params = (WaveInstanceParams *)data;
    RwUInt32            flags;

    if (!params->keepClassData) {
        wave->classData = NULL;
    }
    flags = params->flags;
    if (!(flags & 1)) {
        flags = wave->flags;
    }
    return _rwaWaveInstance(NULL, NULL, NULL, NULL, flags & rwaWAVEFLAGPOSITIONAL, wave);
}

// FUNCTION: 0x001F6930
void _rwaWaveDictHeaderSwapEndian(WaveDictHeader *header)
{
    WaveDictHeader swapped;
    RwUInt8       *dst = (RwUInt8 *)&swapped;

    _rwaSwapEndian(&dst, &header->type, sizeof(header->type));
    *dst = header->otherEndian;
    dst++;
    *dst = header->pad05[0];
    dst++;
    *dst = header->pad05[1];
    dst++;
    *dst = header->pad05[2];
    dst++;
    _rwaSwapEndian(&dst, &header->dictEnd, sizeof(header->dictEnd));
    _rwaSwapEndian(&dst, &header->dictOffset, sizeof(header->dictOffset));
    _rwaSwapEndian(&dst, &header->pad10, sizeof(header->pad10));
    _rwaSwapEndian(&dst, &header->dataSize, sizeof(header->dataSize));
    _rwaUUIDSwapEndian(&header->uuid);
    *(RwUUID *)dst = header->uuid;
    dst += sizeof(RwUUID);
    _rwaSwapEndian(&dst, &header->pad28, sizeof(header->pad28));
    *header = swapped;
}

/* the memory for the data of all waves, by the class of the first; NULL = no memory */
// FUNCTION: 0x001F6A20
void *_rwaWaveDictAllocBlock(RwaWaveDict *dict, RwUInt32 size)
{
    RwaWave whole = *RwaWaveDictGetWave(dict, 0);
    void   *block;

    whole.targetFormat.dataSize = ROUNDTOSECTOR(size);
    block = whole.waveClass->allocBlock(&whole);
    if (!block) {
        return NULL;
    }
    dict->waveBlock = block;
    dict->waveBlockSize = whole.targetFormat.dataSize;
    return block;
}

// FUNCTION: 0x001F6A80
static RwaWave *WaveFreeBlockCallBack(RwaWave *wave, void *data)
{
    wave->waveClass->freeBlock(wave);
    return wave;
}

// FUNCTION: 0x001F6AA0
static RwaWave *WaveSetBlockCallBack(RwaWave *wave, void *data)
{
    wave->waveClass->setBlock(wave, data, TRUE);
    _rwaWaveSetHasData(wave, TRUE);
    return wave;
}

// FUNCTION: 0x001F6AD0
void _rwaWaveDictSetBlock(RwaWaveDict *dict)
{
    RwaWaveDictForAllWaves(dict, WaveSetBlockCallBack, dict->waveBlock);
}

// FUNCTION: 0x001F6AF0
static RwaWave *WaveUnsetBlockCallBack(RwaWave *wave, void *data)
{
    wave->waveClass->setBlock(wave, data, FALSE);
    _rwaWaveSetHasData(wave, FALSE);
    return wave;
}

#define ADDBASE(member, type, base)                                                                                      \
    if (member) {                                                                                                        \
        (member) = (type)((RwUInt8 *)(member) + (RwUInt32)(base));                                                       \
    }

/* offsets become pointers, after the numbers have changed their byte order (swapEndian) */
// FUNCTION: 0x001F6B20
void _rwaWaveDictResolve(RwaWaveDict *dict, void *base, RwBool swapEndian)
{
    RwaListNode *node;
    RwaListNode *last;
    RwaListNode *cur;

    if (swapEndian) {
        _rwaChunkHeaderSwapEndian((RwaChunkHeader *)&dict->id);
        _rwaChunkHeaderSwapEndian((RwaChunkHeader *)&dict->waves);
    }
    ADDBASE(dict->id.name, RwChar *, base);
    ADDBASE(dict->waves.prev, RwaListNode *, base);
    ADDBASE(dict->waves.next, RwaListNode *, base);
    ADDBASE(dict->waves.data, void *, base);
    last = dict->waves.prev;
    node = dict->waves.next;
    do {
        RwaWave *wave;
        void   **data;

        cur = node;
        if (swapEndian) {
            _rwaChunkHeaderSwapEndian((RwaChunkHeader *)node);
        }
        data = &node->data;
        ADDBASE(*data, void *, base);
        ADDBASE(node->next, RwaListNode *, base);
        ADDBASE(node->prev, RwaListNode *, base);
        node = node->next;
        wave = (RwaWave *)*data;
        if (swapEndian) {
            _rwaWaveSwapEndian(wave);
        }
        ADDBASE(wave->id.uuid, const RwUUID *, base);
        ADDBASE(wave->id.name, RwChar *, base);
        ADDBASE(wave->classData, void *, base);
        ADDBASE(wave->format.extra, void *, base);
        ADDBASE(wave->targetFormat.extra, void *, base);
        wave->format.codec = _rwaWaveCodecGet((RwUInt32)wave->format.codec);
        wave->targetFormat.codec = _rwaWaveCodecGet((RwUInt32)wave->targetFormat.codec);
    } while (cur != last);
}

// FUNCTION: 0x001F6C40
RwaWaveDictRead *RwaWaveDictReadCreate(RwaWaveDictRead *read)
{
    if (!read) {
        read = (RwaWaveDictRead *)RwaMalloc(sizeof(RwaWaveDictRead), rwMEMHINTDUR_EVENT | rwaID_WAVEDICT);
        read->flags = rwaWAVEDICTREADFLAGALLOCATED;
    } else {
        read->flags = rwaWAVEDICTREADFLAGUSERMEMORY;
    }
    /* which clears the flags again: the memory is never freed */
    READINITIALIZE(read);
    return read;
}

/* one step of the waves' data */
// FUNCTION: 0x001F6CA0
RwaWaveDictRead *_rwaWaveDictReadData(RwaWaveDictRead *read)
{
    RwUInt32 size = read->bytesLeft;
    RwUInt32 done = 0;

    if (_rwaFileIsReady(read->file, 0) == TRUE) {
        switch (read->mode) {
        case rwaWAVEDICTREADMODEFILE:
            done = read->chunkSize;
            if (size < done) {
                done = size;
            }
            RwOsGetFileInterface()->rwfread(read->waveBlock, done, 1, read->file);
            break;

        case rwaWAVEDICTREADMODEBLOCK: {
            RwaWaveDict *dict = read->dict;
            RwaWave     *wave = RwaWaveDictGetWave(dict, 0);
            RwUInt32     chunk = _rwaWaveDictMaxChunkSize < read->chunkSize ? _rwaWaveDictMaxChunkSize : read->chunkSize;

            if (size >= chunk) {
                size = chunk;
            }
            done = wave->waveClass->readBlock(read->file, read->waveBlock, read->blockOffset, size);
            break;
        }
        }
        read->bytesRead += done;
        read->blockOffset += done;
        read->bytesLeft -= done;
    }
    return read;
}

// FUNCTION: 0x001F6D40
RwaWaveDictRead *RwaWaveDictReadBegin(const RwChar *name, void *buffer, RwUInt32 bufferSize, void *waveBlock, RwUInt32 waveBlockSize,
                                      RwUInt32 unused, RwUInt32 chunkSize, RwaWaveDictRead *read)
{
    void *file;

    if (!read) {
        read = RwaWaveDictReadCreate(read);
    }
    if (!read || read->state != rwaWAVEDICTREADWAITFILE) {
        read->file = RwOsGetFileInterface()->rwfopen(name, "rbs");
    }
    file = read->file;
    if (!file) {
        return read;
    }
    if (_rwaFileIsReady(file, 0) != TRUE) {
        read->state = rwaWAVEDICTREADWAITFILE;
        return read;
    }
    if (!buffer) {
        buffer = RwaMallocAligned(SECTORSIZE, rwMEMHINTDUR_EVENT | rwaID_WAVEDICT);
        bufferSize = SECTORSIZE;
        read->dictFlags = rwaWAVEDICTFLAGONEBLOCK;
    } else {
        if (bufferSize < SECTORSIZE) {
            read->state = rwaWAVEDICTREADTOOSMALL;
            return read;
        }
        read->dictFlags = rwaWAVEDICTFLAGUSERBLOCK;
    }
    RwOsGetFileInterface()->rwfread(buffer, SECTORSIZE, 1, file);
    read->bufferSize = bufferSize;
    read->state = rwaWAVEDICTREADHEADER;
    read->bytesRead = SECTORSIZE;
    read->buffer = buffer;
    read->waveBlock = waveBlock;
    read->waveBlockSize = waveBlockSize;
    read->chunkSize = chunkSize;
    read->mode = rwaWAVEDICTREADMODEBLOCK;
    return read;
}

// FUNCTION: 0x001F6E40
void _rwaWaveDictFreeData(RwaWaveDict *dict)
{
    if (dict->readFlags & 1) {
        RwaWaveDictForAllWaves(dict, WaveFreeBlockCallBack, NULL);
    } else {
        RwaWave *first = RwaWaveDictGetWave(dict, 0);
        RwaWave  whole;

        whole.data = dict->waveBlock;
        whole.targetFormat.dataSize = dict->waveBlockSize;
        whole.format.pad19[0] = 0;
        whole.classData = NULL;
        RwaWaveDictForAllWaves(dict, WaveUnsetBlockCallBack, dict->waveBlock);
        dict->waveBlock = NULL;
        first->waveClass->freeBlock(&whole);
        dict->waveBlock = NULL;
        dict->waveBlockSize = 0;
    }
}

/* the header, then the rest of the dictionary, then the first piece of the data */
// FUNCTION: 0x001F6EB0
RwaWaveDictRead *_rwaWaveDictReadHeader(RwaWaveDictRead *read)
{
    RwBool             swapEndian = FALSE;
    void              *file = read->file;
    WaveDictHeader    *header;
    RwaListNode        waves;
    WaveInstanceParams params;
    RwaWaveDict       *dict;

    if (_rwaFileIsReady(file, 0) != TRUE) {
        return read;
    }
    header = (WaveDictHeader *)read->buffer;
    switch (read->state) {
    case rwaWAVEDICTREADHEADER:
        if (header->otherEndian) {
            _rwaWaveDictHeaderSwapEndian(header);
            swapEndian = TRUE;
        }
        if (read->bytesRead < header->dictEnd) {
            RwUInt32 bytesRead;

            if (read->dictFlags & rwaWAVEDICTFLAGUSERBLOCK) {
                if (header->dictEnd > read->bufferSize) {
                    read->state = rwaWAVEDICTREADTOOSMALL;
                    return read;
                }
            } else {
                void *buffer = RwaMallocAligned(header->dictEnd, rwMEMHINTDUR_EVENT | rwaID_WAVEDICT);

                memcpy(buffer, read->buffer, read->bufferSize);
                RwaFreeAligned(read->buffer);
                read->buffer = buffer;
                header = (WaveDictHeader *)buffer;
                read->bufferSize = header->dictEnd;
            }
            bytesRead = read->bytesRead;
            RwOsGetFileInterface()->rwfread((RwUInt8 *)read->buffer + bytesRead, header->dictEnd - bytesRead, 1, file);
            read->bytesRead = read->bufferSize;
            read->state = rwaWAVEDICTREADDICT;
            return read;
        }
        /* fall through */

    case rwaWAVEDICTREADDICT:
        read->dict = (RwaWaveDict *)((RwUInt8 *)read->buffer + header->dictOffset);
        read->dictSize = read->bytesRead;
        read->dataSize = header->dataSize;
        read->bytesLeft = header->dataSize;
        read->pad38[0] = 0;
        read->pad38[1] = 0;
        dict = read->dict;
        /* RwaWaveDictCreate empties the list */
        waves.prev = dict->waves.prev;
        waves.next = dict->waves.next;
        waves.data = dict->waves.data;
        RwaWaveDictCreate(dict);
        dict->flags = (RwUInt8)read->dictFlags;
        dict->waves.prev = waves.prev;
        dict->waves.next = waves.next;
        dict->waves.data = waves.data;
        dict->memory = read->buffer;
        _rwaWaveDictResolve(dict, read->buffer, swapEndian);
        RwaUUIDCompare(waveDictFileUUID, &header->uuid);
        params.keepClassData = TRUE;
        params.flags = read->flags;
        RwaWaveDictForAllWaves(dict, WaveInstanceCallBack, &params);
        if (read->flags & rwaWAVEDICTREADFLAGSTEPS) {
            read->state = rwaWAVEDICTREADSTOPPED;
            return read;
        }
        read->state = rwaWAVEDICTREADDATA;
        if (!read->waveBlock) {
            read->waveBlock = _rwaWaveDictAllocBlock(dict, read->dataSize);
            dict->flags |= rwaWAVEDICTFLAGREADING;
        } else {
            dict->waveBlock = read->waveBlock;
            dict->waveBlockSize = read->waveBlockSize;
        }
        _rwaWaveDictReadData(read);
        break;
    }
    return read;
}

// FUNCTION: 0x001F70C0
RwUInt32 RwaWaveDictReadPoll(RwaWaveDictRead *read)
{
    switch (read->state) {
    case rwaWAVEDICTREADHEADER:
    case rwaWAVEDICTREADDICT:
        _rwaWaveDictReadHeader(read);
        break;

    case rwaWAVEDICTREADDATA:
        if (read->bytesLeft) {
            _rwaWaveDictReadData(read);
        } else {
            void *file = read->file;

            if (_rwaFileIsReady(file, 0) == TRUE) {
                if (read->flags & rwaWAVEDICTREADFLAGSTEPS) {
                    read->state = rwaWAVEDICTREADDATADONE;
                } else {
                    _rwaWaveDictSetBlock(read->dict);
                    RwOsGetFileInterface()->rwfclose(read->file);
                    read->state = rwaWAVEDICTREADDONE;
                }
            }
        }
        break;
    }
    return read->state;
}
