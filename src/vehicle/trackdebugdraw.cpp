// Debug drawing of the world triangles that cars collide with (0x116E30). Nothing in the retail game records any.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"

// The original file has this constant too, but where it reads it is not known. This function only keeps it.
inline float UnplacedConstants372(float r) { return r * krHalfFrame; }
#include "vehicle/debugdisplay.h"
#include "vehicle/carentity.h"
#include "assets/hulldebug.h"

// Sets one end of the debug line. Must be a helper.
static __forceinline void SetEnd(CVec4 &end, const CDebugPoint &p)
{
    end.x = p.x;
    end.y = p.y;
    end.z = p.z;
}

// FUNCTION: 0x00116e30
// Draws the triangles recorded for each car this frame in green, then the pending triangle of the
// car's own list in white, and clears the list of cars. tris[..] must be indexed in full each time, and the outer loop must
// be an `if` with a do-while.
void CDebugDisplay::DrawCollisionTris()
{
    __declspec(align(16)) CColourF colour;   // must be aligned like a CVec4, which it probably was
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
                    SetEnd(line.a, tris[i].v[t * 3 + j]);
                    SetEnd(line.b, tris[i].v[t * 3 + k]);
                    line.Draw(&colour);
                    k = (k + 1) % 3;
                }
            }
            colour.r = 1.0f;
            colour.b = 1.0f;
            unsigned int k = 1;
            for (int j = 0; j < 3; j++) {
                SetEnd(line.a, tris[triCars[i]->m_debugSlot].v[t * 3 + j]);
                SetEnd(line.b, tris[triCars[i]->m_debugSlot].v[t * 3 + k]);
                line.Draw(&colour);
                k = (k + 1) % 3;
            }
            i++;
        } while (i < numTriCars);
    }
    numTriCars = 0;
}
