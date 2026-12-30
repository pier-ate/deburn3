// The ticks of a clock in a race (CSfxPlayer): for the last place, for a time to beat and for the end of a Road Rage.
#include "core/inobject.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "game/racers.h"

static const CgsID kTimerSound = 0xBD69B91E81C00000ui64;   // "TIMER"

// The rules object of the Eliminator: its timer no longer ticks when only one racer is left.
#define g_lapEliminatorLogic IN_OBJECT(g_game, 0x2da38, CB3StageLogic *)  // 0x004D4BD8

// No ticks while a local player crashes: the racer's byte at +0x18FA is progress.crashing (game/racers.h).
static inline bool TickMuted(const CRacer &racer)
{
    return ((const char *)&racer)[0x18FA] != 0;
}

// FUNCTION: 0x001418a0
// The tick that goes with the flashing of the last place in the HUD (hud/pos.cpp); every tenth tick is played at the
// caller's volume, the rest at half. At most one tick in five frames (m_busy).
void CSfxPlayer::PlayTimerTick(float volume)
{
    if (!m_busy) {
        if (!g_game.IsCrashMode()) {
            for (int i = 0; i < g_raceState.numLocal; i++)
                if (TickMuted(g_raceState.racerPool[i]))
                    return;
        }
        if (g_game.current && g_game.current->mode == &g_lapEliminatorLogic && g_raceState.numActiveRacers == 1)
            return;
        int ticks = ++m_tickCount;
        m_busy = 5;
        if (ticks % 10 != 0)
            volume = 0.5f;
        Play(m_gameBank, kTimerSound, volume, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141950
// Ticks once per second over the last five seconds before a time to beat runs out (hud/timewidget.cpp).
void CSfxPlayer::PlayCountdownTick5(float left)
{
    int second = (int)left;
    bool counting = second >= 0 && second < 5;
    if (!counting) {
        m_lastTick = 999;
        return;
    }
    if (second < m_lastTick) {
        Play(m_gameBank, kTimerSound, 0.75f, 1.0f, false, 0.0f);
        m_lastTick = second;
    }
}

// FUNCTION: 0x001419a0
// Ticks once per second over the last ten seconds of a Road Rage's time limit (sfxplayer.cpp).
void CSfxPlayer::PlayCountdownTick10(float left)
{
    int second = (int)left;
    bool counting = second >= 0 && second < 10;
    if (!counting) {
        m_lastTick = 999;
        return;
    }
    if (second < m_lastTick) {
        Play(m_gameBank, kTimerSound, 0.75f, 1.0f, false, 0.0f);
        m_lastTick = second;
    }
}
