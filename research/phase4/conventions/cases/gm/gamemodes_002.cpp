// Game-mode rules TU (config/tu_split.csv tu 34, 0x23BD0-0x23CF0, .CRT$XCU segment 28).
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers once include/core has them.
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "cg1/statemachine.h"
#include "gamemodes/task.h"

struct CFrontEndRequest;

extern bool             g_noFrontEndReturn;     // 0x00752D33
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern CStateMachine    g_frontEndFlow;         // 0x00567170 (menu-flow owner, vtable 0x3AC188)
void __stdcall SetupFrontEnd(CFrontEndRequest *req);                // 0x00061FC0

static const CgsID kFrontEndReturnState = 0x94413EA3518C496Cui64;

// Boost drained per reason (the .CRT$XCU multi-store 0x259E40 fills it).
static float s_boostDrain[BOOSTDRAIN_COUNT] = {
    0.04f, 0.04f, 0.0f, 0.0f, 0.0f, 0.0f, 0.025f, 0.15f, 0.15f
};

// FUNCTION: 0x00023bd0
// Called from a mode's update (0x267FF) once its end timer has run out.
// NONMATCHING: only the callee conventions differ. The game pushes &g_frontEndFlow (SetState takes
// `this` on the stack, ret 0xC) and SetupFrontEnd pops its own argument; in the harness LTCG passes
// `this` in EAX and leaves SetupFrontEnd caller-popped. The EDI argument and the body match.
void ReturnToFrontEnd()
{
    if (!g_noFrontEndReturn) {
        reinterpret_cast<CTask *>(g_race.current->owner)->Slot7();
        SetupFrontEnd(&g_frontEndRequest);
        g_frontEndFlow.SetState(kFrontEndReturnState, 0);
    }
}

// FUNCTION: 0x00023c10
// ICF keeps this copy for every `return false` virtual in the game (211 vtable slots).
bool CGameMode::Slot63()
{
    return false;
}

// FUNCTION: 0x00023c20
void CGameMode::DrainBoost(CRacer *racer, int unused, int reason)
{
    bool nearlyEmpty = racer->m_boost < 0.1f;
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
            amount = racer->m_boost;
        else if (amount >= racer->m_boost)
            amount = racer->m_boost - 0.01f;
    }

    racer->m_boost -= amount;
    if (racer->m_boost < 0.0f)
        racer->m_boost = 0.0f;
}
