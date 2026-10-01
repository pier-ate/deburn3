// Harness driver for src/render/render_018.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// 0x17F991: Begin; three pool draws (0x42BC0, cdecl); End at 0x17F9BC.
#include "rw/rwcore_min.h"

void BeginShapeParticles();
void EndShapeParticles();
void (*g_drawHook)(int);

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BeginShapeParticles();
    for (int i = 0; i < 3; i++)
        g_drawHook(i);
    EndShapeParticles();
}

