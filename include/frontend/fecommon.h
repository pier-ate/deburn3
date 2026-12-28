// Declarations used all over the front end: the camera sprites, the text formatting and the headers of the text bank,
// the sprite pool, the sounds and the input.
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

#include "core/inobject.h"
#include "core/defs.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/feheap.h"           // g_feHeapLayers
#include "audio/sfxplayer.h"         // g_sfx
#include "game/raceobj.h"            // g_game.input (CInput)

// CB3FrontEnd (g_frontEnd, 0x4D4008) is in include/app/feloader.h.

// A plain pair of floats, without the operators and constructors of CVec2 (core/vec2.h); for the corners of CFeRect.
struct CVec2f { float x, y; };
struct __declspec(align(16)) CFeRect { CVec2f min, max; };

struct CFeSpriteDef;
struct CVec2;
struct CVec4;
struct SFeViewport { char pad00[0x18]; int width, height; };   // 32 bytes
// The view the front end draws its 3D models into.
struct CFeCamera                        // 0x4D41D8
{
    SFeViewport m_views[2];             // +0x00
    int         m_cur;                  // +0x40 viewport in use
    char        pad44[0x61 - 0x44];
    bool        m_fixed;                // +0x61 (set: the viewport lookup is skipped)
};
#define g_feCamera IN_OBJECT(g_game, 0x2d038, CFeCamera *)  // 0x004D41D8

// 0x1C58A0 (render2d/batch2d): FeCameraSetup plus scale/size at +0x28; camera=ESI, size=ECX,
// scale=EDI, pivot=EBX, out/anchor/colour on the stack (ret 0xC).
void __stdcall FeCameraSetupScaled(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                                   const CVec2 *size, const CVec2 *scale, const CFeCamera *camera);

// 0x1C57C0: camera=ESI, out=EAX, size=ECX, pivot=EDI, anchor and colour on the stack (ret 8).
// Fills `out` as a sprite at anchor - pivot * size, drawn by 0x1C59A0. Both functions
// must stay free __stdcall functions with the parameters in this order and the camera last.
void __stdcall FeCameraSetup(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CFeCamera *camera);

// CFeTexDict / g_feFade.m_texDict (0x557A20) are in include/frontend/feheap.h.

extern float     g_feBackgroundWidth;           // 0x0056FD58 (shared by many front-end TUs)
#define g_movieFinished IN_OBJECT(g_game, 0x2d099, bool *)  // 0x004D4239
extern float     g_feFadeDuration;           // 0x00557838 (the screen timer's restart value)

// The front-end sound object at 0x411560 is CSfxPlayer g_sfx (include/audio/sfxplayer.h).

// Text formatting helpers.
#include "cg1/unicode.h"
void FormatCountText(UTF16 *dst, int value);          // 0x000817D0 (cdecl; FormatInt of text 0x3B4)
void FormatDistanceText(UTF16 *dst, float metres);    // 0x00081800 (dst=ESI, metres on the stack)
bool FormatGoalText(int goal, int mode, UTF16 *out);  // 0x00081BB0 (goal=ECX, mode=EDX, out on the stack, caller-pop)
extern int g_goalNameIds[30];                         // 0x003EAF58 (text ids of the 30 goals)

#endif
