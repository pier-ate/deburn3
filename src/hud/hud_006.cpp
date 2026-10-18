// Button-prompt widget (provisional; config/tu_split.csv tu 99, 0x511C0-0x51650, .CRT$XCU seg 93).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/buttonwidget.h"

#include <float.h>

static float   kLabelHeight = 27.0f;    // 0x0054F838
// The button graphic: texels (1,1)-(31,31) of a 32x32 texture (seg 93's constructor, 0x266790).
static CUVRect s_buttonUV(CVec2(32.0f, 32.0f), CVec2(1.0f, 1.0f), CVec2(31.0f, 31.0f)); // 0x0054F800

static CVec2 s_iconSize(54.0f, 36.0f);  // 0x003FD220
static CVec2 s_buttonSize(30.0f, 30.0f); // 0x003FD228

// FUNCTION: 0x000511c0
bool CB3HUDLap::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(1, player, 3, 0, anchor, flags);
    m_sprites[ICON] = 0;
    m_sprites[LABEL] = 0;
    m_sprites[BONUS] = 0;
    m_button = g_hudTextures->Find("A_Button");
    m_bonusEvent = false;
    if (g_game.current && g_game.current->owner == reinterpret_cast<CTask *>(&g_game.series) && g_game.series.event)
        m_bonusEvent = IsBonusEvent(g_game.series.event->id);
    return true;
}

// FUNCTION: 0x00051230  (NONMATCHING: CPad::Button16 is now a header inline, so the clamp matches; what is left is the ESI/EDI swap from the SetImage stand-in's pivot=ESI (game EDI) and frame size)
void CB3HUDLap::Update(float dt)
{
    CHudSprite *root = m_root;
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    CPlayerInput *pad = *g_playerInputs;
    bool recent = false;

    if (g_game.IsShowingReplay()) {
        CPlayerCar *car = GetPlayerCar(0);
        float since = g_worldTime - car->lastBoostTime;
        if (since >= 0.0f && since <= 0.9f)
            recent = true;
        else
            recent = false;
        if (car->boost > 2.0f && !recent) {
            for (int i = 0; i < NUM_SPRITES; i++) {
                if (m_sprites[i]) {
                    m_owner->players[m_player].view.FreeSprite(pool, m_sprites[i]);
                    m_sprites[i] = 0;
                }
            }
            return;
        }
    }

    if (!m_sprites[LABEL]) {
        m_sprites[LABEL] = view->AllocSprite(pool, root);
        m_sprites[ICON] = view->AllocSprite(pool, root);
        CVec2 pivot(1.0f, 0.5f);
        CVec2 pos(0.0f, 20.0f);
        m_sprites[LABEL]->SetText(&pos, &g_hudManager.white, &g_hudManager.white, kLabelHeight, 1.0f, 0xB, 124.0f,
                                  &pivot, g_textBank->strings[TEXT_BUTTON_PROMPT]);
    }

    float stick = pad->Button16();

    if (stick == 0.0f && !recent && !(g_hudShowIcon && g_game.IsShowingReplay())) {
        CVec4 white;
        white.x = white.y = white.z = white.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(m_sprites[LABEL]->pos.x - 4.0f - 15.0f, 20.0f);
        m_sprites[ICON]->SetImage(&pos, &pivot, &s_buttonSize, &white, m_button, &s_buttonUV.uv0,
                                  &s_buttonUV.uv1, 0);
    } else {
        CHudSprite *icon = m_sprites[ICON];
        icon->pos = CVec2(m_sprites[LABEL]->pos.x - 4.0f, 19.0f)
                  - CVec2(s_iconSize.x, s_iconSize.y * 0.5f);
        icon->size = s_iconSize;
        CVec4 white;
        white.x = white.y = white.z = white.w = 1.0f;
        icon->colour = white;
        icon->draw = HudDrawBoostIcon;
    }

    if (m_bonusEvent && g_raceState.numHumanRacers > 1) {
        if (!m_sprites[BONUS]) {
            m_sprites[BONUS] = view->AllocSprite(pool, root);
            CVec2 pivot(1.0f, 0.0f);
            CVec2 pos(0.0f, 404.0f);
            m_sprites[BONUS]->SetText(&pos, &g_hudManager.white, &g_hudManager.white, 22.0f, 1.0f, 0xB,
                                      kScreenRight - 30.0f, &pivot,
                                      g_textBank->strings[TEXT_BONUS_EVENT]);
        }
    } else if (m_sprites[BONUS]) {
        view->FreeSprite(pool, m_sprites[BONUS]);
        m_sprites[BONUS] = 0;
    }
}
