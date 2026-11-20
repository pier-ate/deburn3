// Harness driver for src/frontend/online/C_vt_003ABF34.cpp.
#include "frontend/online/screens_C_vt_003ABF34.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
int g_fe_4A1D4C;
bool g_fe_5A3759, g_fe_5A375A;
#define ONL_POLL
#define ONL_CCC90
#define ONL_WIDGETMGR
#define ONL_LOBBY
#define ONL_PROMPTTEXTS
#define ONL_ERRORTEXT
#define ONL_FEFREE
#define ONL_SETUP_F0EA0
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_SETTEXT_CAD00
// WStrFormat: real body in C_vt_003ABF34.wstring.cpp (esc50: arg4 in EBX)
#include "online_standins.h"
#include "core/vec4.h"
#include "common/align.h"
static CVec2 *volatile g_onlAlignedPtr;
#define ONL_ALIGNED_FRAME() CVec2 onl_v(1.0f, 2.0f); g_onlAlignedPtr = &onl_v

// Library stand-ins (the 2D library's callbacks; their addresses are stored).
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { g_onlSink[1] = (int)pos + (int)row; g_onlClob(); }
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data) { g_onlSink[2] = (int)out + (int)data; g_onlClob(); }
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_onlSink[7] = (int)pos + (int)cell; g_onlClob(); }
// FeDrawCellText (0x1C4750; was FeDrawBlankText here) has its stand-in in C_vt_003ABF34.rows.cpp.
void DrawFeIconBox(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconBox *box) { g_onlSink[9] = (int)pos + (int)box; g_onlClob(); }
CVec2 SizeFeIconBox(void *text, CFeIconBox *box) { g_onlSink[10] = (int)text + (int)box; g_onlClob(); return box->size; }
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (its first use is `mov cl,[edx]`), size on the stack.
void __fastcall UtfSink(int a, const char *b) { g_onlSink[29] = (int)b + a; }
PIN_FUNC(UtfSink);
static UTF16 *volatile g_utfDst;
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    UtfSink(0, src);
    g_utfDst = dst;
    while (*src && size > 1) {
        *dst++ = (UTF16)(unsigned char)*src++;
        size--;
    }
    *dst = 0;
}

void *volatile g_onlEsc2[5];
int g_46469C;                           // 0x46469C (arrow texture)
CFeUVRect g_feIconUVs[9];               // 0x5576B0 (icon sheet UVs; escaped so the loads stay; 0xA1AC0 reads [0]..[8])
__declspec(align(16)) char g_feCameraTarget[0x20];   // 0x00557990 (Func_A1AC0 copies its first 16 bytes)
struct CFont;
CFont *g_fontSmall;                     // 0x004D6188
int g_fe_464618;                      // 0x00464618 (g_carSlots+0x600)
void *volatile g_onlEscIcon[] = { &g_46469C, g_feIconUVs, &g_feFade, &g_fontSmall };   // w34a: &g_fontSmall (the game reloads [0x4D6188] per label)
CB3OnlineLobbyPage g_screenLobby;
// 0xCDDD0 CB3OnScreenKeyboardComponent::Func_CDDD0: this=ECX, show=AL, arg on the stack, ret 4.
void CB3OnScreenKeyboardComponent::Func_CDDD0(bool show, int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    g_onlSink[3] = show;
    ((COnlPinned *)this)->Touch();
    g_onlSink[4] = arg;
}
// 0x141440 CSfxPlayer::Func_141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { g_onlSink[5] = m_enabled; g_onlClob(); }
void CSfxPlayer::Func_141480() { g_onlSink[27] = m_started; g_onlClob(); }
// 0x1BBB70 CLobbyClient::GetHostPlayerId: virtual (standard thiscall, pinned); the call on the object is direct.
int CLobbyClient::GetHostPlayerId() { g_onlClob(); return m_error; }
typedef int (CLobbyClient::*PFN_OnlGetHost)();
PFN_OnlGetHost volatile g_onlPinGHP = &CLobbyClient::GetHostPlayerId;
// 0xFD6B0 CNetSession::Func_FD6B0: this=EAX, calls out.
void CNetSession::Func_FD6B0()
{
    ONL_ALIGNED_FRAME();                // 0xFBF50 below it holds aligned locals
    g_onlSink[24] = (int)this;
    g_onlSink[21] = m_numPlayers;
    g_onlClob();
}
COnlinePlayerInput g_onlinePlayers[4];
signed char g_onlineActivePlayer;
int g_fe_463B0C, g_fe_5A3740;
// 0x1BD8F0 CLobbyClient::LockGame: this=ESI (kept), calls out.
int CLobbyClient::LockGame() { g_onlClob(); g_onlSink[23] = m_error; g_onlSink[22] = m_busy; return 1; }
// 0xFD660 CNetSession::IsGameOwner: this=ESI (kept), calls out.
bool CNetSession::IsGameOwner() { g_onlClob(); g_onlSink[16] = m_numPlayers; g_onlSink[15] = m_localPlayerId; return m_isHost; }
// 0x29B20 CNetSession::GetHostId: this=EAX.
int CNetSession::GetHostId() { g_onlSink[14] = (int)this; g_onlClob(); return g_onlSink[17]; }
// 0x1B7E70 CNetSession::FindPlayer: this=EDI, id=EBX (the real body).
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}
#include "gamemodes/modec.h"            // g_localPlayerKey (its m_32 was g_fe_57C3CA, esc132)
// ---- 0x9FA60's callees ----
CNetComms g_netComms;
// EA's voice module (non-LTCG, cdecl; pointer arguments escape).
extern "C" int VoipLocal(VoipRefT *v) { g_onlEsc2[3] = v; g_onlClob(); return g_onlSink[24]; }
extern "C" int VoipControl(VoipRefT *v, int c, int val) { g_onlEsc2[3] = v; g_onlSink[22] = c + val; g_onlClob(); return g_onlSink[23]; }
extern "C" void VoipSpeaker(VoipRefT *v, unsigned m) { g_onlEsc2[3] = v; g_onlSink[22] = m; g_onlClob(); }
extern "C" void VoipMicrophone(VoipRefT *v, unsigned m) { g_onlEsc2[3] = v; g_onlSink[23] = m; g_onlClob(); }
PIN_FUNC(VoipLocal);
PIN_FUNC(VoipControl);
PIN_FUNC(VoipSpeaker);
PIN_FUNC(VoipMicrophone);
// 0x104790: this=EDI (kept), callback and user on the stack, ret 8.
void CNetComms::ForEachTalker(TalkerCb cb, void *user)
{
    CONV_STACK(cb);
    CONV_STACK(user);
    g_onlClob();
    char *p = (char *)this;
    for (int i = 0; i < 4; i++) {
        g_onlClob();
        g_onlSink[19] += p[i];
    }
    g_onlSink[18] = p[5];
}
// 0x104720 CycleVoiceMode: this=EAX; 0x1044E0 GetVoiceIcon: this=ESI (kept).
int CNetComms::CycleVoiceMode() { g_onlSink[17] = (int)this; g_onlClob(); return g_onlSink[16]; }
int CNetComms::GetVoiceIcon() { g_onlClob(); g_onlSink[17] = m_numVoicePeers; g_onlSink[16] = m_voiceMode; return g_onlSink[15]; }
// 0xFBD90 CNetMsgVoiceState::Post: this=EAX, st=DL.
#include "common/leafclob.h"
void CNetMsgVoiceState::Post(unsigned char st) { g_onlSink[14] = (int)this; OnlFast(0, st); LEAF_CLOBBER(); }   // esc186: a leaf in the game (was g_onlClob())
// 0x1BAF70: this=ECX, calls out.
void CLobbyClient::Func_1BAF70() { ((COnlPinned *)this)->Touch(); g_onlSink[25] = 1; }
// 0x1BC900 CLobbyClient slot 50: this=ECX, record and mode on the stack, ret 8.
void CLobbyClient::Func_1BC900(const void *record, int mode)
{
    CONV_STACK(record);
    CONV_STACK(mode);
    ((COnlPinned *)this)->Touch();
    g_onlSink[28] = (int)record + mode;
}

#include "common/pin.h"
void Draw2DSprite(CFeSprite *spr, void *ctx) { ASM_OPAQUE(); g_onlSink[26] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// ---- 0xA1250 / 0xA2DC0: the buddy library (EA, non-LTCG cdecl; pointer arguments escape) ----
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
void *volatile g_a1250Escape[] = { g_buddyClientStorage };
static const void *volatile g_budEsc;
extern "C" {
int BuddyApiNamedRequest(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = u; g_onlSink[19] = (int)r + (int)cb; g_onlClob(); return g_onlSink[19]; }
void BuddyRosterSetMark(BuddyRosterT *e, int m) { g_budEsc = e; g_onlSink[21] = m; g_onlClob(); }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *n) { g_budEsc = n; g_onlSink[22] = (int)r; g_onlClob(); return (BuddyRosterT *)g_budEsc; }
}
PIN_FUNC(BuddyApiNamedRequest);
PIN_FUNC(BuddyRosterSetMark);
PIN_FUNC(BuddyApiFind);
int BuddyTranslateError(int code)
{
    switch (code) {
    case 0:   return 0;
    case -1:  return 1;
    case -2:  return 2;
    case -3:  return 3;
    case -4:  return 4;
    case -5:  return 5;
    case -10: return 6;
    case -11: return 7;
    default:  return 0x12;
    }
}
int BuddyApiSendText(BuddyApiRefT *r, const char *n, const char *t, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = t; g_budEsc = u; g_onlSink[20] = (int)r + (int)cb; g_onlClob(); return g_onlSink[20]; }
PIN_FUNC(BuddyApiSendText);
void BuddyErrorCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[23] = error; }
void OnlineShowPrompt(bool online, int index, int mode, void *user) { g_onlClob(); g_onlSink[24] = index + mode; }
// 0xBC490 CB3BuddyDisplayComponent::Func_BC490: this=ECX, out on the stack, ret 4.
static char *volatile g_bc490Out;
bool CB3BuddyDisplayComponent::Func_BC490(char *out)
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
void BuddyF0Callback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[25] = error; }
void LobbyPromptCb0(bool ok, void *user) { g_onlClob(); g_onlSink[24] = ok; }

// The row helpers are `inline` in the game (ClearRow inlines them): keep every call below out of line.
#pragma inline_depth(0)
// The game's callers (the state dispatch in Slot0 0x9EE60, ...) build 8-aligned frames; two such
// callers make LTCG keep the stack aligned in the targets (the dead `push ecx` slot).
void AlignedCaller1(int n)
{
    ONL_ALIGNED_FRAME();
    g_screenLobby.ShowRows();
    g_screenLobby.Func_A01F0();
    g_screenLobby.Func_9FE30();
    g_screenLobby.ConfirmPrompt();
    g_screenLobby.PollPrompt();
    g_screenLobby.ShowDetail();
    g_screenLobby.Func_A1450();
    g_screenLobby.UpdateLaunchGame();
    g_screenLobby.UpdateConfirmLeave();
    g_screenLobby.UpdateBuddyBanningMode();
    g_screenLobby.Func_A2DC0();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, n);
    g_screenLobby.ShowRows();
    g_screenLobby.Func_A01F0();
    g_screenLobby.Func_9FE30();
    g_screenLobby.ShowDetail();
    g_screenLobby.PollPrompt();
    g_screenLobby.ConfirmPrompt();
    g_screenLobby.UpdateConfirmLeave();
    g_screenLobby.UpdateLaunchGame();
    g_screenLobby.Func_A1450();
}

// 0xED530 / 0xED680 (widgets_008/009): the bar callbacks; addresses are stored.
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { g_onlSink[8] = (int)pos + (int)size + a + b + (int)row; g_onlClob(); }
CVec2 SizeFeIconRow(void *text, CFeIconRow *row) { g_onlSink[9] = (int)text + (int)row; g_onlClob(); return CVec2(18.0f, 12.0f); }
CVec4 g_feRowColours[3];
CVec4 g_feColourSelected;
CVec4 g_feColourHighlight;
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
UTF16 g_minusSign = '-';
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_onlSink[19] = (int)dst;
    g_onlSink[20] = value;
    g_onlClob();
    g_onlSink[21] = minDigits + separator;
    return (UTF16 *)g_onlSink[19];
}

// 0x102610 SendPlayerList: p=EDX (fastcall dummy first), esi kept; 0x102730 AllPeersReady: __stdcall.
void __fastcall SendPlayerList(int unused, CNetPlayer *p) { OnlFast(0, (int)p); }   // esc213: unpinned (dead ECX dummy dropped), p=EDX via the fastcall sink
bool __stdcall AllPeersReady(CNetPlayer *p) { g_onlSink[31] = (int)p; LEAF_CLOBBER(); return g_onlSink[30] != 0; }
// esc213: pinned so LTCG keeps the declared conventions (unpinned: SendPlayerList p=EAX, AllPeersReady p=EAX caller-pop).
PIN_FUNC(AllPeersReady);
extern "C" __declspec(dllexport) int HarnessEntry(int a, int b, int c)
{
    g_onlSink[0] = g_screenLobby.Open(a);       // 0x6D69A: push arg; mov eax,screen; call
    AlignedCaller1(a);
    AlignedCaller2(b);
    g_screenLobby.Slot1();
    g_screenLobby.CB3OnlineLobbyPage::Slot0();     // virtual-only in the game (the screen manager)
    g_screenLobby.AddEntry(0x4e, 7, false);     // text in ESI, this in EAX
    g_screenLobby.AddEntry(0x1f, 0xa, false);
    g_screenLobby.ScrollBack();
    g_screenLobby.SetRowCallbacks(a);
    g_onlSink[6] = OnlineAveragePing();
    OnlineLoadGameInfo();
    g_screenLobby.SetRowStyle(a, b);
    g_screenLobby.SetRowBars(a, b);
    g_screenLobby.UpdateLatency();
    g_screenLobby.ClearRow(a);
    g_screenLobby.UpdateBuddyBanningMode();
    g_screenLobby.Func_A2DC0();
    g_screenLobby.Func_9FA60();
    g_screenLobby.UpdateSelectPlayerPageMode();
    g_screenLobby.UpdateNormalPageMode();
    g_screenLobby.UpdateBuddyDetailsPageMode();
    g_screenLobby.UpdateNATData();
    g_screenLobby.Func_9F7D0();
    g_screenLobby.HandleError(c);
    g_screenLobby.BuildGameOptionsText();
    if (!g_screenLobby.CheckCarClassLimit((CgsID)b * c, g_localPlayerKey.m_32))     // callers test AL
        g_onlSink[13] = 1;
    g_screenLobby.SetRowLabel(g_screenLobby.At<int>(0x1388), (const char *)b, c != 0, ((const char *)b)[0x32] != 0);
    g_screenLobby.SetPlayerHeadsetStatus(g_screenLobby.At<int>(0x1388), c, a != 0, ((const char *)b)[0x32] != 0);
    g_screenLobby.SetRowIcon(a, (CgsID)b * c, c);
    OnlineCheckLobbyReady();
    g_onlSink[12] = g_screenLobby.GetCarClass((CgsID)b * c);
    g_screenLobby.ClosePopup();
    g_onlEsc2[0] = (void *)OnPlayerListEvent;
    g_onlEsc2[1] = (void *)OnPlayerName;
    g_onlEsc2[2] = (void *)OnlineIconSize;
    g_onlEsc2[4] = (void *)OnlineArrowsDraw;
    return g_screenLobby.FindEntry(b);
}

// Other game callers of WStrFormat (0x2C0B8 style, as in string_001.drv.cpp) pass real %1..%4
// args; without them LTCG folds the constant args and arg4 leaves EBX (esc50).
static const UTF16 *volatile g_wfText[6];
static UTF16 g_wfBuf[2][8];
static volatile int g_wfSink;
extern "C" __declspec(dllexport) void HarnessFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *a)
{
    WStrFormat(dst, fmt, g_wfText[0], a, 0, 0);
    WStrFormat(g_wfBuf[0], fmt, a, 0, 0, 0);
    g_wfSink += *WStrFormat(g_wfBuf[1], g_wfText[1], g_wfText[2], g_wfText[3], g_wfText[4], g_wfText[5]);
}
