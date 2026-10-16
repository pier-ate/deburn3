// Hull debug drawing (provisional; config/tu_split.csv tu 378, 0x1170B0-0x117240).
#include "vehicle/debugdisplay.h"
#include "assets/skeldebug.h"

// FUNCTION: 0x001170b0
// Transforms each queued hull into world space and draws its triangles in white, then empties
// the queue. Every triangle is drawn from the first three points (the game's code does this too).
void CDebugDisplay::DrawHulls()
{
    // The game's float colours are CVec4s (16-byte aligned); see the merge note in vehicle_007.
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
