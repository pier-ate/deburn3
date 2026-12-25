// Game-mode rules TU (config/tu_split.csv tu 34, 0x23BD0-0x23CF0, .CRT$XCU segment 28).
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "cg1/statemachine.h"
#include "gamemodes/task.h"
#include "core/rdataconst.h"

struct CFrontEndRequest;

extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern class CMenuFlow g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner, vtable 0x3AC188)
void __stdcall Func_61FC0(const void *request);                   // 0x00061FC0 (frontend/loadscreen.cpp)

static const CgsID kFrontEndReturnState = 0x94413EA3518C496Cui64;

// Boost drained per reason (the .CRT$XCU multi-store 0x259E40 fills it).
static float s_boostDrain[BOOSTDRAIN_COUNT] = {
    0.04f, 0.04f, 0.0f, 0.0f, 0.0f, 0.0f, 0.025f, 0.15f, 0.15f
};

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
        amount = s_boostDrain[reason];
        break;
    case BOOSTDRAIN_4:
    case BOOSTDRAIN_5:
    case BOOSTDRAIN_6:
        amount = s_boostDrain[reason] * g_frameTime;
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
