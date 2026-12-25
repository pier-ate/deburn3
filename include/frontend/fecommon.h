// Engine-side declarations the front end uses, defined here until shared headers exist.
// CTextBank is in include/core/textbank.h. The input types are in
// include/game/input.h and kScreenWidth in include/core/hconst/h5.h.
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

#include "core/inobject.h"
#include "core/defs.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/feheap.h"           // g_feHeapLayers (was g_feLayers here)
#include "audio/sfxplayer.h"         // g_sfx (was CFe411560 g_fe411560)
#include "game/raceobj.h"            // g_race.input (CInput; CPad was CPadSlot here)

// CTextBank / g_textBank are in include/core/textbank.h.

// CB3FrontEnd (g_frontEnd, 0x4D4008) is in include/app/feloader.h.

struct CVec2f { float x, y; };
struct __declspec(align(16)) CFeRect { CVec2f min, max; };

struct CFeSpriteDef;
struct CVec2;
struct CVec4;
struct SFeViewport { char pad00[0x18]; int width, height; };   // 32 bytes
struct CFeCamera                        // 0x4D41D8
{
    SFeViewport m_views[2];             // +0x00
    int         m_cur;                  // +0x40 viewport in use
    char        pad44[0x61 - 0x44];
    bool        m_fixed;                // +0x61 (set: the viewport lookup is skipped)
    // 0x1C57C0 is FeCameraSetup below (esc263: the camera is its last parameter, not `this`).
    // 0x1C58A0 is FeCameraSetupScaled below (esc263, as FeCameraSetup).
};
#define g_feCamera IN_OBJECT(g_game, 0x2d038, CFeCamera *)  // 0x004D41D8

// 0x1C58A0 (render2d_006; placeholder name): FeCameraSetup plus scale/size at +0x28; camera=ESI, size=ECX,
// scale=EDI, pivot=EBX, out/anchor/colour on the stack (ret 0xC). esc263: the game's 3 call sites set ESI first
// (esi<edi<ecx*<ebx*), so the camera is the last parameter, as FeCameraSetup.
void __stdcall FeCameraSetupScaled(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                                   const CVec2 *size, const CVec2 *scale, const CFeCamera *camera);

// 0x1C57C0: camera=ESI, out=EAX, size=ECX, pivot=EDI, anchor and colour on the stack (ret 8).
// Fills `out` as a sprite at anchor - pivot * size, drawn by 0x1C59A0. Parameter order (pivot before size)
// from the commutative multiply's load order (esc205/esc209). esc263: every game call site sets ESI (the camera)
// before ECX/EDI, so the camera is the LAST parameter of a free function, not `this` (a member sets `this` up
// last, R9). __stdcall: callee-pop (a plain free function returned with `ret`). No inline CFeCamera::Setup
// forwarder: under `#pragma inline_depth(0)` (0xB9620) it stayed out of line.
void __stdcall FeCameraSetup(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CFeCamera *camera);

// CFeTexDict / g_feTexDict (0x557A20) are in include/frontend/feheap.h.

extern char      g_feCameraTarget[];    // 0x00557990
extern float     g_fe_56FD58;           // 0x0056FD58 (shared by many front-end TUs)
extern float     g_fe_557A60;           // 0x00557A60
extern int       g_fe_557A68;           // 0x00557A68
extern int       g_fe_557A6C;           // 0x00557A6C
#define g_fe_4D4239 IN_OBJECT(g_game, 0x2d099, bool *)  // 0x004D4239
extern float     g_fe_557838;           // 0x00557838 (the screen timer's restart value)

// The front-end sound object at 0x411560 is CSfxPlayer g_sfx (include/audio/sfxplayer.h).

// kScreenWidth (header block H5) is in include/core/hconst/h5.h; each TU includes its blocks.

// Text formatting helpers of the 0x817D0-0x82290 screens TU (placeholder names).
#include "cg1/unicode.h"
void FormatCountText(UTF16 *dst, int value);          // 0x000817D0 (cdecl; FormatInt of text 0x3B4)
void FormatDistanceText(UTF16 *dst, float metres);    // 0x00081800 (dst=ESI, metres on the stack)
bool FormatGoalText(int goal, int mode, UTF16 *out);  // 0x00081BB0 (goal=ECX, mode=EDX, out on the stack, caller-pop)
extern int g_goalNameIds[30];                         // 0x003EAF58 (text ids of the 30 goals)

#endif
