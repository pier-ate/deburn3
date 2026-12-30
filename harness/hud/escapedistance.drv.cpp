// Harness driver for src/hud/escapedistance.cpp (distance widget).
#include "hud/distancewidget.h"
#include "render/graphicsmgr.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

CB3HUDEscapeDistance g_distanceWidget;       // 0x003FE410 (owned by the HUD manager TU)

// The font pointer is written elsewhere in the game, so the game reloads it after each SetText.
void *volatile harness_escape_hudFont = &g_graphicsManager.m_font;

CB3HUDComponent *g_widget = &g_distanceWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i) {
        // 0x52D02: the manager sets the init fields, then calls Init with this in ESI
        g_distanceWidget.m_active = false;
        g_distanceWidget.m_initAnchor = 7;
        g_distanceWidget.m_initFlags = 1;
        g_distanceWidget.Init();
    }
    g_widget->Update(g_dt);             // Update is only reached through the vtable
}
