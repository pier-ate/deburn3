// Harness driver for src/render/glowstates.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// 0x17F991: Begin; three pool draws (0x42BC0, cdecl); End at 0x17F9BC.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "rw/rwcore.h"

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


// Address-taken so the real lib keeps its standard (stack) conventions, as in the full program.
#include <xtl.h>
extern "C" __declspec(dllexport) void *g_keepD3D[] = { (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShader };

// The full program takes the dirty-flag word's address (lib code), so the inlined SetTransform's
// rep movsd into the device may alias it and the flag load stays after the copy (0x43252).
extern "C" DWORD D3D__DirtyFlags;
void *volatile harness_escape_d3d[] = { (void *)&D3D__DirtyFlags };
