// Two fields of larger objects that the front end reads: whether the Black button may skip a song (m_canSkip of the music
// player, CMusicPlayerImpl; the keyboard on the screen sets it to false while it is open), and how far the opening of a film is (MOVIESTATE_ in cg1/xmvmovie.h,
// CB3FrontEnd::m_movieState).
#ifndef FRONTEND_FEMISC_H
#define FRONTEND_FEMISC_H

#include "core/inobject.h"
#define g_keyboardClosed IN_OBJECT(g_soundMgr, 0x6908, bool *)  // 0x00411C18 (inside the music player 0x4115E8, +0x630)
#define g_movieState IN_OBJECT(g_game, 0x2d0a4, int *)  // 0x004D4244 (inside g_frontEnd 0x4D4008, +0x23C)

#endif
