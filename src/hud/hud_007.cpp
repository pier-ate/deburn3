// Lap counter widget (provisional; config/tu_split.csv tu 100, 0x51650-0x51C70, .CRT$XCU seg 94).
// Class with vtable 0x3AB3A4 (V081); static instances at 0x3FD4F8 (player 0) and 0x3FE648 (player 1).
// Shows "LAP", the current lap and "/<laps>", and pulses the lap number when it changes.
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
#include "core/consts/oldnames.h"
#include "hud/lapwidget.h"

#include <float.h>
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 107 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLapBarWidth        = 125.0f;
const float krLapCompactBarWidth = 148.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants107(float r) { return r * krHudIconHeight + r * krHudScaleC + r * krHudPanelHeight + r * krHudTextScale + r * krHudShade; }

// FUNCTION: 0x00051650
// esc107 (43 -> 16 -> 0): &g_textBank escaped in the driver (the game loads g_textBank->strings after the
// m_totalText stores, R6g), and the bar's u/v written through a float pointer (as an inline SetUV would): a
// store through another pointer may alias the inlined Place's stores, so it stays before them as in the game
// (bar->u straight off `bar` was sunk past them: 16). The AllocSprite loop order is fixed by a per-iteration root local.
bool CB3HUDLapTimer::Init(int player, int anchor, int flags, bool compact)
{
    CB3HUDComponent::Init(1, player, 4, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    m_pulse = 0.0f;
    m_compact = compact;
    for (int i = NUM_SPRITES - 1; i >= 0; i--) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    m_totalText[1] = (wchar_t)(g_game.current->GetLapCount() + '0');
    m_totalText[0] = '/';
    m_totalText[2] = 0;
    m_currentText[1] = 0;

    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(0.0f, kHudTop - 22.0f);
    ((CFeSprite *)m_sprites[LABEL])->SetText(&pos, &pivot, &g_hudManager.white, &g_hudManager.white, kSafeMarginY, 1.0f, g_textBank->strings[TEXT_LAP], 9, FLT_MAX);
    Refresh();

    float width;
    if (m_compact) {
        CVec2 right(m_sprites[CURRENT]->pos.x - 2.0f, kHudTop - 22.0f);
        CHudSprite *label = m_sprites[LABEL];
        label->pos = right - label->size * CVec2(1.0f, 0.5f);
    }
    if (m_compact)
        width = krLapCompactBarWidth;
    else
        width = krLapBarWidth;

    CHudSprite *bar = m_sprites[BAR];
    CVec2 size(width, krHudPanelGap);
    float texScale = 38.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    float *uv = &bar->u;
    uv[1] = 0.0f;
    uv[0] = texScale / size.x * size.y;
    CVec2 origin(30.0f, 14.0f);
    CVec2 piv(1.0f, 0.5f);
    bar->Place(origin, piv, size, g_hudManager.barColour, DrawSplitBar);
    return true;
}

// FUNCTION: 0x00051910
void CB3HUDLapTimer::Update(float dt)
{
    CRaceProgress *progress = m_progress;
    if (m_shownLap < progress->lap || m_shownLaps != progress->numLaps) {
        m_pulse = g_k3A69C4;
        m_shownLap = progress->lap;
        m_shownLaps = progress->numLaps;
    } else if (m_pulse > 0.0f) {
        m_pulse -= dt;
    }
    Refresh();
}

// FUNCTION: 0x00051970
void CB3HUDLapTimer::Refresh()
{
    CVec2 pivot, pos;
    unsigned char align;
    if (m_compact) {
        pos.x = 0.0f;
        pos.y = m_sprites[LABEL]->pos.y;
        pivot.x = 1.0f;
        pivot.y = 0.0f;
        align = 0x61;
    } else {
        pos.x = m_sprites[LABEL]->pos.x;
        pos.y = krHudPanelHeight;
        pivot.x = 0.0f;
        pivot.y = g_graphicsManager.m_font->baseline;
        align = 0x21;
    }

    m_shownLaps = m_progress->numLaps;
    m_totalText[1] = (wchar_t)(m_shownLaps + '0');
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
        ((CFeSprite *)m_sprites[TOTAL])->SetText(&pos, &pivot, &colour, &g_hudManager.colourHi, kHudTextHeight, krHudScaleA, m_totalText, align, FLT_MAX);
    }

    float height;
    if (m_compact) {
        pos.x = m_sprites[TOTAL]->pos.x;
        pivot.y = g_k387C04;
        height = krHudIconWidth;
    } else {
        pos.x = m_sprites[TOTAL]->pos.x - krHudGap;
        pivot.x = 1.0f;
        height = krHudIconHeight;
    }
    int last = g_game.current->GetLapCount() - 1;
    m_shownLap = MinInt(MaxInt(0, m_progress->lap), last);
    m_currentText[0] = (wchar_t)(m_shownLap + '1');
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, g_k3A55F8);
        ((CFeSprite *)m_sprites[CURRENT])->SetText(&pos, &pivot, &g_hudManager.colourLo, &colour, height, krHudScaleB, m_currentText, align, FLT_MAX);
    }

    float s = m_pulse * g_k3A2D50;
    m_sprites[CURRENT]->pos = m_sprites[CURRENT]->pos - m_sprites[CURRENT]->size * s;
    m_sprites[CURRENT]->size = m_sprites[CURRENT]->size * (s + 1.0f);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
