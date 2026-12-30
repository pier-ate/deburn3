// The free camera a player steers with the pad (vtable 0x3A9514), probably a tool for the developers: it stands still, moves
// with a car, turns with it, or circles round it.
#ifndef CAMERA_FLYAROUNDCAMERA_H
#define CAMERA_FLYAROUNDCAMERA_H

#include "core/matrix.h"
#include "camera/camerarig.h"           // CCamOut

// The right thumb button changes between moving with the car and also turning with it, the left one starts the circling; with the
// right trigger held the sticks change height, roll and field of view.
class CB3BehaviourFlyAround
{
public:
    virtual void Construct() {}               // +0x00 NullFunction 0x20CD0
    virtual void Destruct() {}               // +0x04 NullFunction
    virtual bool Begin(CCamOut *out);   // +0x08 0x15C070
    virtual void Release(int) {}            // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x15C130 (callee-pop 8)

    bool   m_posed;                        // +0x04 no reader found
    char   pad05[0x10 - 0x05];
    char   m_carMatrix[0x40];                  // +0x10 the car's matrix of the last frame (a CMatrix member would
                                        //       align the class to 16 and move the fields)
    float  m_distance;                        // +0x50 distance to the followed car (Setup)
    float  m_yaw;                        // +0x54 yaw to it, degrees
    float  m_orbitAngle;                        // +0x58 degrees, only used with m_autoOrbit
    float  m_pitch;                        // +0x5C pitch to it, degrees
    int    m_padIndex;                        // +0x60
    int    m_player;                    // +0x64 local player index
    int    m_racerSlot;                        // +0x68 racer slot being followed
    int    m_prevRacerSlot;                        // +0x6C previous slot
    int    m_startStill;                        // +0x70
    enum { MOVE_FREE = 0, MOVE_ON_CAR = 1, MOVE_BESIDE_CAR = 2, MOVE_ORBIT = 3 };
    int    m_moveMode;                        // +0x74 how it goes with the car: not at all, turned with it, only moved with it, round it
    char   m_name[9];                   // +0x78 "Player 1" / "Player 2"
    char   pad81[0x88 - 0x81];
    bool   m_invertPitch;                        // +0x88 nothing sets it
    bool   m_autoOrbit;                        // +0x89 circles by itself, 3 degrees a frame; nothing sets it

    CMatrix &Mat() { return *(CMatrix *)m_carMatrix; }

    void Init(int player, int startStill);  // 0x15BFF0 (this=EAX, player=ECX, startStill on the stack, ret 4)
    // 0x15BEF0 (cam=ESI, slot=EAX, out=ECX; caller-pop: not a member)
    static void Retarget(int slot, CCamOut *out, CB3BehaviourFlyAround *cam);
    void Setup(CCamOut *out);           // 0x15BD10 (this=EDI, out on the stack, ret 4)
};

#endif
