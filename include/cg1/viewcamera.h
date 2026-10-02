// View camera with a texture-projection matrix, src/cg1/render2d/movieplayer.cpp (config/tu_split.csv
// tu 551, 0x1C8870-0x1C8C10; the TU name is a placeholder: this is camera code, not movie code).
// The graphics manager's instance is at 0x4D6200 (g_graphicsManager + 0x90). Update() is called
// with this=EDI from the frame set-up code (0x134D0, 0x1A6A0, 0x1AD00, 0x20B3F, 0xC093A, 0xC1215).
#ifndef CG1_VIEWCAMERA_H
#define CG1_VIEWCAMERA_H

#include "core/matrix.h"
#include "core/vec2.h"
#include "rw/rwcore.h"

// ---------------------------------------------------------------------------------------------
// RenderWare pieces used here and not (yet) in rw/rwcore.h; to be merged there.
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

// x87 tangent in inline asm, like Sin/Cos in core/maths.h (fptan pushes 1.0, which is dropped).
// To be merged into core/maths.h.
inline float Tan(float x)
{
    float r;
    __asm fld x
    __asm fptan
    __asm ffree st(0)
    __asm fincstp
    __asm fstp r
    return r;
}

// What the camera follows: field of view at +0x10, placement at +0x20.
struct CViewTarget
{
    char     m_pad[0x10];
    float    m_fov;                     // +0x10 degrees
    char     m_pad14[0x0C];
    CQuatPos m_placement;               // +0x20
};

// 0x1C8870: the matrix that maps a world point to texture coordinates of the camera's view (with
// `offset` in texels of the inverse view window). Column 3 is left unset.
// cam=ECX, invWindow=EDX, return slot and offset on the stack, caller-pop.
CMatrix TexProjection(const CMatrix &cam, const CVec2 &invWindow, const CVec2 &offset);

class CViewCamera
{
public:
    void Update();                      // 0x1C8A60 (this=EDI)

public:
    CMatrix      m_texProj;             // +0x00
    CVec2        m_offset;              // +0x40
    CVec2        m_viewWindow;          // +0x48
    CVec2        m_invWindow;           // +0x50
    RwCamera    *m_camera;              // +0x58
    int          m_5C[3];
    CViewTarget *m_target;              // +0x68
    float        m_fov;                 // +0x6C
    float        m_windowScale;         // +0x70
    float        m_aspect;              // +0x74
};

#endif
