// Harness driver for src/render/render_020.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// 0x17F840: DrawSparks(pool) for 4 pools (stride 0xE150), then EndSparks.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
extern const float g_k3A5600 = 0.8f;        // 0x003A5600 (rdataconst.h)
#include "render/sparkpool.h"
#include "common/pin.h"
#include <xtl.h>

// The game calls DrawSparks with a plain cdecl push (0x17F850) and it reuses its argument slot as a
// local, so its convention is fixed: pinned here (the real reason, e.g. a function-pointer use, is
// not known).
PIN_FUNC(DrawSparks);

struct CSparkSet { char pad[0x1890]; struct { CSparkPool pool; char pad[0xE150 - sizeof(CSparkPool)]; } pools[4]; };
CSparkSet g_set;

// Stand-in for 0x44170: keeps the pool live across calls (the real one uses ESI/EDI and calls
// D3D's push-buffer helpers), so LTCG passes it in a callee-saved register. (The real body in
// render_020.cpp is B3_MVP/B3_FINAL_DRAFTS only: see the note there.)
void (*g_pushHook)(int);
int g_sinkA, g_sinkB;
void DrawSparkList(CSparkPool *pool)
{
    g_pushHook(0x1908);
    for (int i = 0; i < 4; i++) {
        g_sinkA += pool->blocks[i].spark[0].landVelY > 0.0f;
        g_pushHook(pool->next + i);
        g_sinkB = pool->blocks[i + 1].spark[1].landY > 0.0f;
    }
}

void BeginSparks();

// D3D__DirtyFlags is address-taken in the full program: escaped here, or LTCG hoists the inlined
// SetTransform's flag load above the rep movsd (same fix as BeginShapeParticles 0x43020).
extern "C" DWORD D3D__DirtyFlags;
void *volatile harness_escape_d3d[] = { (void *)&D3D__DirtyFlags };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BeginSparks();
    for (int i = 0; i < 4; i++)
        DrawSparks(&g_set.pools[i].pool);
    EndSparks();
}

// Address-taken so the real lib keeps its standard (stack) conventions, as in the full program.
#include <xtl.h>
extern "C" __declspec(dllexport) void *g_keepD3D[] = { (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShader };
