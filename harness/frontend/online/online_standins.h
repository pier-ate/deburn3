// Shared harness stand-ins for the online front-end screens (src/frontend/online/). Include from
// ONE file per harness case, after harness/frontend/fe_standins.h. Pieces are selected with
// ONL_* macros so each case only defines what it uses.
#ifndef HARNESS_FRONTEND_ONLINE_STANDINS_H
#define HARNESS_FRONTEND_ONLINE_STANDINS_H

#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "frontend/fefade.h"

#ifdef ONL_LIST_NEXT
// 0xCBDC0 CFeListPos::Next (this=EAX): the real body (src/frontend/widgets/loadingstrip.cpp).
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


#ifdef ONL_ALIGNED_CALLEE
// The game's CDDD0 / SetPromptTexts-style callees hold an 8-aligned local (a CVec2), so LTCG keeps
// the stack aligned in their callers (the dead `push ecx` slot). Callers in the driver declare
// ONL_ALIGNED_FRAME() (wave3-frontend-2 rule 4; harness/frontend/screens/screen_standins.h).
#include "core/vec4.h"
static CVec2 *volatile g_onlAlignedPtr;
#define ONL_ALIGNED_FRAME() CVec2 onl_v(1.0f, 2.0f); g_onlAlignedPtr = &onl_v
#endif
static void (*volatile g_onlClob)();
static void *volatile g_onlEsc3[8];
static volatile int g_onlSink[32];

// A pinned thiscall / fastcall pair: passing a value as `this` / second argument makes LTCG
// home it in ECX / EDX at entry (ltcg-conventions.md R3).
struct COnlPinned { void Touch(); };
typedef void (COnlPinned::*PFN_OnlTouch)();
#ifndef HARNESS_SECOND                  // (q5x) defined in a second driver file of one link: declarations only
void COnlPinned::Touch()
{
#ifdef ONL_ALIGNED_CALLEE
    CVec2 v(1.0f, 2.0f);
    g_onlAlignedPtr = &v;
#endif
    g_onlSink[31] = (int)this;
    g_onlClob();
}
PFN_OnlTouch volatile g_onlPinTouch = &COnlPinned::Touch;
void __fastcall OnlFast(int a, int b) { g_onlSink[30] = a + b; g_onlClob(); }
PIN_FUNC(OnlFast);
#else
extern PFN_OnlTouch volatile g_onlPinTouch;
void __fastcall OnlFast(int a, int b);
#endif

#ifdef ONL_WIDGETS
// 0xC9240 CB3HeadingComponent::SetText: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_onlSink[0] = style;
    ((COnlPinned *)this)->Touch();
    g_onlSink[1] = (int)text;
    return true;
}

// 0xB9620 CB3BackgroundComponent::Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
#ifdef ONL_OPEN_NEED
    ALIGN_NEED();                       // the real 0xB9620 holds an aligned local (W for its callers; opt-in per driver)
#endif
    g_onlClob();
    g_onlSink[2] = mode + m_style;
    return true;
}

// 0xD4700 CB3PromptsComponent::Prepare: this, a, b on the stack, c in EDX, ret 0xC.
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
#ifdef ONL_ALIGNED_CALLEE
    ONL_ALIGNED_FRAME();                // the real D4700 holds aligned SSE locals
#endif
    OnlFast(0, c);
    g_onlSink[3] = a + b + m_pad0C[0];
    return true;
}

// 0xD3AF0 CB3PromptBarComponent::Refresh: this=EDI (kept), calls out.
bool CB3PromptBarComponent::Refresh()
{
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_onlClob();
        g_onlSink[4] += p[i];
    }
    g_onlSink[5] = p[5];
    return true;
}
#endif

#ifdef ONL_SHOW_C6690
// 0xC6690 CB3GlobeComponent::Show: this=ESI (kept), calls out.
bool CB3GlobeComponent::Show()
{
    char *p = (char *)this;
    g_onlClob();
    g_onlSink[6] = p[8];
    g_onlSink[7] = p[9];
    return true;
}
#endif

#ifdef ONL_SETUP_E2D80
// 0xE2D80 CB3ScrollVSelectComponent::Setup: this=ESI (kept), list=ECX, items=EDX; calls out.
bool CB3ScrollVSelectComponent::Setup(CFeListPos *list, CMenuItem *items)
{
    OnlFast((int)list, (int)items);
    char *p = (char *)this;
    g_onlSink[8] = p[8];
    g_onlSink[9] = p[9];
    return true;                        // w52g: the game returns true (mov al,1)
}
#endif

#ifdef ONL_SETUP_F0EA0
// 0xF0EA0 CB3VSelectComponent::Setup: this=ESI, flag=CL, eight stack arguments, ret 0x20.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
#ifdef ONL_SETUP_F0EA0_NEED
    ALIGN_NEED();                       // esc98/esc160: Setup is W for its callers (opt-in per driver)
#endif
    g_onlSink[10] = 1 << flag;          // first use as a shift count: flag in ECX
    g_onlClob();
    char *p = (char *)this;
    g_onlSink[11] = p[8] + p[9];
    g_onlSink[12] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
    return true;
}
#endif


#ifdef ONL_ESCAPE_SCREEN_GLOBALS
// In the game the screen state (0x557A5C-0x557A70, 0x55927D/F) is part of the front-end object
// at 0x557880 whose address escapes (CFrontEndShared::Reset), and g_textBank's address is taken too, so
// LTCG must assume pointer stores may change them (DECOMP_WORKFLOW recipe 7).
void *volatile g_onlEscape[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase,
                                 &g_frontEndShared.m_loading, &g_frontEndShared.m_startFlag, &g_textBank, &g_feFadeDuration };
#endif


#ifdef ONL_WIDGETMGR
// esc151: was 0x7640, which ends inside m_w7634 (+0x7634, m_panel at +0x764C): the next harness global
// (0xB3840's g_fe_56F598) overlapped it ("addresses map inconsistently"). 0x7700 covers the whole object.
extern "C" char g_widgetMgrStorage[0x7700];
char g_widgetMgrStorage[0x7700];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
#endif

#ifdef ONL_POLL
// 0xCD2A0 CB3MessageBoxComponent::Poll: this=EDI (kept), player and accept on the stack, ret 8; calls out.
int CB3MessageBoxComponent::Poll(char player, bool accept)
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
// 0xCCC90 CB3MessageBoxComponent::DoRelease: this=ECX; calls out.
// esc96: the game's CCC90 is NOT W (no aligned object of its own; the original's State3 0xB03B0 and PollAccept
// 0xB0160, which call only Poll/CCC90/Play, are the two callees of the provider Slot0 0xAF960 it does not align
// for), and SetPromptTexts 0xCBE40 IS W. ONL_FAITHFUL_W selects that model (CCC90 without the CVec2,
// SetPromptTexts with a deleted double). esc97: every frontend/online driver that defines ONL_ALIGNED_CALLEE with
// ONL_CCC90 or ONL_PROMPTTEXTS now defines ONL_FAITHFUL_W (the 7 esc96 losers were fixed in the source: callers
// that call SetPromptTexts directly, W ResetMenu/ShowPlayerMenu, W SetText CAD00 in CB3OnlineSignInPageStorage). The old model
// stays the default only for drivers outside frontend/online.
void CB3MessageBoxComponent::DoRelease()
{
    ((COnlPinned *)this)->Touch();
    g_onlSink[14] = 1;
#if defined(ONL_ALIGNED_CALLEE) && !defined(ONL_FAITHFUL_W)
    CVec2 v(1.0f, 2.0f);                // old model: CCC90 as W
    g_onlAlignedPtr = &v;
#endif
}
#endif

#ifdef ONL_PROMPTTEXTS
// 0xCBE40 CB3MessageBoxComponent::SetPromptTexts: this=ECX, flag=AL, five stack arguments, ret 0x14.
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
bool CB3MessageBoxComponent::SetPromptTexts(int prompt, const unsigned short *text,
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
#ifdef ONL_ALIGNED_CALLEE
    // The game's frame is `and esp,-16`: a 16-class local (CVec4), which is not W for the 8-byte alignment rules.
    // A CVec2 here made it W and turned the `push ecx` pad of 0xA9420/0xA94C0 into `and esp,-8` (esc8).
    static CVec4 *volatile s_v16;
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    s_v16 = &v16;
#ifdef ONL_FAITHFUL_W
    // ...but it is W as well (esc96): a deleted 8-class object (a double, no code). The game's State4 0xB0270 and
    // MailBanBuddyCallback 0xB01F0 pad for it, while State3 0xB03B0 (Poll, CCC90, Play only) does not pad.
    // esc97: callers see it only when they call SetPromptTexts directly; through the inline FeSetPrompt they are
    // not NEED (FE_SET_PROMPT_DIRECT, include/frontend/online/onlinefe.h).
    { double onl_w = 0.0; (void)onl_w; }
#endif
#endif
    return true;        // esc618: the game ends `mov al,1`
}
#endif

#ifdef ONL_LOBBY
// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic, so a real definition would
// need a constructor and the vtable.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
// 0x1B99D0 CLobbyClient::GetLobbyStatus: virtual, standard thiscall (pinned).
int CLobbyClient::GetLobbyStatus() { g_onlClob(); return m_loginState; }
typedef int (CLobbyClient::*PFN_OnlGetRequestStatus)();
PFN_OnlGetRequestStatus volatile g_onlPinGRS = &CLobbyClient::GetLobbyStatus;
// 0x1B7CC0 CNetSession::ClearAllPlayers: this=ESI (kept), calls out.
void CNetSession::ClearAllPlayers()
{
    g_onlClob();
    g_onlSink[17] = m_numPlayers;
    g_onlSink[18] = m_localPlayerId;
}
// 0xFC9F0 CNetSession::Release: this=EDI (kept), calls out.
void CNetSession::Release()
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
extern "C" void BuddyApiPresenceDiff(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_onlEsc[0] = ref; g_onlEsc[1] = (void *)password; g_onlEsc[2] = (void *)locale; g_onlClob(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_onlEsc[0] = ref; g_onlEsc[3] = user; g_onlSink[21] = state + info + flags; g_onlClob(); }
PIN_FUNC(BuddyApiPresenceDiff);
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
    g_onlSink[23] = m_loginState;
    return m_busy;
}
#endif


#ifdef ONL_FEFREE
// 0x1C68C0 CFeSpritePool::Free: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    list->heap->freeList = block;
}
#ifndef FE_HAS_FEFADE
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
#endif
// These sit inside a widget (0x554900) whose address escapes (recipe 7).
void *volatile g_onlEscapeEntry[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34) };
#endif

#ifdef ONL_ERRORTEXT
// 0xFE7D0 CNetSession::ErrorTextId: code=EAX, this on the stack (ret 4); a switch, clobbers only EAX.
int CNetSession::ErrorTextId(int code)
{
    CONV_STACK_THIS();
    return code * 3 + 0x40e;
}
#endif

#ifdef ONL_A7D50
// 0xA7D50 (online/lobbyroom): lobby chat, the buddy send and its callbacks (stand-ins as in lobbypage.drv.cpp).
#include "cg1/buddyclient.h"
static const void *volatile g_a7d50Esc;
extern "C" int BuddyApiSendText(BuddyApiRefT *r, const char *n, const char *t, BuddyRequestCallbackT cb, void *u)
{ g_a7d50Esc = n; g_a7d50Esc = t; g_a7d50Esc = u; g_onlSink[20] = (int)r + (int)cb; g_onlClob(); return g_onlSink[20]; }
PIN_FUNC(BuddyApiSendText);
void BuddySendCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[23] = error; }
void SentMailCallback(bool online, int index, int mode, void *user) { g_onlClob(); g_onlSink[24] = index + mode; }
// 0xBC490 CB3BuddyDisplayComponent::GetSelectedName: this=ECX, out on the stack, ret 4.
static char *volatile g_bc490Out;
bool CB3BuddyDisplayComponent::GetSelectedName(char *out)
{
    CONV_STACK(out);
    g_onlSink[25] = (int)this;
    g_bc490Out = out;
    out[0] = 0;
    g_onlClob();
    return true;
}
// 0x1BC820 CLobbyClient::SendChat: this=ECX, text on the stack, ret 4.
static const char *volatile g_chatEsc;
bool CLobbyClient::SendChat(const char *text)
{
    CONV_STACK(text);
    ((COnlPinned *)this)->Touch();
    g_chatEsc = text;
    return true;
}
#endif

#ifdef ONL_CDDD0
// 0xCDDD0 CB3OnScreenKeyboardComponent::Show: this=ECX, show=AL, arg on the stack, ret 4; calls out.
void CB3OnScreenKeyboardComponent::Show(bool show, int arg)
{
    CONV_STACK(arg);
    g_onlSink[26] = show;
    ((COnlPinned *)this)->Touch();
    g_onlSink[27] = arg;
#ifdef ONL_ALIGNED_CALLEE
    CVec2 v(1.0f, 2.0f);
    g_onlAlignedPtr = &v;
#endif
}
#endif


#ifdef ONL_PASSWORD
#ifndef ONL_BUDDY
#define ONL_BUDDY
#endif
#define g_onlineCarId IN_OBJECT(g_eventRequest, 0x80, int *)  // 0x00463B70
#define g_onlineCarIdHi IN_OBJECT(g_eventRequest, 0x84, int *)  // 0x00463B74
// 0xFD710 / 0xFD720 (netsession.cpp): taken by address only.
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
// 0x1BAD70: this=ECX (lobby client), request on the stack, ret 4; the request escapes.
static void *volatile g_onlReqEsc;
int CLobbyClient::Join(const SLobbyRequest *request)
{
    g_onlReqEsc = (void *)request;
    g_onlClob();
    return m_loginState;
}
typedef int (CLobbyClient::*PFN_OnlJoin)(const SLobbyRequest *);
PFN_OnlJoin volatile g_onlPinJoin = &CLobbyClient::Join;       // keeps thiscall: this=ECX
// 0x1B7E40: this=ECX, leaf: the index of the first empty player slot, -1 if none.
int CNetSession::FindFreeSlot()
{
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] == 0)
            return i;
    return -1;
}
// 0x1BDA40 CBuddyClient::SetStatusTexts: the real body (src/cg1/online/online_007.cpp); user=EAX, this=ECX.
void CBuddyClient::SetStatusTexts(const char *user, const char *password, const char *locale)
{
    strncpy(m_statusSameGame, user, sizeof(m_statusSameGame));
    strncpy(m_statusOtherGame, password, sizeof(m_statusOtherGame));
    strncpy(m_statusLanguage, locale, sizeof(m_statusLanguage));
}
// 0x1415E0 CSfxPlayer::PlayGameMade: the real body (src/audio/sfxplayer.cpp).
void CSfxPlayer::PlayGameMade()
{
    Play(m_frontEndBank, 0x709430088FB41000ui64, 0.5f, 1.0f, false, 0.0f);
}
static void *volatile g_onlEsc2[4];
// 0x2C080 FormatWithText: name=ECX, dst and fmt on the stack, cdecl.
#include "gamemodes/modetext.h"
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_onlSink[28] = 1 << (int)&name;        // first use as a shift count: name in ECX
    g_onlEsc2[0] = dst;
    g_onlEsc2[1] = (void *)fmt;
    g_onlEsc2[2] = (void *)name.text;
    g_onlClob();
}
#endif

#ifdef ONL_INTTOWSTR
// 0x1B2EF0 IntToWStr: out=EAX, value=ECX, minDigits and separator on the stack (cdecl); calls out.
// (shaped like harness/hud/hud_standins.h's). The matched wide-string TU supplies the rest
// (include src/cg1/string/wstring.cpp with IntToWStr renamed, as formattext.string.cpp does).
wchar_t *volatile g_onlFmtOut;
volatile unsigned g_onlFmtVal;
#include "common/inttowstr_comdat.h"
#endif

#ifdef ONL_SETTEXT_CAD00
static volatile float g_onlSinkF;
// 0xCAD00 CB3HelpBarComponent::SetText: this=EDI (kept), buf/a/b on the stack, width in XMM0, ret 0xC; calls out.
void CB3HelpBarComponent::SetText(const unsigned short *text, bool a, bool b, float width)
{
    CONV_STACK(text);
    CONV_STACK(a);
    CONV_STACK(b);
#ifdef ONL_SETTEXT_ALIGN
    { double onl_align_need_ = 0.0; (void)onl_align_need_; }
#endif
    char *p = (char *)this;
    g_onlSinkF = width;                // stored first, before any call: width stays in XMM0
    g_onlClob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_onlClob();
        g_onlSink[29] += p[i];
    }
    g_onlSink[28] = p[0x6d];
    g_onlSink[27] = (int)text + a + b;
}
#endif


#ifdef ONL_REL_AB558
// Not W: a W Release cost CloseMenuWidget (0xA8B80, a plain tail jump in the game; esc97).
// 0xF1DB0 CB3VSelectComponent::Release (slot 1): this=ECX, calls out.
void CB3VSelectComponent::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[27] = 1; }
#endif

#ifdef ONL_REL_AB5D0
// 0xD5AD0 CB3PromptsComponent::Release (slot 1): this=ECX and kept (the caller passes it on).
void CB3PromptsComponent::Release() { g_onlSink[28] = 1 << (int)this; }
#endif


#ifdef ONL_TAGLIB
// EA's non-LTCG tagged-record library: cdecl, pointer arguments escape.
char *g_lobbyRecord;
extern "C" int TagFieldSetString(char *buf, int size, const char *tag, const char *value)
{ g_onlEsc3[0] = buf; g_onlEsc3[1] = (void *)tag; g_onlEsc3[2] = (void *)value; g_onlSink[1] = size; g_onlClob(); return 0; }
extern "C" int LobbyApiRequest(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT callback, void *user)
{ g_onlEsc3[3] = lobby; g_onlEsc3[4] = (void *)record; g_onlEsc3[5] = (void *)callback; g_onlEsc3[6] = user; g_onlSink[2] = command; g_onlClob(); return 0; }
PIN_FUNC(TagFieldSetString);
PIN_FUNC(LobbyApiRequest);
#endif

#ifdef ONL_REPORT
// 0x1BD630 CLobbyClient::ReportPlayer: feedback=EAX, this and persona on the stack, ret 8.
void CLobbyClient::ReportPlayer(const char *persona, int feedback)
{
    CONV_STACK_THIS();
    CONV_STACK(persona);
    g_onlSink[3] = feedback;
    g_onlEsc3[7] = (void *)persona;
    g_onlClob();
}
// The body of src/cg1/online/lobbyclient.cpp, which the game expands into 0x97EE0.
static __forceinline void TagFieldStartString(char *buf, int size, const char *tag, const char *value)
{
    buf[0] = 0;
    TagFieldSetString(buf, size, tag, value);
}
extern __forceinline void CLobbyClient::ReportMessage(const char *persona)
{
    TagFieldStartString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", persona);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", "language");
    LobbyApiRequest(m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
}
#endif


#ifdef ONL_REL_AB4A8
// 0xED140 CB3TableComponent::Release (slot 1): this=ECX, calls out.
void CB3TableComponent::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[29] = 1; }
#endif

#ifdef ONL_REL_AB5D8
// 0xE2CE0 CB3ScrollBarComponent::Release (slot 1): this=ECX, calls out.
void CB3ScrollBarComponent::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[29] = 2; }
#endif




#ifdef ONL_WSTRFORMAT
// 0x1B2FF0 WStrFormat: dst, fmt and the three arguments on the stack, the fourth in EBX; cdecl.
#include "cg1/wstring.h"
UTF16 *WStrFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg1, const UTF16 *arg2,
                  const UTF16 *arg3, const UTF16 *arg4)
{
    g_onlEsc3[0] = dst;
    g_onlEsc3[1] = (void *)fmt;
    g_onlEsc3[2] = (void *)arg1;
    g_onlEsc3[3] = (void *)arg2;
    g_onlEsc3[4] = (void *)arg3;
    g_onlSink[6] = (int)arg4;
    g_onlClob();
    return dst;
}
#endif

#endif
