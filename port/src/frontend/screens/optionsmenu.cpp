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

// The screen's layout: the list position (+0x04, m_cursor/m_count) and four rows (+0x08, stride 8).
struct CListScreenView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[4];             // +0x08
};

static CMenuItem s_rows[5];             // the game's four rows + PC SETTINGS

// FUNCTION: 0x00085170 ?Activate@CB3MyBurnoutSettingsPage@@
// Becomes the current screen, fills in the rows, lays the list out and opens the fader.
bool CB3MyBurnoutSettingsPage::Activate()
{
    CListScreenView *view = (CListScreenView *)this;
    SetCurrentScreen(this);
    view->m_list.pos = 0;
    view->m_list.count = 5;
    static const int kText[4] = {0x25F4 / 4, 0x60C / 4, 0x2B8 / 4, 0x610 / 4};   // GAMEPLAY AUDIO CONTROLLERS TRAX
    for (int i = 0; i < 4; i++) {
        s_rows[i].text = g_textBank->strings[kText[i]];
        s_rows[i].disabled = false;
        s_rows[i].isNew = false;
        view->m_items[i] = s_rows[i];   // kept as the game has them
    }
    s_rows[4].text = PcSettingsMenuLabel();
    s_rows[4].disabled = false;
    s_rows[4].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &view->m_list, s_rows, false, krScreenWidth, false);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_SETTINGS]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x000852b0
// While idle: up/down move the selection, back leaves (phase 4), accept leaves through the
// fade-out (phase 3).
void CB3MyBurnoutSettingsPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    if (g_game.input.MenuUp(0) && m_cursor != 0) {
        m_cursor--;
    } else if (g_game.input.MenuDown(0) && m_cursor + 1 < (unsigned short)m_count) {
        m_cursor++;
    } else if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_BACK;
        PlayFeBackSound();
    } else if (g_game.input.MenuAccept(0)) {
        g_feFade.m_pad = g_game.input.acceptPad;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
    }
}
