/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: the world plugin (rwsdk/world): lights, materials, geometry, the world and its
 * sectors.
 *
 * Layouts and values come from the game's code (docs/research/renderware-matching.md).
 */
#ifndef RENDERWARE_RPWORLD_H
#define RENDERWARE_RPWORLD_H

#include "rwcore.h"
#include "rxpipe.h"

#define rwID_LIGHTMODULE 0x0012

/* RwObject.type of the world plugin's objects; a world sector begins with -1, so its first byte reads 0xFF */
#define rpATOMIC   1
#define rpWORLD    7
#define rpGEOMETRY 8

/* ---- lights (world/balight.c) ------------------------------------------------------------------------------------- */

typedef struct RpLight {
    RwObjectHasFrame object;            /* +0x00 */
    RwReal     radius;                  /* +0x14 */
    RwRGBAReal color;                   /* +0x18 */
    RwReal     minusCosAngle;           /* +0x28, spot lights: minus the cosine of half the cone's angle */
    RwLinkList WorldSectorsInLight;     /* +0x2C */
    RwLLLink   inWorld;                 /* +0x34 */
    RwUInt16   lightFrame;              /* +0x3C */
    RwUInt16   pad;                     /* +0x3E */
} RpLight;                              /* 0x40 */

/* the subtype: up to rpLIGHTAMBIENT the whole world's, the others have a place */
#define rpLIGHTDIRECTIONAL 0x01
#define rpLIGHTAMBIENT     0x02
#define rpLIGHTPOINT       0x80
#define rpLIGHTSPOT        0x81
#define rpLIGHTSPOTSOFT    0x82

/* flags: what the light shines on */
#define rpLIGHTLIGHTATOMICS 0x01
#define rpLIGHTLIGHTWORLD   0x02

/* ---- materials (world/bamateri.c, bamatlst.c) --------------------------------------------------------------------- */

#define rwID_WORLDPLUGIN    2           /* the pluginId of the world's own pipelines and of its errors */
#define rwID_MATERIALMODULE 0x0007

typedef struct RwSurfaceProperties {
    RwReal ambient, specular, diffuse;
} RwSurfaceProperties;

typedef struct RpMaterial {
    RwTexture          *texture;
    RwRGBA              color;
    RxPipeline         *pipeline;       /* +0x08 */
    RwSurfaceProperties surfaceProps;   /* +0x0C */
    RwInt16             refCount;       /* +0x18 */
    RwInt16             pad;
} RpMaterial;                           /* 0x1C */

typedef struct RpMaterialList {
    RpMaterial **materials;
    RwInt32      numMaterials;
    RwInt32      space;
} RpMaterialList;

void           *_rpMaterialOpen(void *instance, RwInt32 offset, RwInt32 size);
void           *_rpMaterialClose(void *instance, RwInt32 offset, RwInt32 size);
RwBool          RpMaterialDestroy(RpMaterial *material);
RwInt32         RpMaterialRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                         RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32         RpMaterialRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                               RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);
RpMaterialList *_rpMaterialListDeinitialize(RpMaterialList *matList);
RpMaterial     *_rpMaterialListGetMaterial(const RpMaterialList *matList, RwInt32 matIndex);
RwInt32         _rpMaterialListFindMaterialIndex(const RpMaterialList *matList, const RpMaterial *material);

/* ---- geometry (world/bageomet.c) ---------------------------------------------------------------------------------- */

#define rwMAXTEXTURECOORDS 8

typedef struct RpTriangle RpTriangle;
typedef struct RpMeshHeader RpMeshHeader;
typedef struct RpMorphTarget RpMorphTarget;

typedef struct RwTexCoords {
    RwReal u, v;
} RwTexCoords;

typedef struct RpGeometry {
    RwObject       object;
    RwUInt32       flags;                           /* +0x08 */
    RwUInt16       lockedSinceLastInst;             /* +0x0C, what changed since the last instance */
    RwInt16        refCount;                        /* +0x0E */
    RwInt32        numTriangles;
    RwInt32        numVertices;
    RwInt32        numMorphTargets;                 /* +0x18 */
    RwInt32        numTexCoordSets;
    RpMaterialList matList;                         /* +0x20 */
    RpTriangle    *triangles;                       /* +0x2C */
    RwRGBA        *preLitLum;
    RwTexCoords   *texCoords[rwMAXTEXTURECOORDS];   /* +0x34 */
    RpMeshHeader  *mesh;                            /* +0x54 */
    RwResEntry    *repEntry;                        /* +0x58 */
    RpMorphTarget *morphTarget;                     /* +0x5C, the vertices and all else stand behind it in the same block */
} RpGeometry;                                       /* 0x60 */

/* what a geometry has; a world has the same flags for its sectors */
#define rpGEOMETRYTRISTRIP              0x00000001
#define rpGEOMETRYPOSITIONS             0x00000002
#define rpGEOMETRYTEXTURED              0x00000004
#define rpGEOMETRYPRELIT                0x00000008
#define rpGEOMETRYNORMALS               0x00000010
#define rpGEOMETRYLIGHT                 0x00000020
#define rpGEOMETRYMODULATEMATERIALCOLOR 0x00000040
#define rpGEOMETRYTEXTURED2             0x00000080  /* more than one set of texture coordinates */
#define rpGEOMETRYNATIVE                0x01000000  /* only the platform's data in repEntry */
#define rpGEOMETRYNATIVEINSTANCE        0x02000000

/* what has changed (lockedSinceLastInst) */
#define rpGEOMETRYLOCKPOLYGONS  0x0001
#define rpGEOMETRYLOCKVERTICES  0x0002
#define rpGEOMETRYLOCKNORMALS   0x0004
#define rpGEOMETRYLOCKPRELIGHT  0x0008
#define rpGEOMETRYLOCKTEXCOORDS1 0x0010             /* the first set; the others follow bit by bit */
#define rpGEOMETRYLOCKTEXCOORDSALL 0x0FF0
#define rpGEOMETRYLOCKALL 0x0FFF

typedef RwUInt16 RxVertexIndex;

/* the polygons of one material */
typedef struct RpMesh {
    RxVertexIndex *indices;
    RwUInt32       numIndices;
    RpMaterial    *material;
} RpMesh;

struct RpMeshHeader {
    RwUInt32 flags;                                 /* one of rpMESHHEADER*; 0: a list of triangles */
    RwUInt16 numMeshes;                             /* +0x04 */
    RwUInt16 serialNum;                             /* +0x06 */
    RwUInt32 totalIndicesInMesh;
    RwUInt32 firstMeshOffset;                       /* +0x0C, the RpMesh follow */
};                                                  /* 0x10 */

#define rpMESHHEADERTRISTRIP  0x01
#define rpMESHHEADERTRIFAN    0x02
#define rpMESHHEADERLINELIST  0x04
#define rpMESHHEADERPOLYLINE  0x08
#define rpMESHHEADERPOINTLIST 0x10
#define rpMESHHEADERPRIMMASK  0xFF

/* the mesh module's part of the engine block */
typedef struct RpMeshGlobals {
    RwInt16     nextSerialNum;
    RwInt16     pad;
    RwFreeList *triStripListEntryFreeList;          /* +0x04 */
    RwUInt8     meshFlagsToPrimType[0x20];          /* +0x08, RwPrimitiveType by RpMeshHeader.flags */
    RwUInt8     primTypeToMeshFlags[6];             /* +0x28, by RwPrimitiveType - 1 */
} RpMeshGlobals;                                    /* 0x30 */

/* GLOBAL: 0x0075E0B8 */
extern RwModuleInfo meshModule;
#define RPMESHGLOBAL(variable) (RWPLUGINOFFSET(RpMeshGlobals, RwEngineInstance, meshModule.globalsOffset)->variable)

typedef struct RwSphere {
    RwV3d  center;
    RwReal radius;
} RwSphere;

struct RpMorphTarget {
    RpGeometry *parentGeom;
    RwSphere    boundingSphere;                     /* +0x04 */
    RwV3d      *verts;                              /* +0x14 */
    RwV3d      *normals;                            /* +0x18 */
};                                                  /* 0x1C */

RwBool  RpGeometryDestroy(RpGeometry *geometry);
RwInt32 RpGeometryRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 RpGeometryRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);

RwBool        _rpMeshDestroy(RpMeshHeader *mesh);
RpMeshHeader *_rpMeshHeaderCreate(RwUInt32 size);
RpMeshHeader *_rpMeshRead(RwStream *stream, const void *object, const RpMaterialList *matList);
RwStream     *_rpMeshWrite(const RpMeshHeader *meshHeader, const void *object, RwStream *stream, const RpMaterialList *matList);
RwInt32       _rpMeshSize(const RpMeshHeader *meshHeader, const void *object);

/* ---- the world and its sectors (world/baworld.c, basector.c) ------------------------------------------------------ */

typedef struct RpPolygon RpPolygon;
/* the normal of a sector's vertex: 1 / 128 each */
typedef struct RpVertexNormal {
    RwInt8  x, y, z;
    RwUInt8 pad;
} RpVertexNormal;
typedef struct RpClump RpClump;
typedef struct RpWorldSector RpWorldSector;
typedef struct RpWorld RpWorld;

typedef RpWorldSector *(*RpWorldSectorCallBackRender)(RpWorldSector *worldSector);

typedef struct RpSector {
    RwInt32 type;                                   /* < 0: a world sector, else a plane that divides two sectors */
} RpSector;

typedef struct RpPlaneSector {
    RwInt32   type;                                 /* the axis, as the offset in a RwV3d: 0, 4 or 8 */
    RwReal    value;
    RpSector *leftSubTree;                          /* +0x08 */
    RpSector *rightSubTree;                         /* +0x0C */
    RwReal    leftValue, rightValue;
} RpPlaneSector;

typedef RpWorldSector *(*RpWorldSectorCallBack)(RpWorldSector *worldSector, void *data);

struct RpWorldSector {
    RwInt32         type;
    RpPolygon      *polygons;
    RwV3d          *vertices;
    RpVertexNormal *normals;
    RwTexCoords    *texCoords[rwMAXTEXTURECOORDS];  /* +0x10 */
    RwRGBA         *preLitLum;                      /* +0x30 */
    RwResEntry     *repEntry;
    RwLinkList      collAtomicsInWorldSector;       /* +0x38 */
    RwLinkList      lightsInWorldSector;            /* +0x40 */
    RwBBox          boundingBox;                    /* +0x48 */
    RwBBox          tightBoundingBox;               /* +0x60 */
    RpMeshHeader   *mesh;                           /* +0x78 */
    RxPipeline     *pipeline;                       /* +0x7C */
    RwUInt16        matListWindowBase;              /* +0x80 */
    RwUInt16        numVertices;
    RwUInt16        numPolygons;
    RwUInt16        pad;
};                                                  /* 0x88 */

struct RpWorld {
    RwObject        object;
    RwUInt32        flags;                          /* +0x08 */
    RwInt32         renderOrder;
    RpMaterialList  matList;                        /* +0x10 */
    RpSector       *rootSector;                     /* +0x1C */
    RwInt32         numTexCoordSets;
    RwInt32         numClumpsInWorld;
    RwLLLink       *currentClumpLink;               /* +0x28 */
    RwLinkList      clumpList;
    RwLinkList      lightList;                      /* +0x34 */
    RwLinkList      directionalLightList;
    RwV3d           worldOrigin;                    /* +0x44 */
    RwBBox          boundingBox;                    /* +0x50 */
    RpWorldSectorCallBackRender renderCallBack;     /* +0x68 */
    RxPipeline     *pipeline;                       /* +0x6C */
};                                                  /* 0x70 */

/* ---- atomics (world/baclump.c) ------------------------------------------------------------------------------------ */

typedef struct RpAtomic RpAtomic;
typedef RpAtomic *(*RpAtomicCallBackRender)(RpAtomic *atomic);

typedef struct RpInterpolator {
    RwInt32 flags;                                  /* rpINTERPOLATORDIRTYINSTANCE .. */
    RwInt16 startMorphTarget;
    RwInt16 endMorphTarget;
    RwReal  time;                                   /* +0x08 */
    RwReal  recipTime;
    RwReal  position;                               /* +0x10 */
} RpInterpolator;                                   /* 0x14 */

#define rpINTERPOLATORDIRTYINSTANCE 0x01

struct RpAtomic {
    RwObjectHasFrame object;
    RwResEntry      *repEntry;                      /* +0x14, for a geometry with morph targets */
    RpGeometry      *geometry;                      /* +0x18 */
    RwSphere         boundingSphere;                /* +0x1C */
    RwSphere         worldBoundingSphere;           /* +0x2C */
    RpClump         *clump;                         /* +0x3C */
    RwLLLink         inClumpLink;                   /* +0x40 */
    RpAtomicCallBackRender renderCallBack;          /* +0x48 */
    RpInterpolator   interpolator;                  /* +0x4C */
    RwUInt16         renderFrame;                   /* +0x60 */
    RwUInt16         pad;
    RwLinkList       llWorldSectorsInAtomic;        /* +0x64 */
    RxPipeline      *pipeline;                      /* +0x6C */
};                                                  /* 0x70 */

#define rpINTERPOLATORDIRTYSPHERE   0x02

#define rpATOMICPRIVATEWORLDBOUNDDIRTY 0x01         /* privateFlags: worldBoundingSphere is to be calculated again */

const RwSphere *RpAtomicGetWorldBoundingSphere(RpAtomic *atomic);

/* ---- clumps (world/baclump.c) ------------------------------------------------------------------------------------- */

#define rwID_CLUMP  0x0010                          /* the chunk ids in streams, used for the clump module's memory and extensions too */
#define rwID_ATOMIC 0x0014

typedef RpClump *(*RpClumpCallBack)(RpClump *clump, void *data);
typedef RpAtomic *(*RpAtomicCallBack)(RpAtomic *atomic, void *data);
typedef RpLight *(*RpLightCallBack)(RpLight *light, void *data);
typedef RwCamera *(*RwCameraCallBack)(RwCamera *camera, void *data);

/* a model: atomics, lights and cameras under one hierarchy of frames */
struct RpClump {
    RwObject        object;                         /* +0x00, the parent is the root frame */
    RwLinkList      atomicList;                     /* +0x08 */
    RwLinkList      lightList;                      /* +0x10 */
    RwLinkList      cameraList;                     /* +0x18 */
    RwLLLink        inWorldLink;                    /* +0x20 */
    RpClumpCallBack callback;                       /* +0x28 */
};                                                  /* 0x2C */

RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callback, void *pData);
RpClump *RpClumpForAllCameras(RpClump *clump, RwCameraCallBack callback, void *pData);
RpClump *RpClumpForAllLights(RpClump *clump, RpLightCallBack callback, void *pData);
RwBool   RpAtomicDestroy(RpAtomic *atomic);
RwBool   RpClumpDestroy(RpClump *clump);
RwInt32  RpAtomicRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32  RpClumpRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32  RpAtomicRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                      RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);
RpWorld *RpAtomicGetWorld(const RpAtomic *atomic);

/* an atomic in a sector, a light in a sector: in one list of each */
typedef struct RpTie {
    RwLLLink       lAtomicInWorldSector;
    RpAtomic      *apAtom;                          /* +0x08 */
    RwLLLink       lWorldSectorInAtomic;            /* +0x0C */
    RpWorldSector *worldSector;                     /* +0x14 */
} RpTie;

typedef struct RpLightTie {
    RwLLLink       lightInWorldSector;
    RpLight       *light;                           /* +0x08 */
    RwLLLink       WorldSectorInLight;              /* +0x0C */
    RpWorldSector *sect;                            /* +0x14 */
} RpLightTie;

/* ---- pipelines (world/pipe/p2/bapipew.c, xbox/wrldpipe.c)--------------------------------------------------------- */

RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData);
RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector);
RwInt32  RpWorldRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32  RpWorldRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                     RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);
RwBool   RpWorldPluginAttach(void);

RwBool      _rpWorldDevicePluginAttach(void);
RwBool      _rpWorldPipelineOpen(void);
void        _rpWorldPipelineClose(void);
RxPipeline *RpWorldSetDefaultSectorPipeline(RxPipeline *pipeline);
RxPipeline *RpAtomicSetDefaultPipeline(RxPipeline *pipeline);
RwBool      _rpCreatePlatformWorldSectorPipelines(void);
void        _rpDestroyPlatformWorldSectorPipelines(void);
RwBool      _rpCreatePlatformAtomicPipelines(void);
void        _rpDestroyPlatformAtomicPipelines(void);

/* ---- lights ------------------------------------------------------------------------------------------------------- */

RwBool  RpLightDestroy(RpLight *light);
RwReal  RpLightGetConeAngle(const RpLight *light);
RwInt32 RpLightRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);

#endif
