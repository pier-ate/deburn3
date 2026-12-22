// Collision-triangle debug drawing (provisional; config/tu_split.csv tu 377, 0x116E30-0x1170B0).
#include "vehicle/debugdisplay.h"
#include "vehicle/carentity.h"
#include "assets/skeldebug.h"

// h5v (96 holds in the harness, 37 in the whole-program link): not one real callee: 24 whole-program objects linked in front
// one at a time and all together, the link order, -inlT56 and the whole-program object of this file all give 96.
// FUNCTION: 0x00116e30  (NONMATCHING: k kept in a register in the first inner loop where the game spills it to [esp+0x2c], so every slot sits 4 higher; esc403: score 145; esc509: 96 = the pending triangle indexed straight off tris[slot] (a `CDebugTriList &list` local stopped VC folding v's +0x30 into the index: 145 -> 119) and the g/a stores inside an `if (i < numTriCars)` guard over a do-while (the game stores them after the jbe guard; 119 -> 96); a for loop under an if guard: 160; k declared once per car: no change)
// f43k (96, nothing kept): CONV_EXPOSE(q) in the first loop gives 66 but only by parking q (stored 0x2c) in the slot where the game keeps k (edx after the div, 0x116F5F); a coincidence, not the game's variable.
// f10a (96, nothing kept): the k spill is not reached by the loop's spelling: k stepped in the for increment,
// a `next` local copied into k at the top, unsigned j, q before p, `k++; k %= 3`, `k = (j + 2) % 3`: 96 each;
// k stepped before Draw: 143.
// Draws the triangles recorded for each car this frame in green, then the pending triangle of the
// car's own list in white, and clears the list of cars.
void CDebugDisplay::DrawCollisionTris()
{
    __declspec(align(16)) CColourF colour;   // really a CVec4 (core/colour.h): MERGE ITEM for CLine3D::Draw
    CLine3D line;
    unsigned int i = 0;
    if (i < numTriCars) {
        colour.g = 1.0f;
        colour.a = 1.0f;
        do {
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
                CDebugPoint *p = &tris[triCars[i]->m_debugSlot].v[t * 3 + j];
                CDebugPoint *q = &tris[triCars[i]->m_debugSlot].v[t * 3 + k];
                line.a.x = p->x;
                line.a.y = p->y;
                line.a.z = p->z;
                line.b.x = q->x;
                line.b.y = q->y;
                line.b.z = q->z;
                line.Draw(&colour);
                k = (k + 1) % 3;
            }
            i++;
        } while (i < numTriCars);
    }
    numTriCars = 0;
}
