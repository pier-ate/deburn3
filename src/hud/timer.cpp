// CB3HUDTimer: the time left, as minutes and seconds.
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
#include "hud/timerwidget.h"

#include <float.h>
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constant.
const float krTimerTextHeight = krHudIconHeight;                        // 0x0054FDC8 56

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants118(float r) { return r * krHudPanelGap; }

// FUNCTION: 0x0005a3f0
// Makes the sprites, to the left of the anchor (top right): label, bar and time. The bar's u and v must stay written through
// the pointer, v first.
bool CB3HUDTimer::Init(int player, int anchor, int flags, bool hideAtEnd)
{
    CB3HUDComponent::Init(1, player, 3, 1, anchor, flags);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    m_hideAtEnd = hideAtEnd;
    for (int i = 0; i < NUM_SPRITES; i++) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(0.0f, krHudTextTop - 22.0f);
    ((CFeSprite *)m_sprites[LABEL])->SetText(&pos, &pivot, &g_hudManager.lightBlue, &g_hudManager.lightBlue, 27.0f, 1.0f, g_textBank->strings[TEXT_TIME], FETEXT_OUTLINE | FETEXT_ONE_COLOUR, FLT_MAX);

    CHudSprite *label = m_sprites[LABEL];
    CVec2 size(krHudPanelWidth, 27.0f);
    CVec2 right(label->size.x + label->pos.x + 30.0f, 14.0f);
    CHudSprite *bar = m_sprites[BAR];
    float *uv = &bar->u;                // u, v: a left end 38 pixels wide in its own shape, none at the right (DrawSplitBar)
    uv[1] = 0.0f;
    // must stay: 38 (0x399654) is divided first, then multiplied by the bar's height / width, 27/174 (0x3B2094)
    uv[0] = 38.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f) * (27.0f / 174.0f);
    bar->Place(right, pivot, size, g_hudManager.barColour, DrawSplitBar);
    Refresh();
    return true;
}

// FUNCTION: 0x0005a5d0
// If the racer is a pursuer (online Road Rage), the timer goes on with the first one that is not.
void CB3HUDTimer::Update(float dt)
{
    if (m_progress->isPursuer) {
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (!racer->progress.isPursuer) {
                m_progress = &racer->progress;
                break;
            }
        }
    }
    if (m_shown != m_progress->timeLimit - m_progress->time)
        Refresh();
}

// FUNCTION: 0x0005a640
// Writes the time; in the last 11 seconds its colour flashes once a second. It is hidden without a time limit (below 0), and with
// m_hideAtEnd in the last two seconds.
void CB3HUDTimer::Refresh()
{
    CONV_STACK_THIS();
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;

    float t = m_progress->timeLimit - m_progress->time;
    if (t > m_progress->timeLimit)
        t = m_progress->timeLimit;
    if (t < 0.0f)
        t = 0.0f;
    m_shown = t;

    char text[64];
    _snprintf(text, sizeof(text) - 1, "%01d:%02d", (int)(t * (1.0f / 60.0f)),
              (int)(t - (int)(t / 60.0f) * 60.0f));
    Utf8ToUnicode(text, m_text, 8);

    CVec4 colour;
    colour = g_hudManager.colourLo;
    CVec4 colour2 = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    if (t < 11.0f) {
        float f = t - (int)t;
        colour = Lerp(colour, g_hudManager.colourHi, f);
        colour2 = Lerp(colour2, g_hudManager.colourMid, f);
    }

    CVec2 pivot(1.0f, g_graphicsManager.m_font->baseline);
    CVec2 pos(m_sprites[LABEL]->pos.x - 4.0f, krHudPanelHeight);
    m_sprites[TIME]->SetText(&pos, &pivot, &colour, &colour2, 56.0f, 1.25f, m_text,
                             FETEXT_OUTLINE | FETEXT_NARROW | FETEXT_KEEP_OFFSET, FLT_MAX);

    // Bit 0 hides the pool. The game takes the other bits from the view's first pool, not from the timer's own: surely a slip.
    if ((m_hideAtEnd && t < 2.0f) || m_progress->timeLimit < 0.0f)
        ((CHudPoolRec *)view->pools)[pool].flags = ((CHudPoolRec *)view->pools)->flags | 1;
    else
        ((CHudPoolRec *)view->pools)[pool].flags = ((CHudPoolRec *)view->pools)->flags & ~1;
}
