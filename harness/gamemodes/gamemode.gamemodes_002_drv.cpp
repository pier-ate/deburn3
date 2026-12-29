// Harness driver for src/gamemodes/gamemodes_002.cpp.
#include "game/b3game.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8
#include "gamemodes/gamemode.h"
#include "cg1/statemachine.h"
#include "gamemodes/challenge.h"

struct CFrontEndRequest { int m_data[8]; };

// Stand-ins for globals owned by other TUs.
CB3Game         g_game;
CFrontEndRequest g_frontEndRequest;
int              g_sink;
void CStateMachine::Update() {}
// The other slots (placeholders): see moderules.standins.h.
#define HAVE_DRAINBOOST

void ReturnToFrontEnd();

// A mode that overrides slot 64 like 0x29810: skip the drain while the racer's boost is locked,
// otherwise tail-call the base.
class CModeStub : public CB3StageLogic
{
public:
    // q31x: the slots every mode overrides are pure in the base
    virtual void Construct() {} virtual bool Prepare() { return true; } virtual void Update() {} virtual void UpdateCameras() {} virtual void Release() {} virtual void OnIntroFinished() {}
    virtual int GetHUDType() { return 10; } virtual int GetTitleType() { return 13; } virtual void OnPostCrashReset(CCarEntity *) {} virtual void OnTakedown(CRacer *, CRacer *) {}
    virtual bool OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return false; }
    virtual void DamageRaceCar(CRacer *racer, CRacer *attacker, int reason);
};

void CModeStub::DamageRaceCar(CRacer *racer, CRacer *attacker, int reason)
{
    if (!racer->progress.isPursuer)
        CB3StageLogic::DamageRaceCar(racer, attacker, reason);
}

CModeStub g_mode;
CRacer    g_racer;

extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_002(CB3StageLogic *mode, int reason)
{
    if (!g_replayPlaying)            // 0x267F6: the caller tests the flag too
        ReturnToFrontEnd();
    mode->DamageRaceCar(&g_racer, 0, reason);
    if (mode->IsAftermathPlaying())
        g_sink++;
}
