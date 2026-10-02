// Engine-side declarations the front end uses, defined here until shared headers exist.
// MERGE ITEMS: CTextBank belongs in a text/language header. The input types are in
// include/game/input.h and kScreenWidth in include/core/hconst/h5.h.
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

#include "core/defs.h"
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
    int  Find(int id);                  // 0x1C6850 (this ECX)
    // 0x1C68C0: FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4). The heap
    // layers pointer g_feHeapLayers (0x557A4C) is this object's +0x2C.
    void Free(void *mem, int layer);
};
extern CFeTexDict g_feTexDict;          // 0x00557A20

extern int       g_feTextureId;         // 0x00557A34
extern char      g_feCameraTarget[];    // 0x00557990
extern float     g_fe_56FD58;           // 0x0056FD58 (shared by many front-end TUs)
extern float     g_fe_557A60;           // 0x00557A60
extern int       g_fe_557A68;           // 0x00557A68
extern int       g_fe_557A6C;           // 0x00557A6C
extern bool      g_fe_4D4239;           // 0x004D4239
extern float     g_fe_557838;           // 0x00557838 (the screen timer's restart value)

// 0x411560: front-end sound effects (audio subsystem; placeholder names).
struct CFe411560
{
    bool m_enabled;                     // +0x00
    char m_01[0x11 - 0x01];
    bool m_started;                     // +0x11 (0x411571)
    bool m_backStarted;                 // +0x12 (0x411572)

    char m_13[0x78 - 0x13];
    int  m_channelOn;                   // +0x78 (0x4115D8)
    int  m_channelOff;                  // +0x7C (0x4115DC)

    void Func_141440();                 // 0x141440 (this EAX)
    void Func_141400();                 // 0x141400 (this EAX)
    // 0x141010: plays a sound id. `channel` arrives in EAX; `this` is unused (ret 0x18).
    void Play(int channel, CgsID id, float volume, float pitch, bool loop, int flags);
};
extern CFe411560 g_fe411560;            // 0x00411560

// kScreenWidth (header block H5) is in include/core/hconst/h5.h; each TU includes its blocks.

#endif
