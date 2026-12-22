// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB5C0.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#define FE_SETUPTEXT
#include "widget_standins.h"
#include "fe_setimage.h"
#include "game/eventrequest.h"
#include "core/textbank.h"
#include "../../../src/frontend/widgets/widgets_001.cpp"        // matched 0xB52A0 CFeBarSprite::Setup

// Globals and stand-ins for Func_CB5F0 (0xCB5F0).
CFeFade g_feFade;                       // 0x00557880
CVec4 g_feTextColour, g_feTextColour2;  // 0x005578C0, 0x005578D0
char g_feCameraTarget[16];              // 0x00557990
void DrawFeColouredQuad(const CVec2 *, const CVec2 *, int, const CVec4 *) { g_feClob(); }
void DrawFeSolidQuad(const CVec4 *, const CVec2 *, const CVec2 *, int) { g_feClob(); }   // game order (esc100)
CVec4 g_feListColour;                   // 0x00557980
CVec2 g_fePivotHalf;                    // 0x004075D0
CFeUVRect g_feIconUVs[16];              // 0x005576B0
CTextBank *g_textBank;                  // 0x004D532C
CCarSlots g_carSlots;                   // 0x00464018
// h6w: 0xF68E0 CFeSprite::SetText = the real body (0xCB5F0 31 -> MATCH: a stand-in took pos in EDI, the real one on the
// stack, which decides the text block's schedule). What render_004.cpp needs beyond it stays unresolved.
#include "../../../src/frontend/render/render_004.cpp"
void Draw2DSprite(CFeSprite *spr, void *ctx) { spr->time = 5.0f; }
void *volatile g_cb5f0Escape[] = { &g_feListColour, &g_fePivotHalf, g_feIconUVs, &g_textBank, &g_carSlots };

bool g_race2E1EE;                       // 0x004D538E
C_vt_003AB5C0 g_widget;
CFeListPos    g_list;

extern "C" __declspec(dllexport) void HarnessEntry(CFeListPos *list)
{
    CFeWidget *w = &g_widget;
    w->Release();
    if (list->Prev())                   // 0x8E13B: this in ECX
        g_feClob();
    if (g_list.Next())                  // 0x7A494: this in EAX
        g_feClob();
    if (g_widget.Func_CB5F0(1))         // 0x778FF: push 1; mov ebx,&g_widgetMgr.m_w0F08
        g_feClob();
}
