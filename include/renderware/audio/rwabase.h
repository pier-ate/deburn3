/*
 * RenderWare Audio (the build in Burnout 3, stream version 0x1C020009), base: ids, memory, free lists, heaps, lists.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does, except the
 * C types and macros that come from RenderWare Graphics (rwcore.h).
 */
#ifndef RENDERWARE_AUDIO_RWABASE_H
#define RENDERWARE_AUDIO_RWABASE_H

#include <string.h>
#include "renderware/rwcore.h"

/* ---- memory hints ------------------------------------------------------------------------------------------------- */

/* The low half of a memory hint names the module that asks. The same numbers are the chunk ids of the stream format
   (0x809 wave dictionary, 0x80D stream, 0x80E its header, 0x80F its data), so the module names are guesses after the callers. */
#define rwaID_HEAP          0x0800      /* free lists, heaps */
#define rwaID_CORE          0x0801
#define rwaID_UNIQUEID      0x0802
#define rwaID_TYPE          0x0803
#define rwaID_LIST          0x0804
#define rwaID_WAVECLASS     0x0805
#define rwaID_WAVE          0x0806
#define rwaID_NULLWAVE      0x0807
#define rwaID_WAVEDICT      0x0808
#define rwaID_WAVEQUEUE     0x0809
#define rwaID_CLASS         0x080A
#define rwaID_INTERFACE     0x080B
#define rwaID_OBJECT        0x080C      /* also the listeners and the sound groups */
#define rwaID_DEVICE        0x080D
#define rwaID_VOICE         0x080E
#define rwaID_STREAM        0x080F
#define rwaID_NODE          0x0810
#define rwaID_SOUND         0x0811
#define rwaID_MIX           0x0812

/* ---- ids (rwaid.c) ------------------------------------------------------------------------------------------------- */

typedef struct RwUUID {
    RwUInt32 data1;
    RwUInt16 data2;
    RwUInt16 data3;
    RwUInt8  data4[8];
} RwUUID;                       /* 0x10 */

/* the first member of everything that can be looked up */
typedef struct RwaUniqueID {
    const RwUUID *uuid;         /* +0x00 */
    RwChar       *name;         /* +0x04 */
    RwUInt32      flags;        /* +0x08, rwaUNIQUEID* */
} RwaUniqueID;                  /* 0x0C */

#define rwaUNIQUEIDOWNSUUID 1   /* uuid comes from the module's free list */
#define rwaUNIQUEIDOWNSNAME 2   /* name comes from RwaMalloc */

/* the header of a chunk of a stream, as the file has it */
typedef struct RwaChunkHeader {
    RwUInt32 type;              /* +0x00 */
    RwUInt32 length;            /* +0x04 */
    RwUInt32 version;           /* +0x08 */
} RwaChunkHeader;               /* 0x0C */

// EXTERN: 0x001FE270
RwInt32       RwaUUIDCompare(const RwUUID *a, const RwUUID *b);
// EXTERN: 0x001FE2A0
void          _rwaUUIDSwapEndian(RwUUID *uuid);
// EXTERN: 0x001FE320
void          _rwaChunkHeaderSwapEndian(RwaChunkHeader *header);
// EXTERN: 0x001FE380
RwBool        _rwaUniqueIDOpen(void);
// EXTERN: 0x001FE3B0
void          _rwaUniqueIDClose(void);
// EXTERN: 0x001FE3D0
void          RwaUniqueIDInitialize(RwaUniqueID *id);
// EXTERN: 0x001FE3E0
const RwUUID *_rwaUUIDCopy(const RwUUID *src, RwUUID *dst, RwBool swapEndian);
// EXTERN: 0x001FE420
RwInt32       _rwaStrnicmp(const RwChar *a, const RwChar *b, RwInt32 n);
// EXTERN: 0x001FE480
RwaUniqueID  *RwaUniqueIDSetName(RwaUniqueID *id, RwChar *name);
// EXTERN: 0x001FE4C0
RwaUniqueID  *RwaUniqueIDSetUUID(RwaUniqueID *id, const RwUUID *uuid);
// EXTERN: 0x001FE500
RwaUniqueID  *RwaUniqueIDDeinitialize(RwaUniqueID *id);
/* sets the uuid (second parameter) and the name (third) of an object */
// EXTERN: 0x001F64C0
RwaUniqueID  *RwaInterfaceSetID(RwaUniqueID *object, const RwUUID *uuid, RwChar *name);

/* Writes the number of size bytes (1, 2 or 4) at src to *dst with the other byte order. dst is the address of the pointer, which moves on. */
// EXTERN: 0x001FFD80
void _rwaSwapEndian(void *dst, const void *src, RwInt32 size);

/* ---- memory (rwamemory.c) ------------------------------------------------------------------------------------------ */

// EXTERN: 0x001FED80
void  *RwaMalloc(size_t size, RwUInt32 hint);
/* 8-aligned; free with RwaFreeAligned */
// EXTERN: 0x001FED90
void  *RwaMallocAligned(size_t size, RwUInt32 hint);
// EXTERN: 0x001FEDC0
void   RwaFree(void *mem);
// EXTERN: 0x001FEDD0
void  *RwaCalloc(size_t numObj, size_t sizeObj, RwUInt32 hint);
// EXTERN: 0x001FEE30
RwBool _rwaMemoryOpen(const RwMemoryFunctions *memFuncs);
// EXTERN: 0x001FEE90
void   RwaFreeAligned(void *mem);

/* ---- free lists (rwafreelist.c) ------------------------------------------------------------------------------------ */

/* An own copy of RenderWare Graphics' free lists (bamemory.c), with the same structure. */
typedef RwFreeList RwaFreeList;

// EXTERN: 0x001FE900
void        *RwaFreeListAlloc(RwaFreeList *fl, RwUInt32 hint);
// EXTERN: 0x001FEA30
void         RwaFreeListFree(RwaFreeList *fl, void *data);
// EXTERN: 0x001FEB70
void         RwaFreeListDestroy(RwaFreeList *fl);
// EXTERN: 0x001FEB90
void         _rwaFreeListClose(void);
// EXTERN: 0x001FEBF0
RwaFreeList *RwaFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwUInt32 numBlocksToPreallocate,
                               RwaFreeList *inPlace, RwUInt32 hint);
// EXTERN: 0x001FED20
RwBool       _rwaFreeListOpen(void);

/* ---- heaps of blocks with one alignment (rwaheap.c) ----------------------------------------------------------------- */

/* in front of every block that is in use, and at the start of a page */
typedef struct RwaHeapEntry {
    struct RwaHeapEntry *next;          /* +0x00 */
    struct RwaHeapEntry *prev;          /* +0x04 */
    RwUInt32             size;          /* +0x08 */
} RwaHeapEntry;                         /* 0x0C */

typedef struct RwaHeapPage {
    RwLLLink      link;                 /* +0x00, in RwaHeap.pages */
    RwaHeapEntry *first;                /* +0x08, the entry of size 0 behind this header */
    RwaHeapEntry *end;                  /* +0x0C, end of the page; also ends the list of entries */
    RwaHeapEntry  start;                /* +0x10 */
} RwaHeapPage;                          /* 0x1C */

typedef struct RwaHeap {
    RwUInt32   flags;                   /* +0x00, 1 = the owner's memory */
    RwUInt32   pageSize;                /* +0x04 */
    RwUInt32   alignment;               /* +0x08 */
    RwLinkList pages;                   /* +0x0C */
    RwLLLink   link;                    /* +0x14, in the list of all heaps */
} RwaHeap;                              /* 0x1C */

// EXTERN: 0x001FE550
RwBool   _rwaHeapOpen(void);
// EXTERN: 0x001FE590
void    *_rwaHeapPageAlloc(RwaHeapPage *page, RwUInt32 size, RwUInt32 alignment);
// EXTERN: 0x001FE620
void     _rwaHeapPageFree(RwaHeapPage *page, void *mem);
// EXTERN: 0x001FE6B0
void     RwaHeapDestroy(RwaHeap *heap);
// EXTERN: 0x001FE710
void    *RwaHeapAlloc(RwaHeap *heap, RwUInt32 size);
// EXTERN: 0x001FE770
void     RwaHeapFree(RwaHeap *heap, void *mem);
// EXTERN: 0x001FE7E0
void     _rwaHeapClose(void);
// EXTERN: 0x001FE820
RwaHeap *RwaHeapCreate(RwInt32 entrySize, RwInt32 entriesPerPage, RwInt32 alignment, RwUInt32 numPages, RwaHeap *inPlace);

/* ---- lists of pointers (rwalist.c) ---------------------------------------------------------------------------------- */

/* unlike RwLLLink, prev comes first; new items go to the end */
typedef struct RwaListNode {
    struct RwaListNode *prev;           /* +0x00 */
    struct RwaListNode *next;           /* +0x04 */
    void               *data;           /* +0x08 */
} RwaListNode;                          /* 0x0C */

typedef struct RwaList {
    RwaListNode *last;                  /* +0x00 */
    RwaListNode *first;                 /* +0x04 */
} RwaList;                              /* 0x08 */

#define RwaListInitialize(list)    ((list)->first = (RwaListNode *)(list), (list)->last = (RwaListNode *)(list))
#define RwaListGetTerminator(list) ((RwaListNode *)(list))
#define RwaListAppendNode(list, node)       \
    ((node)->prev = (list)->last,           \
     (node)->next = (RwaListNode *)(list),  \
     (list)->last->next = (node),           \
     (list)->last = (node))
#define RwaListUnlinkNode(node)             \
    ((node)->prev->next = (node)->next,     \
     (node)->next->prev = (node)->prev)

typedef void *(*RwaLinkCallBack)(RwLLLink *link, void *data);

// EXTERN: 0x001FE090
RwBool       _rwaListOpen(void);
// EXTERN: 0x001FE0C0
void         _rwaListClose(void);
/* puts data at the end */
// EXTERN: 0x001FE0E0
RwaListNode *RwaListAdd(RwaList *list, void *data);
/* the place of data; -1 = not in the list */
// EXTERN: 0x001FE110
RwInt32      RwaListFind(const RwaList *list, const void *data);
// EXTERN: 0x001FE140
void        *RwaListGet(const RwaList *list, RwInt32 index);
// EXTERN: 0x001FE170
void         RwaListDestroy(RwaList *list);
// EXTERN: 0x001FE1C0
RwInt32      RwaListGetCount(const RwaList *list);
/* the number of links for which the callback says TRUE */
// EXTERN: 0x001FE1E0
RwInt32      RwaLinkListCount(const RwLinkList *list, RwaLinkCallBack callBack, void *data);
// EXTERN: 0x001FE220
RwaList     *RwaListRemove(RwaList *list, void *data);

/* ---- small helpers -------------------------------------------------------------------------------------------------- */

/* what follows the last '.' of a name, or the name itself */
// EXTERN: 0x001F5670
const RwChar *_rwaFindExtension(const RwChar *name);
/* the low 32 bits of the processor's counter: they start again at 0 about every six seconds */
// EXTERN: 0x001FC930
RwUInt32 _rwaTimerGetTicks(void);
// EXTERN: 0x001FC950
RwUInt32 _rwaTimerGetFrequency(void);
// EXTERN: 0x001FC960
RwBool   _rwaTimerOpen(void);
// EXTERN: 0x001FC980
void     _rwaTimerClose(void);
/* decibels times 100 of a linear volume */
// EXTERN: 0x001FFD40
RwInt32  _rwaVolumeToMillibel(RwReal volume);
/* the length of a vector, with a table of square roots */
// EXTERN: 0x001FFE00
void     _rwaV3dLength(RwReal *length, const RwV3d *v);
/* a * b as a number of 64 bits. Its highest bit is lost: right for products below 2 to the power of 63 */
// EXTERN: 0x001FFE80
void     _rwaMultiply64(RwUInt32 a, RwUInt32 b, RwUInt32 *high, RwUInt32 *low);
/* the number of the lowest bit that is set, 32 if none is */
// EXTERN: 0x001FFF00
RwUInt8  _rwaLowestBit(RwUInt32 value);
/* the bits a number up to 255 needs. Nobody else reads the table, but it stands between the data of RenderWare Graphics' files */
// GLOBAL: 0x003C0848
extern RwInt8 _rwaBitCount[256];

/* o = a x b. One spelling for all seven functions that use it (rwalistener.c, rwaphyslistener.c). Every pair of brackets around a float operation
   counts: it is a step of its own for the compiler, though it leaves no code (docs/research/renderware-matching.md, "Rules from the last open functions of audio's core"), so this macro says
   how many the library's had: two around a product, one around the difference. */
#define RwaV3dCrossProduct(o, a, b)                                                     \
    do {                                                                                \
        (o)->x = (((a)->y * (b)->z));                                                   \
        (o)->x = ((o)->x - (((a)->z * (b)->y)));                                        \
        (o)->y = (((a)->z * (b)->x));                                                   \
        (o)->y = ((o)->y - (((a)->x * (b)->z)));                                        \
        (o)->z = (((a)->x * (b)->y));                                                   \
        (o)->z = ((o)->z - (((a)->y * (b)->x)));                                        \
    } while (0)

/* the largest power of two that divides x, as a macro over a function: it calls it for every place where the value stands */
#define rwaALIGNOF(x)      ((RwUInt16)(1 << _rwaLowestBit(x)) ? (RwUInt16)(1 << _rwaLowestBit(x)) : 1)
#define rwaLOG2_16(x)       (((x) & 0xFF00) ? _rwaBitCount[(x) >> 8] + 7 : _rwaBitCount[(x)] - 1)
#define rwaLOG2(x)          (((x) & 0xFFFF0000) ? rwaLOG2_16((x) >> 16) + 16 : rwaLOG2_16(x))

#endif /* RENDERWARE_AUDIO_RWABASE_H */
