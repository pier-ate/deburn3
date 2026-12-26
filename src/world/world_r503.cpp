// world_r503. Part of world_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "world/staticworld.h"

// The file's own constants, in the game's order (row 503 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
