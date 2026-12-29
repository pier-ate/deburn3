// CBlankWidget: a widget of the online games that only sets itself up. It reserves room for two sprites and keeps the texture of the
// lobby's icons, but makes no sprite and is never updated: probably the rest of a sign for who is talking.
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
#include "hud/takedownswidget.h"
#include <float.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"               // WStrCopy 0x1B2DF0
#include "core/conv.h"
#include "core/rdataconst.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20
#include "render/graphicsmgr.h"

// The file's own constant. Nothing reads it; by its size it was meant for the widget's picture.
const CVec2 kBlankSize(48.0f, 24.0f);                                   // 0x003FF8A0

// FUNCTION: 0x0005a390
bool CBlankWidget::Init(int anchor, int flags, int player)
{
    CB3HUDComponent::Init(1, player, 2, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    m_50 = 0;
    m_texture = g_lobbyIconsTexture;
    return true;
}
