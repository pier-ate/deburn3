// Harness driver for src/track/track_001.cpp. The only caller is the main loop at 0x1400F
// (`mov al,[edi+0x25F0]; test al,al; je; call 0x2C140`).
#include "core/matrix.h"
#include "assets/skeldebug.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "common/conv.h"

static void (*volatile g_fp)();
static volatile int g_lineSink;
static CLine3D *volatile g_linePtr;
static int g_lineCount;

CRaceState     g_raceState;
CB3TrafficVehicle g_trafficDrivers[254];
unsigned char  g_nearTraffic[TRAFFIC_MAX_RACERS][8];
unsigned char  g_numNearTraffic[TRAFFIC_MAX_RACERS];
float          g_nearTrafficMargin = 2.0f;

// 0x14090: this=EDI (used after calls, never written), colour on the stack, ret 4. The real one
// uses ESI for a local of its own.
void CLine3D::Draw(const CColourF *colour)
{
    CONV_STACK(colour);
    g_lineSink = (int)colour;
    for (int k = g_lineCount; k < 3; k++)   // esc509: a counter live across the calls takes ESI (the real body's own ESI local), leaving EDI to `this` as in the game
        g_fp();
    a.x = b.y;
    g_fp();
    b.x = a.y;
    g_linePtr = this;       // esc436: the real Draw reads a and b; without the escape LTCG drops the line copies (and p[])
}

struct CApp { char pad[0x25F0]; bool drawNearTraffic; };

extern "C" __declspec(dllexport) void HarnessEntry(CApp *app)
{
    if (app->drawNearTraffic)
        DrawNearTrafficBounds();
    g_fp();
}

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls TransformPoint 0x13CA0 out of line for the racer box, inlined in the loop (0x2C140);
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
