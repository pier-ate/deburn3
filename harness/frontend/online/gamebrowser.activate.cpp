// Stand-ins for the callees of 0xA9590 CB3OnlineOptimatchMenuPage::Activate (p454_fe); copied from
// joingame.enter.cpp (the same callees with the same conventions).
#include "core/inobject.h"
#include "frontend/online/gamebrowser.h"
#include "frontend/online/onlinefe.h"
#include "frontend/widgetmgr.h"
#include "frontend/helpbar.h"
#include "frontend/felist.h"
#include "frontend/screenmgr.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_acClob)();
static volatile int g_acSink[32];
static volatile float g_acF[4];
static void *volatile g_acEsc[8];
static CVec4 *volatile g_acV16;

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_acEscape[] = { &g_frontEndShared.m_strings.m_next, &g_singleHelp };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4 (EBP frame, 8-aligned).
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_acSink[3] = style;
    g_acSink[4] = (int)this;
    g_acClob();
    g_acSink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8 (`and esp,-16` frame).
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    g_acV16 = &v16;
    g_acClob();
    m_style = (char)mode;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall AcSinkFast(int a, int b) { g_acSink[9] = a + b; g_acClob(); }
PIN_FUNC(AcSinkFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    AcSinkFast(0, c);
    g_acSink[10] = a + b + (int)this;
    return true;
}
// 0xD3AF0: this=EDI (EBP frame, 8-aligned).
bool CB3PromptBarComponent::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_acSink[g_acSink[6]];
    g_acClob();
    p[0] = (int)m_upperPanel;
    g_acClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}
// 0xCD7F0: this=ECX (kept), calls out (EBP frame, 8-aligned).
struct CAcPinned { __declspec(noinline) void Touch() { g_acSink[11] = (int)this; g_acClob(); } };
typedef void (CAcPinned::*PFN_AcTouch)();
PIN_METHOD(CAcPinned, Touch, PFN_AcTouch);
bool CB3OnScreenKeyboardComponent::Prepare() { ALIGN_NEED(); ((CAcPinned *)this)->Touch(); g_acSink[12] = 1; return true; }
// 0xCA090 SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack (EBP frame, 8-aligned).
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    g_acF[0] = width;                   // stored first: width stays in XMM0
    CVec2 v(1.0f, 2.0f);                // esc188: the EBP frame of lobbylist.act.cpp's stand-in, which
    g_alignSink = &v;                   // gets help in EBX (ALIGN_NEED gave help on the stack)
    g_acSink[13] = (int)this + m_layer;
    int x = g_acSink[14] + 1;
    int y = g_acSink[14] + 2;
    g_acClob();
    g_acSink[15] = x + (int)list + b;
    g_acSink[16] = y + (int)help->text;
    g_acClob();
    g_acSink[17] = x + y + (int)help;
    return true;
}
// 0x1BB1E0 StartListGames: this=ECX, five stack arguments, ret 0x14 (a direct call in the game).
int CLobbyClient::StartListGames(int count, int room, bool async, void *cb, int arg)
{
    CONV_STACK(count); CONV_STACK(room); CONV_STACK(async); CONV_STACK(cb); CONV_STACK(arg);
    g_acSink[26] <<= (int)this;             // the real one uses this in ECX (shift count pins it)
    g_acEsc[0] = cb;
    g_acEsc[1] = (void *)arg;
    g_acSink[24] = count + room + async;
    g_acClob();
    return g_acSink[25];
}
// 0x63670 CFrontEndShared::Reset: this=EAX, calls out.
void CFrontEndShared::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_acClob(); }
// 0x216460 LobbyApiGetInfo (EA lobby library, cdecl, outside LTCG): lobby.nogl.cpp.
