// Harness driver for src/frontend/widgets/C_vt_003AB518.cpp.
#define FE_W3B_SET
#include "widget_standins.h"
#include "cg1/fenode.h"

float g_fe_570418;
void *volatile g_esc518[] = { &g_fe_570418, &g_feTextureId };

// 0xC36F0: this=EAX, arg on the stack, ret 4.
void C_vt_003AB518::Func_C36F0(int arg)
{
    CONV_STACK(arg);
    g_feSink[6] = (int)this;
    g_feSink[5] = arg;
    g_feClob();
}
void CFeNode::FreeChildren() { g_feSink[7] = (int)this; g_feClob(); }    // 0x1C1740: this=ECX
void FeCentreNodes(CFeNode *a, CFeNode *b);

typedef void (CFeNode::*PFN_FreeKids)();
PIN_METHOD(CFeNode, FreeChildren, PFN_FreeKids);

C_vt_003AB518 g_w518;

extern "C" __declspec(dllexport) int HarnessEntry(int arg, CFeNode *a, CFeNode *b)
{
    CFeWidget *w = &g_w518;
    w->Slot0(arg);
    w->Release();
    g_w518.NextSprite();
    FeCentreNodes(a, b);
    return g_w518.IsDone();
}
