// Stand-ins for CB3CreateAccount2MenuPage::Update (0x8F580): the lobby's web text, the text box and scroll widgets,
// the option records, the account request and the CRT calls. The input queries, keyboard widget, sound cues,
// SetPrompts, SetYesNo and the list cursor come from accountdetails.slot0.cpp.
#include "frontend/online/createaccount.h"
#include "frontend/scrolltext.h"
#include "frontend/scrollbar.h"
#include "frontend/voptionsselect.h"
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
    g_dbSink[5] = account->m_contactMe;
    g_dbClob();
    g_dbSink[6] = account->m_shareInfo + m_loginState;
    g_dbClob();
    g_dbSink[7] = m_loginState + m_busy;
}

// 0xD0150 Setup: this=EDI (kept), pos=EBX, size/text/mode on the stack, ret 0xC.
bool CB3PageTextComponent::Setup(const CVec2f *pos, const CVec2f *size, const unsigned short *text, int mode)
{
    CONV_STACK(size);
    CONV_STACK(text);
    CONV_STACK(mode);
    char *p = (char *)this;
    // esc504: a local used after each of three calls takes ESI and gives the game's this=EDI, pos=EBX.
    int k = g_dbSink[18];
    g_dbClob();
    g_dbSink[8] = (int)pos->x + k;
    g_dbClob();
    g_dbSink[9] = (int)pos->y + k;
    g_dbClob();
    g_dbSink[9] = k;
    g_dbSink[10] = p[8] + p[9] + p[10];
    g_dbEsc[1] = (void *)size;
    g_dbEsc[1] = (void *)text;
    g_dbSink[11] = mode;
    return true;
}
// 0xD0610 PlaceCursor (this=EAX), 0xD03D0 Release (this=ECX), 0xD0560 ScrollUp (this=ECX), 0xD0440 ScrollDown (this=EAX).
void CB3PageTextComponent::PlaceCursor() { ALIGN_NEED(); g_dbSink[12] = (int)this; g_dbClob(); }
void CB3PageTextComponent::Release() { g_dbSink[13] <<= (int)this; g_dbClob(); }
bool CB3PageTextComponent::ScrollUp() { ALIGN_NEED(); g_dbSink[14] <<= (int)this; g_dbClob(); return g_dbSink[15] != 0; }
bool CB3PageTextComponent::ScrollDown() { ALIGN_NEED(); g_dbSink[16] = (int)this; g_dbClob(); return g_dbSink[17] != 0; }
// 0xD06D0 NumTextLines (this=EAX): the real body; its call of ceil makes it opaque to memory, so callers reload.
int CB3PageTextComponent::NumTextLines() { return (int)ceil(m_text->size.y * (1.0f / 27.0f)); }
void *volatile g_dbPin[] = { &g_widgetMgr.m_text.m_active };
// 0xF0CB0 SetItemValue, the int overload: this=EDX, item=ECX, on on the stack, ret 4.
static void __fastcall DbSinkFast2(int a, int b) { g_dbSink[27] = a + b; g_dbClob(); }
PIN_FUNC(DbSinkFast2);
void CB3VOptionsSelectComponent::SetItemValue(int item, int on)
{
    CONV_STACK(on);
    DbSinkFast2(item, (int)this);
    g_dbSink[28] = on;
}

// 0xE2880 CB3ScrollBarComponent::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool CB3ScrollBarComponent::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_dbSink[18] = (int)list;
    g_dbSink[19] <<= (int)pivot;            // a shift count: pivot in ECX, as in the game
    g_dbSink[18] = list->pos;
    g_dbSink[19] = (int)pivot->x;
    g_dbSink[21] = (int)(height * height);  // esc352: used before the call = XMM0 (after it: the stack)
    g_dbClob();
    g_dbSink[20] = (int)anchor->x;
    return true;
}
// 0xE2CE0 CB3ScrollBarComponent::Release, 0xD5AD0 CB3PromptsComponent::Release, 0xF0910 CB3VOptionsSelectComponent::Release, 0xEDD80 CB3TextComponent::Release.
// this=ECX (the game's) through a shift count.
void CB3ScrollBarComponent::Release() { g_dbSink[21] <<= (int)this; g_dbClob(); }
void CB3PromptsComponent::Release() { g_dbSink[22] = 1 << (int)this; }
void CB3VOptionsSelectComponent::Release() { g_dbSink[23] <<= (int)this; g_dbClob(); }
void CB3TextComponent::Release() { g_dbSink[24] <<= (int)this; g_dbClob(); }

// COption records: 0x78D50 InitChoice (this=EAX, five on the stack, ret 0x14), 0x78D90 InitRange (this=EAX,
// range=ECX, textId=ESI, two on the stack, ret 8), 0x7A4B0 InitAction (this=EAX, three on the stack, ret 0xC).
// InitChoice and InitRange are the real bodies (src/frontend/screens/tracksetup.cpp).
void COption::InitChoice(int textId, const void *choices, char count, bool disabled, const bool *choiceDisabled)
{
    label = g_textBank->strings[textId];
    this->choices = choices;
    this->count = count;
    kind = OPTION_CHOICE;
    this->disabled = disabled;
    this->choiceDisabled = choiceDisabled;
    shortened = 0;
}
void COption::InitRange(const COptionRange *range, int textId, bool disabled, const bool *choiceDisabled)
{
    label = g_textBank->strings[textId];
    this->range = range;
    count = range->max - range->min;
    kind = OPTION_RANGE;
    this->disabled = disabled;
    this->choiceDisabled = choiceDisabled;
    shortened = 0;
}
void COption::InitAction(int textId, bool disabled, const bool *choiceDisabled)
{
    CONV_STACK(textId); CONV_STACK(disabled); CONV_STACK(choiceDisabled);
    g_dbSink[28] = (int)this;         // esc356: this stored first (EAX, was on the stack)
    shortened = (unsigned short *)(textId + (char)disabled + (int)choiceDisabled);
}

// CRT (non-LTCG stand-ins live in accountdetails.crt.nogl.cpp).
