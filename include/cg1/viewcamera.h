// View camera with a texture-projection matrix, src/cg1/render2d/viewcamera.cpp.
// The graphics manager's instances are the same objects as its CRenderTargets (cg1/rendertarget.h); the one at 0x4D6200
// (g_graphicsManager + 0x90) is m_halfViews[0]. Update() is called
// with this=EDI from the frame set-up code (0x134D0, 0x1A6A0, 0x1AD00, 0x20B3F, 0xC093A, 0xC1215).
#ifndef CG1_VIEWCAMERA_H
#define CG1_VIEWCAMERA_H

#include "core/matrix.h"
#include "core/vec2.h"
#include "rw/rwcore.h"

// RwV2d, RwMatrix, RwMatrixUpdate, RwFrameUpdateObjects, RwCameraSetViewWindow and the
// RwCameraGetFrame/RwFrameGetMatrix macros are in include/rw/rwcore.h; Tan in core/maths.h.

// What the camera follows: field of view at +0x10, placement at +0x20.
struct CViewTarget
{
    char     m_pad[0x10];
    float    m_fov;                     // +0x10 degrees
    char     m_pad14[0x0C];
    CQuatPos m_placement;               // +0x20
    class CViewCamera *m_camera;        // +0x40 the camera that follows it
};

// 0x1C8870: the matrix that maps a world point to texture coordinates of the camera's view (with
// `offset` in units of the view window). Column 3 is left unset.
// cam=ECX, invWindow=EDX, return slot and offset on the stack, caller-pop.
CMatrix TexProjection(const CMatrix &cam, const CVec2 &offset, const CVec2 &invWindow);

// The game's camera for a view, on top of RenderWare's: each frame it takes place and field of view from what it follows
// (m_target) and passes them on to m_camera. There are two for the players' views of a race (a
// single player uses the first) and one for the front end.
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
    int          m_pad5C[3];
    CViewTarget *m_target;              // +0x68
    float        m_fov;                 // +0x6C
    float        m_windowScale;         // +0x70
    float        m_aspect;              // +0x74
    int          m_width;               // +0x78 of the picture, in pixels
    int          m_height;              // +0x7C
    int          m_depth;               // +0x80
    float        m_nearClip;            // +0x84
    float        m_farClip;             // +0x88
};

#endif
