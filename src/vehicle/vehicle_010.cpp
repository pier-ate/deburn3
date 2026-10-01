// Vehicle model set queries (provisional; config/tu_split.csv tu 489, 0x18C260-0x18C2C0).
#include "vehicle/vehiclemodelset.h"

// FUNCTION: 0x0018c260
// this in ECX (always &g_vehicleModelSet), result in EAX.
int CVehicleModelSet::GetAltValue() const
{
    int value = 0;
    if (m_loaded)
        value = m_altData->m_3f4;
    return value;
}

// FUNCTION: 0x0018c280
// this in EAX, three out-pointers on the stack (ret 0xC). Float to signed int: cvttss2si.
void CVehicleModelSet::GetStats(int *a, int *b, int *c) const
{
    *a = (int)m_data->m_stat[2];
    *b = (int)m_data->m_stat[1];
    *c = (int)m_data->m_stat[0];
}
