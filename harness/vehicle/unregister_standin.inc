// Shared by vehicle_001.standins.cpp and playercarrumble.standins.cpp: the real
// CVehicleTuning::Unregister (0x133EC0, this=EAX) plus the ValueDB stand-ins it needs.
// The real Unregister (src/physics/vehiclephysics.cpp) and the ValueDB stand-ins from its driver.
#include "../../src/physics/vehiclephysics.cpp"
#include "core/valuedb.h"
#include "common/conv.h"

CValueDB *g_valueDB;                // 0x004A1E94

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
