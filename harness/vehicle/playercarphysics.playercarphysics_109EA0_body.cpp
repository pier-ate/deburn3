// Stand-ins and the caller of CVehicleBaseView::CollideWithWorld 0x109EA0 (q11x: with the function from playercarphysics's harness).
#include "vehicle/collisionhull.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"

bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);   // 0x0010B500: stays undefined, the game's call is cdecl as ours
extern CVec4 g_contactScratch;                                      // 0x005A62D0

static void *volatile g_bodySink[10];
static volatile int g_bodyInt;
static void (*volatile g_bodyClob)();

// 0x1073CF, 0x11A706, 0x122F81: this=ECX (the base's own virtual slot 4).
extern "C" __declspec(dllexport) void HarnessEntryBody(CVehicleBaseView *car)
{
    car->CVehicleBaseView::CollideWithWorld();
}
