// Harness driver for src/race/replaycamerastate.cpp. OnMessage is virtual (thiscall, ret 0x10); the
// vtable needs the class constructed somewhere. Stand-ins for the owner's callees.
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "common/conv.h"

extern const float g_k384208 = 1.5258789e-05f;   // 0x00384208 (core/rdataconst.h)

#include "race/flowstates.h"

CB3PlayerCameraStateReplay g_state;
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0 (inside g_game)
void *volatile g_pins[] = { &g_raceFrameTime, &g_raceState };

static void (*volatile g_fp)();
volatile int g_sink;

// 0x167CE0: this in ESI (arrives directly), what on the stack, ret 4.
void CB3PlayerCameraManager::SetActiveBehaviour(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink = m_trackSideRacer;
    g_sink = m_trackSideMode + what;
}

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int ctx, int a, int b)
{
    CState *s = &g_state;
    s->OnMessage(msg, ctx, a, b);
}
