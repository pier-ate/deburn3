// World environment TU (config/tu_split.csv tu 486, 0x18B150-0x18B250, .CRT$XCU segment 467;
// header blocks H1 H2 H3 H5 H4).
// TODO(merge): include the header-constant headers once include/core has them.
#include "world/worldenv.h"

// FUNCTION: 0x0018b150
void CWorldEnv::Reset()
{
    m_588 = false;
    m_589 = false;
    m_58A = false;
    m_58B = false;
    m_mode = 1;
    m_370[0] = 0;
    m_370[1] = 0;
    m_370[2] = 0;
    m_370[3] = 0;
    m_370[4] = 0;
    m_370[5] = 0;
    for (int i = 0; i < 4; i++)
        m_timers[i].Reset();
    for (int i = 0; i < 12; i++) {
        m_pairs[i].m_04 = 0;
        m_pairs[i].m_00 = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_slots[i].m_00 = 0;
        m_slots[i].m_08 = 0;
        m_slots[i].m_09 = 0;
        m_slots[i].m_0A = -1;
    }
    for (int i = 0; i < 5; i++)
        m_channels[i].m_60 = 0;
}
