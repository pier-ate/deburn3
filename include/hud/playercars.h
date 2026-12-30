// The human players' cars and the part of the vehicle manager that finds them. The race state and racers are in
// include/game/racers.h.
#ifndef HUD_PLAYERCARS_H
#define HUD_PLAYERCARS_H

#include "core/inobject.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"         // CVehicle

// The human players' cars: 2 x 0x4AD0 at 0x0060EA00+0x59490 (vtable 0x3B1160, classes.md 4.1).
#define g_playerCars IN_OBJECT(g_world, 0x59490, CVehicle (*)[2])  // 0x00667E90
#define g_numPlayers IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90

// The vehicle manager at 0x0064B310 (inside the entity manager, 0x60EA00+0x3C910) that holds the
// player cars (+0x1CB80) and their count (+0xE6C80). A short view of CVehicleBank (vehicle/vehiclebank.h), for files that need no more.
struct CCarMgr
{
    char        pad00000[0x1CB80];
    CVehicle    cars[2];                // +0x1CB80 (0x00667E90)
    char        pad26120[0xE6C80 - 0x26120];
    int         numPlayers;             // +0xE6C80 (0x00731F90)

    // 0x0001A8F0. Must stay `noinline`: the game calls it.
    __declspec(noinline) CVehicle *GetPlayerCar(int player)
    {
        if (player < numPlayers)
            return &cars[player];
        return 0;
    }
};
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310

inline CVehicle *GetPlayerCar(int player)
{
    if (player < g_numPlayers)
        return &g_playerCars[player];
    return 0;
}

#endif
