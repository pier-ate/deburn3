// Speedometer widget (provisional; config/tu_split.csv tu 108, 0x59850-0x59D20, .CRT$XCU seg 102).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/speedwidget.h"
#include "core/rdataconst.h"

#include <float.h>

static float kBarHeight = 27.0f;        // 0x0054FCCC
static float kUnitHeight = 27.0f;       // 0x0054FCDC

// FUNCTION: 0x00059850  (NONMATCHING: esc122 tried: a `font` local with y first, a `const CVec2 &up` / `const float *up` for unit->pos, x written straight into np.x (19-20); esc109 59 -> 19: the bar u/v stores through their own `float *uv` pointer keep source order (esc107 rule, B12 now identical), numberPos.y through `float *npy` with x/y computed first keeps the y-then-x stores; left (B13): g_hudFont goes to ESI (game ECX) and x takes XMM0 (game y=XMM0, x=XMM1, the 0x3A55F8 load between the two stores); tried: x/y declaration order, y local only, x local only (20), one CVec2 ctor (76), u/v store swap, CHudSprite::Place for the bar; hk3_22: y stored before x (20), x stored then y (20), y as pos.y + baseline*k (19, kept); suspect: game reloads g_font into EDX after the np stores (0x59b7c), ours CSEs one load into ESI, so the second pivot read has no reload to match; best score 19)
bool CB3HUDSpeedo::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(1, player, 3, 1, anchor, flags);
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
    float *uv = &bar->u;
    uv[0] = u * size.y / size.x;
    uv[1] = v * size.y / size.x;
    bar->pos = CVec2(0.0f, 0.0f) - size * CVec2(1.0f, 1.0f);
    bar->size = size;
    bar->colour = g_hudManager.barColour;
    bar->draw = HudDrawBar;

    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
        CVec2 pivot(1.0f, g_hudFont->baseline);
        CVec2 pos(-18.0f, kBarHeight * -0.3f);
        m_sprites[UNIT]->SetText(&pos, &colour, &g_hudManager.colourHi, kUnitHeight, 1.25f, 0x11, FLT_MAX,
                                 &pivot, unitText);
    }

    m_text[0] = '0';
    m_text[1] = 0;
    CHudSprite *unit = m_sprites[UNIT];
    CVec2 &np = m_numberPos;
    float x = unit->pos.x - 6.0f;
    float y = unit->pos.y + g_hudFont->baseline * kUnitHeight;
    float *npy = &np.y;
    *npy = y;
    np.x = x;
    {
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, g_k3A55F8);
        CVec2 pivot(1.0f, g_hudFont->baseline);
        m_sprites[NUMBER]->SetText(&m_numberPos, &g_hudManager.colourLo, &colour, 48.0f, 1.5f, 0x31,
                                   FLT_MAX, &pivot, m_text);
    }
    m_shownSpeed = 0.0f;
    return true;
}

// FUNCTION: 0x00059bd0
void CB3HUDSpeedo::Update(float dt)
{
    CPlayerCar *car = m_car;
    if (m_shownSpeed != car->speed) {
        float speed;
        if (g_language == 0 || g_language == 1)
            speed = car->speed * g_k38994C;   // m/s to mph
        else
            speed = car->speed * 3.6f;          // m/s to km/h
        FormatInt(m_text, (int)speed);
        CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, g_k3A55F8);
        CVec2 pivot(1.0f, g_hudFont->baseline);
        ((CFeSprite *)m_sprites[NUMBER])->SetText(&m_numberPos, &g_hudManager.colourLo, &colour, 48.0f, 1.5f, 0x71,
                                   FLT_MAX, &pivot, m_text);
        m_shownSpeed = m_car->speed;
    }
}
