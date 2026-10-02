// Vehicle stats unregistration (config/tu_split.csv tu 388, 0x134DA0-0x134ED0). The counterpart of
// CVehicleStats::Register (0x134AC0, vehiclephysics.cpp), in the same order.
#include "physics/vehiclestats.h"
#include "physics/valuedb.h"

// FUNCTION: 0x00134da0
void CVehicleStats::Unregister()
{
    UnregisterValue(&m_springs.mass);
    UnregisterValue(&m_springs.frontAttachHeight);
    UnregisterValue(&m_springs.frontSpringLength);
    UnregisterValue(&m_springs.frontSpringForce);
    UnregisterValue(&m_springs.frontSpringDamping);
    UnregisterValue(&m_springs.rearAttachHeight);
    UnregisterValue(&m_springs.rearSpringLength);
    UnregisterValue(&m_springs.rearSpringForce);
    UnregisterValue(&m_springs.rearSpringDamping);
}
