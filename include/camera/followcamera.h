// The camera behind the player's car in normal driving: it turns with the car, with a delay in yaw and pitch.
// (vtable 0x3A9C28; slots: 0 0x15B160, 1 0x15EF00, 2 0x15E060 (ret 4), 3 0x249B0, 4 0x15E550).
#ifndef CAMERA_FOLLOWCAMERA_H
#define CAMERA_FOLLOWCAMERA_H

#include "camera/camerarig.h"           // CCamOut, CMatrix

#include "core/vec4init.h"
extern CVec4F g_camAxisX;               // 0x00414AD0 (1, 0, 0, 0)
extern float g_camFollowFov;             // 0x003F7214 (90.0)
extern float g_camFramesPerSec;         // 0x003F720C (60.0) Update: damping steps per second
extern float g_camFollowFovHigh;         // 0x003F7210 (110.0) Update: fov at full boost (m_boostRamp 1)
extern float g_camFollowPull;            // 0x003F7218 (2.3) Update: the camera moves forward by this times (1 - 1 / tan(half the fov)): 0 m at 90, 0.7 m at 110 degrees
extern float g_camFollowSpeedMax;        // 0x003F721C (50.0) Update: speed (mph) below which the shot is placed

// The camera of normal driving. Where it sits comes from the tuning of the car (CCarCameraTuning, camera/cameratuning.h), of which it
// holds one as long as it follows that car.
class CB3BehaviourRaceCarFollow : public CCameraBase
{
public:
    virtual void Destruct();                         // 0x15EF00
    virtual bool Prepare(CCamOut *out);            // slot 2, 0x15E060 (callee-pop 4)
    virtual void Release(int) {}                    // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x15E550 (callee-pop 8)

    char           m_pad04[4];
    // No matrix, but CCarCameraTuning's four "Camera/Follow/" vectors: row 0 the camera's place from the point it turns round,
    // row 1 that point on the car, row 2 x and y the rates of pitch and yaw, row 3 x the tilt in degrees.
    const CMatrix *m_tuning;     // +0x08
    char           m_pad0C[4];
    unsigned __int64 m_tuningCar;  // +0x10 id of the car whose camera tuning it holds
    float          m_yaw;        // +0x18 accumulated yaw (degrees)
    float          m_pitch;        // +0x1C pitch of the car (degrees)
    int            m_slot;      // +0x20 racer slot
    bool           m_turnYaw;        // +0x24
    char           m_pad25;
    bool           m_flip;      // +0x26 looks backwards: set for the second of a player's two (sub-state 3, playerflow.cpp)
};

#endif
