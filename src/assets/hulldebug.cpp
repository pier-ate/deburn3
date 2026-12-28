// Draws the edges of a collision hull (CHull, assets/hull.h), for debugging. The only caller, CDebugDisplay::DrawBodyHulls, passes
// the hulls of the cars and the traffic.
#include <stdio.h>
#include "assets/hulldebug.h"

// FUNCTION: 0x00156d50
// Draws each edge as a green line (with the numbers of its two vertices when `labels` is set), when the camera
// is within 50 m of the body.
void CHull::DrawDebug(const CMatrix *model, bool labels)
{
    CColourF lineColour = { 0.0f, 1.0f, 0.0f, 1.0f };
    CColourF textColour = { 1.0f, 1.0f, 0.0f, 1.0f };
    CVec4 pose[22];
    TransformPointsSSE(model, pose, (const CVec4 *)verts, numVerts);
    CMatrix view;
    CCamera *cam = g_cameraHolder->camera;      // must stay a local
    view = cam->view.ToMatrix();
    CVec4 d = Vec4Sub(model->row[3], view.row[3]);
    if (d.Dot(d) < 2500.0f) {
        for (unsigned i = 0; i < numEdges; i++) {
            CLine3D line;
            line.a = pose[edges[i].a];
            line.b = pose[edges[i].b];
            line.Draw(&lineColour);
            if (labels) {
                char text[10];
                sprintf(text, "%d", edges[i].a);
                ((CText3D *)&line.a)->Draw(&g_debugFont, text, &view, 0.1f, &textColour);
                sprintf(text, "%d", edges[i].b);
                ((CText3D *)&line.b)->Draw(&g_debugFont, text, &view, 0.1f, &textColour);
            }
        }
    }
}
