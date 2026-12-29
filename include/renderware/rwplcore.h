/*
 * RenderWare Graphics 3.6 (Criterion's internal branch RW36Active) for Xbox: the platform core.
 * Basic types, linked lists, errors, memory and free lists, plugin registries, file and string function tables, streams,
 * vectors and matrices.
 *
 * Layouts and values come from the game's code (docs/research/renderware-matching.md).
 */
#ifndef RENDERWARE_RWPLCORE_H
#define RENDERWARE_RWPLCORE_H

#include <stdarg.h>
#include <stddef.h>

#define RWALIGN16 __declspec(align(16))

typedef int            RwInt32;
typedef unsigned int   RwUInt32;
typedef short          RwInt16;
typedef unsigned short RwUInt16;
typedef unsigned char  RwUInt8;
typedef signed char    RwInt8;
typedef float          RwReal;
typedef char           RwChar;
typedef RwInt32        RwBool;

#define RwRealMAXVAL 3.402823466e+38f

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

/* ---- linked lists ------------------------------------------------------------------------------------------------ */

typedef struct RwLLLink {
    struct RwLLLink *next;
    struct RwLLLink *prev;
} RwLLLink;

typedef struct RwLinkList {
    RwLLLink link;
} RwLinkList;

#define rwLinkListInitialize(list)      ((list)->link.next = (RwLLLink *)(list), (list)->link.prev = (RwLLLink *)(list))
#define rwLinkListEmpty(list)           ((list)->link.next == &(list)->link)
#define rwLinkListGetFirstLLLink(list)  ((list)->link.next)
#define rwLinkListGetLastLLLink(list)   ((list)->link.prev)
#define rwLinkListGetTerminator(list)   (&(list)->link)
#define rwLLLinkGetNext(entry)          ((entry)->next)
#define rwLLLinkInitialize(entry)       ((entry)->prev = NULL, (entry)->next = NULL)
#define rwLLLinkAttached(entry)         ((entry)->next != NULL)
/* the structure a link is a member of */
#define rwLLLinkGetData(entry, type, member) ((type *)((RwUInt8 *)(entry) - offsetof(type, member)))
/* add in front of the list */
#define rwLinkListAddLLLink(list, entry)            \
    ((entry)->next = (list)->link.next,             \
     (entry)->prev = &(list)->link,                 \
     (list)->link.next->prev = (entry),             \
     (list)->link.next = (entry))
#define rwLinkListRemoveLLLink(entry)               \
    ((entry)->prev->next = (entry)->next,           \
     (entry)->next->prev = (entry)->prev)

typedef struct RwSLLink {
    struct RwSLLink *next;
} RwSLLink;

/* ---- errors (src/plcore/baerr.c) ---------------------------------------------------------------------------------- */

typedef struct RwError {
    RwInt32 pluginID;
    RwInt32 errorCode;
} RwError;

#define rwID_COREPLUGIN 1

/* Codes with the top bit set are the core plugin's own: RwErrorSet stores them with plugin 0 and the others with the caller's plugin. */
#define E_RW_NOERROR             ((RwInt32)0x80000000)
#define E_RW_STREAMACCESSDENIED  ((RwInt32)0x80000008)
#define E_RW_NOMEM               ((RwInt32)0x80000013)
#define E_RW_NULLP               ((RwInt32)0x80000016)      /* (this and the next: values from the game, names guessed) */
#define E_RW_ENGINESTATUS        ((RwInt32)0x80000018)      /* not before the engine has started */
#define E_RW_NOTINITED           ((RwInt32)0x80000001)      /* (guessed names from here on) open before init */
#define E_RW_BADVERSION          ((RwInt32)0x80000004)      /* a chunk was written by a library too old or too new */
#define E_RW_INVIMAGEDEPTH      ((RwInt32)0x80000009)      /* no way to treat an image of this depth */
#define E_RW_IMAGESIZE           ((RwInt32)0x8000000A)      /* image and mask differ in size */
#define E_RW_INVRASTERDEPTH      ((RwInt32)0x8000000C)      /* no pixels of this size .. */
#define E_RW_INVRASTERFORMAT     ((RwInt32)0x8000000D)      /* .. or of this format */
#define E_RW_STRINGTOOLONG      ((RwInt32)0x8000001E)      /* arguments: the string, the size, the last index, the character there */
#define E_RW_DEVICEERROR         ((RwInt32)0x00000018)    /* a device request failed; its number is the argument */
#define E_RW_INVNORMALISE        ((RwInt32)0x00000019)      /* a vector without length has no direction */

/* 0x001E1710 */
RwError *RwErrorSet(RwError *code);

/* EXTERN: 0x002087B0 */
RwInt32 _rwerror(RwInt32 code, ...);        /* the code; the debug library prints the message's arguments */

/* the argument is a list in its own brackets: RWERROR((E_RW_NOMEM, size)) */
#define RWERROR(ecode)                          \
    do {                                        \
        RwError _rwErrorCode;                   \
        _rwErrorCode.pluginID = rwID_COREPLUGIN; \
        _rwErrorCode.errorCode = _rwerror ecode; \
        RwErrorSet(&_rwErrorCode);              \
    } while (0)

/* ---- memory (src/plcore/bamemory.c) ------------------------------------------------------------------------------- */

typedef struct RwMemoryFunctions {
    void *(*rwmalloc)(size_t size, RwUInt32 hint);
    void (*rwfree)(void *mem);
    void *(*rwrealloc)(void *mem, size_t newSize, RwUInt32 hint);
    void *(*rwcalloc)(size_t numObj, size_t sizeObj, RwUInt32 hint);
} RwMemoryFunctions;

/* A memory hint is a duration plus the chunk id of the module that asks. */
#define rwMEMHINTDUR_FUNCTION 0x00010000
#define rwMEMHINTDUR_FRAME    0x00020000
#define rwMEMHINTDUR_EVENT    0x00030000
#define rwMEMHINTDUR_GLOBAL   0x00040000
#define rwMEMHINTFLAG_RESIZABLE 0x01000000

typedef struct RwFreeList {
    RwUInt32   entrySize;       /* +0x00, a multiple of the alignment */
    RwUInt32   entriesPerBlock; /* +0x04 */
    RwUInt32   heapSize;        /* +0x08, bytes of the bitmap of used entries in each block */
    RwUInt32   alignment;       /* +0x0C */
    RwLinkList blockList;       /* +0x10 */
    RwUInt32   flags;           /* +0x18, rwFREELISTFLAG* */
    RwLLLink   link;            /* +0x1C, in the list of all free lists */
} RwFreeList;                   /* 0x24 */

#define rwFREELISTFLAGSTATIC     1 /* the list itself lies in memory of its owner */
#define rwFREELISTFLAGFREEBLOCKS 2 /* a block without used entries goes back to the heap */

typedef void *(*RwMemoryAllocFn)(RwFreeList *fl, RwUInt32 hint);
typedef RwFreeList *(*RwMemoryFreeFn)(RwFreeList *fl, void *pData);
typedef void (*RwFreeListCallBack)(void *pMem, void *pData);

void        _rwFreeListEnable(RwBool enable);
void       *_rwFreeListAllocReal(RwFreeList *fl, RwUInt32 hint);
RwFreeList *_rwFreeListFreeReal(RwFreeList *fl, void *pData);
RwInt32     RwFreeListPurge(RwFreeList *fl);
RwInt32     RwFreeListPurgeAllFreeLists(void);
RwFreeList *RwFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwUInt32 hint);
RwFreeList *RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                                                RwInt32 numBlocksToPreallocate, RwFreeList *inPlaceSpaceForFreeListStruct,
                                                RwUInt32 hint);
RwBool             RwFreeListDestroy(RwFreeList *fl);
RwFreeList        *RwFreeListForAllUsed(RwFreeList *fl, RwFreeListCallBack fpCallBack, void *pData);
RwMemoryFunctions *RwOsGetMemoryInterface(void);
RwBool             _rwMemoryOpen(const RwMemoryFunctions *memFuncs);
void               _rwMemoryClose(void);

/* ---- plugin registries (src/plcore/batkreg.c) --------------------------------------------------------------------- */

typedef struct RwStream RwStream;

typedef void *(*RwPluginObjectConstructor)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void *(*RwPluginObjectDestructor)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void *(*RwPluginObjectCopy)(void *dstObject, const void *srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwStream *(*RwPluginDataChunkReadCallBack)(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                                   RwInt32 sizeInObject);
typedef RwStream *(*RwPluginDataChunkWriteCallBack)(RwStream *stream, RwInt32 binaryLength, const void *object,
                                                    RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwInt32 (*RwPluginDataChunkGetSizeCallBack)(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwBool (*RwPluginDataChunkAlwaysCallBack)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwBool (*RwPluginDataChunkRightsCallBack)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject,
                                                  RwUInt32 extraData);
typedef RwChar *(*RwPluginErrorStrCallBack)(void *object);

typedef struct RwPluginRegistry RwPluginRegistry;
typedef struct RwPluginRegEntry RwPluginRegEntry;

struct RwPluginRegEntry {
    RwInt32  offset;                                /* +0x00, of the plugin's data in the object */
    RwInt32  size;                                  /* +0x04 */
    RwUInt32 pluginID;                              /* +0x08 */
    RwPluginDataChunkReadCallBack    readCB;        /* +0x0C */
    RwPluginDataChunkWriteCallBack   writeCB;       /* +0x10 */
    RwPluginDataChunkGetSizeCallBack getSizeCB;     /* +0x14 */
    RwPluginDataChunkAlwaysCallBack  alwaysCB;      /* +0x18 */
    RwPluginDataChunkRightsCallBack  rightsCB;      /* +0x1C */
    RwPluginObjectConstructor        constructCB;   /* +0x20 */
    RwPluginObjectDestructor         destructCB;    /* +0x24 */
    RwPluginObjectCopy               copyCB;        /* +0x28 */
    RwPluginErrorStrCallBack         errStrCB;      /* +0x2C */
    RwPluginRegEntry *nextRegEntry;                 /* +0x30 */
    RwPluginRegEntry *prevRegEntry;                 /* +0x34 */
    RwPluginRegistry *parentRegistry;               /* +0x38 */
};                                                  /* 0x3C */

struct RwPluginRegistry {
    RwInt32 sizeOfStruct;       /* grows with every plugin */
    RwInt32 origSizeOfStruct;
    RwInt32 maxSizeOfStruct;    /* not 0: sizeOfStruct may not exceed it */
    RwBool  staticAlloc;        /* set together with a limit for the plugins' data; nothing reads it */
    RwPluginRegEntry *firstRegEntry;
    RwPluginRegEntry *lastRegEntry;
};

RwBool _rwPluginRegistryOpen(void);
RwBool _rwPluginRegistryClose(void);
RwBool _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry *reg, RwInt32 size);
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry *reg, RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                   RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry *reg, RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                         RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);
const RwPluginRegistry *_rwPluginRegistryInitObject(const RwPluginRegistry *reg, void *object);
const RwPluginRegistry *_rwPluginRegistryDeInitObject(const RwPluginRegistry *reg, void *object);

/* ---- files (src/plcore/bafsys.c) and strings (src/plcore/rwstring.c) ---------------------------------------------- */

typedef struct RwFileFunctions {
    RwBool (*rwfexist)(const RwChar *name);
    void  *(*rwfopen)(const RwChar *name, const RwChar *mode);
    int    (*rwfclose)(void *fptr);
    size_t (*rwfread)(void *addr, size_t size, size_t count, void *fptr);
    size_t (*rwfwrite)(const void *addr, size_t size, size_t count, void *fptr);
    RwChar *(*rwfgets)(RwChar *buffer, int maxLen, void *fptr);
    int    (*rwfputs)(const RwChar *buffer, void *fptr);
    int    (*rwfeof)(void *fptr);
    int    (*rwfseek)(void *fptr, long offset, int origin);
    int    (*rwfflush)(void *fptr);
    int    (*rwftell)(void *fptr);
} RwFileFunctions;

typedef struct RwStringFunctions {
    int     (*vecSprintf)(RwChar *buffer, const RwChar *format, ...);
    int     (*vecVsprintf)(RwChar *buffer, const RwChar *format, va_list argptr);
    RwChar *(*vecStrcpy)(RwChar *dest, const RwChar *srce);
    RwChar *(*vecStrncpy)(RwChar *dest, const RwChar *srce, size_t size);
    RwChar *(*vecStrcat)(RwChar *dest, const RwChar *srce);
    RwChar *(*vecStrncat)(RwChar *dest, const RwChar *srce, size_t size);
    RwChar *(*vecStrrchr)(const RwChar *string, int findThis);
    RwChar *(*vecStrchr)(const RwChar *string, int findThis);
    RwChar *(*vecStrstr)(const RwChar *string, const RwChar *findThis);
    int     (*vecStrcmp)(const RwChar *string1, const RwChar *string2);
    int     (*vecStrncmp)(const RwChar *string1, const RwChar *string2, size_t max_size);
    int     (*vecStricmp)(const RwChar *string1, const RwChar *string2);
    size_t  (*vecStrlen)(const RwChar *string);
    RwChar *(*vecStrUpr)(RwChar *string);
    RwChar *(*vecStrLwr)(RwChar *string);
    RwChar *(*vecStrtok)(RwChar *string, const RwChar *delimit);
    int     (*vecSscanf)(const RwChar *buffer, const RwChar *format, ...);
} RwStringFunctions;

RwFileFunctions *RwOsGetFileInterface(void);
RwBool _rwFileSystemOpen(void);
RwBool _rwStringOpen(void);

/* ---- vectors and matrices (src/plcore/bavector.c, bamatrix.c) ------------------------------------------------------ */

typedef struct RwV2d { RwReal x, y; } RwV2d;
typedef struct RwV3d { RwReal x, y, z; } RwV3d;

/*
 * The brackets are not idle, not even the ones that say nothing: the compiler counts them (modulo 4), and the count so far decides the order
 * of the factors in the products behind it, and with that the registers. With these numbers the three camera functions 0x001D88E0, 0x001D8A80
 * and 0x001D8FA0 match, so they should be RenderWare's own (docs/research/renderware-matching.md, "Rules from the open core files").
 */
#define RwV3dScaleMacro(o, a, s)                                    \
    do {                                                            \
        (o)->x = (((a)->x) * (s));                                  \
        (o)->y = (((a)->y) * (s));                                  \
        (o)->z = (((a)->z) * (s));                                  \
    } while (0)
#define RwV3dIncrementScaledMacro(o, a, s)                          \
    do {                                                            \
        (o)->x += (((a)->x) * (s));                                 \
        (o)->y += (((a)->y) * (s));                                 \
        (o)->z += (((a)->z) * (s));                                 \
    } while (0)
#define RwV3dAddMacro(o, a, b)                                      \
    do {                                                            \
        (o)->x = (((a)->x) + ((b)->x));                             \
        (o)->y = (((a)->y) + ((b)->y));                             \
        (o)->z = (((a)->z) + ((b)->z));                             \
    } while (0)
#define RwV3dSubMacro(o, a, b)                                      \
    do {                                                            \
        (o)->x = (((a)->x) - ((b)->x));                             \
        (o)->y = (((a)->y) - ((b)->y));                             \
        (o)->z = (((a)->z) - ((b)->z));                             \
    } while (0)
#define RwV3dNegateMacro(o, a)                                      \
    do {                                                            \
        (o)->x = -(a)->x;                                           \
        (o)->y = -(a)->y;                                           \
        (o)->z = -(a)->z;                                           \
    } while (0)
#define RwV3dDotProductMacro(a, b)                                  \
    ((((((((a)->x) * ((b)->x))) +                                   \
        ((((a)->y) * ((b)->y))))) +                                 \
        ((((a)->z) * ((b)->z)))))
#define RwV3dCrossProductMacro(o, a, b)                             \
    do {                                                            \
        (o)->x = (((a)->y) * ((b)->z)) - (((a)->z) * ((b)->y));     \
        (o)->y = (((a)->z) * ((b)->x)) - (((a)->x) * ((b)->z));     \
        (o)->z = (((a)->x) * ((b)->y)) - (((a)->y) * ((b)->x));     \
    } while (0)

typedef struct RWALIGN16 RwMatrix {
    RwV3d    right;
    RwUInt32 flags;     /* rwMATRIXTYPE*, rwMATRIXINTERNALIDENTITY */
    RwV3d    up;
    RwUInt32 pad1;
    RwV3d    at;
    RwUInt32 pad2;
    RwV3d    pos;
    RwUInt32 pad3;
} RwMatrix;             /* 0x40 */

#define rwMATRIXTYPENORMAL       0x00000001
#define rwMATRIXTYPEORTHOGONAL   0x00000002
#define rwMATRIXTYPEORTHONORMAL  0x00000003
#define rwMATRIXTYPEMASK         0x00000003
#define rwMATRIXINTERNALIDENTITY 0x00020000

#define rwMatrixSetFlags(m, fl)  ((m)->flags = (fl))
#define rwMatrixGetFlags(m)      ((m)->flags)

#define RwMatrixSetIdentity(m)                                                          \
    do {                                                                                \
        (m)->right.x = (m)->up.y = (m)->at.z = 1.0f;                                    \
        (m)->right.y = (m)->right.z = (m)->up.x = 0.0f;                                 \
        (m)->up.z = (m)->at.x = (m)->at.y = 0.0f;                                       \
        (m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f;                                    \
        (m)->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;               \
    } while (0)

typedef struct RwMatrixTolerance {
    RwReal Normal, Orthogonal, Identity;
} RwMatrixTolerance;

RwMatrix *RwMatrixOptimize(RwMatrix *matrix, const RwMatrixTolerance *tolerance);
RwReal    RwV3dNormalize(RwV3d *out, const RwV3d *in);      /* the length before */
RwReal    RwV3dLength(const RwV3d *in);
RwV3d    *RwV3dTransformPoint(RwV3d *pointOut, const RwV3d *pointIn, const RwMatrix *matrix);
RwV3d    *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints, const RwMatrix *matrix);
RwMatrix *_rwMatrixMultiply(RwMatrix *dstMat, const RwMatrix *matA, const RwMatrix *matB);
RwMatrix *RwMatrixUpdate(RwMatrix *matrix);
RwMatrix *RwMatrixInvert(RwMatrix *matrixOut, const RwMatrix *matrixIn);

typedef struct RwBBox {
    RwV3d sup;
    RwV3d inf;
} RwBBox;

RwBBox *RwBBoxCalculate(RwBBox *boundBox, const RwV3d *verts, RwInt32 numVerts);

#endif
