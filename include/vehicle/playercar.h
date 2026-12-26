// Player car view for src/vehicle/vehicle_005.cpp (tu 374, 0x10EDF0-0x10F8D0): the vehicle class
// with vtable C_vt_003B1138 and its input record. Provisional: overlaps CVehicle (vehiclesim.h) and
// CCarEntity (carentity.h), which can't be changed from here; only the fields the batch touches are
// named. Offsets are from the disassembly.
#ifndef VEHICLE_PLAYERCAR_H
#define VEHICLE_PLAYERCAR_H

#include "core/matrix.h"
#include "vehicle/vehiclesim.h"         // CVehicle (SetVelocityRatios)

struct CRacerAI;

// The racer record the car points at (+0x13F4): only two flags.
struct CPlayerRacer
{
    char pad000[0x1171];
    bool m_1171;                    // +0x1171
    char pad1172[0x19A8 - 0x1172];
    bool m_19A8;                    // +0x19A8
    char pad19A9[0x19BC - 0x19A9];
    signed char m_19BC;             // +0x19BC (racer slot index; p255_veh)
};

// The record at CPlayerCar+0x1550 (0x1AA1+ bytes): the input / replay state of the car.
struct CPlayerInput
{
    char          pad0000[0x18FD];
    unsigned char m_18FD;           // +0x18FD
    char          pad18FE[0x19C0 - 0x18FE];
    CMatrix       m_19C0;           // +0x19C0
    CVec4         m_1A00;           // +0x1A00 velocity
    CVec4         m_1A10;           // +0x1A10
    unsigned char m_1A20;           // +0x1A20 low 5 bits throttle, high 3 bits
    signed char   m_1A21;           // +0x1A21 steering
    unsigned char m_1A22;           // +0x1A22 bits 0-2 gear (7 = reverse), 0x08, 0x10 flags
    bool          m_1A23;           // +0x1A23 (p255_veh)
    char          m_1A24;           // +0x1A24 (p255_veh)
    bool          m_1A25;           // +0x1A25
    bool          m_1A26;           // +0x1A26
    char          pad1A27[1];
    int           m_1A28;           // +0x1A28 (p255_veh)
    char          pad1A2C[0x1A30 - 0x1A2C];
    CVec4         m_1A30;           // +0x1A30
    bool          m_1A40;           // +0x1A40
    char          pad1A41[0x1A50 - 0x1A41];
    CMatrix       m_1A50;           // +0x1A50
    int           m_1A90;           // +0x1A90
    bool          m_1A94;           // +0x1A94
    bool          m_1A95;           // +0x1A95
    char          pad1A96[2];
    CRacerAI     *m_1A98;           // +0x1A98
    char          pad1A9C[4];
    bool          m_1AA0;           // +0x1AA0
};

// Per-wheel record, 0xC0 bytes, array at CPlayerCar+0x870.
struct CPlayerWheel
{
    char  pad00[0x0C];
    float m_0C;                     // +0x0C speed ratio
    int   m_10;                     // +0x10
    int   m_14;                     // +0x14
    char  pad18[0x28 - 0x18];
    int   m_28;                     // +0x28
    char  pad2C[0x60 - 0x2C];
    unsigned short m_60;            // +0x60
    char  pad62[1];
    char  m_63;                     // +0x63
    char  pad64[0xC0 - 0x64];
};

// The slot-5 virtual of the racer at g_raceState.racerPool[0] (0x73A1D0): its position.
struct CRacerPosSource
{
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual const CVec4 *GetPos(CVec4 *buf);        // slot 5
};

// The car's data: a non-polymorphic aligned base placed after the vptr (+0x10).
struct CCarFields
{
    CMatrix       m_world;          // +0x10
    char          pad050[0xB0 - 0x50];
    float         m_B0;             // +0xB0
    float         m_B4;             // +0xB4
    float         m_B8;             // +0xB8
    float         m_BC;             // +0xBC
    CVec4         m_C0;             // +0xC0
    CVec4         m_D0;             // +0xD0
    CVec4         m_E0;             // +0xE0
    CVec4         m_impulse;        // +0xF0
    CVec4         m_angImpulse;     // +0x100
    CVec4         m_force;          // +0x110
    CVec4         m_torque;         // +0x120
    CVec4         m_130;            // +0x130
    char          pad140[0x198 - 0x140];
    int           m_198;            // +0x198
    char          pad19C[0x204 - 0x19C];
    CMatrix      *m_matrix;         // +0x204
    char          pad208[0x20E - 0x208];
    bool          m_20E;            // +0x20E (p255_veh)
    char          pad20F[1];
    char          m_210;            // +0x210 (p255_veh)
    char          m_211;            // +0x211
    char          m_212;            // +0x212
    char          pad213[0x217 - 0x213];
    char          m_217;            // +0x217
    char          pad218[0x870 - 0x218];
    CPlayerWheel  m_wheels[4];      // +0x870
    char          padB70[0x1160 - 0xB70];
    unsigned short m_1160;          // +0x1160
    char          pad1162[0x1169 - 0x1162];
    signed char   m_numWheels;      // +0x1169
    char          pad116A[0x1353 - 0x116A];
    unsigned char m_flags1353;      // +0x1353
    char          pad1354[0x13BC - 0x1354];
    float         m_13BC;           // +0x13BC
    char          pad13C0[0x13F4 - 0x13C0];
    CPlayerRacer *m_racer;          // +0x13F4
    char          pad13F8[0x13FC - 0x13F8];
    unsigned char m_13FC;           // +0x13FC
    char          pad13FD[3];
    float         m_1400;           // +0x1400
    float         m_1404;           // +0x1404
    float         m_1408;           // +0x1408
    char          pad140C[0x1414 - 0x140C];
    float         m_1414;           // +0x1414
    char          pad1418[0x1446 - 0x1418];
    bool          m_1446;           // +0x1446
    char          pad1447[0x144C - 0x1447];
    float         m_144C[4];        // +0x144C
    char          pad145C[0x1468 - 0x145C];
    float         m_1468;           // +0x1468
    char          pad146C[0x149C - 0x146C];
    float         m_149C;           // +0x149C
    char          pad14A0[0x14C8 - 0x14A0];
    int           m_gear;           // +0x14C8
    char          pad14CC[0x1524 - 0x14CC];
    int           m_1524;           // +0x1524
    char          m_1528;           // +0x1528
    char          pad1529[0x1550 - 0x1529];
    CPlayerInput *m_input;          // +0x1550
    bool          m_1554;           // +0x1554


    void ZeroForces()
    {
        m_impulse = CVec4(_mm_setzero_ps());
        m_angImpulse = CVec4(_mm_setzero_ps());
        m_force = CVec4(_mm_setzero_ps());
        m_torque = CVec4(_mm_setzero_ps());
        m_130 = CVec4(_mm_setzero_ps());
    }
};

class CPlayerCar : public CCarFields
{
public:
    // q30x: the slots as an interface without bodies. A car's table is one of those in vehicle/cartables.h (local 0x3B1160, AI 0x3B1240, network
    // 0x3B1138); the functions of the AI's and the network players' cars are CAICarSlots and CNetworkCarSlots there.
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual bool SetInput(CPlayerInput *in);        // slot 6
    virtual void Slot7();                           // slot 7
    virtual void V8();
    virtual void Slot9();                           // slot 9
    void Func_10F670();                             // the body of CNetworkCarSlots::Controls (vehicle_005.cpp, inline)

    CVec4 VelocityAt(const CVec4 *p) const;     // 0x1066A0 (this=ECX, return slot=EAX, p on the stack, ret 4): m_B0 + m_D0 x (p - position)

    // esc83: CCarFields::ZeroForces written as a CPlayerCar member with plain __m128 stores. Stores made
    // through the base-class `this` (CCarFields::ZeroForces) keep a later vptr load below them; here the
    // vptr load for a following virtual call can be scheduled above them, as the game does (0x10F8A0).
    void ZeroForcesV()
    {
        m_impulse.v = _mm_setzero_ps();
        m_angImpulse.v = _mm_setzero_ps();
        m_force.v = _mm_setzero_ps();
        m_torque.v = _mm_setzero_ps();
        m_130.v = _mm_setzero_ps();
    }

    void Func_10F370(int arg);          // the body of CNetworkCarSlots::Update (vehicle_005.cpp, inline)
    void Func_105BD0();                 // 0x105BD0 (this=ESI; not decompiled; holds an aligned frame)
    // 0x11BE50 is CCarSlot9Base::Func_11BE50 (below, esc680): the car base's own slot 0.
    void Func_104CA0(float v);          // 0x104CA0 (this=ECX, v on the stack, ret 4)
    void Func_105150();                 // 0x105150 (this=ECX; not decompiled)
    void Func_105340();                 // 0x105340 (this=EDI; not decompiled)
    static void __stdcall Func_104E20(CPlayerCar *car);     // 0x104E20 (ret 4; not decompiled)
    // 0x11F890 (this=EDI, two stack arguments, ret 8; holds an aligned frame): defined as
    // CVehicle::Func_11F890 (src/vehicle/playercarrumble.cpp); forwarder, no final-link alias (esc54).
    bool Func_11F890(bool a, int b) { return ((CVehicle *)this)->Func_11F890(a, b); }
    void Func_11C490(int a, int b);     // 0x11C490 (this=EDI, two stack arguments, ret 8; src/vehicle/playercarrumble.cpp; not decompiled)
    // 0x10F200 (stdcall, car/arg/out on the stack): restores the car after a reset, stepping toward the saved matrix.
    static bool __stdcall FUN_10F200(CPlayerCar *car, int arg, CMatrix *out);
    // 0x1204C0 (this=EAX, t=XMM0; holds an aligned frame): CVehicle::Func_1204C0 (playercarrumble.cpp).
    void Func_1204C0(float t) { ((CVehicle *)this)->Func_1204C0(t); }
    void Func_106290();                 // 0x106290 (this=EAX): racer-driver reset, then the matrix/force clear
    void Func_106150();                 // 0x106150 (this=EAX; vehicle_001.cpp): car reset (timer/slot, forces, wheel flags)
    void Func_105AA0();                 // 0x105AA0 (this=ESI; vehicle_001.cpp): re-aims the velocity along the car, re-selects the gear
    void Func_106370();                 // 0x106370 (this=ESI; vehicle_001.cpp): follow-racer state and ahead/behind blend
    void FUN_10EE20();                  // 0x10EE20 (this=ESI)
    void FUN_10EEF0(const CMatrix *m);  // 0x10EEF0 (m=EAX, this=ESI)
    void FUN_10EF80();                  // 0x10EF80
    bool FUN_10EFB0();                  // 0x10EFB0 (this=ESI)
    void FUN_10F080();                  // 0x10F080 (this=EAX)
    static bool __stdcall FUN_10F100(CPlayerCar *car, CMatrix *out);   // 0x10F100
    void FUN_10F7E0();                  // 0x10F7E0
    void FUN_10F8A0();                  // 0x10F8A0

    // Callees outside this TU (stand-ins in the harness).
    // 0x11A8F0 is CCarSlot9Base::Func_11A8F0 (below, esc681): the car base's own slot 6.
    // 0x11ECF0 is CCarSlot9Base::Slot9 (below, esc680).
    // 0x120470 (v=EAX, this=ECX): CVehicle::SetVelocityRatios (vehiclesim.h, src/vehicle/playercarrumble.cpp)
    // on the same car object.
    void SetVelocityRatios(const CVec4 &v) { ((CVehicle *)this)->SetVelocityRatios(v); }
};

// esc680: 0x11ECF0 (the drive-force step) is the car family base's own slot 9 (esc56's dead base-class virtual).
// Every concrete car overrides slot 9 again (0x104D30 of vtable 0x3B1240, 0x10F670 of 0x3B1138, 0x117F90 of
// 0x3B1160) and ends in a tail `jmp 0x11ECF0`; the base vtable is discarded, so the address is nowhere in the XBE,
// but the function is still virtual and keeps thiscall (this=ECX). As a plain member the whole-program link gave
// it another `this` register and the overrides could not tail-jump. Our headers have no common car base, so this
// is a VIEW: a class that sees the CPlayerCar fields and declares the one slot. Never instantiated (no vtable);
// always call it qualified: ((CCarSlot9Base *)this)->CCarSlot9Base::Slot9().
class CCarSlot9Base : public CPlayerCar
{
public:
    virtual void Slot9();               // 0x11ECF0 (src/vehicle/playercarrumble.cpp)
    // The same for slot 0: 0x11BE50 (this=ECX, arg on the stack, ret 4) is called only by the slot-0 overrides
    // 0x104A90 (vtable 0x3B1240), 0x117870 (0x3B1160) and the 0x3B1138 one (call at 0x10F65D). Declared here it
    // is a new virtual of the view (CPlayerCar::V0 takes no argument), which is all the convention needs.
    virtual void Func_11BE50(int arg);  // 0x11BE50 (src/vehicle/playercarrumble.cpp)
    // esc681, slot 6: 0x11A8F0 (this=ECX, in on the stack, ret 4; returns true) is called only by the slot-6
    // overrides 0x1049A0 (vtable 0x3B1240) and 0x10EDF0 (0x3B1138).
    virtual bool Func_11A8F0(CPlayerInput *in);     // 0x11A8F0 (src/vehicle/playercarrumble.cpp)
};

void Func_106630(CPlayerCar *car);                                    // 0x106630 (car=EAX; src/vehicle/C_vt_003B1108.cpp): removes the component of m_E0 along the matrix row 2
// 0x104840 (car=EDX; the unused first parameter is dropped by LTCG): sets reset flag 4 and clears the
// motion block at +0x160. esc227: a header inline in the game, always called out of line, so a COMDAT:
// every caller assumes the full scratch clobber set (car kept in ESI and copied to EDX at each call,
// flags or'ed through AL), although the body never writes EDX. Defined in a .cpp, the final link knew
// its real clobbers and kept the car in EDX (0x10F770, 0x18E6B0 differed; harness stand-ins hid it
// with an opaque call). Annotation: src/vehicle/vehicle_001.cpp.
#include <string.h>
#include "vehicle/vtcar.h"
inline __declspec(noinline) void __fastcall Func_104840(int, CPlayerCar *car)
{
    CVtCar *v = (CVtCar *)car;
    car->m_flags1353 |= 4;
    car->m_212 = 0;
    memset(&v->m_160, 0, 0x60);
    v->m_160.v = _mm_setzero_ps();
    v->m_170.v = _mm_setzero_ps();
    v->m_190 = 0;
    v->m_194 = 0.0f;
    v->m_198 = 0;
}
struct SMat4 { CVec4 r[4]; };                   // as in src/net/C_vt_003AC6E8.cpp
struct SMatHolder;
void SetMasterMatrix(SMatHolder *h, const SMat4 *src);   // 0xFFBF0 (src=ECX, h=EDX); the car is a matrix holder
void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);   // 0xFFDD0 (src=EDI, dst=ESI, rest on the stack)

#endif
