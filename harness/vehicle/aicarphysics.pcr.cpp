// CTuningBank::Release (0x11A8B0, playercarphysics.cpp) is a callee of ReleaseTuning: same body.
#include "vehicle/vehiclesim.h"

void CTuningBank::Release(CVehicleTuning *tuning)
{
    for (int i = 0; i < 6; i++) {
        if (m_slots[i] == tuning) {
            m_slots[i]->Unregister();
            m_slots[i] = 0;
            return;
        }
    }
}
