// Declarations used all over the front end: the sprites that show a movie, the text formatting and the headers of the text bank,
// the sprite pool, the sounds and the input.
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

#include "core/inobject.h"
#include "core/defs.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/feheap.h"           // g_feHeapLayers
#include "audio/sfxplayer.h"         // g_sfx
#include "game/b3game.h"             // g_game.input (CInput)

// CB3FrontEnd (g_frontEnd, 0x4D4008) is in include/app/feloader.h.

// A plain pair of floats, without the operators and constructors of CVec2 (core/vec2.h); for the corners of CFeRect.
struct CVec2f { float x, y; };
// A rectangle by its two corners.
struct __declspec(align(16)) CFeRect { CVec2f min, max; };

struct CFeSpriteDef;
struct CVec2;
struct CVec4;

// Sprites that show the picture of a movie, in the menus always g_frontEnd.m_movie. Both functions must stay free
// __stdcall functions with the parameters in this order, the movie last.
// 0x1C58A0 (render2d/moviesprite): SetupMovieSprite and a border behind the film, `border` wide (its width as a part of the
// sprite's size is kept at +0x28); movie=ESI, size=ECX, border=EDI, pivot=EBX, out/anchor/colour on the stack (ret 0xC).
void __stdcall SetupMovieSpriteWithBorder(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                                   const CVec2 *size, const CVec2 *border, const CXmvMovie *movie);

// 0x1C57C0: movie=ESI, out=EAX, size=ECX, pivot=EDI, anchor and colour on the stack (ret 8).
// Fills `out` as a sprite at anchor - pivot * size, drawn by 0x1C59A0.
void __stdcall SetupMovieSprite(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CXmvMovie *movie);

// The sprite pool, CFeSpritePool g_frontEndShared.m_spritePool (0x557A20), is in include/frontend/fefade.h.

extern float     g_feBackgroundWidth;           // 0x0056FD58 how wide a full-screen background or film is drawn
extern float     g_feFadeDuration;           // 0x00557838 0.4 s: what g_frontEndShared.m_timer starts from when a screen fades out

// The front-end sound object at 0x411560 is CSfxPlayer g_sfx (include/audio/sfxplayer.h).

// Text formatting helpers.
#include "cg1/unicode.h"
void FormatPercentText(UTF16 *dst, int value);          // 0x000817D0 (cdecl; FormatInt of text 0x3B4)
void FormatDistanceText(UTF16 *dst, float metres);    // 0x00081800 (dst=ESI, metres on the stack)
// A line of the driver details, CB3MyBurnoutRewardsStatsPage::STAT_ (screenmgr.h): `mode` (STATTEXT_ there) says its name or its figure.
bool FormatStatText(int line, int mode, UTF16 *out);  // 0x00081BB0 (line=ECX, mode=EDX, out on the stack, caller-pop)
extern int g_statNameIds[30];                         // 0x003EAF58 (text ids of the 30 lines of the driver details)

#endif
