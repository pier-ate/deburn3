// Static-world mesh-group list (config/tu_split.csv tu 503, 0x19B1B0-0x19B1E0, .CRT$XCU segment
// 484; header blocks H1 H2 H3 H5 H4).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 501 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants501(float r) { return r * krHalfFrame; }
#include "world/staticworld.h"

// FUNCTION: 0x0019b1b0
void CMeshRenderer::RenderList(CMeshGroupList *list)
{
    for (int i = 0; i < list->count; i++)
        RenderGroup(&list->groups[i]);
}
