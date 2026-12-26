// hud_r117. Part of awards.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/oldnames.h"
#include "hud/awardswidget.h"
#include <float.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"               // WStrCopy 0x1B2DF0 (plain copy, R6e)
#include "core/conv.h"
#include "core/rdataconst.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 117 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const CVec2 kBlankSize(48.0f, 24.0f);                                   // 0x003FF8A0

// FUNCTION: 0x0005a390
bool CBlankWidget::Init(int anchor, int flags, int player)
{
    CB3HUDComponent::Init(1, player, 2, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    m_50 = 0;
    m_54 = (int)g_feTexture46469C;
    return true;
}
