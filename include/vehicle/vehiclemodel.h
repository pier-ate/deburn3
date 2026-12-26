// The racer/vehicle-model object with vtable 0x3B11A0 (src/vehicle/vehiclemodel.cpp, 0x18C2C0-0x18E820).
// Same family as ai/aidriver.h's CB3AICar (same field offsets): a CRacer-like object that is
// also reached through the frontend show-car table (stride 0x2470). Placeholder names; only fields the
// decompiled code touches are named. Slot names follow aidriver.h.
#ifndef VEHICLE_VEHICLEMODEL_H
#define VEHICLE_VEHICLEMODEL_H

#include "core/defs.h"
#include "core/vec4.h"
#include "vehicle/modelbase.h"

class CB3PlayerCar : public CPlannedCar         // slots 8 and 9: vehicle/modelbase.h
{
public:
    virtual bool Slot0();
    virtual void Slot1();
    virtual void Slot2();                       // 0x18C6C0 (reset)
    virtual void Slot3(int a);                  // 0x18C7D0 (ret 4; a unused)
    virtual void Slot4();
    virtual CVec4 Slot5();                      // 0x18CA70 (hidden result pointer on the stack, ret 4)
    virtual int  Slot6();                       // 0x18CAC0
    virtual bool Slot7();                       // 0x18C6F0: claims a player or AI voice, returns its Init result (esc204: was void)

    // 0x18E670 (this=ESI, id on the stack, ret 8): remembers the car id and its category.
    void SetCar(CgsID id);

    char    m_pad04[0x40 - 4];
    CVec4   m_40;                               // +0x40
    char    m_pad50[0x54 - 0x50];
    float   m_54, m_58, m_5c, m_60;             // +0x54 (reset to 0, 1, 0, 1)
    char    m_pad64[0x18D0 - 0x64];
    int     m_18d0;                             // +0x18D0
    char    m_pad18D4[0x18F0 - 0x18D4];
    int     m_18f0;                             // +0x18F0
    char    m_pad18F4[0x18FA - 0x18F4];
    bool    m_18fa;                             // +0x18FA
    char    m_pad18FB[0x1970 - 0x18FB];
    int     m_1970;                             // +0x1970 car id (low)
    int     m_1974;                             // +0x1974 car id (high)
    char    m_pad1978[0x1980 - 0x1978];
    int     m_1980;                             // +0x1980 category of the car
    char    m_pad1984[0x19AB - 0x1984];
    bool    m_19ab;                             // +0x19AB
    char    m_pad19AC[0x2410 - 0x19AC];
    unsigned char m_2410;                       // +0x2410
    char    m_pad2411[0x2464 - 0x2411];
    int     m_2464;                             // +0x2464
    char    m_pad2468[0x27D0 - 0x2468];
    int     m_27d0;                             // +0x27D0 local player index
    char    m_pad27D4[0x27D9 - 0x27D4];
    bool    m_27d9;                             // +0x27D9
};
typedef char CheckSize_CB3PlayerCar[sizeof(CB3PlayerCar) == 0x27E0 ? 1 : -1];

// The frontend/AI model object with vtable 0x3B11C8 (same family; only slots 7 and 8 are defined in
// vehiclemodel.cpp). Placeholder names.
class CVehicleAudioAI;
class C_vt_003B11C8 : public CModelBase         // slots 3, 5 and 6: vehicle/modelbase.h
{
public:
    virtual bool Slot0();                       // 0x18C2C0 (this=ECX): resets the input record, then tail-calls CModelBase::Slot0
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot4();
    virtual bool Slot7();                      // 0x18C3D0 (this=ECX): claims an AI engine voice and starts it
    virtual void Slot8(bool restart);           // 0x18E6B0 (ret 4)

    // 0x18D0E0 (the .bgv loader) is CModelBase::Slot0 (vehicle/modelbase.h, esc680): call it qualified through a cast.

    char    m_pad04[0x179C - 4];
    int     m_179c;                             // +0x179C
    char    m_pad17A0[0x1924 - 0x17A0];
    CVehicleAudioAI *m_voice;                   // +0x1924
    char    m_pad1928[0x1970 - 0x1928];
    int     m_1970;                             // +0x1970 car id (low)
    int     m_1974;                             // +0x1974 car id (high)
    char    m_pad1978[0x19BC - 0x1978];
    signed char m_slot;                         // +0x19BC
};

// 0x18CB60 (self=EAX, on=ECX): sets the "out" flag at +0x27D8; going out resets the planner, coming back
// restores the car's state. Caller: SModeSlot::Func_27AD0.
class CB3AICar;
void SetAIControlled(CB3AICar *self, bool on);
// 0x18D020 (self=EAX): clears the model's per-race state (callers 0x1705F0 and 0x1A9F29).
void ResetModelState(CB3AICar *self);

// 0x18E2A0 (self=EDX, id=EBX, stamp on the stack, ret 4): true if no other racer carries this id/stamp pair.
struct CRacer;
bool __stdcall IsRacerIdFree(CRacer *self, int id, short stamp);

// 0x18E2F0 (node=ECX, seg=EDX, self/flag/outSeg/outNode on the stack, ret 0x10): follows the road links from
// `node` of `seg` (link 1 when `flag` is false, link 0 when set) to the first node that is not blocked and not
// occupied by another racer; stores it in *outSeg / *outNode. Callers 0x1709F0, 0x18C940.
// Declared as the member CRoadSeg::FindFreeRoadNode(node, self, flag, outSeg, outNode) in ai/airoad.h (esc293:
// node=ECX, this=EDX; a free __fastcall(node, seg, ..) set EDX up first at the calls, the game ECX).

#endif
