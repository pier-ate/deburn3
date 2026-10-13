// Harness driver for src/frontend/widgets/C_vt_003AB518.cpp.
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_WIDGETMGR
#include "core/textbank.h"
#include "frontend/C_vt_003AB5D8.h"
#include "widget_standins.h"
#include "cg1/fenode.h"
#include "common/align.h"

float g_fe_570418;
float g_fe_570410, g_fe_570414, g_fe_406EC0, g_fe_406EC4;
struct SC518Entry { unsigned short id, style; };
SC518Entry g_c518Table[64];
float g_c518Heights[16];
unsigned int g_c518Clock;               // 0x4D4234
void *volatile g_esc518[] = { &g_c518Clock, &g_fe_570418, &g_feTexDict.m_textureId, g_c518Table, &g_fe_570410,
                              &g_fe_570414, &g_fe_406EC0, &g_fe_406EC4 };

// 0xC36F0 is the real function in src/ now (p480).
// 0xC3E90: this=EBX, style=EAX, id on the stack (ret 4); returns a node.
// The real body (src, B3_MVP draft) as a harness callee costs FeCentreNodes 0xC40C0 its match
// (its `and esp,-8` frame is lost), so the harness keeps this stand-in (p441_fe).
// p551: promoting the real body (with stand-ins for g_feFade/g_feIconUVs/g_textBank/g_fe_46465C/g_feCameraTarget/
// g_c518Colours, fe_setimage.h and a Draw2DSprite stand-in) built, and cost FeCentreNodes 0xC40C0 its match (4/9 -> 3/9).
#ifndef B3_MVP
CFeNode *g_c518NodeRet;
CFeNode *C_vt_003AB518::Func_C3E90(int style, int id)
{
    CONV_STACK(id);
    g_feSink[8] = style;
    g_feSink[9] = id;
    g_feClob();
    g_feSink[10] = (int)this;
    g_feClob();
    g_feSink[11] = (int)this;
    return g_c518NodeRet;
}
#endif
void CFeNode::FreeChildren() { g_feSink[7] = (int)this; g_feClob(); }    // 0x1C1740: this=ECX
void FeCentreNodes(CFeNode *a, CFeNode *b);

typedef void (CFeNode::*PFN_FreeKids)();
PIN_METHOD(CFeNode, FreeChildren, PFN_FreeKids);

C_vt_003AB518 g_w518;

extern "C" __declspec(dllexport) int HarnessEntry(int arg, CFeNode *a, CFeNode *b)
{
    CFeWidget *w = &g_w518;
    g_w518.Func_C3370(arg != 0);
    Func_C3D00(&g_w518);
    w->Slot0(arg);
    w->Release();
    g_w518.NextSprite();
    FeCentreNodes(a, b);
    return g_w518.IsDone();
}
