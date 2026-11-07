// Skeleton debug drawing (config/tu_split.csv tu 421, 0x156D50-0x156EB0).
#include <stdio.h>
#include "assets/skeldebug.h"

// FUNCTION: 0x00156d50  (NONMATCHING: esc228 139 -> 53: line colour declared before the text colour (the game stores it first), the camera matrix assigned (`view = ...ToMatrix()`: the game copies the returned temporary into the local) and the range test as Vec4Sub + Dot; not a declaration order case (model is the only register param besides this); left: this=EDI/model copy=ESI where the game has this=ESI/model=EDI (R3 reverse order would give it if `this` were declared after model, i.e. a free function), frame 0x228 vs 0x218, the text colour 12 bytes lower; best score 53; esc264 (ddc): pose[22]/text[10] (the game's 0x218 frame) 53 -> 42, then the real TransformPointsSSE (asm, opaque) linked in the harness plus a looping CLine3D::Draw stand-in -> 28 (= ddc); left: the camera-holder load ([g_cameraHolder] -> eax then [eax+0x68] before the add esp; ours loads it into ecx and the +0x68 after the push) and a loop-entry jmp; esc605 28 -> 8: the camera pointer in a named
// local (`CCamera *cam = g_cameraHolder->camera;`) loads the whole chain before the ToMatrix return-slot push, which
// also fixed the loop-entry jmp (code size); left: the game loads view.row[3] (for d) right after row[0] of the
// ToMatrix copy, ours after row[2]; tried esc605: a const CVec4 & / CVec4 copy / pointer cast for view.row[3],
// `CVec4 d; d = ..`, a const CMatrix & to the temporary (64), view declared at the assignment: all 8 or worse; best score 8)
// Draws each bone link as a line (with the bone numbers when `labels` is set), when the camera
// is within 50 units of the model.
void CSkeleton::DrawDebug(const CMatrix *model, bool labels)
{
    CColourF lineColour = { 0.0f, 1.0f, 0.0f, 1.0f };
    CColourF textColour = { 1.0f, 1.0f, 0.0f, 1.0f };
    CVec4 pose[22];
    TransformPointsSSE(model, pose, (const CVec4 *)bones, numBones);
    CMatrix view;
    CCamera *cam = g_cameraHolder->camera;      // esc605: loaded before the return-slot push (28 -> 8)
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
