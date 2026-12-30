// The GAMEPLAY settings screen (CB3MyBurnoutSettingsGameplayPage) with two
// rows: "Takedown camera" on or off, and "Crash mode impact time" manual or automatic.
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

// The file's own constants, in the game's order: the tables further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants230(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/felist.h"
#include "frontend/voptionsselect.h"
#include "net/netsession.h"
#include "game/savegame.h"
#include "core/textbank.h"

extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row
#define g_autoImpactTime IN_OBJECT(g_game, 0x703c, bool *)  // 0x004AE1DC the second row: impact time comes on by itself
extern int   g_onOffTextIds[];             // 0x003EAFE4 the texts of the first row
extern int   g_manualAutomaticTextIds[];             // 0x003EAFEC and of the second

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };   // as kMenuLeft .. in game/input.h

// FUNCTION: 0x00084e20
// Opens the screen: lays out the two rows and shows their values from the options.
// The cursor pair must be written through the pointer `list`.
bool CB3MyBurnoutSettingsGameplayPage::Prepare()
{
    CB3MyBurnoutSettingsGameplayPage *v = this;
    SetCurrentScreen(this);
    CFeListPos *list = &v->m_list;
    list->pos = 0;
    list->count = NUM_ROWS;
    COption *cameraRow = &v->m_body0;
    cameraRow->label = g_textBank->strings[TEXT_TAKEDOWN_CAMERA];        // +0x25F8
    cameraRow->choices = g_onOffTextIds;
    cameraRow->count = 2;
    cameraRow->kind = OPTION_CHOICE;
    cameraRow->disabled = false;
    cameraRow->choiceDisabled = 0;
    cameraRow->shortened = 0;
    v->m_body1.label = g_textBank->strings[TEXT_CRASH_IMPACT_TIME];   // +0x25FC
    v->m_body1.choices = g_manualAutomaticTextIds;
    v->m_body1.count = 2;
    v->m_body1.kind = OPTION_CHOICE;
    v->m_body1.disabled = false;
    v->m_body1.choiceDisabled = 0;
    v->m_body1.shortened = 0;
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)&v->m_list, 240.0f, cameraRow);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TAKEDOWN_CAMERA].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TAKEDOWN_CAMERA, (int)((char *)&g_options)[0x3B], krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_IMPACT_TIME].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_IMPACT_TIME, (int)(*(char *)&g_autoImpactTime != 0), krValueColumnX[type]);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_GAMEPLAY]);    // +0x25F4
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_CANCEL | HINT_CONFIRM | HINT_CHANGE, PADARROW_ALL);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00084f90
// Idle input: up/down move the cursor, left/right flip the option under it, accept and back leave.
void CB3MyBurnoutSettingsGameplayPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN) {
        return;
    }
    CB3MyBurnoutSettingsGameplayPage *v = this;
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    // Another row.
    if ((pad->menu.rep[MENU_UP]).pressed) {
        if (v->m_list.pos) {
            v->m_list.pos--;
            return;
        }
    }
    if ((pad->menu.rep[MENU_DOWN]).pressed) {
        if (v->m_list.pos + 1 < v->m_list.count) {
            v->m_list.pos++;
            return;
        }
    }
    // Accept keeps the changes, back takes them back.
    if (!pad->menu.rep[MENU_LEFT].pressed) {
        if (!pad->menu.rep[MENU_RIGHT].pressed) {
            if (pad->menu.rep[MENU_ACCEPT].pressed) {
                // m_result must be set before m_pad.
                g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
                g_frontEndShared.m_pad = g_game.input.acceptPad;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
                PlayFeBackSound();
                return;
            } else if (pad->menu.rep[MENU_BACK].pressed) {
                g_menuFlow.Notify(CFrontEndShared::RESULT_OPTIONS_UNDONE, 0);
                g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
                if (g_sfx.m_backStarted) {
                    return;
                }
                g_sfx.m_backStarted = true;
                if (g_sfx.m_inGame) {
                    g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                } else {
                    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
                }
                return;
            }
            return;
        }
    }
    // Left or right: the other value of the selected row. Byte 0x3B of the options is takedownCamera.
    switch (v->m_list.pos) {
    case ROW_TAKEDOWN_CAMERA :
        {
            char &takedownCamera = ((char *) & g_options)[0x3B];
            takedownCamera = (1 != takedownCamera);
            g_widgetMgr.m_vOptionsSelect.SetItemValue(v->m_list.pos, (int)takedownCamera);
            break;
        }
    case ROW_IMPACT_TIME :
        g_autoImpactTime = !g_autoImpactTime;
        g_widgetMgr.m_vOptionsSelect.SetItemValue(v->m_list.pos, (int)(*(char *)&g_autoImpactTime != 0));
        break;
    }
    g_sfx.PlayVertical();
    CState *cur = g_menuFlow.m_current;
    if (cur) {
        cur->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, CFrontEndShared::RESULT_OPTIONS_CHANGED, 0);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_onOffTextIds[2] = { TEXT_GAMEPLAY_OFF, TEXT_GAMEPLAY_ON };                       // 0x003EAFE4
int g_manualAutomaticTextIds[2] = { TEXT_MANUAL, TEXT_AUTOMATIC };                     // 0x003EAFEC
// ==== end of data ====
