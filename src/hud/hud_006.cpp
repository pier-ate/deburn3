// Button-prompt widget (provisional; config/tu_split.csv tu 99, 0x511C0-0x51650, .CRT$XCU seg 93).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/buttonwidget.h"

#include <float.h>

static float   kLabelHeight = 27.0f;    // 0x0054F838
// The button graphic: texels (1,1)-(31,31) of a 32x32 texture (seg 93's constructor, 0x266790).
static CUVRect s_buttonUV(CVec2(32.0f, 32.0f), CVec2(1.0f, 1.0f), CVec2(31.0f, 31.0f)); // 0x0054F800

static CVec2 s_iconSize(54.0f, 36.0f);  // 0x003FD220
static CVec2 s_buttonSize(30.0f, 30.0f); // 0x003FD228

// FUNCTION: 0x000511c0  (NONMATCHING: harness gives the CHudWidget::Init stand-in this in EBX in this build (stack in the game and in the other HUD builds))
bool CButtonWidget::Init(int player, int anchor, int flags)
{
    CHudWidget::Init(1, player, 3, 0, anchor, flags);
    m_sprites[ICON] = 0;
    m_sprites[LABEL] = 0;
    m_sprites[BONUS] = 0;
    m_button = g_hudTextures->Find("A_Button");
    m_bonusEvent = false;
    if (g_race.current && g_race.current->owner == reinterpret_cast<CTask *>(&g_race.sub) && g_race.sub.event)
        m_bonusEvent = IsBonusEvent(g_race.sub.event->id);
    return true;
}

// FUNCTION: 0x00051230  (NONMATCHING: register allocation (this ESI/EDI swapped), FreeSprite and IsShowingReplay stand-in conventions, frame size)
void CButtonWidget::Update(float dt)
{
    CHudSprite *root = m_root;
    CHudView *view = &m_owner->views[m_player];
    int pool = m_poolId;
    CPlayerInput *pad = *g_playerInputs;
    bool recent = false;

    if (g_race.IsShowingReplay()) {
        CPlayerCar *car = GetPlayerCar(0);
        float since = g_worldTime - car->lastBoostTime;
        if (since >= 0.0f && since <= 0.9f)
            recent = true;
        else
            recent = false;
        if (car->boost > 2.0f && !recent) {
            for (int i = 0; i < NUM_SPRITES; i++) {
                if (m_sprites[i]) {
                    m_owner->views[m_player].FreeSprite(pool, m_sprites[i]);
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
        m_sprites[LABEL]->SetText(&pos, &g_hudWhite, &g_hudWhite, kLabelHeight, 1.0f, 0xB, 124.0f,
                                  &pivot, g_textDB->strings[TEXT_BUTTON_PROMPT]);
    }

    float stick = 0.0f;
    if (pad->state->connected)
        stick = pad->state->trigger;
    if (Abs(stick) > 0.15f)
        pad->lastActive = g_padTime;
    if (stick > 1.0f)
        stick = 1.0f;

    if (stick == 0.0f && !recent && !(g_hudShowIcon && g_race.IsShowingReplay())) {
        CVec4 white;
        white.x = white.y = white.z = white.w = 1.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(m_sprites[LABEL]->pos.x - 4.0f - 15.0f, 20.0f);
        m_sprites[ICON]->SetImage(&pos, &white, m_button, &s_buttonUV.uv0, 0, &s_buttonSize,
                                  &pivot, &s_buttonUV.uv1);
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
            m_sprites[BONUS]->SetText(&pos, &g_hudWhite, &g_hudWhite, 22.0f, 1.0f, 0xB,
                                      kScreenRight - 30.0f, &pivot,
                                      g_textDB->strings[TEXT_BONUS_EVENT]);
        }
    } else if (m_sprites[BONUS]) {
        view->FreeSprite(pool, m_sprites[BONUS]);
        m_sprites[BONUS] = 0;
    }
}
