// PC port: the main menu's merged MULTIPLAYER entry (port/frontend/mpmenu.cpp; docs/research/pc-port.md "MULTIPLAYER:
// LOCAL / ONLINE (the merged main menu)").
//
// The main menu (screen CB3MainMenuPage at g_screenMgr+0, opened by PrepareMainMenuPage 0x77DC0 from the menu-flow state
// CB3MainMenuState at g_menuFlow+0xC0) lists BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER / XBOX LIVE / DRIVER
// DETAILS. In the port ($B3_CLASSIC_MENU=1 keeps the original's menu, for tests) XBOX LIVE is gone, PC SETTINGS
// (pcsettings.h) and QUIT (not in the browser version) follow DRIVER DETAILS, and MULTIPLAYER opens a LOCAL / ONLINE choice, a port screen built from the game's own list, heading, help bar,
// prompt bar and fader widgets. LOCAL enters the game's split-screen flow (state +0x100) and ONLINE the Xbox Live
// flow (+0x610), exactly as the original rows 2 and 3 do (MainMenuNextPage 0x67B40 with g_screenMgr+4 = 2 / 3).
//
// The flow state's port override (port/src/frontend/flow/mainmenu.cpp) calls these two in place of PrepareMainMenuPage
// and in front of MainMenuNextPage.
#pragma once

class CScreenMgr;

// FLOW_MSG_ENTER of state +0xC0: opens the main menu (classic or merged); in the merged menu, coming back from the
// LOCAL or ONLINE flow (g_screenMgr+4 = 2 / 3) opens the choice instead, with that row selected. Returns true.
bool PortMainMenuOpen(CScreenMgr *mgr);

// FLOW_MSG_RESULT of state +0xC0 with result code `code`: true if handled here (the choice or PC SETTINGS opened, or B
// there re-opened the main menu); false = run the game's own handler (MainMenuNextPage for code 0), with g_screenMgr+4
// set to the original row index (0 WORLD TOUR, 1 SINGLE EVENT, 2 MULTIPLAYER, 3 XBOX LIVE, 4 DRIVER DETAILS).
bool PortMainMenuResult(int code);

// The main menu's per-frame update, in front of the game's own (port/src/frontend/screens/mainmenuupdate.cpp): A on the PC SETTINGS
// and QUIT rows, and QUIT's question. True: handled here, the game's own does not run this frame.
bool PortMainMenuUpdate();

// Test aids (port/platform/testscript.cpp): the choice screen object (`screen=mpchoice`) and its cursor word
// (`cursor mpchoice 1 up down`: 0 LOCAL, 1 ONLINE).
void *PortMpChoiceScreen();
unsigned short *PortMpChoiceCursor();
