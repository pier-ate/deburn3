// The free camera a player steers with the pad (vtable 0x3A9514), probably a tool for the developers: it stands still, moves
// with a car, turns with it, or circles round it.
#ifndef CAMERA_PLAYERS_H
#define CAMERA_PLAYERS_H

#include "core/matrix.h"
#include "camera/camerarig.h"           // CCamOut

class CB3BehaviourFlyAround
{
public:
    virtual void V00() {}               // +0x00 NullFunction 0x20CD0
    virtual void V01() {}               // +0x04 NullFunction
    virtual bool Begin(CCamOut *out);   // +0x08 0x15C070
    virtual void V03(int) {}            // 0x249B0
    virtual void V04(CCamOut *out, float dt);   // 0x15C130 (callee-pop 8)

    bool   m_04;                        // +0x04
    char   pad05[0x10 - 0x05];
    char   m_10[0x40];                  // +0x10 the slot car's matrix at Begin (a CMatrix member would
                                        //       align the class to 16 and move the fields)
    float  m_50;                        // +0x50 distance to the followed car (Setup)
    float  m_54;                        // +0x54 yaw to it, degrees
    float  m_58;                        // +0x58
    float  m_5c;                        // +0x5C pitch to it, degrees
    int    m_60;                        // +0x60
    int    m_player;                    // +0x64 local player index
    int    m_68;                        // +0x68 racer slot being followed
    int    m_6c;                        // +0x6C previous slot
    int    m_70;                        // +0x70
    int    m_74;                        // +0x74
    char   m_name[9];                   // +0x78 "Player 1" / "Player 2"
    char   pad81[0x88 - 0x81];
    bool   m_88;                        // +0x88
    bool   m_89;                        // +0x89

    CMatrix &Mat() { return *(CMatrix *)m_10; }

    void Init(int player, int arg);     // 0x15BFF0 (this=EAX, player=ECX, arg on the stack, ret 4)
    // 0x15BEF0 (cam=ESI, slot=EAX, out=ECX; caller-pop: not a member)
    static void Retarget(int slot, CCamOut *out, CB3BehaviourFlyAround *cam);
    void Setup(CCamOut *out);           // 0x15BD10 (this=EDI, out on the stack, ret 4)
};

#endif
