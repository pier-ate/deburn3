// Collision-triangle debug drawing (provisional; config/tu_split.csv tu 377, 0x116E30-0x1170B0).
#include "vehicle/debugdisplay.h"
#include "vehicle/carentity.h"
#include "assets/skeldebug.h"

// FUNCTION: 0x00116e30  (NONMATCHING: colour g/a stores scheduled before the loop guard; k kept in a register instead of spilled; esc403: score 145; the game reloads 1.0 into XMM0 at the outer loop's back edge (+0x58) and stores g/a after the guard; writing all four colour stores inside the loop keeps them there (156), reverted)
// Draws the triangles recorded for each car this frame in green, then the pending triangle of the
// car's own list in white, and clears the list of cars.
void CDebugDisplay::DrawCollisionTris()
{
    __declspec(align(16)) CColourF colour;   // really a CVec4 (core/colour.h): MERGE ITEM for CLine3D::Draw
    CLine3D line;
    colour.g = 1.0f;
    colour.a = 1.0f;
    for (unsigned int i = 0; i < numTriCars; i++) {
        colour.r = 0.0f;
        colour.b = 0.0f;
        unsigned int t;
        for (t = 0; t < tris[i].count; t++) {
            unsigned int k = 1;
            for (int j = 0; j < 3; j++) {
                CDebugPoint *p = &tris[i].v[t * 3 + j];
                CDebugPoint *q = &tris[i].v[t * 3 + k];
                line.a.x = p->x;
                line.a.y = p->y;
                line.a.z = p->z;
                line.b.x = q->x;
                line.b.y = q->y;
                line.b.z = q->z;
                line.Draw(&colour);
                k = (k + 1) % 3;
            }
        }
        colour.r = 1.0f;
        colour.b = 1.0f;
        unsigned int k = 1;
        for (int j = 0; j < 3; j++) {
            CDebugTriList &list = tris[triCars[i]->m_debugSlot];
            CDebugPoint *p = &list.v[t * 3 + j];
            CDebugPoint *q = &list.v[t * 3 + k];
            line.a.x = p->x;
            line.a.y = p->y;
            line.a.z = p->z;
            line.b.x = q->x;
            line.b.y = q->y;
            line.b.z = q->z;
            line.Draw(&colour);
            k = (k + 1) % 3;
        }
    }
    numTriCars = 0;
}
