// Stand-ins for the callees of src/vehicle/cartags.cpp that live in other TUs.
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"

struct CHudCar { void DrawTag(int idx, void *tags, int money, float scale, bool flag); };
static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;
static volatile int g_sink, g_sink2;

// 0x17DF50: state=EAX, car=ECX, caller-pop.
int CrashedCarValue(CB3CrashScore *state, int car)
{
    g_sink = (int)state;
    g_sink2 = car;
    g_clob(1);
    return g_sink;
}
// 0x1C8690: one stack argument, caller-pop.
void Set2DZTest(bool enable)
{
    CONV_STACK(enable);     // esc358: the game reads it from the stack (was EAX)
    g_s = enable;
    g_clob(6);
}
// 0x1C72F0: NEED in the game (0x1AD00 and 0x20B30 pad for it; esc160).
// esc676: HudBeginBatch = the real batch2d.cpp body (r2d6 case file).
// esc676: HudEndBatch = the real batch2d.cpp body (r2d6 case file).
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
// 0x1C82E0 and 0x1C83D0: index=ESI.
// esc676: Set2DMode = the real batch2d.cpp body (r2d6 case file).
// esc676: Set2DTextureFilter = the real batch2d.cpp body (r2d6 case file).
// 0x18EF10 CHudCar::DrawTag is now decompiled in src/vehicle/cartags.cpp (callees: cartags.p170.cpp).
