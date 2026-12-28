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

// Per-wheel record (0xC0 bytes, array at car+0x870 = &CWheelRec::m_radius): two bytes read by 0x125CF0.
struct CWheelFlags
{
    char          pad00[0x60];
    unsigned char m_surface;            // +0x60
    char          pad61[2];
    char          m_onGround;           // +0x63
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
    unsigned char m_payloadDropped;     // +0x1023
    signed char  *m_payload;            // +0x1024 a SCarPayload (first byte = the number of loose bodies)
};

// A SCarDefinition (physics/cardamage.h) as 0x120EC0 copies it, from a traffic car's +0x70 to a crashed car's +0x1360.
struct CCarSnapshot
{
    CVec4         m_vec[4];             // +0x00
    int           m_modelAndTilt[6];              // +0x40
    char          m_lights;                 // +0x58
    char          m_colour;                 // +0x59
    char          m_streamSection;                 // +0x5A
    char          m_visible;                 // +0x5B
    int           m_light[9];              // +0x5C
};

// The car.
struct CCarView
{
    char          pad000[0xBC];
    float         m_speed;              // +0xBC
    CVec4         m_direction;          // +0xC0 the velocity's direction
    char          padD0[0xE0 - 0xD0];
    CVec4         m_angMomentum;                 // +0xE0 (0x120AA0 removes the part along the matrix's first row)
    CVec4         m_force[5];           // +0xF0 force, torque, impulse, angular impulse, +0x130
    char          pad140[0x170 - 0x140];
    CVec4         m_contactNormal;                // +0x170
    char          pad180[0x190 - 0x180];
    unsigned char m_contactSurface;                // +0x190
    char          pad191[0x198 - 0x191];
    int           m_contactKind;                // +0x198
    char          pad19C[0x1D0 - 0x19C];
    CVec4         m_boxMax;             // +0x1D0 the car's box, in its own frame
    CVec4         m_boxMin;             // +0x1E0
    char          pad1F0[0x204 - 0x1F0];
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
    unsigned char m_collisionOff;          // +0x1353
    char          pad1354[0x13D4 - 0x1354];
    float         m_maxSpeedInBoost;    // +0x13D4
    char          pad13D8[0x13F4 - 0x13D8];
    struct CRacer *m_racer;             // +0x13F4 (game/racers.h)
    char          pad13F8[0x2424 - 0x13F8];
    CCarView     *m_towed;              // +0x2424
    char          m_isTrailer;               // +0x2428
    char          pad2429[3];
    char          m_sectionLoaded;               // +0x242C

    // 0x00120800 (virtual slot 8 of the network cars and the AI cars; this=ECX, one stack argument, ret 4).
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
    void ReleasePayloads(bool hit, CCarDamageView *damage, char *player);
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
// 0x0011A720 (fwd=EAX, up=ECX; out matrix on the stack; playercarphysics.cpp).
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up);
// 0x00125A50 is DetachPart (gamemodes/carparts.h).

// 0x00104840 (aicarphysics.cpp; car=EDX).
void __fastcall ClearContactState(int unused, CPlayerCar *car);
// 0x001213C0 (car=EDX).
void ResetForces(CCarView *car);
// 0x00111340 (entitytable.cpp; same shape, returns the car).
CCarView *__stdcall AddBodyPart(CCarMgr *mgr, CCarView *car, int a, int b);
// 0x00115130 (entitytable.cpp; the manager, then three stack arguments, ret 0x10).
void __stdcall DoCrashBreakerBlast(CCarMgr *mgr, CCarView *car, bool wide, bool narrow);

// 0x00120EC0 (dst=EAX, src=ECX).
void CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst);

#include "vehicle/gearbox.h"            // CGearbox, at car+0x1448

#endif

#include "core/mat3.h"
// 0x00108F90 (m=EAX): transposes in place. 0x00109040 (out=EAX, a=EDX, b on the stack, ret 4; returns out).
// Mat3Mul must keep writing to `out` and returning it, not return a matrix by value: 0x121EB0 uses one matrix for both of its
// products.
void Mat3Transpose(CMat3 *m);
CMat3 *__stdcall Mat3Mul(CMat3 *out, const CMat3 &b, const CMat3 &a);

#include "vehicle/carfields.h"          // CWheelRec, CInertiaView
