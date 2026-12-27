// CLapCounter: lap counters of the current race, CB3Game::lapCounter (g_game+0x2E0D0,
// 0x004D5270; include/game/raceobj.h). Only the lap bytes are known. The memory is that of the tournament task, CB3TurnBasedCrashChallenge (track/racetasks.h).
#ifndef TRACK_LAPCOUNTER_H
#define TRACK_LAPCOUNTER_H

struct CLapCounter
{
    char          pad00[0xb0];
    unsigned char lap[2];               // +0xB0 current lap, per player
    unsigned char numLaps[2];           // +0xB2 laps in the race, per player

    bool IsOnLastLap();                 // 0x0002DD30 (this=ECX)
};

#endif
