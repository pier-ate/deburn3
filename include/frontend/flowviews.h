// The members of some menu screens and menu-flow states, as twoplayer.cpp, screens/savesearch.cpp, flow/resulttitle.cpp and
// awarddebug.cpp use them: views of classes in screenmgr.h and menuflow.h, reached with a cast.
#ifndef FRONTEND_FLOWVIEWS_H
#define FRONTEND_FLOWVIEWS_H

#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "frontend/posteventpage.h"
#include "frontend/afterrace.h"           // ScreenRefresh

#define g_twoPlayerMode IN_OBJECT(g_eventRequest, 0xc, int *)  // 0x00463AFC (mode selector read by 0x6C8B0)

extern unsigned short *g_fe_467730[2]; // 0x00467730 (slot 1 = the popup's text block; the array is also the prompt list)

// The state CB3PostEventState (+0x240) seen as data: a flag byte at +0x1C.
struct CFlowSel1C4 { char pad[0x1C]; bool m_1c; };
// The state CB3TwoPlayerModeSelectState (+0x100): a mode byte at +0x18.
struct CFlowSel1D4 { char pad[0x18]; char m_18; };

// 0x72600 (this=EBX, two stack arguments, ret 8): the message screen g_screenMgr.m_confirm.
struct CScreenView0D78
{
    void *vptr;
    int   m_code;                         // +0x04 code (the result passed back to FeStartScreenForward)
    int   m_textId;                         // +0x08 text id
    bool  m_loadingShown;                         // +0x0C the prompt is showing
    bool Show(int code, int textId);    // returns true (mov al,1)
};
inline CScreenView0D78 &Screen0D78() { return *(CScreenView0D78 *)&g_screenMgr.m_confirm; }

// 0x78DD0 (this=EBX, value=EAX): the screen g_screenMgr.m_multiplayerGameOptions.
struct CScreenView2A08
{
    void *vptr;
    bool Prepare(int value);         // returns true (mov al,1); defined in src/frontend/screens/tracksetup.cpp
};
inline CScreenView2A08 &Screen2A08() { return *(CScreenView2A08 *)&g_screenMgr.m_multiplayerGameOptions; }

// 0x76010 (this=ESI): the screen g_screenMgr.m_eventFinished (0x55A0A0) becomes current:
// CB3EventFinishedPage::Activate (screenmgr.h, src/frontend/screens/resulttitle.cpp).
struct CScreenView0D10
{
    void *vptr;
    void Func_76010() { ((CB3EventFinishedPage *)this)->Activate(); }
};
inline CScreenView0D10 &Screen0D10() { return *(CScreenView0D10 *)&g_screenMgr.m_eventFinished; }

// 0x8D790 (screen on the stack, ret 4).
bool __stdcall PrepareTitleScreenPage(CB3TitleScreenPage *screen);

// Another name for CPopupView (flowscreens.h).
typedef CPopupView CPopupViewEx;

// 0x2D510 CB3ChampionshipChallenge::OnEndOfChallenge (this=ECX) called directly (track/series.h clashes with flowscreens.h).
struct CSeriesNextView { void Slot5(); void Restart(bool undo); };   // Restart: 0x2D4B0 (undo=AL, this=EDX)

// flow/twoplayer helpers: 0x6B7A0 (self=EAX, code=ECX), 0x6B830 (self=EAX, a=ECX, code on the stack),
// 0x6C8B0 (self=ECX).
void FlowStepA(CFlowSel1C4 *self, int code);
void __stdcall FlowStepB(CFlowSel1C4 *self, bool a, signed char code);
void FlowStepC(CFlowSel1D4 *self);
void FlowStepD(CFlowSel1D4 *self);      // 0x6C720 (self=EAX)

// 0x7B6C0 (awarddebug.cpp): a counter the debug menu steps by a signed amount, this=EDI, one stack argument.
struct CAwardCounter
{
    unsigned m_value;
    void Adjust(int delta);
};

// 0x67330 (no arguments).
void FlowCheckSessionEnd();

#endif
