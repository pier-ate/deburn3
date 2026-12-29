// The world entity table at 0x0064B310 and its 0x30-byte slots: every object that can be hit, that is the racers' cars,
// the traffic (driving and crashed), the props at the roadside and loose car parts.
#ifndef VEHICLE_ENTITYTABLE_H
#define VEHICLE_ENTITYTABLE_H

#include "core/inobject.h"
#include "core/matrix.h"

// The start of a CHull (vehicle/collisionhull.h): its planes and corners. Not only for the debug drawing: GetShape gives it to
// the collision test. It stays a type of its own because assets/hull.h and vehicle/collisionhull.h both define a CHull and
// debugdisplay.cpp includes the first.
struct CDebugShape
{
    int           pad00;
    const CVec4  *normals;              // +0x04
    const CVec4  *verts;                // +0x08
};
struct CBodyObject { char pad00[0x1060]; CDebugShape shape; };   // the shape is embedded at +0x1060

// Of a car's model only how many parts can come off, and of its damage only the state of each wheel and part.
struct CCarPartInfo { char pad00[0x0C]; signed char count; };   // +0x0C part count
struct CCarModelInfo { char pad00[0x40]; CCarPartInfo *parts; };    // +0x40
struct CCarPartState { char pad00[0x4AC]; char wheelState[6]; char state[1]; };     // state bytes per wheel at +0x4AC, per part at +0x4B2

// An entity's object, seen as a car. Which members exist depends on the slot's type.
struct CCarObject
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void Reset();               // slot 3 (+0x0C): StopCrashing of the cars, props and parts
    char           pad04[0xB0 - 0x04];
    CBodyObject   *body;                // 0xB0 (driving traffic cars, type 3)
    char           padB4[0x208 - 0xB4];
    CDebugShape   *shape;               // 0x208
    char           pad20C[0x2B0 - 0x20C];
    CCarObject    *ownerCar;            // 0x2B0 of a loose part: the car it came off (CLooseBodyPart::m_ownerCar)
    char           pad2B4[0xCC0 - 0x2B4];
    CCarModelInfo *model;               // 0xCC0
    CCarPartState *partState;           // 0xCC4
    char           padCC8[0x13F4 - 0xCC8];
    struct CRacer *racer;               // 0x13F4
};


// CEntitySlot::type: what the object of a slot is.
enum ESlotType
{
    SLOTTYPE_AI_CAR      = 0,
    SLOTTYPE_NETWORK_CAR = 1,
    SLOTTYPE_PLAYER_CAR  = 2,           // a local player's
    SLOTTYPE_TRAFFIC     = 3,           // a driving traffic car
    SLOTTYPE_WRECK       = 4,           // a crashed traffic car
    SLOTTYPE_PROP        = 5,           // a prop at the roadside
    SLOTTYPE_LOOSE_PROP  = 6,           // a prop knocked loose
    SLOTTYPE_PART        = 7,           // a loose car part
    SLOTTYPE_NOTHING     = 8            // waits to be removed
};

// One thing on the track that can be hit. The table (g_carMgr) has a slot for each and finds from the boxes which ones come near
// each other. A slot does not own its object: racers and the pools of wrecks, props and parts do.
struct CEntitySlot                      // 0x30 bytes
{
    char        type;                   // 0x00 ESlotType
    char        dirty;                  // 0x01 1 = remove the slot (RetireFinishedSlots)
    unsigned char index;                // 0x02 racers' cars, loose props and parts: which object of its pool it is
    char        pad03;
    const CMatrix *model;               // 0x04 world matrix of the object
    const CVec4 *box;                   // 0x08 the object's box: maximum, then minimum
    CCarObject *obj;                   // 0x0C
    float       minX, minY, minZ, f1C;       // 0x10 bounding box in the world: minimum corner (minY = y)
    float       maxX, maxY, maxZ, f2C;       // 0x20 maximum corner (maxY = y)

    // Whether the object is a CB3CollidingBody (vehicle/carfields.h): any car with physics, but also a loose prop (6) and a
    // loose car part (7).
    bool IsBody() const
    {
        return type == SLOTTYPE_PLAYER_CAR || type == SLOTTYPE_AI_CAR || type == SLOTTYPE_NETWORK_CAR || type == SLOTTYPE_WRECK
            || type == SLOTTYPE_LOOSE_PROP || type == SLOTTYPE_PART;
    }

    // Whether it is a real car with physics: a racer's or a crashed traffic car (0x0010FB50, slot in EAX).
    bool IsCar() const
    {
        return type == SLOTTYPE_PLAYER_CAR || type == SLOTTYPE_AI_CAR || type == SLOTTYPE_NETWORK_CAR || type == SLOTTYPE_WRECK;
    }

    // 0x0010FB70 (this=EDX): the collision hull of a body with physics (+0x208) or of a driving traffic car's model, or 0.
    CDebugShape *GetShape() const;
    // 0x0010FBC0 (this=ECX): row/column of the 7x7 collision table.
    int  Category() const;
    // 0x0010FC30 (this=ECX, other on the stack, ret 4): g_collideTable[Category() * 7 + other->Category()].
    bool CanCollide(const CEntitySlot *other) const;
};

extern const bool g_collideTable[7][7];  // 0x0039AE50 (src/vehicle/entitytable.cpp)
// 0x0010FC50 (self=EDI, other on the stack, ret 4): how the contact moves `other`, from g_collideKind (2 = not at all).
int __stdcall CollideKind(const CEntitySlot *other, const CEntitySlot *self);
extern const int g_collideKind[7][7];    // 0x0039AE88 (src/vehicle/entitytable.cpp)

#define g_entitySlots IN_OBJECT(g_world, 0x3c980, CEntitySlot (*)[])  // 0x0064B380 (the table's slots)

struct CEntityTable                     // 0x64B310; the slot count (0x667E80) is at +0x1CB70
{
    char        pad00[0x70];
    CEntitySlot slots[1];               // 0x70 (0x64B380)
    char        padSlots[0x1CB70 - 0x70 - sizeof(CEntitySlot)];
    int         slotCount;              // 0x1CB70

    // Removes the loose parts of the car in slot 'index' from the world (0x115FC0, vehicle/debugdisplay.cpp).
    void ResetRacerSlot(int index);     // EAX = index, table on the stack (ret 4)
    int  Count() const { return slotCount; }
    // 0x00111620 (this=ESI, car=ECX): gives a driving traffic car a slot (type 3).
    void AddTrafficCar(struct CB3TrafficVehicle *car);
    // 0x00111230 (this=EAX, racer and pool index on the stack, ret 8): binds pool object 'index' of the racer's kind to its slot.
    void InitRacerSlot(struct CRacer *racer, int index);
    // 0x00114910 (this=ECX, six stack arguments, ret 0x18): turns the traffic car of slot 'other' into a crashed one.
    // ownerSlot: the race slot of the player whose wreck it counts as; crashSlot: that of the racer whose crash it is part of.
    void CrashTrafficBody(CEntitySlot *other, int ownerSlot, int crashSlot, int counted, int withTruck, int withTrailer);
};

#endif
