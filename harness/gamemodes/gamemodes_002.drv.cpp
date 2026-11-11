// Harness driver for src/gamemodes/gamemodes_002.cpp.
#include "game/raceobj.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8
#include "gamemodes/gamemode.h"
#include "cg1/statemachine.h"
#include "gamemodes/task.h"

struct CFrontEndRequest { int m_data[8]; };

// Stand-ins for globals owned by other TUs.
CB3Game         g_game;
bool             g_noFrontEndReturn;
CFrontEndRequest g_frontEndRequest;
CStateMachine    g_frontEndFlow;
float            g_frameTime;
int              g_sink;

void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::Notify(int, int) {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}

void CB3GameMode::GetQueryValue(int, const CModeQuery *, int *out) { *out = 1; }
bool CB3GameMode::BothKindZero(const CRacer *a, const CRacer *) { return a->progress.kind != 0; }
// The other slots (placeholders): see moderules.standins.h.
#define HAVE_DRAINBOOST
#include "gamemodes/moderules.standins.h"

void ReturnToFrontEnd();

// A mode that overrides slot 64 like 0x29810: skip the drain while the racer's boost is locked,
// otherwise tail-call the base.
class CModeStub : public CB3GameMode
{
public:
    virtual void DrainBoost(CRacer *racer, int unused, int reason);
};

void CModeStub::DrainBoost(CRacer *racer, int unused, int reason)
{
    if (!racer->progress.finished)
        CB3GameMode::DrainBoost(racer, unused, reason);
}

CModeStub g_mode;
CRacer    g_racer;

extern "C" __declspec(dllexport) void HarnessEntry(CB3GameMode *mode, int reason)
{
    if (!g_noFrontEndReturn)            // 0x267F6: the caller tests the flag too
        ReturnToFrontEnd();
    mode->DrainBoost(&g_racer, 0, reason);
    if (mode->Slot63())
        g_sink++;
}
