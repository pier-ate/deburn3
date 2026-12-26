// CRenderTarget creation with new rasters, config/tu_split.csv tu 552.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"

const float krMovieFadeTime = 0.25f;                                    // no reader found
const float krMovieWaitMs   = 2000.0f;                                  // no reader found

#include "core/consts/smallranges.h"
#include "core/consts/oldnames.h"
#include "cg1/rendertarget.h"
#include "core/vec2.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 572 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants572(float r) { return r * krMovieFadeTime + r * krMovieWaitMs; }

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
