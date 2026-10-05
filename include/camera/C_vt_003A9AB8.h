// A camera object of vtable 0x3A9AB8 (shared interface of the 9 camera vtables: slot 3 CGameMode-like
// V03(int); slot 4 the per-frame pose update). Placeholder name; only what slot 4 touches is named.
#ifndef CAMERA_C_VT_003A9AB8_H
#define CAMERA_C_VT_003A9AB8_H

#include "camera/C_vt_003A93D0.h"       // CCamOut

class C_vt_003A9AB8
{
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03(int unused);
    virtual void V04(CCamOut *out, float dt);   // 0x160080 (callee-pop 8)

    char    m_pad04[0x10 - 4];
    int     m_10;               // +0x10 racer index into g_raceState.racers
    char    m_pad14[0x20 - 0x14];
    int     m_20;               // +0x20 non-zero: the camera does nothing
};
typedef char CheckOffset_C_vt_003A9AB8_20[offsetof(C_vt_003A9AB8, m_20) == 0x20 ? 1 : -1];

#endif
