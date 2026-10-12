// The AI driver object (vtable 0x3B1204, config/tu_split.csv tu 470, 0x1706A0-0x1717B0). Only
// the fields decompiled code touches; slot names are placeholders. See also ai/aicar.h's
// CAIDriver view of the same object.
#ifndef AI_AIDRIVER_H
#define AI_AIDRIVER_H

#include "ai/aiplanner.h"
#include "vehicle/modelbase.h"

class C_vt_003B1204
{
public:
    virtual bool Slot0();                       // 0x1706A0 (result in AL: false when the model failed to load)
    virtual void Slot1();                       // 0x170820
    virtual void Slot2();                       // 0x170990 (reset car state)
    virtual void Slot3(int a);                  // 0x18E010 (ret 4)
    virtual void Slot4();                       // 0x1709B0 (restart)
    virtual CVec4 Slot5();                      // 0x18DFD0 (hidden result pointer on the stack, ret 4): +0x40
    virtual int  Slot6();                       // 0x18E000 (returns the int at +0x18D0)
    virtual bool Slot7();                       // 0x171100
    virtual void Slot8(bool restart);           // 0x171650 (ret 4)

    // 0x18DD20 is the family base's own slot 2 (vehicle/modelbase.h, esc56); this calls it qualified.
    void Func_18DD20() { ((CModelBase *)this)->CModelBase::Slot2(); }
    static void __stdcall Func_1709F0(C_vt_003B1204 *d, bool toPoint);   // 0x1709F0 (ret 8, both on the stack)
    void Update1714C0();                        // 0x1714C0 (this=ECX)
    void Func_1712E0();                         // 0x1712E0 (this=EAX; not decompiled; called from Slot1 0x170820)
    void Func_170B30();                         // 0x170B30 (slot 9 of the driver/model vtables; this=ECX, aligned frame; not declared virtual)
    void Func_1711B0();                         // 0x1711B0 (this=ECX; called from Slot1 0x170820 and CModelSlot1 0x18C66E)

    char    m_pad10[0x18FA - 0x10];                  // the vptr takes 0x10 (aligned members)
    bool    m_18fa;                             // +0x18FA
    bool    m_18fb;                             // +0x18FB
    char    m_pad18FC[0x1920 - 0x18FC];
    int     m_1920;                             // +0x1920
    char    m_pad1924[0x19A8 - 0x1924];
    bool    m_19a8;                             // +0x19A8
    char    m_pad19A9[0x19C0 - 0x19A9];
    CVec4   m_19c0;                             // +0x19C0
    CVec4   m_19d0;                             // +0x19D0
    char    m_pad19E0[0x1A00 - 0x19E0];
    CAIPlanner m_planner;                       // +0x1A00
    char    m_pad21A0[0x2410 - 0x21A0];
    unsigned char m_2410;                       // +0x2410
    char    m_pad2411[0x2464 - 0x2411];
    int     m_2464;                             // +0x2464
};

#endif
