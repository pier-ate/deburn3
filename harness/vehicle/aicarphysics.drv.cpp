// Harness driver for src/vehicle/aicarphysics.cpp (link with aicarphysics.pcr.cpp, which brings in
// CTuningBank::Release from playercarphysics.cpp, and aicarphysics.standins.cpp).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "common/pin.h"
#include "core/random.h"
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
#include "vehicle/playercar.h"
#include "debug/entitymgr.h"
#include "vehicle/slottables.h"
#include "audio/sound3d.h"
#include "../net/voip_standins.h"

struct CSlotEase;
void StepRevEase(CSlotEase *s);
char       *g_text;
static bool TalkCb(int id, char talking, void *user) { g_text = (char *)user + id + talking; return id != 0; }
// 0x104840 / 0x104CA0 are reached through other TUs (several callers): keep them out of line.
// 0x104840 not pinned: the game's callers never set ECX (LTCG dropped the unused first param, car stays EDX).
typedef void (CPlayerCar::*PFN_104CA0)(float);
PIN_METHOD(CPlayerCar, Brake, PFN_104CA0);


// ReleaseTuning has no direct callers (virtual): pin it so LTCG keeps its declared convention.
typedef void (CVehicle::*PFN_ReleaseTuning)();
PIN_METHOD(CVehicle, ReleaseTuning, PFN_ReleaseTuning);

// 0x104D30 is virtual (slot 9): keeps its declared thiscall.
#include "vehicle/cartables.h"          // q30x: CAICarSlots, g_vtAICar
typedef void (CAICarSlots::*PFN_104D30)();
PIN_METHOD(CAICarSlots, Controls, PFN_104D30);
// 0x104A90 is virtual (slot 0): keeps its declared thiscall.
typedef void (CAICarSlots::*PFN_104A90)(int);
PIN_METHOD(CAICarSlots, Update, PFN_104A90);
// 0x1049A0 is virtual (slot 6): keeps its declared thiscall.
typedef bool (CVehicle::*PFN_1049A0)(void *);
PIN_METHOD(CVehicle, InitRacerSlotBase, PFN_1049A0);
float g_breakerRandScale;               // 0x0054F46C
extern float g_slotValue[];             // 0x00478934
extern CSlotRecord g_slotRec[];               // 0x00478950
extern int g_slotFlagA[];             // 0x004789F8
extern CRandom g_slotRand;                 // 0x00478A10
extern int g_slotFlagB[];             // 0x00478A18
// esc329: re-escaped g_slotTables (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_frameTime, g_slotCars, &g_worldTime, g_slotRec, (void *)&CPlayerCar::GetPreRaceDrivingControls };

void CallNear105FC0(CPlayerCar *car, CRacer *nearest, float best);     // aicarphysics.p289.cpp
extern "C" __declspec(dllexport) void HarnessEntry(int port, char *text, CPlayerCar *car, float v, void *user)
{
    CallNear105FC0(car, (CRacer *)user, v);
    // 0x6C54A: mov eax,0x57392C; mov ecx,[ebp+0x14]; call
    g_netComms.SetVoicePort(port);
    g_netComms.ForEachTalker(TalkCb, user);
    ClearContactState(0, car);
    car->Brake(v);
    // 0x8F5D5 etc: string pointer in EAX
    g_text = SkipBlockHeader(text);
    ((CVehicle *)car)->InitRacerSlotBase(user);
    car->EnterFullPhysics();
    car->SetSpeedAlongRoad();
    car->UpdatePlayerPlace();
    car->LeaveFullPhysics();
    ((CAICarSlots *)car)->Update((int)user);
    StepRevEase((CSlotEase *)&g_slotRec[(int)v]);
    CPlayerCar::GetPreRaceDrivingControls(car);
}
