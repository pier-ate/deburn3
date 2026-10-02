// Harness driver for src/frontend/screens/screens_007.cpp (and screens_003.cpp).
#include "frontend/fescreen.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

void FeExitScreen();
void FeExitScreenWhenIdle();
extern "C" __declspec(dllexport) void HarnessEntry(char *mode)
{
    // 0x2628C / 0x2A5C2: called from game-mode code, then a flag is set on the mode.
    if (!mode[0x54]) {
        FeExitScreen();
        mode[0x54] = 1;
    }
}
