// Harness driver for src/frontend/screens/screens_003.cpp.
#include "frontend/fescreen.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

void FeExitScreenWhenIdle();
extern "C" __declspec(dllexport) void HarnessEntry(char *mode)
{
    if (!mode[0x54]) {
        FeExitScreenWhenIdle();
        mode[0x54] = 1;
    }
}
