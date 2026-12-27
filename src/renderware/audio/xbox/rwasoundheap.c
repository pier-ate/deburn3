/*
 * RenderWare Audio, Xbox: a heap of equal units with one bit for each, for the device's sound memory.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwasoundheap.h"

// GLOBAL: 0x004205E8
static RwaFreeList soundHeapFreeList = {0};

// FUNCTION: 0x0024D6B0
RwaSoundHeap *_rwaSoundHeapCreate(RwUInt32 numUnits, RwaSoundHeap *heap, RwUInt8 *bits)
{
    RwUInt8 flags = 0;
    RwUInt8 shift;

    numUnits = (numUnits + 7) & ~7;
    shift = (RwUInt8)(rwaLOG2(numUnits) + 1);
    numUnits >>= 3;
    if (!heap) {
        heap = (RwaSoundHeap *)RwaFreeListAlloc(&soundHeapFreeList, rwMEMHINTDUR_EVENT | rwaID_HEAP);
        flags = rwaSOUNDHEAPFLAGFREELIST;
    }
    if (heap) {
        if (!bits) {
            bits = (RwUInt8 *)RwaMalloc(numUnits, rwMEMHINTDUR_EVENT);
            flags |= rwaSOUNDHEAPFLAGOWNSBITS;
        }
        if (bits) {
            heap->shift = shift;
            heap->bits = bits;
            memset(bits, 0, numUnits);
            heap->numBytes = numUnits;
            heap->flags = flags;
        } else {
            if (flags & rwaSOUNDHEAPFLAGFREELIST) {
                RwaFreeListFree(&soundHeapFreeList, heap);
            }
            heap = NULL;
        }
    }
    return heap;
}

// FUNCTION: 0x0024D7B0
void _rwaSoundHeapDestroy(RwaSoundHeap *heap)
{
    if (heap->flags & rwaSOUNDHEAPFLAGOWNSBITS) {
        RwaFree(heap->bits);
    }
    if (heap->flags & rwaSOUNDHEAPFLAGFREELIST) {
        RwaFreeListFree(&soundHeapFreeList, heap);
    }
}

// FUNCTION: 0x0024D7E0
void _rwaSoundHeapSetBits(RwaSoundHeap *heap, RwUInt32 first, RwUInt32 count, RwBool inUse)
{
    RwUInt8  bit = (RwUInt8)(inUse != 0);
    RwUInt32 firstByte = first >> 3;
    RwUInt8  firstBit = (RwUInt8)(first & 7);
    RwUInt32 endByte = (first + count) >> 3;
    RwUInt8  endBit = (RwUInt8)((first + count) & 7);
    RwUInt32 i;

    for (i = firstByte; i <= endByte; i++) {
        RwUInt8 from = 0;
        RwUInt8 to = 8;

        if (i == firstByte) {
            from = firstBit;
        }
        if (i == endByte) {
            to = endBit;
        }
        if (from == 0 && to == 8) {
            heap->bits[i] = (RwUInt8)~(bit - 1);
        } else {
            RwUInt32 k;

            for (k = from; k < to; k++) {
                heap->bits[i] &= ~(1 << k);
                heap->bits[i] |= bit << k;
            }
        }
    }
}

// FUNCTION: 0x0024D890
void _rwaSoundHeapGetPart(RwaSoundHeap *heap, const RwaSoundBlock *block, RwUInt32 offset, RwUInt32 size, RwUInt32 align,
                          RwaSoundBlock *part)
{
    RwUInt32 first = (heap->unitSize - align + offset) / heap->unitSize;

    first += RwaSoundHeapGetFirst(heap, *block);
    *part = first | (size / heap->unitSize << heap->shift);
}

// FUNCTION: 0x0024D8E0
RwUInt32 _rwaSoundHeapGetOffset(RwaSoundHeap *heap, RwaSoundBlock block, RwaSoundBlock part)
{
    return (RwaSoundHeapGetFirst(heap, part) - RwaSoundHeapGetFirst(heap, block)) * heap->unitSize;
}

/* one bit of _rwaSoundHeapAlloc's search */
#define SCANBIT(k)                          \
    if (!(byte & (1 << (k)))) {             \
        if (!length) {                      \
            first = i * 8 + (k);            \
        }                                   \
        length++;                           \
    } else {                                \
        first = i * 8 + (k);                \
        length = 0;                         \
    }                                       \
    if (length == numUnits) {               \
        break;                              \
    }

// FUNCTION: 0x0024D910
// NONMATCHING: 6 rows, 390 bytes for the game's 391: the byte is in al, the game's in cl, and the store of its copy stands one instruction
// earlier. Tried: about 1,300 variants (order of the declarations and of the cases, copies of numUnits and of the byte, ends of the loop). The
// permuter came to 1 row only with an uninitialised variable in the last test
RwBool _rwaSoundHeapAlloc(RwaSoundHeap *heap, RwUInt32 numUnits, RwaSoundBlock *block)
{
    RwUInt32 first = 0;
    RwUInt32 length = 0;
    RwUInt32 longest = 0;
    RwUInt32 i;

    for (i = 0; i < heap->numBytes; i++) {
        RwUInt8 bits = heap->bits[i];

        if (!bits) {
            if (!length) {
                first = i * 8;
            }
            length += 8;
        } else if (bits != 0xFF) {
            RwUInt32 byte = bits;
            RwUInt32 k;

            for (k = 0; k < 8; k += 4) {
                SCANBIT(k);
                SCANBIT(k + 1);
                SCANBIT(k + 2);
                SCANBIT(k + 3);
            }
        } else {
            first = i * 8;
            length = 0;
        }
        if (length > longest) {
            longest = length;
        }
        if (length >= numUnits) {
            length = numUnits;
            goto found;
        }
    }
    if (length < numUnits) {
        *block = 0;
        return FALSE;
    }
found:
    _rwaSoundHeapSetBits(heap, first, length, TRUE);
    *block = (length << heap->shift) | first;
    return TRUE;
}

// FUNCTION: 0x0024DAA0
void _rwaSoundHeapFree(RwaSoundHeap *heap, const RwaSoundBlock *block)
{
    RwaSoundBlock value = *block;

    value &= (1 << heap->shift) - 1;
    _rwaSoundHeapSetBits(heap, value, (*block & ~((1 << heap->shift) - 1)) >> heap->shift, FALSE);
}
