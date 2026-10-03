// Harness driver for src/vehicle/vehicle_001.cpp (link with vehicle_001.pcr.cpp, which brings in
// CTuningBank::Release from playercarrumble.cpp, and vehicle_001.standins.cpp).
#include "common/pin.h"
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "debug/entitymgr.h"
#include "../net/voip_standins.h"

CNetComms g_netComms;
CTuningBank g_tuningBank;
char       *g_text;
float       g_worldTime;                // 0x0060EA20
static bool TalkCb(int id, char talking, void *user) { g_text = (char *)user + id + talking; return id != 0; }
// 0x104840 / 0x104CA0 are reached through other TUs (several callers): keep them out of line.
PIN_FUNC(Func_104840);
typedef void (CPlayerCar::*PFN_104CA0)(float);
PIN_METHOD(CPlayerCar, Func_104CA0, PFN_104CA0);


// ReleaseTuning has no direct callers (virtual): pin it so LTCG keeps its declared convention.
typedef void (CVehicle::*PFN_ReleaseTuning)();
PIN_METHOD(CVehicle, ReleaseTuning, PFN_ReleaseTuning);

extern "C" __declspec(dllexport) void HarnessEntry(int port, char *text, CPlayerCar *car, float v, void *user)
{
    // 0x6C54A: mov eax,0x57392C; mov ecx,[ebp+0x14]; call
    g_netComms.SetVoicePort(port);
    g_netComms.ForEachTalker(TalkCb, user);
    Func_104840(0, car);
    car->Func_104CA0(v);
    // 0x8F5D5 etc: string pointer in EAX
    g_text = SkipBlockHeader(text);
}
