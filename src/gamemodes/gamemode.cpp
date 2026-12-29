// The base class of the game modes (CB3StageLogic): how much damage each kind of hit does, the parts a damaged car loses, and
// the goals of an event.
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
#include "game/memorymanager.h"
#include "game/memoryblock.h"
#include "core/defs.h"
#include "core/maths.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
#include "core/startvalue.h"
const float krLightDamageBoost = 0.95f;     // no boost: with less carHealth than this a car looks lightly damaged,
const float krHeavyDamageBoost = 0.7f;      // and with less than this heavily
const float krPartEffectTime   = 0.5f;
const int kiPartPriority[7] = { 3, 6, 0, 1, 5, 4, 2 };              // part types in the order they come off
const float krTimerBStart      = 10.0f;
const float krTimerCStart      = 4.0f;
const float krTimerCRestart    = 4.0f;

const float krCrashCost[9] = { StartValue(0.04f), StartValue(0.04f), StartValue(0.0f), StartValue(0.0f), StartValue(0.0f), StartValue(0.0f), StartValue(0.025f), StartValue(0.15f), StartValue(0.15f) }; // 0x004D58D0 damage per reason (EDamageType)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// OnWorldPrepared has 10.0f and 4.0f as numbers, which must stay: a name would change the order of its instructions.
inline float UnplacedConstants35(float r) { return r * krTimerBStart + r * krTimerCStart + r * krTimerCRestart; }


// class CB3MemCardMasterFSM: gamemodes/saveflow.h
#include "gamemodes/saveflow.h"

// The derived status table (0x3F9CC0): gamemodes/memorymanagerxbox.h.
#include "gamemodes/memorymanagerxbox.h"
#include "core/inobject.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/challenge.h"
#include "core/rdataconst.h"
#include "game/racers.h"
#include "gamemodes/carparts.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"              // g_profile
#include "profile/calculateddata.h"

// FUNCTION: 0x00023bb0 ?MinF@@
// Out-of-line copy of the core/maths.h inline, called from the AI at 0x16CCDC/0x16D07C.
HEADER_INLINE(float MinF(float a, float b))

struct CFrontEndRequest;

extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern class CB3MenuFlowFSM g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner, vtable 0x3AC188)
void __stdcall OnRaceFinished(const void *request);                   // 0x00061FC0 (frontend/raceresults.cpp)

static const CgsID kFrontEndReturnState = 0x94413EA3518C496Cui64;    // the number of kMenuStateEventFinished (frontend/menustates.h)

// FUNCTION: 0x00023bd0
// The end of a crash event without a crash (CRASHMODE_PAUSE in crashmode.cpp): its result goes to the menus.
void ReturnToFrontEnd()
{
    if (!g_replayPlaying) {
        g_game.current->owner->OnChallengeFinishDriving();
        OnRaceFinished(&g_frontEndRequest);
        g_frontEndFlow.SetState(kFrontEndReturnState, 0);
    }
}

// FUNCTION: 0x00023c10
// The linker uses this copy for every `return false` virtual in the game (211 vtable slots).
bool CB3StageLogic::IsAftermathPlaying()
{
    return false;
}

// FUNCTION: 0x00023c20
// Damages a racer's car by the amount for `reason` (4 to 6 are per second). By the table a slam or a hard shunt costs 4% and a crash
// 15%; light hits, grinding and touching cost nothing. A crash (7, 8) leaves a last bit unless the car was nearly wrecked before.
void CB3StageLogic::DamageRaceCar(CRacer *racer, CRacer *attacker, int reason)
{
    bool nearlyEmpty = racer->progress.carHealth < kTenth;
    float amount;

    switch (reason) {
    case DAMAGE_SLAM:
    case DAMAGE_SHUNT:
    case DAMAGE_LIGHT_SLAM:
    case DAMAGE_LIGHT_SHUNT:
    case DAMAGE_TAKEN_DOWN:
    case DAMAGE_CRASHED:
        amount = krCrashCost[reason];
        break;
    case DAMAGE_GRINDING:
    case DAMAGE_TOUCHING:
    case DAMAGE_PER_SECOND_6:
        amount = krCrashCost[reason] * g_frameTime;
        break;
    default:
        amount = 0.0f;
        break;
    }

    if (reason == DAMAGE_TAKEN_DOWN || reason == DAMAGE_CRASHED) {
        if (nearlyEmpty)
            amount = racer->progress.carHealth;
        else if (amount >= racer->progress.carHealth)
            amount = racer->progress.carHealth - kHundredth;
    }

    racer->progress.carHealth -= amount;
    if (racer->progress.carHealth < 0.0f)
        racer->progress.carHealth = 0.0f;
}

// Index of the first part of the given type, or -1.
static inline int FindPart(const SCarPartModel *layout, int type)
{
    for (int i = 0; i < layout->numParts; i++) {
        if (layout->partType[i] == type)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00023cf0
// Knocks off the first attached part (in priority order).
void DetachNextPart(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    SCarPartModel *layout = CarDef(car)->model;
    int numParts = layout->numParts;

    for (int k = 0; k < 7; k++) {
        int type = kiPartPriority[k];
        int part = -1;
        for (int i = 0; i < numParts; i++) {
            if (type == layout->partType[i]) {
                part = i;
                break;
            }
        }
        if (part >= 0 && CarDamage(car)->partState[part] == PART_ATTACHED) {
            if (car->m_driverKind == DRIVERKIND_LOCAL)
                CarEffects(car)->BendPart(car, part, 1.0f, krPartEffectTime);
            CarEffects(car)->DentBody(car, *(const CgsID *)&racer->progress.carIdLow, 1.0f, krPartEffectTime);
            unsigned char &state = CarDamage(car)->partState[part];
            if (state == PART_ATTACHED || state == PART_LOOSE)
                state = PART_DETACHED;
            return;
        }
    }
}

// FUNCTION: 0x00023de0
// Makes the damage visible, per frame in the road rages: a car keeps only as many whole parts as its state allows (`kept`). First
// the front bumper and the bonnet (IsFrontPart) break off until few enough of the two are left, then other parts are knocked
// loose until at most `kept` are whole, both in the order of kiPartPriority. Each part comes with its effect and sound.
void UpdateCarDamage()
{
    for (int slot = 0; slot < g_raceState.numRacers; slot++) {
        int count = 0;
        CCarEntity *car = g_playerSlots[slot].car;
        int numParts;
        if (IsCarCrashed(car)) {
            continue;
        }
        if (car->m_racer->progress.carHealth < krHeavyDamageBoost) {
            CarDamage(car)->level = 2;
        } else if (car->m_racer->progress.carHealth < krLightDamageBoost) {
            CarDamage(car)->level = 1;
        }
        SCarPartModel *layout = CarDef(car)->model;
        numParts = layout->numParts;
        for (int i = 0; i < numParts; i++) {
            char state = CarDamage(car)->partState[i];
            if (state != PART_FLYING && state != PART_GONE) {
                if (IsFrontPart(layout->partType[i])) {
                    count++;
                }
            }
        }
        int kept = (int)((float) numParts * MinF(0.1f + car->m_racer->progress.carHealth, 1.0f));
        int excess = count - kept;
        while (excess > 0) {
            for (int k = 0; k < 7; k++) {
                SCarPartModel *l = CarDef(car)->model;
                int type = kiPartPriority[k];
                int part = -1;
                for (int i = 0; i < (l->numParts); i++) {
                    if (type == l->partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    if (CarDamage(car)->partState[part] == PART_ATTACHED) {
                        if (car->m_driverKind == DRIVERKIND_LOCAL) {
                            CarEffects(car)->BendPart(car, part, 1.0f, krPartEffectTime);
                        }
                        CarEffects(car)->DentBody(car, *(const CgsID *)&car->m_racer->progress.carIdLow, 1.0f, krPartEffectTime);
                        if (CarDamage(car)->partState[part] == PART_ATTACHED || CarDamage(car)->partState[part] == PART_LOOSE) {
                            CarDamage(car)->partState[part] = PART_DETACHED;
                        }
                    }
                    if (PART_DETACHED == CarDamage(car)->partState[part]) {
                        if (IsFrontPart(CarDef(car)->model->partType[part])) {
                            DetachPart(car, part);
                            excess--;
                            break;
                        }
                    }
                }
            }
        }
        {
            int whole = 0;
            for (int i = 0; i < numParts; i++) {
                char state = CarDamage(car)->partState[i];
                if (PART_ATTACHED == state || PART_LOOSE == state) {
                    whole++;
                }
            }
            excess = whole - kept;
        }
        while (excess > 0) {
            SCarPartModel *l = CarDef(car)->model;
            for (int k = 0; k < 7; k++) {
                int type = kiPartPriority[k];
                int part = -1;
                for (int i = 0; i < (l->numParts); i++) {
                    if (type == l->partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    char s = CarDamage(car)->partState[part];
                    if (s == PART_ATTACHED || s == PART_LOOSE) {
                        if (car->m_driverKind == DRIVERKIND_LOCAL) {
                            CarEffects(car)->BendPart(car, part, 1.0f, krPartEffectTime);
                        }
                        CarEffects(car)->DentBody(car, *(const CgsID *)&car->m_racer->progress.carIdLow, 1.0f, krPartEffectTime);
                        if (CarDamage(car)->partState[part] == PART_ATTACHED || CarDamage(car)->partState[part] == PART_LOOSE) {
                            CarDamage(car)->partState[part] = PART_DETACHED;
                        }
                        excess--;
                        break;
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x000241a0
// Makes a racer's car whole again.
void ResetCarDamage(CRacer *racer)
{
    CRacerSlotObject *object = g_racerSlots[racer->progress.slot].m_object;
    racer->progress.carHealth = 1.0f;
    object->StopCrashing();
}

// FUNCTION: 0x000241d0
// Slot 57 of most modes.
void CB3StageLogic::GetGameModeScore(int playerId, const CB3FinishedScore *score, int *out)
{
    *out = score->points;
}

// Game-mode rule objects inside g_game whose races don't count towards the goals.
#define g_teamCrashLogic IN_OBJECT(g_game, 0x2db54, CB3StageLogic *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_crashParty1PLogic IN_OBJECT(g_game, 0x2dbac, CB3StageLogic *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_crashBattleLogic IN_OBJECT(g_game, 0x2dc5c, CB3StageLogic *)  // 0x004D4DFC (g_game+0x2DC5C)

// FUNCTION: 0x000241e0
void CB3StageLogic::OnWorldPrepared()
{
    for (int i = 0; i < g_raceState.numLocal; i++) {
        m_timerA[i] = 0.0f;
        m_timerB[i] = 10.0f;     // must stay a number (0x3A7F34)
        m_timerC[i] = 4.0f;
    }
    if (g_profile)
        g_raceStats.Reset(g_calculatedData.m_targetMet);
}

// FUNCTION: 0x000242d0
int CB3StageLogic::AssignStartPositionIndex(int racerIndex)
{
    return racerIndex;
}

// FUNCTION: 0x000242e0
// Counts a takedown (called by the slot-23 overrides 0x278B0 and 0x29DF0; `event` is its victim) and, for player 1 outside split
// screen and the crash modes for several players, checks the goals; when one is met for the first time, the player gets a message.
void CB3StageLogic::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    const CGoalSet *set = reinterpret_cast<const CGoalSet *>(g_profile);
    if (!set)
        return;
    g_raceStats.Record(event, IsRoadRage());
    CB3StageLogic *mode = g_game.current->mode;
    if (g_game.current != &g_splitScreenStage && mode != &g_teamCrashLogic && mode != &g_crashParty1PLogic &&
        mode != &g_crashBattleLogic && racer->progress.kind == RACERKIND_PLAYER && racer->progress.playerIndex == 0) {
        bool any = false;
        for (int i = 0; i < kNumGoals; i++) {
            if (!g_raceStats.goalMet[i] && IsGoalMet(set, i)) {
                g_raceStats.goalMet[i] = true;
                any = true;
            }
        }
        if (any) {
            racer->progress.combo.m_nextAward = AWARD_TAKEDOWN_TARGET;
            racer->progress.combo.m_nextAwardTimer = 1.0f;
        }
    }
}

#ifdef B3_WHOLE_PROGRAM
// ONLY-MATCHING: this function is not in the game; nothing calls it and the linker drops it. It only takes the address of
// RecordGoals, which makes the compiler keep that function's declared calling convention, as the game has it. The original
// probably took the address in a class that was removed too.
void LinkOnly_RecordGoalsPin(void (CB3StageLogic::**record)(const CRaceEvent *, CRacer *))
{
    *record = &CB3StageLogic::RecordGoals;
}
#endif

