// Stand-ins for 0xA8F80 (online/lobbyroom): the buddy library (EA, non-LTCG cdecl) and the buddy callbacks.
#include "frontend/online/lobbyroom.h"
#include "cg1/buddyclient.h"
#include "common/pin.h"
#include "common/align.h"
static void (*volatile g_onlClob)();
static volatile int g_onlSink[32];
static const void *volatile g_a8f80Esc;
extern "C" {
int BuddyApiMute(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_a8f80Esc = n; g_a8f80Esc = u; g_onlSink[19] = (int)r + (int)cb; g_onlClob(); return g_onlSink[19]; }
void BuddyRosterFreeMsgs(BuddyRosterT *e, int m) { g_a8f80Esc = e; g_onlSink[21] = m; g_onlClob(); }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *n) { g_a8f80Esc = n; g_onlSink[22] = (int)r; g_onlClob(); return (BuddyRosterT *)g_a8f80Esc; }
}
PIN_FUNC(BuddyApiMute);
PIN_FUNC(BuddyRosterFreeMsgs);
PIN_FUNC(BuddyApiFind);
int BuddyTranslateError(int code)
{
    switch (code) {
    case 0:     return 0;
    case -1:    return 1;
    case -2:    return 2;
    case -3:    return 3;
    case -4:    return 4;
    case -8:    return 5;
    case -5:    return 6;
    default:    return 0x12;
    }
}
void BuddyMuteCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[24] = error; }

// ---- 0xA8BA0 ----
#include "frontend/widgetmgr.h"
#include "core/conv.h"
static volatile float s_kPromptBoxPivot[2]; extern const CVec2 kPromptBoxPivot(s_kPromptBoxPivot[0], s_kPromptBoxPivot[1]); static volatile float s_kPromptBoxSize[2]; extern const CVec2 kPromptBoxSize(s_kPromptBoxSize[0], s_kPromptBoxSize[1]); static volatile float s_kPromptBoxPosition[2]; extern const CVec2 kPromptBoxPosition(s_kPromptBoxPosition[0], s_kPromptBoxPosition[1]);
void *volatile g_a8ba0Escape[] = { (void *)&kPromptBoxPivot };
// 0xC21F0 CB3ChatDisplayComponent::CheckTextLengths: rows=EAX, this on the stack, ret 4; calls out.
void CB3ChatDisplayComponent::CheckTextLengths(int rows)
{
    CONV_STACK_THIS();
    g_onlSink[1] = rows;
    g_onlSink[2] = (int)this;
    g_onlClob();
}
