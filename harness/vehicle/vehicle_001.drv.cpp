// Harness driver for src/vehicle/vehicle_001.cpp (link with vehicle_001.pcr.cpp, which brings in
// CTuningBank::Release from playercarrumble.cpp, and vehicle_001.standins.cpp).
#include "common/pin.h"
#include "net/netvoice.h"
#include "vehicle/vehiclesim.h"
#include "../net/voip_standins.h"

CNetComms g_netComms;
CTuningBank g_tuningBank;
char       *g_text;

// ReleaseTuning has no direct callers (virtual): pin it so LTCG keeps its declared convention.
typedef void (CVehicle::*PFN_ReleaseTuning)();
PIN_METHOD(CVehicle, ReleaseTuning, PFN_ReleaseTuning);

extern "C" __declspec(dllexport) void HarnessEntry(int port, char *text)
{
    // 0x6C54A: mov eax,0x57392C; mov ecx,[ebp+0x14]; call
    g_netComms.SetVoicePort(port);
    // 0x8F5D5 etc: string pointer in EAX
    g_text = SkipBlockHeader(text);
}
