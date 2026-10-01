// Minimal RenderWare 3.6 declarations (cameras and rasters, first used by the engine-services code
// in cg1). RenderWare itself stays as extracted code; its API is plain C (cdecl, arguments
// pushed, caller-pop), even though it sits inside the LTCG image. Only the fields the game
// touches directly are declared. Moved from include/cg1/rwcore.h (header consolidation).
// MERGE ITEM (render): include/rw/rwcore_min.h holds the render side's RW declarations (vectors,
// Xbox driver state caches); the two should become one rwcore.h. The shared typedefs are
// identical, so both headers can be included together meanwhile.
#ifndef RW_RWCORE_H
#define RW_RWCORE_H

typedef float RwReal;
typedef int   RwInt32;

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
}

#define RwCameraSetFrame(camera, frame) ((RwCamera *)_rwObjectHasFrameSetFrame((camera), (frame)))

#endif
