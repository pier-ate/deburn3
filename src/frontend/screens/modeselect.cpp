// A menu screen that its flow state fills in (CB3GenericVSelectPage). Entries can need more than one controller.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants201(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x000765e0
// Becomes the current screen: counts the connected pads, fills in the entries, then
// sets up the list, the title and the prompts. Called by the flow states after they set m_cursor (e.g. 0x6A0A0).
bool CB3GenericVSelectPage::Activate()
{
    SetCurrentScreen(this);
    char connectedPads = 0;
    CPad *pad = g_game.input.pads;
    for (int padsLeft = 4; padsLeft != 0; padsLeft--, pad++)
        if (pad->device->port != -1)
            connectedPads++;
    m_singlePad = connectedPads <= 1;
    for (int i = 0; i < m_count; i++) {
        bool disabled = ((m_singlePad && m_multiOnly[i]) || m_alwaysDisabled[i]) ? true : false;
        CMenuItem *item = &m_items[i];
        item->text = g_textBank->strings[m_textIds[i]];
        item->disabled = disabled;
        item->isNew = false;
    }
    int itemCount = m_count;
    unsigned short cursor = (unsigned short)m_cursor;
    CFeListPos *list = &m_list;
    list->pos = cursor;
    list->count = itemCount;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_items, false, krScreenWidth, false);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[m_titleId]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00076740 ?Update@CB3GenericVSelectPage@@UAEXXZ
// The per-frame update (as CB3MultiplayerModeSelectPage::Update 0x7A1C0, without its button "Change" for the players' names):
// switches the items for several players on or off when the number of controllers changes, then handles accept (leave forward
// with m_cursor = the item, unless it is disabled), back and up/down.
void CB3GenericVSelectPage::Update()
{
    // Entries for several players go off with one controller and come back with two.
    char active = 0;
    CPad *pad = g_game.input.pads;
    for (short n = 4; n != 0; n--, pad++) {
        if (pad->device->port != -1)
            active++;
    }
    bool single = active <= 1;
    if (single != m_singlePad) {
        m_singlePad = single;
        for (int i = 0; i < m_count; i++) {
            if (m_multiOnly[i]) {
                char disabled = (m_singlePad || m_alwaysDisabled[i]) ? true : false;
                g_widgetMgr.m_vSelect.Items()[i].disabled = disabled != 0;
                g_widgetMgr.m_vSelect.RefreshItem(i, g_widgetMgr.m_vSelect.Selected() == i, g_widgetMgr.m_vSelect.X());
            }
        }
    }
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[kMenuAccept].pressed) {
            g_game.input.acceptPad = i;
            int pos = m_list.pos;
            if (m_items[pos].disabled)
                return;
            if (m_singlePad && m_multiOnly[pos])
                return;
            m_cursor = pos;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
        return;
    }
    if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
        return;
    }
    if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count)
        m_list.pos++;
}

// Slot 1 is NullFunction (0x20CD0) in the vtable.
void CB3GenericVSelectPage::Release()
{
}
