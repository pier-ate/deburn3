// CRenderTarget creation with new rasters, config/tu_split.csv tu 552.
#include "cg1/rendertarget.h"
#include "core/vec2.h"
#include "core/conv.h"

// FUNCTION: 0x001c8c10  (NONMATCHING: the `and esp,-8` frame now matches (esc34: a deleted CVec2, CONV_ALIGN_OBJ; CONV_ALIGN_NEED's double does not realign); left: the RW calls' `add esp,0x38` is scheduled before the m_offset stores (game: after them); tried: the CVec2 as m_offset / aspect+viewScale / dead at top or end, inline SetOffset(const CVec2 &), RW stand-ins without /GL or with CVec2 locals; sv44_07: offsets as `y = x = 0` chain, float zero local, CVec2 local at top/late, offsets before aspect, size stores moved/reordered, CONV_ALIGN_OBJ at top/mid/end, explicit clip-plane statements, raster locals, non-/GL RW stubs; all score 7 or worse; suspect: list-scheduler priority for the esp adjust, not a source shape; best score 7)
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
    m_offsetX = 0.0f;
    m_offsetY = 0.0f;
    m_width  = width;
    m_height = height;
    m_depth  = depth;
}
