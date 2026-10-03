// Car view for src/traffic/traffic_001.cpp (tu 380, 0x120800-0x121BC0) and
// src/traffic/C_vt_003B1188.cpp (tu 382, 0x121BC0-0x127080): the vehicle object with vtable
// C_vt_003B1138 / C_vt_003B1240, seen only through the fields these helpers touch. Provisional:
// overlaps CPlayerCar (vehicle/playercar.h), CVehicle (vehicle/vehiclesim.h) and CCarEntity
// (vehicle/carentity.h), which can't be extended from here. Offsets are from the disassembly.
#ifndef TRAFFIC_CARVIEW_H
#define TRAFFIC_CARVIEW_H

#include "core/matrix.h"

struct CCarMgr;
class CPlayerCar;                       // vehicle/playercar.h's view (racestate.h has another)
struct CVec3 { float x, y, z; CVec3(float a, float b, float c) : x(a), y(b), z(c) {} };

// Per-wheel record (0xC0 bytes, array at car+0x870): two bytes read by 0x125CF0.
struct CWheelFlags
{
    char          pad00[0x60];
    unsigned char m_60;                 // +0x60
    char          pad61[2];
    char          m_63;                 // +0x63
    char          pad64[0xC0 - 0x64];
};

// Damage state at car+0xCC4: the part state bytes and the "detach pending" record.
struct CCarDamageView
{
    char          pad000[0x4AC];
    unsigned char m_4AC[0x20];          // +0x4AC per-wheel state byte (3 = gone)
    char          pad4CC[0x1023 - 0x4CC];
    unsigned char m_1023;               // +0x1023
    signed char  *m_1024;               // +0x1024 (first byte = a count)
};

// The 0x80-byte block at car+0x1360 that 0x120EC0 copies.
struct CCarSnapshot
{
    CVec4         m_vec[4];             // +0x00
    int           m_40[6];              // +0x40
    char          m_58;                 // +0x58
    char          m_59;                 // +0x59
    char          m_5A;                 // +0x5A
    char          m_5B;                 // +0x5B
    int           m_5C[9];              // +0x5C
};

struct CCarView
{
    char          pad000[0xBC];
    float         m_speed;              // +0xBC
    CVec4         m_vel;                // +0xC0
    char          padD0[0xF0 - 0xD0];
    CVec4         m_force[5];           // +0xF0 impulse, angular impulse, force, torque, +0x130
    char          pad140[0x190 - 0x140];
    unsigned char m_190;                // +0x190
    char          pad191[0x204 - 0x191];
    CMatrix      *m_matrix;             // +0x204 (position row at +0x30)
    char          pad208[0x212 - 0x208];
    char          m_212;                // +0x212
    char          pad213[0x870 - 0x213];
    CWheelFlags   m_wheels[4];          // +0x870
    char          padB70[0xCC4 - 0xB70];
    CCarDamageView *m_damage;           // +0xCC4
    char          padCC8[0x1169 - 0xCC8];
    signed char   m_numWheels;          // +0x1169
    char          pad116A[0x1353 - 0x116A];
    unsigned char m_1353;               // +0x1353
    char          pad1354[0x2424 - 0x1354];
    CCarView     *m_towed;              // +0x2424
    char          m_2428;               // +0x2428
    char          pad2429[3];
    char          m_242C;               // +0x242C

    // 0x00120800 (virtual slot 8 of C_vt_003B1138 / C_vt_003B1240; this=ECX, one stack argument, ret 4).
    void Func_120800(int arg);
    // 0x001270D0 (physics_001.cpp; this=ESI, a=EAX, two stack arguments, ret 8).
    void Func_1270D0(const CVec3 &a, const CVec3 *dir, float dist);
    // 0x00121400 (this=EAX).
    void ReleaseTowed();
    // 0x00125380 (this=EAX, flags=ECX, two stack arguments, ret 8).
    void Func_125380(int flags, float b, int unused);
    // 0x00106F20 (this=EAX).
    void Func_106F20();
    // 0x001253C0 (this=ESI, one stack argument, ret 4).
    void Func_1253C0(int arg);
    // 0x00125CF0 (this=ESI, one stack argument, ret 4).
    bool Func_125CF0(bool flag);
    // 0x00125AC0 (this=EDI).
    void Func_125AC0();
    };

extern CCarMgr g_carMgr;                // 0x0064B310
// A rigid body with a torque accumulator (+0x80) and a matrix pointer (+0xB8).
struct CBodyView
{
    char     pad00[0x80];
    CVec4    m_torque;                  // +0x80
    char     pad90[0xB8 - 0x90];
    CMatrix *m_matrix;                  // +0xB8
    // 0x00122090 (this=EAX, point=EDX, force on the stack, ret 4): torque of a force at a point.
    void AddTorqueAt(const CVec4 &point, const CVec4 &force);
};

// 0x00121BC0 (hidden return slot, then two stack arguments; up=ECX forwarded to 0x11A720).
CMatrix MakeMatrix(const CVec4 &fwd, const CVec4 &pos, const CVec4 &up);
// 0x00121C00 (a=EAX, b=ECX, return slot=EBX): right/up/forward basis from two vectors.
CMatrix MakeBasis(const CVec4 &a, const CVec4 &b);
// 0x0011A720 (fwd=EAX, up=ECX; out matrix on the stack; playercarrumble.cpp).
void LookAt(CMatrix *out, const CVec4 &fwd, const CVec4 &up);
// 0x00125A50 is DetachPart (gamemodes/carparts.h).

// 0x00104840 (vehicle_001.cpp; car=EDX).
void __fastcall Func_104840(int unused, CPlayerCar *car);
// 0x001213C0 (car=EDX).
void ResetForces(CCarView *car);
// 0x00111340 (surfaces.cpp; same shape, returns the car).
CCarView *__stdcall CarMgrFind(CCarMgr *mgr, CCarView *car, int a, int b);
// 0x00115130 (surfaces.cpp; the manager, then three stack arguments, ret 0x10).
void __stdcall CarMgrCall(CCarMgr *mgr, CCarView *car, int a, int b);

// 0x00120EC0 (dst=EAX, src=ECX).
void CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst);

// The gear table at car+0x1448: the float ratios from +0x08 (count at +0x84), picks the working
// value stored at +0x54.
struct CGearbox
{
    char  pad00[8];
    float m_ratio[6];                   // +0x08 (the table runs on past +0x20 for m_count entries)
    float m_final;                      // +0x20
    char  pad24[4];
    float m_limit;                      // +0x28
    char  pad2C[0x54 - 0x2C];
    float m_result;                     // +0x54
    char  pad58[0x84 - 0x58];
    int   m_count;                      // +0x84
    // 0x00121B50 (this=ECX, one stack argument, ret 4; XMM2 = a float).
    void Select(float a, float b, float x, float y);
};

#endif
