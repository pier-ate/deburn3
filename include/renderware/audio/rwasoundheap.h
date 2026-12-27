/*
 * RenderWare Audio, Xbox: a heap of equal units with one bit for each, for the device's sound memory.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWASOUNDHEAP_H
#define RENDERWARE_AUDIO_RWASOUNDHEAP_H

#include "renderware/audio/rwabase.h"

/* a piece of the heap: the number of its first unit in the lower RwaSoundHeap.shift bits, the number of units above. 0 = none */
typedef RwUInt32 RwaSoundBlock;

typedef struct RwaSoundHeap {
    RwUInt8 *bits;                      /* +0x00, 1 = in use */
    RwUInt32 numBytes;                  /* +0x04, of bits */
    RwUInt8  shift;                     /* +0x08 */
    RwUInt8  flags;                     /* +0x09, rwaSOUNDHEAPFLAG* */
    RwUInt8  pad0A[2];                  /* +0x0A */
    void    *memory;                    /* +0x0C, this and what follows are set by the owner */
    RwUInt32 memorySize;                /* +0x10 */
    RwUInt32 unitSize;                  /* +0x14 */
} RwaSoundHeap;                         /* 0x18 */
#define rwaSOUNDHEAPFLAGFREELIST 1      /* the structure is from the free list */
#define rwaSOUNDHEAPFLAGOWNSBITS 2

#define RwaSoundHeapGetFirst(heap, block) (((1 << (heap)->shift) - 1) & (block))

/* heap and bits may be NULL. NULL: no memory */
// EXTERN: 0x0024D6B0
RwaSoundHeap *_rwaSoundHeapCreate(RwUInt32 numUnits, RwaSoundHeap *heap, RwUInt8 *bits);
// EXTERN: 0x0024D7B0
void          _rwaSoundHeapDestroy(RwaSoundHeap *heap);
/* the piece that begins offset bytes behind *block and has size bytes; align is the size of a unit */
// EXTERN: 0x0024D890
void          _rwaSoundHeapGetPart(RwaSoundHeap *heap, const RwaSoundBlock *block, RwUInt32 offset, RwUInt32 size, RwUInt32 align,
                                   RwaSoundBlock *part);
/* bytes between the starts of two pieces */
// EXTERN: 0x0024D8E0
RwUInt32      _rwaSoundHeapGetOffset(RwaSoundHeap *heap, RwaSoundBlock block, RwaSoundBlock part);
/* FALSE: no room */
// EXTERN: 0x0024D910
RwBool        _rwaSoundHeapAlloc(RwaSoundHeap *heap, RwUInt32 numUnits, RwaSoundBlock *block);
// EXTERN: 0x0024DAA0
void          _rwaSoundHeapFree(RwaSoundHeap *heap, const RwaSoundBlock *block);

#endif /* RENDERWARE_AUDIO_RWASOUNDHEAP_H */
