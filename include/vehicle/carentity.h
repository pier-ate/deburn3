// CCarEntity: a car as an object of the world: place, speed and the forces on it (src/vehicle/applyforce.cpp and
// getposition.cpp, 0x1064B0-0x106630). The same object as CPlayerCar (vehicle/playercar.h). The four accumulators at +0xF0..+0x12F
// are rigid-body impulse/force sums, cleared and integrated by the physics step.
#ifndef VEHICLE_CARENTITY_H
#define VEHICLE_CARENTITY_H

#include "core/inobject.h"
#include "core/matrix.h"

struct CRacer;

// A car in the world.
struct CCarEntity
{
    char     pad000[0x10];
    CMatrix  m_world;           // +0x10 rows: right +0x10, up +0x20, at +0x30, position +0x40
    char     pad050[0xBC - 0x50];
    float    m_speed;                   // +0xBC metres per second
    char     pad0C0[0xF0 - 0xC0];
    CVec4    m_impulse;         // +0xF0
    CVec4    m_angImpulse;      // +0x100
    CVec4    m_force;           // +0x110
    CVec4    m_torque;          // +0x120
    char     pad130[0x204 - 0x130];
    CMatrix *m_matrix;          // +0x204: world matrix (row 3 = position)
    char     pad208[0x20D - 0x208];
    unsigned char m_debugSlot;  // +0x20D index of this car's CDebugDisplay triangle list
    char     pad20E[0x215 - 0x20E];
    char     m_control;         // +0x215 1 = local human player
    char     pad216[0x13F4 - 0x216];
    CRacer  *m_racer;           // +0x13F4
    char     pad13F8[0x1400 - 0x13F8];
    float    m_throttle;        // +0x1400
    char     pad1404[0x1444 - 0x1404];
    bool     m_boosting;        // +0x1444 probably; clamps throttle to [0.8, 1]
    char     pad1445[0x149C - 0x1445];
    float    m_engineSpeed;     // +0x149C rad/s (x 60/2pi = rpm)
    char     pad14A0[0x14A4 - 0x14A0];
    int      m_engineOff;       // +0x14A4
    char     pad14A8[0x14C8 - 0x14A8];
    int      m_gear;            // +0x14C8
    char     pad14CC[0x1524 - 0x14CC];
    int      m_powerslide;              // +0x1524 CVehicle::m_powerslide
    char     pad1528[0x153D - 0x1528];
    bool     m_153D;                    // +0x153D
    char     pad153E[0x1550 - 0x153E];
    bool     m_fullPhysics;            // +0x1550 (read by CAIDriver::IsCarFlag1550)
    // The next ones only in the cars of the AI drivers.
    char     pad1551[2];
    bool     m_1553;                    // +0x1553 set while the driver is past its catch-up laps and ahead of its time (0x171A10)
    signed char m_nearestPlayer;        // +0x1554 the human racer it is measured against (index into racerPool)
    char     pad1555[3];
    int      m_playerPlace;             // +0x1558 2, 3 = where that player is; 3 lets the driver catch up (0x1734C0)
    float    m_155C;                    // +0x155C scales the extra catch-up speed (0x1734C0)
    char     pad1560[0x18E0 - 0x1560];
    CVec4    m_velocity;        // +0x18E0 (player-car class, 0x4AD0 bytes)

    // Header inline; out-of-line copy at 0x001064B0 (this=ESI, impulse=EAX, point on the stack).
    void ApplyImpulse(const CVec4 &impulse, const CVec4 &point)
    {
        m_impulse = Vec4Add(m_impulse, impulse);
        CVec4 t;
        TorqueAt(t, point, impulse);
        m_angImpulse = Vec4Add(m_angImpulse, t);
    }

    void  ApplyForce(const CVec4 &force, const CVec4 &point);
    // 0x001205E0 (this=EAX, impulse=EDI, point on the stack, ret 4; playercarrumble.cpp): adds the impulse
    // linearly while the car is in state 1/2 or its spin (+0xD0) and the induced torque agree in sign.
    void  ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point);
    void  TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const;
    // Header inline; out-of-line copy at 0x00106600 (this=ECX, return slot=EAX).
    CVec4 GetPosition() const { return m_matrix->row[3]; }
};

// Per-player slots at 0x0064B380 (stride 0x30); the car pointer is at +0xC (0x64B38C).
struct CPlayerSlot
{
    char        pad00[0xC];
    CCarEntity *car;            // +0x0C
    char        pad10[0x30 - 0x10];
};
#define g_playerSlots IN_OBJECT(g_world, 0x3c980, CPlayerSlot (*)[])  // 0x0064B380

#endif
