// CRenderTarget creation on existing rasters, config/tu_split.csv tu 553.
#include "cg1/rendertarget.h"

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
