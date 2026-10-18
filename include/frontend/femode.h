// The front end's access to the F01 game-mode rules object (g_game.current->mode). Was a separate
// slot view (CFeModeView); its slots 7 (OnQuit), 13 and 46 (CanRestart) are now in CB3GameMode
// (include/gamemodes/gamemode.h).
#ifndef FRONTEND_FEMODE_H
#define FRONTEND_FEMODE_H

#include "game/raceobj.h"
#include "gamemodes/gamemode.h"

inline CB3GameMode *FeCurrentMode() { return g_game.current->mode; }

extern bool g_fe_5A3759;                // 0x005A3759

#endif
