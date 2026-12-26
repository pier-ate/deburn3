// Harness driver for src/physics/vehiclephysics.cpp: call sites shaped like the originals.
#include "physics/vehicletuning.h"
#include "core/valuedb.h"
#include "common/conv.h"
#include "vehicle/vehiclesim.h"
#include "physics/vehiclestats.h"

CValueDB     *g_valueDB;                // 0x004A1E94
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

// Call site 0x1A17C4: this=EAX, id (hi, lo) pushed.
CVehicleStats g_stats[4];
CgsID g_idArg;

// 0x11a8d6: mov eax,[edi+esi*4+0xae0]; call
CVehicleTuning *g_cars[4];
CVehicle *g_carObj[4];
extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    RegisterTuning(g_cars[i], g_carObj[i]);
    g_cars[i]->Unregister();
    g_stats[i].Register(g_idArg);
    CopyTuning(g_cars[i], g_carObj[i]);
}

// ---- the driver of physics_005.cpp until q2x (tools/filemerge.py) ----
CVehicleStats g_vehicleStats[16];       // 0x00479560
signed char   g_numVehicleStats;        // 0x60EA00+0x34450

// 0x1a2060: mov eax,ebx; call; ... add ebx,0xb0
extern "C" __declspec(dllexport) void HarnessEntry_physics_005()
{
    for (int i = 0; i < g_numVehicleStats; i++)
        g_vehicleStats[i].Unregister();
}
