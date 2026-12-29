// CMessageWidget: one big text, the result of the event, half a second after the racer's race is over.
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
#include "hud/messagewidget.h"
#include "core/conv.h"

#include <float.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krMessageTextHeight = 64.0f;
const float krMessageDelay      = 0.5f;

// FUNCTION: 0x00050790
// Waits krMessageDelay once the racer's race is over, then makes the text once. While there is no message yet it tries again
// in every frame.
void CMessageWidget::Update(float dt)
{
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    if (m_racer->progress.finishReason != FINISH_NONE) {
        if (m_timer == -1.0f)
            m_timer = krMessageDelay;
        if (m_timer > 0.0f) {
            m_timer -= g_timeStep;
            if (m_timer <= 0.0f) {
                if (ChooseMessage()) {
                    m_timer = 0.0f;
                    CHudSprite **slot = &m_sprite;          // must stay: the sprite is read back through it for the call
                    m_sprite = view->AllocSprite(pool, m_root);
                    CVec2 pos(0.0f, 0.0f);
                    CVec2 pivot = g_hudAnchors[m_anchor];
                    (*slot)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_hudManager.white, m_style, m_sizeIndex, PROMPTTYPE_STILL, krMessageTextHeight, m_text, 0, FLT_MAX);
                    return;
                }
                m_timer += g_timeStep;
            }
        }
    }
}

// FUNCTION: 0x000508b0
// Picks the text and its style by the HUD's layout: in a split-screen race "YOU FINISHED 1st" and so on in
// gold, silver, bronze or red; in a split-screen Road Rage, once both players are done, YOU WON, YOU LOST or, if both or
// neither won, "Finished". false = nothing to show.
bool CMessageWidget::ChooseMessage()
{
    const wchar_t *text;
    switch (m_owner->hudLayout) {
    case HUDTYPE_SPLIT_RACE: {
        text = g_textBank->strings[m_result->rank + TEXT_NO_MEDAL];     // the texts behind that one: YOU FINISHED 1st ..
        m_sizeIndex = 1;
        switch (m_result->rank) {       // the place
        case 1:
            m_style = PROMPTSTYLE_GOLD;
            break;
        case 2:
            m_style = PROMPTSTYLE_SILVER;
            break;
        case 3:
            m_style = PROMPTSTYLE_BRONZE;
            break;
        default:
            m_style = PROMPTSTYLE_RED;
            break;
        }
        break;
    }
    case HUDTYPE_SPLIT_ROAD_RAGE: {
        int player = m_racer->progress.playerIndex;
        CRacer *other = &g_raceState.racerPool[1 - player];
        if (other->progress.finishReason == FINISH_NONE)
            return false;
        bool mine = m_result->finishReason == FINISH_WON;
        bool theirs = other->progress.finalScore.finishReason == FINISH_WON;
        if (mine == theirs) {
            text = g_textBank->strings[TEXT_FINISHED];
            m_style = PROMPTSTYLE_GOLD;
        } else if (mine) {
            text = g_textBank->strings[TEXT_YOU_WON];
            m_style = PROMPTSTYLE_GOLD;
        } else {
            text = g_textBank->strings[TEXT_YOU_LOST];
            m_style = PROMPTSTYLE_RED;
        }
        break;
    }
    default:
        return false;
    }
    FormatTitleText(m_text, text, 0x80, true);
    return true;
}
