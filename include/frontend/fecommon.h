// Engine-side declarations the front end uses, defined here until shared headers exist.
// CTextBank is in include/core/textbank.h. The input types are in
// include/game/input.h and kScreenWidth in include/core/hconst/h5.h.
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

#include "core/defs.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/feheap.h"           // g_feHeapLayers (was g_feLayers here)
#include "audio/sfxplayer.h"         // g_sfx (was CFe411560 g_fe411560)
#include "game/raceobj.h"            // g_race.input (CInput; CPad was CPadSlot here)

// CTextBank / g_textBank are in include/core/textbank.h.

// CFeLoader (g_feLoader, 0x4D4008) is in include/app/feloader.h.

struct CVec2f { float x, y; };
struct __declspec(align(16)) CFeRect { CVec2f min, max; };

struct CFeCamera                        // 0x4D41D8
{
    void Setup(const CVec2f &a, const CVec2f &b, const CVec2f &c, void *target);  // 0x1C57C0
};
extern CFeCamera g_feCamera;            // 0x004D41D8

// CFeTexDict / g_feTexDict (0x557A20) are in include/frontend/feheap.h.

extern int       g_feTextureId;         // 0x00557A34
extern char      g_feCameraTarget[];    // 0x00557990
extern float     g_fe_56FD58;           // 0x0056FD58 (shared by many front-end TUs)
extern float     g_fe_557A60;           // 0x00557A60
extern int       g_fe_557A68;           // 0x00557A68
extern int       g_fe_557A6C;           // 0x00557A6C
extern bool      g_fe_4D4239;           // 0x004D4239
extern float     g_fe_557838;           // 0x00557838 (the screen timer's restart value)

// The front-end sound object at 0x411560 is CSfxPlayer g_sfx (include/audio/sfxplayer.h).

// kScreenWidth (header block H5) is in include/core/hconst/h5.h; each TU includes its blocks.

// Text formatting helpers of the 0x817D0-0x82290 screens TU (placeholder names).
#include "cg1/unicode.h"
void FormatCountText(UTF16 *dst, int value);          // 0x000817D0 (cdecl; FormatInt of text 0x3B4)
void FormatDistanceText(UTF16 *dst, float metres);    // 0x00081800 (dst=ESI, metres on the stack)
void FormatGoalText(int goal, int mode, UTF16 *out);  // 0x00081BB0 (goal=ECX, mode=EDX, out on the stack, caller-pop)
extern int g_goalNameIds[30];                         // 0x003EAF58 (text ids of the 30 goals)

#endif
