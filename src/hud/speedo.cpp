// CB3HUDSpeedo: the speed as a number, in mph for the first two languages, else in km/h.
// The name by which other files read this file's 2.2369363 (0x0038994C, m/s to mph).
#define krMpsToMph g_k38994C
extern const float g_k38994C;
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
#include "hud/speedwidget.h"
#include "core/rdataconst.h"

#include <float.h>
#include "render/graphicsmgr.h"
#include "hud/racestate.h"
#include "hud/scorelist.h"
#include "core/textbank.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
const float krSpeedUnitInset    = 18.0f;
const float krSpeedBarWidth     = 168.0f;
const float krSpeedNumberGap    = 6.0f;
const float krSpeedNumberHeight = 48.0f;
const float krSpeedNumberScale  = 1.5f;
const float krSpeedUnitScale    = 1.25f;

const float krSpeedoBarSizeY = krHudPanelGap;                           // 0x0054FCCC 27
const float krSpeedUnitHeight = krHudPanelGap;                          // 0x0054FCDC 27

// FUNCTION: 0x00059840
// Must stay `extern inline`: its callers then assume that it changes every XMM register, as in the game.
extern inline __declspec(noinline) float CVehicle::GetSpeed() const
{
    return m_speed;
}

// FUNCTION: 0x00059850
// Makes the sprites, to the left of and above the anchor (bottom right): the bar, on it the unit, and the number left of the
// unit on the same base line. The number's position must stay built field by field, in this order.
bool CB3HUDSpeedo::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(1, player, 3, 1, anchor, flags);
    if (m_owner->layoutMode == 2)           // split screen
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_car = GetPlayerCar(player);
    for (int i = 0; i < NUM_SPRITES; i++) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    const wchar_t *unitText;
    if (g_language == 0 || g_language == 1)
        unitText = g_textBank->strings[TEXT_UNIT_MPH];
    else
        unitText = g_textBank->strings[TEXT_UNIT_KMH];

    CHudSprite *bar = m_sprites[BAR];
    CVec2 size(krSpeedBarWidth, krSpeedoBarSizeY);
    // Both ends of the bar, 38 and 19 pixels wide, in their own shape (DrawSplitBar).
    float texel = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float u = texel * 38.0f;
    float v = texel * 19.0f;
    float *uv = &bar->u;
    uv[0] = u * size.y / size.x;
    uv[1] = v * size.y / size.x;
    bar->pos = CVec2(0.0f, 0.0f) - size * CVec2(1.0f, 1.0f);
    bar->size = size;
    bar->colour = g_hudManager.barColour;
    bar->draw = DrawSplitBar;

    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
        CVec2 pivot(1.0f, g_graphicsManager.m_font->baseline);
        CVec2 pos(-krSpeedUnitInset, krSpeedoBarSizeY * -0.3f);
        m_sprites[UNIT]->SetText(&pos, &pivot, &colour, &g_hudManager.colourHi, krSpeedUnitHeight, krSpeedUnitScale, unitText, FETEXT_OUTLINE | FETEXT_ITALIC, FLT_MAX);
    }

    m_text[0] = '0';
    m_text[1] = 0;
    CHudSprite *unit = m_sprites[UNIT];
    CVec2 at;
    at.y = g_graphicsManager.m_font->baseline * krSpeedUnitHeight + unit->pos.y;
    CVec2 *np = &m_numberPos;
    at.x = unit->pos.x - krSpeedNumberGap;
    np->y = at.y;
    {
        float t = 0.75f;
        np->x = at.x;
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, t);
        CVec2 pivot(1.0f, g_graphicsManager.m_font->baseline);
        m_sprites[NUMBER]->SetText(np, &pivot, &g_hudManager.colourLo, &colour, krSpeedNumberHeight, krSpeedNumberScale, m_text,
                                   FETEXT_OUTLINE | FETEXT_ITALIC | FETEXT_NARROW, FLT_MAX);
    }
    m_shownSpeed = 0.0f;
    return true;
}

// FUNCTION: 0x00059bd0
// Writes the number anew when the car's speed (metres per second, never negative) has changed. It is cut off, not rounded.
void CB3HUDSpeedo::Update(float dt)
{
    CVehicle *car = m_car;
    if (m_shownSpeed != car->m_speed) {
        float speed;
        if (g_language == 0 || g_language == 1)
            speed = car->m_speed * krMpsToMph;   // m/s to mph
        else
            speed = car->m_speed * 3.6f;        // m/s to km/h
        FormatInt(m_text, (int)speed);
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
        CVec2 pivot(1.0f, g_graphicsManager.m_font->baseline);
        ((CFeSprite *)m_sprites[NUMBER])->SetText(&m_numberPos, &pivot, &g_hudManager.colourLo, &colour, krSpeedNumberHeight, krSpeedNumberScale, m_text,
                                                  FETEXT_OUTLINE | FETEXT_ITALIC | FETEXT_NARROW | FETEXT_KEEP_OFFSET, FLT_MAX);
        m_shownSpeed = m_car->m_speed;
    }
}
