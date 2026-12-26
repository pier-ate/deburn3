// The world entity table at 0x0064B310 and its 0x30-byte slots (player/race cars and crash physics).
// Provisional layouts: only fields used by decompiled code are named.
#ifndef VEHICLE_ENTITYTABLE_H
#define VEHICLE_ENTITYTABLE_H

#include "core/inobject.h"
#include "core/matrix.h"

// What the collision debug drawing reads of a hull: bone/vertex data at +4/+8 (see assets/skeldebug.h's
// CSkeleton, which is the same object seen through different fields).
struct CDebugShape
{
    int           pad00;
    const CVec4  *normals;              // +0x04
    const CVec4  *verts;                // +0x08
};
struct CBodyObject { char pad00[0x1060]; CDebugShape shape; };   // the shape is embedded at +0x1060

struct CCarPartInfo { char pad00[0x0C]; signed char count; };   // +0x0C part count
struct CCarModelInfo { char pad00[0x40]; CCarPartInfo *parts; };    // +0x40
struct CCarPartState { char pad00[0x4B2]; char state[1]; };         // per-part state bytes at +0x4B2

// An entity's object (vtable at +0). Provisional layout.
struct CCarObject
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void Reset();               // slot 3 (+0x0C)
    char           pad04[0xB0 - 0x04];
    CBodyObject   *body;                // 0xB0 (crashed cars, type 3)
    char           padB4[0x208 - 0xB4];
    CDebugShape   *shape;               // 0x208
    char           pad20C[0x2B0 - 0x20C];
    CCarObject    *target;              // 0x2B0
    char           pad2B4[0xCC0 - 0x2B4];
    CCarModelInfo *model;               // 0xCC0
    CCarPartState *partState;           // 0xCC4
    char           padCC8[0x13F4 - 0xCC8];
    struct CRacer *racer;               // 0x13F4
};


struct CEntitySlot                      // 0x30 bytes
{
    char        type;                   // 0x00 0 = free?, 1, 2, 4, 6, 7 = car kinds, 3 = crashed car
    char        dirty;                  // 0x01
    char        pad02[0x04 - 0x02];
    const CMatrix *model;               // 0x04 world matrix of the object
    char        pad08[0x0C - 0x08];
    CCarObject *obj;                    // 0x0C
    float       x0, f14, z0, f1C;       // 0x10 bounding rectangle (x/z extents)
    float       x1, f24, z1, f2C;       // 0x20

    // Kinds 0, 1, 2, 4, 6 and 7 are cars.
    bool IsCar() const
    {
        return type == 2 || type == 0 || type == 1 || type == 4 || type == 6 || type == 7;
    }

    // Kinds 0, 1, 2 and 4 only (0x0010FB50, slot in EAX).
    bool IsPlainCar() const
    {
        return type == 2 || type == 0 || type == 1 || type == 4;
    }

    // 0x0010FB70 (this=EDX): the collision shape of a car (+0x208) or of a crashed car's body, or 0.
    CDebugShape *GetShape() const;
    // 0x0010FBC0 (this=ECX): row/column of the 7x7 collision table.
    int  Category() const;
    // 0x0010FC30 (this=ECX, other on the stack, ret 4): g_collideTable[Category() * 7 + other->Category()].
    bool CanCollide(const CEntitySlot *other) const;
};

extern const bool g_collideTable[7][7];  // 0x0039AE50 (src/vehicle/surfaces.cpp)
// 0x0010FC50 (self=EDI, other on the stack, ret 4): g_collideKind[other cat][self cat], with the player/opponent special case.
int __stdcall CollideKind(const CEntitySlot *other, const CEntitySlot *self);
extern const int g_collideKind[7][7];    // 0x0039AE88 (src/vehicle/surfaces.cpp)

#define g_entitySlots IN_OBJECT(g_world, 0x3c980, CEntitySlot (*)[])  // 0x0064B380 (the table's slots)

struct CEntityTable                     // 0x64B310; the slot count (0x667E80) is at +0x1CB70
{
    char        pad00[0x70];
    CEntitySlot slots[1];               // 0x70 (0x64B380)

    // Clears 'dirty'-flagged states of the car that owns racer slot 'index' (0x115FC0).
    void ResetRacerSlot(int index);     // EAX = index, table on the stack (ret 4)
    int  Count() const { return *(const int *)((const char *)this + 0x1CB70); }
    // 0x00111620 (this=ESI, car=ECX): appends a crashed car (type 3) as a new slot.
    void AddCrashedCar(struct CCrashCar *car);
    // 0x00111230 (this=EAX, racer and pool index on the stack, ret 8): binds pool object 'index' of the racer's kind to its slot.
    void InitRacerSlot(struct CRacer *racer, int index);
    // 0x00114910 (this=ECX, six stack arguments, ret 0x18; not decompiled): contact set-up between 'other' and the table.
    void Func_114910(CEntitySlot *other, int racerPoolSlot, int racerSlot, int a, int b, int c);
};

#endif
