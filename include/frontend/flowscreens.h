// Screen fields and globals the menu-flow states read and write (src/frontend/flow/). The screen
// classes in screenmgr.h keep their fields private (m_data) until the screens are decompiled, so
// the flow states reach them through the views below.
// MERGE ITEM (screenmgr.h owner): turn each view's fields into named members of the screen class
// and drop the view.
#ifndef FRONTEND_FLOWSCREENS_H
#define FRONTEND_FLOWSCREENS_H

#include "frontend/screenmgr.h"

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

#endif
