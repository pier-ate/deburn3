// Harness driver for src/hud/takedowns.cpp (award counter widget, empty widget).
#include "hud/takedownswidget.h"
#include "render/graphicsmgr.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

// The static widget objects (owned by the HUD manager TU).
CB3HUDTakedowns g_takedownsWidget0;          // 0x003FDE70
CB3HUDTakedowns g_takedownsWidget1;          // 0x003FEEE8
CBlankWidget  g_blankWidget;            // 0x003FE460

CB3HUDComponent *g_widgets[2] = { &g_takedownsWidget0, &g_takedownsWidget1 };
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    switch (i) {
    case 0: g_takedownsWidget0.Init(0, 1, 1, false); break;   // 0x52EB5: eax=1; push 0; ecx=eax; edx=0
    case 1: g_takedownsWidget1.Init(1, 1, 1, false); break;   // 0x532B4: edx=eax=1
    case 2: g_blankWidget.Init(5, 1, 0); break;            // 0x52D7B: push 0; eax=1; ecx=5
    case 3: g_blankWidget.Init(5, 1, 0); break;
    }
    g_widgets[i & 1]->Update(g_dt);     // Update is only reached through the vtable
}
class CGtTexture **volatile g_escape46469C = g_feSharedIconTextures;
bool *volatile g_escapeWideBar = &g_graphicsManager.m_splitSideBySide;
