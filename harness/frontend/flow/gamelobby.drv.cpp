// Harness driver for src/frontend/flow/gamelobby.cpp.
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/online/lobbyflow.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "frontend/flowscreens.h"
#include "frontend/online/gameoptions.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/creategame.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" int __cdecl _purecall() { return 0; }
extern const char *const g_onlineLocales[12] = {    // q18x: cg1/timer/timer.cpp has it
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};

static void (*volatile g_clob)();
static volatile int g_sink[8];

// 0x463B70/0x463B74 are one pair in the game's .data (HandleResult 0x6DAC0 indexes (&g_onlineCarId)[slot * 2 + 1]
// as 0x463B74 + slot * 8): keep them adjacent here (grouped sections sort by the $ suffix).
// esc88: 0x463B0C (g_numEventPlayers) .. 0x463BCF is one block in the game (src SLobbyRaceBlock view): lay the
// count, the pairs and the race args out at the game's offsets (+0x64, +0xA4). Arrays are 8-aligned,
// so the count sits at 4 mod 8 (the game's 0x463B0C too) behind one int of padding.
#pragma data_seg(".hpair$a")
int   g_fe_463B08_pad = 1;
#pragma data_seg(".hpair$a1")
#pragma data_seg(".hpair$b")
int   g_fe_463B10_pad[24] = { 1 };
#pragma data_seg(".hpair$c")
#pragma data_seg(".hpair$d")
#pragma data_seg(".hpair$e")
int   g_fe_463B78_pad[14] = { 1 };
#pragma data_seg(".hpair$f")
#define g_tourCarColours IN_OBJECT(g_eventRequest, 0xc0, int (*)[])  // 0x00463BB0
#pragma data_seg()

// 0x9C360: this and four ints on the stack (ret 0x14); holds an 8-aligned object in the original.
bool CB3OnlineJoinGamePage::Prepare(const char *a, int b, const char *c, int d)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    ALIGN_NEED();
    g_sink[2] = (int)this + (int)a + b + (int)c + d;
    g_clob();
    return true;
}
// 0x9E880: this in ESI.
void CB3OnlineJoinGamePage::JoinWithPassword()
{
    ALIGN_NEED();
    g_sink[3] = (int)this;
    g_clob();
    g_sink[4] = (int)this;
    g_sink[5] = *(int *)((char *)this + 4);
}
// 0x9EA00: this=EAX.
void CB3OnlineJoinGamePage::HideDialog()
{
    ALIGN_NEED();
    g_sink[6] = (int)this;
    g_clob();
}

// 0x1BC710 / 0x1BC640: this=ECX, out on the stack (ret 4); fill the record.
void CLobbyClient::GetGameInfo(SLobbyGameInfo *out)
{
    // h11c: no CONV_STACK(out): the real body (0x1BC710) does not keep the pointer; the pin made ShowLobbyCar's `info` escape
    out->m_name = (const char *)this;
    out->m_trackLo = 1;
    g_clob();
}
int CLobbyClient::GetGameParams(SLobbyGameParams *out)
{
    CONV_STACK(out);
    out->m_gameId = (int)this;
    __asm { xor ecx, ecx
            xor edx, edx }
    return 0;
}
typedef void (CLobbyClient::*PFN_GetInfo)(SLobbyGameInfo *);
typedef int (CLobbyClient::*PFN_GetParams)(SLobbyGameParams *);
PIN_METHOD(CLobbyClient, GetGameInfo, PFN_GetInfo);
PIN_METHOD(CLobbyClient, GetGameParams, PFN_GetParams);
// 0x9EA20: this=EAX, arg on the stack (ret 4).
bool CB3OnlineLobbyPage::Open(int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();   // esc158: aligned in the game (alignscan); keeps ApplyCarResult's EBX save at entry
    g_sink[0] = (int)this;
    g_clob();
    g_sink[1] = arg;
    return true;
}
void CB3OnlineLobbyPage::Update() {}
void CB3OnlineLobbyPage::Release() {}

#include "training.state.cpp"

// Stand-ins for 0x6DE50 ShowLobbyCar's callees.
static void *volatile g_scEsc[4];
#include "gamemodes/onlinemodeglobals.h"
extern const int g_listClassOfCategory[8]; extern const int g_listClassOfCategory[];
const int g_vehicleCategory[ONL_NUM_VEHICLES] = { 0 };
// 0xFD660 CNetSession::IsGameOwner: this=ESI (kept), calls out.
bool CNetSession::IsGameOwner() { g_clob(); g_sink[6] = m_numPlayers; g_sink[7] = m_localPlayerId; return m_onlineStage; }
// 0x29B20 CNetSession::GetHostId: this=EAX.
int CNetSession::GetHostId() { g_sink[5] = (int)this; g_clob(); return g_sink[4]; }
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
// 0x158A60: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { g_sink[2] = (int)id + (int)(id >> 32); g_clob(); return g_sink[3]; }
// 0x157440: this, cls and n on the stack (ret 0xC), returns EDX:EAX.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    CONV_STACK_THIS();
    CONV_STACK(cls);
    CONV_STACK(n);
    g_sink[4] = cls + n;
    g_clob();
    return ((CgsID)g_sink[5] << 32) | (unsigned)g_sink[6];
}
// 0x717B0: ten stack dwords, ret 0x28.
bool __stdcall OpenCarShow(CB3CarSelectPage *screen, int shade, CgsID owner, bool isTeam, bool flag, bool one,
                           CgsID car, int colour)
{
    CONV_STACK(screen);   // esc363: the game pushes screen too (ten dwords, ret 0x28); unpinned it went to EAX
    g_scEsc[0] = screen;
    g_sink[1] = shade + isTeam + flag + one + colour + (int)owner + (int)car;
    g_clob();
    return true;
}
void *volatile g_ocsPin = (void *)&OpenCarShow;     // h11c: all ten arguments on the stack, as in the game (0x6DE50 -> 0)

// ---- 0x6D100 (CB3OnlineGameCreateState::OnMessage) callees ----
#define g_gameOptionsScreen IN_OBJECT(g_screenMgr, 0xb570, unsigned char (*)[0x1000])  // 0x00564900
extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag) { g_sink[0] = (int)lobby + tag; g_clob(); return (LobbyInfoT *)g_sink[1]; }
void SetTitleKey(const char *key) { g_sink[2] = (int)key; g_clob(); }
// 0x1B7AB0: this=ECX, id on the stack (ret 4).
void CNetSession::SetGameID(int id) { CONV_STACK(id); g_sink[3] = (int)this + id; g_clob(); }
// 0x1B81B0: this=ECX.
void CNetSession::ClearBufferedMessages() { g_sink[4] = (int)this; g_clob(); }
void *volatile g_pinLobbyApi[] = { (void *)&LobbyApiGetInfo, (void *)&SetTitleKey };
typedef void (CNetSession::*PFN_N1)(int);
typedef void (CNetSession::*PFN_N0)();
PIN_METHOD(CNetSession, SetGameID, PFN_N1);
PIN_METHOD(CNetSession, ClearBufferedMessages, PFN_N0);
// 0x1B7CC0: this=ESI (kept), calls out.
void CNetSession::ClearAllPlayers() { g_clob(); g_sink[5] = m_numPlayers; g_sink[6] = m_localPlayerId; }
// 0xFDAC0: this=EDI (kept), calls out.
void CNetSession::ResetNATStatusData()
{
    char *p = (char *)this;
    g_clob();
    for (int i = 0; i < 4; i++) {
        g_clob();
        g_sink[7] += p[i];
    }
    g_sink[0] = p[5];
}
// 0x98050: this on the stack (ret 4).
bool CB3OnlineGameCreateOptionsPage::Activate() { CONV_STACK_THIS(); ALIGN_NEED(); g_sink[1] = (int)this; g_clob(); return true; }
// 0x989F0: this=EDI (kept).
void CB3OnlineGameCreateOptionsPage::OnKeyboardDone()
{
    char *p = (char *)this;
    g_clob();
    for (int i = 0; i < 4; i++) {
        g_clob();
        g_sink[2] += p[i];
    }
    g_sink[3] = p[5];
}
// 0x98B70: this=EAX.
void CB3OnlineGameCreateOptionsPage::CloseKeyboard() { g_sink[4] = (int)this; g_clob(); }
// 0x98E80: both on the stack (ret 8); holds an 8-aligned frame.
bool __stdcall PrepareGameCreatePage(void *screen, void *request)
{
    CONV_STACK(screen);
    CONV_STACK(request);
    ALIGN_NEED();
    g_sink[5] = (int)screen + (int)request;
    g_clob();
    return true;
}
// 0x995F0: request=EAX, screen and flag on the stack (ret 8).
bool __stdcall OpenOnlineGameOptions(void *request, void *screen, bool flag)
{
    CONV_STACK(screen);
    CONV_STACK(flag);
    ALIGN_NEED();
    g_sink[6] = (int)request;
    g_clob();
    g_sink[7] = (int)screen + flag;
    return true;
}

// ---- 0x6DAC0 (CB3OnlineLobbyState::HandleResult) callees ----
#include "game/eventrequest.h"
#include "frontend/onlineflowscreens.h"
#include "frontend/online/reportplayer.h"
#define g_leaveLobbyPending IN_OBJECT(g_eventRequest, 0x177, bool *)  // 0x00463C67
// 0xFE4D0: this=EAX, full on the stack (ret 4).
void CNetSession::ClearPendingMessages(bool full) { CONV_STACK(full); g_sink[2] = (int)this; g_clob(); g_sink[3] = full; }
// 0x5E8C0: this=EAX.
void CEventRequest::Start() { g_sink[4] = (int)this; g_clob(); }
// 0xA2DC0 / 0xA3000 / 0xA2FC0: this=EAX.
void CB3OnlineLobbyPage::OnKeyboardDone() { g_sink[5] = (int)this; g_clob(); }
void CB3OnlineLobbyPage::OpenChatKeyboard() { g_sink[6] = (int)this; g_clob(); g_sink[7] = 1; }
void CB3OnlineLobbyPage::ClosePopup() { g_sink[0] = (int)this; g_clob(); g_sink[1] = 2; }
// 0x977D0: persona=EAX, this and mode on the stack (ret 8); holds an 8-aligned frame.
bool CB3OnlineFeedbackPage::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_sink[2] = (int)persona;
    ALIGN_NEED();
    g_clob();
    return true;
}
// 0xADFE0: both on the stack (ret 8).
bool __stdcall OpenPlayerStats(void *list, const char *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[3] = (int)list + (int)settings;
    g_clob();
    return true;
}

// ---- 0x6D4C0 (CB3OnlineLobbyState::OnMessage) callees ----
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"
#include "camera/tracktables.h"
#include "frontend/randomunlock.h"
#include "gamemodes/modetext.h"
#include "gamemodes/onlinemodeglobals.h"
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "w4a_align.h"
static volatile int g_s6[24];
static void *volatile g_e6[8];
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
int g_language;
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
#include "../../../src/cg1/string/unicode.cpp"
#include "common/utf8tables.h"
// 0x63670 CFrontEndShared::Reset: this=EAX.
void CFrontEndShared::Reset() { g_s6[0] = (int)this; W4A_NEEDS_ALIGNED(); g_clob(); }
// 0x27D20 CFrontEndShared::CloseScreen: this=EAX.
bool CFrontEndShared::CloseScreen() { g_s6[1] = (int)this; g_clob(); return g_s6[2] != 0; }
// 0xFE410 CNetSession::ResetForNewEvent: this=EAX.
void CNetSession::ResetForNewEvent() { g_s6[3] = (int)this; g_clob(); }
// 0x141010 CSfxPlayer::Play: channel=EAX, the rest on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s6[4] = (int)bank;
    g_clob();
    g_s6[5] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x75DB0 CB3ErrorPage::Show: this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8).
bool CB3ErrorPage::Show(int titleId, int messageId, int prompt)
{
    CONV_STACK(titleId);
    CONV_STACK_THIS();
    int x = g_s6[10], y = g_s6[11];
    g_s6[6] = prompt;
    g_clob();
    g_s6[7] = messageId;
    g_s6[8] = messageId + titleId;
    g_s6[9] = (int)this;
    g_s6[12] = x;
    g_s6[13] = y;
    g_s6[14] = x + y;
    g_s6[15] = x - y;
    return true;
}
// 0x8D630 / 0x1582D0 / 0x9AC40 / 0x9ADB0 / 0x158640 / 0x1586A0: ids in EDX:EAX.
static volatile CgsID g_pick6;
CgsID PickRandomCrashEvent() { g_clob(); return g_pick6; }
CgsID GetEventTrack(CgsID event) { g_pick6 = event; g_clob(); return g_pick6; }
CgsID PickRandomTrackB() { g_pick6 = g_s6[16]; g_clob(); return g_pick6; }
CgsID __stdcall PickRandomTrackInRegion(int region) { CONV_STACK(region); g_pick6 = region; g_clob(); return g_pick6; }
int FindTrackIndex(CgsID id) { g_s6[17] = (int)id + (int)(id >> 32); g_clob(); return g_s6[18]; }
int GetTrackRegion(int index) { g_s6[19] = index; g_clob(); return g_s6[20]; }
// 0x2C080 FormatWithText: name=ECX, dst and fmt on the stack, cdecl.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_s6[21] = 1 << (int)&name;
    g_e6[1] = dst;
    g_e6[2] = (void *)fmt;
    g_e6[3] = (void *)name.text;
    g_clob();
}
// 0x1BDA40 CBuddyClient::SetStatusTexts: user=EAX, this=ECX, password and locale on the stack (ret 8).
struct CPin6D { void Touch(); };
void CPin6D::Touch() { g_s6[22] = (int)this; g_clob(); }
typedef void (CPin6D::*PFN_Touch6D)();
PFN_Touch6D volatile g_pinTouch6D = &CPin6D::Touch;
void CBuddyClient::SetStatusTexts(const char *user, const char *password, const char *locale)
{
    CONV_STACK(password);
    CONV_STACK(locale);
    g_s6[23] = (int)user;
    ((CPin6D *)this)->Touch();
    g_s6[0] = (int)password + (int)locale;
}
// EA's non-LTCG buddy API (cdecl, pointer arguments escape).
extern "C" void BuddyApiPresenceDiff(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_e6[4] = ref; g_e6[5] = (void *)password; g_e6[6] = (void *)locale; g_clob(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_e6[4] = ref; g_e6[7] = user; g_s6[1] = state + info + flags; g_clob(); }
PIN_FUNC(BuddyApiPresenceDiff);
PIN_FUNC(BuddyApiPresence);
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape6D[] = { &g_sfx, &g_textBank, &g_frontEndShared, &g_frontEndShared, &g_inLobbyGame, g_buddyClientStorage, &g_frontEndShared.m_screen };
CB3OnlineLobbyState g_state590;

// esc312: re-escaped g_onlineMenus, g_tourTrack, g_onlineRaceType, g_tourEvent (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape[] = { &g_screenMgrStorage, &g_netSessionStorage, &g_onlineCarId, &g_onlineCarIdHi, g_tourCarColours, &g_tourSetup, &g_localPlayerKey, &g_onlineStage, g_gameOptionsScreen, &g_numEventPlayers, &g_leaveLobbyPending, &g_eventState, &g_onlineMenus, &g_tourTrack, &g_onlineRaceType, &g_tourEvent };

CB3OnlineLobbyState g_state;
CB3OnlineJoinGameState g_state144;
CB3OnlineGameCreateState g_state1A8;
extern "C" __declspec(dllexport) void HarnessEntry(int result)
{
    g_state.ApplyOptionsResult(result);
    LobbyFlowBackToLobby(result);
    g_state.PlayerScreenResult(result);
    g_state.ApplyCarResult(result);
    g_state.HandleResult(result);
    g_state.ShowLobbyCar();
    g_state144.OnMessage(result, 0, result + 1, result + 2);
    g_state1A8.OnMessage(result, 0, result + 1, result + 2);
    g_state590.OnMessage(result, 0, result + 1, result + 2);
}
