// CRenderTarget creation with new rasters, config/tu_split.csv tu 552.
#include "cg1/rendertarget.h"

// FUNCTION: 0x001c8c10  (NONMATCHING: frame only. The game builds an aligned frame, push ebp / mov ebp,esp / and esp,-8, and reads depth from [ebp+8]; the harness keeps depth in EBP with no alignment. The body, registers and convention match. No aligned local is visible: probably LTCG stack-alignment propagation from the RenderWare callees)
void CRenderTarget::Create(int width, int height, int depth)
{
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
    m_offsetX = 0.0f;
    m_offsetY = 0.0f;
    m_width  = width;
    m_height = height;
    m_depth  = depth;
}
