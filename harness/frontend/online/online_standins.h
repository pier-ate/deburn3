// Shared harness stand-ins for the online front-end screens (src/frontend/online/). Include from
// ONE file per harness case, after harness/frontend/fe_standins.h. Pieces are selected with
// ONL_* macros so each case only defines what it uses.
#ifndef HARNESS_FRONTEND_ONLINE_STANDINS_H
#define HARNESS_FRONTEND_ONLINE_STANDINS_H

#include "common/conv.h"
#include "common/pin.h"

#ifdef ONL_LIST_NEXT
// 0xCBDC0 CFeListPos::Next (this=EAX): the real body (src/frontend/widgets/C_vt_003AB5C0.cpp).
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
#endif

#ifdef ONL_LIST_PREV
// 0xCBDA0 CFeListPos::Prev (this=ECX): the real body.
bool CFeListPos::Prev()
{
    if (pos == 0)
        return false;
    pos--;
    return true;
}
#endif


static void (*volatile g_onlClob)();
static volatile int g_onlSink[32];

// A pinned thiscall / fastcall pair: passing a value as `this` / second argument makes LTCG
// home it in ECX / EDX at entry (ltcg-conventions.md R3).
struct COnlPinned { void Touch(); };
void COnlPinned::Touch() { g_onlSink[31] = (int)this; g_onlClob(); }
typedef void (COnlPinned::*PFN_OnlTouch)();
PFN_OnlTouch volatile g_onlPinTouch = &COnlPinned::Touch;
void __fastcall OnlFast(int a, int b) { g_onlSink[30] = a + b; g_onlClob(); }
PIN_FUNC(OnlFast);

#ifdef ONL_WIDGETS
// 0xC9240 C_vt_003AB490::SetText: this=ECX, style=EAX, text on the stack, ret 4.
void C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_onlSink[0] = style;
    ((COnlPinned *)this)->Touch();
    g_onlSink[1] = (int)text;
}

// 0xB9620 C_vt_003AB4F0::Open: this and mode on the stack, ret 8.
bool C_vt_003AB4F0::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_onlClob();
    g_onlSink[2] = mode + m_style;
    return true;
}

// 0xD4700 C_vt_003AB5D0::Func_D4700: this, a, b on the stack, c in EDX, ret 0xC.
void C_vt_003AB5D0::Func_D4700(int a, int b, int c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    OnlFast(0, c);
    g_onlSink[3] = a + b + m_data[0];
}

// 0xD3AF0 C_vt_003AB4A0::Refresh: this=EDI (kept), calls out.
void C_vt_003AB4A0::Refresh()
{
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_onlClob();
        g_onlSink[4] += p[i];
    }
    g_onlSink[5] = p[5];
}
#endif

#ifdef ONL_SHOW_C6690
// 0xC6690 C_vt_003AB530::Show: this=ESI (kept), calls out.
bool C_vt_003AB530::Show()
{
    char *p = (char *)this;
    g_onlClob();
    g_onlSink[6] = p[8];
    g_onlSink[7] = p[9];
    return true;
}
#endif

#ifdef ONL_SETUP_E2D80
// 0xE2D80 C_vt_003AB588::Setup: this=ESI (kept), list=ECX, items=EDX; calls out.
void C_vt_003AB588::Setup(CFeListPos *list, CMenuItem *items)
{
    OnlFast((int)list, (int)items);
    char *p = (char *)this;
    g_onlSink[8] = p[8];
    g_onlSink[9] = p[9];
}
#endif

#ifdef ONL_SETUP_F0EA0
// 0xF0EA0 C_vt_003AB558::Setup: this=ESI, flag=CL, eight stack arguments, ret 0x20.
void C_vt_003AB558::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    g_onlSink[10] = 1 << flag;          // first use as a shift count: flag in ECX
    g_onlClob();
    char *p = (char *)this;
    g_onlSink[11] = p[8] + p[9];
    g_onlSink[12] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
}
#endif


#ifdef ONL_ESCAPE_SCREEN_GLOBALS
// In the game the screen state (0x557A5C-0x557A70, 0x55927D/F) is part of the front-end object
// at 0x557880 whose address escapes (CFeFade::Reset), and g_textBank's address is taken too, so
// LTCG must assume pointer stores may change them (DECOMP_WORKFLOW recipe 7).
void *volatile g_onlEscape[] = { &g_feCurrentScreen, &g_feScreenTimer, &g_feScreenPhase,
                                 &g_feFlag_55927D, &g_feFlag_55927F, &g_textBank, &g_fe_557838 };
#endif


#ifdef ONL_WIDGETMGR
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
#endif

#ifdef ONL_POLL
// 0xCD2A0 C_vt_003AB5A0::Poll: this=EDI (kept), player and accept on the stack, ret 8; calls out.
int C_vt_003AB5A0::Poll(char player, bool accept)
{
    CONV_STACK(player);
    CONV_STACK(accept);
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_onlClob();
        g_onlSink[13] += p[i];
    }
    if (p[10] && player)
        return p[11];
    return accept ? p[12] : 15;
}
#endif

#ifdef ONL_CCC90
// 0xCCC90 C_vt_003AB5A0::Func_CCC90: this=ECX; calls out.
void C_vt_003AB5A0::Func_CCC90() { ((COnlPinned *)this)->Touch(); g_onlSink[14] = 1; }
#endif

#ifdef ONL_PROMPTTEXTS
// 0xCBE40 C_vt_003AB5A0::SetPromptTexts: this=ECX, flag=AL, five stack arguments, ret 0x14.
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
void C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text,
                                   const unsigned short *button1, const unsigned short *button2,
                                   int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    g_onlSink[15] = flag;
    ((COnlPinned *)this)->Touch();
    g_onlSink[16] = prompt + (int)text + (int)button1 + (int)button2 + style;
}
#endif

#ifdef ONL_LOBBY
// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic, so a real definition would
// need a constructor and the vtable.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
// 0x1B99D0 CLobbyClient::GetRequestStatus: virtual, standard thiscall (pinned).
int CLobbyClient::GetRequestStatus() { g_onlClob(); return m_error; }
typedef int (CLobbyClient::*PFN_OnlGetRequestStatus)();
PFN_OnlGetRequestStatus volatile g_onlPinGRS = &CLobbyClient::GetRequestStatus;
// 0x1B7CC0 CNetSession::Func_1B7CC0: this=ESI (kept), calls out.
void CNetSession::Func_1B7CC0()
{
    g_onlClob();
    g_onlSink[17] = m_numPlayers;
    g_onlSink[18] = m_localPlayerId;
}
// 0xFC9F0 CNetSession::Func_FC9F0: this=EDI (kept), calls out.
void CNetSession::Func_FC9F0()
{
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_onlClob();
        g_onlSink[19] += p[i];
    }
    g_onlSink[20] = p[5];
}
#endif


#ifdef ONL_BUDDY
// The buddy client and EA's non-LTCG buddy API: cdecl, pointer arguments escape.
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
static void *volatile g_onlEsc[8];
extern "C" void BuddyApiLogin(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_onlEsc[0] = ref; g_onlEsc[1] = (void *)password; g_onlEsc[2] = (void *)locale; g_onlClob(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_onlEsc[0] = ref; g_onlEsc[3] = user; g_onlSink[21] = state + info + flags; g_onlClob(); }
PIN_FUNC(BuddyApiLogin);
PIN_FUNC(BuddyApiPresence);
char *strncpy(char *dst, const char *src, size_t n)
{ g_onlEsc[4] = dst; g_onlEsc[5] = (void *)src; g_onlSink[22] = (int)n; g_onlClob(); return dst; }
PIN_FUNC(strncpy);
const char *const g_onlineLocales[8] = { 0 };
int g_language;
#endif

#ifdef ONL_LEAVEGAME
// 0x1BD550 CLobbyClient::LeaveGame: this=ESI (kept), calls out.
int CLobbyClient::LeaveGame()
{
    g_onlClob();
    g_onlSink[23] = m_error;
    return m_busy;
}
#endif

#endif
