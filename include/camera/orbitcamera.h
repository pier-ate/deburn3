// The camera that circles round a car, used after a takedown by race/incamerastate.cpp (vtable 0x3A94FC, installed by 0x15900 at
// +0x2F0 of the player flow).
#ifndef CAMERA_ORBITCAMERA_H
#define CAMERA_ORBITCAMERA_H

#include "camera/camerarig.h"           // CCamOut, CMatrix

// It keeps the height and distance it was set up with and turns at a steady rate; the car it circles may go on moving. The same object
// as CChaseState (camera/cameratuning.h).
// Slots: 0 0x15B160, 1 0x20CD0, 2 0x15F0A0 (ret 4), 3 0x249B0 (ret 4), 4 0x15F270 (ret 8).
class CB3BehaviourRotate : public CCameraBase
{
public:
    virtual bool Prepare(CCamOut *out);                     // 0x15F0A0 Enter: the first pose, in front of the car along its lane (m_angle is not used yet)
    virtual void Release(int) {}                            // 0x249B0
    virtual void Update(CCamOut *out, float dt);        // slot 4, 0x15F270

    char    m_pad04[0x10 - 0x04];
    float   m_matRaw[16];       // +0x10 a CMatrix (row 3 = the followed point); must stay an array: an aligned member would move the fields
    float   m_angle;            // +0x50 orbit angle (degrees)
    float   m_startAngle;       // +0x54 copied to m_angle on entry
    float   m_side;             // +0x58 the sense of the turn: 1 or -1
    float   m_angularSpeed;     // +0x5C degrees per second
    float   m_height;           // +0x60 height offset
    float   m_radius;           // +0x64 orbit radius
    float   m_lookHeight;       // +0x68 of the point looked at
    int     m_slot;             // +0x6C racer slot
    int     m_stream;           // +0x70 the part of the world in which the ground is looked for

    CMatrix &Mat() { return *(CMatrix *)m_matRaw; }
};

#endif
