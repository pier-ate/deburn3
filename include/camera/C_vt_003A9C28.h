// A camera that sits on a car and looks along its body (vtable 0x3A9C28, config/tu_split.csv tu 447;
// slots: 0 0x15B160, 1 0x15EF00, 2 0x15E060 (ret 4), 3 0x249B0, 4 0x15E550). Placeholder names; only
// what Fill touches is named.
#ifndef CAMERA_C_VT_003A9C28_H
#define CAMERA_C_VT_003A9C28_H

#include "camera/C_vt_003A93D0.h"       // CCamOut, CMatrix

extern CVec4 g_camRight;                // 0x00414AD0 (1, 0, 0, 0)
extern float g_camMountFov;             // 0x003F7214 (90.0)
extern float g_camFramesPerSec;         // 0x003F720C (60.0) V04: damping steps per second
extern float g_camMountFovHigh;         // 0x003F7210 (110.0) V04: fov when the car's +0x11AC reads 0
extern float g_camMountPull;            // 0x003F7218 (2.3) V04: pull-back scale
extern float g_camMountSpeedMax;        // 0x003F721C (50.0) V04: speed (mph) below which the shot is placed

class C_vt_003A9C28
{
public:
    virtual void V00();                         // 0x15B160
    virtual void V01();                         // 0x15EF00 (not decompiled)
    virtual bool Fill(CCamOut *out);            // slot 2, 0x15E060 (callee-pop 4)
    virtual void V03(int unused);               // 0x249B0
    virtual void V04(CCamOut *out, float dt);   // 0x15E550 (callee-pop 8)

    char           m_pad04[4];
    const CMatrix *m_mount;     // +0x08 the mount point (row 0 = position, row 1 = offset on the car, row 3 x = roll)
    char           m_pad0C[4];
    float          m_10;        // +0x10
    char           m_pad14[4];
    float          m_18;        // +0x18 accumulated yaw (degrees)
    float          m_1c;        // +0x1C pitch of the car (degrees)
    int            m_slot;      // +0x20 racer slot
    bool           m_24;        // +0x24
    char           m_pad25;
    bool           m_flip;      // +0x26 looks backwards
};

#endif
