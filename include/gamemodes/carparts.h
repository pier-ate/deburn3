// Detachable car parts as the game modes use them: parts that come off the player's car (gamemodes/gamemode.cpp, 0x23CF0).
//
// A car entity (include/vehicle/carentity.h) holds, at +0xCC0, its vehicle definition (SCarDefinition), whose +0x40
// is the part model (a part count and one type id per part), and at +0xCC4 its damage state (SCarDamage: one
// state byte per part, and the damage solver SCarPartFx at +0x300). All are in physics/cardamage.h.
#ifndef GAMEMODES_CARPARTS_H
#define GAMEMODES_CARPARTS_H

#include "vehicle/carentity.h"
#include "physics/cardamage.h"

// SCarDamage::partState, and wheelState too. PART_FLYING: it has come off and is an object of its own (DetachPart 0x125A50);
// PART_GONE: that object has been taken away.
enum EPartState { PART_ATTACHED = 0, PART_LOOSE = 1, PART_DETACHED = 2, PART_FLYING = 3, PART_GONE = 4 };

// The "structural" parts are the front bumper and the bonnet: the only ones that a damaged car loses for good in Road Rage
// (UpdateCarDamage 0x23DE0). All other parts are only knocked off their hinges there.
inline bool IsStructuralPart(int type)
{
    switch (type) {
    case PARTTYPE_DOOR_PLUS_X: case PARTTYPE_DOOR_MINUS_X: case PARTTYPE_REAR_3: case PARTTYPE_BOOT: case PARTTYPE_REAR_6:
        return false;
    default:
        return true;
    }
}

// 0x00125A50 (part index in ESI, car on the stack, ret 4): tear a detached part off.
void __stdcall DetachPart(CCarEntity *car, int part);

// A crashed car: the crash itself takes its parts off, so the game modes leave them alone.
inline bool CarPartsLocked(CCarEntity *car) { return car->m_crashed != 0; }
inline SCarDefinition *CarDef(CCarEntity *car) { return car->m_def; }
inline SCarDamage     *CarDamage(CCarEntity *car) { return car->m_damage; }
inline SCarPartFx     *CarEffects(CCarEntity *car) { return &CarDamage(car)->fx; }

#endif
