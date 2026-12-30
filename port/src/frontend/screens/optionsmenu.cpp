// PC port override of src/frontend/screens/optionsmenu.cpp (docs/research/pc-port.md "PC settings"): the Driver
// Details > SETTINGS menu (GAMEPLAY / AUDIO / CONTROLLERS / EA GAMES TRAX) gets a fifth entry, PC SETTINGS, which the
// flow state CB3MyBurnoutSettingsState (port/src/frontend/flow/optionsmenu.cpp) sends to the PC settings screen
// (port/frontend/pcsettings.cpp). Everything else is the src/ code as it is.
//
// The screen object (g_screenMgr+0x1834) has room for four CMenuItem rows only (the next screen starts at +0x185C),
// so the five rows live in s_rows here; CB3VSelectComponent::Setup keeps a pointer to whichever array it is given.
#include "core/consts/screen.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "core/conv.h"

#include <port/pcsettings.h>

static CMenuItem s_rows[5];             // the game's four rows + PC SETTINGS

// FUNCTION: 0x00085170 ?Activate@CB3MyBurnoutSettingsPage@@
// Becomes the current screen, fills in the rows, lays the list out and opens the fader.
bool CB3MyBurnoutSettingsPage::Activate()
{
    SetCurrentScreen(this);
    m_list.pos = 0;
    m_list.count = 5;
    static const int kText[4] = {TEXT_GAMEPLAY, TEXT_AUDIO, TEXT_CONTROLLERS, TEXT_EA_TRAX};
    for (int i = 0; i < 4; i++) {
        s_rows[i].text = g_textBank->strings[kText[i]];
        s_rows[i].disabled = false;
        s_rows[i].isNew = false;
        m_items[i] = s_rows[i];         // kept as the game has them
    }
    s_rows[4].text = PcSettingsMenuLabel();
    s_rows[4].disabled = false;
    s_rows[4].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, s_rows, false, krScreenWidth, false);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SETTINGS]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x000852b0
// While idle: up/down move the selection, back leaves, accept goes on to the selected page.
void CB3MyBurnoutSettingsPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    } else if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
    } else if (g_game.input.MenuAccept(0)) {
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}
