// Layout copies and declarations for batch p17_fe (flow_018, C_vt_003AC0E8, C_vt_003AC1E8,
// awarddebug). MERGE ITEMS: fold into menuflow.h / flowscreens.h / screenmgr.h when their
// owners next touch them (members of the states instead of the *Sel structs; bool CPopupView::Show).
#ifndef FRONTEND_P17_FE_H
#define FRONTEND_P17_FE_H

#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "frontend/screens_026.h"
#include "frontend/C_vt_003AC150.h"       // ScreenRefresh

extern int g_fe_463AFC;                 // 0x00463AFC (mode selector read by 0x6C8B0)

extern unsigned short *g_fe_467730[2]; // 0x00467730 (slot 1 = the popup's text block; the array is also the prompt list)

// The state C_vt_003AC1C4 (+0x240) seen as data: a flag byte at +0x1C.
struct CFlowSel1C4 { char pad[0x1C]; bool m_1c; };
// The state C_vt_003AC1D4 (+0x100): a mode byte at +0x18.
struct CFlowSel1D4 { char pad[0x18]; char m_18; };

// 0x72600 (this=EBX, two stack arguments, ret 8): the message screen g_screenMgr.m_s0D78.
struct CScreenView0D78
{
    void *vptr;
    int   m_04;                         // +0x04 code (the result passed back to FeStartScreenForward)
    int   m_08;                         // +0x08 text id
    bool  m_0c;                         // +0x0C the prompt is showing
    bool Show(int code, int textId);    // returns true (mov al,1)
};
inline CScreenView0D78 &Screen0D78() { return *(CScreenView0D78 *)&g_screenMgr.m_s0D78; }

// 0x78DD0 (this=EBX, value=EAX): the screen g_screenMgr.m_s2A08.
struct CScreenView2A08
{
    void *vptr;
    bool Func_78DD0(int value);         // returns true (mov al,1); defined in src/frontend/screens/C_vt_003AC0F8.cpp
};
inline CScreenView2A08 &Screen2A08() { return *(CScreenView2A08 *)&g_screenMgr.m_s2A08; }

// 0x76010 (this=ESI): the screen g_screenMgr.m_s0D10 (0x55A0A0) becomes current:
// C_vt_003ABE6C::Activate (screenmgr.h, src/frontend/screens/C_vt_003ABE6C.cpp).
struct CScreenView0D10
{
    void *vptr;
    void Func_76010() { ((C_vt_003ABE6C *)this)->Activate(); }
};
inline CScreenView0D10 &Screen0D10() { return *(CScreenView0D10 *)&g_screenMgr.m_s0D10; }

// 0x8D790 (screen on the stack, ret 4).
bool __stdcall Func_8D790(C_vt_003ABF14 *screen);

// 0x70BF0 returns true (al = 1); flowscreens.h declares it void. The derived view adds +0x0C.
struct CPopupViewEx : CPopupView
{
    int m_saveCount;                    // +0x0C
    bool Show();
};

// 0x2D510 CSeries::Slot5 (this=ECX) called directly (track/series.h clashes with flowscreens.h).
struct CSeriesNextView { void Slot5(); void Restart(bool undo); };   // Restart: 0x2D4B0 (undo=AL, this=EDX)

// flow_018 helpers: 0x6B7A0 (self=EAX, code=ECX), 0x6B830 (self=EAX, a=ECX, code on the stack),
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
