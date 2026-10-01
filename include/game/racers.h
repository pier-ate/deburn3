// The racer records the rumble and race code index by player (0x0073A1D0, stride 0x27E0) and the
// number of local players (0x0073A1C0). Only the fields used so far are named.
//
// MERGE ITEM: include/hud/racestate.h (CRaceState at 0x73A184, CRacer racerPool[8] at +0x4C) and
// include/vehicle/netsnapshot.h (numLocal at 0x73A1C0) describe the same block; unify.
#ifndef GAME_RACERS_H
#define GAME_RACERS_H

struct CRacerRecord                     // 0x27E0 bytes
{
    char pad0000[0x134c];
    int  state;                         // +0x134C 0 = not racing, 3 = (crashed/finished?)
    char pad1350[0x27d8 - 0x1350];
    bool out;                           // +0x27D8
    char pad27d9[0x27e0 - 0x27d9];
};

extern int          g_numLocalRacers;   // 0x0073A1C0
extern CRacerRecord g_racers[8];        // 0x0073A1D0

inline CRacerRecord *GetRacer(int i)
{
    if (i < g_numLocalRacers)
        return &g_racers[i];
    return 0;
}

#endif
