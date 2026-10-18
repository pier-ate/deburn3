// Stand-ins for src/frontend/online/C_vt_003ABF94.cpp's 0x95190 LobbyGameInfoCb.
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB5A8.h"
#include "net/netsession_min.h"
#include "cg1/lobbyclient.h"
#include "render/graphicsmgr.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_cbClob)();
static volatile int g_cbSink[16];
CGraphicsManager g_graphicsManager;
bool g_fe_57BD1C;
void *volatile g_cbEsc[] = { &g_graphicsManager, &g_fe_57BD1C };

struct CbPinned { void Touch(); };
void CbPinned::Touch() { g_cbSink[0] = (int)this; g_cbClob(); }
typedef void (CbPinned::*PFN_CbTouch)();
PFN_CbTouch volatile g_cbPinTouch = &CbPinned::Touch;

// 0xCED80 CB3OnScreenKeyboardComponent::Func_CED80: this, a and b on the stack, flag=AL, ret 0xC.
void CB3OnScreenKeyboardComponent::Func_CED80B(unsigned char flag, bool a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_cbSink[1] = flag;
    g_cbClob();
    g_cbSink[2] = a + b;
}
// 0xD0060 CB3OnScreenKeyboardComponent::SetText: this on the stack, text=ECX, flag on the stack, ret 8.
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_cbSink[3] = *text;
    ((CbPinned *)text)->Touch();
    g_cbSink[4] = flag;
}
// 0x1B7CC0 CNetSession::Func_1B7CC0: this=ESI (kept), calls out.
void CNetSession::Func_1B7CC0()
{
    g_cbClob();
    g_cbSink[5] = m_numPlayers;
    g_cbSink[6] = m_localPlayerId;
}
// 0x1BAF70: this=ECX, calls out.
void CLobbyClient::Func_1BAF70() { ((CbPinned *)this)->Touch(); g_cbSink[7] = 1; }
