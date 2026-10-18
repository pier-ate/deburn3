// Countdown widget (provisional; config/tu_split.csv tu 94, 0x4F990-0x4FCA0, .CRT$XCU seg 88).
#include "core/hconst/h1.h"             // seg 88: H1 H2 H3 H4 H5
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include <float.h>
#include "core/maths.h"
#include "cg1/wstring.h"
#include "hud/countdownwidget.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20

// FUNCTION: 0x0004f990
bool CB3HUDCrashTimer::Init(int player, int anchor, int flags, bool allRacers)
{
    CB3HUDComponent::Init(1, player, 1, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_allRacers = allRacers;
    m_racer = player;
    m_slot = -1;
    m_sprite = view->AllocSprite(pool, m_root);
    return true;
}

// FUNCTION: 0x0004f9e0
void CB3HUDCrashTimer::Update(float dt)
{
    if (m_slot == -1)
        m_slot = g_raceState.racerPool[m_racer].progress.slot;
    Refresh();
}

// FUNCTION: 0x0004fa10  (NONMATCHING regalloc only: constant 1.0 in XMM5 vs game XMM4, size loaded early into XMM3; tried: block-scoped pivot/anchor (50->24), size stored after colour (->20), anchor-before-pivot (worse); suspect: harness stand-in SetupFontText 0x1C1B20 in hud_text_standins.h clobbers XMM4 where the game's body uses XMM0-3 only; best score 20)
// Shows the soonest finishing timer's last five seconds as a big digit: the string is rebuilt
// every frame, and a tick plays when the second changes.
void CB3HUDCrashTimer::Refresh()
{
    bool any = false;
    float timeLeft = FLT_MAX;
    float rowY;
    if (m_allRacers) {
        rowY = 216.0f;
        int n = g_raceState.numRacers;
        if (n > 0) {
            CPlayerSlot *slot = g_playerSlots;
            CRacerTimer *timer = g_racerTimers;
            do {
                if (((CCountdownCar *)slot->car)->m_210) {
                    float v = timer->timeLeft;
                    if (v < timeLeft)
                        timeLeft = v;
                    any = true;
                }
                slot++;
                timer++;
                n--;
            } while (n != 0);
        }
    } else {
        rowY = 80.0f;
        if (((CCountdownCar *)g_playerSlots[m_slot].car)->m_210) {
            timeLeft = g_racerTimers[m_slot].timeLeft;
            any = true;
        }
    }
    if (!any)
        timeLeft = g_raceState.racerPool[0].progress.startTimer
                 - g_raceState.racerPool[0].progress.time;

    int seconds = (int)timeLeft;
    float size = 66.0f;
    CVec4 colour;
    colour = g_hudManager.textColour;
    if (seconds <= 5 && seconds >= 1) {
        int value = seconds;
        wchar_t *out = m_text;
        if (value < 0) {
            value = -value;
            *out++ = g_minusSign;
        }
        IntToWStr(out, value, 1, 0);
        float fraction = timeLeft - Floor(timeLeft);
        float alpha = fraction * 2.0f - 1.0f;
        if (alpha < 0.0f)
            alpha = 0.0f;
        colour.x = 1.0f;
        colour.y = 0.0f;
        colour.z = 0.0f;
        colour.w = alpha;
        size = (1.0f - alpha) * 40.0f + 66.0f;
        if (seconds > 0 && seconds < g_sfx.m_lastTick) {
            g_sfx.Play(g_sfx.m_channelA, 0xBD69B91E81C00000ui64, 1.0f, 1.0f, false, 0.0f);
            g_sfx.m_lastTick = seconds;
        }
    } else {
        m_text[0] = 0x20;
        m_text[1] = 0;
    }

    CHudSprite *spr = m_sprite;
    {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(0.0f, rowY);
        // 0x1C1B20: the 2D library's SetupFontText (CHudSprite is the same sprite as CFeSpriteDef).
        ((CFeSpriteDef *)spr)->SetupFontText((CFont *)g_hudFont, &anchor, &pivot, &colour,
                                             (const unsigned short *)m_text, (PFN_FeSpriteDraw)DrawHudFontText, size);
    }
    spr->textScale = CVec2(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(char **)((char *)spr + 0x2C) = g_hudFontStyle;
}
