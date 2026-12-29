// Harness driver for src/frontend/screens/mainmenu.cpp (0x77DC0 PrepareMainMenuPage, the main menu's start:
// one call site, 0x67B2C in 0x67A90, pushes &g_screenMgr).
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#define SS_R7B
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/screenmgr.h"
#include "app/feloader.h"
#include "audio/musicplayer.h"

extern "C" char g_feLoaderStorage[0x300];
char g_feLoaderStorage[0x300];
#pragma comment(linker, "/alternatename:?g_frontEnd@@3UCB3FrontEnd@@A=_g_feLoaderStorage")
#define g_lobbyLoggedIn IN_OBJECT(g_netSession, 0x939e, bool *)  // 0x57BD1E
void *volatile g_escapeFlag011 = &g_lobbyLoggedIn;
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape011[] = { g_feLoaderStorage, &g_textBank, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase, &g_frontEndShared.m_timer, &g_frontEndShared.m_screen };

// 0x152E0 CB3FrontEnd::StopMovieSound: this on the stack (ret 4).
void CB3FrontEnd::StopMovieSound()
{
    CONV_STACK_THIS();
    g_ssSink[3] = (int)this;
    g_ssClob();
}

bool __stdcall PrepareMainMenuPage(CScreenMgr *mgr);   // esc535: returns true (mov al,1 at 0x780AF); the caller ignores it

extern "C" __declspec(dllexport) void HarnessEntry()
{
    PrepareMainMenuPage(&g_screenMgr);
}
