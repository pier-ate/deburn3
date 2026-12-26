// A camera object of vtable 0x3A9AB8 (shared interface of the 9 camera vtables: slot 3 CB3GameMode-like
// V03(int); slot 4 the per-frame pose update). Placeholder name; only what slot 4 touches is named.
#ifndef CAMERA_C_VT_003A9AB8_H
#define CAMERA_C_VT_003A9AB8_H

#include "camera/C_vt_003A93D0.h"       // CCamOut

class C_vt_003A9AB8
{
public:
    virtual void V00() {}                       // 0x20CD0 (NullFunction)
    virtual void V01() {}                       // 0x20CD0
    // slot 2, 0x15F5E0 (thiscall, ret 4; called by CPlayerFlow::Func_167CE0 with flow+0x250 when the flow
    // switches to this camera, e.g. mode 8 at the race finish): places the shot on the road near the racer
    // and stores its pose and fov in *out; returns true.
    virtual bool V02(CCamOut *out);
    virtual void V03(int) {}                    // 0x249B0
    virtual void V04(CCamOut *out, float dt);   // 0x160080 (callee-pop 8)

    char    m_pad04[0x08 - 4];
    struct CRoadSeg *m_08;      // +0x08 road segment of the shot (from racer +0x18C4)
    float   m_0C;               // +0x0C fraction along node m_18
    int     m_10;               // +0x10 racer index into g_raceState.racers
    int     m_14;               // +0x14 passed to Place
    unsigned short m_18;        // +0x18 road node of the shot (from racer +0x18C8)
    char    m_pad1A[0x1C - 0x1A];
    int     m_1C;               // +0x1C lane side (0/1) the shot stands on
    int     m_20;               // +0x20 mode: 0 roadside shot aimed at the racer, 1 ahead on the road (no
                                //       aiming in V04), other: nothing
};
typedef char CheckOffset_C_vt_003A9AB8_20[offsetof(C_vt_003A9AB8, m_20) == 0x20 ? 1 : -1];

#endif
