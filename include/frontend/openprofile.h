// Helpers of the profile screen (src/frontend/screens/newprofile.cpp, 0x7CD40-0x7CF30).
#ifndef FRONTEND_OPENPROFILE_H
#define FRONTEND_OPENPROFILE_H

#include "frontend/screenmgr.h"

// 0x7CD40 (screen=ESI; called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): makes the profile screen
// current and opens its widgets, in STATE_WARN_LOSS (the warning about unsaved progress) or in STATE_TYPE_NAME
// (the keyboard, when no profile is in use yet: g_frontEnd.m_profileResetPending).
bool FeProfileScreenStart(CB3MyBurnoutProfileCreateNewPage *screen);

#endif
