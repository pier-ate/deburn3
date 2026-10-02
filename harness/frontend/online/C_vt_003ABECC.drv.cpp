// Harness driver for src/frontend/online/C_vt_003ABECC.cpp.
#include "frontend/online/screens_C_vt_003ABECC.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES] = { 1 };
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
const int g_categoryTextIds[10] = { 0x3bf, 0x3be, 1, 2 };
void COnlineScreen3ABECC::Slot0() {}
void COnlineScreen3ABECC::Slot1() {}
COnlineScreen3ABECC g_screenECC;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screenECC.m_mode = 5;
    g_screenECC.BuildOptionList();
}
