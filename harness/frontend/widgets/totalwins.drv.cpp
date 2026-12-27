// Harness driver for src/frontend/widgets/totalwins.cpp.
#include "frontend/widgets/w3b_feheap.h"     // FeFree inline, as the game inlines it here
#include "frontend/fecommon.h"
#include "frontend/totalwins.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

void CB3MultiplayerWinsComponent::UpdateFrame(int arg) {}
CB3MultiplayerWinsComponent g_w580;

static CVec2 *volatile g_al580;
static __declspec(noinline) void LayoutCaller(CB3MultiplayerWinsComponent *w)
{
    CVec2 al_v(1.0f, 2.0f);
    g_al580 = &al_v;
    w->LayoutTexts();
}

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    static const CVec2f a = { 1.0f, 2.0f }, b = { 3.0f, 4.0f };
    w->Release();
    g_w580.Setup(&a, &b);
    // esc510: no second (LayoutCaller) call site: Setup 0xCD350 is the game's only caller (0xCD54B).
}
