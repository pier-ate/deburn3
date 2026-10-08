// Minimal RenderWare 3.6 declarations. The game links an internal RW 3.6 build with no matching
// SDK, so only what decompiled code uses is declared, with RW's real names where the evidence
// supports them. RenderWare itself stays as extracted code (0x1D7030-0x20F9AE); its API is plain C
// (cdecl, arguments pushed, caller-pop), even though it sits inside the LTCG image. Only the
// fields the game touches directly are declared.
// One header for what used to be include/cg1/rwcore.h (cameras and rasters, from the cg1
// engine-services code) and include/rw/rwcore_min.h (vectors and the Xbox driver's state caches,
// from the render TUs).
#ifndef RW_RWCORE_H
#define RW_RWCORE_H

typedef float          RwReal;
typedef int            RwInt32;
typedef unsigned int   RwUInt32;
typedef unsigned char  RwUInt8;

typedef struct RwV3d { RwReal x, y, z; } RwV3d;

struct RwFrame;

struct RwRaster
{
    RwRaster      *parent;              // +0x00
    unsigned char *cpPixels;            // +0x04
    unsigned char *palette;             // +0x08
    RwInt32        width;               // +0x0C
    RwInt32        height;              // +0x10
    RwInt32        depth;               // +0x14
};

struct RwCamera
{
    char      m_pad[0x60];
    RwRaster *frameBuffer;              // +0x60 (RwCameraSetRaster is a field store in release builds)
    RwRaster *zBuffer;                  // +0x64 (RwCameraSetZRaster)
};

enum RwRasterType
{
    rwRASTERTYPEZBUFFER = 0x01,
    rwRASTERTYPECAMERA  = 0x02
};

extern "C" {
RwCamera *RwCameraCreate(void);                                             // 0x001D9510
RwFrame  *RwFrameCreate(void);                                              // 0x001DD160
void     *_rwObjectHasFrameSetFrame(void *object, RwFrame *frame);          // 0x001E0900
RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags);  // 0x001DE870
RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip);      // 0x001D92A0
RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip);        // 0x001D9360
RwCamera *RwCameraBeginUpdate(RwCamera *camera);                            // 0x001D9290
RwCamera *RwCameraEndUpdate(RwCamera *camera);                              // 0x001D9280
}

// Raster/frame/camera teardown and sub-rasters (radialblur 0x2EE70 / 0x2F380).
struct RwRect { RwInt32 x, y, w, h; };
extern "C" {
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect);   // 0x001DE810
RwInt32   RwRasterDestroy(RwRaster *raster);                                // 0x001DE710
RwInt32   RwFrameDestroy(RwFrame *frame);                                   // 0x001DD3A0 (return unused)
RwInt32   RwCameraDestroy(RwCamera *camera);                                // 0x001D94D0
}

#define RwCameraSetFrame(camera, frame) ((RwCamera *)_rwObjectHasFrameSetFrame((camera), (frame)))

// Camera view window and frame matrices (from the view camera, cg1/viewcamera.h).
typedef struct RwV2d { RwReal x, y; } RwV2d;

struct RwMatrix
{
    RwV3d    right;                     // +0x00
    RwUInt32 flags;                     // +0x0C
    RwV3d    up;                        // +0x10
    RwUInt32 pad1;
    RwV3d    at;                        // +0x20
    RwUInt32 pad2;
    RwV3d    pos;                       // +0x30
    RwUInt32 pad3;
};

enum { rwMATRIXTYPEORTHONORMAL = 3 };

extern "C" {
RwMatrix *RwMatrixUpdate(RwMatrix *matrix);                                 // 0x001E0640
RwFrame  *RwFrameUpdateObjects(RwFrame *frame);                             // 0x001DD220
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow); // 0x001D9450
}

// rwObjectGetParent / RwFrameGetMatrix (macros in release RenderWare).
#define RwCameraGetFrame(camera) (*(RwFrame **)((char *)(camera) + 4))
#define RwFrameGetMatrix(frame)  ((RwMatrix *)((char *)(frame) + 0x10))

// ---------------------------------------------------------------------------------------------
// Vectors and the RenderWare Xbox driver (from the render TUs).

extern "C" {

// 0x001DBB70: sqrt(x*x + y*y + z*z) of one 12-byte vector, returned on x87. Name from the RW API
// (rwcore.h: `RwReal RwV3dLength(const RwV3d *in)`); the body is the SSE sqrtss version.
RwReal RwV3dLength(const RwV3d *in);

// 0x001DABA0 / 0x001DABD0: RenderWare Xbox driver's cached shader setters. Each compares with the
// current handle (0x0041AAB8 / 0x0041AABC) and only then calls D3DDevice_SetVertexShader /
// D3DDevice_SetPixelShader. 0x001DABC0 returns the current vertex shader. RW names unknown.
void RwXbSetVertexShader(RwUInt32 handle);
void RwXbSetPixelShader(RwUInt32 handle);

// 0x001D7040: applies the dirty render states (list 0x0075DE20) that differ from D3D's own copy
// (0x0035FB58) through D3DDevice_SetRenderState. RW name unknown.
void RwXbFlushRenderStates();

}

// ---------------------------------------------------------------------------------------------
// RenderWare Xbox driver: deferred D3D state caches. Setting a state stores the value and, the
// first time the state changes before a flush, appends it to a dirty list; the driver applies the
// list before drawing. Game code sets them through header inlines/macros, so they appear inlined
// everywhere (e.g. 0x43020). The RW names of these globals and setters are not known; the names
// here are descriptive. Addresses:
//   render states:        value 0x0075D4A0, dirty flag 0x0075DB80, list 0x0075DE20, count 0x0075DB60
//   texture stage states: value 0x0075D740 [type][stage], dirty 0x0075D960 [type][stage],
//                         list 0x0075D2A0 [n][stage], count 0x0075D940 [stage]
//   0x0075DB70 [4]: per-stage texture (cleared without a D3D call by 0x43280)
extern "C" {
extern RwUInt32 g_rwXbRenderState[168];          // 0x0075D4A0
extern RwUInt32 g_rwXbRenderStateDirty[168];     // 0x0075DB80
extern RwUInt32 g_rwXbRenderStateList[168];      // 0x0075DE20
extern RwInt32  g_rwXbRenderStateNumDirty;       // 0x0075DB60
extern RwUInt32 g_rwXbStageState[34][4];         // 0x0075D740
extern RwUInt32 g_rwXbStageStateDirty[32][4];    // 0x0075D960
extern RwUInt32 g_rwXbStageStateList[106][4];    // 0x0075D2A0
extern RwInt32  g_rwXbStageStateNumDirty[4];     // 0x0075D940
extern void    *g_rwXbStageTexture[4];
}

inline void RwXbSetRenderState(RwUInt32 state, RwUInt32 value)
{
    if (!g_rwXbRenderStateDirty[state]) {
        g_rwXbRenderStateDirty[state] = 1;
        g_rwXbRenderStateList[g_rwXbRenderStateNumDirty] = state;
        g_rwXbRenderStateNumDirty++;
    }
    g_rwXbRenderState[state] = value;
}

inline void RwXbSetStageState(RwUInt32 stage, RwUInt32 type, RwUInt32 value)
{
    if (!g_rwXbStageStateDirty[type][stage]) {
        g_rwXbStageStateDirty[type][stage] = 1;
        g_rwXbStageStateList[g_rwXbStageStateNumDirty[stage]++][stage] = type;
    }
    g_rwXbStageState[type][stage] = value;
}

#endif
