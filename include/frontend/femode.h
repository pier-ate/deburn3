// The front end's access to the rules of the running game mode (g_game.current->mode, CB3StageLogic in
// gamemodes/gamemode.h).
#ifndef FRONTEND_FEMODE_H
#define FRONTEND_FEMODE_H

#include "core/inobject.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"

inline CB3StageLogic *FeCurrentMode() { return g_game.current->mode; }

#ifndef OWN_g_fe_5A3759
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#else
extern bool g_onlineStage;  // 0x005A3759
#endif

#endif
