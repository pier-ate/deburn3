// Speedometer widget (provisional; config/tu_split.csv tu 108, 0x59850-0x59D20, .CRT$XCU seg 102).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/speedwidget.h"
#include "core/rdataconst.h"

#include <float.h>

static float kBarHeight = 27.0f;        // 0x0054FCCC
static float kUnitHeight = 27.0f;       // 0x0054FCDC

// FUNCTION: 0x00059850  (NONMATCHING: scheduling only: the bar u/v stores around the pos computation, numberPos.x computed before the y store, and g_hudFont kept in ESI instead of reloaded; tried: u/v store swap, CHudSprite::Place for the bar (both neutral), one CVec2 ctor for numberPos (worse 76); suspect: the game reloads g_hudFont after the second Lerp asm, ours CSEs it across: Lerp/asm shape or numberPos written through another helper; best score 59)
bool CSpeedWidget::Init(int player, int anchor, int flags)
{
    CHudWidget::Init(1, player, 3, 1, anchor, flags);
    if (m_owner->layoutMode == 2)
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
    CVec2 size(168.0f, kBarHeight);
    float texel = 1.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    float u = texel * 38.0f;
    float v = texel * 19.0f;
    bar->u = u * size.y / size.x;
    bar->v = v * size.y / size.x;
    bar->pos = CVec2(0.0f, 0.0f) - size * CVec2(1.0f, 1.0f);
    bar->size = size;
    bar->colour = g_hudBarColour;
    bar->draw = HudDrawBar;

    {
        CVec4 colour = Lerp(g_hudColourLo, g_hudColourHi, 0.25f);
        CVec2 pivot(1.0f, g_hudFont->baseline);
        CVec2 pos(-18.0f, kBarHeight * -0.3f);
        m_sprites[UNIT]->SetText(&pos, &colour, &g_hudColourHi, kUnitHeight, 1.25f, 0x11, FLT_MAX,
                                 &pivot, unitText);
    }

    m_text[0] = '0';
    m_text[1] = 0;
    CHudSprite *unit = m_sprites[UNIT];
    CVec2 &np = m_numberPos;
    np.y = g_hudFont->baseline * kUnitHeight + unit->pos.y;
    np.x = unit->pos.x - 6.0f;
    {
        CVec4 colour = Lerp(g_hudColourLo, g_hudColourHi, g_k3A55F8);
        CVec2 pivot(1.0f, g_hudFont->baseline);
        m_sprites[NUMBER]->SetText(&m_numberPos, &g_hudColourLo, &colour, 48.0f, 1.5f, 0x31,
                                   FLT_MAX, &pivot, m_text);
    }
    m_shownSpeed = 0.0f;
    return true;
}

// FUNCTION: 0x00059bd0
void CSpeedWidget::Update(float dt)
{
    CPlayerCar *car = m_car;
    if (m_shownSpeed != car->speed) {
        float speed;
        if (g_language == 0 || g_language == 1)
            speed = car->speed * g_k38994C;   // m/s to mph
        else
            speed = car->speed * 3.6f;          // m/s to km/h
        FormatInt(m_text, (int)speed);
        CVec4 colour = Lerp(g_hudColourLo, g_hudColourHi, g_k3A55F8);
        CVec2 pivot(1.0f, g_hudFont->baseline);
        m_sprites[NUMBER]->SetText(&m_numberPos, &g_hudColourLo, &colour, 48.0f, 1.5f, 0x71,
                                   FLT_MAX, &pivot, m_text);
        m_shownSpeed = m_car->speed;
    }
}
