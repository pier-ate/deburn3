// Detachable car parts as the game modes see them (placeholder names; gamemodes_003, 0x23CF0).
//
// A car entity (include/vehicle/carentity.h) holds, at +0xCC0, its vehicle definition, whose +0x40
// is the part layout (a part count and one type id per part), and at +0xCC4 its damage state (one
// state byte per part, and an effects object at +0x300). Only the fields the game modes read are
// named. These are views over fixed offsets: CCarEntity itself isn't extended here.
#ifndef GAMEMODES_CARPARTS_H
#define GAMEMODES_CARPARTS_H

#include "vehicle/carentity.h"

enum EPartState { PART_ATTACHED = 0, PART_LOOSE = 1, PART_DETACHED = 2, PART_GONE3 = 3, PART_GONE4 = 4 };

// Vehicle definition's part layout (CCarDef +0x40).
struct CPartLayout
{
    char m_pad00[0x0C];
    char m_numParts;                    // +0x0C
    char m_pad0D[0xAC4 - 0x0D];
    int  m_partType[1];                 // +0xAC4 one type id per part (0..6)
};

struct CCarDef
{
    char         m_pad00[0x40];
    CPartLayout *m_layout;              // +0x40
};

struct CCarDamage;
// Effects object embedded in the damage state at +0x300; both calls take the car in EAX.
struct CPartEffects
{
    char m_pad00[0x10];
    void *m_a;                          // +0x10
    void *m_b;                          // +0x14
    void *m_c;                          // +0x18
    void *m_car;                        // +0x1C
    // 0x12B280 (this=ESI, car=EAX, ret 0xC): flash a part.
    void FlashPart(CCarEntity *car, int part, float intensity, float duration);
    // 0x12AD60 (this=EBX, car=EAX, ret 0x10): fire the part effect for the racer's snapshot id. One 64-bit id, not two
    // ints: that is what gives its caller 0x23DE0 the game's registers (m5b).
    void PlayEffect(CCarEntity *car, CgsID id, float intensity, float duration);
    // 0x12FEE0 (physics_002; this=EAX, ret 8): bind the effects to a definition and damage state (p3_trf).
    void Func_12FEE0(CCarDef *def, CCarDamage *damage);
};

struct CCarDamage
{
    char m_pad00[0x300];
    char m_effects[0x4B2 - 0x300];      // CPartEffects at +0x300 (size not known)
    char m_partState[0x1014 - 0x4B2];   // +0x4B2 one state byte per part
    char m_level;                       // +0x1014 0 = healthy, 1 = worn (boost < 0.95), 2 = worst (< 0.7)
};

// Part types the game modes shed in reverse priority; a "structural" part is one whose type is not
// 0, 1, 3, 5 or 6 (the switch in 0x23DE0).
inline bool IsStructuralPart(int type)
{
    switch (type) {
    case 0: case 1: case 3: case 5: case 6:
        return false;
    default:
        return true;
    }
}

// 0x00125A50 (traffic TU; part index in ESI, car on the stack, ret 4): tear a detached part off.
void __stdcall DetachPart(CCarEntity *car, int part);

inline bool CarPartsLocked(CCarEntity *car) { return *((char *)car + 0x210) != 0; }   // +0x210
inline CCarDef    *CarDef(CCarEntity *car)    { return *(CCarDef **)((char *)car + 0xCC0); }
inline CCarDamage *CarDamage(CCarEntity *car) { return *(CCarDamage **)((char *)car + 0xCC4); }
inline CPartEffects *CarEffects(CCarEntity *car) { return (CPartEffects *)((char *)CarDamage(car) + 0x300); }

#endif
