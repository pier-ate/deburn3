// Helpers of the profile screen (src/frontend/screens/newprofile.cpp, 0x7CD40-0x7CF30).
#ifndef FRONTEND_OPENPROFILE_H
#define FRONTEND_OPENPROFILE_H

#include "frontend/screenmgr.h"

// 0x7CD40 (screen=ESI; called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): makes the profile screen
// current and opens its widgets, in state 1 (normal) or 0x11 (g_frontEnd.m_profileResetPending set).
bool FeProfileScreenStart(CB3MyBurnoutProfileCreateNewPage *screen);

#endif
