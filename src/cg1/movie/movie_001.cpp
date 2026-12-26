// CRenderTarget creation with new rasters, config/tu_split.csv tu 552.
#include "cg1/rendertarget.h"
#include "core/vec2.h"
#include "core/conv.h"

// The `and esp,-8` frame comes from a deleted CVec2 (esc34, CONV_ALIGN_OBJ). The offset pair is written
// through a float pointer: plain member stores let the scheduler put the calls' `add esp,0x38` before them.
// FUNCTION: 0x001c8c10
void CRenderTarget::Create(int width, int height, int depth)
{
    CONV_ALIGN_OBJ();
    m_camera = RwCameraCreate();
    m_frame  = RwFrameCreate();
    RwCameraSetFrame(m_camera, m_frame);
    m_68 = 0;
    m_raster  = RwRasterCreate(width, height, depth, rwRASTERTYPECAMERA);
    m_zRaster = RwRasterCreate(width, height, 0, rwRASTERTYPEZBUFFER);
    m_camera->frameBuffer = m_raster;
    m_camera->zBuffer     = m_zRaster;
    SetNearClip(0.25f);
    SetFarClip(2000.0f);
    m_aspect    = 4.0f / 3.0f;
    m_viewScale = 1.0f;
    float *offset = &m_offsetX;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    m_width  = width;
    m_height = height;
    m_depth  = depth;
}

// ---- movie_002.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x001c8cf0
void CRenderTarget::CreateFromRasters(RwRaster *raster, RwRaster *zRaster)
{
    m_camera = RwCameraCreate();
    m_frame  = RwFrameCreate();
    RwCameraSetFrame(m_camera, m_frame);
    m_68 = 0;
    m_camera->frameBuffer = raster;
    m_camera->zBuffer     = zRaster;
    m_raster  = raster;
    m_zRaster = zRaster;
    SetNearClip(0.25f);
    SetFarClip(2000.0f);
    m_aspect    = 4.0f / 3.0f;
    m_viewScale = 1.0f;
    m_offsetX = 0.0f;
    m_offsetY = 0.0f;
    m_width  = raster->width;
    m_height = raster->height;
    m_depth  = raster->depth;
}
