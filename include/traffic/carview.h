// A car (a racer's or a traffic car) as src/traffic/trafficwreck.cpp and src/traffic/carbody.cpp see it: its body,
// wheels, damage and gearbox, with only the fields they touch. The same object as CPlayerCar (vehicle/playercar.h), CVehicle
// (vehicle/vehiclesim.h) and CCarEntity (vehicle/carentity.h).
#ifndef TRAFFIC_CARVIEW_H
#define TRAFFIC_CARVIEW_H

#include "core/inobject.h"
#include "core/matrix.h"
#include "core/conv.h"                  // MATCH_VOLATILE

struct CCarMgr;
struct CCarDef;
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
    unsigned char m_wheelState[0x20];          // +0x4AC per-wheel state byte (3 = gone)
    char          pad4CC[0xF78 - 0x4CC];
    float         m_wheelWear[16];            // +0xF78 per-wheel (6) then per-part float
    char          padFB8[0x1023 - 0xFB8];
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

// The car.
struct CCarView
{
    char          pad000[0xBC];
    float         m_speed;              // +0xBC
    CVec4         m_vel;                // +0xC0
    char          padD0[0xE0 - 0xD0];
    CVec4         m_angMomentum;                 // +0xE0 (0x120AA0 removes the part along the matrix's first row)
    CVec4         m_force[5];           // +0xF0 impulse, angular impulse, force, torque, +0x130
    char          pad140[0x170 - 0x140];
    CVec4         m_contactNormal;                // +0x170
    char          pad180[0x190 - 0x180];
    unsigned char m_contactSurface;                // +0x190
    char          pad191[0x198 - 0x191];
    int           m_contactKind;                // +0x198
    char          pad19C[0x204 - 0x19C];
    CMatrix      *m_matrix;             // +0x204 (position row at +0x30)
    char          pad208[0x212 - 0x208];
    char          m_touching;                // +0x212
    char          pad213[0x870 - 0x213];
    CWheelFlags   m_wheels[4];          // +0x870
    char          padB70[0xCC0 - 0xB70];
    CCarDef *m_def;                     // +0xCC0 vehicle definition (gamemodes/carparts.h)
    CCarDamageView *m_damage;           // +0xCC4
    char          padCC8[0x1169 - 0xCC8];
    signed char   m_numWheels;          // +0x1169
    char          pad116A[0x1353 - 0x116A];
    unsigned char m_1353;               // +0x1353
    char          pad1354[0x2424 - 0x1354];
    CCarView     *m_towed;              // +0x2424
    char          m_isTrailer;               // +0x2428
    char          pad2429[3];
    char          m_242C;               // +0x242C

    // 0x00120800 (virtual slot 8 of C_vt_003B1138 / C_vt_003B1240; this=ECX, one stack argument, ret 4).
    void DoCrashBreaker(int arg);
    // 0x001270D0 (vehicledamage.cpp; this=ESI, a=EAX, two stack arguments, ret 8).
    void HitAtBoxPoint(const CVec3 &a, const CVec3 *dir, float dist);
    // 0x00127180 (vehicledamage.cpp; this=EAX; spawns five debris pieces).
    void HitAllSides();
    // 0x00121400 (this=EAX).
    void ReleaseTowed();
    // 0x00125380 (this=EAX, flags=ECX, two stack arguments, ret 8).
    void FireAirRam(int flags, float b, int unused);
    // 0x00125490 (this=EAX, q=ECX, two stack arguments, ret 8).
    void ApplyRamp(const CVec4 *q, CVec4 *p, const CVec4 *n);
    // 0x00106F20 (this=EAX).
    void StartLoosePart();
    // 0x001253C0 (this=ESI, one stack argument, ret 4).
    void DetachAll(bool arg);
    // 0x00125CF0 (this=ESI, one stack argument, ret 4).
    bool IsTouchingHorizontalSurface(bool flag);
    // 0x00125AC0 (this=EDI).
    void ReleasePayload();
    // 0x00112170 (this=ECX, hit=AL, damage and player on the stack, ret 8): clears the towing flag on this car and its towed car, re-runs ReleasePayload.
    void ClearTowing(bool hit, CCarDamageView *damage, char *player);
    };
// 0x00125D70 (stdcall, car, flag, limit): is the car or (with flag) a wheel tilted past `limit`?
bool __stdcall IsTouchingLevelSurface(CCarView *car, bool flag, float limit);
// 0x00120AA0 (a=ECX, b=EAX): removes from each car's m_angMomentum the part along its matrix's first row (x1.5).
void DampPitch(CCarView *a, CCarView *b);
// 0x00120880 / 0x00120990 (a=ECX, b=EAX): same as DampPitch for matrix rows 1 (x2.0) and 2 (x1.5).
void DampYaw(CCarView *a, CCarView *b);
void DampRoll(CCarView *a, CCarView *b);

#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310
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
// 0x00121C00 MakeBasis (a=EAX, b=ECX, return slot=EBX): call it as MakeBasisCall (core/basis.h).
#include "core/basis.h"
// 0x0011A720 (fwd=EAX, up=ECX; out matrix on the stack; playercarrumble.cpp).
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up);
// 0x00125A50 is DetachPart (gamemodes/carparts.h).

// 0x00104840 (aicarphysics.cpp; car=EDX).
void __fastcall ClearContactState(int unused, CPlayerCar *car);
// 0x001213C0 (car=EDX).
void ResetForces(CCarView *car);
// 0x00111340 (surfaces.cpp; same shape, returns the car).
CCarView *__stdcall AddBodyPart(CCarMgr *mgr, CCarView *car, int a, int b);
// 0x00115130 (surfaces.cpp; the manager, then three stack arguments, ret 0x10).
void __stdcall DoCrashBreakerBlast(CCarMgr *mgr, CCarView *car, bool wide, bool narrow);

// 0x00120EC0 (dst=EAX, src=ECX).
void CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst);

// The gear table at car+0x1448: the float ratios from +0x08 (count at +0x84), picks the working
// value stored at +0x54.
struct CGearbox
{
    char  pad00[8];
    float m_ratio[6];                   // +0x08 (the table runs on past +0x20 for m_count entries)
    float m_final;                      // +0x20
    float m_idle;                       // +0x24 idle rpm
    float m_limit;                      // +0x28
    float m_down;                       // +0x2C down-shift rpm
    char  pad30[0x38 - 0x30];
    int m_maxRpm;                 // +0x38
    float m_torque;                     // +0x3C
    int   m_currentMaxRpm;                         // +0x40
    float m_knee1, m_knee2;             // +0x44 / +0x48 torque curve knees
    float m_boost, m_boostRange;        // +0x4C / +0x50 slipstream boost
    float m_result;                     // +0x54
    float m_shiftTime;                         // +0x58
    int   m_shifting;                         // +0x5C
    int   m_60;                         // +0x60
    char  pad64[4];
    unsigned m_randomA;                      // +0x68 low half of a 64-bit id
    unsigned m_randomB;                      // +0x6C high half
    int   m_manual;                         // +0x70 manual box
    int   m_74;                         // +0x74
    int   m_shiftUpHeld;                         // +0x78
    int   m_shiftDownHeld;                         // +0x7C
    int   m_gear;                         // +0x80
    int   m_count;                      // +0x84
    float m_88;                         // +0x88
    float m_8C;                         // +0x8C
    CCarView *m_owner;                     // +0x90 owning car
    // 0x001214A0 (this=EAX, one stack argument, ret 4): reset and count the gear ratios.
    bool Init(CCarView *owner);
    // 0x00121560 (this=ESI, boost=EDI, three stack dwords, ret 0xC; result in ST0): the drive force.
    // Must keep boost behind wheel, for the calls at 0x11F38C and 0x11F3B4.
    float Step(float pedal, float wheel, int boost, int autoBox);
    void ClearState()
    {
        m_result = 0.0f;
        m_shiftTime = 0.0f;
        m_shifting = 0;
        m_60 = 0;
        m_currentMaxRpm = m_maxRpm;
        m_randomB = 0x02B9D6F8;
        m_randomA = 0xFD462907;
        int *z = &m_74;                 // must write the four zeros through a pointer (0x1214A0)
        z[0] = 0;
        z[1] = 0;
        z[2] = 0;
        z[3] = 0;
    }
    // 0x00121B50 (this=ECX, one stack argument, ret 4; x = XMM2, y on the stack): picks the gear ratio into
    // m_result and returns the gear index it stopped at (EAX).
    int Select(float a, float b, float x, float y);
};

#endif

// A 3x3 matrix in three 16-byte rows (w lanes unused).
struct CMat3
{
    CVec4 row[3];
    CMat3() {}
    CMat3 &operator=(const CMat3 &o) { row[0] = o.row[0]; row[1] = o.row[1]; row[2] = o.row[2]; return *this; }
};
// 0x00108F90 (m=EAX): transposes in place. 0x00109040 (out=EAX, a=EDX, b on the stack, ret 4; returns out).
// Mat3Mul must keep writing to `out` and returning it, not return a matrix by value: 0x121EB0 uses one matrix for both of its
// products.
void Mat3Transpose(CMat3 *m);
CMat3 *__stdcall Mat3Mul(CMat3 *out, const CMat3 &b, const CMat3 &a);

// Inertia tensor: diagonal rows at +0x00, the world-space tensor R*I*R^T at +0x30, the body
// matrix pointer at +0xB8 (CBodyView's layout).
struct CInertiaView
{
    CMat3    m_local;                   // +0x00
    CMat3    m_world;                   // +0x30
    char     pad60[0xB8 - 0x60];
    CMat3   *m_basis;                   // +0xB8
    // 0x00121EB0 (this=EAX, a=XMM0, b=XMM1, c on the stack, ret 4).
    void Init(float a, float b, float c);
};

// One 0xC0-byte wheel record in the car at +0x820 (0x00121C90, this=EDX): all zero except the up vector
// (0,1,0) at +0x20 and -1 at +0x94.
struct CWheelRec
{
    CVec4          m_pos, m_contactPoint, m_contactNormal, m_lastPos, m_lastContactPoint;
    char           pad50[4];
    float          m_driveTorque, m_spinAngle, m_spinRate, m_lastRideHeight, m_rideHeight, m_68;
    char           pad6C[8];
    float          m_restHeight;
    int            m_skidState;
    char           pad7C[0x90 - 0x7C];
    int            m_90;
    float          m_94;
    char           pad98[8];
    unsigned char  m_A0, m_A1, m_A2, m_A3, m_A4, m_A5, m_A6, m_A7;
    char           padA8[8];
    short          m_surface;
    unsigned char  m_bump, m_onGround, m_landed;
    char           padB5[0xC0 - 0xB5];
    void Reset();
};
