// Stand-ins for profiles.cpp's callees in other TUs (shared with game_006).
#include "../input/menuinput.game_006_standins.cpp"

// 0x17C50 CInput::UpdateRumble (src/input/menuinput.cpp has the real one)
bool CInput::UpdateRumble(char player)
{
    return RumbleSink(player, this) != 0;
}

// 0x189C0 ResetSaveFlows: no arguments, calls out.
#include "game/savegame.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_fpP)();
volatile int g_sinkP;
void ResetSaveFlows() { g_sinkP++; g_fpP(); }
// 0x18880 Start: this=EDX, name=ECX, reset=EAX, slot=EDI (shape only).
static void __fastcall StartSink(int a, CSaveJob *job) { g_sinkP = a; g_fpP(); g_sinkP = (int)job; }
PIN_FUNC(StartSink);
void CSaveJob::Start(const unsigned short *name, int resetProfile, int slot)
{
    g_sinkP = resetProfile;
    StartSink((int)name, this);
    int n = g_sinkP;
    g_fpP();
    g_sinkP = slot;
    g_sinkP = n;
    g_fpP();
    g_sinkP = slot;
    g_sinkP = n;
}
