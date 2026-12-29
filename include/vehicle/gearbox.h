// CGearbox: the gearbox and engine of a car, at car+0x1448 (src/traffic/trafficwreck.cpp, 0x1214A0-0x121B50): the gear
// ratios with their count, the torque curve and the state of a gear change.
#ifndef VEHICLE_GEARBOX_H
#define VEHICLE_GEARBOX_H

#include "core/random.h"

struct CCarView;

// It turns the pedal into the force on the driven wheels, and changes gear by itself. With m_manual set the player would do that with
// two buttons (CARBUTTON_SHIFT_UP, CARBUTTON_SHIFT_DOWN), but nothing found sets it.
struct CGearbox
{
    // The three belong together: the ratio of every gear is read as m_ratio[m_gear - 1], which is one of the first two for
    // reverse (m_gear = -1) and neutral (0).
    float m_ratioReverse;               // +0x00
    float m_ratioNeutral;               // +0x04
    float m_ratio[6];                  // +0x08 first to sixth gear; 0 ends the list
    float m_final;                      // +0x20
    float m_idle;                       // +0x24 idle rpm
    float m_limit;                      // +0x28 the rpm at which it changes up
    float m_down;                       // +0x2C down-shift rpm
    char  pad30[0x38 - 0x30];
    float m_maxRpm;                     // +0x38
    float m_torque;                     // +0x3C
    float m_currentMaxRpm;              // +0x40
    float m_knee1, m_knee2;             // +0x44 / +0x48 torque curve knees, rad/s: full torque between them
    float m_boost, m_boostRange;        // +0x4C / +0x50 the kick when a boost starts: extra torque, and seconds until it is gone
    float m_engineSpeed;                // +0x54 engine speed, rad/s
    float m_shiftTime;                         // +0x58 seconds until the gear change is done
    int   m_shifting;                         // +0x5C a gear change is under way
    int   m_wheelsSlipping;                         // +0x60 wheels slipping or in the air
    char  pad64[4];
    CRandom m_random;                   // +0x68 the random numbers for the engine's jitter
    int   m_manual;                         // +0x70 manual box
    int   m_74;                         // +0x74 no reader found
    int   m_shiftUpHeld;                         // +0x78
    int   m_shiftDownHeld;                         // +0x7C
    int   m_gear;                         // +0x80 -1 = reverse, 0 = neutral, 1 = first
    int   m_count;                      // +0x84 number of forward gears
    float m_shiftUpDelay;                         // +0x88 seconds until it may change up again by itself
    float m_shiftDownDelay;                         // +0x8C the same for a change down
    CCarView *m_owner;                     // +0x90 owning car
    // 0x001214A0 (this=EAX, one stack argument, ret 4): reset and count the gear ratios.
    bool Init(CCarView *owner);
    // 0x00121560 (this=ESI, boost=EDI, three stack dwords, ret 0xC; result in ST0): the drive force.
    // Must keep boost behind wheel, for the calls at 0x11F38C and 0x11F3B4.
    float Step(float pedal, float wheel, int boost, int onGrid);
    void ClearState()
    {
        m_engineSpeed = 0.0f;
        m_shiftTime = 0.0f;
        m_shifting = 0;
        m_wheelsSlipping = 0;
        m_currentMaxRpm = m_maxRpm;
        m_random.b = 0x02B9D6F8;        // a fixed seed
        m_random.a = 0xFD462907;
        int *z = &m_74;                 // must write the four zeros through a pointer (0x1214A0)
        z[0] = 0;
        z[1] = 0;
        z[2] = 0;
        z[3] = 0;
    }
    // 0x00121B50 (this=ECX, one stack argument, ret 4; speed = XMM2, radius on the stack): returns the gear for a car speed
    // (EAX) and sets m_engineSpeed to the engine speed in it (for the top gear: in the gear below). radius is that of the
    // wheels; a and b are not used.
    int Select(float a, float b, float speed, float radius);
    void ShiftUp();                     // 0x0011A7B0 (this=EAX; vehicle/playercarphysics.cpp) one gear up
    void ShiftDown();                   // 0x0011A7E0 (this=EAX) one gear down
};
typedef char CheckSize_CGearbox[sizeof(CGearbox) == 0x94 ? 1 : -1];

#endif
