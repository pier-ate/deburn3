// Harness driver for src/frontend/widgets/C_vt_003AB4E0.cpp.
#include "frontend/C_vt_003AB4E0.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4E8.h"
// 0x1571C0 / 0x1575A0: the real bodies.
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}

CIdList g_vehicleList;                  // 0x004D2000
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];   // 0x0044CFC8
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
// 0x158A60 (camera_005).
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
CFeLobby g_feLobby;                     // 0x005560F0
signed char g_feLobbyCursor;            // 0x0055609E
CFeShowCar g_feShowCars[5];             // 0x0073F190
void *volatile g_escape4E0[] = { &g_vehicleList, g_vehicleUnlocked, &g_feLobby, &g_feLobbyCursor, g_feShowCars };

int g_feScreenPhase;

void C_vt_003AB4E0::Release() { g_feSink[6] = m_layer; }
C_vt_003AB4E0 g_w4E0;

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    C_vt_003AB4E0 *x = &g_w4E0;
    int r = 0;
    if (x->CanStepForward()) r += 1;
    if (x->CanStepBack()) r += 2;
    if (x->CanPageBack()) r += 4;
    if (x->CanPageForward()) r += 8;
    x->BeginStepForward();
    g_feLobby.SetVariant((char)dt);
    x->Init();
    x->BeginStepBack();
    r += FeLobbyPageTextId(dt);
    CgsID id = ((CgsID)r << 32) | (unsigned)dt;
    if (FeVehicleAvailable(id)) r += 16;
    r += FeVehicleIndexInClass(id, dt != 0);
    x->BeginPageForward();              // 0x71E40: eax = 0x5560F0
    x->BeginPageBack();
    if (FeLobbyCursorHasVariants()) r += 32;
    g_feLobby.NextVariant();
    r += (int)g_feLobby.SlotCar(dt);
    return r + x->EntryFlag(dt);
}
