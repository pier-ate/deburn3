// Harness driver for src/ai/C_vt_003A964C.cpp. OnMessage is virtual (thiscall, ret 0x10); the
// vtable needs the class constructed somewhere. Stand-ins for the owner's callees.
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "common/conv.h"

extern const float g_k384208 = 1.5258789e-05f;   // 0x00384208 (core/rdataconst.h)

class C_vt_003A964C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    float m_time, m_wait;
};

C_vt_003A964C g_state;
CRaceState g_raceState;                 // 0x0073A184
CRacerSlot g_racerSlots[6];             // 0x0064B380
float      g_raceFrameTime;             // 0x004D53B0 (inside g_game)
void *volatile g_pins[] = { &g_raceFrameTime, &g_raceState };

static void (*volatile g_fp)();
volatile int g_sink;

// 0x167CE0: this in ESI (arrives directly), what on the stack, ret 4.
void CPlayerFlow::Func_167CE0(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink = m_b70;
    g_sink = m_b80 + what;
}

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int ctx, int a, int b)
{
    CState *s = &g_state;
    s->OnMessage(msg, ctx, a, b);
}
