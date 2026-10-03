// Stand-ins for the callees of src/vehicle/vehicle_012.cpp that live in other TUs.
#include "common/pin.h"
#include "core/conv.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"

struct CHudCar { void DrawTag(int idx, void *arg, int id, float scale, int zero); };
static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;
static volatile int g_sink, g_sink2;

// 0x17DF50: state=EAX, car=ECX, caller-pop.
int BreakerId(CBreakerState *state, int car)
{
    g_sink = (int)state;
    g_sink2 = car;
    g_clob(1);
    return g_sink;
}
void HudBeginBatch() { g_clob(1); }
void HudEndBatch() { g_clob(2); }
void Flush2D() { g_clob(3); }
// 0x1C82E0 and 0x1C83D0: index=ESI.
void Set2DMode(int mode)
{
    g_s = mode;
    g_clob(4);
    g_s += mode;
}
void Set2DStateB(int index)
{
    g_s = index + 1;
    g_clob(5);
    g_s += index;
}
// 0x18EF10: this=ESI, idx=EAX, four stack arguments, ret 0x10.
void CHudCar::DrawTag(int idx, void *arg, int id, float scale, int zero)
{
    CONV_STACK(arg);
    CONV_STACK(id);
    CONV_STACK(scale);
    CONV_STACK(zero);
    g_s = idx;
    g_clob(6);
    g_s += (int)this;
    g_clob(7);
    g_s += (int)this;
}
