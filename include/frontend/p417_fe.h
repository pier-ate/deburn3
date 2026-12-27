// Declarations for the menu-flow state C_vt_003AC180 and screens_004.cpp / screens_005.cpp.
#ifndef FRONTEND_P417_FE_H
#define FRONTEND_P417_FE_H

// 0xA9590 COnlineScreen3ABE74::Activate (this on the stack, ret 0xC) seen on the lobby list screen
// g_screenMgr.m_s9550. screens_C_vt_003ABE74.h cannot be included next to p23_fe.h
// (SOnlineRow is defined in both), so the flow state calls it through this partial view of the class.
// The view must carry the real class name, or the call does not link.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE74_H
class COnlineScreen3ABE74
{
public:
    bool Activate(int mode, void *filter);      // 0xA9590 (this on the stack, ret 0xC)
};
#endif
typedef COnlineScreen3ABE74 CLobbyScreenView;

#endif
