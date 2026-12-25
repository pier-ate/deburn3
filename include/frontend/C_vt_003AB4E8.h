// Widget CB3CarViewComponent (g_widgetMgr+0x60C0, size 0x100): the car-stats showroom view (src name
// carstats.cpp). A 3D viewer component (+0x20), a fade sprite (+0xB0) and a flash sprite (+0xF0),
// and up to two vehicle slots whose physics values it reads from the value registry. Field names
// are placeholders. (W4D)
#ifndef FRONTEND_C_VT_003AB4E8_H
#define FRONTEND_C_VT_003AB4E8_H

#include "core/inobject.h"
#include "frontend/feheap.h"
#include "frontend/component.h"
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite
#include "core/vec4.h"
#include "core/defs.h"             // CgsID

// One showroom car (5 x 0x2470 bytes at 0x73F190; only a virtual at slot 2 and a flag are known).
struct CFeShowCar
{
    void **vtbl;                        // +0x00 (slot 2, +8: release; called as thiscall)
    char   m_04[0x65];
    unsigned char flag;                 // +0x69
    char   m_6a[0x2470 - 0x6a];
};
#define g_feShowCars IN_OBJECT(g_world, 0x130790, CFeShowCar (*)[])  // 0x0073F190
// MERGE ITEM (esc4): the same storage as game/racers.h g_raceState.aiDrivers[5] (the AI drivers,
// vtable 0x3B1204); code that must see the aliasing with the race counts uses that member.
// The showroom car seen through its vtable (the objects are raw storage here).
struct CFeShowCarIface
{
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Release() = 0;         // +8
};

class CB3CarViewComponent : public CFeWidget
{
public:
    void Slot0(int arg);
    void Release();                     // 0xC1530 (this=ECX)

    void Init();                        // 0xBFC40 (this=ESI)
    bool Func_BFCB0(bool flash, char m90);  // 0xBFCB0 (this=EBX, flash=AL, m90=CL): Open, returns true
    void SetSelection(CgsID id, int c);    // 0xC0020 (this=EAX, the id and flag on the stack, ret 0xC)
    void SetSlotFlag(int v);           // 0xC0060 (this=EAX, v on the stack, ret 4)
    void StartFlash(float length);      // 0xC1270 (this=EAX, length on the stack, ret 4)
    void UpdateFlash(float dt);         // 0xC12A0 (this=EAX, dt on the stack, ret 4)
    void UnregisterValues(int slot);    // 0xC01E0 (this on the stack, slot=ESI, ret 4)
    void Func_C0230();                  // 0xC0230 (this=EDI): not decompiled
    void Func_C0960(int dt);            // 0xC0960 (this=ESI, dt bits on the stack, ret 4): not decompiled
    void Func_C07E0(int dt);            // 0xC07E0 (this=ESI, dt bits on the stack, ret 4): not decompiled
    void Func_C1350(int dt);            // 0xC1350 (this=ESI, dt bits on the stack, ret 4): not decompiled

    char           m_0c;                // +0x0C
    char           m_0d[3];
    float          m_phys[2][2];        // +0x10 per-slot mass and boost speed (bound to the value registry)
    C_vt_003A9AEC  m_component;         // +0x20 (0x50 bytes)
    char           m_70[0x80 - 0x70];
    float          m_80;                // +0x80
    float          m_84;                // +0x84
    float          m_88;                // +0x88
    float          m_8c;                // +0x8C
    char           m_90;                // +0x90
    char           m_91[0x98 - 0x91];
    CgsID          m_vehicle;           // +0x98 (the id of the car shown)
    char           m_a0;                // +0xA0
    char           m_a1[3];
    int            m_a4;                // +0xA4
    int            m_a8;                // +0xA8
    char           m_ac;                // +0xAC
    signed char    m_slotA;             // +0xAD (index into g_feShowCars, -1 = none)
    signed char    m_slotB;             // +0xAE
    char           m_af;
    CFeSprite     *m_fade;              // +0xB0
    float          m_b4;                // +0xB4
    char           m_b8[0xC0 - 0xB8];
    float          m_c0;                // +0xC0 fade level of the image sprite (0..1)
    char           m_c4[4];
    float          m_c8;                // +0xC8 time of the next texture step
    int            m_cc;                // +0xCC index into m_d0
    int            m_d0[5];             // +0xD0 texture ids to step through (0 = none)
    char           m_e4;                // +0xE4
    char           m_e5[3];
    int            m_e8;                // +0xE8
    float          m_ec;                // +0xEC
    CFeSprite     *m_flash;             // +0xF0
    float          m_flashTime;         // +0xF4
    float          m_flashLength;       // +0xF8
    bool           m_flashing;          // +0xFC
    char           m_fd[3];
};

typedef char CheckSize_C_vt_003AB4E8[sizeof(CB3CarViewComponent) == 0x100 ? 1 : -1];

// 0xC0080 (this and slot on the stack, ret 8): binds the slot's mass and boost speed to the value
// registry under the car's VehiclePhysics cfg (p213_fe).
void __stdcall RegisterVehicleValues(CB3CarViewComponent *widget, int slot);

#endif
