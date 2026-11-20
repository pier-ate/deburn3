// Harness driver for src/render/render_020.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// 0x17F840: DrawSparks(pool) for 4 pools (stride 0xE150), then EndSparks.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED /d2:"-inlT56 -inlfcsw20"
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

// g10: DrawSparkList 0x44170 is the real body (render_020.cpp). The game calls D3DDevice_BeginPush 0x351C20
// out of line (`push 0x1908; call`); the small harness module would inline the library's CIL body, so the
// link uses the game's inline thresholds (/d2 above) and takes BeginPush's address (g_keepD3D: declared
// convention, not esc75's custom `esi = count + 1`).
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
extern "C" __declspec(dllexport) void *g_keepD3D[] = { (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShader, (void *)D3DDevice_BeginPush };
