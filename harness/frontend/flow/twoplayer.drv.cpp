// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/flow/twoplayer.cpp.
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/flowviews.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "vehicle/snapshotbuffer.h"
#include "common/conv.h"
#include "common/pin.h"
#include "w4a_align.h"
#include "audio/musicplayer.h"
#include "frontend/menuflow.h"
#include "frontend/crasheventpick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "frontend/online/lobbypage.h"
#include "frontend/felist.h"
#include "track/series.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

CB3Game g_game;
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
CFrontEndRequest g_frontEndRequest;
extern unsigned short *g_postEventScratch[];
void *volatile g_escape[] = { &g_game, &g_frontEndShared, &g_initialMenuState, &g_twoPlayerMode, &g_frontEndRequest };

// 0x86F70 stand-in (this in ECX, textId in EAX, the rest on the stack, ret 0xC); same shape as
// flow/training's: the original has a 16-byte-aligned EBP frame.
static void (*volatile g_clobShow)();
bool CB3PlayVideoPage::Show(int textId, int style, bool arg, float value)
{
    CONV_STACK(style);
    CONV_STACK(arg);
    CONV_STACK(value);
    __declspec(align(16)) float r[4];
    g_sink[13] = (int)this;
    const float *pv = &value;
    r[0] = *pv;
    r[1] = (float)style;
    r[2] = arg ? 1.0f : 0.0f;
    r[3] = 0.0f;
    ((char *)this)[5] = (char)textId;
    ((char *)this)[9] = (char)(textId >> 8);
    ((char *)this)[10] = (char)(textId >> 16);
    g_clobShow();
    g_clobShow();
    g_sink[12] = (int)r[0];
    return true;
}
// 0x63670: this=EAX, calls out.
void CFrontEndShared::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_clob(); }
// 0x2D510: this=ECX.
void CB3ChampionshipChallenge::OnEndOfChallenge() {
    W4A_NEEDS_ALIGNED(); g_sink[0] = (int)this; g_clob(); }
// 0x72600: this=EBX, two stack args.
bool CB3ConfirmPage::Show(int code, int textId)
{
    CONV_STACK(code);
    CONV_STACK(textId);
    W4A_NEEDS_ALIGNED();
    int a = g_sink[1] + 1;
    int b = g_sink[1] + 2;
    g_clob();
    g_sink[2] = a;
    g_sink[3] = b;
    g_clob();
    g_sink[4] = a + b;
    g_sink[5] = (int)this;
    g_sink[14] = (int)this + a;
    return true;
}
// 0x78DD0: this=EBX, value=EAX.
bool CB3MultiplayerGameOptionsPage::Prepare(int value)
{
    g_sink[6] = value;
    W4A_NEEDS_ALIGNED();
    int a = g_sink[1] + 1;
    int b = g_sink[1] + 2;
    g_clob();
    g_sink[7] = a;
    g_sink[8] = b;
    g_clob();
    g_sink[9] = a + b;
    g_sink[10] = (int)this;
    g_sink[15] = (int)this + b;
    return true;
}
// 0x8D790: screen on the stack, ret 4.
bool __stdcall PrepareTitleScreenPage(CB3TitleScreenPage *screen)
{
    CONV_STACK(screen);
    g_clob();
    g_sink[11] = (int)screen;
    return true;
}
// 0x89DC0: flag=AL, screen on the stack, ret 4.
bool CB3ReplayPage::Prepare(bool flag)
{
    CB3ReplayPage *screen = this;
    CONV_STACK_THIS();
    g_sink[12] = flag;
    g_clob();
    g_sink[13] = (int)screen;
    return true;
}
// 0x73CE0: this=ECX (copied to EDI), flag=AL, three stack args (ret 0xC).
bool CB3CrashJunctionSelectPage::Start(bool flag, int a, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_sink[0] = flag;
    int t = (int)this + g_sink[6];
    W4A_NEEDS_ALIGNED();
    int i = g_sink[7] + a + b + c;
    int j = g_sink[8];
    g_clob();
    g_sink[2] = i;
    g_sink[3] = j;
    g_sink[9] = t;
    g_clob();
    g_sink[4] = i;
    g_sink[10] = j;
    g_sink[11] = t;
    return true;
}
// 0x87AD0 / 0x87B40: this=EAX, list=ECX, a on the stack (ret 4).
bool CPostEventView::OpenResults(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[0] = 1;
    int n1 = g_sink[9];
    g_sink[1] = n1 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[2] = a;
    return g_sink[3] != 0;
}
bool CPostEventView::OpenStats(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[1] = 1;
    int n4 = g_sink[9];
    g_sink[4] = n4 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[5] = a;
    return g_sink[6] != 0;
}
// 0x87BA0: this=EAX, a and list on the stack (ret 8).
bool CPostEventView::OpenTotals(bool a, const unsigned short *list)
{
    CONV_STACK(a);
    CONV_STACK(list);
    ((char *)this)[2] = 1;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[7] = a + (int)list;
    return g_sink[8] != 0;
}

CB3ReplayState g_state228;
CB3TitleScreenState g_state528;
CB3TitleSequenceState g_state568;
CB3TwoPlayerModeSelectState g_state100;
#define g_fe_55C468 IN_OBJECT(g_screenMgr, 0x30d8, int *)  // 0x0055C468
#define g_multiplayerPick IN_OBJECT(g_screenMgr, 0x2a10, unsigned (*)[5])  // 0x0055BDA0
void *volatile g_escTour2[] = { &g_tourSetup, &g_fe_55C468, g_multiplayerPick, &g_tourPairs,
                                &g_padOfPlayer1, &g_netComms };
static volatile CgsID g_sinkId;
CgsID GetPickedCrashEvent(const SCrashEventPick *picker) { g_sinkId = picker->m_index; g_clob(); return g_sinkId; }
CgsID GetEventTrack(CgsID event) { g_sinkId = event; g_clob(); return g_sinkId; }
void CNetComms::SetVoicePort(int port) { g_sink[1] = (int)this; g_sink[5] = port; g_clob(); }
bool __stdcall NameEntryActivate(void *screen) { CONV_STACK(screen); g_clob(); g_sink[2] = (int)screen; return true; }
void CB3MultiplayerNamesPage::StoreName() { g_clob(); g_sink[3] = m_keyboard; g_clob(); g_sink[6] = m_list.pos; }
void CB3MultiplayerNamesPage::HideKeyboard() { g_sink[4] = (int)this; g_clob(); }
// 0x219C0: this=EDI, player=BL.
void CInput::ReleasePlayer(char player)
{
    // Shaped like the real body (padassignment.cpp): this, the index and player all live across calls
    // (the game: this=EDI, player=BL; esc254 from ddc).
    int p = player;
    stop[p] = true;
    if (padAssigned[p] && g_sink[12]) {
        int pad = padOfPlayer[p];
        g_clob();
        g_sink[13] = pad + (int)this;
        g_clob();
        g_sink[14] = pad + p;
    }
    padAssigned[p] = 0;
    padOfPlayer[p] = player;
}

// Tour-pick globals and the five-item screen's neighbours (owners elsewhere).
#define g_requestNumOpponents IN_OBJECT(g_eventRequest, 0x18, int *)  // 0x00463B08
#define g_requestWorldEnv IN_OBJECT(g_eventRequest, 0x14c, int *)  // 0x00463C3C
#define g_fe_55C44C IN_OBJECT(g_screenMgr, 0x30bc, int (*)[4])  // 0x0055C44C
#define g_fe_559F70 IN_OBJECT(g_screenMgr, 0xbe0, int (*)[5])  // 0x00559F70
#define g_fe_559F88 IN_OBJECT(g_screenMgr, 0xbf8, bool *)  // 0x00559F88
void *volatile g_escTour[] = { &g_tourEvent, &g_tourTrack, &g_requestNumOpponents, &g_requestWorldEnv, g_fe_55C44C,
                               g_fe_559F70, &g_fe_559F88 };

// 0x79FF0 (this=EDX): the real body.
void CMenuScreen::Reset()
{
    m_cursor = 0;
    m_count = 0;
    m_titleId = 0x128;
    for (int i = 0; i < 10; i++) {
        m_textIds[i] = 0x128;
        m_alwaysDisabled[i] = true;
        m_multiOnly[i] = false;
    }
    m_singlePad = false;
}

// 0x7A030 (this=EAX), plain ret; calls out.
bool CB3MultiplayerModeSelectPage::Activate()
{
    g_sink[0] = m_count + m_cursor + m_titleId;
    g_clob();
    g_clob();
    return true;
}
// 0x6B920 (CB3PostEventState::OnMessage) callees.
// h18c: g_flowFilm escapes as well (0x6BC40), as in the whole-program link; g_language must not (h19c).
void *volatile g_escOnMsg[] = { &g_onlineStage, &g_replayRunning,
                                &g_flowFilm };
CB3PostEventState g_state240;
CB3PreEventVideosState g_state4B8;
// 0x172F0: this=EAX, one stack arg (ret 4).
void CB3Game::LeaveFor(CStageBase *t)
{
    if (mode == 5) {
        nextTask = t;
        state = 6;
    }
}
// 0x17310: this=EAX, returns al.
bool CB3Game::IsCrashMode() { g_sink[2] = (int)this; g_clob(); return g_sink[3] != 0; }
// 0xCBDC0 CFeListPos::Next: this=EAX (the real body, a leaf).
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
// 0x2D4B0 CB3ChampionshipChallenge::Restart: undo=AL, this=EDX (a tail-jumping body in the game).
static void __fastcall RestartSink(int a, int b) { g_sink[4] = a + b; g_clob(); }
PIN_FUNC(RestartSink);
void CB3ChampionshipChallenge::Restart(bool undo) { g_sink[5] = undo; RestartSink(0, (int)this); }
CB3PostEventState g_sel1;
CB3TwoPlayerModeSelectState g_sel2;

// Stand-ins for 0x6B920 / 0x6C410 (the callers).
extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int code, bool a, int c)
{
    CState *s = &g_state240;
    s->OnMessage(msg, 0, b, 0);
    s = &g_state228;
    s->OnMessage(msg, 0, b, 0);
    s = &g_state528;
    s->OnMessage(msg, 0, b, 0);
    s = &g_state568;
    s->OnMessage(msg, 0, b, 0);
    s = &g_state100;
    s->OnMessage(msg, 0, b, c);
    s = &g_state4B8;
    s->OnMessage(msg, 0, b, c);         // 0x6BC40 (p560)
    AskToConfirm(&g_sel1, code);
    OpenPostEventPage(&g_sel1, a, (signed char)code);
    OpenEventMenu(&g_sel2);
    OpenKindMenu(&g_sel2);
}
