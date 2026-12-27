// Declarations for the menu-flow state CB3OnlineOptimatchState and messagescreen.cpp / screens_005.cpp.
#ifndef FRONTEND_GAMEBROWSERVIEW_H
#define FRONTEND_GAMEBROWSERVIEW_H

// 0xA9590 CB3OnlineOptimatchMenuPage::Activate (this on the stack, ret 0xC) seen on the lobby list screen
// g_screenMgr.m_s9550. gamebrowser.h cannot be included next to screenviews.h
// (SOnlineRow is defined in both), so the flow state calls it through this partial view of the class.
// The view must carry the real class name, or the call does not link.
#ifndef FRONTEND_ONLINE_GAMEBROWSER_H
class CB3OnlineOptimatchMenuPage
{
public:
    bool Activate(int mode, void *filter);      // 0xA9590 (this on the stack, ret 0xC)

    int m_pad00[2];
    int m_trackLo, m_trackHi, m_gameId, m_gameMode;     // +0x08 of the chosen game, as in the class itself
};
#endif
typedef CB3OnlineOptimatchMenuPage CLobbyScreenView;

#endif
