// PC port: PC SETTINGS in the in-race pause menu (docs/research/pc-port.md "PC SETTINGS in the pause menu").
//
// The pause menu is screen C_vt_003ABEEC (g_screenMgr+0x54). Activate 0x85F70 (the original, renamed Activate_Xbox by
// port/src/frontend/screens/C_vt_003ABEEC.cpp) builds its rows for the race (a = false): RESUME, RESTART (unless the
// mode cannot restart), the series' RESTART EVENT row, AUDIO, CONTROLLERS and QUIT, with a per-row action table at
// +0x44 that Func_863F0 0x863F0 dispatches on A (3 = AUDIO: result 0x4C, 4 = CONTROLLERS: 0x4D, 5 = QUIT's prompt).
// The screen has room for seven rows (+0x08, the online lobby's local menu uses all seven) and the race menu has six
// at most, so PC SETTINGS fits in front of QUIT without touching the screen's size.
//
// The row takes action 3, AUDIO's: A leaves the screen with 0x4C, the pause flow state C_vt_003AC118 enters the options
// state C_vt_003AC174 (+0x400) with argument 1, and its ENTER (port/src/frontend/flow/C_vt_003AC174.cpp) opens PC
// SETTINGS instead of AUDIO when the pause menu's cursor is on this row (PortPausePcSettingsChosen). PC SETTINGS leaves
// with code 1, which returns to the pause state (+0x90) as the game's AUDIO screen does; its ENTER from +0x400 re-opens
// this menu with the cursor kept.
#include "core/hconst.h"                // H1 H2 H3 H5 H4 (kScreenWidth)
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"

#include <port/pcsettings.h>

bool PortPauseActivateXbox(C_vt_003ABEEC *screen, bool a, bool instant);   // the original Activate

namespace {

// The screen as Activate builds it (src/frontend/screens/C_vt_003ABEEC.cpp CActivateView)
struct SPauseView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[7];             // +0x08
    int         m_state;                // +0x40
    int         m_action[7];            // +0x44
    bool        m_local;                // +0x60
};

const int kRows = 7;
const int kActionAudio = 3;             // Func_863F0: AUDIO's action (result 0x4C)
const int kActionQuit = 5;

int s_pcRow = -1;                       // the PC SETTINGS row of the menu on screen, -1 = none

} // namespace

bool C_vt_003ABEEC::Activate(bool a, bool instant)
{
    SPauseView *v = (SPauseView *)this;
    // the original keeps the cursor when the menu comes back (not `instant`), but its own rows end one earlier: give it
    // row 0 and put the cursor back after the row is added
    int cursor = v->m_list.pos;
    if (!instant)
        v->m_list.pos = 0;
    bool result = PortPauseActivateXbox(this, a, instant);
    s_pcRow = -1;
    int n = v->m_list.count;
    if (a || n < 1 || n >= kRows || v->m_action[n - 1] != kActionQuit) {
        if (!instant && cursor < v->m_list.count)
            v->m_list.pos = (unsigned short)cursor;
        return result;
    }
    // QUIT moves down one; PC SETTINGS takes its place
    v->m_items[n] = v->m_items[n - 1];
    v->m_action[n] = v->m_action[n - 1];
    v->m_items[n - 1].text = PcSettingsMenuLabel();
    v->m_items[n - 1].enabled = false;          // (`enabled` set = greyed out)
    v->m_items[n - 1].highlight = false;
    v->m_action[n - 1] = kActionAudio;
    v->m_list.count = (unsigned short)(n + 1);
    s_pcRow = n - 1;
    v->m_list.pos = (unsigned short)(!instant && cursor <= n ? cursor : 0);
    // lay the list out again with the new row (Func_86D90 0x86D90 does the same for the lobby's voice row)
    g_widgetMgr.m_w0AC4.Release();
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, v->m_items, false, kScreenWidth, false);
    return result;
}

bool PortPausePcSettingsChosen()
{
    const SPauseView *v = (const SPauseView *)&g_screenMgr.m_s0054;
    return s_pcRow >= 0 && v->m_list.pos == s_pcRow;
}
