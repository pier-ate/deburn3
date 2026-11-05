// Stand-ins for COnlineScreen3ABF3C::Slot0 (0x8F580): the lobby's web text, the text box and scroll widgets,
// the option records, the account request and the CRT calls. The input queries, keyboard widget, sound cues,
// Func_D5DA0, SetSeparatorOn and the list cursor come from eatos.slot0.cpp.
#include "frontend/online/screens_eatos.h"
#include "frontend/C_vt_003AB498.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menuoption.h"
#include "frontend/widgetmgr.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include <math.h>

static void (*volatile g_dbClob)();
static volatile int g_dbSink[40];
static volatile float g_dbF[2];
static void *volatile g_dbEsc[4];

// 0x1BD6F0 ReceiveWebText / 0x1BD830 FreeWebText: this=ESI (kept), call out.
int CLobbyClient::ReceiveWebText()
{
    char *p = (char *)this;
    g_dbClob();
    g_dbSink[0] = p[8];
    g_dbSink[1] = p[9];
    return g_dbSink[2];
}
void CLobbyClient::FreeWebText()
{
    char *p = (char *)this;
    g_dbClob();
    g_dbSink[3] = p[8];
    g_dbSink[29] = p[9];
}
// 0x104800 SkipBlockHeader: text=EAX, returns a pointer.
char *SkipBlockHeader(char *text)
{
    g_dbSink[4] = (int)text;
    g_dbClob();
    return (char *)g_dbEsc[0];
}
// 0x1BA310 RegisterAccount: this=ESI, account=EDI (both kept), calls out.
void CLobbyClient::RegisterAccount(const SLobbyAccount *account)
{
    g_dbClob();
    g_dbSink[5] = account->m_spamA;
    g_dbClob();
    g_dbSink[6] = account->m_spamB + m_error;
    g_dbClob();
    g_dbSink[7] = m_error + m_busy;
}

// 0xD0150 Setup: this=EDI (kept), pos=EBX, size/text/mode on the stack, ret 0xC.
bool C_vt_003AB498::Setup(const CVec2f *pos, const CVec2f *size, const unsigned short *text, int mode)
{
    CONV_STACK(size);
    CONV_STACK(text);
    CONV_STACK(mode);
    char *p = (char *)this;
    // esc504 tried: this body gives regs ESI/EDI where the game has this=EDI pos=EBX (its body pushes ESI for
    // a local and never writes EBX). A local `int k = g_dbSink[18]` used once after each of three g_dbClob() calls
    // takes ESI and gives the game's EDI/EBX (conv SAME, the call sites load the same registers), but 0x8F580
    // 640 -> 670 (+30 operand: jump displacements after code motion elsewhere); one use of k gave this=ESI
    // pos=EBX (670). Not kept, as esc356/esc366's conv fixes here.
    g_dbClob();
    g_dbSink[8] = (int)pos->x;
    g_dbClob();
    g_dbSink[9] = (int)pos->y;
    g_dbSink[10] = p[8] + p[9] + p[10];
    g_dbEsc[1] = (void *)size;
    g_dbEsc[1] = (void *)text;
    g_dbSink[11] = mode;
    return true;
}
// 0xD0610 PlaceCursor (this=EAX), 0xD03D0 Release (this=ECX), 0xD0560 ScrollUp (this=ECX), 0xD0440 ScrollDown (this=EAX).
void C_vt_003AB498::PlaceCursor() { ALIGN_NEED(); g_dbSink[12] = (int)this; g_dbClob(); }
void C_vt_003AB498::Release() { g_dbSink[13] <<= (int)this; g_dbClob(); }
bool C_vt_003AB498::ScrollUp() { ALIGN_NEED(); g_dbSink[14] <<= (int)this; g_dbClob(); return g_dbSink[15] != 0; }
bool C_vt_003AB498::ScrollDown() { ALIGN_NEED(); g_dbSink[16] = (int)this; g_dbClob(); return g_dbSink[17] != 0; }
// 0xD06D0 NumRows (this=EAX).
int C_vt_003AB4D8::NumRows() { return (int)(m_panel->size.y * (1.0f / 27.0f)) + 1; }
void *volatile g_dbPin[] = { &g_widgetMgr.m_w4A30.m_active };
// 0xF0CB0 SetItemOn, the int overload: this=EDX, item=ECX, on on the stack, ret 4.
static void __fastcall DbSinkFast2(int a, int b) { g_dbSink[27] = a + b; g_dbClob(); }
PIN_FUNC(DbSinkFast2);
void CB3VOptionsSelectComponent::SetItemOn(int item, int on)
{
    CONV_STACK(on);
    DbSinkFast2(item, (int)this);
    g_dbSink[28] = on;
}

// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_dbSink[18] = list->pos;
    g_dbSink[19] = (int)pivot->x;
    g_dbSink[21] = (int)(height * height);  // esc352: used before the call = XMM0 (after it: the stack)
    g_dbClob();
    g_dbSink[20] = (int)anchor->x;
    return true;
}
// 0xE2CE0 C_vt_003AB5D8::Release, 0xD5AD0 CB3PromptsComponent::Release, 0xF0910 CB3VOptionsSelectComponent::Release, 0xEDD80 C_vt_003AB550::Release.
// esc356 tried: this=ECX (the game's) via shift counts in the three g_dbClob() forms: SAME, but 0x8F580
// 640 -> 706 (on top of InitAction's fix). Kept the register-free bodies.
void C_vt_003AB5D8::Release() { g_dbSink[21] = 2; g_dbClob(); }
void CB3PromptsComponent::Release() { g_dbSink[22] = 1 << (int)this; }
void CB3VOptionsSelectComponent::Release() { g_dbSink[23] = 1; g_dbClob(); }
void C_vt_003AB550::Release() { g_dbSink[24] = 3; g_dbClob(); }

// COption records: 0x78D50 InitChoice (this=EAX, five on the stack, ret 0x14), 0x78D90 InitRange (this=EAX,
// range=ECX, textId=ESI, two on the stack, ret 8), 0x7A4B0 InitAction (this=EAX, three on the stack, ret 0xC).
// esc366 tried: the real bodies (src/frontend/screens/C_vt_003AC0F8.cpp): both conventions SAME, but 0x8F580
// 640 -> 642 with both, 640 with InitChoice alone (neutral): reverted
void COption::InitChoice(int textId, const void *choices, char count, char b, int c)
{
    CONV_STACK(textId); CONV_STACK(choices); CONV_STACK(count); CONV_STACK(b); CONV_STACK(c);
    m_04 = textId;                    // esc356 tried: g_dbSink[27] = (int)this first: still ECX
    m_08 = choices;
    this->count = count + b + c;
}
void COption::InitRange(const COptionRange *range, int textId, char b, int c)
{
    CONV_STACK(b); CONV_STACK(c);
    g_dbSink[25] = (int)range;        // esc356 tried: textId read after the call: range moved to EDX, still ret 0xC
    g_dbSink[26] = textId;
    m_04 = b + c;
    g_dbClob();
}
void COption::InitAction(int textId, char b, int c)
{
    CONV_STACK(textId); CONV_STACK(b); CONV_STACK(c);
    g_dbSink[28] = (int)this;         // esc356: this stored first (EAX, was on the stack)
    m_04 = textId + b + c;
}

// CRT (non-LTCG stand-ins live in eatos.crt.nogl.cpp).
