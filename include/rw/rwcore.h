// The part of RenderWare 3.6 (the graphics library, 0x1D7030-0x1F5670) that the game's own code uses, with only the fields it
// touches; the names are RenderWare's where they are known. Its functions are plain C (cdecl).
// RenderWare's own source has its headers in include/renderware/.
#ifndef RW_RWCORE_H
#define RW_RWCORE_H

typedef float          RwReal;
typedef int            RwInt32;
typedef unsigned int   RwUInt32;
typedef unsigned char  RwUInt8;

// A place or direction of three packed floats; the game's own CVec4 has four and must be aligned.
typedef struct RwV3d { RwReal x, y, z; } RwV3d;

struct RwFrame;

// A picture in memory: a texture, the screen, or a depth buffer. Its parent is itself, or the raster whose picture it is a part of.
struct RwRaster
{
    RwRaster      *parent;              // +0x00
    unsigned char *cpPixels;            // +0x04
    unsigned char *palette;             // +0x08
    RwInt32        width;               // +0x0C
    RwInt32        height;              // +0x10
    RwInt32        depth;               // +0x14
    RwInt32        stride;              // +0x18
    short          nOffsetX;            // +0x1C its place in its parent
    short          nOffsetY;            // +0x1E
};

// A view: what it draws into, how wide it sees and how far. Where it stands is in its frame.
struct RwCamera
{
    char      m_pad[4];
    RwFrame  *parentFrame;              // +0x04 (RwObjectGetParent)
    char      m_pad08[0x60 - 8];
    RwRaster *frameBuffer;              // +0x60 (RwCameraSetRaster is a field store in release builds)
    RwRaster *zBuffer;                  // +0x64 (RwCameraSetZRaster)
    RwReal    viewWindowX, viewWindowY; // +0x68 tangent of half the angle of view
    RwReal    recipViewWindowX, recipViewWindowY;   // +0x70
    RwReal    viewOffsetX, viewOffsetY; // +0x78
    RwReal    nearPlane;                // +0x80
    RwReal    farPlane;                 // +0x84
    RwReal    fogPlane;                 // +0x88
    RwReal    zScale, zShift;           // +0x8C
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
RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags);  // 0x001D9420 shows the finished picture
}

// Freeing them, and rasters that are a part of another: CGraphicsManager::FreeViewTargets and SetView (render/viewsetup.cpp).
struct RwRect { RwInt32 x, y, w, h; };
extern "C" {
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect);   // 0x001DE810
RwInt32   RwRasterDestroy(RwRaster *raster);                                // 0x001DE710
RwInt32   RwFrameDestroy(RwFrame *frame);                                   // 0x001DD3A0 (return unused)
RwInt32   RwCameraDestroy(RwCamera *camera);                                // 0x001D94D0
}

// A statement only: in RenderWare the function returns nothing, so the macro's value means nothing.
#define RwCameraSetFrame(camera, frame) ((RwCamera *)_rwObjectHasFrameSetFrame((camera), (frame)))

// Camera view window and frame matrices (from the view camera, cg1/viewcamera.h).
typedef struct RwV2d { RwReal x, y; } RwV2d;

// A frame's axes and place, one per row, as in the game's CMatrix; its padding words are in the place of the w's.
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

// The place of a camera or a model; what hangs on it moves with it.
struct RwFrame
{
    char     m_pad[0x10];
    RwMatrix modelling;                 // +0x10
};

enum { rwMATRIXTYPEORTHONORMAL = 3 };

extern "C" {
RwMatrix *RwMatrixUpdate(RwMatrix *matrix);                                 // 0x001E0640
RwFrame  *RwFrameUpdateObjects(RwFrame *frame);                             // 0x001DD220
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow); // 0x001D9450
}

// rwObjectGetParent / RwFrameGetMatrix (macros in release RenderWare).
#define RwCameraGetFrame(camera) ((camera)->parentFrame)
#define RwFrameGetMatrix(frame)  (&(frame)->modelling)

// ---------------------------------------------------------------------------------------------
// Vectors and RenderWare's Xbox driver.

extern "C" {

// 0x001DBB70: sqrt(x*x + y*y + z*z) of one 12-byte vector, returned on x87. Name from the RW API
// (rwcore.h: `RwReal RwV3dLength(const RwV3d *in)`); the body is the SSE sqrtss version.
RwReal RwV3dLength(const RwV3d *in);

// 0x001DABA0 / 0x001DABD0: RenderWare Xbox driver's cached shader setters. Each compares with the
// current handle (0x0041AAB8 / 0x0041AABC) and only then calls D3DDevice_SetVertexShader /
// D3DDevice_SetPixelShader. 0x001DABC0 returns the current vertex shader. RW names unknown.
void RwXbSetVertexShader(RwUInt32 handle);
void RwXbSetPixelShader(RwUInt32 handle);

// 0x001D7040: gives D3D the dirty render states (list 0x0075DE20) and texture stage states that differ from its own copies
// (0x0035FB58, 0x0035D498), then each stage's texture if it is another than last time. RW name unknown.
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
// The driver itself (include/renderware/rwxbox.h) has 166 render states and 32 types in every one of these arrays; the longer ones
// here only reach up to the next global.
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
