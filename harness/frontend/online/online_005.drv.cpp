// Harness driver for src/frontend/online/online_005.cpp (0xADFE0 OnlineListOpenOn).
#include "frontend/flow_p15.h"
#include "common/pin.h"
#define FE_DEFINE_SCREEN_GLOBALS
#define FE_STANDIN_FADE
#include "../fe_standins.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
// SetText / Open / Func_D4700 / Refresh / SetHelp / Alloc stand-ins, g_feFade.m_strings.m_next and friends.
#include "C_vt_003ABE7C.enter.cpp"

void *volatile g_escapeColours[] = { &g_feFade, &g_feFade.m_highlight };
static void *volatile g_crtEsc[8];
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_crtEsc[5] = dst;
    Utf8Sink(1, src);
    g_onlClob();
    g_onlSink[24] += size;
}
// 0xCCC90 C_vt_003AB5A0::Func_CCC90: this=ECX; calls out (not an aligned frame: the pack lists only
// 0xB9620, 0xC9240, 0xCA090, 0xCBE40, 0xD3AF0 as aligned callees).
void C_vt_003AB5A0::Func_CCC90() { ((COnlPinned *)this)->Touch(); g_onlSink[14] = 1; }
void *volatile g_escape4900[] = { &g_widgetMgr.m_w49D0.m_active };
void CB3TableComponent::Func_ED140() { ((COnlPinned *)this)->Touch(); g_onlSink[8] = 1; }
void CB3VSelectComponent::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[9] = 1; }
// 0xF0EA0: this=ESI, flag=CL, eight stack arguments, ret 0x20.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    g_onlSink[26] = 1 << flag;
    g_onlClob();
    char *p = (char *)this;
    g_onlSink[27] = p[8] + p[9];
    g_onlSink[29] = p[10];
    g_onlSink[28] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
    return true;
}
// Lobby tracker (non-LTCG): pointer arguments escape.
int LobbyTrackerGetRows(void *tracker) { g_crtEsc[2] = tracker; g_onlClob(); return g_onlSink[30]; }
int LobbyTrackerSetColumn(void *tracker, int kind, const char *name)
{ g_crtEsc[3] = tracker; g_crtEsc[4] = (void *)name; g_onlClob(); return g_onlSink[31] + kind; }

PIN_FUNC(LobbyTrackerGetRows);
PIN_FUNC(LobbyTrackerSetColumn);
char g_screenStorage[0x1000];
extern "C" __declspec(dllexport) int HarnessEntry(const char *name)
{
    ALIGN_PROVIDER();
    return OnlineListOpenOn(g_screenStorage, name);   // 0x6CB4E: push name; push screen; call
}
