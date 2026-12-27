// Draws a skeleton as lines, for debugging.
#include <stdio.h>
#include "assets/skeldebug.h"

// FUNCTION: 0x00156d50
// Draws each bone link as a line (with the bone numbers when `labels` is set), when the camera
// is within 50 units of the model.
void CSkeleton::DrawDebug(const CMatrix *model, bool labels)
{
    CColourF lineColour = { 0.0f, 1.0f, 0.0f, 1.0f };
    CColourF textColour = { 1.0f, 1.0f, 0.0f, 1.0f };
    CVec4 pose[22];
    TransformPointsSSE(model, pose, (const CVec4 *)bones, numBones);
    CMatrix view;
    CCamera *cam = g_cameraHolder->camera;      // must stay a local
    view = cam->view.ToMatrix();
    CVec4 d = Vec4Sub(model->row[3], view.row[3]);
    if (d.Dot(d) < 2500.0f) {
        for (unsigned i = 0; i < numLinks; i++) {
            CLine3D line;
            line.a = pose[links[i * 2]];
            line.b = pose[links[i * 2 + 1]];
            line.Draw(&lineColour);
            if (labels) {
                char text[10];
                sprintf(text, "%d", links[i * 2]);
                ((CText3D *)&line.a)->Draw(&g_debugFont, text, &view, 0.1f, &textColour);
                sprintf(text, "%d", links[i * 2 + 1]);
                ((CText3D *)&line.b)->Draw(&g_debugFont, text, &view, 0.1f, &textColour);
            }
        }
    }
}
