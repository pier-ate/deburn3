// Stand-ins for the callees of CB3OnlineBuddiesMenuPage::BuildFriendMenu (0x95510): the roster queries, the list
// widget's row redraw, the bar sprite, and the constants it reads.
#include "frontend/online/friendslist.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "cg1/buddyclient.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_rsClob)();
static volatile int g_rsSink[8];
static const void *volatile g_rsEsc[4];

// 0x0056E49C
static volatile float s_krOnlineDownArrowAnchorX[1]; extern const float krOnlineDownArrowAnchorX = s_krOnlineDownArrowAnchorX[0];  // 0x00571968
static volatile float s_krLobbyLabelPivotX[1]; extern const float krLobbyLabelPivotX = s_krLobbyLabelPivotX[0];  // 0x00571920
static volatile float s_krScrollLobbyAnchorY[1]; extern const float krScrollLobbyAnchorY = s_krScrollLobbyAnchorY[0];  // 0x005718A4
static volatile float s_krRowPitch[1]; extern const float krRowPitch = s_krRowPitch[0];  // 0x005718AC
static volatile float s_krVSelectScrollArrowOffset[1]; extern const float krVSelectScrollArrowOffset = s_krVSelectScrollArrowOffset[0];  // 0x0057190C
static volatile float s_krScrollBarClearance[1]; extern const float krScrollBarClearance = s_krScrollBarClearance[0];  // 0x00571950
static volatile float s_krScrollListMenuExtentX[1]; extern const float krScrollListMenuExtentX = s_krScrollListMenuExtentX[0];  // 0x005718C8
CFeUVRect g_iconRects[32];              // 0x005576B0

// 0x1BCA00 (this=EAX).
int CLobbyClient::GetFreeSlots() { g_rsSink[0] = (int)this; g_rsClob(); return g_rsSink[1]; }
// 0x1BDCD0 (this=ECX, name=EAX, out=ESI).
// The real body (src/cg1/online/online_007.cpp) gives the real convention.
int CBuddyClient::GetBuddyState(const char *name, int *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry != 0) {
        switch (BuddyRosterState(entry)) {
        case 0: *out = 0; return 0;
        case 1: *out = 1; return 0;
        case 2: *out = 2; return 0;
        case 3: *out = 3; return 0;
        case 4: *out = 4; return 0;
        case 5: *out = 5; return 0;
        }
    }
    return 5;
}
// 0xE3140 (this=EAX, row on the stack, ret 4). It writes XMM0-3 only: the callers keep the row pitch in XMM4 / XMM5
// over their row loop.
static __declspec(naked) void ClobE3140()
{
    __asm { xorps xmm0, xmm0 } __asm { xorps xmm1, xmm1 } __asm { xorps xmm2, xmm2 } __asm { xorps xmm3, xmm3 }
    __asm { xor eax, eax } __asm { xor ecx, ecx } __asm { xor edx, edx } __asm { ret }
}
static volatile int g_e3140Sink;
void CB3ScrollVSelectComponent::LayoutLabel(int row)
{
    CONV_STACK(row);
    g_e3140Sink = row + (int)this;
    ClobE3140();
}
// 0x1C1A60 Draw2DImage: the draw callback stored in the arrow sprites.
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_rsEsc[0] = spr; g_rsEsc[1] = ctx; g_rsClob(); }
void *volatile g_rsPinDraw = (void *)&Draw2DImage;

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_rsEsc[2] = spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/frontend/render/barsprite.cpp"
// A second call site (the game has twelve): with one site only LTCG passes `this` in EAX, the game on the stack.
void *volatile g_rsBar;
void RosterBarSite2(float a, float b)
{
    CVec2 anchor(a, b), pivot(b, a);
    ((CFeSpriteSetup *)g_rsBar)->SetupBar(&anchor, &pivot, a, b, a + b, (const CVec4 *)g_rsEsc[1]);
}
void (*volatile g_rsBarSite2)(float, float) = RosterBarSite2;

extern "C" {
int BuddyRosterMsgCount(BuddyRosterT *e) { g_rsEsc[3] = e; g_rsClob(); return g_rsSink[0]; }
unsigned BuddyRosterGetFlags(BuddyRosterT *e) { g_rsEsc[3] = e; g_rsSink[1] = 6; g_rsClob(); return g_rsSink[2]; }
int BuddyRosterIsNoReply(BuddyRosterT *e) { g_rsEsc[3] = e; g_rsSink[3] = 7; g_rsClob(); return g_rsSink[4]; }
}
PIN_FUNC(BuddyRosterMsgCount);
extern "C" int BuddyRosterState(BuddyRosterT *e) { g_rsEsc[3] = e; g_rsSink[5] = 8; g_rsClob(); return g_rsSink[6]; }
PIN_FUNC(BuddyRosterState);
PIN_FUNC(BuddyRosterGetFlags);
PIN_FUNC(BuddyRosterIsNoReply);
