// The menu flow: which menu follows which. CMenuFlow (g_menuFlow, 0x00567170, built by 0x00064230) is a state machine
// with one state per step of the menus. A state's OnMessage opens a screen (frontend/screenmgr.h), waits for its
// result and picks the next state. The classes are named after the address of their function table, because their
// real names are not known. A state is a file of its own in src/frontend/flow/.
#ifndef FRONTEND_MENUFLOW_H
#define FRONTEND_MENUFLOW_H

#include <stddef.h>
#include "cg1/statemachine.h"

class C_vt_003AC160 : public CState       // +0x18, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC148 : public CState       // +0x30, size <= 0x60: the options dialog
{
public:
    void OnMessage(int msg, int a, int b, int c);
    virtual void Slot1(int msg, int a, int b, int c);   // 0x67670 (vtable slot 1: the options dialog's result)
private:
    char m_data[0x48];
};

class C_vt_003AC118 : public CState       // +0x90, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC100 : public CState       // +0xa8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC12C : public CState       // +0xc0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1F0 : public CState       // +0xe0, size <= 0x20: picks a World Tour event
{
public:
    void OnMessage(int msg, int a, int b, int c);
    void ResetPick();                   // 0x69FF0 (this EAX): clears the tour pick, refills the four-item screen
    void Finish();                      // 0x6A100 (this EAX): sets the done flag, opens the next screen
private:
    char m_data[0x8];
};

class C_vt_003AC1D4 : public CState       // +0x100, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1B8 : public CState       // +0x120, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
    // 0x66AC0 (`this` unused and dropped; ret 0xC): shows the car chosen for the current slot.
    void ShowCar(CgsID car, int colour);
};

class C_vt_003AC178 : public CState       // +0x138, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    int m_mode;                         // +0x18 (1: "back" goes to the state at +0x1A8)
    int m_1C;
};

class C_vt_003AC16C : public CState       // +0x158, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
    unsigned char m_index;              // +0x18 the round of the tour being picked
    bool          m_picking;            // +0x19 false: the setup page, true: picking the round's vehicles
private:
    char m_data[0x6];
};
typedef char CheckSize_C_vt_003AC16C[sizeof(C_vt_003AC16C) == 0x20 ? 1 : -1];

class CFlowModeView;                    // frontend/C_vt_003AC150.h
class C_vt_003ABE3C;                    // frontend/screenmgr.h

// The online results step (see src/frontend/flow/C_vt_003AC150.cpp): follows the game mode's
// replay/ghost type and shows a status mask on the screen at g_screenMgr+0xD28.
class C_vt_003AC150 : public CState       // +0x178, size 0x30
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x6A7C0

    void UpdateSessionScreen();         // 0x6A8F0 (this=EDI)
    void Tick();                        // 0x6ADE0 (this=EAX)
    void AdvanceMode();                 // 0x6ADB0 (this=ESI)
    unsigned __int64 StatusMaskA(CFlowModeView *mode);  // 0x6B240 (this=EAX, mode=ESI; returns EDX:EAX)
    unsigned __int64 StatusMaskB(CFlowModeView *mode);  // 0x6B2D0 (this=EAX, mode=ESI; returns EDX:EAX)
    void Func_6A130(C_vt_003ABE3C *screen, int value);  // 0x6A130 (this on the stack, ret 0xC)
    void Enter0();                      // 0x6AAC0 (this=EDI)
    void Enter1();                      // 0x6AC10 (this=EDI)
    void OnButton(int button);          // 0x6AF90 (button=EAX, this=ECX)
    void Func_6A970();                  // 0x6A970 (this=EBX)
    void Func_6AE80(int a);             // 0x6AE80 (a=EAX, this=ECX)
    void Func_6A480(void *screen, bool flag);   // 0x6A480 (this on the stack, ret 0xC)

    int   m_mode;                       // +0x18 0 / 1 (online step), 2 / 3 after AdvanceMode
    float m_timer;                      // +0x1C seconds in the current step
    unsigned char m_sent[8];            // +0x20 per-player "sent" flags
    bool  m_28;                         // +0x28
};
typedef char CheckSize_C_vt_003AC150[sizeof(C_vt_003AC150) == 0x30 ? 1 : -1];

class C_vt_003AC13C : public CState       // +0x1a8, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC124 : public CState       // +0x1c8, size <= 0x18: the pause menu
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC110 : public CState       // +0x1e0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1FC : public CState       // +0x1f8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1E8 : public CState       // +0x210, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1D8 : public CState       // +0x228, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1C4 : public CState       // +0x240, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    const unsigned char *m_18;          // +0x18 the screen codes of the current sequence (ends with 3)
    bool m_1c;                          // +0x1C a sequence is running (CFlowSel1C4::m_1c)
    char m_data[0x8 - 5];
};

class C_vt_003AC15C : public CState       // +0x260, size <= 0x30
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x18];
};

class C_vt_003AC11C : public CState       // +0x290, size <= 0x20: the movie / intro screens
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC104 : public CState       // +0x2b0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1F4 : public CState       // +0x2c8, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    int m_mode;                         // +0x18 0 = choosing, 1 = a choice was opened
    int m_1C;
};

class C_vt_003AC1D0 : public CState       // +0x2e8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1BC : public CState       // +0x300, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC138 : public CState       // +0x318, size <= 0x20: the extras menu
{
public:
    void OnMessage(int msg, int a, int b, int c);

    int m_phase;                        // +0x18 0 = menu, 1 = a sub-screen is open, 2 = the movie plays
    int m_1C;
private:
    void ResultMenu(int b);             // 0x69340 (b=EAX, this on the stack, ret 4)
    void ResultSub(int b);              // 0x693F0 (b=EAX, this=ESI)
    void ResultMovie(int b);            // 0x69440 (b=EAX, this=ECX)
};

class C_vt_003AC114 : public CState       // +0x338, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC200 : public CState       // +0x350, size <= 0x18: asks whether to delete a saved profile
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1EC : public CState       // +0x368, size <= 0x18: the name of a new profile
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1DC : public CState       // +0x380, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1C0 : public CState       // +0x398, size <= 0x18: the profile screen
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC134 : public CState       // +0x3b0, size <= 0x18: the debug unlock menu
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1AC : public CState       // +0x3c8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC184 : public CState       // +0x3e0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC174 : public CState       // +0x400, size <= 0x60: the options screens
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x48];
};

class C_vt_003AC168 : public CState       // +0x460, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC158 : public CState       // +0x478, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC140 : public CState       // +0x490, size <= 0x28
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    int              m_18;
    unsigned __int64 m_returnId;        // +0x20: id of the state that entered this one
};

class C_vt_003AC120 : public CState       // +0x4b8, size <= 0x20: hints
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC10C : public CState       // +0x4d8, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1F8 : public CState       // +0x4f0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC1E0 : public CState       // +0x508, size <= 0x20: the legal / language notice before the intro movies
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1C8 : public CState       // +0x528, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1B4 : public CState       // +0x548, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);

    float m_shownTime;                  // +0x18 clock time the language screen was shown
    int   m_1C;
};

class C_vt_003AC1A4 : public CState       // +0x568, size <= 0x28
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x10];
};

class C_vt_003AC1E4 : public CState       // +0x590, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC164 : public CState       // +0x5b0, size <= 0x20: online sub-screens
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1A8 : public CState       // +0x5d0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC144 : public CState       // +0x5f0, size <= 0x20
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC17C : public CState       // +0x610, size <= 0x20: connecting to the online lobby
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC170 : public CState       // +0x630, size <= 0x90: the Xbox Live sign-in
{
public:
    void OnMessage(int msg, int a, int b, int c);

    // The other fields: SFlowState170 in src/frontend/flow/C_vt_003AC170.cpp.
    char m_data[0x80 - 0x18];
    bool m_80;                          // +0x80 (0x567820) the gamertag was copied
    bool m_81;                          // +0x81 (0x567821)
    bool m_82;                          // +0x82 (0x567822)
    char m_data83[0x90 - 0x83];
};
typedef char CheckLayout_C_vt_003AC170[offsetof(C_vt_003AC170, m_82) == 0x82 && sizeof(C_vt_003AC170) == 0x90 ? 1 : -1];

class C_vt_003AC128 : public CState       // +0x6c0, size <= 0x18
{
public:
    void OnMessage(int msg, int a, int b, int c);
};

class C_vt_003AC108 : public CState       // +0x6d8, size <= 0x20: picks the car for an online event
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1CC : public CState       // +0x6f8, size <= 0x110: messages to online friends
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0xf8];
};

class C_vt_003AC180 : public CState       // +0x808, size <= 0x28: the filter for the list of online games
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x10];
};

class C_vt_003AC154 : public CState       // +0x830, size <= 0xf8: creating an EA online account
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0xe0];
};

class C_vt_003AC130 : public CState       // +0x928, size <= 0x20: the online lobby menu
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

class C_vt_003AC1B0 : public CState       // +0x948, size <= 0x20: what follows when the lobby fails
{
public:
    void OnMessage(int msg, int a, int b, int c);
private:
    char m_data[0x8];
};

// The machine itself; a state's member name ends in its offset.
class CMenuFlow : public CStateMachine
{
public:
    CMenuFlow();

    void Init(int context, const CStateEntry *table, CStateClock *clock);
    virtual const CStateEntry *GetStates();     // slot 6, new in this class

    // 0x64490 (this in ESI): picks the first menu state when the game returns to the front end.
    void EnterFromGame();

    static const CStateEntry ms_states[];       // 0x0038A8F0 (public: CB3Game's start-up passes it to Init, 0x15A60)

private:
    C_vt_003AC160  m_state018;
    C_vt_003AC148  m_state030;
    C_vt_003AC118  m_state090;
    C_vt_003AC100  m_state0A8;
    C_vt_003AC12C  m_state0C0;
    C_vt_003AC1F0  m_state0E0;
    C_vt_003AC1D4  m_state100;
    C_vt_003AC1B8  m_state120;
    C_vt_003AC178  m_state138;
    C_vt_003AC16C  m_state158;
    C_vt_003AC150  m_state178;
    C_vt_003AC13C  m_state1A8;
    C_vt_003AC124  m_state1C8;
    C_vt_003AC110  m_state1E0;
    C_vt_003AC1FC  m_state1F8;
    C_vt_003AC1E8  m_state210;
    C_vt_003AC1D8  m_state228;
    C_vt_003AC1C4  m_state240;
    C_vt_003AC15C  m_state260;
    C_vt_003AC11C  m_state290;
    C_vt_003AC104  m_state2B0;
    C_vt_003AC1F4  m_state2C8;
    C_vt_003AC1D0  m_state2E8;
    C_vt_003AC1BC  m_state300;
    C_vt_003AC138  m_state318;
    C_vt_003AC114  m_state338;
    C_vt_003AC200  m_state350;
    C_vt_003AC1EC  m_state368;
    C_vt_003AC1DC  m_state380;
    C_vt_003AC1C0  m_state398;
    C_vt_003AC134  m_state3B0;
    C_vt_003AC1AC  m_state3C8;
    C_vt_003AC184  m_state3E0;
    C_vt_003AC174  m_state400;
    C_vt_003AC168  m_state460;
    C_vt_003AC158  m_state478;
    C_vt_003AC140  m_state490;
    C_vt_003AC120  m_state4B8;
    C_vt_003AC10C  m_state4D8;
    C_vt_003AC1F8  m_state4F0;
    C_vt_003AC1E0  m_state508;
    C_vt_003AC1C8  m_state528;
    C_vt_003AC1B4  m_state548;
    C_vt_003AC1A4  m_state568;
    C_vt_003AC1E4  m_state590;
    C_vt_003AC164  m_state5B0;
    C_vt_003AC1A8  m_state5D0;
    C_vt_003AC144  m_state5F0;
    C_vt_003AC17C  m_state610;
public:
    C_vt_003AC170  m_state630;          // public: other files read and write its m_80 / m_82
private:
    C_vt_003AC128  m_state6C0;
    C_vt_003AC108  m_state6D8;
    C_vt_003AC1CC  m_state6F8;
    C_vt_003AC180  m_state808;
    C_vt_003AC154  m_state830;
    C_vt_003AC130  m_state928;
    C_vt_003AC1B0  m_state948;
    int            m_968;
};

typedef char CheckLayout_CMenuFlow_state630[offsetof(CMenuFlow, m_state630) == 0x630 ? 1 : -1];

extern CMenuFlow g_menuFlow;            // 0x00567170

#endif
