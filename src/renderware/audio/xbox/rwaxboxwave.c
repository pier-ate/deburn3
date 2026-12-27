/*
 * RenderWare Audio, Xbox: the class of the waves in the device's sound memory.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 *
 * The device's memory is one piece, and RwaWave.data is no address but a RwaSoundBlock of the heap below, unless the application gave
 * functions of its own (nothing in the library sets them): then it is what the application's function returned.
 */
#include "renderware/audio/rwaconvert.h"
#include "renderware/audio/rwanode.h"
#include "renderware/audio/rwasoundheap.h"
#include "renderware/audio/rwavoice.h"

#define UNITSIZE 144                        /* four blocks of Xbox ADPCM */

typedef void *(*WaveAllocFn)(RwUInt32 size);
typedef void  (*WaveFreeFn)(void *data);

// GLOBAL: 0x0036EC04
const RwUUID rwaUUIDXboxWaveClass = {0xDAED766E, 0x7058, 0x48B1, {0x9A, 0x2C, 0x91, 0x2F, 0xEA, 0x66, 0xD5, 0xE7}};

// GLOBAL: 0x003C3DA4
static const RwaWaveFormatRange *xboxWaveFormats[] = {
    &rwaFormatsInt16Mono,     &rwaFormatsInt16Stereo, &rwaFormatsXboxADPCMMono, &rwaFormatsXboxADPCMStereo,
    &rwaFormatsUInt8Mono,     &rwaFormatsUInt8Stereo, &rwaFormatsInt16Six,      &rwaFormatsInt16Quad,
};
#define NUMFORMATS (sizeof(xboxWaveFormats) / sizeof(xboxWaveFormats[0]))

// GLOBAL: 0x0041CB18
static RwaWaveClass xboxWaveClass = {0};
// GLOBAL: 0x0041CB74
static WaveAllocFn waveAllocFn = 0;
// GLOBAL: 0x0041CB78
static WaveFreeFn waveFreeFn = 0;

/* not static and not initialized: the linker put them in the common area at the end of .bss */
// GLOBAL: 0x00764180
RwUInt8 _rwaSoundHeapBits[0x71A0];
// GLOBAL: 0x0076B320
RwaSoundHeap _rwaSoundHeap;

#define GETADDRESS(data) \
    ((void *)(RwaSoundHeapGetFirst(&_rwaSoundHeap, (RwaSoundBlock)(data)) * UNITSIZE + (RwUInt32)_rwaSoundHeap.memory))

static __inline RwUInt8 *GetAddress(void *data)
{
    return (RwUInt8 *)(waveAllocFn ? data : GETADDRESS(data));
}

// FUNCTION: 0x0020DF70
RwaWave *RwaXboxWaveCreate(void *params, const RwaWaveFormat *format, RwaWaveFormat *target, RwBool positional, RwaWave *inPlace)
{
    return RwaWaveCreate(&xboxWaveClass, params, format, target, positional, inPlace);
}

// FUNCTION: 0x0020DFA0
void RwaXboxWaveDestroy(RwaWave *wave)
{
    RwaWaveDestroy(wave);
}

// FUNCTION: 0x0020DFB0
RwBool _rwaXboxWaveClassClose(void)
{
    _rwaSoundHeapDestroy(&_rwaSoundHeap);
    return RwaWaveClassDestroy(&xboxWaveClass) != FALSE;
}

/* the address of a wave's data */
// FUNCTION: 0x0020DFD0
void *_rwaXboxWaveGetAddress(void *data)
{
    if (waveAllocFn) {
        return data;
    }
    return GETADDRESS(data);
}

// FUNCTION: 0x0020E010
// NONMATCHING: 22 rows, 237 bytes for the game's 242. The game loads the wave into edi while device still holds esi; here the wave takes esi
// after device is done with it. A `format = &wave->targetFormat` used for the last dataSize gives the 242 bytes, but with esi and edi the
// other way round. Tried: about 2,300 variants (order of the declarations, copies of the wave, format pointers, forms of the tests and ends)
static RwaWave *XboxWaveCreate(RwaWave *wave, void *params)
{
    RwaDeviceData *device = RwaObjectGetData((RwaObject *)params, RwaDeviceData);
    RwUInt32       size;
    RwaSoundBlock  block;

    if (!_rwaSoundHeap.memorySize && _rwaSoundHeapCreate(device->memorySize / UNITSIZE, &_rwaSoundHeap, _rwaSoundHeapBits)) {
        _rwaSoundHeap.memory = device->memory;
        _rwaSoundHeap.memorySize = device->memorySize;
        _rwaSoundHeap.unitSize = UNITSIZE;
    }
    if (!RwaUUIDCompare(wave->targetFormat.codec, &rwaUUIDCodecPCM)) {
        wave->pad48 = wave->targetFormat.dataSize;
    } else if (!RwaUUIDCompare(wave->targetFormat.codec, &rwaUUIDCodecXboxADPCM)) {
        wave->pad48 = wave->targetFormat.dataSize * 7 / 2;
    } else {
        return NULL;
    }
    size = (wave->targetFormat.dataSize + 255) & ~255;
    if (waveAllocFn) {
        wave->data = waveAllocFn(size);
        return wave->data ? wave : NULL;
    }
    _rwaSoundHeapAlloc(&_rwaSoundHeap, (size + UNITSIZE - 1) / UNITSIZE, &block);
    wave->data = (void *)block;
    return block ? wave : NULL;
}

// FUNCTION: 0x0020E110
static RwaWave *XboxWaveWrite(RwaWave *wave, RwUInt32 offset, const void *data, RwUInt32 size)
{
    memcpy(GetAddress(wave->data) + offset, data, size);
    return wave;
}

// FUNCTION: 0x0020E170
static RwaWave *XboxWaveRead(RwaWave *wave, const RwaWaveFormat *format, RwUInt32 offset, void *data)
{
    memcpy(data, GetAddress(wave->data) + offset, wave->targetFormat.dataSize);
    return wave;
}

// FUNCTION: 0x0020E1D0
static void *XboxWaveAllocBlock(RwaWave *wave)
{
    if (XboxWaveCreate(wave, wave->params)) {
        return wave->data;
    }
    return NULL;
}

/* a wave of a dictionary has the offset of its data in the block until it gets the block */
// FUNCTION: 0x0020E1F0
static void XboxWaveSetBlock(RwaWave *wave, void *block, RwBool set)
{
    RwaSoundBlock whole = (RwaSoundBlock)block;
    RwBool        hasHeap = !waveAllocFn;

    if (set) {
        if (hasHeap) {
            RwaSoundBlock part;

            _rwaSoundHeapGetPart(&_rwaSoundHeap, &whole, (RwUInt32)wave->data, wave->format.dataSize, UNITSIZE, &part);
            wave->data = (void *)part;
        } else {
            wave->data = (void *)((RwUInt32)wave->data + whole);
        }
    } else {
        if (hasHeap) {
            wave->data = (void *)_rwaSoundHeapGetOffset(&_rwaSoundHeap, whole, (RwaSoundBlock)wave->data);
        } else {
            wave->data = (void *)((RwUInt32)wave->data - whole);
        }
    }
}

// FUNCTION: 0x0020E280
static __inline void XboxWaveFree(RwaWave *wave)
{
    RwaSoundBlock block = (RwaSoundBlock)wave->data;

    if (waveFreeFn) {
        waveFreeFn((void *)block);
    } else {
        _rwaSoundHeapFree(&_rwaSoundHeap, &block);
    }
}

/* the same for a dictionary's block. It is a function of its own, for the compiler loads its address apart from the one above, and the linker
 * folded the two. Its body has to stand in another object; which one is not known, and the name is a guess */
// EXTERN: 0x0020E280
extern void XboxWaveFreeBlock(RwaWave *wave);

// FUNCTION: 0x0020E2B0
static RwUInt32 XboxWaveReadBlock(void *file, void *block, RwUInt32 offset, RwUInt32 size)
{
    void            *memory = waveAllocFn ? block : GETADDRESS(block);
    RwFileFunctions *files = RwOsGetFileInterface();

    files->rwfread((RwUInt8 *)memory + offset, 1, (size + 2047) / 2048 * 2048, file);
    return size;
}

// FUNCTION: 0x0020E320
static RwaWave *XboxWaveRelease(RwaWave *wave, void *data)
{
    if (wave->data) {
        XboxWaveFree(wave);
        wave->data = NULL;
    }
    return wave;
}

// FUNCTION: 0x0020E370
RwaWaveClass *_rwaXboxWaveClassOpen(void)
{
    RwaWaveClass *waveClass = RwaWaveClassCreate(RwaClassFindByUUID(NULL, &rwaUUIDXboxDeviceClass, NULL), &xboxWaveClass);
    RwaClass     *cls;

    if (!waveClass) {
        return NULL;
    }
    RwaWaveClassSetID(waveClass, &rwaUUIDXboxWaveClass, NULL);
    waveClass->create = XboxWaveCreate;
    waveClass->destroy = XboxWaveFree;
    waveClass->write = XboxWaveWrite;
    waveClass->read = XboxWaveRead;
    waveClass->allocBlock = XboxWaveAllocBlock;
    waveClass->setBlock = XboxWaveSetBlock;
    waveClass->freeBlock = XboxWaveFreeBlock;
    waveClass->readBlock = XboxWaveReadBlock;
    waveClass->waveDataSize = 4;
    waveClass->pad48 = 8;
    RwaWaveClassSetFormats(waveClass, xboxWaveFormats, NUMFORMATS);
    cls = RwaClassFindByUUID(NULL, &rwaUUIDWaveSourceClass, NULL);
    if (cls) {
        RwaNodePins *pins = (RwaNodePins *)cls->pinTable;

        pins->list.formats = (struct RwaWaveFormatRange **)xboxWaveFormats;
        pins->numFormats = NUMFORMATS;
    }
    return waveClass;
}

/* takes the memory from every wave of the class: the device goes */
// FUNCTION: 0x0020E430
void _rwaXboxWaveClassRelease(void)
{
    _rwaWaveClassForAllWaves(&rwaUUIDXboxWaveClass, XboxWaveRelease, NULL);
}
