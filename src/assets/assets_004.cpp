// Skeleton debug drawing (config/tu_split.csv tu 421, 0x156D50-0x156EB0).
#include <stdio.h>
#include "assets/skeldebug.h"

// FUNCTION: 0x00156d50  (NONMATCHING: first draft; callee conventions and stack layout unverified)
// Draws each bone link as a line (with the bone numbers when `labels` is set), when the camera
// is within 50 units of the model.
void CSkeleton::DrawDebug(const CMatrix *model, bool labels)
{
    CColourF textColour = { 1.0f, 1.0f, 0.0f, 1.0f };
    CColourF lineColour = { 0.0f, 1.0f, 0.0f, 1.0f };
    CVec4 pose[23];
    TransformPointsSSE(model, pose, (const CVec4 *)bones, numBones);
    CMatrix view = g_cameraHolder->camera->view.ToMatrix();
    CVec4 d;
    d.v = _mm_sub_ps(model->row[3].v, view.row[3].v);
    d.v = _mm_mul_ps(d.v, d.v);
    if (d.x + d.y + d.z < 2500.0f) {
        for (unsigned i = 0; i < numLinks; i++) {
            CLine3D line;
            line.a = pose[links[i * 2]];
            line.b = pose[links[i * 2 + 1]];
            line.Draw(&lineColour);
            if (labels) {
                char text[12];
                sprintf(text, "%d", links[i * 2]);
                ((CText3D *)&line.a)->Draw(&g_debugFont, text, &view, 0.1f, &textColour);
                sprintf(text, "%d", links[i * 2 + 1]);
                ((CText3D *)&line.b)->Draw(&g_debugFont, text, &view, 0.1f, &textColour);
            }
        }
    }
}
