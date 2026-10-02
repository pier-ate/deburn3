// Harness driver for src/physics/physics_005.cpp: call sites shaped like the originals.
#include "physics/vehiclestats.h"
#include "physics/valuedb.h"
#include "common/conv.h"

CValueDB     *g_valueDB;                // 0x004A1E94
CVehicleStats g_vehicleStats[16];       // 0x00479560
signed char   g_numVehicleStats;        // 0x60EA00+0x34450
static void (*volatile g_fp)();

// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

// 0x1a2060: mov eax,ebx; call; ... add ebx,0xb0
extern "C" __declspec(dllexport) void HarnessEntry()
{
    for (int i = 0; i < g_numVehicleStats; i++)
        g_vehicleStats[i].Unregister();
}
