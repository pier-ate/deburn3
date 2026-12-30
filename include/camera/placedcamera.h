// A camera whose pose comes from a placement in the data (vtable 0x3A9384): fixed in the world, moved with a player's car, or
// moved and turned with it.
#ifndef CAMERA_PLACEDCAMERA_H
#define CAMERA_PLACEDCAMERA_H

#include "camera/camerarig.h"           // CCamOut
#include "race/placement.h"

// The kind of a placement, the low four bits of CPlacement::m_flags. The camera editor calls them "Static", "Rig Position" and
// "Rig Orientation" (g_camShotKindNames).
enum EPlacementKind
{
    PLACEMENT_FIXED      = 0,           // stands still in the world
    PLACEMENT_BESIDE_CAR = 1,           // moves with the car, but does not turn with it
    PLACEMENT_ON_CAR     = 2            // moves and turns with the car
};

// It has no movement of its own: the placement that m_place points to says where it is and what it goes with.
// CB3BehaviourKeyFrame (vtable 0x3A9384; slot 0 0x15B160, slot 1 NullFunction, slot 3 0x249B0).
class CB3BehaviourKeyFrame : public CCameraBase
{
public:
    virtual bool Prepare(CCamOut *out);                    // slot 2, 0x15DA10
    virtual void Release(int) {}                            // 0x249B0
    virtual void Update(CCamOut *out, int unused);    // slot 4, 0x15DB50 (callee-pop 8)

    char        m_pad04[4];
    CPlacement *m_place;                                // +0x08
};

#endif
