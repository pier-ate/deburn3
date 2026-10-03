// Batch p23_fe: declarations for the screens at 0x76430..0x765D5, 0x813B0..0x817AF, 0x89950..0x89FD3
// and 0xAB320..0xAB848. The screen classes in screenmgr.h only know the vptr; the fields these
// functions use are laid out here as non-polymorphic views reached with a cast of the screen
// pointer. MERGE ITEMS: fold the views into the classes.
#ifndef FRONTEND_P23_FE_H
#define FRONTEND_P23_FE_H

#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fescreen.h"
#include "frontend/flowscreens.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/online/screens_C_vt_003ABF34.h"

template <class T> inline T &P23Raw(void *base, int offset) { return *(T *)((char *)base + offset); }

// 0x76430 (this=screen on the stack, mode on the stack, ret 8): opens the C_vt_003ABF4C screen
// (g_screenMgr+0x37E0) for a mode 0..2; the mode picks the title text.
bool __stdcall Func_76430(C_vt_003ABF4C *screen, int mode);

// ---- screens_027 (0x89950-0x89FE0) ----------------------------------------------------------
// The screen at g_screenMgr+0x3294 (C_vt_003ABF7C, CChoiceView in flowscreens.h) really has fields at
// +0x64 / +0x68 as well.
struct CChoiceViewFull
{
    void *vptr;                         // +0x00
    int   m_choiceA;                    // +0x04
    int   m_choiceB;                    // +0x08
    char  pad0c[0x64 - 0x0c];
    int   m_64;                         // +0x64 the mode CChoiceView::Show was called with
    int   m_68;                         // +0x68 cleared when the mode is 0
    char  pad6c[4];
};
// 0x89950 (this=ESI, mode on the stack, ret 4; returns true): CChoiceView::Show, which flowscreens.h
// declares void. MERGE ITEM: make CChoiceView::Show bool and define it as this.
bool __stdcall ChoiceViewShow(CChoiceView *self, int mode);
// 0x89C70 (this=EAX; not decompiled): lays the choice screen out.
void Func_89C70(CChoiceView *self);

// 0x89DC0 is C_vt_003ABE0C::Func_89DC0 (screenmgr.h): this on the stack, flag=AL, ret 4, returns true.
// c_vt_003AC150.h declares ScreenRefresh(bool, C_vt_003ABE0C *) void for it. MERGE ITEM: replace by Func_89DC0.

// C_vt_003ABE0C (g_screenMgr+0xD1C): the fields Slot0 / FeScreenRefresh use.
struct CScreenView0C
{
    void                 *vptr;         // +0x00
    const unsigned short *m_04;         // +0x04 the text shown last (set to 0 by FeScreenRefresh)
    bool                  m_08;         // +0x08 flag: show the session text line
    char                  pad09[3];
};

// The object at g_session+0x1B8: slot 17 returns a text pointer (0x89EE0).
struct ISessionText
{
    virtual void S00();
    virtual void S01();
    virtual void S02();
    virtual void S03();
    virtual void S04();
    virtual void S05();
    virtual void S06();
    virtual void S07();
    virtual void S08();
    virtual void S09();
    virtual void S10();
    virtual void S11();
    virtual void S12();
    virtual void S13();
    virtual void S14();
    virtual void S15();
    virtual void S16();
    virtual const unsigned short *Text();   // slot 17 (+0x44)
};

// Static .data tables the icon-row widget (C_vt_003AB5B0::Setup) reads: per icon 8 bytes.
extern float g_fe_404670[], g_fe_404678[], g_fe_404680[], g_fe_4A2E10[], g_fe_4046A0[], g_fe_404690[];
extern float g_fe_403D70[], g_fe_403D78[], g_fe_403D80[], g_fe_4A2D20[], g_fe_403DA0[], g_fe_403D90[];

// ---- C_vt_003ABE9C (0x813B0-0x817AF) --------------------------------------------------------------
// The extras list screen (g_screenMgr+0x1030).
struct CExtrasListView
{
    void       *vptr;                   // +0x00
    int         m_cursor;               // +0x04 the selected entry
    int         m_08;                   // +0x08 (-1 after Open)
    CFeListPos  m_list;                 // +0x0C
    CMenuItem   m_items[5];             // +0x10 stride 8
    char        pad38[4];
};
// 0x813B0 (this on the stack, ret 4; returns true): CExtrasList::Close in flowscreens.h, which declares
// it void. MERGE ITEM: make it bool (the game sets al = 1) and define it as this.
bool __stdcall ExtrasListOpen(CExtrasList *list);
// 0x816D0 (page=ESI): rebuilds the icon row of the extras screen for a list entry 0..4.
void Func_816D0(int page);


// ---- C_vt_003AC0B8 (0xAB320-0xAB848): the game-filter options screen (g_screenMgr+0xAEA0) ----
#include "frontend/menudesc.h"
// The record passed by the flow state (0x6F0E0): the rows' starting values.
struct SLobbyFilter
{
    int   kind;                         // +0x00 one of the 11 values of the third row
    short a;                            // +0x04 first value of the second row
    short b;                            // +0x06 value of the first row
};
struct CScreenView0B8
{
    void         *vptr;                 // +0x00
    int           m_04;                 // +0x04 third row's index (0..10)
    int           m_08;                 // +0x08 second row's value (0..3)
    int           m_0c;                 // +0x0C first row's value (0..5)
    SMenuHeader   m_header;             // +0x10 count = the selected row, columns = 3
    SMenuBody     m_body[3];            // +0x14 stride 0x14
    const SLobbyFilter *m_filter;       // +0x50
};

#endif
