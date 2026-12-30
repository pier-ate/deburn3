// Draws the normals of a collision hull, for debugging.
#include <stdio.h>
#include "assets/hulldebug.h"
#include "core/matrix.h"                    // TransformPointsInline

// The triangles of a CHull (assets/hull.h), as far as this file uses it.
struct CDebugMesh
{
    unsigned char *tris;                // +0x00 three vertex indices per triangle
    char           pad04[0x19 - 4];
    unsigned char  numTris;             // +0x19
};

// FUNCTION: 0x00156f20
// Draws each triangle's normal, half a metre long, from its centre (with the triangle number when `labels` is set),
// when the camera is within 50 m.
void __stdcall DrawMeshNormals(CDebugMesh *mesh, const CMatrix *model, const CVec4 *normals,
                               const CVec4 *verts, bool labels)
{
    CCamera *cam = g_cameraHolder->camera;
    CColourF lineColour = { 1.0f, 0.0f, 0.0f, 1.0f };
    CMatrix view;
    view = cam->view.ToMatrix();
    CVec4 d = Vec4Sub(model->row[3], view.row[3]);
    if (LengthSq(d) < 2500.0f) {
        for (unsigned char t = 0; t < mesh->numTris; t++) {
            CVec4 ends[2];
            ends[0] = CVec4(_mm_setzero_ps());
            CVec4 normal;
            normal.v = normals[t].v;
            for (int k = 0; k < 3; k++)
                ends[0] += verts[mesh->tris[t * 3 + k]];
            ends[0] = ends[0] * (1.0f / 3.0f);
            ends[1] = Vec4Add(ends[0], normal * 0.5f);
            TransformPointsInline(model, ends, ends, 2);
            CLine3D line;
            line.a = ends[0];
            line.b = ends[1];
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
