// esc527 (esc510): the real body of FeVehicleIndexInClass 0xBCA70 (MATCH in
// src/frontend/widgets/C_vt_003AB4E0.cpp), replacing the driver's stand-in that took onlyEnabled
// in AL: the game's callers Slot0 0x71AF0 / OpenCarShow 0x717B0 push three stack dwords.
// Its callees are stand-ins in harness/frontend/widgets/C_vt_003AB4E0.pages.cpp's shapes.
#include "frontend/C_vt_003AB4E0.h"
#include "assets/idlist.h"
#include "common/conv.h"

static void (*volatile g_clobFI)();
static volatile int g_sinkFI[16];
static int g_arrFI[8];
static int g_nFI;

CIdList g_vehicleList;                  // 0x004D2000
void *volatile g_escapeFI = &g_vehicleList;

// 0x157440: this, cls and n on the stack (ret 0xC), returns EDX:EAX.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    CONV_STACK_THIS();
    CONV_STACK(cls);
    CONV_STACK(n);
    g_sinkFI[7] = cls + n;
    g_clobFI();
    return ((CgsID)g_sinkFI[8] << 32) | (unsigned)g_sinkFI[9];
}

// 0x157300 GetVehicleClass: the driver's stand-in.

// 0x1574A0: this=EBX (kept), cls on the stack (ret 4).
int CIdList::CountOfClass(int cls)
{
    CONV_STACK(cls);
    g_clobFI();
    int *p = g_arrFI;
    for (int n = g_nFI; n; n--, p++) {
        g_clobFI();
        *p = n;
    }
    g_sinkFI[10] = (int)this;
    g_sinkFI[11] = ((int *)this)[1] + cls;
    return g_sinkFI[12];
}

// 0x1575A0: the real body (this=ESI, ret 8).
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}

// 0xBCA70 (real body, src/frontend/widgets/C_vt_003AB4E0.cpp).
int FeVehicleIndexInClass(CgsID id, bool onlyEnabled)
{
    int cls = GetVehicleClass(id);
    int pos = 0;
    for (int i = 0; i < g_vehicleList.CountOfClass(cls); i++) {
        CgsID v = g_vehicleList.GetNthOfClass(cls, i);
        if (onlyEnabled && !g_vehicleList.IsEnabled(v))
            continue;
        if (v == id)
            return pos;
        pos++;
    }
    return -1;
}
