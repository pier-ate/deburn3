// PC port: the PC SETTINGS screen in the game's front end (port/frontend/pcsettings.cpp; pc-port.md "PC settings").
//
// Reached from Driver Details > SETTINGS (the menu screen C_vt_003AC0C8 gets a fifth row, port/src override) through
// the options flow state C_vt_003AC174 (g_menuFlow+0x400, port/src override), which enters it with argument
// kPcSettingsFlowArg and hands it the screen result codes it does not know.
#pragma once

enum {
    kPcSettingsFlowArg = 5,     // C_vt_003AC174's ENTER argument (the game's own: 0 gameplay, 1 audio, 3 controllers)
    kPcSettingsMenuRow = 4,     // the row of the SETTINGS menu (after EA GAMES TRAX)
};

// "PC SETTINGS" (UTF-16), the SETTINGS menu's new row.
const unsigned short *PcSettingsMenuLabel();
// Entered from the SETTINGS menu: remembers the settings (Cancel restores them) and shows the main page.
void PcSettingsEnter();
// A screen result code reaching the flow state: true if it was one of the PC settings pages' own (a page change),
// which this handles by showing the next page.
bool PcSettingsResult(int code);
