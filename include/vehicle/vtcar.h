// CB3CollidingBody: the moving, colliding body that every car and crashed object starts with: matrix, velocity, contact list
// and crash state (table 0x3B1108; src/vehicle/rigidbody.cpp, 0x106630-0x10A9D0).
#ifndef VEHICLE_VTCAR_H
#define VEHICLE_VTCAR_H

#include "core/defs.h"
#include "core/matrix.h"
#include "world/worldstream.h"

// What the world-mesh callback sees of a triangle: its surface type, one byte at +4 of the record at +0x60.
struct CMeshSurface { char pad00[4]; unsigned char type; };
struct CMeshItem { char pad00[0x60]; CMeshSurface *surface; };

// A surface id word: surface type in the low byte, flags in the high byte. The setter must stay a masked
// clear and an or (0x122D00, 0x11AEF0).
struct CSurfaceId
{
    unsigned short word;

    int  Type() const { return word & 0xFF; }
    void SetType(int type) { word &= 0xFF00; word |= type; }
};

// A list of up to 0x60 contact triangles at +0x200: count, matrix array, surface ids.
struct CContactList { int count; CMatrix *tris; short *ids; };

class CB3CollidingBody
{
public:
    // In the game the functions marked "slot" are virtual and the object starts with a table pointer. Here they are
    // not, because the 16-aligned members would pad that pointer to 16 bytes and shift every offset.
    void UpdateBodyPart(float dt);                         // 0x106D00 (slot 0, this=ECX, ret 4)
    bool &SkipUpdate() { return *(bool *)((char *)this + 0x4D0); }   // the next UpdateBodyPart does nothing; +0x4D0 lies in the derived object
    void ResetTarget();                                 // 0x106EF0 (slot 1, this=ECX)
    void Arm(char value, int unused);                   // 0x109E10 (slot 2, ret 8)
    void Reset();                                       // 0x109E40 (slot 3 of the loose props' table 0x3B1120, this=ECX)
    void SetFlagAndReset();                             // 0x107940 (slot 3 of the loose car parts' table 0x3B1108, this=ECX): sets +0x4D0, tail-jumps to Reset

    void CollectSurfaces();                             // 0x109D20 (this=EDI)
    void CollideLoosePart();                                 // 0x1072A0 (slot 4, this=ECX; rigidbody.cpp): per-frame update
    void BodyContactStep();                             // 0x109EA0's body (forceinline, playercarrumble.cpp): the function is CVehicleBaseView::CollideWithWorld (vehiclesim.h)

    void         *m_vtable;                             // +0x00
    char          pad04[0x70 - 4];
    CMatrix       m_invMatrix;                                 // +0x70 the inverse of the world matrix
    char          padB0[0xBC - 0xB0];
    float         m_speed;                                 // +0xBC
    CVec4         m_direction;                                 // +0xC0
    char          padD0[0xE0 - 0xD0];
    CVec4         m_angMomentum;                                 // +0xE0
    CVec4         m_impulse;                                 // +0xF0
    char          pad100[0x150 - 0x100];
    CVec4         m_carContactPoint;                                // +0x150
    CVec4         m_contactPoint;                                // +0x160 (the 0x60 bytes from here are cleared)
    CVec4         m_contactNormal;                                // +0x170
    char          pad180[0x190 - 0x180];
    short         m_contactSurface;                                // +0x190
    char          pad192[2];
    float         m_hitStrength;                                // +0x194
    int           m_contactKind;                                // +0x198
    char          pad19C[0x1CC - 0x19C];
    float         m_boundRadius;                                // +0x1CC (copied into the query position's w)
    char          pad1D0[0x200 - 0x1D0];
    CContactList *m_contacts;                           // +0x200
    CMatrix      *m_matrix;                             // +0x204 world matrix (row 3 = position)
    char          pad208[0x20E - 0x208];
    bool          m_atRest;                                // +0x20E
    char          pad20F;
    bool          m_armed;                              // +0x210
    char          pad211;
    bool          m_touching;                                // +0x212
    char          pad213[0x215 - 0x213];
    char          m_control;                            // +0x215 1 = local human player
    char          m_section;                            // +0x216 section the car is in, -1 = none
    char          m_stream;                             // +0x217 index of the world streamer used
    char          m_armValue;                           // +0x218
    char          pad219[0x260 - 0x219];
    CVec4         m_centreOffset;                                // +0x260
    char          pad270[0x2B0 - 0x270];
    int           m_ownerCar;                                // +0x2B0
    float         m_age;                                // +0x2B4
    char          pad2B8[2];
    char          m_partKind;                                // +0x2BA
    char          m_2BB;                                // +0x2BB
    char          pad2BC[0x4D0 - 0x2BC];
};
typedef char CheckSize_CVtCar[sizeof(CB3CollidingBody) == 0x4D0 ? 1 : -1];

// 0x0010A440 (m=EAX, car=EDX): sets the car's world matrix and its copy at +0x70.
void SetCarMatrix(CB3CollidingBody *car, const CMatrix *m);
// 0x00109CE0 (item and car on the stack, caller-pop): world-mesh callback.
bool CollectSurfaceCallback(CMeshItem *item, CB3CollidingBody *car);
// 0x0010A8E0 (item=ECX, car=ESI): adds the triangle to the car's contact list.
bool AddContactTri(CMeshItem *item, CB3CollidingBody *car);

// 0x001073E0 (car on the stack, ret 4).
void __stdcall CollideWheelWithWorld(CB3CollidingBody *car);

#endif
