// Traffic vehicle update (config/tu_split.csv tu 514, 0x1A6B40-0x1A8C90). Placeholder names.
// Decompiled so far: Remove (0x1A75A0) and ReleaseRoute (0x1A8C30).
#include "traffic/trafficcar.h"

// FUNCTION: 0x001a75a0
// Takes the vehicle (and its trailer) out of the traffic. Seven callers.
void CTrafficDriver::Remove()
{
    m_17a |= 1;
    ReleaseRoute();
    if (g_trafficFrozen) {
        if (m_trailer)
            m_trailer->Remove();
    } else if (m_trailer && !(m_174 & 2)) {
        m_trailer->Remove();
    }
    g_trafficNet.ReleaseCar(this, 1);
    m_174 = 0;
}

// FUNCTION: 0x001a8c30
void CTrafficDriver::ReleaseRoute()
{
    if (m_route) {
        m_route->Unlink();
        m_route->Clear();
        g_trafficNet.FreeRoute(m_route);
        m_route = 0;
    }
    if (m_link) {
        m_link = 0;
        m_linkDist = -1.0f;
    }
}
