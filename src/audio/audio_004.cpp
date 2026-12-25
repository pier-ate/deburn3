// Race timer ticks (provisional; config/tu_split.csv tu 398, 0x1418A0-0x1419F0, .CRT$XCU segment
// 379; header blocks H1 H2 H3 H5 H4).
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "game/racers.h"

static const CgsID kTimerSound = 0xBD69B91E81C00000ui64;   // "TIMER"

// The game-mode rules object whose single-player game skips the timer tick (placeholder).
#define g_mode4D4BD8 IN_OBJECT(g_game, 0x2da38, CB3GameMode *)  // 0x004D4BD8

// A racer's flag at +0x18FA (CRaceProgress + 0x82A) that silences the tick (placeholder).
// TODO(merge): a field of game/racers.h's CRaceProgress.
static inline bool TickMuted(const CRacer &racer)
{
    return ((const char *)&racer)[0x18FA] != 0;
}

// FUNCTION: 0x001418a0
// One tick of the race timer; every tenth tick is played at the caller's volume, the rest at half.
void CSfxPlayer::PlayTimerTick(float volume)
{
    if (!m_busy) {
        if (!g_game.IsShowingReplay()) {
            for (int i = 0; i < g_raceState.numLocal; i++)
                if (TickMuted(g_raceState.racerPool[i]))
                    return;
        }
        if (g_game.current && g_game.current->mode == &g_mode4D4BD8 && g_raceState.numHumanRacers == 1)
            return;
        int ticks = ++m_tickCount;
        m_busy = 5;
        if (ticks % 10 != 0)
            volume = 0.5f;
        Play(m_channelA, kTimerSound, volume, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141950
// Ticks once per second over the last five seconds.
void CSfxPlayer::PlayCountdownTick5(float left)
{
    int second = (int)left;
    bool counting = second >= 0 && second < 5;
    if (!counting) {
        m_lastTick = 999;
        return;
    }
    if (second < m_lastTick) {
        Play(m_channelA, kTimerSound, 0.75f, 1.0f, false, 0.0f);
        m_lastTick = second;
    }
}

// FUNCTION: 0x001419a0
// Ticks once per second over the last ten seconds.
void CSfxPlayer::PlayCountdownTick10(float left)
{
    int second = (int)left;
    bool counting = second >= 0 && second < 10;
    if (!counting) {
        m_lastTick = 999;
        return;
    }
    if (second < m_lastTick) {
        Play(m_channelA, kTimerSound, 0.75f, 1.0f, false, 0.0f);
        m_lastTick = second;
    }
}
