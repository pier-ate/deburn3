// View-frustum planes built from a camera matrix (src/cg1/math/geometry.cpp).
//
// 0x1AF280 fills a CFrustumPlanes from the camera's world matrix, its view window and the near and
// far distances. The drawing of the cars' reflections (render/viewrender.cpp, 0x3FC28 and 0x400CC) passes 0.1f and 200.0f; the crash
// camera (race/crashcamera.cpp, 0x166311, 0x166671 and 0x166E53), which looks for the crashed cars that a shot would show, passes
// the near and far clip of the view.
#ifndef CG1_FRUSTUM_H
#define CG1_FRUSTUM_H

#include "core/matrix.h"
#include "core/vec2.h"

// A plane as four floats (normal xyz, distance); copied with integer moves.
struct SPlane
{
    float x, y, z, d;
};

// Far and near planes, then the four side planes transposed (structure of arrays) so that a
// point can be tested against all four with SSE.
struct CFrustumPlanes
{
    SPlane m_far;           // +0x00
    SPlane m_near;          // +0x10
    float  m_nx[4];         // +0x20
    float  m_ny[4];         // +0x30
    float  m_nz[4];         // +0x40
    float  m_d[4];          // +0x50
};

void BuildFrustumPlanes(CFrustumPlanes *out, const CMatrix &cam, const CVec2 &window,
                        const CVec2 &offset, float nearDist, float farDist);

#endif
