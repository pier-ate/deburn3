// Countdown widget (provisional; config/tu_split.csv tu 94, 0x4F990-0x4FCA0, .CRT$XCU seg 88).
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/screen.h"
#include "core/consts/fifty.h"
#include "core/consts/oldnames.h"
#include <float.h>
#include "core/maths.h"
#include "cg1/wstring.h"
#include "hud/countdownwidget.h"
#include "hud/signstyle.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 101 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krOwnCountdownY    = 80.0f;
const float krSharedCountdownY = 216.0f;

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

// esc602: IntToWStr through an inline candidate. Refresh (a CVec4 local: a 16-class caller) calling it directly
// took IntToWStr 0x1B2EF0's dst out of EAX for the whole program (keep-ddmin round 4 named this object, stubbing
// named Refresh). esc600's rule.
static __forceinline void CrashTimerDigits(wchar_t *p, int n)
{
    IntToWStr(p, n, 1, 0);
}

// esc683: the countdown tick through an inline candidate. Refresh (aligned for its CVec4) calling Play directly
// took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2 named this object). esc568's rule.
static __forceinline void CrashTimerTick()
{
    g_sfx.Play(g_sfx.m_channelA, 0xBD69B91E81C00000ui64, 1.0f, 1.0f, false, 0.0f);
}

// FUNCTION: 0x0004fa10
// Matching (esc297): the harness SetupFontText 0x1C1B20 must keep to XMM0-3 as the game's body does
// (HUD_FONTTEXT_GAMEBODY in hud_002.standins.cpp); the caller then keeps 1.0 in XMM4 across the call.
// Earlier: block-scoped pivot/anchor (50 -> 24), size stored after colour (-> 20).
// Shows the soonest finishing timer's last five seconds as a big digit: the string is rebuilt
// every frame, and a tick plays when the second changes.
void CB3HUDCrashTimer::Refresh()
{
    bool any = false;
    float timeLeft = FLT_MAX;
    float rowY;
    if (m_allRacers) {
        rowY = krSharedCountdownY;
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
        rowY = krOwnCountdownY;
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
        CrashTimerDigits(out, value);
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
            CrashTimerTick();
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
        ((CFeSpriteDef *)spr)->SetupFontText(size, (CFont *)g_graphicsManager.m_font, &anchor, &pivot, &colour, (const unsigned short *)m_text, DrawFeCaptionTextB);
    }
    spr->textScale = CVec2(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(SHudSignStyle **)((char *)spr + 0x2C) = &g_signStyle[1];  // 0x54F530
}
