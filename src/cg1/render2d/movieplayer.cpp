// View camera update and its texture-projection matrix (config/tu_split.csv tu 551).
#include "cg1/viewcamera.h"

// FUNCTION: 0x001c8870  (NONMATCHING: convention matches; SSE scheduling differs: the game keeps -0.5f as a memory operand and 0.5f in XMM2)
CMatrix TexProjection(const CMatrix &cam, const CVec2 &invWindow, const CVec2 &offset)
{
    float sx = invWindow.x * -0.5f;
    float sy = invWindow.y * -0.5f;
    float tx = 0.5f - sx * offset.x;
    CMatrix r;

    CVec4 c0 = Vec4Add(cam.row[0] * sx, cam.row[2] * tx);
    r.row[0].x = c0.x;
    r.row[1].x = c0.y;
    r.row[2].x = c0.z;
    r.row[3].x = 0.5f - (tx + cam.row[3].Dot(c0));

    float ty = offset.y * sy + 0.5f;
    CVec4 c1 = Vec4Add(cam.row[1] * sy, cam.row[2] * ty);
    r.row[0].y = c1.x;
    r.row[1].y = c1.y;
    r.row[2].y = c1.z;
    r.row[3].y = 0.5f - (ty + cam.row[3].Dot(c1));

    r.row[0].z = cam.row[2].x;
    r.row[1].z = cam.row[2].y;
    r.row[2].z = cam.row[2].z;
    r.row[3].z = 0.0f - cam.row[3].Dot(cam.row[2]);
    return r;
}

// FUNCTION: 0x001c8a60  (NONMATCHING: CQuatPos::ToMatrix is now called out of line as in the game (esc1: it is a plain function); remaining: `this` in ESI where the game has EDI (and the matrix pointer in EDI/ESI swapped); tried (esc1): 3 bracketings of the fov product, (fov * 0.5f) * DEG_TO_RAD keeps the two mulss)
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
    mat->pos.z   = m.row[3].z;
    mat->flags   = rwMATRIXTYPEORTHONORMAL;
    RwMatrixUpdate(mat);
    mat->flags   = rwMATRIXTYPEORTHONORMAL;
    RwFrameUpdateObjects(frame);

    float fov = m_target->m_fov;
    float t = Tan((fov * 0.5f) * DEG_TO_RAD);
    m_viewWindow.x = m_windowScale * t;
    m_viewWindow.y = m_viewWindow.x / m_aspect;
    m_invWindow.x  = 1.0f / m_viewWindow.x;
    m_invWindow.y  = 1.0f / m_viewWindow.y;
    RwCameraSetViewWindow(m_camera, (const RwV2d *)&m_viewWindow);
    m_fov = fov;

    m_texProj = TexProjection(m, m_invWindow, m_offset);
}
