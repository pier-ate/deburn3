// Message widget (provisional; config/tu_split.csv tu 97, 0x50790-0x509B0, .CRT$XCU seg 91).
// 0x508B0 really ends at 0x509B0 (the next TU starts there).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/messagewidget.h"
#include "core/conv.h"

#include <float.h>

// FUNCTION: 0x000508b0  (matches only with HARNESS_STOP_AT_END=1: it ends in a backward jmp, so the default harness runs on into padding and the next function)
bool CMessageWidget::ChooseMessage()
{
    const wchar_t *text;
    switch (m_owner->m_174) {
    case 2: {
        text = g_textBank->strings[m_info->kind + 0x318];
        m_flag = 1;
        switch (m_info->kind) {
        case 1:
            m_style = 1;
            break;
        case 2:
            m_style = 2;
            break;
        case 3:
            m_style = 3;
            break;
        default:
            m_style = 4;
            break;
        }
        break;
    }
    case 8: {
        int player = m_racer->progress.playerIndex;
        CRacer *other = &g_raceState.racerPool[1 - player];
        if (ProgressField08(other) == 0)
            return false;
        bool mine = m_info->mode == 5;
        bool theirs = ProgressField608(other) == 5;
        if (mine == theirs) {
            text = g_textBank->strings[0x259];
            m_style = 1;
        } else if (mine) {
            text = g_textBank->strings[0x357];
            m_style = 1;
        } else {
            text = g_textBank->strings[0x358];
            m_style = 4;
        }
        break;
    }
    default:
        return false;
    }
    FormatTitleText(m_text, text, 0x80, true);
    return true;
}

// FUNCTION: 0x00050790  (NONMATCHING: the game reloads m_sprite from memory right after storing it (EDI for SetPromptText) and orders the argument set-up differently; tried: pivot/pos declaration order, local sprite pointer)
void CMessageWidget::Update(float dt)
{
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    if (ProgressField08(m_racer) != 0) {
        if (m_timer == -1.0f)
            m_timer = 0.5f;
        if (m_timer > 0.0f) {
            m_timer -= g_timeStep;
            if (m_timer <= 0.0f) {
                if (ChooseMessage()) {
                    m_timer = 0.0f;
                    m_sprite = view->AllocSprite(pool, m_root);
                    CVec2 pivot = g_hudAnchors[m_anchor];
                    CVec2 pos(0.0f, 0.0f);
                    m_sprite->SetPromptText(g_hudFont, m_text, &pos, &pivot, &g_hudBarColour,
                                            m_style, m_flag, 0, 64.0f, 0, FLT_MAX);
                    return;
                }
                m_timer += g_timeStep;
            }
        }
    }
}
