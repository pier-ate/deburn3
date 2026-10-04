// Harness driver for src/frontend/widgets/C_vt_003AB558.cpp.
#define FE_REAL_FREEROOT
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "widget_standins.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static const void *volatile g_psink[4];

CFeHeapLayer *g_feHeapLayers;
void *volatile harness_escape_feHeapLayers = &g_feHeapLayers;
CFeTexDict g_feTexDict;
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
float g_fe_572148;
float g_fe_572168;
char  g_feCameraTarget[16];
void *volatile g_esc558[] = { &g_fe_572148, &g_fe_572168, g_feCameraTarget };

// 0xF0EA0: this=ESI, flag=CL, eight stack arguments, ret 0x20.
void C_vt_003AB558::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    g_sink[10] = 1 << flag;
    g_clob();
    char *p = (char *)this;
    g_sink[11] = p[8] + p[9];
    g_sink[12] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
}

// 0xF1160: this and index on the stack, selected=CL, width=XMM5, ret 8. The game's body keeps the
// width live across calls that clobber XMM0-XMM4; XmmBusy5() reproduces that (common/xmmparam.h, esc3).
void C_vt_003AB558::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    CONV_STACK(index);
    g_fsink[10] = width;
    g_sink[13] = 1 << selected;
    XmmBusy5();
    g_fsink[11] = width;
    g_clob();
    g_sink[14] = index + (int)this;
}

// 0xFB810: this on the stack, width=XMM1, pivot=ECX, anchor=EDX, ret 0x10.
void CFeSpriteSetup::SetupBar(const CVec2 *anchor, const CVec2 *pivot, float a, float b,
                              const CVec4 *colour, float width)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(colour);
    CVec2 al(1.0f, 2.0f);               // the game's SetupBar holds an 8-aligned local
    g_psink[0] = &al;
    g_fsink[1] = width;
    g_fsink[2] = pivot->x + anchor->y;
    g_clob();
    g_fsink[3] = a + b + colour->x;
    g_sink[1] = (int)this;
}

void C_vt_003AB558::Slot0(int arg) { g_sink[0] = arg; }

C_vt_003AB558 g_w558;

__declspec(noinline) void BarCallerA(float t)
{
    CVec2 al(1.0f, 2.0f);               // the game's callers have 8-aligned frames
    g_psink[1] = &al;
    g_w558.MoveBar(t);
}
__declspec(noinline) void BarCallerB(float t)
{
    CVec2 al(3.0f, 4.0f);
    g_psink[2] = &al;
    g_w558.MoveBar(t * 2.0f);
}

extern "C" __declspec(dllexport) int HarnessEntry(CMenuItem *items, CFeListPos *list, float w, int idx, bool b, float t)
{
    C_vt_003AB558 *m = &g_w558;
    m->SetupDefault(items, list, w);
    m->SetItemDisabled(idx, b);
    m->SetFlags(b, !b);
    m->Release();
    BarCallerA(t);
    BarCallerB(t);
    return 0;
}
