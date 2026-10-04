// render_009 (config/tu_split.csv tu 67, 0x38C60-0x3A840, .CRT$XCU segment 61).
// Projected-light volumes (include/render/lightvolume.h).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include <xtl.h>
#include "render/lightvolume.h"

extern float g_worldTime;               // 0x0060EA20 (debug/entitymgr.h)

// FUNCTION: 0x00038c60
// The box's eight corners: the bottom face min, +z, +x+z, +x, then the top face (+y).
void CLightVolume::SetBox(const CLightBox &box)
{
    CVec4 size = Vec4Sub(box.max, box.min);
    __m128 zero = _mm_setzero_ps();
    corners[0] = box.min;
    CVec4 dx(zero);
    CVec4 dz(zero);
    CVec4 dy(zero);
    dx.x = size.x;
    dy.y = size.y;
    dz.z = size.z;
    corners[1] = Vec4Add(box.min, dz);
    corners[3] = Vec4Add(box.min, dx);
    corners[2] = Vec4Add(corners[1], dx);
    corners[4] = Vec4Add(corners[0], dy);
    corners[5] = Vec4Add(corners[1], dy);
    corners[6] = Vec4Add(corners[2], dy);
    corners[7] = Vec4Add(corners[3], dy);
}

// FUNCTION: 0x0003a740  (NONMATCHING: CMatrix::Rotation (0x11900: axis=EAX, ret slot pushed) has another convention here (header inline outlined with slot in EAX, axis in ECX), and `rotate` lands in DL not BL; real d3d8ltcg now linked and SetStreamSource matches (address-taken in driver); tried: inline_depth(0), row-wise matrix copy)
// In the game the Rotation copy (0x11900) takes the return slot on the stack and the axis in EAX;
// the harness builds it with the slot in EAX and the axis in ECX. `rotate` arrives in BL in the
// game (the caller copies it there) but in DL here, since SetBox leaves EDX alone.
// Sets the volume up for one draw: geometry, range test, an optional spin about z driven by the
// world clock (`spin` turns per second), the type's state, and the vertex stream.
void CLightVolume::Setup(void *vb, int mode, const CLightBox &box, int *type, float nearDist,
                         float farDist, float spin, bool rotate)
{
    vertexBuffer = vb;
    rangeMode = mode;
    nearSq = nearDist;
    farSq = farDist;
    hasMatrix = rotate;
    SetBox(box);
    if (rotate) {
        CVec4 axis;
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
        float radians = g_worldTime * spin * 6.2831855f;
        matrix = CMatrix::Rotation(axis, radians * 57.29578f);
    }
    SetType(type);
    if (*this->type == 9)
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 24);
    else
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 20);
}
