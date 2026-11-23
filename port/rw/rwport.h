// PC port: RenderWare 3.6 (the game's internal RW36Active build) as plain C++, port build only
// (docs/research/pc-port.md). Shared private types of port/rw: the engine globals, plugin registries, free lists,
// objects, frames, cameras and rasters, with the Xbox build's layouts (the game reads some of these structs
// directly: include/rw/rwcore.h), plus the module bookkeeping every RenderWare source module keeps.
//
// Names follow RenderWare 3.x's public API (RwEngineInit, RwFreeListCreate, _rwPluginRegistryAddPlugin ..) where
// the code matches what that API does; otherwise they are descriptive. Each function carries its Xbox address:
// `// RW 0x001DB200 RwEngineInit`.
#pragma once

#include <stddef.h>
#include <string.h>

#include <rw/rwcore.h>   // the game's view: RwRaster / RwCamera / RwMatrix layouts, RwXb state caches

typedef short          RwInt16;
typedef unsigned short RwUInt16;
typedef char           RwChar;
typedef RwInt32        RwBool;
typedef signed char    RwInt8;

// ---- linked lists (rwplcore.h) ----
struct RwLLLink { RwLLLink *next, *prev; };
struct RwLinkList { RwLLLink link; };

inline void rwLinkListInitialize(RwLinkList *list) { list->link.next = list->link.prev = &list->link; }
inline bool rwLinkListEmpty(const RwLinkList *list) { return list->link.next == &list->link; }
inline RwLLLink *rwLinkListGetFirstLLLink(RwLinkList *list) { return list->link.next; }
inline RwLLLink *rwLinkListGetTerminator(RwLinkList *list) { return &list->link; }
inline RwLLLink *rwLLLinkGetNext(RwLLLink *l) { return l->next; }
inline void rwLinkListAddLLLink(RwLinkList *list, RwLLLink *l)   // at the head
{
    l->next = list->link.next;
    l->prev = &list->link;
    list->link.next->prev = l;
    list->link.next = l;
}
inline void rwLLLinkRemove(RwLLLink *l)
{
    l->prev->next = l->next;
    l->next->prev = l->prev;
}

// ---- errors (src/plcore/baerr.c) ----
struct RwError { RwInt32 pluginID; RwInt32 errorCode; };
enum { rwID_COREPLUGIN = 1 };
#define E_RW_NOERROR ((RwInt32)0x80000000)
extern "C" RwError *RwErrorSet(RwError *code);
#define RWERROR(code) do { RwError _e = {rwID_COREPLUGIN, (RwInt32)(code)}; RwErrorSet(&_e); } while (0)

// ---- memory (src/plcore/bamemory.c) ----
struct RwMemoryFunctions {
    void *(*rwmalloc)(size_t size, RwUInt32 hint);
    void (*rwfree)(void *mem);
    void *(*rwrealloc)(void *mem, size_t newSize, RwUInt32 hint);
    void *(*rwcalloc)(size_t numObj, size_t sizeObj, RwUInt32 hint);
};

// Memory hints: duration in the top byte, module chunk id below.
enum { rwMEMHINTDUR_GLOBAL = 0x40000, rwMEMHINTDUR_EVENT = 0x30000, rwMEMHINTDUR_FUNCTION = 0x10000 };

struct RwFreeList {
    RwUInt32   entrySize;        // +0x00 rounded up to the alignment
    RwUInt32   entriesPerBlock;  // +0x04
    RwUInt32   heapSize;         // +0x08 bytes of the per-block used bitmap
    RwUInt32   alignment;        // +0x0C
    RwLinkList blockList;        // +0x10
    RwUInt32   flags;            // +0x18 rwFREELISTFLAG_*
    RwLLLink   link;             // +0x1C in the list of every free list
};
enum { rwFREELISTFLAG_STATIC = 1, rwFREELISTFLAG_FREEBLOCKS = 2 };

typedef void *(*RwMemoryAllocFn)(RwFreeList *fl, RwUInt32 hint);
typedef RwFreeList *(*RwMemoryFreeFn)(RwFreeList *fl, void *mem);
typedef void (*RwFreeListCallBack)(void *mem, void *data);

extern "C" {
RwFreeList *RwFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwUInt32 hint);
RwFreeList *RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                                                RwInt32 numBlocksToPreallocate, RwFreeList *inPlaceSpace,
                                                RwUInt32 hint);
RwBool RwFreeListDestroy(RwFreeList *fl);
RwFreeList *RwFreeListForAllUsed(RwFreeList *fl, RwFreeListCallBack fpCallBack, void *data);
}
void _rwFreeListEnable(RwBool enable);
RwBool _rwMemoryOpen(const RwMemoryFunctions *memFuncs);
void _rwMemoryClose();

// ---- plugin registries (src/plcore/batkreg.c) ----
typedef void *(*RwPluginObjectConstructor)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void *(*RwPluginObjectDestructor)(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void *(*RwPluginObjectCopy)(void *dstObject, const void *srcObject, RwInt32 offsetInObject,
                                    RwInt32 sizeInObject);

struct RwPluginRegistry;
struct RwPluginRegEntry {            // 0x3C bytes
    RwInt32 offset;                  // +0x00
    RwInt32 size;                    // +0x04
    RwUInt32 pluginID;               // +0x08
    void *readCB, *writeCB, *getSizeCB, *alwaysCB, *rightsCB;   // +0x0C.. stream callbacks
    RwPluginObjectConstructor constructCB;   // +0x20
    RwPluginObjectDestructor destructCB;     // +0x24
    RwPluginObjectCopy copyCB;               // +0x28
    void *errStrCB;                          // +0x2C
    RwPluginRegEntry *nextRegEntry;          // +0x30
    RwPluginRegEntry *prevRegEntry;          // +0x34
    RwPluginRegistry *parentRegistry;        // +0x38
};

struct RwPluginRegistry {
    RwInt32 sizeOfStruct;            // grows as plugins attach
    RwInt32 origSizeOfStruct;
    RwInt32 maxSizeOfStruct;         // > 0: the object lives in a static block of this size
    RwInt32 staticAlloc;
    RwPluginRegEntry *firstRegEntry;
    RwPluginRegEntry *lastRegEntry;
};

RwBool _rwPluginRegistryOpen();
RwBool _rwPluginRegistryClose();
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry *reg, RwInt32 size, RwUInt32 pluginID,
                                   RwPluginObjectConstructor constructCB, RwPluginObjectDestructor destructCB,
                                   RwPluginObjectCopy copyCB);
const RwPluginRegistry *_rwPluginRegistryInitObject(const RwPluginRegistry *reg, void *object);
const RwPluginRegistry *_rwPluginRegistryDeInitObject(const RwPluginRegistry *reg, void *object);
RwBool _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry *reg, RwInt32 size);

// The registries of the core object types (their initial sizes are the Xbox struct sizes).
extern RwPluginRegistry engineTKList;     // RW 0x003C0830
extern RwPluginRegistry cameraTKList;     // RW 0x003C0810
extern RwPluginRegistry frameTKList;      // RW 0x003C0A24
extern RwPluginRegistry rasterTKList;     // RW 0x003C0B08
extern RwPluginRegistry imageTKList;      // RW 0x003C0B30
extern RwPluginRegistry textureTKList;    // RW 0x003C0B74
extern RwPluginRegistry texDictTKList;    // RW 0x003C0B8C

// ---- strings (src/plcore/rwstring.c) and files (src/plcore/bafsys.c) ----
struct RwStringFunctions {
    int (*vecSprintf)(char *, const char *, ...);
    int (*vecVsprintf)(char *, const char *, char *);
    char *(*vecStrcpy)(char *, const char *);
    char *(*vecStrncpy)(char *, const char *, size_t);
    char *(*vecStrcat)(char *, const char *);
    char *(*vecStrncat)(char *, const char *, size_t);
    char *(*vecStrrchr)(const char *, int);
    char *(*vecStrchr)(const char *, int);
    char *(*vecStrstr)(const char *, const char *);
    int (*vecStrcmp)(const char *, const char *);
    int (*vecStrncmp)(const char *, const char *, size_t);
    int (*vecStricmp)(const char *, const char *);
    size_t (*vecStrlen)(const char *);
    char *(*vecStrUpr)(char *);
    char *(*vecStrLwr)(char *);
    char *(*vecStrtok)(char *, const char *);
    int (*vecSscanf)(const char *, const char *, ...);
};
RwBool _rwStringOpen();

struct RwFileFunctions {
    RwBool (*rwfexist)(const char *name);
    void *(*rwfopen)(const char *name, const char *mode);
    int (*rwfclose)(void *fptr);
    size_t (*rwfread)(void *addr, size_t size, size_t count, void *fptr);
    size_t (*rwfwrite)(const void *addr, size_t size, size_t count, void *fptr);
    char *(*rwfgets)(char *buffer, int maxLen, void *fptr);
    int (*rwfputs)(const char *buffer, void *fptr);
    int (*rwfeof)(void *fptr);
    int (*rwfseek)(void *fptr, long offset, int origin);
    int (*rwfflush)(void *fptr);
    long (*rwftell)(void *fptr);
};
RwBool _rwFileSystemOpen();

// ---- the device (driver/xbox/xbdevice.c) ----
enum RwCoreDeviceSystemFn {
    rwDEVICESYSTEMOPEN = 0x00, rwDEVICESYSTEMCLOSE, rwDEVICESYSTEMSTART, rwDEVICESYSTEMSTOP, rwDEVICESYSTEMREGISTER,
    rwDEVICESYSTEMGETNUMMODES, rwDEVICESYSTEMGETMODEINFO, rwDEVICESYSTEMUSEMODE, rwDEVICESYSTEMFOCUS,
    rwDEVICESYSTEMINITPIPELINE, rwDEVICESYSTEMGETMODE, rwDEVICESYSTEMSTANDARDS, rwDEVICESYSTEMGETTEXMEMSIZE,
    rwDEVICESYSTEMGETNUMSUBSYSTEMS, rwDEVICESYSTEMGETSUBSYSTEMINFO, rwDEVICESYSTEMGETCURRENTSUBSYSTEM,
    rwDEVICESYSTEMSETSUBSYSTEM, rwDEVICESYSTEMFINALIZESTART, rwDEVICESYSTEMINITIATESTOP,
    rwDEVICESYSTEMGETMAXTEXTURESIZE, rwDEVICESYSTEMRXPIPELINEREQUESTPIPE, rwDEVICESYSTEMGETMETRICBLOCK,
    rwDEVICESYSTEMGETID
};

enum RwStandardFunc {
    rwSTANDARDNASTANDARD = 0, rwSTANDARDCAMERABEGINUPDATE, rwSTANDARDRGBTOPIXEL, rwSTANDARDPIXELTORGB,
    rwSTANDARDRASTERCREATE, rwSTANDARDRASTERDESTROY, rwSTANDARDIMAGEGETRASTER, rwSTANDARDRASTERSETIMAGE,
    rwSTANDARDTEXTURESETRASTER, rwSTANDARDIMAGEFINDRASTERFORMAT, rwSTANDARDCAMERAENDUPDATE,
    rwSTANDARDSETRASTERCONTEXT, rwSTANDARDRASTERSUBRASTER, rwSTANDARDRASTERCLEARRECT, rwSTANDARDRASTERCLEAR,
    rwSTANDARDRASTERLOCK, rwSTANDARDRASTERUNLOCK, rwSTANDARDRASTERRENDER, rwSTANDARDRASTERRENDERSCALED,
    rwSTANDARDRASTERRENDERFAST, rwSTANDARDRASTERSHOWRASTER, rwSTANDARDCAMERACLEAR, rwSTANDARDHINTRENDERF2B,
    rwSTANDARDRASTERLOCKPALETTE, rwSTANDARDRASTERUNLOCKPALETTE, rwSTANDARDNATIVETEXTUREGETSIZE,
    rwSTANDARDNATIVETEXTUREREAD, rwSTANDARDNATIVETEXTUREWRITE, rwSTANDARDRASTERGETMIPLEVELS,
    rwSTANDARDNUMOFSTANDARD
};

typedef RwBool (*RwSystemFunc)(RwInt32 option, void *pOut, void *pInOut, RwInt32 nIn);
typedef RwBool (*RwStandardFuncPtr)(void *pOut, void *pInOut, RwInt32 nIn);
typedef RwBool (*RwRenderStateSetFunction)(RwInt32 state, void *value);
typedef RwBool (*RwRenderStateGetFunction)(RwInt32 state, void *value);
typedef RwBool (*RwIm2DRenderFunction)(...);   // the 2D immediate-mode entry points (not ported yet)

struct RwDevice {                     // 0x38 bytes
    RwReal gammaCorrection;
    RwSystemFunc fpSystem;
    RwReal zBufferNear, zBufferFar;
    RwRenderStateSetFunction fpRenderStateSet;
    RwRenderStateGetFunction fpRenderStateGet;
    void *fpIm2DRenderLine, *fpIm2DRenderTriangle, *fpIm2DRenderPrimitive, *fpIm2DRenderIndexedPrimitive;
    void *fpIm3DRenderLine, *fpIm3DRenderTriangle, *fpIm3DRenderPrimitive, *fpIm3DRenderIndexedPrimitive;
};
RwDevice *_rwDeviceGetHandle();

// ---- the engine globals (src/badevice.c) ----
enum RwEngineStatus {
    rwENGINESTATUSIDLE = 0, rwENGINESTATUSINITED = 1, rwENGINESTATUSOPENED = 2, rwENGINESTATUSSTARTED = 3
};

struct RwGlobals {                              // 0x158 bytes; module globals follow in the same block
    void *curCamera;                            // +0x000
    void *curWorld;                             // +0x004
    RwUInt16 renderFrame, lightFrame;           // +0x008
    RwUInt16 pad[2];                            // +0x00C
    RwDevice dOpenDevice;                       // +0x010
    RwStandardFuncPtr stdFunc[rwSTANDARDNUMOFSTANDARD];   // +0x048
    RwLinkList dirtyFrameList;                  // +0x0BC
    RwFileFunctions fileFuncs;                  // +0x0C4
    RwStringFunctions stringFuncs;              // +0x0F0
    RwMemoryFunctions memoryFuncs;              // +0x134
    RwMemoryAllocFn memoryAlloc;                // +0x144 free-list allocate (or plain malloc without free lists)
    RwMemoryFreeFn memoryFree;                  // +0x148
    void *metrics;                              // +0x14C
    RwEngineStatus engineStatus;                // +0x150
    RwUInt32 resArenaInitSize;                  // +0x154
};
static_assert(sizeof(RwGlobals) == 0x158, "RwGlobals layout");
static_assert(offsetof(RwGlobals, memoryFuncs) == 0x134, "RwGlobals.memoryFuncs");

// The engine instance: one static block (Xbox 0x007592A0, 0x4000 bytes = engineTKList.maxSizeOfStruct) holding
// RwGlobals followed by every engine plugin's (module's) globals at the offsets the registry hands out.
extern RwGlobals *RwEngineInstance;
#define RWSRCGLOBAL(field) (RwEngineInstance->field)
template <class T> inline T *RwEngineGlobal(RwInt32 offset) { return (T *)((RwUInt8 *)RwEngineInstance + offset); }

// Per source module: where its globals sit in the engine block, and how many engine instances opened it.
struct RwModuleInfo { RwInt32 globalsOffset; RwInt32 numInstances; };

#define RwMalloc(size, hint) (RWSRCGLOBAL(memoryFuncs).rwmalloc((size), (hint)))
#define RwFree(mem) (RWSRCGLOBAL(memoryFuncs).rwfree((mem)))
#define RwFreeListAlloc(fl, hint) (RWSRCGLOBAL(memoryAlloc)((fl), (hint)))
#define RwFreeListFree(fl, mem) (RWSRCGLOBAL(memoryFree)((fl), (mem)))

extern "C" {
RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB,
                               RwPluginObjectDestructor termCB);
}
RwInt32 _rwDeviceOpenCount();   // RW 0x001DAC30: > 0 once a device is open (no new plugins then)

// ---- objects, frames, cameras, rasters (rwcore.h layouts of the Xbox build) ----
struct RwObject {
    RwUInt8 type, subType, flags, privateFlags;
    void *parent;
};

struct RwObjectHasFrame {            // 0x14
    RwObject object;
    RwLLLink lFrame;
    void *(*sync)(void *object);
};

struct RwFrameFull {                 // 0xB0 (frameTKList.origSizeOfStruct)
    RwObject object;                 // +0x00
    RwLLLink inDirtyListLink;        // +0x08
    RwMatrix modelling;              // +0x10 (RwFrameGetMatrix)
    RwMatrix ltm;                    // +0x50
    RwLinkList objectList;           // +0x90
    RwFrameFull *child;              // +0x98
    RwFrameFull *next;               // +0x9C
    RwFrameFull *root;               // +0xA0
    RwUInt8 pad[0xB0 - 0xA4];
};
static_assert(sizeof(RwFrameFull) == 0xB0, "RwFrame size");

// RwRaster as RenderWare declares it (include/rw/rwcore.h has the first fields the game reads).
struct RwRasterFull {                // 0x34 (rasterTKList.origSizeOfStruct); the Xbox extension follows
    RwRasterFull *parent;            // +0x00
    RwUInt8 *cpPixels;               // +0x04
    RwUInt8 *palette;                // +0x08
    RwInt32 width, height, depth;    // +0x0C
    RwInt32 stride;                  // +0x18
    RwInt16 nOffsetX, nOffsetY;      // +0x1C
    RwUInt8 cType;                   // +0x20 rwRASTERTYPE*
    RwUInt8 cFlags;                  // +0x21
    RwUInt8 privateFlags;            // +0x22
    RwUInt8 cFormat;                 // +0x23 format >> 8
    RwInt32 originalWidth;           // +0x24
    RwInt32 originalHeight;          // +0x28
    RwInt32 originalStride;          // +0x2C
    RwUInt8 *originalPixels;         // +0x30
};
static_assert(sizeof(RwRasterFull) == 0x34, "RwRaster size");
enum { rwRASTERDONTALLOCATE = 0x80 };
enum { rwRASTERTYPENORMAL = 0, rwRASTERTYPECAMERATEXTURE = 5, rwRASTERTYPETEXTURE = 4, rwRASTERTYPEMASK = 7 };

// The Xbox driver's raster extension (at g_rasterExtOffset in every raster).
struct D3DBaseTexture;
struct D3DPalette;
struct RwXboxRasterExt {             // 0x18
    void *texture;                   // +0x00 D3DTexture / D3DSurface / D3DCubeTexture
    D3DPalette *palette;             // +0x04
    RwUInt32 lockedLevel;            // +0x08
    void *lockedSurface;             // +0x0C
    RwUInt8 lockedMipLevel;          // +0x10 0xFF: none locked (set so by the raster create)
    RwUInt8 cube;                    // +0x11
    RwUInt8 alpha;                   // +0x12 the format has alpha (format table byte 5)
    RwUInt8 maxLevels;               // +0x13
    RwUInt8 dxtFormat;               // +0x14
    RwUInt8 lockFlags;               // +0x15
    RwUInt16 pad;
};
static_assert(sizeof(RwXboxRasterExt) == 0x18, "RwXboxRasterExt size");

// The game's name for the extension offset (graphicsmgr.cpp: "g_rasterExtOffset"), defined by the port's data.
extern int g_rasterExtOffset;    // 0x00759288
inline RwXboxRasterExt *RASTEREXTFROMRASTER(void *raster)
{
    return (RwXboxRasterExt *)((RwUInt8 *)raster + g_rasterExtOffset);
}

// Std-function stub for driver entries the port does not provide yet: prints and stops like the generated traps.
RwBool _rwPortStdTrap(const char *name);
