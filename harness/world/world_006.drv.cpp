// Harness driver for src/world/world_006.cpp.
#include "common/pin.h"
#include "world/texanim.h"
#include "render/graphicsmgr.h"

CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
int   g_sink;
// g_worldTime lives inside the object at 0x60EA00, whose address escapes. Escaping the tick
// counters too reproduces the game's reload of owner->set (esc433: with FrameHold __forceinline it also
// keeps `owner` in EDX as the game; the old EBX move was the out-of-line FrameHold call).
void *volatile harness_escape[] = { &g_worldTime, &g_graphicsManager.m_texAnimTick, &g_graphicsManager.m_texAnimPhase };

// The CRT atoi (0x243A41 = `jmp atol 0x2439E9`; esc666: the game calls atoi, not atol) is outside LTCG: keep it
// cdecl, and call through a pointer so LTCG assumes it clobbers every caller-saved register (including XMM),
// as for a real library call.
int (__cdecl *volatile g_atoiImpl)(const char *);
extern "C" int __cdecl atoi(const char *s) { return g_atoiImpl(s); }
PIN_FUNC(atoi);

struct CWorldStub
{
    char          m_pad[0x12ADB0];
    CTexAnimOwner m_texAnims;
};
CWorldStub   g_worldStub;
CTexAnimator g_animator;

extern "C" __declspec(dllexport) void HarnessEntry(CTexAnimator *a)
{
    a->Update(&g_worldStub.m_texAnims);     // 0x1AA7BC: lea ecx,[ebp+0x12ADB0]; push ecx; call
    g_sink++;
}
