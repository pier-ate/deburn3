// An off-screen render target: a RenderWare camera with its own frame, colour raster and
// z-raster. Built by 0x1C8C10 (new rasters) or 0x1C8CF0 (existing rasters). All of them are members of g_graphicsManager
// (render/graphicsmgr.h): m_fullView (+0x310) and m_halfViews (+0x90, +0x130), made by CreateViewTargets 0x2ECC0, and
// m_sceneTarget (+0x8F0). Callers set m_lodScale = 1.0f right after creating one.
#ifndef CG1_RENDERTARGET_H
#define CG1_RENDERTARGET_H

#include "rw/rwcore.h"

// The same object as CViewCamera (cg1/viewcamera.h), here as the owner of the pictures that are drawn into.
class CRenderTarget
{
public:
    void Create(int width, int height, int depth);              // 0x1C8C10 (this=ESI, EBX, EDI, stack)
    void CreateFromRasters(RwRaster *raster, RwRaster *zRaster); // 0x1C8CF0 (this=ESI, EDI, EBX)

    void SetNearClip(float z) { m_nearClip = z; RwCameraSetNearClipPlane(m_camera, z); }
    void SetFarClip(float z)  { m_farClip = z; RwCameraSetFarClipPlane(m_camera, z); }

public:
    char      m_pad00[0x40];
    float     m_offsetX;                // +0x40
    float     m_offsetY;                // +0x44
    char      m_pad48[0x10];
    RwCamera *m_camera;                 // +0x58
    RwFrame  *m_frame;                  // +0x5C
    RwRaster *m_raster;                 // +0x60
    RwRaster *m_zRaster;                // +0x64
    int       m_target;                     // +0x68 what the camera follows (CViewCamera::m_target)
    int       m_fov;                    // +0x6C a float (CViewCamera::m_fov)
    float     m_viewScale;              // +0x70, 1.0 (CViewCamera::m_windowScale)
    float     m_aspect;                 // +0x74, 4/3
    int       m_width;                  // +0x78
    int       m_height;                 // +0x7C
    int       m_depth;                  // +0x80
    float     m_nearClip;               // +0x84, 0.25
    float     m_farClip;                // +0x88, 2000
    int       m_pad8C;
    float     m_lodScale;                     // +0x90, set to 1.0 by the creators' callers
};

#endif
