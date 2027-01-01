// PC port: the PC SETTINGS screen in the game's front end (port/frontend/pcsettings.cpp; pc-port.md "PC settings").
//
// Reached from the main menu's PC SETTINGS row (port/frontend/mpmenu.cpp), which runs it within the main menu's own flow state, and
// from the one in the in-race pause menu (port/frontend/pausemenu.cpp; pc-port.md "PC SETTINGS in the pause menu"): the options
// flow state CB3MyBurnoutSettingsDetailState (g_menuFlow+0x400, port/src override) enters it with the pause menu's AUDIO argument
// when that row was chosen. Each of the two states hands it the screen result codes it does not know.
#pragma once

enum { kPcSettingsDone = 1 };   // the result code the screen leaves with: back to where it was opened from

// "PC SETTINGS" (UTF-16), the row's text in both menus.
const unsigned short *PcSettingsMenuLabel();
// Entered from the main menu (fromPause false) or the pause menu: remembers the settings (Cancel restores them) and shows the
// main page, styled as the front end's option screens or as the pause menu's own sub-pages.
void PcSettingsEnter(bool fromPause);
// A screen result code reaching the flow state: true if it was one of the PC settings pages' own (a page change),
// which this handles by showing the next page.
bool PcSettingsResult(int code);
// port/frontend/pausemenu.cpp: the pause menu's cursor is on its PC SETTINGS row (read when the options flow state is
// entered from the pause menu with AUDIO's argument, which the row shares).
bool PortPausePcSettingsChosen();
