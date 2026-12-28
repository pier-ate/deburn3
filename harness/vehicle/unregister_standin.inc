// Shared by aicarphysics.standins.cpp and playercarphysics.standins.cpp: the real
// CVehicleTuning::Unregister (0x133EC0, this=EAX) plus the ValueDB stand-ins it needs.
// The real Unregister (src/physics/vehiclephysics.cpp) and the ValueDB stand-ins from its driver.
// The real CopyTuning (0x134710) links too: it keeps EAX, which AcquireTuning's registers depend on (m12v).
#define RegisterTuning RegisterTuning_realBody   // the including harness keeps its own RegisterTuning stand-in (0x132D10)
#include "../../src/physics/vehiclephysics.cpp"
#undef RegisterTuning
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

// Callees of CVehicleStats::Register (same file): never run, only need to link.
void CgsIDToString(CgsID id, char *buf) { buf[0] = (char)id; }
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    *var = min + max + count + flags + (int)name + (int)group + (int)cfg;
}
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...) { buf[0] = fmt[0]; return 0; }
