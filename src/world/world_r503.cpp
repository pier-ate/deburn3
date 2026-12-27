// A batch of world meshes: turns the offsets of a freshly loaded one into pointers.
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
#include "world/staticworld.h"

// The file's own constant. Do not rename it: the name decides where it lies in memory.
const float krUnitRange = krUnitScale / krFarDistance;                  // 0x0060E7CC 0.001

// FUNCTION: 0x0019b440
void CMeshBatch::Relocate()
{
    if (numParts > 0) {
        ref.Relocate();
        parts = (CMeshPart *)((char *)parts + (int)this);
        for (int i = 0; i < numParts; i++) {
            CMeshPart *part = &parts[i];
            part->data += (int)part;
        }
    }
}
