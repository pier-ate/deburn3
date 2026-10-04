// Harness driver for src/frontend/screens/C_vt_003ABFD4.cpp.
#define SS_GLOBALS
#include "screen_standins.h"
#define P23_EF170
#include "p23_standins.h"
#include "game/savegame.h"
#include "app/feloadtask.h"

SGameOptions g_options;
signed char g_audioVolumeA, g_audioVolumeB;
float g_fe_572104[8];
void *volatile g_FD4Escape[] = { &g_options, &g_audioVolumeA, &g_audioVolumeB, g_fe_572104 };

void C_vt_003ABFD4::Slot0() { g_ssClob(); }
C_vt_003ABFD4 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    g_screen.Func_82F30((int)g_fe_572104[0]);
}
