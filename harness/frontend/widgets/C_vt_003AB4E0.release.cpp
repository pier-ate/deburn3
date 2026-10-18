// Stand-ins for CB3CarouselComponent::Release (0xBDA90): the out-of-line FeFree and CGt2dFrame::FreeChildren.
#include "frontend/C_vt_003AB4E0.h"
#include "cg1/fenode.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_clobR)();
static volatile int g_sinkR[4];

// 0x1C1740 CGt2dFrame::FreeChildren: this=ECX, calls out.
void CGt2dFrame::FreeChildren() { g_sinkR[0] = (int)this; g_clobR(); }
typedef void (CGt2dFrame::*PFN_FreeKidsR)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKidsR);
