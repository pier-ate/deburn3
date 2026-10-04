// A camera behaviour that follows a placement (config/tu_split.csv tu 446, 0x15DA10-0x15DC60,
// vtable 0x3A9384). Placeholder names; only what the decompiled functions touch is named.
#ifndef CAMERA_C_VT_003A9384_H
#define CAMERA_C_VT_003A9384_H

#include "camera/C_vt_003A93D0.h"       // CCamOut
#include "race/placement.h"

// A racer's car as seen by these cameras: a pointer to its pose matrix at +0x204.
struct CCamCar
{
    char     pad00[0x204];
    CMatrix *m_204;             // +0x204
};

// C_vt_003A9384 (vtable 0x3A9384; slot 0 0x15B160, slot 1 NullFunction, slot 3 0x249B0).
class C_vt_003A9384
{
public:
    virtual void V00();                                 // 0x15B160
    virtual void V01();                                 // 0x20CD0 (NullFunction)
    virtual bool Fill(CCamOut *out);                    // slot 2, 0x15DA10
    virtual void V03();                                 // 0x249B0
    virtual void FillPose(CCamOut *out, int unused);    // slot 4, 0x15DB50 (callee-pop 8)

    char        m_pad04[4];
    CPlacement *m_place;                                // +0x08
};

#endif
