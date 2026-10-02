// Game-mode rule helpers: shedding car parts (config/tu_split.csv tu 35, 0x23CF0-0x241A0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/maths.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/carparts.h"

// Part types in the order they come off (0x385224; the next dword in .rdata is a float).
static const int s_partPriority[7] = { 3, 6, 0, 1, 5, 4, 2 };

// Index of the first part of the given type, or -1.
static inline int FindPart(const CPartLayout *layout, int type)
{
    for (int i = 0; i < layout->m_numParts; i++) {
        if (layout->m_partType[i] == type)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00023cf0 (NONMATCHING racer lives on the stack and the part layout in EBP, the game keeps racer in EBX and spills the layout; tried: loop forms, helper FindPart, local copies, stand-in this register)
// Knocks the first attached part (in priority order) loose. Called with the racer in EAX.
void DetachNextPart(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    CPartLayout *layout = CarDef(car)->m_layout;
    int numParts = layout->m_numParts;

    for (int k = 0; k < 7; k++) {
        int part = -1;
        for (int i = 0; i < numParts; i++) {
            if (s_partPriority[k] == layout->m_partType[i]) {
                part = i;
                break;
            }
        }
        if (part >= 0 && CarDamage(car)->m_partState[part] == PART_ATTACHED) {
            if (car->m_control == 1)
                CarEffects(car)->FlashPart(car, part, 1.0f, 0.5f);
            CarEffects(car)->PlayEffect(car, racer->progress.snapA, racer->progress.snapB, 1.0f, 0.5f);
            char &state = CarDamage(car)->m_partState[part];
            if (state == PART_ATTACHED || state == PART_LOOSE)
                state = PART_DETACHED;
            return;
        }
    }
}

// FUNCTION: 0x00023de0 (NONMATCHING only scratch-register naming (eax/ecx/edx) differs in the phase-1/2 loops and the effect-call set-up; tried: hoisted type/count locals, state read forms, stand-in this registers)
// Per frame: sheds the parts of every car as its racer's boost bar fills (the fuller the bar,
// the more parts stay intact), first loosening whole structural parts, then marking the rest.
void UpdateCarParts()
{
    for (int slot = 0; slot < g_raceState.numRacers; slot++) {
        int count = 0;
        CCarEntity *car = g_playerSlots[slot].car;
        int numParts;

        if (CarPartsLocked(car))
            continue;

        if (car->m_racer->progress.boost < 0.7f)
            CarDamage(car)->m_level = 2;
        else if (car->m_racer->progress.boost < 0.95f)
            CarDamage(car)->m_level = 1;

        CPartLayout *layout = CarDef(car)->m_layout;
        numParts = layout->m_numParts;

        // Parts still on the car that count towards the loss.
        for (int i = 0; i < numParts; i++) {
            char state = CarDamage(car)->m_partState[i];
            if (state != PART_GONE3 && state != PART_GONE4) {
                if (IsStructuralPart(layout->m_partType[i]))
                    count++;
            }
        }
        float keep = MinF(car->m_racer->progress.boost + 0.1f, 1.0f);
        int kept = (int)((float)numParts * keep);
        int excess = count - kept;

        // Phase 1: detach structural parts, in priority order.
        while (excess > 0) {
            for (int k = 0; k < 7; k++) {
                CPartLayout *l = CarDef(car)->m_layout;
                int n = l->m_numParts;
                int type = s_partPriority[k];
                int part = -1;
                for (int i = 0; i < n; i++) {
                    if (type == l->m_partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    if (CarDamage(car)->m_partState[part] == PART_ATTACHED) {
                        if (car->m_control == 1)
                            CarEffects(car)->FlashPart(car, part, 1.0f, 0.5f);
                        CarEffects(car)->PlayEffect(car, car->m_racer->progress.snapA, car->m_racer->progress.snapB, 1.0f, 0.5f);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE)
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                    }
                    if (CarDamage(car)->m_partState[part] == PART_DETACHED) {
                        if (IsStructuralPart(CarDef(car)->m_layout->m_partType[part])) {
                            DetachPart(car, part);
                            excess--;
                            break;
                        }
                    }
                }
            }
            // (the game re-tests excess after each detach, restarting the priority walk)
        }

        // Phase 2: mark intact parts as detached until only `kept` remain.
        int loose = 0;
        for (int i = 0; i < numParts; i++) {
            char state = CarDamage(car)->m_partState[i];
            if (state == PART_ATTACHED || state == PART_LOOSE)
                loose++;
        }
        excess = loose - kept;
        while (excess > 0) {
            CPartLayout *l = CarDef(car)->m_layout;
            int n = l->m_numParts;
            for (int k = 0; k < 7; k++) {
                int type = s_partPriority[k];
                int part = -1;
                for (int i = 0; i < n; i++) {
                    if (type == l->m_partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    char s = CarDamage(car)->m_partState[part];
                    if (s == PART_ATTACHED || s == PART_LOOSE) {
                        if (car->m_control == 1)
                            CarEffects(car)->FlashPart(car, part, 1.0f, 0.5f);
                        CarEffects(car)->PlayEffect(car, car->m_racer->progress.snapA, car->m_racer->progress.snapB, 1.0f, 0.5f);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE)
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                        excess--;
                        break;
                    }
                }
            }
        }
    }
}
