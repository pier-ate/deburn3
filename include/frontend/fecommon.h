// Engine-side declarations the front end uses, defined here until shared headers exist.
// MERGE ITEMS: CInput/CPadDevice belong in an input header (CInput at 0x4AE20C, see
// docs/research/flags-investigation.md), CTextBank in a text/language header, kScreenWidth in
// the H5 screen-layout header (docs/research/xcu-segmentation.md).
#ifndef FRONTEND_FECOMMON_H
#define FRONTEND_FECOMMON_H

struct CPadDevice
{
    char pad[0x11c];
    int  port;                          // +0x11C: -1 when nothing is connected
};

struct CPadSlot                         // stride 0x188
{
    int         m_00;
    CPadDevice *device;                 // +0x04
    char        pad[0x188 - 8];
};

struct CInput
{
    bool AnyPressed(bool flag);         // 0x17790 (this ESI, flag AL)
    bool Func_179D0(bool flag);         // 0x179D0 (this ESI, flag BL)

    char     pad[0x518];
    CPadSlot pads[4];                   // +0x518
    char     m_b38;                     // +0xB38
};
extern CInput g_input;                  // 0x004AE20C

// Language text loaded from Data/Global??.bin (0x3AC034 loader).
struct CTextBank
{
    char                    pad[0xc];
    const unsigned short  **strings;    // +0x0C
};
extern CTextBank *g_textBank;           // 0x004D532C

// 0x4D4008: the front-end loader task (vtable 0x3A9E7C, src/app/feloadtask.cpp). Called
// g_thing in include/game/raceobj.h. MERGE ITEM: unify the name and type.
struct CFeLoader
{
    bool LoadMovie();                   // 0x14FB0 (this on the stack)
    bool StreamReady();                 // 0x151D0 (this ESI)
    void Func_154A0();                  // 0x154A0
    void StopMovie();                   // 0x152E0 (this on the stack; inlines SetMode(1))
    char pad[0x260];
};
extern CFeLoader g_feLoader;            // 0x004D4008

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

struct CFeLayer { int mode; int pad[3]; };
extern CFeLayer *g_feLayers;            // 0x00557A4C
extern int       g_feTextureId;         // 0x00557A34
extern char      g_feCameraTarget[];    // 0x00557990
extern float     g_fe_56FD58;           // 0x0056FD58 (shared by many front-end TUs)
extern float     g_fe_557A60;           // 0x00557A60
extern int       g_fe_557A68;           // 0x00557A68
extern int       g_fe_557A6C;           // 0x00557A6C
extern bool      g_fe_4D4239;           // 0x004D4239

struct CFe411560 { void Func_141440(); };   // 0x141440 (this EAX)
extern CFe411560 g_fe411560;            // 0x00411560

// Header block H5 (screen layout). Under /GL a const float initialised from another const
// float gets a dynamic initialiser and a per-TU variable, which is what the game shows
// (0x56AD10 here, loaded with mov/movss rather than folded).
const float kScreenWidthLiteral = 640.0f;
const float kScreenWidth = kScreenWidthLiteral;

#endif
