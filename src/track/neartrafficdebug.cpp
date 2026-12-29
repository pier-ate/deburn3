// Draws the traffic near the first racer, for debugging: the racer's collision box in green and, in red, the box of every traffic
// car that the traffic update found within 16 m of it (g_nearTraffic, at most 8), made larger by g_nearTrafficMargin on each side:
// that far a near miss reaches (score/score.cpp). A box is four lines round the car at the height of its origin, and tilts with it.
#include "core/matrix.h"
#include "assets/hulldebug.h"           // CLine3D, CColourF
#include "game/racers.h"
#include "traffic/trafficcar.h"

// FUNCTION: 0x0002c140
// Must stay: the block around the racer's box, and `count` read before corner[3].z is set.
// Called from CAppState::DrawDebug (0x13FB0) when the app's debug flag at +0x25F0 is set.
void DrawNearTrafficBounds()
{
    CColourF red = { 1.0f, 0.0f, 0.0f, 1.0f };
    CVec4 corner[4];
    CLine3D line;
    int count;
    {
    CColourF green = { 0.0f, 1.0f, 0.0f, 1.0f };
    CVec4 p[4];
    CRacer *car = g_raceState.racers[0];
    corner[0].x = car->Definition().model->boxMax.x;
    corner[0].y = 0.0f;
    corner[0].z = car->Definition().model->boxMax.z;
    corner[1].x = car->Definition().model->boxMax.x;
    corner[1].y = 0.0f;
    corner[1].z = car->Definition().model->boxMin.z;
    corner[2].x = car->Definition().model->boxMin.x;
    corner[2].y = 0.0f;
    corner[2].z = car->Definition().model->boxMin.z;
    corner[3].x = car->Definition().model->boxMin.x;
    corner[3].y = 0.0f;
    count = g_numNearTraffic[0];
    corner[3].z = car->Definition().model->boxMax.z;
    p[0] = TransformPoint(car->Matrix(), corner[0]);
    p[1] = TransformPoint(car->Matrix(), corner[1]);
    p[2] = TransformPoint(car->Matrix(), corner[2]);
    p[3] = TransformPoint(car->Matrix(), corner[3]);
    line.a = p[0]; line.b = p[1]; line.Draw(&green);
    line.a = p[1]; line.b = p[2]; line.Draw(&green);
    line.a = p[2]; line.b = p[3]; line.Draw(&green);
    line.a = p[3]; line.b = p[0]; line.Draw(&green);
    }

    for (int i = 0; i < count; i++) {
        CB3TrafficVehicle *vehicle = &g_trafficDrivers[g_nearTraffic[0][i]];
        SCarPartModel *body = vehicle->m_body;
        corner[0].x = body->boxMax.x + g_nearTrafficMargin;
        corner[0].y = 0.0f;
        corner[0].z = body->boxMax.z + g_nearTrafficMargin;
        corner[1].x = body->boxMax.x + g_nearTrafficMargin;
        corner[1].y = 0.0f;
        corner[1].z = body->boxMin.z - g_nearTrafficMargin;
        corner[2].x = body->boxMin.x - g_nearTrafficMargin;
        corner[2].y = 0.0f;
        corner[2].z = body->boxMin.z - g_nearTrafficMargin;
        corner[3].x = body->boxMin.x - g_nearTrafficMargin;
        corner[3].y = 0.0f;
        corner[3].z = body->boxMax.z + g_nearTrafficMargin;
        CVec4 q0 = TransformPoint(vehicle->m_matrix, corner[0]);
        CVec4 q1 = TransformPoint(vehicle->m_matrix, corner[1]);
        CVec4 q2 = TransformPoint(vehicle->m_matrix, corner[2]);
        CVec4 q3 = TransformPoint(vehicle->m_matrix, corner[3]);
        line.a = q0; line.b = q1; line.Draw(&red);
        line.a = q1; line.b = q2; line.Draw(&red);
        line.a = q2; line.b = q3; line.Draw(&red);
        line.a = q3; line.b = q0; line.Draw(&red);
    }
}
