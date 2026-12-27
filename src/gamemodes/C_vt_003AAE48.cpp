// The parts a car loses in a crash (from 0x23BB0; row 35 of config/xcu/header_profiles.csv). The save-flow owner's Init and
// the game's status table, which the file is named after, are in gamemodes_r034.cpp since dp1. Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/defs.h"
#include "core/maths.h"

// The file's own constants, in the game's order (row 35 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/startvalue.h"
const float krLightDamageBoost = 0.95f;
const float krHeavyDamageBoost = 0.7f;
const float krPartEffectTime   = 0.5f;
const int kiPartPriority[7] = { 3, 6, 0, 1, 5, 4, 2 };              // part types in the order they come off
const float krTimerBStart      = 10.0f;
const float krTimerCStart      = 4.0f;
const float krTimerCRestart    = 4.0f;

const float krCrashCost[9] = { StartValue(0.04f), StartValue(0.04f), StartValue(0.0f), StartValue(0.0f), StartValue(0.0f), StartValue(0.0f), StartValue(0.025f), StartValue(0.15f), StartValue(0.15f) }; // 0x004D58D0 0.04 0.04 0 0 0 0 0.025 0.15 0.15 boost drained per reason

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants35(float r) { return r * krTimerBStart + r * krTimerCStart + r * krTimerCRestart; }


// class C_vt_003AAE28: gamemodes/saveflow.h
#include "gamemodes/saveflow.h"

// The derived status table (0x3F9CC0): gamemodes/statustable_aae48.h.
#include "gamemodes/statustable_aae48.h"
#include "core/inobject.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/task.h"
#include "core/rdataconst.h"
#include "game/racers.h"
#include "gamemodes/carparts.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"              // g_profile
#include "profile/calculateddata.h"

// FUNCTION: 0x00023bb0 ?MinF@@
// Out-of-line copy of the core/maths.h inline, called (cdecl) from the AI at 0x16CCDC/0x16D07C.
HEADER_INLINE(float MinF(float a, float b))

// ---- gamemodes_002.cpp before the merge (tools/filemerge.py) ----
struct CFrontEndRequest;

extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern class CMenuFlow g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner, vtable 0x3AC188)
void __stdcall Func_61FC0(const void *request);                   // 0x00061FC0 (frontend/loadscreen.cpp)

static const CgsID kFrontEndReturnState = 0x94413EA3518C496Cui64;

// FUNCTION: 0x00023bd0
// Called from a mode's update (0x267FF) once its end timer has run out.
// The game pushes &g_frontEndFlow (SetState keeps `this` and the id on the stack, ret 0xC) and
// Func_61FC0 pops its own argument (__stdcall).
void ReturnToFrontEnd()
{
    if (!g_noFrontEndReturn) {
        g_game.current->owner->Slot7();
        Func_61FC0(&g_frontEndRequest);
        g_frontEndFlow.SetState(kFrontEndReturnState, 0);
    }
}

// FUNCTION: 0x00023c10
// ICF keeps this copy for every `return false` virtual in the game (211 vtable slots).
bool CB3GameMode::Slot63()
{
    return false;
}

// FUNCTION: 0x00023c20
void CB3GameMode::DrainBoost(CRacer *racer, int unused, int reason)
{
    bool nearlyEmpty = racer->progress.boost < g_k3A69C4;
    float amount;

    switch (reason) {
    case BOOSTDRAIN_0:
    case BOOSTDRAIN_1:
    case BOOSTDRAIN_2:
    case BOOSTDRAIN_3:
    case BOOSTDRAIN_7:
    case BOOSTDRAIN_8:
        amount = krCrashCost[reason];
        break;
    case BOOSTDRAIN_4:
    case BOOSTDRAIN_5:
    case BOOSTDRAIN_6:
        amount = krCrashCost[reason] * g_frameTime;
        break;
    default:
        amount = 0.0f;
        break;
    }

    if (reason == BOOSTDRAIN_7 || reason == BOOSTDRAIN_8) {
        if (nearlyEmpty)
            amount = racer->progress.boost;
        else if (amount >= racer->progress.boost)
            amount = racer->progress.boost - g_k3A7ED8;
    }

    racer->progress.boost -= amount;
    if (racer->progress.boost < 0.0f)
        racer->progress.boost = 0.0f;
}

// ---- gamemodes_003.cpp before the merge (tools/filemerge.py) ----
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
        int type = kiPartPriority[k];
        int part = -1;
        for (int i = 0; i < numParts; i++) {
            if (type == layout->m_partType[i]) {
                part = i;
                break;
            }
        }
        if (part >= 0 && CarDamage(car)->m_partState[part] == PART_ATTACHED) {
            if (car->m_control == 1)
                CarEffects(car)->FlashPart(car, part, 1.0f, krPartEffectTime);
            CarEffects(car)->PlayEffect(car, *(const CgsID *)&racer->progress.snapA, 1.0f, krPartEffectTime);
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
// FUNCTION: 0x00023de0 (MATCH m5b 42 -> 0: PlayEffect takes one CgsID, and phase 1's detach is one `||` test. History: h10c: 42 after 15 forms of the effect call and the detach as inlines with locals; h5h: 42 holds after ~175 forms and every FlashPart / PlayEffect parameter order; the scratch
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
        if (car->m_racer->progress.boost < krHeavyDamageBoost) {
            CarDamage(car)->m_level = 2;
        } else if (car->m_racer->progress.boost < krLightDamageBoost) {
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
                int type = kiPartPriority[k];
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
                            CarEffects(car)->FlashPart(car, part, 1.0f, krPartEffectTime);
                        }
                        CarEffects(car)->PlayEffect(car, *(const CgsID *)&car->m_racer->progress.snapA, 1.0f, krPartEffectTime);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE) {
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
                int type = kiPartPriority[k];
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
                            CarEffects(car)->FlashPart(car, part, 1.0f, krPartEffectTime);
                        }
                        CarEffects(car)->PlayEffect(car, *(const CgsID *)&car->m_racer->progress.snapA, 1.0f, krPartEffectTime);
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

// ---- gamemodes_004.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x000241a0
// Racer in EDX; the slot-3 call is a tail jump.
void RefillBoost(CRacer *racer)
{
    CRacerSlotObject *object = g_racerSlots[racer->progress.slot].m_object;
    racer->progress.boost = 1.0f;
    object->OnBoostRefilled();
}

// FUNCTION: 0x000241d0
// Slot 57 of most modes. `this` and `unused` are dropped by LTCG (ret 0xC).
void CB3GameMode::GetQueryValue(int unused, const CModeQuery *query, int *out)
{
    *out = query->m_value;
}

// ---- gamemodes_005.cpp before the merge (tools/filemerge.py) ----
// Game-mode rule objects inside g_game whose races don't count towards the goals.
#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC (g_game+0x2DC5C)

// FUNCTION: 0x000241e0
void CB3GameMode::ResetForRace()
{
    for (int i = 0; i < g_raceState.numLocal; i++) {
        m_timerA[i] = 0.0f;
        m_timerB[i] = 10.0f;     // the game loads 0x3A7F34 (g_k3A7F34); referencing it breaks the harness match (p576)
        m_timerC[i] = 4.0f;
    }
    if (g_profile)
        g_raceStats.Reset(g_calculatedData.m_targetMet);
}

// FUNCTION: 0x000242d0
int CB3GameMode::Slot60(int value)
{
    return value;
}

// FUNCTION: 0x000242e0
// (f8b: 25 -> MATCH with the function pinned in the driver, no source change; see the note under this one.
// History: esc599: racer read through `CRacer *const *pr = &racer`, `CRacer *&`, `CRacer *const &` (to make it a non-enregistered param whose loads CSE late): all 25; permuter 600 s 25; push ebp/load of racer at entry instead of just before first use - lazy save; tried: early-return mode checks, forceinline helper for the racer block, progress pointer local, racer early returns, virtual caller using racer after the call; suspect: shrink-wrapping of a stack param's EBP home, see rules esc23 Lazy saves; best score 25; f7b: all 25: racer tests in a nested if, the mode test / the goal loop / the message stores as `static __forceinline` helpers, `if (set) {..}`, `CRacer *const racer`, a `shown` copy for the message, a second call site in the driver; our code is the game's except that `push ebp; mov ebp,[racer]` sits at entry, not in the block after the mode tests)
// f8b lab (build/agent_f8b/gm, 11 builds): the entry `push ebp; mov ebp,[racer]` stays when any one part is
// removed (the `!set` return, Slot44, Record, three of the mode tests, one racer test, the loop, the flag local).
// Without the two message stores racer becomes an ESI register parameter (ret 4): unpinned, racer is a
// register-candidate parameter that LTCG leaves on the stack, and such a parameter is loaded into its register in
// the entry block. With the convention fixed (PIN_METHOD in harness/gamemodes/gamemodes_005.drv.cpp) the load and
// the EBP save sink to the block that dominates racer's uses, as in the game. The game's 0x242E0 is in no vtable
// and both callers (the slot-23 overrides 0x278B0 / 0x29DF0; the base slot holds NopArg 0x249B0) push both
// arguments. Why the game keeps the convention fixed is open, so the whole-program link may still differ
// (follow-up in docs/research/batches/f8b.md).
void CB3GameMode::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    const CGoalSet *set = reinterpret_cast<const CGoalSet *>(g_profile);
    if (!set)
        return;
    g_raceStats.Record(event, Slot44());
    CB3GameMode *mode = g_game.current->mode;
    if (g_game.current != &g_special && mode != &g_teamRules2 && mode != &g_modeNoGoalsB &&
        mode != &g_teamRules3 && racer->progress.kind == 0 && racer->progress.playerIndex == 0) {
        bool any = false;
        for (int i = 0; i < kNumGoals; i++) {
            if (!g_raceStats.goalMet[i] && IsGoalMet(set, i)) {
                g_raceStats.goalMet[i] = true;
                any = true;
            }
        }
        if (any) {
            racer->progress.message = 0x91;
            racer->progress.messageTime = 1.0f;
        }
    }
}

#ifdef B3_WHOLE_PROGRAM
// Link-only (g17; the form of g9's LinkOnly_MusicStreamUpdate / g11's LinkOnly_FxMemberPins): this function is NOT
// in the image; nothing references it and /OPT:REF drops it. RecordGoals 0x242E0 keeps its DECLARED convention
// in the game (this=ECX, event and racer pushed, ret 8) and, with it, the `push ebp; mov ebp,[racer]` sunk to the
// block that uses racer. No image function explains that: both callers (0x278B0, 0x29DF0) are direct calls that
// push both arguments, 0x242E0 is in no vtable and a raw dword scan of the image finds no pointer to it (g4), and
// f8b's 11 builds show that an unpinned RecordGoals loads racer in the entry block whatever the body looks like,
// while a function whose address is taken (R1) gets the game's code with no source change. So the original
// took its address somewhere the linker removed (a virtual slot of a class that is never constructed is the
// likely form). Whole-program link only: the harness driver pins it with PIN_METHOD.
void LinkOnly_RecordGoalsPin(void (CB3GameMode::**record)(const CRaceEvent *, CRacer *))
{
    *record = &CB3GameMode::RecordGoals;
}
#endif

