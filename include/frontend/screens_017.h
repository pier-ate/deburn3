// Screen helpers filed in screens_017 (config/tu_split.csv tu 214, 0x7CF30-0x7E660). (p6_fe)
#ifndef FRONTEND_SCREENS_017_H
#define FRONTEND_SCREENS_017_H

#include "frontend/screenmgr.h"

// 0x7DEE0 (screen=ESI; called with g_screenMgr.m_s1810 from 0x68620): when the screen is in
// state 0x11 and the name entry (g_widgetMgr+0x4014) is not empty, stores it in the profile and
// shows the confirmation box.
void FeProfileNameEntered(C_vt_003ABEF4 *screen);

#endif
