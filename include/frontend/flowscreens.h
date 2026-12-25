// Screen fields and globals the menu-flow states read and write (src/frontend/flow/). The screen
// classes in screenmgr.h keep their fields private (m_data) until the screens are decompiled, so
// the flow states reach them through the views below.
// MERGE ITEM (screenmgr.h owner): turn each view's fields into named members of the screen class
// and drop the view.
#ifndef FRONTEND_FLOWSCREENS_H
#define FRONTEND_FLOWSCREENS_H

#include "frontend/screenmgr.h"
#include "game/eventrequest.h"      // g_eventRequest

// C_vt_003ABFBC (g_screenMgr+0xF14, 0x55A2A4): the debug unlock menu ("Unlock All" / "Lock All" /
// "Show All Race Awards"); flow state C_vt_003AC134 clears the three fields before Activate.
struct CUnlockMenuView
{
    void *vptr;
    int   choice;                       // +0x04 2 / 3 = the two award views
    int   m_08;
    int   m_0C;
};
inline CUnlockMenuView &UnlockMenu() { return *(CUnlockMenuView *)&g_screenMgr.m_s0F14; }

// Race-award view settings (0x463C98..0x463D50; owner unknown, near g_flowMessage 0x463C48).
extern int  g_fe_463C98;                // 0x00463C98
extern bool g_fe_463CE5;                // 0x00463CE5
extern bool g_fe_463D50;                // 0x00463D50


// ---- W4A (wave 4) additions ----------------------------------------------------------------

// The event request (g_eventRequest, 0x463AF0; game/eventrequest.h) as the flow states read and
// write it. MERGE ITEM (eventrequest.h owner): fold these members into CEventRequest.
struct CEventView
{
    int    m_state;                     // +0x00 (flow.h's g_fe_463AF0)
    int    m_mode;                      // +0x04 0..4
    int    m_rules[3];                  // +0x08
    char   pad14[0x24 - 0x14];
    int    m_numCars;                   // +0x24
    char   pad28[0x30 - 0x28];
    int    m_slot;                      // +0x30 the car slot being picked
    char   pad34[0x3C - 0x34];
    int    m_shade[8];                  // +0x3C per-slot shade/colour choice
    char   pad5C[0x80 - 0x5C];
    CgsID  m_cars[8];                   // +0x80 (+0x78 is read as m_cars[-1])
    int    m_colours[8];                // +0xC0
};
inline CEventView &EventView() { return *(CEventView *)&g_eventRequest; }


// The screen at g_screenMgr+0x2B8 (C_vt_003AC044, the car-selection view; src/frontend/screens/ will
// give it members). 0x717B0 is its method that shows a car for a slot: this and nine arguments
// on the stack, ret 0x28.
struct CCarShowView
{
    void *vptr;                         // +0x00
    char  pad04[0x14];
    int   m_phase;                      // +0x18 0 or 1 (which side of a pair the slot is on)
    char  pad1C[0x38 - 0x1C];
};
inline CCarShowView &CarShow() { return *(CCarShowView *)&g_screenMgr.m_s02B8; }
// 0x717B0 (as C_vt_003AC044::Show): shade of the slot, the owner id (0 = none) and whether it is a
// team event, a flag, a constant 1, then the car and its colour. esc394: isTeam/flag/one are bools: the
// callers push bool results unextended (0x66B4C push eax after IsTeamEvent; flag from a byte slot read
// as a dword) and the body reads `one` as a byte (0x717E5 mov cl,[ebp+0x20]). Returns true (0x71ADD mov al,1); both
// callers ignore it.
bool __stdcall OpenCarShow(CCarShowView *screen, int shade, CgsID owner, bool isTeam, bool flag, bool one,
                           CgsID car, int colour);

// 0x463C08: the lobby slot the front end is looking at (an id and a type; 2 = a player).
struct CLobbySlot
{
    CgsID id;                           // +0x00
    int   type;                         // +0x08
};
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463C08 IN_OBJECT(g_eventRequest, 0x118, CLobbySlot **)  // 0x00463C08
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64


// The screen at g_screenMgr+0x3294 (C_vt_003ABF7C): two stored choices and a method that shows
// the screen in a mode (0x89950: this=ESI, mode on the stack, ret 4).
struct CChoiceView
{
    void *vptr;                         // +0x00
    int   m_choiceA;                    // +0x04
    int   m_choiceB;                    // +0x08
    void  Show(int mode);               // 0x00089950
};
inline CChoiceView &ChoiceScreen() { return *(CChoiceView *)&g_screenMgr.m_s3294; }
// 0x89950 is defined as ChoiceViewShow (screens_027.cpp, stdcall free function); Show forwards to it
// so callers reach that one definition (esc54: was B3_MVP-only, an alias in the final link).
bool __stdcall ChoiceViewShow(CChoiceView *self, int mode);
inline void CChoiceView::Show(int mode) { ChoiceViewShow(this, mode); }

// The screen at g_screenMgr+0xFF8 (C_vt_003ABFB4). 0x80730 opens it for two choices (this on the
// stack, ret 4; a=EAX, b=EBX).
struct CDetailView
{
    void *vptr;                         // +0x00
    char  pad04[8];
};
inline CDetailView &DetailScreen() { return *(CDetailView *)&g_screenMgr.m_s0FF8; }
bool __stdcall OpenDetail(CDetailView *screen, int a, int b);   // 0x00080730 (returns true: mov al,1)


// ---- screens of the 0x1030..0x1090 group (the extras menu, 0x692B0) ------------------------------
// C_vt_003ABE9C (g_screenMgr+0x1030, 0x55A3C0): the list; m_cursor (0x55A3C4) is its selection.
struct CExtrasList
{
    void *vptr;                         // +0x00
    int   m_cursor;                     // +0x04
    char  pad08[0x30];
    void  Close();                      // 0x000813B0 (this on the stack, ret 4)
};
inline CExtrasList &ExtrasList() { return *(CExtrasList *)&g_screenMgr.m_s1030; }
// 0x813B0 is ExtrasListOpen (src, stdcall); "Close" is a misnomer kept for the matched callers.
// Forwarder in every build since esc54 (was B3_MVP-only, an alias in the final link).
bool __stdcall ExtrasListOpen(CExtrasList *list);
inline void CExtrasList::Close() { ExtrasListOpen(this); }

// C_vt_003AC004 (+0x1068, 0x55A3F8): m_04 (0x55A3FC) is a movie id.
struct CExtrasSlide
{
    void *vptr;                         // +0x00
    int   m_movie;                      // +0x04 (Show runs its goal-group loop index through it)
    int   m_08;                         // +0x08 (Show clears it before the group loop, esc472)
    char  pad0C[4];
    bool  Show();                       // 0x00082350 (this=EAX; returns true, p458_fe: was void)
};
inline CExtrasSlide &ExtrasSlide() { return *(CExtrasSlide *)&g_screenMgr.m_s1068; }

// C_vt_003ABF5C (+0x1078, 0x55A408).
struct CExtrasCredits
{
    void *vptr;
    char  pad04[0x14];
    // esc694: __stdcall (a member's `this` is then pushed) while the body is a draft the whole-program link
    // does not compile: the unresolved call took this in ECX (ResultMenu 0x69340).
    bool __stdcall Show();              // 0x00080BD0 (this on the stack, ret 4; returns true, p580: was void)
};
inline CExtrasCredits &ExtrasCredits() { return *(CExtrasCredits *)&g_screenMgr.m_s1078; }

// C_vt_003AC03C (+0x1090, 0x55A420).
struct CExtrasMode
{
    void *vptr;
    char  pad04[0xC];
    // 0x00081090 (this and mode on the stack, ret 8): C_vt_003AC03C::Show (screenmgr.h).
    void  Show(int mode) { ((C_vt_003AC03C *)this)->Show(mode); }
};
inline CExtrasMode &ExtrasMode() { return *(CExtrasMode *)&g_screenMgr.m_s1090; }

// C_vt_003ABEFC (+0x37E4, 0x55CB74), the movie screen: 0x782F0 starts a movie (this and two flags
// on the stack, movie id in EAX, ret 0xC).
struct CMovieScreen
{
    char  pad00[4];
    int   m_04;
    float m_fade;                       // +0x08 the fade time of the kind
    bool  m_0c;
    bool  m_0d;
    bool  m_0e;
    bool  m_0f;
    bool  Play(int movie, int a, bool b);
};
inline CMovieScreen &MovieScreen() { return *(CMovieScreen *)&g_screenMgr.m_s37E4; }


// The popup screen at g_screenMgr+0x3184 (C_vt_003AC0E8, 0x55C514): the memory-card / save prompt.
struct CPopupView
{
    void *vptr;                         // +0x00
    int   m_page;                       // +0x04 which prompt is showing (4 / 5 lead to other states)
    int   m_result;                     // +0x08 0 = open, 2 / 3 = a choice was made
    int   m_saveCount;                  // +0x0C saves found on the selected unit (set by Show)
    bool  Show();                       // 0x00070BF0 (this=ESI; returns true)
    void  Notify(int id);               // 0x00070E60 (this=ECX, id on the stack, ret 4)
    void  Start();                      // 0x00070ED0 (this on the stack, ret 4)
};
inline CPopupView &PopupScreen() { return *(CPopupView *)&g_screenMgr.m_s3184; }

#endif
