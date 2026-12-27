// Helpers of the profile screen (src/frontend/screens/newprofile.cpp, 0x7CF30-0x7E660).
#ifndef FRONTEND_NEWPROFILE_H
#define FRONTEND_NEWPROFILE_H

#include "frontend/screenmgr.h"

// 0x7DEE0 (screen=ESI; called with g_screenMgr.m_s1810 from 0x68620): when the screen is in
// state 0x11 and the name entry (g_widgetMgr+0x4014) is not empty, stores it in the profile and
// shows the confirmation box.
void FeProfileNameEntered(CB3MyBurnoutProfileCreateNewPage *screen);

// 0x7DFA0 (screen=EAX; called with g_screenMgr.m_s1810 from 0x68620): confirm on the name screen.
void FeProfileNameConfirm(CB3MyBurnoutProfileCreateNewPage *screen);

// 0x7DBD0 (key=EAX, screen=ECX; called with g_screenMgr.m_s1810 from 0x68620): profile/save menu
// key handler.
void FeProfileMenuKey(CB3MyBurnoutProfileCreateNewPage *screen, int key);
// 0x7D8B0 (mode=EDI, screen=ESI): opens the prompt for a state.
void FeProfileMenuSetup(int mode, CB3MyBurnoutProfileCreateNewPage *screen);

// Field view of CB3MyBurnoutProfileLoadPage (g_screenMgr+0x17D8).
struct SSimpleScreenView
{
    void           *vtable;             // +0x00
    int             state;              // +0x04
    unsigned short *text;               // +0x08 text buffer (0x100 characters)
};

// 0x7E0D0 (screen=ESI; called with g_screenMgr.m_s17D8 from 0x68980): the save-delete screen's start.
bool PrepareProfileLoadPage(CB3MyBurnoutProfileLoadPage *screen);

#endif
