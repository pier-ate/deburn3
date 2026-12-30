// The camera that a view is drawn with (CViewCamera, cg1/viewcamera.h): its per-frame update and its texture-projection
// matrix.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "cg1/viewcamera.h"
#include "core/conv.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krMovieLevelLeft   = 0.6f;                                  // the constants of the movie player's file: no reader found
const float krMovieLevelRight  = 0.6f;
const float krMovieVolume      = 1.0f;
const float krMovieBrightness  = 1.0f;
const float krMovieMargin      = 8.0f;
const float krMovieLine        = 2.0f;
const float krMovieLabelWidth  = 120.0f;
const float krMovieLabelHeight = 12.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants571(float r) { return r * krMovieLevelLeft + r * krMovieLevelRight + r * krMovieVolume + r * krMovieBrightness + r * krMovieMargin + r * krMovieLine + r * krMovieLabelWidth + r * krMovieLabelHeight; }

// Row by row through CVec4::operator= (what CMatrix's implicit copy would do).
static inline void CopyMatrix(CMatrix &dst, const CMatrix &src)
{
    dst.row[0] = src.row[0];
    dst.row[1] = src.row[1];
    dst.row[2] = src.row[2];
    dst.row[3] = src.row[3];
}

// TexProjection's copy of the offset. It must have a constructor, and must not be a CVec2: such an 8-aligned object makes the
// caller CViewCamera::Update (0x1C8A60) keep its calls aligned in the whole-program link.
struct STexOffset
{
    float x, y;
    __forceinline STexOffset(float ax, float ay) { x = ax; y = ay; }
};

// FUNCTION: 0x001c8870
// The matrix from world space to the texture coordinates of what the camera sees (0x40310 does the same).
// The order of the locals, the named scalars whose addresses are taken and `* one` must stay as they are.
CMatrix TexProjection(const CMatrix &cam, const CVec2 &offset, const CVec2 &invWindow)
{
    CMatrix result;
    float one = 1.0f;                       // ONLY-MATCHING: `v * one` makes no instruction
    STexOffset origin(offset.x, offset.y);
    // ONLY-MATCHING: the constant is -0.5f; both products must read it volatile, or it is kept in a register.
    float sx = *(const MATCH_VOLATILE float *)&invWindow.x * *(const MATCH_VOLATILE float *)&kMinusHalf;
    float sy = *(const MATCH_VOLATILE float *)&invWindow.y * *(const MATCH_VOLATILE float *)&kMinusHalf;
    CVec4 axis;                             // the column of the result that is being made
    float kx = sx;
    float tx = 0.5f - (sx * one) * origin.x;
    {
        float kt = tx;
        __m128 ahead = _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&kt));
        axis.v = _mm_mul_ps(cam.row[0].v, _mm_load1_ps(&kx));
        axis.v = _mm_add_ps(axis.v, ahead);
    }
    result.row[0].x = axis.x;
    result.row[1].x = axis.y;
    result.row[2].x = axis.z;
    {
        float d = cam.row[3].Dot(axis);
        float t = tx * one;
        result.row[3].x = 0.5f - (t + d);
    }
    float ty = origin.y * sy + 0.5f;
    {
        float ky = sy;
        float kt = ty;
        __m128 ahead = _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&kt));
        axis.v = _mm_mul_ps(cam.row[1].v, _mm_load1_ps(&ky));
        axis.v = _mm_add_ps(axis.v, ahead);
    }
    result.row[0].y = axis.x;
    result.row[1].y = axis.y;
    result.row[2].y = axis.z;
    {
        float d = cam.row[3].Dot(axis);
        float t = ty * one;
        result.row[3].y = 0.5f - (t + d);
    }
    result.row[0].z = cam.row[2].x;
    result.row[1].z = cam.row[2].y;
    result.row[2].z = cam.row[2].z;
    result.row[3].z = 0.0f - cam.row[3].Dot(cam.row[2]);
    return result;
}

// FUNCTION: 0x001c8a60
// Puts the camera's placement and field of view into its RenderWare camera and works out its texture projection. The
// locals w and h, the reference `inv` and the pointer copies tmp0 and tmp1 must stay.
void CViewCamera::Update()
{
    CMatrix m;
    m = m_target->m_placement.ToMatrix();

    RwFrame  *frame = RwCameraGetFrame(m_camera);
    RwMatrix *mat   = RwFrameGetMatrix(frame);
    mat->right.x = m.row[0].x;
    mat->right.y = m.row[0].y;
    mat->right.z = m.row[0].z;
    mat->up.x    = m.row[1].x;
    mat->up.y    = m.row[1].y;
    mat->up.z    = m.row[1].z;
    mat->at.x    = m.row[2].x;
    mat->at.y    = m.row[2].y;
    mat->at.z    = m.row[2].z;
    mat->pos.x   = m.row[3].x;
    mat->pos.y   = m.row[3].y;
    RwMatrix *tmp0 = mat;
    mat->pos.z   = m.row[3].z;
    RwMatrix *tmp1 = tmp0;
    tmp1->flags  = rwMATRIXTYPEORTHONORMAL;
    RwMatrixUpdate(mat);
    mat->flags   = rwMATRIXTYPEORTHONORMAL;
    RwFrameUpdateObjects(frame);

    float fov = m_target->m_fov;
    float w = Tan((fov * 0.5f) * DEG_TO_RAD) * m_windowScale;
    m_viewWindow.x = w;
    float h = w / m_aspect;
    m_viewWindow.y = h;
    CVec2 &inv = m_invWindow;
    inv.x = 1.0f / w;
    inv.y = 1.0f / h;
    RwCameraSetViewWindow(m_camera, (const RwV2d *)&m_viewWindow);
    m_fov = fov;

    CopyMatrix(m_texProj, TexProjection(m, m_offset, inv));
}
