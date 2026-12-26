// Game-mode rules TU (config/tu_split.csv tu 38, 0x243A0-0x243D0, .CRT$XCU segment 32): a slot
// shared by the group-B modes 0x3A9B18 and 0x3A9FB8, just before 0x3A9B18's unique overrides.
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
#include "gamemodes/modes007.h"

// FUNCTION: 0x000243a0
// Slot 65. `this` is unused, so LTCG drops it but keeps thiscall's callee pop (ret 8).
bool C_vt_003A9B18::BothKindZero(const CRacer *a, const CRacer *b)
{
    return a->progress.kind == 0 && b->progress.kind == 0;
}

// q31x: the same body once more; the linker folds the two.
bool C_vt_003A9FB8::BothKindZero(const CRacer *a, const CRacer *b)
{
    return a->progress.kind == 0 && b->progress.kind == 0;
}
