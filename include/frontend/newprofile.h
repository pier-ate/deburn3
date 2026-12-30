// Helpers of the profile screen (src/frontend/screens/newprofile.cpp, 0x7CF30-0x7E660).
#ifndef FRONTEND_NEWPROFILE_H
#define FRONTEND_NEWPROFILE_H

#include "frontend/screenmgr.h"

// 0x7DEE0 (screen=ESI; called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): when the screen is in
// STATE_TYPE_NAME and the name entry (g_widgetMgr+0x4014) is not empty, stores it in the profile and
// asks whether to save the profile.
void FeProfileNameEntered(CB3MyBurnoutProfileCreateNewPage *screen);

// 0x7DFA0 (screen=EAX; called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): the keyboard was cancelled.
void FeProfileNameCancel(CB3MyBurnoutProfileCreateNewPage *screen);

// 0x7DBD0 (event=EAX, screen=ECX; called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): hands
// an event of the save system to the NEW PROFILE screen.
void ProcessNewProfileCardEvent(CB3MyBurnoutProfileCreateNewPage *screen, int event);
// 0x7D8B0 (mode=EDI, screen=ESI): shows the message `mode`, CB3MyBurnoutProfileCreateNewPage::MESSAGE_.
void FeProfileMenuSetup(int mode, CB3MyBurnoutProfileCreateNewPage *screen);

// 0x7E0D0 (screen=ESI; called with g_screenMgr.m_myBurnoutProfileLoad from 0x68980): opens the LOAD PROFILE screen.
bool PrepareProfileLoadPage(CB3MyBurnoutProfileLoadPage *screen);
// 0x7E660 (src/frontend/screens/profilemenu.cpp): hands an event of the save system to the LOAD PROFILE screen.
void ProcessLoadPageCardEvent(CB3MyBurnoutProfileLoadPage *s, int event);

#endif
