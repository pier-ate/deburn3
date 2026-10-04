// Harness driver for src/render/render_009.cpp (run with d3d.standins.cpp).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "render/lightvolume.h"
#include "common/pin.h"

CLightVolume g_lightVolume;             // 0x00549E50
CLightBox *g_box;
float g_worldTime;
void *g_vb;
int *g_type;
float g_f[3];
bool g_rotate;
int g_mode;

// 0x393C0 stand-in: this in EAX (used first), type in ESI (used twice after a call, never written).
static void (*volatile g_typeHook)(int);
void CLightVolume::SetType(int *t)
{
    this->type = t;
    g_typeHook(0);
    g_typeHook(*t);
    g_typeHook(t[1]);
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x1ACEA9: mov eax, 0x549E50 (box in ECX)
    g_lightVolume.SetBox(*g_box);
    // 0x1ADC76: mov edi, 0x549E50; vb in EAX, mode in ECX (0), rotate in BL, five pushes.
    g_lightVolume.Setup(g_vb, 0, *g_box, g_type, g_f[0], g_f[1], g_f[2], g_rotate);
}

// The game's d3d8ltcg copy keeps the stack convention (address taken somewhere): take it here too.
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetStreamSource };
