// View camera update and its texture-projection matrix (config/tu_split.csv tu 551).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
#include "cg1/viewcamera.h"
#include "core/conv.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order (row 571 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// g1: TexProjection's copy of the offset goes through a constructor (89 without one), but not in a CVec2: that 8-aligned
// object made the caller CViewCamera::Update keep its calls aligned in the whole-program link (0x1C8A60, link 17).
struct STexOffset
{
    float x, y;
    __forceinline STexOffset(float ax, float ay) { x = ax; y = ay; }
};

// FUNCTION: 0x001c8870  (MATCH, m10v 93 -> 0, 194 forms. In the order they were found: the two uses of -0.5f through two symbols (93 -> 85); the
// distance read first and `t = tx * one` behind it, in both columns (`addss tx,[slot]`, the instruction count is then right); offset copied
// into a CVec2 of its own in front of the scales, ty computed only for the second column (-> 27); each column's two scalars in named
// locals whose address _mm_load1_ps takes, the scale first (-> 19); kx set before tx and `(sx * one)` in tx (-> 2, only the constant's
// address left); one product read through volatile, with a plain read the constant goes into a register (15). Older notes: 93; m5c unchanged, ~55 forms: only both -0.5f factors read from the pool through volatile give 90;
// the offsets read early 101-116 (the game loads offset.x and offset.y one after the other, and the first product goes into
// sx's register, ours into offset.x's), 0.5f from the pool 103-109, the sums in helpers or equal arms 103-151. i2p 116 -> 93: all four scale / offset factors first, then one vector `c` for both columns
// with the look axis' product moved out of it, as in the matched twin 0x40310: row 2 is loaded again for the second column, as in
// the game. ~20,000 climbed forms (micro.py) end at 93. Left: the game reads offset.y right after offset.x (one more live register, so
// -0.5 stays a memory operand twice) and adds the Dot result's slot into tx / ty. History: h14d (116 unchanged): 1,676 more forms, 115 at best. h10d 121 -> 116: tx before sy. h6d (121 unchanged): a climb over 2,700 forms of the texture-projection block, 123 at best. f43a (121 unchanged, 14 forms): the game also loads offset.y early (XMM5, right after offset.x) and adds the Dot slot into tx / ty (`addss xmm1,[esp+0xc]`), ours loads the slot; same code (121): `/ -2.0f` for both scales, `tx += Dot; 0.5f - tx`, Dot first in the sum, offset.x / offset.y or the y product read into locals early; worse: sy computed in the second block 138, `-0.5f / (1.0f / x)` 146, ty computed early 140, a CVec2 copy of offset 174, `invWindow * -0.5f` as a CVec2 186; w21c 121 (twin 0x40310 BuildTexProjMatrix uses CVec4 * float, this one the load1 form, so no shape to port): the game reads -0.5f from 0x3B16A4 as a memory operand twice (`mulss xmm0,[k]` for sx, later for sy) and 0.5f from 0x3B1684 once into XMM2; ours loads -0.5 once into a register. Tried: `g_k3B16A4` (extern const, defined in movieplayer.consts.nogl.cpp) and an incomplete-array read `g_k3B16A4a[0]`: same code (LTCG still loads once); also the game loads row2 ([ecx+0x20]) twice (xmm3, then xmm4 for c1 and the final Dot) where ours keeps it in XMM6; convention matches; SSE scheduling differs: the game keeps -0.5f as a memory operand and 0.5f in XMM2)
CMatrix TexProjection(const CMatrix &cam, const CVec2 &offset, const CVec2 &invWindow)
{
    CMatrix r;
    float one = 1.0f;                       // matching: `v * one` gives v a new number, no instruction (rules 72 / 111)
    STexOffset o(offset.x, offset.y);
    // matching: the game reads the constant (-0.5f) from memory for both products; without the volatile reads it is kept in
    // a register. g1: volatile in BOTH products: in the whole-program link a plain read is folded to a literal of its own,
    // a second address for the game's one (link 2).
    float sx = *(const MATCH_VOLATILE float *)&invWindow.x * *(const MATCH_VOLATILE float *)&g_k3B16A4;
    float sy = *(const MATCH_VOLATILE float *)&invWindow.y * *(const MATCH_VOLATILE float *)&g_k3B16A4;
    CVec4 c;
    float kx = sx;
    float tx = 0.5f - (sx * one) * o.x;
    {
        float kt = tx;
        __m128 h = _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&kt));
        c.v = _mm_mul_ps(cam.row[0].v, _mm_load1_ps(&kx));
        c.v = _mm_add_ps(c.v, h);
    }
    r.row[0].x = c.x;
    r.row[1].x = c.y;
    r.row[2].x = c.z;
    {
        float d = cam.row[3].Dot(c);
        float t = tx * one;
        r.row[3].x = 0.5f - (t + d);
    }
    float ty = o.y * sy + 0.5f;
    {
        float ky = sy;
        float kt = ty;
        __m128 h = _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&kt));
        c.v = _mm_mul_ps(cam.row[1].v, _mm_load1_ps(&ky));
        c.v = _mm_add_ps(c.v, h);
    }
    r.row[0].y = c.x;
    r.row[1].y = c.y;
    r.row[2].y = c.z;
    {
        float d = cam.row[3].Dot(c);
        float t = ty * one;
        r.row[3].y = 0.5f - (t + d);
    }
    r.row[0].z = cam.row[2].x;
    r.row[1].z = cam.row[2].y;
    r.row[2].z = cam.row[2].z;
    r.row[3].z = 0.0f - cam.row[3].Dot(cam.row[2]);
    return r;
}

// FUNCTION: 0x001c8a60
// (ddc port: w/h locals, `inv` reference, tmp0/tmp1 pointer copies place the RwMatrixUpdate push, CopyMatrix places the add esp;
// TexProjection takes (cam, offset, invWindow) so invWindow lands in EDX)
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_2dTextSlant = StartValue(0.6f);                  // 0x00752F70
// ==== end of data ====
