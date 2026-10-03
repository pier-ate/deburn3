// In-race award widget (V079, vtable 0x3AB38C; config/tu_split.csv tu 105, 0x54610-0x57040).
// Only the small members are decompiled so far; the 0x54700 refresh and the rest of the TU are not.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/strikeout.h"
#include "game/raceobj.h"

// FUNCTION: 0x00054610
int CStrikeIcon::IsDone()
{
    if (duration <= time)
        return 1;
    return 0;
}

// FUNCTION: 0x00056550
bool StrikeIconRunning(CStrikeIcon *icon)
{
    if (icon->duration <= icon->time)
        return false;
    return true;
}

// FUNCTION: 0x00054b20 ?Update@CStrikeWidget@@UAEXM@Z
void CStrikeWidget::Update(float dt)
{
    Tick(dt);
    Refresh();
    m_icon.Advance(dt);
}

// FUNCTION: 0x00054c30 ?SetFade@CStrikeWidget@@UAEXM_NHH@Z
void CStrikeWidget::SetFade(float t, bool fadeIn, int a, int b)
{
    if (t == 1.0f && m_icon.tex0)
        m_icon.Free();
}

// FUNCTION: 0x00054bf0 ?FindAward@CStrikeWidget@@QAEPBUSAwardRow@@XZ (NONMATCHING: the game decrements the row counter before the compare and loops on jne; ours compares first and ends on jg; tried: for/do-while, 0- and 1-based table, unsigned counter, pointer temp)
const SAwardRow *CStrikeWidget::FindAward()
{
    CStrikeProgress *p = m_progress;
    if (p->Combo()->m_showAward) {
        unsigned award = p->Combo()->m_award;
        if (award) {
            for (int i = NUM_AWARD_ROWS; i > 0; i--)
                if (g_awardRows[i].award == award)
                    return &g_awardRows[i];
        }
    }
    return 0;
}

// FUNCTION: 0x00054c60 ?Slot2@CStrikeWidget@@UAEX_NHH@Z
void CStrikeWidget::Slot2(bool on, int state, int prevState)
{
    if (m_icon.tex0 && m_icon.duration > m_icon.time)
        m_icon.time = m_icon.duration;
    if (state == 2) {
        m_timer = 0.5f;
        m_award = 0;
    }
}

// FUNCTION: 0x000561a0 ?Free@CStrikeIcon@@QAEXXZ
void CStrikeIcon::Free()
{
    if (tex0) {
        dict->Free(tex0, layerA);
        tex0 = 0;
    }
    if (tex1) {
        dict->Free(tex1, layerA);
        tex1 = 0;
    }
    if (tex2) {
        dict->Free(tex2, layerB);
        tex2 = 0;
    }
    state = 3;
}

// FUNCTION: 0x00056120 ?Advance@CStrikeIcon@@QAEXM@Z
void CStrikeIcon::Advance(float dt)
{
    if (state == 3)
        return;
    time = dt + time;
    switch (state) {
    case 0:
        if (stage[0](this))
            return;
        state = 1;
    case 1:
        if (stage[1](this))
            return;
        state = 2;
    case 2:
        if (stage[2](this))
            return;
        state = 3;
        Free();
    }
}

// The game calls the header inline CScoreCombo::Post (0x199350) out of line from here.
#pragma inline_depth(0)
// FUNCTION: 0x00054b50 ?Tick@CStrikeWidget@@QAEXM@Z
void CStrikeWidget::Tick(float dt)
{
    CStrikeProgress *p = m_progress;
    if (p->car->m_18fa && m_owner->players[m_player].state == 2) {
        m_timer = m_timer - dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            int msg;
            if (p->m_5bf)
                msg = 0x81;
            else
                msg = (p->m_506 ? 1 : 0) + 0x7F;
            if (msg > m_award && !g_race.IsShowingReplay()) {
                m_award = msg;
                ((CScoreCombo *)m_progress->combo)->Post(msg, 0, -1, false);
            }
        }
    }
}
#pragma inline_depth()
