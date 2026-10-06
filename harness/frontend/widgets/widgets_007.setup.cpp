// Stand-ins for src/frontend/widgets/widgets_007.cpp's Setup (0xE9DA0).
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/loadscreen.h"
#include "cg1/fenode.h"
#include "common/conv.h"
#include "common/xmmparam.h"

static void (*volatile g_suClob)();
static volatile int g_suSink[16];
static volatile float g_suFSink[4];
static void *volatile g_suEsc[8];

unsigned short *g_feTextHeap;
bool  g_fe_4A1D44;
float g_fe_571AFC;
CFrontEndRequest g_frontEndRequest;
extern const int g_fe_39FB50[4] = { 0x6da, 0x6db, 0x6dc, 0x6dd };
void *volatile g_suEscape[] = { &g_feTextHeap, &g_fe_4A1D44, &g_fe_571AFC, &g_frontEndRequest };

// 0x1C1530 CFeNode::AddChild: this=EDX, returns the child in EAX (0 children: calls out).
CFeNode *CFeNode::AddChild()
{
    g_suSink[1] = (int)this;
    g_suClob();
    return (CFeNode *)g_suSink[2];
}
// 0x627B0 FindGoalSlot: req and cur on the stack, plain=AL, key=EDI (callee-pop, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, bool plain, int key)
{
    CONV_STACK(req);
    CONV_STACK(cur);
    g_suEsc[0] = req;
    g_suSink[3] = plain;
    g_suClob();
    g_suSink[4] = key + cur;
    return g_suSink[5];
}
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, five stack arguments, ret 0x14.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                 const unsigned short *text, PFN_FeSpriteDraw draw, float height)
{
    g_suFSink[0] = height;
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(text);
    CONV_STACK(draw);
    g_suEsc[1] = font;
    g_suEsc[2] = (void *)anchor;
    g_suEsc[3] = (void *)pivot;
    g_suEsc[4] = (void *)colour;
    g_suEsc[5] = (void *)text;
    g_suEsc[6] = (void *)draw;
    g_suClob();
    size = CVec2(height, height);
    g_suSink[6] = (int)this;
}
PFN_FeSpriteDraw const g_2dTextDraw[2] = { 0, 0 };
