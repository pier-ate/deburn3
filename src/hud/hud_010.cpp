// HUD view anchors, state changes, widget registration and the race position widget
// (provisional; config/tu_split.csv tu 103, 0x53BE0-0x54610, .CRT$XCU seg 97).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/positionwidget.h"
#include "audio/sfxplayer.h"

#include <float.h>
#include "core/conv.h"

// FUNCTION: 0x00053be0
CVec2 CHudPlayer::AnchorPos(int anchor)
{
    if (anchor == 8)
        return CVec2(0.0f, 0.0f);
    CVec2 size = rectMax - rectMin;
    CVec2 offset = g_hudAnchors[anchor] * size;
    return rectMin + offset;
}

// FUNCTION: 0x00053c90
CVec2 CHudPlayer::PivotPos(const CVec2 &pivot)
{
    CVec2 size = rectMax - rectMin;
    CVec2 offset = pivot * size;
    return rectMin + offset;
}

// FUNCTION: 0x00053d20
void CHudPlayer::SetState(int newState)
{
    if (state == newState)
        return;
    if (fade > 0.0f) {
        pending = newState;
        return;
    }
    if (newState != 4) {
        CRacer *racer = &g_raceState.racerPool[player];
        if (racer && g_raceState.racerPool[player].progress.state == 3)
            return;
    }
    prevState = state;
    state = newState;
    pending = 6;
    if (newState != 2 && prevState != 2)
        fade = 0.4f;
    else
        fade = 0.0f;
    int mask = g_hudStateMasks[newState];
    for (CHudWidget *w = widgets; w; w = w->m_next) {
        bool on = (w->m_flags & mask) != 0;
        w->Slot2(on, state, prevState);
        w->SetFade(0.0f, on, state, prevState);
    }
}

// FUNCTION: 0x00053de0
void CHudWidget::Register(int player, CHud *owner, int nPools, int nSprites, int nTexts)
{
    CHudPlayer *p = &owner->players[player];
    m_poolId = (short)p->nPools;
    p->nPools += nPools;
    p->nSprites += nSprites;
    p->nTexts += nTexts;
    m_next = p->widgets;
    p->widgets = this;
    g_hudMaxTexts = MaxInt(p->nTexts, g_hudMaxTexts);
    g_hudMaxSprites = MaxInt(p->nSprites, g_hudMaxSprites);
    g_hudMaxPools = MaxInt(p->nPools, g_hudMaxPools);
}

// FUNCTION: 0x00053ed0 (NONMATCHING: game has this=EBX, player=[ebp+8] on the stack (imul esi,esi,0x27e0), ours this=[ebp+8] in ESI and frame 0x54 vs 0x48; tried: declaration orders incl. (flags, anchor, player, ...) (the game's EAX=flags, ECX=anchor; same 276, reverted since hud_009 calls positionally), named CVec2 0.75 temp (276), root local (276), float-pair stores (283), no CVec2 size local (317), plus no colour CVec4 (341); suspect: alignment/CVec2-CVec4 body shape makes this stack-based (R11/esc44 wrappers around CHudWidget::Init, Refresh, SetText); best score 276)
bool CPositionWidget::Init(int player, int anchor, int flags, bool flashLead, bool useSlot,
                           bool compact)
{
    CHudWidget::Init(1, player, 4, 1, anchor, flags);
    if (m_owner->layoutMode == 2) {
        CVec2 full(0.75f, 0.75f);
        m_root->size = full;
    }

    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = &g_raceState.racerPool[player].progress;
    m_pulse = 0.0f;
    m_flashLead = flashLead;
    m_leadFlash = 0.0f;
    m_useSlot = useSlot;
    m_compact = compact;
    for (int i = NUM_SPRITES - 1; i >= 0; i--) {
        CHudSprite *root = m_root;
        m_sprites[i] = view->AllocSprite(pool, root);
    }

    m_totalText[0] = '/';
    m_totalText[2] = 0;
    m_posText[1] = 0;

    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(0.0f, kHudTop - 22.0f);
    m_sprites[LABEL]->SetText(&pos, &g_hud.white, &g_hud.white, kSafeMarginY, 1.0f, 9, FLT_MAX,
                              &pivot, g_textBank->strings[TEXT_POSITION]);

    float width;
    if (m_compact)
        width = 148.0f;
    else
        width = 125.0f;
    CHudSprite *bar = m_sprites[BAR];
    CVec2 size(width, 27.0f);
    float texScale = 19.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    bar->u = 0.0f;
    bar->v = texScale / size.x * size.y;
    bar->pos = CVec2(-30.0f, 14.0f) - size * CVec2(0.0f, 0.5f);
    bar->size = size;
    bar->colour = g_hud.barColour;
    bar->draw = HudDrawBar;
    Refresh();

    CHudSprite *number = m_sprites[POSITION];
    CVec2 totalPivot;
    totalPivot.x = 0.0f;
    if (m_compact) {
        totalPivot.y = 0.0f;
        pos = CVec2(number->size.x + number->pos.x + 1.0f, m_sprites[LABEL]->pos.y);
    } else {
        totalPivot.y = g_hudFont->baseline;
        pos = CVec2(number->size.x + number->pos.x + 1.0f,
                    number->size.y * totalPivot.y + number->pos.y);
        m_sprites[LABEL]->pos = CVec2(pos.x, m_sprites[LABEL]->pos.y);
    }
    CVec4 colour = Lerp(g_hud.colourLo, g_hud.colourHi, 0.25f);
    m_sprites[TOTAL]->SetText(&pos, &colour, &g_hud.colourHi, kHudTextHeight, 1.5f, 1, FLT_MAX,
                              &totalPivot, m_totalText);
    return true;
}

// FUNCTION: 0x00054240  (NONMATCHING: first draft; branch layout and the tail jumps into Refresh)
void CPositionWidget::Update(float dt)
{
    bool countChanged = m_shownCount != g_raceState.numHumanRacers;
    bool posChanged;
    if (m_useSlot)
        posChanged = m_shownPos != *(int *)((char *)m_progress + 4);
    else
        posChanged = m_shownPos != m_progress->rank;
    if (posChanged || countChanged) {
        if (m_progress->time > 0.0f) {
            m_pulse = 0.1f;
            Refresh();
            return;
        }
    } else if (m_pulse > 0.0f) {
        m_pulse -= dt;
        if (m_pulse < 0.0f)
            m_pulse = 0.0f;
    }
    Refresh();
}

// FUNCTION: 0x000542d0  (NONMATCHING: first draft; the game calls the out-of-line Lerp (0x340E0) for the two flash blends)
void CPositionWidget::Refresh()
{
    CONV_STACK_THIS();
    float scale = m_pulse * 2.5f;
    CVec4 colour;
    colour = g_hud.colourLo;
    CVec4 colour2 = Lerp(g_hud.colourLo, g_hud.colourHi, 0.75f);
    CRaceProgress *progress = m_progress;
    if (m_useSlot)
        m_shownPos = *(int *)((char *)progress + 4);
    else
        m_shownPos = progress->rank;
    m_shownCount = g_raceState.numHumanRacers;
    if (m_flashLead && progress->rank == g_raceState.numHumanRacers) {
        float f = 0.0f;
        float t;
        if (m_leadFlash > 0.0f) {
            if (m_leadFlash <= 0.5f) {
                f = m_leadFlash * 2.0f;
                if (f > 0.95f)
                    g_sfx.PlayTimerTick(0.9f);
            }
            t = m_leadFlash - g_frameTime;
        } else {
            t = 1.0f;
        }
        m_leadFlash = t;
        scale = f * f * 0.25f;
        colour = Lerp(colour, g_hud.colourHi, f);
        colour2 = Lerp(colour2, g_hud.colourMid, f);
    }
    m_totalText[1] = (wchar_t)(m_shownCount + '0');
    m_posText[0] = (wchar_t)(m_shownPos + '0');

    CVec2 pos, pivot;
    float height;
    if (m_compact) {
        CHudSprite *label = m_sprites[LABEL];
        pos = CVec2(label->size.x + label->pos.x + 4.0f, label->pos.y);
        pivot = CVec2(0.0f, 0.06f);
        height = 40.0f;
    } else {
        pos = CVec2(0.0f, 47.0f);
        pivot = CVec2(0.0f, g_hudFont->baseline);
        height = 56.0f;
    }
    m_sprites[POSITION]->SetText(&pos, &colour, &colour2, height, 1.5f, 0x41, FLT_MAX, &pivot,
                                 m_posText);

    CHudSprite *number = m_sprites[POSITION];
    number->pos = number->pos - number->size * (scale * 0.5f);
    number->size = number->size * (scale + 1.0f);
}
