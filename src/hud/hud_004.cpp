// Distance widget (provisional; config/tu_split.csv tu 96, 0x50200-0x50790, .CRT$XCU seg 90).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/distancewidget.h"

#include <float.h>

static float kUnitHeight = 25.0f;       // 0x0054F708 (the TU's one local initialiser)

// FUNCTION: 0x00050200  (NONMATCHING: the label's `this` (m_sprites[LABEL]) is loaded into EBX before the pushes, the game loads it into EDX after them, and the bar block schedules differently (pos.x = 30 - 216 runs before the v store); tried: Place with named locals, pos local first, v/u/pos orders, pivot reuse, hoisted label pointer, inline CVec2 temps, text pointer local, bar->size before pos (78, kept); suspect: scheduler tie around the SetText call; best score 78)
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
    CVec2 pos(0.0f, kHudTop - 22.0f);
    m_sprites[LABEL]->SetText(&pos, &g_hudManager.white, &g_hudManager.white, kSafeMarginY, 1.0f, 9, FLT_MAX,
                              &pivot, g_textBank->strings[TEXT_DISTANCE]);

    CHudSprite *bar = m_sprites[BAR];
    CVec2 size(216.0f, 27.0f);
    float texScale = 38.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    bar->v = 0.0f;
    bar->u = texScale * (size.y / size.x);
    bar->size = size;
    bar->pos = CVec2(30.0f, 14.0f) - size * CVec2(1.0f, 0.5f);
    bar->colour = g_hudManager.barColour;
    bar->draw = HudDrawBar;

    Refresh();
}

// FUNCTION: 0x000503d0
void CB3HUDEscapeDistance::Update(float dt)
{
    Refresh();
}

// FUNCTION: 0x000503e0  (NONMATCHING: IntToWStr stand-in convention (out pushed, game passes EAX); register allocation of this/p)
void CB3HUDEscapeDistance::Refresh()
{
    CRacer *leader = 0;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (!r->progress.finished && !r->progress.retired
            && (r->progress.kind != 2 || !r->progress.ai->disabled)
            && (!leader || r->progress.rank < leader->progress.rank))
            leader = r;
    }

    float distance;
    if (leader) {
        CRaceProgress *p = &leader->progress;
        CSplit *splits = g_raceState.splits;
        if (g_raceState.pointToPoint) {
            float total = (float)p->numLaps * splits[g_raceState.numSplits - 1].distance;
            distance = total - p->SplitDistance() - p->distanceOffset;
        } else {
            float total = (float)p->numLaps * splits[g_raceState.numSplits - 1].distance;
            distance = total - p->LapProgress();
        }
    } else {
        distance = 0.0f;
    }

    int unit;
    if (g_language == 0 || g_language == 1) {
        distance *= 0.000621371204f;
        unit = TEXT_UNIT_MILES;
    } else {
        distance *= 0.001f;
        unit = TEXT_UNIT_KM;
    }

    wchar_t *s = m_text;
    float value = distance;
    if (distance < 0.0f) {
        value = 0.0f - distance;
        *s++ = g_minusSign;
    }
    int whole = (int)value;
    s = FormatInt(s, whole);
    *s = g_decimalPoint;
    IntToWStr(s + 1, (unsigned)((value - (float)whole) * 10.0f), 1, 0);

    CHudSprite *label = m_sprites[LABEL];
    CVec2 pos(label->pos.x, label->size.y + label->pos.y + 20.0f);
    CVec2 pivot(0.0f, g_hudFont->baseline);
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
        m_sprites[NUMBER]->SetText(&pos, &colour, &g_hudManager.colourHi, 25.0f, 1.0f, 0x61, FLT_MAX,
                                   &pivot, m_text);
    }
    CHudSprite *number = m_sprites[NUMBER];
    pos.x = number->size.x + number->pos.x + 5.0f;
    pivot = CVec2(0.0f, g_hudFont->baseline);
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
        m_sprites[UNIT]->SetText(&pos, &colour, &g_hudManager.colourHi, kUnitHeight, 1.0f, 1, FLT_MAX,
                                 &pivot, g_textBank->strings[unit]);
    }
}
