// The object with vtable C_vt_003B11EC (0x3B11EC; slot 1 is 0x1213A0, slot 3 is 0x1213B0). Placeholder
// name; only the members those two virtuals touch. Added by batch p139_tiny.
#ifndef TRAFFIC_C_VT_003B11EC_H
#define TRAFFIC_C_VT_003B11EC_H

class C_vt_003B11EC
{
public:
    virtual void V00();
    virtual void V01();                 // 0x1213A0 (also slot 14 of C_vt_003AC6F8): calls slot 3
    virtual void V02();
    virtual void V03();                 // 0x1213B0: when armed, runs C_vt_003B1188::Reset

    char m_pad04[0x210 - 4];
    bool m_armed;                       // +0x210
};

#endif
