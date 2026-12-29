// HARNESS-LINK: /FORCE:UNRESOLVED
#define FE_STANDIN_FADE
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_ESCAPE_SCREEN_GLOBALS
// Harness driver for src/frontend/online/playerstats.cpp.
#define HARNESS_SECOND                  // (q5x) the stand-in headers only declare what the other driver file defines
#include "frontend/online/playerstats.h"
#include "frontend/widgetmgr.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "common/conv.h"
#include "common/align.h"
#include "render/graphicsmgr.h"
#include "frontend/onlineflowscreens.h"
#include "common/pin.h"
#include "online_standins.h"
#include "joingame.enter.cpp"
// g_fe_56F230: defined in src/frontend/online/playerstats.cpp (tools/datadefs.py)
static void (*volatile g_acClob)();
static volatile int g_acSink[8];
int *volatile g_acAnyPtr;                // esc418: a pointer the compiler cannot see through
// 0x56F228
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern "C" char g_widgetMgrStorage[0x7640];
extern char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern float g_fe_56F208, g_fe_56F1F4;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56F208, g_fe_56F1F4
void *volatile g_acEscape[] = { &g_textBank, &g_graphicsManager.m_fontSmall, &g_frontEndShared.m_white, &g_graphicsManager.m_font };

void CB3OnlinePlayerStatsPage::Release() {}
CB3OnlinePlayerStatsPage g_screenList;

// 0x1C3750 / 0x1C4750: only their addresses are stored in the rows.
struct CFeStyledCell; struct CFeIconXform;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{
    g_acSink[0] = (int)pos + (int)limit + (int)buf + (int)xf + (int)cell;
    g_acClob();
}
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell)
{
    g_acSink[1] = (int)out + unused + (int)cell;
    g_acClob();
}

// 0xED140 (this=ECX) and 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18).
struct CAcPinned { void Touch(); };
void CAcPinned::Touch()
{
    ALIGN_NEED();
    g_acSink[2] = (int)this;
    // esc418: the game's 0xED140 writes memory but only eax,ecx,edx (calls 0x1C68C0): a store through an
    // unknown pointer for the memory side, no opaque call (was g_acClob(); XMM4 live across it in 0xAF090).
    *g_acAnyPtr = (int)this;
    __asm { xor ecx, ecx } __asm { xor edx, edx }
}
typedef void (CAcPinned::*PFN_AcTouch)();
PFN_AcTouch volatile g_acPinTouch = &CAcPinned::Touch;
void CB3TableComponent::DoRelease() { ((CAcPinned *)this)->Touch(); g_acSink[3] = 1; }
bool CB3TableComponent::PrepareRowBackgrounds(const CVec2 *c, const CVec2 *b, int a, const CVec2 *d, bool flag, const void *e, CFeSpriteDef **f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    ALIGN_NEED();
    g_acSink[4] = a;
    g_acClob();
    g_acSink[5] = (int)b;
    g_acSink[6] = (int)b + 1;
    g_acSink[7] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}

extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    if (k == 2) {
        CB3OnlinePlayerStatsPage *s = &g_screenList;
        s->Update();
    } else if (k == 3)
        g_screenList.ShowSummary();
    else if (k == 1)
        g_screenList.ShowWholeList();
    else
        g_screenList.UpdateList();
}

// ---- the driver of rankresults.cpp until q2x (tools/filemerge.py) ----
void *volatile g_escapeColours[] = { &g_frontEndShared, &g_frontEndShared.m_dimmed };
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
void *volatile g_escape4900[] = { &g_widgetMgr.m_table.m_active };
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
extern "C" __declspec(dllexport) int HarnessEntry_online_005(const char *name)
{
    ALIGN_PROVIDER();
    return OpenPlayerStats(g_screenStorage, name);   // 0x6CB4E: push name; push screen; call
}
