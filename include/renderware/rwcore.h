/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: objects, frames, cameras, rasters, images, textures, resources, and the
 * engine's globals.
 *
 * Layouts and values come from the game's code (docs/research/renderware-matching.md).
 */
#ifndef RENDERWARE_RWCORE_H
#define RENDERWARE_RWCORE_H

#include "rwplcore.h"

/* ---- objects ------------------------------------------------------------------------------------------------------ */

typedef struct RwObject {
    RwUInt8 type;
    RwUInt8 subType;
    RwUInt8 flags;
    RwUInt8 privateFlags;
    void   *parent;
} RwObject;

#define rwObjectInitialize(o, t, s)             \
    do {                                        \
        ((RwObject *)(o))->type = (RwUInt8)(t); \
        ((RwObject *)(o))->subType = (RwUInt8)(s); \
        ((RwObject *)(o))->flags = (RwUInt8)0;  \
        ((RwObject *)(o))->privateFlags = (RwUInt8)0; \
        ((RwObject *)(o))->parent = NULL;       \
    } while (0)
#define rwObjectTestPrivateFlags(o, f) (((const RwObject *)(o))->privateFlags & (RwUInt8)(f))
#define rwObjectGetPrivateFlags(o)     (((const RwObject *)(o))->privateFlags)
#define rwObjectSetPrivateFlags(o, f)  (((RwObject *)(o))->privateFlags = (RwUInt8)(f))
#define rwObjectGetParent(o)           (((const RwObject *)(o))->parent)
#define rwObjectSetParent(o, p)        (((RwObject *)(o))->parent = (void *)(p))

typedef struct RwObjectHasFrame RwObjectHasFrame;
typedef RwObjectHasFrame *(*RwObjectHasFrameSyncFunction)(RwObjectHasFrame *object);

/* an object that sits on a frame: camera, light, atomic (src/batypehf.c) */
struct RwObjectHasFrame {
    RwObject object;                    /* +0x00, the parent is the frame */
    RwLLLink lFrame;                    /* +0x08, in the frame's object list */
    RwObjectHasFrameSyncFunction sync;  /* +0x10, called when a dirty hierarchy with the frame in it is brought up to date */
};                                      /* 0x14 */

/* ---- frames (src/baframe.c, basync.c) ----------------------------------------------------------------------------- */

typedef struct RwFrame RwFrame;

struct RwFrame {
    RwObject   object;          /* +0x00 */
    RwLLLink   inDirtyListLink; /* +0x08 */
    RwMatrix   modelling;       /* +0x10 */
    RwMatrix   ltm;             /* +0x50 */
    RwLinkList objectList;      /* +0x90 */
    RwFrame   *child;           /* +0x98 */
    RwFrame   *next;            /* +0x9C */
    RwFrame   *root;            /* +0xA0 */
};                              /* 0xB0 */

#define rwFRAME 0

/* privateFlags: the root says that something in the hierarchy is dirty, a frame that it and all below it are */
#define rwFRAMEPRIVATEHIERARCHYSYNCLTM 0x01
#define rwFRAMEPRIVATEHIERARCHYSYNCOBJ 0x02
#define rwFRAMEPRIVATESUBTREESYNCLTM   0x04
#define rwFRAMEPRIVATESUBTREESYNCOBJ   0x08

#define rwFrameGetParent(f)  ((RwFrame *)rwObjectGetParent(f))
#define RwFrameGetParent(f)  rwFrameGetParent(f)
#define RwFrameGetMatrix(f)  (&(f)->modelling)

void      _rwFrameSyncHierarchyLTM(RwFrame *frame);
RwBool    _rwFrameSyncDirty(void);
RwFrame  *RwFrameCreate(void);
RwBool    RwFrameDestroy(RwFrame *frame);
RwBool    RwFrameDestroyHierarchy(RwFrame *frame);
RwBool    RwFrameDirty(const RwFrame *frame);
RwFrame  *RwFrameUpdateObjects(RwFrame *frame);
RwMatrix *RwFrameGetLTM(RwFrame *frame);
RwFrame  *RwFrameRemoveChild(RwFrame *child);
RwBool    RwFrameSetStaticPluginsSize(RwInt32 size);

void _rwObjectHasFrameSetFrame(void *object, RwFrame *frame);
void _rwObjectHasFrameReleaseFrame(void *object);

/* ---- images (src/baimage.c) --------------------------------------------------------------------------------------- */

typedef struct RwRGBA {
    RwUInt8 red, green, blue, alpha;
} RwRGBA;

typedef struct RwRGBAReal {
    RwReal red, green, blue, alpha;
} RwRGBAReal;

typedef struct RwImage {
    RwInt32  flags;     /* +0x00 */
    RwInt32  width;     /* +0x04 */
    RwInt32  height;    /* +0x08 */
    RwInt32  depth;     /* +0x0C */
    RwInt32  stride;    /* +0x10 */
    RwUInt8 *cpPixels;  /* +0x14 */
    RwRGBA  *palette;   /* +0x18 */
} RwImage;              /* 0x1C */

#define rwIMAGEALLOCATED      0x01      /* pixels and palette belong to the image */
#define rwIMAGEGAMMACORRECTED 0x02

RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth);
RwBool   RwImageDestroy(RwImage *image);
RwImage *RwImageAllocatePixels(RwImage *image);
RwImage *RwImageFreePixels(RwImage *image);
RwImage *RwImageCopy(RwImage *destImage, const RwImage *sourceImage);
RwImage *RwImageMakeMask(RwImage *image);
RwImage *RwImageApplyMask(RwImage *image, const RwImage *mask);
RwImage *RwImageGammaCorrect(RwImage *image);
RwBool   RwImageSetGamma(RwReal gammaValue);
const RwChar *RwImageFindFileType(const RwChar *imageName);
RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskname);
RwImage *RwImageResample(RwImage *dstImage, const RwImage *srcImage);                              /* src/baresamp.c */
RwImage *RwImageCreateResample(const RwImage *srcImage, RwInt32 width, RwInt32 height);

/* ---- textures (src/batextur.c) ------------------------------------------------------------------------------------ */

typedef struct RwTexture RwTexture;

struct RwTexture {
    struct RwRaster *raster;                /* +0x00 */
    struct RwTexDictionary *dict;          /* +0x04 */
    RwLLLink  lInDictionary;                /* +0x08 */
    RwChar    name[32];                     /* +0x10 */
    RwChar    mask[32];                     /* +0x30 */
    RwUInt32  filterAddressing;             /* +0x50, RwTextureFilterMode, then 4 bits each RwTextureAddressMode of u and v */
    RwInt32   refCount;                     /* +0x54 */
};                                          /* 0x58 */

typedef struct RwTexDictionary {
    RwObject   object;                      /* +0x00 */
    RwLinkList texturesInDict;              /* +0x08 */
    RwLLLink   lInInstance;                 /* +0x10 */
} RwTexDictionary;                          /* 0x18 */

typedef RwTexture *(*RwTextureCallBack)(RwTexture *texture, void *pData);

RwTexture *RwTextureCreate(struct RwRaster *raster);
RwBool RwTextureDestroy(RwTexture *texture);
RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name);
RwTexture *RwTextureSetMaskName(RwTexture *texture, const RwChar *maskName);
RwBool RwTextureRasterGenerateMipmaps(struct RwRaster *raster, RwImage *image);
RwTexDictionary *RwTexDictionaryCreate(void);
RwBool RwTexDictionaryDestroy(RwTexDictionary *dict);
const RwTexDictionary *RwTexDictionaryForAllTextures(const RwTexDictionary *dict, RwTextureCallBack fpCallBack, void *pData);
RwTexture *RwTexDictionaryFindNamedTexture(RwTexDictionary *dict, const RwChar *name);

/* ---- rasters (src/baraster.c, baimras.c) -------------------------------------------------------------------------- */

typedef struct RwRaster RwRaster;

struct RwRaster {
    RwRaster *parent;           /* +0x00, itself unless it is a part of another raster */
    RwUInt8  *cpPixels;         /* +0x04, while locked */
    RwUInt8  *palette;          /* +0x08, while locked */
    RwInt32   width;            /* +0x0C */
    RwInt32   height;           /* +0x10 */
    RwInt32   depth;            /* +0x14 */
    RwInt32   stride;           /* +0x18, while locked */
    RwInt16   nOffsetX;         /* +0x1C */
    RwInt16   nOffsetY;         /* +0x1E */
    RwUInt8   cType;            /* +0x20, rwRASTERTYPE* */
    RwUInt8   cFlags;           /* +0x21 */
    RwUInt8   privateFlags;     /* +0x22, rwRASTER*LOCKED* */
    RwUInt8   cFormat;          /* +0x23, rwRASTERFORMAT* >> 8 */
    RwUInt8  *originalPixels;   /* +0x24 */
    RwInt32   originalWidth;    /* +0x28 */
    RwInt32   originalHeight;   /* +0x2C */
    RwInt32   originalStride;   /* +0x30 */
};                              /* 0x34 */

#define rwRASTERTYPENORMAL        0x00
#define rwRASTERTYPEZBUFFER       0x01
#define rwRASTERTYPECAMERA        0x02
#define rwRASTERTYPETEXTURE       0x04
#define rwRASTERTYPECAMERATEXTURE 0x05
#define rwRASTERTYPEMASK          0x07
#define rwRASTERDONTALLOCATE      0x80

typedef struct RwRect {
    RwInt32 x, y, w, h;
} RwRect;

RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags);
RwBool    RwRasterDestroy(RwRaster *raster);
RwUInt8  *RwRasterLock(RwRaster *raster, RwUInt8 level, RwInt32 lockMode);
RwRaster *RwRasterUnlock(RwRaster *raster);
RwUInt8  *RwRasterLockPalette(RwRaster *raster, RwInt32 lockMode);
RwRaster *RwRasterUnlockPalette(RwRaster *raster);
RwInt32   RwRasterGetNumLevels(RwRaster *raster);
RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags);
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect);
RwInt32   RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwImage  *RwImageSetFromRaster(RwImage *image, RwRaster *raster);
RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image);
RwImage  *RwImageFindRasterFormat(RwImage *ipImage, RwInt32 nRasterType, RwInt32 *npWidth, RwInt32 *npHeight, RwInt32 *npDepth,
                                  RwInt32 *npFormat);

/* ---- cameras (src/bacamera.c) ------------------------------------------------------------------------------------- */

typedef struct RwPlane {
    RwV3d  normal;
    RwReal distance;
} RwPlane;

typedef struct RwFrustumPlane {
    RwPlane plane;
    RwUInt8 closestX, closestY, closestZ;   /* the box corner to test: 0 (sup) where the normal's part is negative, else 1 (inf) */
    RwUInt8 pad;
} RwFrustumPlane;                           /* 0x14 */

typedef enum RwCameraProjection {
    rwNACAMERAPROJECTION = 0,
    rwPERSPECTIVE = 1,
    rwPARALLEL = 2
} RwCameraProjection;

typedef struct RwCamera RwCamera;
typedef RwCamera *(*RwCameraBeginUpdateFunc)(RwCamera *camera);
typedef RwCamera *(*RwCameraEndUpdateFunc)(RwCamera *camera);

struct RwCamera {
    RwObjectHasFrame   object;              /* +0x00 */
    RwCameraProjection projectionType;      /* +0x14 */
    RwCameraBeginUpdateFunc beginUpdate;    /* +0x18 */
    RwCameraEndUpdateFunc   endUpdate;      /* +0x1C */
    RwMatrix  viewMatrix;                   /* +0x20 */
    RwRaster *frameBuffer;                  /* +0x60 */
    RwRaster *zBuffer;                      /* +0x64 */
    RwV2d     viewWindow;                   /* +0x68 */
    RwV2d     recipViewWindow;              /* +0x70 */
    RwV2d     viewOffset;                   /* +0x78 */
    RwReal    nearPlane;                    /* +0x80 */
    RwReal    farPlane;                     /* +0x84 */
    RwReal    fogPlane;                     /* +0x88 */
    RwReal    zScale;                       /* +0x8C */
    RwReal    zShift;                       /* +0x90 */
    RwFrustumPlane frustumPlanes[6];        /* +0x94 */
    RwBBox    frustumBoundBox;              /* +0x10C */
    RwV3d     frustumCorners[8];            /* +0x124 */
};                                          /* 0x190 */

#define rwCAMERA 4

RwCamera *RwCameraCreate(void);
RwBool    RwCameraDestroy(RwCamera *camera);
RwCamera *RwCameraBeginUpdate(RwCamera *camera);
RwCamera *RwCameraEndUpdate(RwCamera *camera);
RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip);
RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip);
RwCamera *RwCameraShowRaster(RwCamera *camera, void *pDev, RwUInt32 flags);
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow);
RwInt32   RwCameraRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);

/* ---- resource arena (src/plcore/baresour.c, resmem.c) ------------------------------------------------------------- */

typedef struct RwResEntry RwResEntry;
typedef void (*RwResEntryDestroyNotify)(RwResEntry *resEntry);

struct RwResEntry {
    RwLLLink     link;                      /* +0x00, in the list of used or free entries of the frame */
    RwInt32      size;                      /* +0x08, without this head */
    void        *owner;                     /* +0x0C */
    RwResEntry **ownerRef;                  /* +0x10, the owner's pointer to the entry, cleared with it */
    RwResEntryDestroyNotify destroyNotify;  /* +0x14 */
};                                          /* 0x18 */

void   _rwResourcesPurge(void);
RwBool RwResourcesEmptyArena(void);
RwBool RwResourcesFreeResEntry(RwResEntry *entry);
RwResEntry *RwResourcesAllocateResEntry(void *owner, RwResEntry **ownerRef, RwInt32 size, RwResEntryDestroyNotify destroyNotify);

/* ---- the device --------------------------------------------------------------------------------------------------- */

typedef enum RwCoreSystemFunction {
    rwDEVICESYSTEMOPEN = 0,
    rwDEVICESYSTEMCLOSE,
    rwDEVICESYSTEMSTART,
    rwDEVICESYSTEMSTOP,
    rwDEVICESYSTEMREGISTER,
    rwDEVICESYSTEMGETNUMMODES,
    rwDEVICESYSTEMGETMODEINFO,
    rwDEVICESYSTEMUSEMODE,
    rwDEVICESYSTEMFOCUS,
    rwDEVICESYSTEMINITPIPELINE,
    rwDEVICESYSTEMGETMODE,
    rwDEVICESYSTEMSTANDARDS,
    rwDEVICESYSTEMGETTEXMEMSIZE,
    rwDEVICESYSTEMGETNUMSUBSYSTEMS,
    rwDEVICESYSTEMGETSUBSYSTEMINFO,
    rwDEVICESYSTEMGETCURRENTSUBSYSTEM,
    rwDEVICESYSTEMSETSUBSYSTEM,
    rwDEVICESYSTEMFINALIZESTART,
    rwDEVICESYSTEMINITIATESTOP,
    rwDEVICESYSTEMGETMAXTEXTURESIZE,
    rwDEVICESYSTEMRXPIPELINEREQUESTPIPE,
    rwDEVICESYSTEMGETMETRICBLOCK
} RwCoreSystemFunction;

typedef enum RwCoreStandardFunction {
    rwSTANDARDNASTANDARD = 0,
    rwSTANDARDCAMERABEGINUPDATE,
    rwSTANDARDRGBTOPIXEL,
    rwSTANDARDPIXELTORGB,
    rwSTANDARDRASTERCREATE,
    rwSTANDARDRASTERDESTROY,
    rwSTANDARDIMAGEGETRASTER,
    rwSTANDARDRASTERSETIMAGE,
    rwSTANDARDTEXTURESETRASTER,
    rwSTANDARDIMAGEFINDRASTERFORMAT,
    rwSTANDARDCAMERAENDUPDATE,
    rwSTANDARDSETRASTERCONTEXT,
    rwSTANDARDRASTERSUBRASTER,
    rwSTANDARDRASTERCLEARRECT,
    rwSTANDARDRASTERCLEAR,
    rwSTANDARDRASTERLOCK,
    rwSTANDARDRASTERUNLOCK,
    rwSTANDARDRASTERRENDER,
    rwSTANDARDRASTERRENDERSCALED,
    rwSTANDARDRASTERRENDERFAST,
    rwSTANDARDRASTERSHOWRASTER,
    rwSTANDARDCAMERACLEAR,
    rwSTANDARDHINTRENDERF2B,
    rwSTANDARDRASTERLOCKPALETTE,
    rwSTANDARDRASTERUNLOCKPALETTE,
    rwSTANDARDNATIVETEXTUREGETSIZE,
    rwSTANDARDNATIVETEXTUREREAD,
    rwSTANDARDNATIVETEXTUREWRITE,
    rwSTANDARDRASTERGETMIPLEVELS,
    rwSTANDARDNUMOFSTANDARD
} RwCoreStandardFunction;

typedef RwBool (*RwSystemFunc)(RwInt32 nOption, void *pOut, void *pInOut, RwInt32 nIn);
typedef RwBool (*RwStandardFunc)(void *pOut, void *pInOut, RwInt32 nI);
typedef RwBool (*RwRenderStateSetFunction)(RwInt32 nState, void *pParam);
typedef RwBool (*RwRenderStateGetFunction)(RwInt32 nState, void *pParam);
typedef RwBool (*RwIm2DRenderLineFunction)(void *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2);
typedef RwBool (*RwIm2DRenderTriangleFunction)(void *vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
typedef RwBool (*RwIm2DRenderPrimitiveFunction)(RwInt32 primType, void *vertices, RwInt32 numVertices);
typedef RwBool (*RwIm2DRenderIndexedPrimitiveFunction)(RwInt32 primType, void *vertices, RwInt32 numVertices, RwUInt16 *indices,
                                                       RwInt32 numIndices);
typedef RwBool (*RwIm3DRenderLineFunction)(RwInt32 vert1, RwInt32 vert2);
typedef RwBool (*RwIm3DRenderTriangleFunction)(RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
typedef RwBool (*RwIm3DRenderPrimitiveFunction)(RwInt32 primType);
typedef RwBool (*RwIm3DRenderIndexedPrimitiveFunction)(RwInt32 primType, RwUInt16 *indices, RwInt32 numIndices);

typedef struct RwDevice {
    RwReal gammaCorrection;                                             /* +0x00 */
    RwSystemFunc fpSystem;                                              /* +0x04 */
    RwReal zBufferNear;                                                 /* +0x08 */
    RwReal zBufferFar;                                                  /* +0x0C */
    RwRenderStateSetFunction fpRenderStateSet;                          /* +0x10 */
    RwRenderStateGetFunction fpRenderStateGet;                          /* +0x14 */
    RwIm2DRenderLineFunction fpIm2DRenderLine;                          /* +0x18 */
    RwIm2DRenderTriangleFunction fpIm2DRenderTriangle;                  /* +0x1C */
    RwIm2DRenderPrimitiveFunction fpIm2DRenderPrimitive;                /* +0x20 */
    RwIm2DRenderIndexedPrimitiveFunction fpIm2DRenderIndexedPrimitive;  /* +0x24 */
    RwIm3DRenderLineFunction fpIm3DRenderLine;                          /* +0x28 */
    RwIm3DRenderTriangleFunction fpIm3DRenderTriangle;                  /* +0x2C */
    RwIm3DRenderPrimitiveFunction fpIm3DRenderPrimitive;                /* +0x30 */
    RwIm3DRenderIndexedPrimitiveFunction fpIm3DRenderIndexedPrimitive;  /* +0x34 */
} RwDevice;                                                             /* 0x38 */

RwDevice *_rwDeviceGetHandle(void);

/* ---- the engine (src/badevice.c) ----------------------------------------------------------------------------------- */

typedef enum RwEngineStatus {
    rwENGINESTATUSIDLE = 0,
    rwENGINESTATUSINITED = 1,
    rwENGINESTATUSOPENED = 2,
    rwENGINESTATUSSTARTED = 3
} RwEngineStatus;

typedef struct RwGlobals {
    RwCamera *curCamera;                                /* +0x000, between begin and end update */
    void     *curWorld;                                 /* +0x004 */
    RwUInt16  renderFrame;                              /* +0x008 */
    RwUInt16  lightFrame;                               /* +0x00A */
    RwUInt16  pad[2];                                   /* +0x00C */
    RwDevice  dOpenDevice;                              /* +0x010 */
    RwStandardFunc stdFunc[rwSTANDARDNUMOFSTANDARD];    /* +0x048 */
    RwLinkList dirtyFrameList;                          /* +0x0BC */
    RwFileFunctions   fileFuncs;                        /* +0x0C4 */
    RwStringFunctions stringFuncs;                      /* +0x0F0 */
    RwMemoryFunctions memoryFuncs;                      /* +0x134 */
    RwMemoryAllocFn   memoryAlloc;                      /* +0x144 */
    RwMemoryFreeFn    memoryFree;                       /* +0x148 */
    void     *metrics;                                  /* +0x14C */
    RwEngineStatus engineStatus;                        /* +0x150 */
    RwUInt32  resArenaInitSize;                         /* +0x154 */
} RwGlobals;                                            /* 0x158 */

/*
 * This build has one engine and keeps it in a static block, so the code addresses its members directly. The modules' globals
 * follow RwGlobals in the same block (0x4000 bytes: engineTKList.maxSizeOfStruct).
 */
/* GLOBAL: 0x007592A0 */
extern RwGlobals rwEngineInstance;
#define RwEngineInstance (&rwEngineInstance)
#define RWSRCGLOBAL(variable) (RwEngineInstance->variable)

/* where a module's globals lie in the engine block, and how many engines have opened it */
typedef struct RwModuleInfo {
    RwInt32 globalsOffset;
    RwInt32 numInstances;
} RwModuleInfo;

#define RWPLUGINOFFSET(type, base, offset) ((type *)((RwUInt8 *)(base) + (offset)))

/* the resource arena's globals (baresour.c); here because the pipelines use entries without a function call */
typedef struct RwResourcesGlobals {
    RwUInt32   maxSize;                     /* +0x00 */
    RwUInt32   currentSize;                 /* +0x04 */
    RwUInt32   reusageSize;                 /* +0x08, bytes thrown out in the frame that used them */
    struct RwResHeap *memHeap;              /* +0x0C */
    RwLinkList entriesA;                    /* +0x10 */
    RwLinkList entriesB;                    /* +0x18 */
    RwLinkList *freeEntries;                /* +0x20, one of the two lists; they change places every frame */
    RwLinkList *usedEntries;                /* +0x24 */
} RwResourcesGlobals;                       /* 0x28 */

/* GLOBAL: 0x007591D0 */
extern RwModuleInfo resourcesModule;
#define RWRESOURCESGLOBAL(var) \
    (RWPLUGINOFFSET(RwResourcesGlobals, RwEngineInstance, resourcesModule.globalsOffset)->var)

/* an entry that is drawn moves to the front of the used list */
#define RwResourcesUseResEntryMacro(entry)                                                  \
    do {                                                                                    \
        if (rwLLLinkAttached(&(entry)->link)) {                                             \
            rwLinkListRemoveLLLink(&(entry)->link);                                         \
            rwLinkListAddLLLink(RWRESOURCESGLOBAL(usedEntries), &(entry)->link);            \
        }                                                                                   \
    } while (0)

#define RwMalloc(size, hint)         (RWSRCGLOBAL(memoryFuncs).rwmalloc((size), (hint)))
#define RwFree(ptr)                  (RWSRCGLOBAL(memoryFuncs).rwfree((ptr)))
#define RwRealloc(ptr, size, hint)   (RWSRCGLOBAL(memoryFuncs).rwrealloc((ptr), (size), (hint)))
#define RwFreeListAlloc(fl, hint)    (RWSRCGLOBAL(memoryAlloc)((fl), (hint)))
#define RwFreeListFree(fl, data)     (RWSRCGLOBAL(memoryFree)((fl), (data)))

#define RwFexist(name)                   (RWSRCGLOBAL(fileFuncs).rwfexist((name)))
#define RwFopen(name, mode)              (RWSRCGLOBAL(fileFuncs).rwfopen((name), (mode)))
#define RwFclose(file)                   (RWSRCGLOBAL(fileFuncs).rwfclose((file)))
#define RwFread(addr, size, count, file)  (RWSRCGLOBAL(fileFuncs).rwfread((addr), (size), (count), (file)))
#define RwFwrite(addr, size, count, file) (RWSRCGLOBAL(fileFuncs).rwfwrite((addr), (size), (count), (file)))
#define RwFeof(file)                     (RWSRCGLOBAL(fileFuncs).rwfeof((file)))
#define RwFseek(file, offset, origin)    (RWSRCGLOBAL(fileFuncs).rwfseek((file), (offset), (origin)))
#define rwSEEKCUR 1

#define rwENGINEBLOCKSIZE 0x4000        /* RwGlobals and the globals of all modules and plugins */

#define rwENGINEINITNOFREELISTS 0x01    /* initFlags: take every object from the heap */

RwBool  RwEngineInit(const RwMemoryFunctions *memFuncs, RwUInt32 initFlags, RwUInt32 resArenaSize);
RwBool  RwEngineTerm(void);
RwBool  RwEngineOpen(void *initParams);
RwBool  RwEngineClose(void);
RwBool  RwEngineStart(void);
RwBool  RwEngineStop(void);
RwInt32 _rwGetNumEngineInstances(void);
RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB, RwPluginObjectDestructor termCB);

/* ---- plugin ids of the core's modules (low half of their memory hints) --------------------------------------------- */

#define rwID_CAMERAMODULE   0x0005
#define rwID_FRAMEMODULE    0x000E
#define rwID_MATRIX         0x000D      /* the chunk ids of images and matrices, for the objects themselves */
#define rwID_IMAGE          0x0018
#define rwID_VECTORMODULE   0x0401
#define rwID_MATRIXMODULE   0x0402
#define rwID_STREAMMODULE   0x0404
#define rwID_IMAGEMODULE    0x0406
#define rwID_RASTERMODULE   0x0407
#define rwID_TEXTUREMODULE  0x0408
#define rwID_RENDERPIPELINEMODULE 0x0409
#define rwID_IMMEDIATEMODULE 0x040A
#define rwID_RESOURCESMODULE 0x040B
#define rwID_COLORMODULE    0x040D
#define rwID_ERRORMODULE    0x040F
#define rwID_CHUNKGROUPMODULE 0x0412

#endif
