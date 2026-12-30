/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: what the platform's world pipelines share (world/pipe/p2/xbox).
 *
 * Written from the game's code. The structures' names are the public ones where the 3.x interface for Xbox is known to have them
 * (RxXboxResEntryHeader, RxXboxInstanceData); functions starting with _rpXb / _rxXb are named after what they do.
 */
#ifndef RENDERWARE_RPXBOX_H
#define RENDERWARE_RPXBOX_H

#include "rwxbox.h"
#include "rpworld.h"

/* ---- vertex formats (xbvtxfmt.c) ---------------------------------------------------------------------------------- */

/* how a position, a normal or a set of texture coordinates is stored in the vertex buffer */
typedef enum RpXbVertexComponent {
    rpXBCOMPONENTNONE = 0,
    rpXBCOMPONENTBYTE,                      /* 0 .. 1 as 0 .. 255 */
    rpXBCOMPONENTSHORT,                     /* whole numbers */
    rpXBCOMPONENTNORMSHORT,                 /* -1 .. 1 */
    rpXBCOMPONENTNORMPACKED,                /* -1 .. 1, three in 32 bits */
    rpXBCOMPONENTFLOAT
} RpXbVertexComponent;

/* the plugin data of a geometry and of a world; 0: not chosen yet */
#pragma pack(push, 1)
typedef union RpXbVertexFormat {
    RwUInt32 all;
    struct {
        RwUInt8  position : 4;              /* RpXbVertexComponent */
        RwUInt8  normal : 4;
        RwUInt16 texCoords;                 /* 4 bits each for four sets */
        RwUInt8  preLit : 1;
        RwUInt8  tangents : 3;              /* the set they are made from, counted from 1; 0: none */
        RwUInt8  unused : 4;
    } part;
} RpXbVertexFormat;
#pragma pack(pop)

#define rpXBMAXTEXCOORDS 4
#define RpXbVertexFormatTexCoord(format, i) (((format)->part.texCoords >> ((i) * 4)) & 0xF)
#define RpXbVertexFormatSetTexCoordMacro(format, i, component)                                      \
    ((format)->part.texCoords = (RwUInt16)(((format)->part.texCoords & ~(0xF << ((i) * 4))) | ((component) << ((i) * 4))))

/* ---- the instance of an object: a resource entry with this behind it (xbpipe.c) ------------------------------------ */

typedef struct RxXboxInstanceData {
    RwUInt32    minVert;
    RwInt32     numVertices;                /* +0x04 */
    RwInt32     numIndices;                 /* +0x08 */
    RxVertexIndex *indexBuffer;             /* +0x0C */
    RpMaterial *material;                   /* +0x10 */
    DWORD       vertexShader;               /* +0x14 */
} RxXboxInstanceData;                       /* 0x18 */

typedef struct RxXboxResEntryHeader {
    RwInt32  size;                          /* of all behind the entry's own head */
    RwUInt16 serialNumber;                  /* +0x04, of the mesh it was made from */
    RwUInt16 numMeshes;
    D3DPRIMITIVETYPE primType;              /* +0x08 */
    RwInt32  numVertices;                   /* +0x0C */
    RwInt32  stride;                        /* +0x10 */
    D3DVertexBuffer *vertexBuffer;          /* +0x14 */
    RwBool   vertexAlpha;                   /* +0x18, a vertex colour is not opaque */
    RxXboxInstanceData *begin;              /* +0x1C */
    RxXboxInstanceData *end;                /* +0x20 */
} RxXboxResEntryHeader;                     /* 0x24, the instances follow */

typedef struct RxXboxResEntry {
    RwResEntry           entry;
    RxXboxResEntryHeader header;            /* +0x18 */
} RxXboxResEntry;                           /* 0x3C */

/* the callbacks of an "all in one" node: its private data */
typedef RwBool (*RxXboxAllInOneInstanceCallBack)(void *object, RxXboxResEntryHeader *header, RwBool reinstance);
typedef RwBool (*RxXboxAllInOneReinstanceCallBack)(void *object, RxXboxResEntryHeader *header);
typedef void (*RxXboxAllInOneLightingCallBack)(void *object);
/* type: rpATOMIC, or 0xFF for a world sector */
typedef void (*RxXboxAllInOneRenderCallBack)(RxXboxResEntryHeader *header, void *object, RwUInt8 type, RwUInt32 flags);

typedef struct RxXboxAllInOneData {
    RxXboxAllInOneInstanceCallBack   instance;
    RxXboxAllInOneReinstanceCallBack reinstance;
    RxXboxAllInOneLightingCallBack   lighting;
    RxXboxAllInOneRenderCallBack     render;
} RxXboxAllInOneData;                       /* 0x10 */

// EXTERN: 0x001F4AA0
void _rxXbResEntryDestroyNotify(RwResEntry *repEntry);
// EXTERN: 0x001F4B40
RxXboxResEntry *_rxXbInstance(void *object, void *owner, RwResEntry **ownerRef, RpMeshHeader *mesh, RwInt32 numVertices,
                              RxXboxAllInOneInstanceCallBack instance, RwBool ownMemory);

// EXTERN: 0x001F3D30
RxNodeDefinition *RxNodeDefinitionGetXboxWorldSectorAllInOne(void);
// EXTERN: 0x001F4A40
RxNodeDefinition *RxNodeDefinitionGetXboxAtomicAllInOne(void);

/* ---- the rest of xbvtxfmt.c --------------------------------------------------------------------------------------- */

// EXTERN: 0x001F3870
RwBool _rpXbVertexFormatPluginAttach(void);
// EXTERN: 0x001F16A0
RwInt32 _rpXbVertexComponentSize(RwUInt32 component, RwInt32 number);
/* three floats each; the bytes one vertex takes */
// EXTERN: 0x001F1770
RwInt32 _rpXbInstanceV3d(RwUInt32 component, void *mem, const RwV3d *source, RwInt32 numVertices, RwInt32 stride);
/* the same from two morph targets */
// EXTERN: 0x001F1E00
RwInt32 _rpXbInstanceMorphedV3d(RwUInt32 component, void *mem, const RwV3d *start, const RwV3d *end, RwReal scale,
                                RwInt32 numVertices, RwInt32 stride);
// EXTERN: 0x001F2340
RwInt32 _rpXbInstanceTexCoords(RwUInt32 component, void *mem, const RwTexCoords *source, RwInt32 numVertices, RwInt32 stride);
/* TRUE: a colour is not opaque */
// EXTERN: 0x001F2540
RwBool _rpXbInstanceColors(void *mem, const RwRGBA *source, RwInt32 numVertices, RwInt32 stride);
// EXTERN: 0x001F31D0
RpXbVertexFormat *RpXbGeometryGetVertexFormat(RpGeometry *geometry);
// EXTERN: 0x001F31E0
RpXbVertexFormat *RpXbWorldGetVertexFormat(RpWorld *world);
// EXTERN: 0x001F34F0
RwBool _rpXbInstanceVertices(RpXbVertexFormat *format, RwUInt32 flags, RxXboxResEntryHeader *header, const RwV3d *positions,
                             const RwV3d *normals, const RpVertexNormal *packedNormals, const RwRGBA *preLitLum,
                             RwInt32 numTexCoordSets, RwTexCoords **texCoords, RwUInt32 changed);

/* ---- lights (xblights.c) ------------------------------------------------------------------------------------------- */

/* the ambient colour and, if `directional`, the directional lights that have one of the flags; TRUE: there was a light */
// EXTERN: 0x001F3D40
RwBool _rpXbLightsSetGlobal(RwInt32 *numLights, RwUInt32 lightFlags, RwBool directional);
/* one light with a place; FALSE: of an unknown kind */
// EXTERN: 0x001F3FC0
RwBool _rpXbLightSetLocal(RpLight *light, RwInt32 *numLights);
/* turns the device's lights on or off until numLights of them are on; enable FALSE: all off, and D3DRS_LIGHTING too */
// EXTERN: 0x001F4150
void _rwXbLightsEnable(RwInt32 numLights, RwBool enable);

/* ---- drawing (xbrender.c) and materials' pixel shaders (xbpixelshader.c) ------------------------------------------- */

/* GLOBAL: 0x0041B3E8 */
extern RwInt32 _rpXbMaterialPixelShaderOffset;
// EXTERN: 0x001F3A60
RwBool _rpXbPixelShaderPluginAttach(void);
// EXTERN: 0x001F3940
void _rpXbPixelShaderClose(void);
// EXTERN: 0x001F5190
void _rxXbDefaultRender(RxXboxResEntryHeader *header, void *object, RwUInt8 type, RwUInt32 flags);

#endif
