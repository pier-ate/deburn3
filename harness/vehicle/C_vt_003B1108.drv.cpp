// Harness driver for src/vehicle/C_vt_003B1108.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "vehicle/vtcar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"

char g_contactLock;                         // 0x00478A30
CWorldStream g_worldStreams[2];             // 0x007397C8
CSnapSession *g_session;                    // 0x004D5370
CRaceSetup g_crashSetup2P;                  // 0x004D4798

typedef void (CVtCar::*PFN_v)();
typedef void (CVtCar::*PFN_ci)(char, int);
PIN_METHOD(CVtCar, ResetTarget, PFN_v);
PIN_METHOD(CVtCar, Arm, PFN_ci);
PIN_METHOD(CVtCar, Reset, PFN_v);

bool (*volatile g_cb)(CMeshItem *, CVtCar *) = CollectSurfaceCallback;
void *volatile harness_escape[] = { &g_contactLock, &g_worldStreams, &g_session, &g_crashSetup2P };

extern "C" __declspec(dllexport) void HarnessEntry(CVtCar *car, const CMatrix *m, int n)
{
    // 0x107357: edi = car
    car->CollectSurfaces();
    // 0x106319: eax = [edi+0x204]; mov edx,edi; call
    SetCarMatrix(m, car);
    // virtual slots
    car->ResetTarget();
    car->Arm((char)n, 0);
    car->Reset();
}
