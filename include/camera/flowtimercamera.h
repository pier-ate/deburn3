// (q30x) The camera interface of the player flow's timer (CPlayerFlow+0x920, table 0x3AA0C4). CFlowTimer (race/playerflow.h) stays without a
// virtual function, because CPlayerFlow holds it by value and its constructor does not store this table; game/gameobj.cpp does.
#ifndef CAMERA_FLOWTIMERCAMERA_H
#define CAMERA_FLOWTIMERCAMERA_H

#include "camera/C_vt_003A93D0.h"       // CCameraBase, CCamOut

class CFlowTimerCamera : public CCameraBase
{
public:
    virtual bool V02(const CCamOut *out);       // 0x15D170 (callee-pop 4)
    virtual void V03(int) {}                    // 0x249B0
    virtual void V04(CCamOut *out, float dt);   // 0x15D340 (callee-pop 8)
};

#endif
