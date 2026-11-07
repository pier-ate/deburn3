// Declarations for batch p417_fe (C_vt_003AC180 flow state, screens_004/005).
#ifndef FRONTEND_P417_FE_H
#define FRONTEND_P417_FE_H

// 0xA9590 COnlineScreen3ABE74::Activate (this on the stack, ret 0xC) seen on the lobby list screen
// g_screenMgr.m_s9550. screens_C_vt_003ABE74.h cannot be included next to p23_fe.h
// (SOnlineRow is defined in both), so the flow state calls it through this partial view of the class.
// The view must carry the real class name: under its own name (CLobbyScreenView, before esc591) the call
// stayed unresolved in the whole-program link, Activate lost its only caller there and realigned itself
// (`and esp,-8`), which is not the game's frame (final-link.md "esc591").
// MERGE ITEM: drop the view when the two headers are unified (include screens_C_vt_003ABE74.h instead).
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE74_H
class COnlineScreen3ABE74
{
public:
    bool Activate(int mode, void *filter);      // 0xA9590 (this on the stack, ret 0xC)
};
#endif
typedef COnlineScreen3ABE74 CLobbyScreenView;

#endif
