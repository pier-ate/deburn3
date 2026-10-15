// Screen helpers filed in screens_017 (config/tu_split.csv tu 214, 0x7CF30-0x7E660). (p6_fe)
#ifndef FRONTEND_SCREENS_017_H
#define FRONTEND_SCREENS_017_H

#include "frontend/screenmgr.h"

// 0x7DEE0 (screen=ESI; called with g_screenMgr.m_s1810 from 0x68620): when the screen is in
// state 0x11 and the name entry (g_widgetMgr+0x4014) is not empty, stores it in the profile and
// shows the confirmation box.
void FeProfileNameEntered(C_vt_003ABEF4 *screen);

// 0x7DFA0 (screen=EAX; called with g_screenMgr.m_s1810 from 0x68620): confirm on the name screen.
void FeProfileNameConfirm(C_vt_003ABEF4 *screen);

// 0x7DBD0 (key=EAX, screen=ECX; called with g_screenMgr.m_s1810 from 0x68620): profile/save menu
// key handler (placeholder name).
void FeProfileMenuKey(C_vt_003ABEF4 *screen, int key);
// 0x7D8B0 (mode=EDI, screen=ESI, not decompiled; placeholder name): opens the prompt for a state.
void FeProfileMenuSetup(int mode, C_vt_003ABEF4 *screen);

// Field view of C_vt_003AC0B0 (g_screenMgr+0x17D8).
struct SSimpleScreenView
{
    void           *vtable;             // +0x00
    int             state;              // +0x04
    unsigned short *text;               // +0x08 text buffer (0x100 characters)
};

// 0x7E0D0 (screen=ESI; called with g_screenMgr.m_s17D8 from 0x68980): the save-delete screen's start.
bool FeDeleteScreenStart(C_vt_003AC0B0 *screen);

#endif
