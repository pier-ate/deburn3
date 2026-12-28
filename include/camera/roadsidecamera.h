// The camera at the roadside ahead of a racer (vtable 0x3A9AB8): it stands still and turns to follow the car, or looks back along
// the road. Slot 4 gives the pose of a frame, as in the other cameras.
#ifndef CAMERA_ROADSIDECAMERA_H
#define CAMERA_ROADSIDECAMERA_H

#include "camera/camerarig.h"           // CCamOut

// The view of a spectator, as on television; for example when a race is over and the car drives on by itself.
class CB3BehaviourTrackSide
{
public:
    virtual void Construct() {}                       // 0x20CD0 (NullFunction)
    virtual void Destruct() {}                       // 0x20CD0
    // slot 2, 0x15F5E0 (thiscall, ret 4; called by CB3PlayerCameraManager::SetActiveBehaviour with flow+0x250 when the flow
    // switches to this camera, e.g. mode 8 at the race finish): places the shot on the road near the racer
    // and stores its pose and fov in *out; returns true.
    virtual bool Prepare(CCamOut *out);
    virtual void Release(int) {}                    // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x160080 (callee-pop 8)

    char    m_pad04[0x08 - 4];
    struct CRoadSeg *m_road;      // +0x08 road segment of the shot (from racer +0x18C4)
    float   m_fraction;               // +0x0C fraction along node m_node
    int     m_racer;               // +0x10 racer index into g_raceState.racers
    int     m_stream;               // +0x14 passed to Place
    unsigned short m_node;        // +0x18 road node of the shot (from racer +0x18C8)
    char    m_pad1A[0x1C - 0x1A];
    int     m_lane;               // +0x1C FOLLOW_RACER: 0 the shot stands beside the leftmost lane, 1 the rightmost
    enum { FOLLOW_RACER = 0, ALONG_ROAD = 1 };
    int     m_mode;               // +0x20 stands beside an outer lane and turns after the racer, or on the road, looking back along it
};
typedef char CheckOffset_CB3BehaviourTrackSide_mode[offsetof(CB3BehaviourTrackSide, m_mode) == 0x20 ? 1 : -1];

#endif
