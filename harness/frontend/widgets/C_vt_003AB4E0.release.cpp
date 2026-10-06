// Stand-ins for C_vt_003AB4E0::Release (0xBDA90): the out-of-line FeFree and CFeNode::FreeChildren.
#include "frontend/C_vt_003AB4E0.h"
#include "cg1/fenode.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_clobR)();
static volatile int g_sinkR[4];

// 0x1C1740 CFeNode::FreeChildren: this=ECX, calls out.
void CFeNode::FreeChildren() { g_sinkR[0] = (int)this; g_clobR(); }
typedef void (CFeNode::*PFN_FreeKidsR)();
PIN_METHOD(CFeNode, FreeChildren, PFN_FreeKidsR);
