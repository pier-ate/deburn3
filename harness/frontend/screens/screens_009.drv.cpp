// Harness driver for src/frontend/screens/screens_009.cpp.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"

// g_screenMgr / g_widgetMgr are owned by screenmgr.cpp / widgetmgr.cpp: alias them to storage.
extern "C" char g_screenMgrStorage[0xDD70];
extern "C" char g_widgetMgrStorage[0x7640];
char g_screenMgrStorage[0xDD70];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

CFeFade    g_feFade;
void      *g_feCurrentScreen;
float      g_feScreenTimer;
int        g_feScreenPhase;
bool       g_feFlag_55927D;
bool       g_feFlag_55927F;
CB3Game   g_game;                      // 0x004A71A0 (input at +0x706C)
CTextBank *g_textBank;
int        g_feSink[16];

// Stand-ins for the widget methods (src/frontend/widgets/ TUs).
void CFeFade::Reset() { char *data = (char *)this; data[0] = 0; data[4] = data[8]; }

// 0xF0EA0: this ESI, flag CL, eight stack arguments.
void CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, short *cursor, CMenuItem *items,
                          bool flag, float width)
{
    float *p = &x;
    g_feSink[0] = (int)(p[0] + y + itemH + gap + width);
    g_feSink[1] = *cursor;
    g_feSink[2] = (int)items;
    m_data[0] = flag;
}

// 0xC9240: this ECX, style EAX, text on the stack.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    g_feSink[3] = style;
    g_feSink[4] = (int)text;
    g_feSink[5] = (int)this;
    return true;
}

// 0xB9620: this and mode on the stack.
bool CB3BackgroundComponent::Open(int mode)
{
    m_style = (char)mode;
    return true;
}

// 0xD4700: this, a, b on the stack, c in EDX.
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    g_feSink[6] = a + b + c + m_data[0];
    return true;
}

// 0xD3AF0: this EDI.
bool C_vt_003AB4A0::Refresh()
{
    *(char *)&m_0c = 0;                 // W3A: was m_data[0] (C_vt_003AB4A0 now has named fields)
    return true;
}

// Callers like 0x6A0A0: set the cursor, then tail-jump with this in EAX.
extern "C" __declspec(dllexport) bool HarnessEntry(int n)
{
    if (n == 1) {
        g_screenMgr.m_s0214.m_cursor = 3;
        return g_screenMgr.m_s0214.Activate();
    }
    g_screenMgr.m_s0214.m_cursor = 2;
    return g_screenMgr.m_s0214.Activate();
}
