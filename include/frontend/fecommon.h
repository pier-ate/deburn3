// Engine-side declarations the front end uses, defined here until shared headers exist.
// MERGE ITEMS: CTextBank belongs in a text/language header. The input types are in
// include/game/input.h and kScreenWidth in include/core/hconst/h5.h.
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

#include "app/feloader.h"
#include "frontend/feheap.h"           // g_feHeapLayers (was g_feLayers here)
#include "game/raceobj.h"            // g_race.input (CInput; CPad was CPadSlot here)

// Language text loaded from Data/Global??.bin (0x3AC034 loader).
struct CTextBank
{
    char                    pad[0xc];
    const unsigned short  **strings;    // +0x0C
};
extern CTextBank *g_textBank;           // 0x004D532C

// CFeLoader (g_feLoader, 0x4D4008) is in include/app/feloader.h.

struct CVec2f { float x, y; };
struct __declspec(align(16)) CFeRect { CVec2f min, max; };

struct CFeCamera                        // 0x4D41D8
{
    void Setup(const CVec2f &a, const CVec2f &b, const CVec2f &c, void *target);  // 0x1C57C0
};
extern CFeCamera g_feCamera;            // 0x004D41D8

struct CFeTexDict                       // 0x557A20
{
    int Find(int id);                   // 0x1C6850 (this ECX)
};
extern CFeTexDict g_feTexDict;          // 0x00557A20

extern int       g_feTextureId;         // 0x00557A34
extern char      g_feCameraTarget[];    // 0x00557990
extern float     g_fe_56FD58;           // 0x0056FD58 (shared by many front-end TUs)
extern float     g_fe_557A60;           // 0x00557A60
extern int       g_fe_557A68;           // 0x00557A68
extern int       g_fe_557A6C;           // 0x00557A6C
extern bool      g_fe_4D4239;           // 0x004D4239

struct CFe411560 { void Func_141440(); };   // 0x141440 (this EAX)
extern CFe411560 g_fe411560;            // 0x00411560

// kScreenWidth (header block H5) is in include/core/hconst/h5.h; each TU includes its blocks.

#endif
