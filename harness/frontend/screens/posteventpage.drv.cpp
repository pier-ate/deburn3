// Harness driver for src/frontend/screens/posteventpage.cpp.
extern const float g_k3A7950 = 20.0f;       // 0x003A7950 (rdataconst.h)
extern const float g_k3A1234 = 115.0f;      // 0x003A1234 (rdataconst.h)
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_PLAY
#define SS_PROMPTTEXTS
#define SS_POLL
#define SS_SETPROMPT
#define SS_F0EA0
#define SS_SETTEXT
#define SS_REFRESH
#define SS_R7B
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/posteventpage.h"
#include "frontend/afterrace.h"
#include "frontend/postevent.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/crashboard.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "frontend/loadscreen.h"
#include "frontend/helpbar.h"
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

CPromptButtons g_promptButtons[10];      // q31x: frontend/widgets/messagebox.cpp
int g_buttonTextIds[10];

// The fields these functions read sit in objects whose addresses the game takes.
void *volatile g_026Escape[] = { &g_onlineStage, &g_frontEndRequest, &g_textBank, g_netSessionStorage, &g_session};   // esc284: g_promptButtons unescaped (game W0 A0)

// 0x8A730: this=EAX, player=EDI (used twice after the opaque call)
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, CPad *player)
{
    volatile int *p = &g_ssSink[g_ssSink[18]];
    p[0] = (int)screen;
    g_ssClob();
    p[1] = (int)player;
    g_ssClob2();
    p[2] += (int)player;
}

// 0xFD660 CNetSession::IsGameOwner: this=ESI (kept), calls out.
bool CNetSession::IsGameOwner() { g_ssClob(); g_ssSink[2] = m_numPlayers; g_ssSink[3] = m_localPlayerId; return m_onlineStage; }
// 0x2B220 MarkPlayersPending4, 0xFEEE0 NetAllPlayersFinished (no arguments, calls out).
void MarkPlayersPending4() { g_ssClob(); g_ssSink[24] = 4; }
bool NetAllPlayersFinished() { g_ssClob(); g_ssSink[25] = 1; return g_ssSink[26] != 0; }
// 0xCCC90 (this=ECX), 0xCD190 (this=EAX, text=EDX), 0x8A700 (three stack arguments, ret 0xC).
void CB3MessageBoxComponent::DoRelease() { ((CSsPinned *)this)->Touch(); g_ssSink[27] = 1; }
static void __fastcall SsSinkText(int a, int b) { g_ssSink[28] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkText);
void CB3MessageBoxComponent::SetText(const unsigned short *text) { SsSinkText(*(int *)((char *)this + 0x84), (int)text); }
void __stdcall FormatTextNumber(UTF16 *dst, int textId, float value)
{
    CONV_STACK(dst); CONV_STACK(textId); CONV_STACK(value);
    g_ssSink[29] = (int)dst + textId + (int)value;
    g_ssClob();
}
// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[2] = *value + 1;
    g_ssClob();
    g_ssPtr = (float *)dst;
    g_ssPtr = (float *)fmt;
}
// 0x2B100 MarkPlayersPending (no arguments, calls out).
void MarkPlayersPending() { g_ssClob(); g_ssSink[24] = 1; }
// 0x2B190 MarkPlayersPending2 (no arguments).
void MarkPlayersPending2() { g_ssClob(); }

// 0xD4700: this, a, b on the stack, c=EDX, ret 0xC (aligned frame).
static void __fastcall SsSinkFast(int a, int b) { g_ssSink[8] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    SS_ALIGNED_FRAME();
    SsSinkFast(0, c);
    g_ssSink[9] = a + b + (int)this;
    return true;
}
// 0xE9C50: this on the stack, ret 4.
void __stdcall RefreshMissingResults(CB3PostEventComponent *w)
{
    CONV_STACK(w);
    SS_ALIGNED_FRAME();
    g_ssClob();
    g_ssSink[4] = (int)w;
}
// 0xE6780 / 0xE6B70 / 0xE59A0: this=EAX, calls out.
bool ShowRaceResults(CB3PostEventComponent *w) { g_ssSink[5] = (int)w; g_ssClob(); return true; }
bool ShowTotalWins(CB3PostEventComponent *w) { g_ssSink[6] = (int)w; g_ssClob2(); return true; }
bool ShowResultStandings(CB3PostEventComponent *w) { g_ssSink[7] = (int)w + 1; g_ssClob(); return true; }
// 0xE54F0: this=EDI (used twice after the opaque call).
bool CB3PostEventComponent::PrepareSeriesStandings()
{
    CB3PostEventComponent *w = this;
    volatile int *p = &g_ssSink[g_ssSink[20]];
    g_ssClob();
    p[0] = (int)w;
    g_ssClob2();
    p[1] += (int)w;
    return true;
}
// 0x61F20: request=EBX (read first; never written), saves ESI/EDI.
void FillOnlineTeamResult(CFrontEndRequest *request)
{
    if (request->m_titleStyle != 13)
        return;
    __asm xor esi, esi
    __asm xor edi, edi
    g_ssClob();
    g_ssSink[10] = request->m_crashEvent;
    g_ssClob2();
    g_ssSink[11] = request->m_twoPlayers;
}
// 0xC8A60: value=EBX, this=ESI.
void ShowWinnerCaption(int value, CB3HeadingComponent *w)
{
    __asm xor edi, edi
    SS_ALIGNED_FRAME();
    g_ssClob();
    g_ssSink[12] = (int)w;
    g_ssSink[13] = value;
    g_ssClob2();
    g_ssSink[12] += (int)w;
    g_ssSink[13] += value;
}
// --- 0x87900 CMaskScreenView::Init callees ---
void *volatile g_026EscapeInit[] = { &g_feFade.m_strings.m_next };
// 0x6FC90 CScreen::MakeCurrent: this and instant on the stack, ret 8.
bool CScreen::MakeCurrent(bool instant)
{
    CONV_STACK_THIS();
    CONV_STACK(instant);
    g_ssClob();
    g_ssSink[14] = instant + (int)this;
    return true;
}
// 0x7CC90 FormatTextArgs: args=EAX, out/format/rest on the stack, caller-pop.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    CONV_STACK(out);
    CONV_STACK(format);
    CONV_STACK(rest);
    g_ssSink[15] = *args + *rest;
    g_ssClob();
    g_ssSink[16] = (int)out + (int)format;
}
// 0xC8F10 FeTitleSetStyle (both on the stack, ret 8, returns true).
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *widget, int style)
{
    CONV_STACK(widget);
    CONV_STACK(style);
    SS_NEED();
    g_ssClob();
    g_ssSink[2] = style + (int)widget;
    return true;
}
void CB3RaceResultsPage::Release() {}
void CB3RaceResultsPage::ReplaceRow(const SOnlineBoardRow *) {}
CB3RaceResultsPage g_screenA4;

// --- 0x87DE0 (CB3PostEventPage::Update) ---
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern CFrontEndRequest g_frontEndRequest;
void *volatile g_026Escape2[] = { &g_singleHelp, &g_frontEndRequest, &g_game, &g_onlinePlayers, &g_onlineActivePlayer };
// 0xCA090 SetHelp: this=EAX, help=EBX (two longer-lived locals take ESI/EDI), width=XMM0, list and b on the stack.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_ssF[11] = width;
    g_ssSink[2] = (int)this + m_layer;
    int x = g_ssSink[12] + 1;
    int y = g_ssSink[12] + 2;
    g_ssClob();
    g_ssSink[13] = x + (int)list + b;
    g_ssSink[14] = y + (int)help->text;
    g_ssClob();
    g_ssSink[15] = x + y + (int)help;
    return true;
}
// 0xCAD90 (virtual slot 1, called directly): this=ECX.
void CB3HelpBarComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[4] = arg; }
// 0xC8BF0 ShowMedal: this=EBX, dir/value on the stack, ret 8. esc538: two longer-lived locals take
// ESI/EDI (as the SetHelp stand-in) so `this` gets EBX as in the real body (was ESI: conv DIFF).
void CB3HeadingComponent::ShowMedal(int dir, int value)
{
    ALIGN_NEED();
    CONV_STACK(dir);
    CONV_STACK(value);
    int x = g_ssSink[28] + 1;
    int y = g_ssSink[28] + 2;
    g_ssClob();
    g_ssSink[26] = (int)this + x;
    g_ssSink[29] = x + y;
    g_ssClob2();
    g_ssSink[27] = (int)this + dir + value + y;
    g_ssSink[30] = x * y;
}
void CB3PostEventPage::Release() {}
CB3PostEventPage g_e3cDummy;     // keeps the vtable (and Slot0) alive
// 0x63A80 FeStartScreenForward: fade=EAX, result=ECX, flag=DL; calls out.
void FeStartScreenForward(CFeFade *fade, int result, bool flag)
{
    g_ssSink[22] = (int)fade;
    g_ssSink[23] = result;
    g_ssSink[24] = flag;
    g_ssClob();
}
// 0x17810 MenuBack / 0x17850 MenuUp / 0x17890 MenuDown: this=EDX.
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
// 0xCBDC0 CFeListPos::Next (this=EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

PIN_FUNC(CompareSortRecords);
PIN_FUNC(PollConfirmPrompt);

// The callers of the mask update (0x87600 and the online flow) hold 8-aligned locals.
void AlignedCaller1(unsigned __int64 mask)
{
    SS_ALIGNED_FRAME();
    ScreenSetMask(&g_screenMgr.m_postEvent, mask);
    View(&g_screenMgr.m_postEvent)->RefreshButtons();
}
void AlignedCaller2(unsigned __int64 mask)
{
    SS_ALIGNED_FRAME();
    ScreenSetMask(&g_screenMgr.m_postEvent, mask);
    View(&g_screenMgr.m_postEvent)->RefreshButtons();
}
// The callers of Init 0x87900 (this=EBX, realign16) from a plain helper with no aligned object (R7d).
static __declspec(noinline) void InitCallers(CMaskScreenView *v, const unsigned short *list, bool a)
{
    v->OpenResults(0, a);
    v->OpenStats(0, a);
    v->OpenTotals(a, list);
    v->PromptConfirm();
    v->PromptSelect();
    v->PromptCountdownStart();
}
extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *list, bool a, unsigned __int64 mask)
{
    CMaskScreenView *v = View(&g_screenMgr.m_postEvent);
    AlignedCaller1(mask);
    AlignedCaller2(mask);
    RefreshLateResults();
    InitCallers(v, list, a);
    LeavePostEventPage();
    PollSelectPrompt(v);
    PollConfirmPrompt(MaskViewArg(v));
    { static CB3PostEventPage *volatile s_vp = &g_screenMgr.m_postEvent; s_vp->Update(); }   // esc675: vtable-only (0x87DE0)
    v->UpdateAutoLeave();
    v->UpdateInput(&g_onlinePlayers[g_onlineActivePlayer]);
    v->UpdateResults(&g_onlinePlayers[g_onlineActivePlayer]);
    v->PromptCountdown();
    CScreenItemI14 *s = &g_screenA4;
    s->Update();
    s->AddRow(0);
    PrepareResultsPage(0x220000, &g_screenA4);
}


// --- 0x88890 (PrepareResultsPage) callees ---
// 0x89FE0 Open: this=EAX, flags on the stack, ret 4.
bool CB3OnlineCrashResultsPage::Open(unsigned flags)
{
    CONV_STACK(flags);
    g_ssSink[19] = (int)this;
    g_ssClob();
    g_ssSink[20] = flags;
    return true;
}
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned object.
static CVec4 *volatile g_026Align16;
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v16; g_026Align16 = &v16;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::LayPattern()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
}
// 0x89330 LayoutRaceBoard: the real body (src/frontend/screens/posteventpage.cpp, p493_fe).
extern SOnlineBoardRow g_onlineBoard[];
void *volatile g_026Escape3[] = { g_onlineBoard, &g_feFade.m_texDict.m_layers };
