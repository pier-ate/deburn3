// The rigid bodies that are not cars: a prop at the roadside that was knocked loose (CCrashObj, src/vehicle/propphysics.cpp)
// and a part that came off a car (CLooseBodyPart, src/vehicle/rigidbody.cpp). The entity bank (src/vehicle/entitytable.cpp)
// holds 32 of the first and 64 of the second.
#ifndef VEHICLE_LOOSEOBJECTS_H
#define VEHICLE_LOOSEOBJECTS_H

#include "vehicle/collidingbody.h"

struct CCarEntity;                      // vehicle/carentity.h

// The hull of a box: the head of a CHull (vehicle/collisionhull.h) and behind it the arrays that it points to.
struct CBoxHull
{
    char *m_tris;                       // +0x00 = m_triStore
    char *m_planes;                     // +0x04 = m_planeStore
    char *m_verts;                      // +0x08 = m_vertStore
    char *m_edges;                      // +0x0C = m_edgeStore
    char *m_weights;                         // +0x10 = m_weightStore, no reader found
    char  m_counts[8];                  // +0x14
    char  m_triStore[0x40 - 0x1C];      // +0x1C
    char  m_planeStore[0x100 - 0x40];   // +0x40
    char  m_vertStore[0x180 - 0x100];   // +0x100
    char  m_edgeStore[0x1A4 - 0x180];   // +0x180
    char  m_weightStore[0x210 - 0x1A4];     // +0x1A4
};
typedef char CheckSize_CBoxHull[sizeof(CBoxHull) == 0x210 ? 1 : -1];

// What a loose part was on its car: which list of the car m_partIndex counts in.
enum ELoosePartKind
{
    LOOSEPART_WHEEL = 0,
    LOOSEPART_BODY = 1,                 // a door, the bonnet, a bumper ..
    LOOSEPART_PAYLOAD = 2,              // a piece of a truck's load
    LOOSEPART_NONE = 3                  // the object is free
};

// A part that came off a car (0x4E0 bytes, table 0x3B1108, m_driverKind 7).
struct CLooseBodyPart : public CB3CollidingBody
{
    CMatrix       m_partMatrix;         // +0x220 the matrix of a piece of load; the others keep theirs in the car's SCarDamage
    CVec4         m_centreOffset;       // +0x260 from the part's own origin to the middle of its box
    char          m_scrapeEmitter[0x20];    // +0x270 only cleared, no reader found
    char          m_trailScrape[0x20];  // +0x290 the sparks it scrapes off the road (CScrapeEmitter, render/scrapes.h)
    CCarEntity   *m_ownerCar;           // +0x2B0 the car it came off
    float         m_age;                // +0x2B4 seconds since it came off
    short         m_partIndex;          // +0x2B8 which one of its kind
    unsigned char m_partKind;           // +0x2BA ELoosePartKind
    unsigned char m_trailCarry;         // +0x2BB of the smoke it trails: the fraction of a puff carried to the next frame
    char          pad2BC[4];
    CBoxHull      m_hullStorage;        // +0x2C0 its own hull; m_hull points here
    bool          m_skipNextStep;       // +0x4D0 the next UpdateBodyPart does nothing
    char          pad4D1[0x4E0 - 0x4D1];
};
typedef char CheckSize_CLooseBodyPart[sizeof(CLooseBodyPart) == 0x4E0 ? 1 : -1];
typedef char CheckOff_CLooseBodyPart[offsetof(CLooseBodyPart, m_ownerCar) == 0x2B0 && offsetof(CLooseBodyPart, m_partKind) == 0x2BA
                                     && offsetof(CLooseBodyPart, m_hullStorage) == 0x2C0 && offsetof(CLooseBodyPart, m_skipNextStep) == 0x4D0 ? 1 : -1];
// 0x001068A0 (part=ESI): the state of a free object of the bank.
void ConstructBodyPart(CLooseBodyPart *part);
struct CCarObject;                      // vehicle/entitytable.h
// 0x001069C0 (part=EAX, car=ECX, obj=ESI, kind on the stack, ret 4): makes obj the part number `part` of `kind` of the car.
// Returns true.
bool __stdcall BindMgrObj(CCarObject *car, int part, char kind, CLooseBodyPart *obj);

// A contact list like CContactStore (vehicle/contactstore.h) with room for 12 triangles of 64 bytes (CMatrix); m_tris says the
// same 0x300 bytes in another way.
struct CPropContacts
{
    int   m_count;                       // +0x00 number of contacts (-1 = not gathered)
    char *m_triList;                    // +0x04 = m_tris
    char *m_idList;                     // +0x08 = m_ids
    char  pad0c[4];
    char  m_tris[8][0x60];              // +0x10
    char  m_ids[0x20];                  // +0x310
};
typedef char CheckSize_CPropContacts[sizeof(CPropContacts) == 0x330 ? 1 : -1];

// A prop knocked loose (0x780 bytes, table 0x3B1120, m_driverKind 6). DynamisePropBody uses the first 16 of the bank's 32.
struct CCrashObj : public CB3CollidingBody
{
    unsigned     *m_prop;               // +0x220 its record in SLoosePropTable (vehicle/entitycontacts.h), an SCrashProp; 0 = the object is free
    float         m_endTime;            // +0x224 world time at which it may be taken for another prop, -1 = none; the earliest is taken first
    char          pad228[0x230 - 0x228];
    CPropContacts m_contactBuffer;      // +0x230 the triangles near it; m_contacts points here at first (see CollidePropWithWorld)
    CVec4         m_anchor;             // +0x560 where they were gathered, w = the radius
    CBoxHull      m_hullStorage;        // +0x570 its own hull; m_hull points here

    // The type of the prop, byte 2 of its record: an index into g_propKinds (audio/trackaudio.h).
    unsigned char PropType() const { return ((const unsigned char *)m_prop)[2]; }
    // 0x0011A020 (this=EAX, model=EDI, vec=EBX, prop on the stack, ret 4).
    bool Init(const CMatrix *model, const float *vec, unsigned *prop);   // returns true
};
typedef char CheckSize_CCrashObj[sizeof(CCrashObj) == 0x780 ? 1 : -1];
typedef char CheckOff_CCrashObj[offsetof(CCrashObj, m_prop) == 0x220 && offsetof(CCrashObj, m_contactBuffer) == 0x230
                                && offsetof(CCrashObj, m_anchor) == 0x560 && offsetof(CCrashObj, m_hullStorage) == 0x570 ? 1 : -1];
// 0x00119F40 (prop=ESI): the state of a free object of the bank.
void ConstructProp(CCrashObj *prop);

// Any CB3CollidingBody as the contact sounds and effects see it (audio/trackaudio.cpp, fx/effectsmanager.cpp). It adds no data;
// the name is part of FxSlidingCar's symbol. Which of the two it is says the type of its entity slot (6 a prop, 7 a part). A car
// that touches the world goes under this name too.
struct CB3EffectsManager;               // fx/effectsmanager.h
struct CCollidingBody : public CB3CollidingBody
{
    const CCrashObj      *Prop() const { return (const CCrashObj *)(const CB3CollidingBody *)this; }
    const CLooseBodyPart *Part() const { return (const CLooseBodyPart *)(const CB3CollidingBody *)this; }

    // src/fx/effectsmanager.cpp
    void HitSound(CB3EffectsManager *fx, int type);         // 0x186BB0 (this=EDI, type=ESI, fx on the stack, ret 4)
    void SpawnBodyScrapeSparks(int arg, const void *tbl);   // 0x187E40 (this=EAX, ret 8)
};

#endif
