// CB3HUDEscapeDistance: "BLUE TEAM GOAL" for the red team of an online Road Rage: how far the leading car of the blue team
// still has to go, in miles or kilometres.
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
#include "hud/distancewidget.h"

#include <float.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krDistanceTextHeight = 25.0f;
const float krDistanceUnitOffset = -5.0f;
const float krDistanceUnitGap    = 5.0f;
const float krDistanceBarWidth   = 216.0f;

const float krUnitLabelHeight = krDistanceTextHeight;                   // 0x0054F708 25

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants103(float r) { return r * krDistanceUnitOffset; }


// FUNCTION: 0x00050200 ?Init@CB3HUDEscapeDistance@@QAEXXZ
// Makes the sprites, to the left of the anchor (top right): the title, its bar, and below them the number and its unit.
void CB3HUDEscapeDistance::Init()
{
    m_active = true;
    CB3HUDComponent::Init(1, 0, 3, 1, m_initAnchor, m_initFlags);

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    for (int i = 0; i < 3; i++) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }
    CHudSprite *root = m_root;
    m_sprites[BAR] = view->AllocSprite(pool, root);

    CVec2 pivot(1.0f, 0.5f);
    CVec2 labelPos(0.0f, krHudTextTop - 22.0f);
    ((CFeSprite *)m_sprites[LABEL])->SetText(&labelPos, &pivot, &g_hudManager.lightBlue, &g_hudManager.lightBlue, krOverscanMarginY, 1.0f, g_textBank->strings[TEXT_BLUE_TEAM_GOAL], FETEXT_OUTLINE | FETEXT_ONE_COLOUR, FLT_MAX);
    CVec2 barSize(krDistanceBarWidth, krHudPanelGap);
    CVec2 barPos(30.0f, 14.0f);
    CHudSprite *bar = m_sprites[BAR];
    float *uv = &bar->u;
    uv[1] = 0.0f;                       // a left end 38 pixels wide in its own shape, none at the right (DrawSplitBar)
    uv[0] = 38.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f) * (27.0f / krDistanceBarWidth);
    bar->Place(barPos, pivot, barSize, g_hudManager.barColour, DrawSplitBar);
    Refresh();
}

// FUNCTION: 0x000503d0
void CB3HUDEscapeDistance::Update(float dt)
{
    Refresh();
}

// CRaceProgress::LapDistance (0x194380) as an inline function.
static __forceinline float RacerLapDistance(CRaceProgress *p)
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (p->split)
        start = sp[p->split - 1].distance;
    float seg = sp[p->split].distance - start;
    if (g_raceState.pointToPoint)
        return p->splitFrac * seg + start;
    return RaceLength(p->lapIndex + 1) + (p->splitFrac * seg + start);
}

// Distance left for a racer to cover.
static __forceinline float DistanceToGo(CRaceProgress *p)
{
    float d;
    if (g_raceState.pointToPoint) {
        float total = RaceLength(p->numLaps);
        d = total - RacerLapDistance(p) - p->distanceOffset;
    } else {
        float total = RaceLength(p->numLaps);
        d = total - p->LapProgress();
    }
    return d;
}

// Must stay a wrapper: a direct call from Refresh changes how IntToWStr takes its arguments.
static __forceinline void EscapeTenthDigit(wchar_t *s, unsigned tenth)
{
    IntToWStr(s, tenth, 1, 0);
}

// FUNCTION: 0x000503e0
// Finds the leader among the racers that are still driving and writes the distance with one decimal, and its unit.
void CB3HUDEscapeDistance::Refresh()
{
    CRacer *leader = 0;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (!r->progress.isPursuer && !r->progress.retired
            && (r->progress.kind != RACERKIND_NETWORK || !r->progress.ai->disabled)
            && (!leader || r->progress.rank < leader->progress.rank))
            leader = r;
    }

    float distance;
    if (leader)
        distance = DistanceToGo(&leader->progress);
    else
        distance = 0.0f;

    int unit;
    if (g_language == 0 || g_language == 1) {
        distance *= 0.000621371204f;            // metres to miles
        unit = TEXT_UNIT_MILES;
    } else {
        distance *= 0.001f;
        unit = TEXT_UNIT_KM;
    }

    float value = distance;
    wchar_t *s = m_text;
    if (distance < 0.0f) {
        value = 0.0f - distance;
        *s++ = g_minusSign;
    }
    int whole = (int)value;
    s = FormatInt(s, whole);
    *s = g_decimalPoint;
    EscapeTenthDigit(s + 1, (unsigned)((value - (float)whole) * 10.0f));

    CHudSprite *label = m_sprites[LABEL];
    float y = label->size.y + label->pos.y + 20.0f;
    float x = label->pos.x;
    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
    {
        CVec2 pivot(0.0f, g_graphicsManager.m_font->baseline);
        CVec2 pos(x, y);
        m_sprites[NUMBER]->SetText(&pos, &pivot, &colour, &g_hudManager.colourHi, krDistanceTextHeight, 1.0f, m_text,
                                   FETEXT_OUTLINE | FETEXT_NARROW | FETEXT_KEEP_OFFSET, FLT_MAX);
    }
    {
        CHudSprite *number = m_sprites[NUMBER];
        float nx = number->pos.x;
        float nw = number->size.x;
        const wchar_t *text = g_textBank->strings[unit];
        colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
        CVec2 pivot(0.0f, g_graphicsManager.m_font->baseline);
        CVec2 pos(nw + nx + krDistanceUnitGap, y);
        m_sprites[UNIT]->SetText(&pos, &pivot, &colour, &g_hudManager.colourHi, krUnitLabelHeight, 1.0f, text, FETEXT_OUTLINE, FLT_MAX);
    }
}
