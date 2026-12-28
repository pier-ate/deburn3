// CLapCounter: not laps, but the round and the turn of the crash tournament. It is a second view of the tournament task,
// CB3TurnBasedCrashChallenge (track/racetasks.h), in the same memory: CB3Game::lapCounter (g_game+0x2E0D0, 0x004D5270).
#ifndef TRACK_LAPCOUNTER_H
#define TRACK_LAPCOUNTER_H

struct CLapCounter
{
    char          pad00[0xb0];
    unsigned char lap[2];               // +0xB0 the round and the player whose turn it is (m_round, m_race)
    unsigned char numLaps[2];           // +0xB2 how many there are of each (m_numRounds, m_numRaces)

    bool IsOnLastLap();                 // 0x0002DD30 (this=ECX) the last turn of the round
};

#endif
