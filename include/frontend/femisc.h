// Front-end globals whose meaning is not known.
#ifndef FRONTEND_FEMISC_H
#define FRONTEND_FEMISC_H

#include "core/inobject.h"
#define g_keyboardClosed IN_OBJECT(g_soundMgr, 0x6908, bool *)  // 0x00411C18 (inside the music player 0x4115E8, +0x630)
#define g_movieState IN_OBJECT(g_game, 0x2d0a4, int *)  // 0x004D4244 (inside g_frontEnd 0x4D4008, +0x23C)

#endif
