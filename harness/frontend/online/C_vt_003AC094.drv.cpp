// Harness driver for src/frontend/online/C_vt_003AC094.cpp.
#include "frontend/online/screens_C_vt_003AC094.h"
#include "frontend/widgetmgr.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "common/conv.h"
#include "common/align.h"
#include "render/graphicsmgr.h"
// g_fe_56F230: defined in src/frontend/online/C_vt_003AC094.cpp (tools/datadefs.py)
static void (*volatile g_acClob)();
static volatile int g_acSink[8];
int *volatile g_acAnyPtr;                // esc418: a pointer the compiler cannot see through
extern float g_fe_56F228;                      // 0x56F228
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern float g_fe_56F208, g_fe_56F1F4;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56F208, g_fe_56F1F4
void *volatile g_acEscape[] = { &g_textBank, &g_graphicsManager.m_fontSmall, &g_feFade.m_white, &g_graphicsManager.m_font };

void COnlineScreen3AC094::Slot1() {}
COnlineScreen3AC094 g_screenList;

// 0x1C3750 / 0x1C4750: only their addresses are stored in the rows.
struct CFeStyledCell; struct CFeIconXform;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{
    g_acSink[0] = (int)pos + (int)limit + (int)buf + (int)xf + (int)cell;
    g_acClob();
}
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell)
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
void CB3TableComponent::Func_ED140() { ((CAcPinned *)this)->Touch(); g_acSink[3] = 1; }
bool CB3TableComponent::Func_ECB60(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f)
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
        COnlineScreen3AC094 *s = &g_screenList;
        s->Slot0();
    } else if (k == 3)
        g_screenList.Func_AE800();
    else if (k == 1)
        g_screenList.Func_AF090();
    else
        g_screenList.UpdateList();
}
