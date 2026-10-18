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

// FUNCTION: 0x00023cf0 (NONMATCHING racer arrives in EAX on the stack in ours but is copied to EBX in the game; the game keeps the layout in a stack slot reloaded at the outer loop head and walks s_partPriority with ESI; tried: racer copy local, layout reloaded per outer iteration (72), hoisted snapA/snapB (73), pointer walk over s_partPriority (74-96), racer read after the calls (82-84), do-while outer loop (72); suspect: racer param convention (R2/R3: two racer reads after FlashPart must make it EBX); best score 70)
// Knocks the first attached part (in priority order) loose. Called with the racer in EAX.
void DetachNextPart(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    int snapA = racer->progress.snapA;
    int k = 0;

    do {
        CPartLayout *layout = CarDef(car)->m_layout;
        int numParts = layout->m_numParts;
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
            CarEffects(car)->PlayEffect(car, snapA, racer->progress.snapB, 1.0f, 0.5f);
            char &state = CarDamage(car)->m_partState[part];
            if (state == PART_ATTACHED || state == PART_LOOSE)
                state = PART_DETACHED;
            return;
        }
        k++;
    } while (k < 7);
}

// FUNCTION: 0x00023de0 (NONMATCHING phase-1 detach block: game loads the state through ECX=[car+0xCC4] then `lea ecx` and stores via [ecx], ours stores [eax+ebp+0x4B2] (1 byte shorter), plus eax/ecx/edx naming at the PlayEffect set-up and the IsStructuralPart table; tried: hoisted type/count locals, state read forms, char&/char* state locals, damage local before/after the effects, do-while phase 2; esc154: a forceinline `DetachIfOn(char *p)` / `(char &s)` helper for the phase-1 store 68 (the game's phase 2 is the lea-first form, phase 1 loads [ecx+ebp+0x4B2] before its lea); the PlayEffect set-up and the d load are an EAX/ECX rename (game racer=ECX, d=ECX; ours EAX); hk3_35: pointer-walk outer loop over g_playerSlots (ps++) 44 = same, CCarEntity** walk 52, `char *p = &CarDamage(car)->...` re-evaluated after PlayEffect 68, `CRacer *racer` local 44 = same, `char *p` ptr-read form 68; the UpdateCarParts-only driver (build/agent_hk3_35/drv_upd.cpp) shows no diff rows for 0x23de0 (rows print for DetachNextPart only), so the remaining diff is unseen; suspect: the PlayEffect stand-in (this=EBX via asm xor esi/edi, the notes' "NOT yet reproduced") sets the post-call register homes (racer ECX vs EAX), and the phase-1 store form; best score 44)
void UpdateCarParts()
{
    CPlayerSlot *ps = g_playerSlots;
    for (int slot = 0; slot < g_raceState.numRacers; slot++, ps++) {
        int count = 0;
        CCarEntity *car = ps->car;
        int numParts;

        if (CarPartsLocked(car))
            continue;

        if (car->m_racer->progress.boost < 0.7f)
            CarDamage(car)->m_level = 2;
        else if (car->m_racer->progress.boost < 0.95f)
            CarDamage(car)->m_level = 1;

        CPartLayout *layout = CarDef(car)->m_layout;
        numParts = layout->m_numParts;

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
                        CRacer *racer = car->m_racer;
                        CarEffects(car)->PlayEffect(car, racer->progress.snapA, racer->progress.snapB, 1.0f, 0.5f);
                        CCarDamage *d = CarDamage(car);
                        char s2 = d->m_partState[part];
                        char *p = &d->m_partState[part];
                        if (s2 == PART_ATTACHED || s2 == PART_LOOSE)
                            *p = PART_DETACHED;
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
        }

        int loose = 0;
        for (int i = 0; i < numParts; i++) {
            char state = CarDamage(car)->m_partState[i];
            if (state == PART_ATTACHED || state == PART_LOOSE)
                loose++;
        }
        excess = loose - kept;
        if (excess > 0) do {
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
        } while (excess > 0);
    }
}
