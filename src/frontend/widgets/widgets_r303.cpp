// widgets_r303. Part of C_vt_003AB5C0.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/febar.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "app/racetask.h"
#include <float.h>

// The file's own constants, in the game's order (row 303 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBarScaleSmall  = 2.2f;
const float krBarScaleMiddle = 3.0f;
const float krBarScaleLarge  = 4.0f;
const float krBarEndScale    = 1.2f;

struct SListBarShape { CVec2 origin, offset, scale, endScale; };
static const CVec2 kBarBase[3] = { CVec2(0.0f, 0.0f), CVec2(0.0f, 0.25f), CVec2(krBarEndScale, krBarEndScale) };    // 0x407680
static const SListBarShape kBarShapeSmall = { kBarBase[0], kBarBase[1], CVec2(krBarScaleSmall, krBarScaleSmall), kBarBase[2] };      // 0x4076A0: no reader known, as the next two
static const SListBarShape kBarShapeMiddle = { kBarBase[0], kBarBase[1], CVec2(krBarScaleMiddle, krBarScaleMiddle), kBarBase[2] };   // 0x4076C0
static const SListBarShape kBarShapeLarge = { kBarBase[0], kBarBase[1], CVec2(krBarScaleLarge, krBarScaleLarge), kBarBase[2] };      // 0x4076E0

// FUNCTION: 0x000cbda0
bool CFeListPos::Prev()
{
    if (pos == 0)
        return false;
    pos--;
    return true;
}

// FUNCTION: 0x000cbdc0
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
