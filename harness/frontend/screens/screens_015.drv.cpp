// Harness driver for src/frontend/screens/screens_015.cpp (0x7B970).
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "game/input.h"
#include "common/conv.h"
#include "common/pin.h"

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
bool       g_44D127, g_44D128, g_44D129;
float      g_fe_56B530;
extern const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES];
const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES] = { 0, 1, 2, 3, 4 };
bool       g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56B530, g_44D127
void *volatile g_escape7B[] = { &g_vehicleUnlocked, &g_textBank };  // g_textBank: the game reloads it after each item store (m32)
static void (*volatile g_clob)();

void CFeFade::Reset() { char *data = (char *)this; data[0] = 0; data[4] = data[8]; g_clob(); }
// 0x17B70 CInput::AnyComboHeld: this=EDX.
bool CInput::AnyComboHeld() { g_feSink[8] = (int)this; g_clob(); return g_feSink[9] != 0; }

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
    CONV_STACK(text);
    g_feSink[3] = style + (int)this;
    g_clob();
    g_feSink[4] = (int)text;
    return true;
}
// 0xB9620: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_clob();
    m_style = (char)mode;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall SinkFast(int a, int b) { g_feSink[5] = a + b; g_clob(); }
PIN_FUNC(SinkFast);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    SinkFast(0, c);
    g_feSink[6] = a + b + (int)this;
    return true;
}
// 0xD3AF0: this=EDI.
bool C_vt_003AB4A0::Refresh()
{
    g_clob();
    g_feSink[7] = (int)m_0c;
    return true;
}

struct SClassMenu;
bool OpenClassMenu7B970(SClassMenu *screen);
char g_classMenuStorage[0x60];
extern "C" __declspec(dllexport) bool HarnessEntry()
{
    // 0x685E6: mov eax,0x55A328; call
    return OpenClassMenu7B970((SClassMenu *)g_classMenuStorage);
}
