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
// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    // h3s: no pin on colour, as in src (0xCB5F0 68 -> 62: its colour locals do not escape); h5w: nor on pos (33 -> 31)
    CONV_STACK_THIS(); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_feSink[14] = (int)text;
    g_feSink[15] = (int)pivot;
    g_feClob();
    this->pos = *pos;
    this->colour = *colour;
}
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
