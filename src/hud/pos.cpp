// CB3HUDPos (vtable 0x3AB3B0): the player's position in the race, such as "2/6". It swells when the position changes.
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
#include "hud/positionwidget.h"
#include "audio/sfxplayer.h"
#include <float.h>
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krPositionTotalGap        = 1.0f;
const float krPositionBarWidth        = 125.0f;
const float krPositionCompactBarWidth = 148.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants110(float r) { return r * krHudScaleC + r * krHudGap + r * krHudTextScale; }

// FUNCTION: 0x00053ed0
// Makes the sprites: the label, the bar behind it, the position and "/n". flashWhenLast = flash while the player is last (see
// Refresh), byTakedowns = show the place by takedowns instead of the rank (no mode asks for it), compact = everything on one line.
// Must stay as written: `number` and totalPivot.x set in both arms of the m_compact test.
bool CB3HUDPos::Init(int player, int anchor, int flags, bool flashWhenLast, bool byTakedowns,
                           bool compact)
{
    CB3HUDComponent::Init(1, player, 4, 1, anchor, flags);
    if (m_owner->layoutMode == 2)           // split screen
        m_root->size = CVec2(0.75f, 0.75f);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    m_pulse = 0.0f;
    m_flashWhenLast = flashWhenLast;
    m_flashTime = 0.0f;
    m_byTakedowns = byTakedowns;
    m_compact = compact;
    for (int i = NUM_SPRITES - 1; i >= 0; i--) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    m_totalText[0] = '/';
    m_totalText[2] = 0;
    m_posText[1] = 0;

    {
        // Must stay a block, with CFeSprite::SetText called directly and not through CHudSprite.
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(0.0f, krHudTextTop - 22.0f);
        ((CFeSprite *)m_sprites[LABEL])->SetText(&pos, &pivot, &g_hudManager.lightBlue, &g_hudManager.lightBlue, krOverscanMarginY, 1.0f, (const unsigned short *)g_textBank->strings[TEXT_POSITION], FETEXT_OUTLINE | FETEXT_ONE_COLOUR, FLT_MAX);
    }

    float width;
    if (m_compact)
        width = krPositionCompactBarWidth;
    else
        width = krPositionBarWidth;
    CHudSprite *bar = m_sprites[BAR];
    CVec2 size(width, krHudPanelGap);
    // A right end in its own shape and none at the left, where the bar touches the edge of the screen (DrawSplitBar).
    float texScale = 19.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float *uv = &bar->u;
    uv[0] = 0.0f;
    uv[1] = texScale / size.x * size.y;
    bar->pos = CVec2(-30.0f, 14.0f) - size * CVec2(0.0f, 0.5f);
    bar->size = size;
    bar->colour = g_hudManager.barColour;
    bar->draw = DrawSplitBar;
    Refresh();

    CVec2 totalPivot;
    CVec2 pos;
    if (m_compact) {
        CHudSprite *number = m_sprites[POSITION];
        totalPivot.x = 0.0f;
        totalPivot.y = 0.0f;
        pos.x = number->size.x + number->pos.x + krPositionTotalGap;
        pos.y = m_sprites[LABEL]->pos.y;
    } else {
        CHudSprite *number = m_sprites[POSITION];
        totalPivot.x = 0.0f;
        totalPivot.y = g_graphicsManager.m_font->baseline;
        pos.x = number->size.x + number->pos.x + krPositionTotalGap;
        pos.y = number->size.y * totalPivot.y + number->pos.y;
        CVec2 *lp = &m_sprites[LABEL]->pos;
        *lp = CVec2(pos.x, m_sprites[LABEL]->pos.y);
    }
    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
    m_sprites[TOTAL]->SetText(&pos, &totalPivot, &colour, &g_hudManager.colourHi, krSubtitleRowHeight, krHudScaleA, m_totalText, FETEXT_OUTLINE, FLT_MAX);
    return true;
}

// FUNCTION: 0x00054240
// Starts the pulse when the position or the number of racers has changed (not before the race has begun), else lets it die
// away. The gotos must stay.
void CB3HUDPos::Update(float dt)
{
    bool countChanged = false;
    if (m_shownCount != g_raceState.numActiveRacers)
        countChanged = true;
    if (m_byTakedowns) {
        if (m_shownPos != m_progress->takedownRank)
            goto changed;
    } else {
        if (m_shownPos != m_progress->rank)
            goto changed;
    }
    if (countChanged)
        goto changed;
    if (m_pulse > 0.0f) {
        m_pulse -= dt;
        if (m_pulse < 0.0f)
            m_pulse = 0.0f;
    }
    goto done;
changed:
    if (m_progress->time > 0.0f)
        m_pulse = krHudShade;
done:
    Refresh();
}

// The tick that warns the player in the last place (in spite of the name). Must stay a wrapper: a direct call from Refresh
// changes how FindSound 0x1C9E50 takes its arguments.
static __forceinline void LeadFlashTick()
{
    g_sfx.PlayTimerTick(0.9f);
}

// FUNCTION: 0x000542d0
// Writes both texts and sets the number's place, size and colour. With m_flashWhenLast set and the player in the last place it
// flashes once a second, with a tick of the timer. The pointers ps and sz at the end must stay.
void CB3HUDPos::Refresh()
{
    CONV_STACK_THIS();
    float scale = m_pulse * 2.5f;
    CVec4 colour;
    colour = g_hudManager.colourLo;
    CVec4 colour2 = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    if (m_byTakedowns)
        m_shownPos = m_progress->takedownRank;
    else
        m_shownPos = m_progress->rank;
    CRaceProgress *progress = m_progress;
    m_shownCount = g_raceState.numActiveRacers;
    if (m_flashWhenLast && progress->rank == g_raceState.numActiveRacers) {
        float f = 0.0f;
        float t;
        if (m_flashTime <= 0.0f) {
            t = 1.0f;
        } else {
            if (m_flashTime <= 0.5f) {
                f = m_flashTime * 2.0f;
                if (f > 0.95f)
                    LeadFlashTick();
            }
            t = m_flashTime - g_frameTime;
        }
        m_flashTime = t;
        scale = f * f * 0.25f;
        colour = LerpCall(colour, g_hudManager.colourHi, f);
        colour2 = LerpCall(colour2, g_hudManager.colourMid, f);
    }
    m_posText[0] = (wchar_t)(m_shownPos + '0');
    m_totalText[1] = (wchar_t)(m_shownCount + '0');

    CVec2 pos, pivot;
    float height;
    if (m_compact) {
        CHudSprite *label = m_sprites[LABEL];
        pos.x = label->size.x + label->pos.x + 4.0f;
        pos.y = label->pos.y;
        pivot.x = 0.0f;
        pivot.y = 0.06f;
        height = krHudIconWidth;
    } else {
        pos.x = 0.0f;
        pos.y = krHudPanelHeight;
        pivot.x = 0.0f;
        pivot.y = g_graphicsManager.m_font->baseline;
        height = krHudIconHeight;
    }
    m_sprites[POSITION]->SetText(&pos, &pivot, &colour, &colour2, height, krHudScaleB, m_posText, FETEXT_OUTLINE | FETEXT_KEEP_OFFSET, FLT_MAX);

    CVec2 *ps = &m_sprites[POSITION]->pos;
    *ps = m_sprites[POSITION]->pos -m_sprites[POSITION]->size * scale * 0.5f;
    CVec2 *sz = &m_sprites[POSITION]->size;
    *sz = m_sprites[POSITION]->size * (scale + 1.0f);
}
