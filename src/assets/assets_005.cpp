// Collision mesh debug drawing (config/tu_split.csv tu 422, 0x156EB0-0x157190).
//
// The CSV row's first function, 0x156EB0, is not a function: it is the tail of 0x156D50
// (assets_004), whose code runs to 0x156F1C. This TU starts at 0x156F20.
#include <stdio.h>
#include "assets/skeldebug.h"

// A triangle mesh as the debug view sees it (placeholder).
struct CDebugMesh
{
    unsigned char *tris;                // +0x00 three vertex indices per triangle
    char           pad04[0x19 - 4];
    unsigned char  numTris;             // +0x19
};

// FUNCTION: 0x00156f20  (NONMATCHING: first draft; aligned frame and callee conventions unverified)
// Draws each triangle's normal from its centre (with the triangle number when `labels` is set),
// when the camera is within 50 units.
void __stdcall DrawMeshNormals(CDebugMesh *mesh, const CMatrix *model, const CVec4 *normals,
                               const CVec4 *verts, bool labels)
{
    CColourF lineColour = { 1.0f, 0.0f, 0.0f, 1.0f };
    CMatrix view = g_cameraHolder->camera->view.ToMatrix();
    CVec4 d;
    d.v = _mm_sub_ps(model->row[3].v, view.row[3].v);
    d.v = _mm_mul_ps(d.v, d.v);
    if (d.x + d.y + d.z < 2500.0f) {
        __m128 third = _mm_set1_ps(1.0f / 3.0f);
        __m128 half = _mm_set1_ps(0.5f);
        for (unsigned char t = 0; t < mesh->numTris; t++) {
            CVec4 ends[2];
            ends[0].v = _mm_setzero_ps();
            for (int k = 0; k < 3; k++)
                ends[0].v = _mm_add_ps(ends[0].v, verts[mesh->tris[t * 3 + k]].v);
            ends[0].v = _mm_mul_ps(ends[0].v, third);
            ends[1].v = _mm_add_ps(ends[0].v, _mm_mul_ps(normals[t].v, half));
            CLine3D line;
            for (int k = 0; k < 2; k++) {
                const CVec4 &p = ends[k];
                (&line.a)[k].v = _mm_add_ps(_mm_add_ps(_mm_add_ps(
                    _mm_mul_ps(_mm_set1_ps(p.x), model->row[0].v), model->row[3].v),
                    _mm_mul_ps(_mm_set1_ps(p.y), model->row[1].v)),
                    _mm_mul_ps(_mm_set1_ps(p.z), model->row[2].v));
            }
            line.Draw(&lineColour);
            if (labels) {
                CColourF textColour = { 1.0f, 1.0f, 1.0f, 1.0f };
                char text[12];
                sprintf(text, "%d", t);
                ((CText3D *)&line.a)->Draw(&g_debugFont, text, &view, 0.05f, &textColour);
            }
        }
    }
}
