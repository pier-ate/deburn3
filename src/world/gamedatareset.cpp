// The data of the event being played (CB3GameData, see eventdata.cpp): the start state, with nothing loaded.
#include "world/eventdata.h"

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
        m_lineMarkers[i].Reset();
    for (int i = 0; i < 12; i++) {
        m_splitMarkers[i].m_texture = 0;
        m_splitMarkers[i].m_rec = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_pickups[i].m_rec = 0;
        m_pickups[i].m_taken = 0;
        m_pickups[i].m_09 = 0;
        m_pickups[i].m_takenBy = -1;
    }
    for (int i = 0; i < 5; i++)
        m_ramps[i].m_rec = 0;
}
