// The data of the event being played (CB3GameData, see pickups.cpp): the start state, with nothing loaded.
#include "world/worldenv.h"

// FUNCTION: 0x0018b150
void CB3GameData::Reset()
{
    m_588 = false;
    m_trackSet = false;
    m_eventSet = false;
    m_sharedTraffic = false;
    m_mode = 1;
    m_gridRecs[0] = 0;
    m_gridRecs[1] = 0;
    m_gridRecs[2] = 0;
    m_gridRecs[3] = 0;
    m_gridRecs[4] = 0;
    m_gridRecs[5] = 0;
    for (int i = 0; i < 4; i++)
        m_timers[i].Reset();
    for (int i = 0; i < 12; i++) {
        m_pairs[i].m_texture = 0;
        m_pairs[i].m_rec = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_slots[i].m_rec = 0;
        m_slots[i].m_taken = 0;
        m_slots[i].m_09 = 0;
        m_slots[i].m_takenBy = -1;
    }
    for (int i = 0; i < 5; i++)
        m_channels[i].m_rec = 0;
}
