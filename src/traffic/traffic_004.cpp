// Traffic driver helpers (config/tu_split.csv tu 515, 0x1A8C90-0x1A9170). Placeholder names.
// Decompiled so far: TryLink. Not yet: 0x1A8C90 (reset, memset + ~70 stores), 0x1A8EE0 (update,
// caller of TryLink), 0x1A9040 (lane change with the inline RNG at 0x649B28).
#include "traffic/trafficcar.h"

// FUNCTION: 0x001a8e80
// Caller 0x1A8FCE (0x1A8EE0). Looks for the next link; when it finds one and the route asked for
// it, clears the request.
void CTrafficDriver::TryLink()
{
    bool pending = (m_route->m_flags >> 2) & 1;
    if (m_route->FindLink(&m_link, &m_linkDist, &m_pos, m_route->m_4c, pending) && pending) {
        m_route->m_48 = 0;
        m_route->m_flags &= ~ROUTEFLAG_PENDING;
    }
}
