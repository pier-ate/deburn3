// Traffic driver helpers (config/tu_split.csv tu 515, 0x1A8C90-0x1A9170): reset, joining a new
// path. Placeholder names.
#include <string.h>
#include "traffic/trafficcar.h"

// FUNCTION: 0x001a8c90
// Three callers (the traffic set-up loops at 0x1A1100, 0x1A1813, 0x1A1E73).
// Matching notes: m_17a is read into a local right after the memset (esc297); the zero vector for m_60
// is formed at the top and stored late, so its XMM3 is live across the 0/-1/1 constants (esc303: also
// fixes the +0xC4/+0x11C store order); the driver must not escape g_trafficHornCycle (the pop edi
// placement before the tail stores).
void CB3TrafficVehicle::Reset()
{
    __m128 zero = _mm_setzero_ps();
    m_matrix.row[0] = g_vecX;
    m_matrix.row[1] = g_vecY;
    m_matrix.row[2] = g_vecZ;
    m_matrix.row[3] = g_vecOrigin;
    m_route = 0;
    m_link = 0;
    m_speed = 0.0f;
    m_linkDist = -1.0f;
    memset(&m_matrix, 0, 0x80);
    unsigned char f = m_17a;
    m_c8 = 0;
    m_blink = 0;
    m_17b = 0;
    m_index = 0;
    m_hornState = 0;
    m_16c = 0;
    m_type = 0;
    m_c9 = 0;
    m_10c = 0;
    m_trailer = 0;
    m_body = 0;
    m_108 = 0;
    m_174 = 0;
    m_bc = 0.0f;
    m_c0 = 1.0f;
    m_b4 = 0.0f;
    m_b8 = 1.0f;
    m_128 = 0.0f;
    m_12c = 0.0f;
    m_130 = 0.0f;
    m_120 = 0.0f;
    m_dodgeTime = 1.0f;
    m_13c = 0.0f;
    m_hornRacer = -1;
    for (int t = 0; t < 3; t++)
        (&m_blinkTime)[t] = -1.0f;
    m_14c = 0.0f;
    m_150 = 0.0f;
    m_154 = 0.0f;
    m_158 = 0.0f;
    m_15c = 0.0f;
    m_168 = 0.0f;
    m_pos = 0.0f;
    m_nextScan = 0.0f;
    m_134 = 0.0f;
    m_138 = 0.0f;
    m_17a = f | 1;
    m_60.v = zero;
    for (int i = 0; i < TRAFFIC_MAX_RACERS; i++)
        m_racerAhead[i] = 0.0f;
    m_176 = 0;
    m_171 = 0;
    m_hornStep = 0;
    m_hornCycle = 0;
    g_trafficHornCycle = 0;
}

// FUNCTION: 0x001a8e80
// Caller 0x1A8FCE (0x1A8EE0). Looks for the next link; when it finds one and the route asked for
// it, clears the request.
void CB3TrafficVehicle::TryLink()
{
    bool pending = (m_route->m_flags >> 2) & 1;
    if (m_route->FindLink(&m_link, &m_linkDist, &m_pos, m_route->m_4c, pending) && pending) {
        m_route->m_48 = 0;
        m_route->m_flags &= ~ROUTEFLAG_PENDING;
    }
}

// FUNCTION: 0x001a8ee0
// Caller 0x1A6DDD (0x1A6B40). While joining a path: slow down behind the car already on it, or
// switch over once past the join point. Otherwise looks for the next link and sets the indicators.
void CB3TrafficVehicle::UpdateLink()
{
    CTrafficPath *link = m_link;
    if (link) {
        CTrafficRoute *route = m_route;
        if (route->m_30 >= m_pos) {
            EnterLink(link, m_linkDist);
            if (m_route->m_state == 6 || m_route->m_state == 7)
                m_route->m_state = 1;
        } else {
            unsigned char laneCarId = g_laneCars[link->laneBase + (unsigned short)m_linkDist];
            CTrafficCar *carAhead;
            if (laneCarId != TRAFFICCAR_NONE)
                carAhead = GetTrafficCar(GetTrafficCar(laneCarId)->ahead);
            else
                carAhead = GetTrafficCar(link->firstCar);
            if (!carAhead)
                return;
            float gap = m_linkDist - carAhead->pathParam;
            if (gap < 3.0f) {
                if (m_pos - route->m_30 > gap)
                    route->m_state = 6;
                else
                    route->m_state = 7;
            }
        }
    } else if (m_route->m_48 > 0) {
        TryLink();
        if (m_link && m_route->m_48 > 0)
            m_route->m_48--;
        if (!g_trafficNoBlink) {
            if (m_route->m_4c)
                m_blink |= 1;
            else
                m_blink |= 4;
            if (m_blinkTime < 0.0f)
                m_blinkTime = 0.0f;
        }
    }
}

// FUNCTION: 0x001a9040
// Moves the vehicle onto `link` at parameter `dist`, with a random lateral offset.
void CB3TrafficVehicle::EnterLink(CTrafficPath *link, float dist)
{
    float offset = (float)((int)(g_trafficRandom.Int() % 1000) - 500) * 0.0002f + 0.5f;
    unsigned char ahead = m_route->m_45;
    if (ahead != TRAFFICCAR_NONE) {
        CTrafficRoute *car = TrafficRoute(ahead);
        if (car->m_owner == TRAFFICCAR_NONE) {
            if (m_trailer && !g_trafficFrozen)
                car->m_owner = m_trailer->m_index;
            else
                car->m_owner = m_index;
        }
    }
    m_route->Clear();
    m_route->Place(link, dist, offset, 1);
    m_route->GetFrame(m_route->m_30, &g_trafficFrames[m_route->m_49]);
    bool scripted = (m_174 >> 2) & 1;
    m_route->Attach(link, scripted, false);
    m_link = 0;
    m_linkDist = 0.0f;
    m_route->m_flags &= ~ROUTEFLAG_PENDING;
}
