// CB3HUDCrashTimer: the big digit that counts down the last five seconds.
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
#include <float.h>
#include "core/maths.h"
#include "cg1/wstring.h"
#include "hud/countdownwidget.h"
#include "hud/signstyle.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText 0x1C1B20
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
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

// Must stay a wrapper: a direct call from Refresh changes how IntToWStr 0x1B2EF0 takes its arguments.
static __forceinline void CrashTimerDigits(wchar_t *p, int n)
{
    IntToWStr(p, n, 1, 0);
}

// The countdown tick. Must stay a wrapper: a direct call from Refresh changes how FindSound 0x1C9E50 takes its arguments.
static __forceinline void CrashTimerTick()
{
    g_sfx.Play(g_sfx.m_gameBank, SOUND_TIMER, 1.0f, 1.0f, false, 0.0f);
}

// FUNCTION: 0x0004fa10
// Shows the last five seconds as a big red digit that grows as it fades, with a tick at each new second. They are those of
// the player's crash, or, while his car is not wrecked, those of the event's time limit (without a limit timeLimit is -1, and no
// digit appears). With m_allRacers it is the crash that ends first, and the limit only while nobody is wrecked.
void CB3HUDCrashTimer::Refresh()
{
    bool any = false;
    float timeLeft = FLT_MAX;
    float rowY;
    if (m_allRacers) {
        rowY = krSharedCountdownY;
        int n = g_raceState.numRacers;
        if (n > 0) {
            CRacerSlotRec *slot = g_playerSlots;
            CRacerTimer *timer = g_racerTimers;
            do {
                if (((CCarEntity *)slot->car)->m_crashed) {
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
        if (((CCarEntity *)g_playerSlots[m_slot].car)->m_crashed) {
            timeLeft = g_racerTimers[m_slot].timeLeft;
            any = true;
        }
    }
    if (!any)
        timeLeft = g_raceState.racerPool[0].progress.timeLimit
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
        // 0x1C1B20 (CHudSprite is the same sprite as CFeSpriteDef)
        ((CFeSpriteDef *)spr)->SetupFontText(size, (CFont *)g_graphicsManager.m_font, &anchor, &pivot, &colour, (const unsigned short *)m_text, DrawFeCaptionTextB);
    }
    spr->textScale = CVec2(1.0f / spr->size.x, 1.0f / spr->size.y);
    spr->style = &g_signStyle[1];  // 0x54F530
}
