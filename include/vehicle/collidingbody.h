// CB3CollidingBody: the moving, colliding body that every car and crashed object starts with: matrix, velocity, contact list
// and crash state (src/vehicle/rigidbody.cpp and collidingbody.cpp, 0x106630-0x10A9D0).
#ifndef VEHICLE_COLLIDINGBODY_H
#define VEHICLE_COLLIDINGBODY_H

#include "core/defs.h"
#include "core/matrix.h"
#include "world/worldstream.h"
#include "vehicle/carfields.h"

struct CMeshSurface { char pad00[4]; unsigned char type; };
// What the world-mesh callback sees of a triangle: its surface type, one byte at +4 of the record at +0x60.
struct CMeshItem { char pad00[0x60]; CMeshSurface *surface; };

// A surface id word: surface type (ESurfaceType, vehicle/surfacetypes.h) in the low byte, flags in the high byte. The setter must
// stay a masked clear and an or (0x122D00, 0x11AEF0).
struct CSurfaceId
{
    unsigned short word;

    int  Type() const { return word & 0xFF; }
    void SetType(int type) { word &= 0xFF00; word |= type; }
};

// A list of up to 0x60 contact triangles at +0x200: count, matrix array, surface ids.
struct CContactList { int count; CMatrix *tris; short *ids; };

// The members are CRigidBodyFields' (vehicle/carfields.h). Cars (CVehicle, CPlayerCar, CPoolCar ..) start with the same
// members but are declared on their own; the props and parts of vehicle/looseobjects.h are derived from this class.
class CB3CollidingBody : public CRigidBodyFields<CCarVtbl>
{
public:
    // In the game the functions marked "slot" are virtual and the object starts with a table pointer. Here they are
    // not, because the 16-aligned members would pad that pointer to 16 bytes and shift every offset. To call the one of an
    // object's own table, cast it to CBodySlots below.
    void UpdateBodyPart(float dt);                         // 0x106D00 (slot 0 of the loose car parts, this=ECX, ret 4)
    void FreePart();                                 // 0x106EF0 (slot 1 of the loose car parts, this=ECX)
    void Arm(char value, int unused);                   // 0x109E10 (slot 2, ret 8)
    void Reset();                                       // 0x109E40 (slot 3 of the loose props' table 0x3B1120, this=ECX)
    void ResetAndSkipStep();                             // 0x107940 (slot 3 of the loose car parts' table 0x3B1108, this=ECX): sets +0x4D0, tail-jumps to Reset

    void CollectSurfaces();                             // 0x109D20 (this=EDI)
    void CollideLoosePart();                                 // 0x1072A0 (slot 4 of the loose car parts, this=ECX; rigidbody.cpp): per-frame update
    void BodyContactStep();                             // 0x109EA0's body (forceinline, playercarphysics.cpp): the function is CVehicleBaseView::CollideWithWorld (vehiclesim.h)
};
typedef char CheckSize_CVtCar[sizeof(CB3CollidingBody) == 0x220 ? 1 : -1];

// The virtual functions that every body has, for a call through the object's own table (the tables: vehicle/cartables.h).
struct CBodySlots
{
    virtual void Update(float dt);                      // slot 0
    virtual void Release();                             // slot 1 forgets the car, prop or tuning record it belongs to
    virtual void StartCrashing(int racerIndex, int unused);     // slot 2 CB3CollidingBody::Arm or what replaces it
    virtual void StopCrashing();                        // slot 3
    virtual void CollideWithWorld();                    // slot 4 before the bodies' contacts with each other
};
// A cast at each use and no helper function: 0x110AF0 changes with one.

// 0x0010A440 (m=EAX, car=EDX): sets the body's world matrix and its inverse, m_invMatrix.
void SetCarMatrix(CB3CollidingBody *car, const CMatrix *m);
// 0x00109CE0 (item and car on the stack, caller-pop): world-mesh callback.
bool CollectSurfaceCallback(CMeshItem *item, CB3CollidingBody *car);
// 0x0010A8E0 (item=ECX, car=ESI): adds the triangle to the car's contact list.
bool AddContactTri(CMeshItem *item, CB3CollidingBody *car);

// 0x001073E0 (car on the stack, ret 4).
void __stdcall CollideWheelWithWorld(CB3CollidingBody *car);

// 0x00109270 (rigidbody.cpp, ret 4): puts a body in its start state: no speed, no forces, no contacts, mass 1. Returns true.
bool __stdcall PrepareCollidingBody(CB3CollidingBody *body);
// 0x00106720 (rigidbody.cpp, body=EAX, n=ECX, the rest on the stack, ret 0x10): the impulse at a contact point (normal n,
// closing velocity vel, restitution e): the vector goes to `out`, its size is returned,
// negative (with the same vector) when the two are moving apart.
float __stdcall ContactImpulse(CB3CollidingBody *body, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);

#endif
