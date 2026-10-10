// Declarations for batch p417_fe (C_vt_003AC180 flow state, screens_004/005).
#ifndef FRONTEND_P417_FE_H
#define FRONTEND_P417_FE_H

// 0xA9590 COnlineScreen3ABE74::Activate (this on the stack, ret 0xC) seen on the lobby list screen
// g_screenMgr.m_s9550. screens_C_vt_003ABE74.h cannot be included next to p23_fe.h
// (SOnlineRow is defined in both), so the flow state calls it through this view.
// MERGE ITEM: fold into COnlineScreen3ABE74 when the two headers are unified.
struct CLobbyScreenView
{
    bool Activate(int mode, void *filter);
};

#endif
