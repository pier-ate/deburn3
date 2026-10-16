// Collision mesh debug drawing (config/tu_split.csv tu 422, 0x156EB0-0x157190).
//
// The CSV row's first function, 0x156EB0, is not a function: it is the tail of 0x156D50
// (assets_004), whose code runs to 0x156F1C. This TU starts at 0x156F20.
#include <stdio.h>
#include "assets/skeldebug.h"
#include "core/matrix.h"                    // TransformPointsInline: the game inlines the SSE asm transform

// A triangle mesh as the debug view sees it (placeholder).
struct CDebugMesh
{
    unsigned char *tris;                // +0x00 three vertex indices per triangle
    char           pad04[0x19 - 4];
    unsigned char  numTris;             // +0x19
};

// FUNCTION: 0x00156f20  (NONMATCHING esc120: the inlined asm transform block (TransformPointsInline, in place on `ends`) and the frame now match; left: the ToMatrix return slot sits below `view` in ours (slot offsets), the CLine3D::Draw stand-in takes this in ESI where the game has EDI; tried: view declared first; best score 88)
// Draws each triangle's normal from its centre (with the triangle number when `labels` is set),
// when the camera is within 50 units.
void __stdcall DrawMeshNormals(CDebugMesh *mesh, const CMatrix *model, const CVec4 *normals,
                               const CVec4 *verts, bool labels)
{
    CColourF lineColour = { 1.0f, 0.0f, 0.0f, 1.0f };
    CMatrix view;
    view =g_cameraHolder->camera->view.ToMatrix();
    CVec4 d = Vec4Sub(model->row[3], view.row[3]);
    if (LengthSq(d) < 2500.0f) {
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        for (unsigned char t = 0; t < mesh->numTris; t++) {
            CVec4 ends[2];
            ends[0] = zero;
            CVec4 n;
            n.v = normals[t].v;
            for (int k = 0; k < 3; k++)
                ends[0] += verts[mesh->tris[t * 3 + k]];
            ends[0] = ends[0] * (1.0f / 3.0f);
            ends[1] = Vec4Add(ends[0], n * 0.5f);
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
