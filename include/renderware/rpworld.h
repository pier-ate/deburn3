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

typedef struct RwRGBAReal {
    RwReal red, green, blue, alpha;
} RwRGBAReal;

/* ---- lights (world/balight.c) ------------------------------------------------------------------------------------- */

typedef struct RpLight {
    RwObjectHasFrame object;            /* +0x00 */
    RwReal     radius;                  /* +0x14 */
    RwRGBAReal color;                   /* +0x18 */
    RwReal     minusCosAngle;           /* +0x28, of the cone of a spot light */
    RwLinkList WorldSectorsInLight;     /* +0x2C */
    RwLLLink   inWorld;                 /* +0x34 */
    RwUInt16   lightFrame;              /* +0x3C */
    RwUInt16   pad;                     /* +0x3E */
} RpLight;                              /* 0x40 */

/* ---- materials (world/bamateri.c, bamatlst.c) --------------------------------------------------------------------- */

#define rwID_WORLDPLUGIN    2           /* the pluginId of the world's own pipelines */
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

#define rpGEOMETRYLOCKALL 0x0FFF

RwBool  RpGeometryDestroy(RpGeometry *geometry);
RwInt32 RpGeometryRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 RpGeometryRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);

// EXTERN: 0x001EDD00
void _rpMeshDestroy(RpMeshHeader *mesh);

/* ---- the world and its sectors (world/baworld.c, basector.c) ------------------------------------------------------ */

typedef struct RpPolygon RpPolygon;
typedef struct RpVertexNormal RpVertexNormal;
typedef struct RpClump RpClump;
typedef struct RpWorldSector RpWorldSector;
typedef struct RpWorld RpWorld;

typedef RpWorldSector *(*RpWorldSectorCallBackRender)(RpWorldSector *worldSector);

typedef struct RpSector {
    RwInt32 type;                                   /* < 0: a world sector, else a plane that divides two sectors */
} RpSector;

typedef struct RpPlaneSector {
    RwInt32   type;                                 /* the axis */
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

/* ---- pipelines (world/pipe/p2/bapipew.c, xbox/wrldpipe.c) --------------------------------------------------------- */

RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData);
RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector);
RwInt32  RpWorldRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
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
