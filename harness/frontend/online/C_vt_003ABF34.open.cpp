// Stand-ins for the callees of 0x9EA20 COnlineScreen3ABF34::Open (src/frontend/online/C_vt_003ABF34.cpp).
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/C_vt_003AB540.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_opClob)();
static volatile int g_opSink[16];
static CVec4 *volatile g_opV16;

unsigned short *g_feTextHeap;
char g_fe_559F8C[4];
extern const char g_lobbyRequestData[]; const char g_lobbyRequestData[4] = "";
void *volatile g_opEscape[] = { &g_feTextHeap, g_fe_559F8C };

struct COpPinned { __declspec(noinline) void Touch() { g_opSink[0] = (int)this; g_opClob(); } };
typedef void (COpPinned::*PFN_OpTouch)();
PIN_METHOD(COpPinned, Touch, PFN_OpTouch);

// 0x63670 CFeFade::Reset (this=EAX); calls out, so it clobbers the scratch registers.
#include "frontend/screenmgr.h"
void CFeFade::Reset() { char *data = (char *)this; data[0] = 0; data[1] = 0; g_opClob(); }

// 0xC9240 SetText: this=ECX, style=EAX, text on the stack, ret 4 (EBP frame, 8-aligned).
bool C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_opSink[1] = style;
    g_opSink[2] = (int)this;
    g_opClob();
    g_opSink[3] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8 (`and esp,-16` frame).
bool C_vt_003AB4F0::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    g_opV16 = &v16;
    g_opClob();
    m_style = (char)mode;
    return true;
}
// 0xD3AF0 Refresh: this=EDI (EBP frame, 8-aligned).
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_opSink[g_opSink[4]];
    g_opClob();
    p[0] = (int)m_0c;
    g_opClob();
    p[1] = (int)m_10;
    return true;
}
// 0xC9F50: this=ECX, realigns.
bool C_vt_003AB4C0::Func_C9F50() { ALIGN_NEED(); g_opSink[5] <<= (int)this; g_opClob(); return true; }
// 0xCD7F0: this=ECX (kept), calls out (EBP frame, 8-aligned).
bool C_vt_003AB5A8::Func_CD7F0() { ALIGN_NEED(); ((COpPinned *)this)->Touch(); g_opSink[6] = 1; return true; }
// 0xC1970: this=EAX, mode on the stack, ret 4 (tail jump).
void C_vt_003AB540::Func_C1970(int mode) { CONV_STACK(mode); ALIGN_NEED(); g_opSink[7] = m_layer + mode; g_opClob(); }
// 0xA1AC0: this=ESI (kept), calls out.
void COnlineScreen3ABF34::Func_A1AC0()
{
    g_opClob();
    g_opSink[8] = m_state;
    g_opClob();
    g_opSink[9] = m_top;
}
// 0xA30D0: this on the stack, ret 4; calls out.
void COnlineScreen3ABF34::UpdateHints()
{
    CONV_STACK_THIS();
    g_opSink[10] = m_state;
    g_opClob();
}
