// Traffic-proximity debug drawing (config/tu_split.csv tu 49, 0x2C140-0x2C640).
//
// Despite the provisional path this is not track code: the only function draws the first racer's
// collision box in green and, in red, the box of every traffic car the traffic update found within
// 4 m of that racer (traffic_003's g_nearTraffic lists), inset by g_nearTrafficMargin.
#include "core/matrix.h"
#include "assets/skeldebug.h"           // CLine3D, CColourF
#include "game/racers.h"
#include "traffic/trafficcar.h"

// FUNCTION: 0x0002c140  (esc674 MATCH 140 -> 0: the harness links the real CLine3D::Draw (track_001.line3d.cpp; 140 -> 6, the whole-program score) and `count` is read before corner[3].z is stored (6 -> 0); the notes below were taken against the old Draw stand-in; history: esc509 155 -> 140: the driver's CLine3D::Draw stand-in holds a counter across its calls (the real body's own ESI local), so `this` goes to EDI as in the game (conv DIFF(regs) esi -> SAME); left: red's slot (game 0x90, above corner; all 24 orders of the four outer declarations give 140, red inside the loop 176) and the 1.0-before-0.0 colour stores; older: the out-of-line TransformPoint for the racer's box and the inlined loop copies are reproduced by the driver's inlining budget (HARNESS-LINK /d2:-inlT55, esc9; the harness default inlines all eight); esc436: the driver's CLine3D::Draw stand-in now lets `this` escape (it never read a/b, so LTCG dropped every line copy and p[]: 309 -> 180), and the racer-box part is its own block (green and p[] closed before the loop: the game's loop puts q1 in green's slot; frame 0x114 = game, 180 -> 155); left: frame order (game low->high: line 0x10, green 0x30, corner 0x40, red 0x90; ours puts red at the bottom), the 0.0/1.0 colour store order, car->world in ESI (game EDI); tried: red declared after the block (208), line/corner/red declaration order (155))
// esc669: 140, no change from renaming red / green / corner / line (8 names: identifiers do not move slots
// here, unlike 0x114270 whose locals reach an inlined __asm helper). The game stores both colours' 1.0 fields
// first (red.r, red.a, green.g, green.a) and their four 0.0 fields after the corner stores, next to the first
// TransformPoint call: the two colours are initialised together at the top, by something other than our two
// aggregate initialisers (ours stores each colour's four fields in order).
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
