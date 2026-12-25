// The player cars the HUD reads. The race state and racers (CRaceState, CRacer, CRaceProgress)
// moved to include/game/racers.h (header consolidation).
// MERGE ITEM: CPlayerCar (0x00667E90, stride 0x4AD0) overlaps include/vehicle/carentity.h's
// CCarEntity (speed at +0xBC in both); it belongs with the vehicle code.
#ifndef HUD_RACESTATE_H
#define HUD_RACESTATE_H

#include "core/inobject.h"
#include "game/racers.h"

// The human players' cars: 2 x 0x4AD0 at 0x0060EA00+0x59490 (vtable 0x3B1160, classes.md 4.1).
struct CPlayerCar
{
    char  pad0000[0xBC];
    float speed;                        // 0x0BC metres per second
    char  pad00C0[0x1408 - 0xC0];
    float steerRight;                   // 0x1408 (hud_003; placeholder meaning)
    float steerLeft;                    // 0x140C
    char  pad1410[0x1530 - 0x1410];
    float boost;                        // 0x1530 (hud_006: > 2 hides the prompt)
    char  pad1534[0x3A74 - 0x1534];
    float lastBoostTime;                // 0x3A74
    char  pad3A78[0x4AD0 - 0x3A78];

    float GetSpeed() const;             // 0x00059840 (hud_013; this=EAX, ret XMM0; called from 0x16CE12)
};
#define g_playerCars IN_OBJECT(g_world, 0x59490, CPlayerCar (*)[2])  // 0x00667E90
#define g_numPlayers IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90

// The vehicle manager at 0x0064B310 (inside the entity manager, 0x60EA00+0x3C910) that holds the
// player cars (+0x1CB80) and their count (+0xE6C80). Out-of-line copy of GetPlayerCar at
// 0x0001A8F0 (this=ECX, player=EAX), heading src/app/worldtime.cpp's module; called by 0x18C62E.
struct CCarMgr
{
    char        pad00000[0x1CB80];
    CPlayerCar  cars[2];                // +0x1CB80 (0x00667E90)
    char        pad26120[0xE6C80 - 0x26120];
    int         numPlayers;             // +0xE6C80 (0x00731F90)

    CPlayerCar *GetPlayerCar(int player)
    {
        if (player < numPlayers)
            return &cars[player];
        return 0;
    }
};
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310

inline CPlayerCar *GetPlayerCar(int player)
{
    if (player < g_numPlayers)
        return &g_playerCars[player];
    return 0;
}

#endif
