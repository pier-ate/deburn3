// View camera update and its texture-projection matrix (config/tu_split.csv tu 551).
#include "cg1/viewcamera.h"
#include "core/rdataconst.h"

// Row by row through CVec4::operator= (what CMatrix's implicit copy would do).
static inline void CopyMatrix(CMatrix &dst, const CMatrix &src)
{
    dst.row[0] = src.row[0];
    dst.row[1] = src.row[1];
    dst.row[2] = src.row[2];
    dst.row[3] = src.row[3];
}

// FUNCTION: 0x001c8870  (NONMATCHING h14d (116 unchanged): 1,676 more forms, 115 at best. h10d 121 -> 116: tx before sy. h6d (121 unchanged): a climb over 2,700 forms of the texture-projection block, 123 at best. f43a (121 unchanged, 14 forms): the game also loads offset.y early (XMM5, right after offset.x) and adds the Dot slot into tx / ty (`addss xmm1,[esp+0xc]`), ours loads the slot; same code (121): `/ -2.0f` for both scales, `tx += Dot; 0.5f - tx`, Dot first in the sum, offset.x / offset.y or the y product read into locals early; worse: sy computed in the second block 138, `-0.5f / (1.0f / x)` 146, ty computed early 140, a CVec2 copy of offset 174, `invWindow * -0.5f` as a CVec2 186; w21c 121 (twin 0x40310 BuildTexProjMatrix uses CVec4 * float, this one the load1 form, so no shape to port): the game reads -0.5f from 0x3B16A4 as a memory operand twice (`mulss xmm0,[k]` for sx, later for sy) and 0.5f from 0x3B1684 once into XMM2; ours loads -0.5 once into a register. Tried: `g_k3B16A4` (extern const, defined in movieplayer.consts.nogl.cpp) and an incomplete-array read `g_k3B16A4a[0]`: same code (LTCG still loads once); also the game loads row2 ([ecx+0x20]) twice (xmm3, then xmm4 for c1 and the final Dot) where ours keeps it in XMM6; convention matches; SSE scheduling differs: the game keeps -0.5f as a memory operand and 0.5f in XMM2)
CMatrix TexProjection(const CMatrix &cam, const CVec2 &offset, const CVec2 &invWindow)
{
    CMatrix r;
    float sy;
    {
        float sx = invWindow.x * -0.5f;
        float tx = 0.5f - sx * offset.x;
        sy = invWindow.y * -0.5f;
        CVec4 c0;
        c0.v = _mm_add_ps(_mm_mul_ps(cam.row[0].v, _mm_load1_ps(&sx)), _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&tx)));
        r.row[0].x = c0.x;
        r.row[1].x = c0.y;
        r.row[2].x = c0.z;
        r.row[3].x = 0.5f - (tx + cam.row[3].Dot(c0));
    }
    {
        float s = sy;
        float ty = offset.y * sy + 0.5f;
        CVec4 c1;
        c1.v = _mm_add_ps(_mm_mul_ps(cam.row[1].v, _mm_load1_ps(&s)), _mm_mul_ps(cam.row[2].v, _mm_load1_ps(&ty)));
        r.row[0].y = c1.x;
        r.row[1].y = c1.y;
        r.row[2].y = c1.z;
        r.row[3].y = 0.5f - (ty + cam.row[3].Dot(c1));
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
