// Vehicle model set queries (provisional; config/tu_split.csv tu 489, 0x18C260-0x18C2C0).
#include "core/defs.h"
#include "vehicle/vehiclemodelset.h"

// FUNCTION: 0x0018c260 ?GetAltValue@CVehicleModelSet@@
// Header inline (inlined into vehicle_009's UpdateLights); this in ECX, result in EAX.
HEADER_INLINE(int CVehicleModelSet::GetAltValue() const)

// FUNCTION: 0x0018c280
// this in EAX, three out-pointers on the stack (ret 0xC). Float to signed int: cvttss2si.
void CVehicleModelSet::GetStats(int *a, int *b, int *c) const
{
    *a = (int)m_data->m_stat[2];
    *b = (int)m_data->m_stat[1];
    *c = (int)m_data->m_stat[0];
}
