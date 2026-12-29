// Debug drawing of collision hulls (0x1170B0). Nothing in the retail game puts a hull into the queue.
#include "vehicle/debugdisplay.h"
#include "assets/hulldebug.h"

// FUNCTION: 0x001170b0
// Transforms each queued hull into world space and draws its triangles in white, then empties
// the queue. Every triangle is drawn from the first three points (sic: a mistake in the original).
void CDebugDisplay::DrawHulls()
{
    // must be aligned to 16 bytes, like a CVec4
    __declspec(align(16)) CColourF colour = { 1.0f, 1.0f, 1.0f, 1.0f };
    CVec4 pts[22];
    for (unsigned int i = 0; i < numHulls; i++) {
        CDebugHullEntry &e = hulls[i];
        TransformPointsInline(&e.matrix, pts, e.hull->verts, e.hull->numVerts);
        for (unsigned char t = 0; t < e.numTris; t++) {
            unsigned char k = 1;
            for (int j = 0; j < 3; j++) {
                CLine3D line;
                line.a = pts[j];
                line.b = pts[k];
                line.Draw(&colour);
                k = (k + 1) % 3;
            }
        }
    }
    numHulls = 0;
}
