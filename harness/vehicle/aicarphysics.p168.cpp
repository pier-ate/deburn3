// Stand-ins for the callees of 0x105AA0 / 0x106370 (p168_veh).
#include "common/pin.h"
#include "core/conv.h"
#include "common/xmmparam.h"
#include "vehicle/playercar.h"
#include "vehicle/raceposition.h"
#include "traffic/carview.h"

static volatile int g_p168;
static void P168Sink() { g_p168++; }
static void (*volatile g_p168fp)() = P168Sink;
static volatile float g_p168a, g_p168b;

// 0x125D70: three stack arguments, ret 0xC.
bool __stdcall IsTouchingLevelSurface(CCarView *car, bool flag, float limit)
{
    CONV_STACK(car);
    CONV_STACK(flag);
    CONV_STACK(limit);
    g_p168 = (int)car + flag;
    g_p168a = limit;
    g_p168fp();
    return g_p168 != 0;
}
// 0x120470: this=ECX, v=EAX.
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    g_p168 = (int)v.x << (int)this;
    g_p168fp();
}
// 0x121B50: this=ECX, x=XMM2, y on the stack, ret 4, returns EAX.
int CGearbox::Select(float a, float b, float x, volatile float y)     // esc230: was SelectGear
{
    g_p168 <<= (int)this;
    g_p168a = x;
    XmmBusy2();
    g_p168b = x;
    g_p168 += (int)y;
    g_p168fp();
    return g_p168;
}
// 0x194200: b=ECX, a=EDX, leaf.
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a)
{
    if (a->state == 3 && b->state == 3)
        return a->rank < b->rank;
    return a->lap > b->lap;
}
PIN_FUNC(RaceProgressAhead);
static int g_p168fsA, g_p168fsB;
static void __fastcall P168FSink(const void *x, const void *y) { g_p168fsA = (int)x; g_p168fsB = (int)y; }
PIN_FUNC(P168FSink);
bool CRaceProgress::IsAheadOf(const CRaceProgress *b) const
{
    P168FSink(b, this);
    if (state == 3 && b->state == 3)
        return rank < b->rank;
    return lap > b->lap;
}
