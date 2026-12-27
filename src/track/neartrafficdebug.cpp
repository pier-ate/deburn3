// Draws the traffic near the first racer, for debugging: the racer's collision box in green and, in red, the box of every traffic
// car that the traffic update found within 4 m of it (g_nearTraffic), made smaller by g_nearTrafficMargin.
#include "core/matrix.h"
#include "assets/skeldebug.h"           // CLine3D, CColourF
#include "game/racers.h"
#include "traffic/trafficcar.h"

// FUNCTION: 0x0002c140
// Must stay: the block around the racer's box, and `count` read before corner[3].z is set.
// Called from the main loop (0x1400F) when the app's debug flag at +0x25F0 is set.
void DrawNearTrafficBounds()
{
    CColourF red = { 1.0f, 0.0f, 0.0f, 1.0f };
    CVec4 corner[4];
    CLine3D line;
    int count;
    {
    CColourF green = { 0.0f, 1.0f, 0.0f, 1.0f };
    CVec4 p[4];
    CTrafficBoundsView *car = (CTrafficBoundsView *)g_raceState.racers[0];
    corner[0].x = car->body->boxMin.x;
    corner[0].y = 0.0f;
    corner[0].z = car->body->boxMin.z;
    corner[1].x = car->body->boxMin.x;
    corner[1].y = 0.0f;
    corner[1].z = car->body->boxMax.z;
    corner[2].x = car->body->boxMax.x;
    corner[2].y = 0.0f;
    corner[2].z = car->body->boxMax.z;
    corner[3].x = car->body->boxMax.x;
    corner[3].y = 0.0f;
    count = g_numNearTraffic[0];
    corner[3].z = car->body->boxMin.z;
    p[0] = TransformPoint(car->world, corner[0]);
    p[1] = TransformPoint(car->world, corner[1]);
    p[2] = TransformPoint(car->world, corner[2]);
    p[3] = TransformPoint(car->world, corner[3]);
    line.a = p[0]; line.b = p[1]; line.Draw(&green);
    line.a = p[1]; line.b = p[2]; line.Draw(&green);
    line.a = p[2]; line.b = p[3]; line.Draw(&green);
    line.a = p[3]; line.b = p[0]; line.Draw(&green);
    }

    for (int i = 0; i < count; i++) {
        CB3TrafficVehicle *d = &g_trafficDrivers[g_nearTraffic[0][i]];
        CTrafficBody *body = d->m_body;
        corner[0].x = body->boxMin.x + g_nearTrafficMargin;
        corner[0].y = 0.0f;
        corner[0].z = body->boxMin.z + g_nearTrafficMargin;
        corner[1].x = body->boxMin.x + g_nearTrafficMargin;
        corner[1].y = 0.0f;
        corner[1].z = body->boxMax.z - g_nearTrafficMargin;
        corner[2].x = body->boxMax.x - g_nearTrafficMargin;
        corner[2].y = 0.0f;
        corner[2].z = body->boxMax.z - g_nearTrafficMargin;
        corner[3].x = body->boxMax.x - g_nearTrafficMargin;
        corner[3].y = 0.0f;
        corner[3].z = body->boxMin.z + g_nearTrafficMargin;
        CVec4 q0 = TransformPoint(d->m_matrix, corner[0]);
        CVec4 q1 = TransformPoint(d->m_matrix, corner[1]);
        CVec4 q2 = TransformPoint(d->m_matrix, corner[2]);
        CVec4 q3 = TransformPoint(d->m_matrix, corner[3]);
        line.a = q0; line.b = q1; line.Draw(&red);
        line.a = q1; line.b = q2; line.Draw(&red);
        line.a = q2; line.b = q3; line.Draw(&red);
        line.a = q3; line.b = q0; line.Draw(&red);
    }
}
