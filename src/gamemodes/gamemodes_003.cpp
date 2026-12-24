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

// FUNCTION: 0x00023cf0
// Knocks the first attached part (in priority order) loose. Called with the racer in EAX.
void DetachNextPart(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    CPartLayout *layout = CarDef(car)->m_layout;
    int numParts = layout->m_numParts;

    for (int k = 0; k < 7; k++) {
        int type = s_partPriority[k];
        int part = -1;
        for (int i = 0; i < numParts; i++) {
            if (type == layout->m_partType[i]) {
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

// m3s: 42 -> 4 found, not used (below 0 only the note): in phase 1, equal-arm ternaries on both words of the PlayEffect call,
// `l ? car->m_racer->progress.snapA : car->m_racer->progress.snapA` (the same for snapB), together with the detach written as
// phase 2 has it, `if (state == PART_ATTACHED || state == PART_LOOSE) state = PART_DETACHED;` (each alone 59-68). Left then:
// the racer in EAX and snapB in ECX (game ECX, EDX). 137 forms; arms on the racer, the effects, the car, the part, the guard or
// the control test, nested arms, locals in either order all stay at 4.
// h13c: 42 holds (11 forms: effect call per arm 160, part state through a reference / switch / inline).
// m5s (21 forms, 42 holds): equal arms on snapA 41, on snapB 47, on both 59 (fewer register rows, but the state's address is formed
// before its load, 3 instructions short); on the racer, the car or the damage pointer 42-47.
// FUNCTION: 0x00023de0(NONMATCHING h10c: 42 after 15 forms of the effect call and the detach as inlines with locals; h5h: 42 holds after ~175 forms and every FlashPart / PlayEffect parameter order; the scratch
// registers run one step off from 0x23F8B to 0x240B8. Older: phase-1 detach block: game loads the state through ECX=[car+0xCC4] then `lea ecx` and stores via [ecx], ours stores [eax+ebp+0x4B2] (1 byte shorter), plus eax/ecx/edx naming at the PlayEffect set-up and the IsStructuralPart table; tried: hoisted type/count locals, state read forms, char&/char* state locals, damage local before/after the effects, do-while phase 2; esc154: a forceinline `DetachIfOn(char *p)` / `(char &s)` helper for the phase-1 store 68 (the game's phase 2 is the lea-first form, phase 1 loads [ecx+ebp+0x4B2] before its lea); the PlayEffect set-up and the d load are an EAX/ECX rename (game racer=ECX, d=ECX; ours EAX); hk3_35: pointer-walk outer loop over g_playerSlots (ps++) 44 = same, CCarEntity** walk 52, `char *p = &CarDamage(car)->...` re-evaluated after PlayEffect 68, `CRacer *racer` local 44 = same, `char *p` ptr-read form 68; the UpdateCarParts-only driver (build/agent_hk3_35/drv_upd.cpp) shows no diff rows for 0x23de0 (rows print for DetachNextPart only), so the remaining diff is unseen; suspect: the PlayEffect stand-in (this=EBX via asm xor esi/edi, the notes' "NOT yet reproduced") sets the post-call register homes (racer ECX vs EAX), and the phase-1 store form; best score 44; esc239: the decompdecomp rewrite below (index loops, re-read state tests) scores 42)
// h18c (42 holds): the car at each place of FlashPart's and PlayEffect's parameter lists, header, stand-ins and all
// callers changed together (20 builds): 42; the two words as one 64-bit id: 55; racer / words / damage / state in array
// elements (34 forms): 42 at best.
// f9a (42 holds): every row left is an EAX/ECX/EDX name from phase 1's PlayEffect set-up to the first load of
// phase 2 (game racer=ECX, snapB=EDX, snapA=EAX, then damage=ECX / state=AL; ours EAX/ECX/EDX, EAX / CL); phase 2,
// with the same calls, agrees. xmmclobber.py --gp: no callee pair differs. Tried in phase 1: snapA/snapB int locals
// in either order 42 (same code), a `char s` local for the first state test 42 (same code), the detach as one
// `||` test, a `char &` or a switch 68-72.
void UpdateCarParts()
{
    for (int slot = 0; slot < g_raceState.numRacers; slot++) {
        int count = 0;
        CCarEntity *car = g_playerSlots[slot].car;
        int numParts;
        if (CarPartsLocked(car)) {
            continue;
        }
        if (car->m_racer->progress.boost < 0.7f) {
            CarDamage(car)->m_level = 2;
        } else if (car->m_racer->progress.boost < 0.95f) {
            CarDamage(car)->m_level = 1;
        }
        CPartLayout *layout = CarDef(car)->m_layout;
        numParts = layout->m_numParts;
        for (int i = 0; i < numParts; i++) {
            char state = CarDamage(car)->m_partState[i];
            if (state != PART_GONE3 && state != PART_GONE4) {
                if (IsStructuralPart(layout->m_partType[i])) {
                    count++;
                }
            }
        }
        int kept = (int)((float) numParts * MinF(0.1f + car->m_racer->progress.boost, 1.0f));
        int excess = count - kept;
        while (excess > 0) {
            for (int k = 0; k < 7; k++) {
                CPartLayout *l = CarDef(car)->m_layout;
                int type = s_partPriority[k];
                int part = -1;
                for (int i = 0; i < (l->m_numParts); i++) {
                    if (type == l->m_partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    if (CarDamage(car)->m_partState[part] == PART_ATTACHED) {
                        if (car->m_control == 1) {
                            CarEffects(car)->FlashPart(car, part, 1.0f, 0.5f);
                        }
                        CarEffects(car)->PlayEffect(car, car->m_racer->progress.snapA, car->m_racer->progress.snapB, 1.0f, 0.5f);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED) {
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                        } else if (CarDamage(car)->m_partState[part] == PART_LOOSE) {
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                        }
                    }
                    if (PART_DETACHED == CarDamage(car)->m_partState[part]) {
                        if (IsStructuralPart(CarDef(car)->m_layout->m_partType[part])) {
                            DetachPart(car, part);
                            excess--;
                            break;
                        }
                    }
                }
            }
        }
        {
            int loose = 0;
            for (int i = 0; i < numParts; i++) {
                char state = CarDamage(car)->m_partState[i];
                if (PART_ATTACHED == state || PART_LOOSE == state) {
                    loose++;
                }
            }
            excess = loose - kept;
        }
        while (excess > 0) {
            CPartLayout *l = CarDef(car)->m_layout;
            for (int k = 0; k < 7; k++) {
                int type = s_partPriority[k];
                int part = -1;
                for (int i = 0; i < (l->m_numParts); i++) {
                    if (type == l->m_partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    char s = CarDamage(car)->m_partState[part];
                    if (s == PART_ATTACHED || s == PART_LOOSE) {
                        if (car->m_control == 1) {
                            CarEffects(car)->FlashPart(car, part, 1.0f, 0.5f);
                        }
                        CarEffects(car)->PlayEffect(car, car->m_racer->progress.snapA, car->m_racer->progress.snapB, 1.0f, 0.5f);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE) {
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                        }
                        excess--;
                        break;
                    }
                }
            }
        }
    }
}
