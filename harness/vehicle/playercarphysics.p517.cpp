// p517_mix stand-ins for the callees of CPlayerCar::Func_11ECF0 (0x11ECF0) that live in other TUs.
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "core/conv.h"
#include "traffic/carview.h"

static void (*volatile g_fp517)();
static volatile int g_s517a, g_s517b, g_s517c, g_s517d;

// 0x121560: this=ESI, boost=EDI, pedal/wheel/autoBox on the stack, ret 0xC, result in ST0.
float CGearbox::Step(float pedal, float wheel, int boost, int autoBox)     // m16v: parameter order, see carview.h
{
    CONV_STACK(pedal);
    CONV_STACK(wheel);
    CONV_STACK(autoBox);
    // esc218: this used more often than boost after the calls, so this takes ESI and boost EDI (as the game);
    // the earlier body left this on the stack (ret 0x10).
    g_fp517();
    g_s517c = (int)this;
    g_s517a = boost;
    g_fp517();
    g_s517d = (int)this;
    g_s517b = boost;
    g_fp517();
    g_s517c = (int)this;
    m_engineSpeed = pedal + wheel + (float)autoBox;
    return (float)(unsigned int)m_engineSpeed * 1.0f;    // w49e: an x87 result like the game's (an unsigned -> float conversion stays in ST0)
}

// 0x197AD0: progress=EDI.
struct CRaceProgress;
void HandleBoostStart(CRaceProgress *p)
{
    int v = g_s517a;                    // takes ESI so p lands in EDI (as the game)
    g_fp517();
    g_s517c = *(int *)p + v;
    g_s517d = *((int *)p + 1) + v;
}
