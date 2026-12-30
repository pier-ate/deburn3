// Harness driver for src/hud/buttonprompt.cpp (button prompt).
#include "hud/buttonwidget.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
// esc535: the game takes &g_textBank (LoadTextBank 0x20930's out), so its load is not hoisted above the
// m_sprites[ICON] store in Update 0x51230 (esc506).
void *volatile harness_escape_textBank = &g_textBank;
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
void *volatile harness_escape_hudTextures = &g_hudTextures;   // written elsewhere in the game (wave1 rule 6)
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

CB3HUDImpactTime g_impactTimeWidget;           // 0x003FF304 (owned by the HUD manager TU)

CB3HUDComponent *g_widget = &g_impactTimeWidget;
float g_dt;

// 0x4D990 (q4x: the source calls it for its start-up object; the real body is in render/hudboostbar.cpp)
CUVRect MakeUVRect(const CVec2 &topLeft, const CVec2 &size, const CVec2 &texSize)
{
    // q9x: the real body, so that the call takes the game's registers (0x266790)
    CVec2 inv(1.0f / texSize.x, 1.0f / texSize.y);
    CUVRect r;
    r.uv0 = topLeft * inv;
    CVec2 sz = size * inv;
    r.uv1 = sz + r.uv0;
    r.uv2.x = r.uv1.x;
    r.uv2.y = r.uv0.y;
    r.uv3.x = r.uv0.x;
    r.uv3.y = r.uv1.y;
    return r;
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // Two call sites in the HUD manager (0x5335B, 0x533A2): push 0; mov eax,2; mov ecx,7;
    // mov edi,0x3FF304; call. The result is unused.
    if (i)
        g_impactTimeWidget.Init(0, 7, 2);
    else
        g_impactTimeWidget.Init(0, 7, 2);
    g_widget->Update(g_dt);             // Update is only reached through the vtable
}
