// The camera that goes over from one camera to another and blends their poses (CB3PlayerCameraManager+0x920, vtable 0x3AA0C4).
// It is the same object as CFlowTimer (race/playerflow.h), which must stay without virtual functions: CB3PlayerCameraManager holds it by value
// and its constructor does not store this table; game/gameobj.cpp does.
#ifndef CAMERA_FLOWTIMERCAMERA_H
#define CAMERA_FLOWTIMERCAMERA_H

#include "camera/camerarig.h"           // CCameraBase, CCamOut

// The glide from one camera to the next, one per local player. While it runs, both cameras are active and go on moving.
class CB3BehaviourInterpolate : public CCameraBase
{
public:
    virtual bool Prepare(const CCamOut *out);       // 0x15D170 (callee-pop 4)
    virtual void Release(int) {}                    // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x15D340 (callee-pop 8)
};

#endif
