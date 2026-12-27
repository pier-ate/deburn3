// PC port: the PC SETTINGS screen in the game's front end (port/frontend/pcsettings.cpp; pc-port.md "PC settings").
//
// Reached from Driver Details > SETTINGS (the menu screen CB3MyBurnoutSettingsPage gets a fifth row, port/src override) through
// the options flow state CB3MyBurnoutSettingsDetailState (g_menuFlow+0x400, port/src override), which enters it with argument
// kPcSettingsFlowArg and hands it the screen result codes it does not know. The in-race pause menu has a PC SETTINGS
// row too (port/frontend/pausemenu.cpp; pc-port.md "PC SETTINGS in the pause menu"): the same flow state enters it
// with the pause menu's AUDIO argument when that row was chosen.
#pragma once

enum {
    kPcSettingsFlowArg = 5,     // CB3MyBurnoutSettingsDetailState's ENTER argument (the game's own: 0 gameplay, 1 audio, 3 controllers)
    kPcSettingsMenuRow = 4,     // the row of the SETTINGS menu (after EA GAMES TRAX)
};

// "PC SETTINGS" (UTF-16), the SETTINGS menu's and the pause menu's new row.
const unsigned short *PcSettingsMenuLabel();
// Entered from the SETTINGS menu (fromPause false) or the pause menu: remembers the settings (Cancel restores them)
// and shows the main page, styled as the front end's option screens or as the pause menu's own sub-pages.
void PcSettingsEnter(bool fromPause);
// A screen result code reaching the flow state: true if it was one of the PC settings pages' own (a page change),
// which this handles by showing the next page.
bool PcSettingsResult(int code);
// port/frontend/pausemenu.cpp: the pause menu's cursor is on its PC SETTINGS row (read when the options flow state is
// entered from the pause menu with AUDIO's argument, which the row shares).
bool PortPausePcSettingsChosen();
