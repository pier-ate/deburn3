// The screen that asks whether to switch autosave off (CB3MyBurnoutAutoSavePage).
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

// The file's own constants, in the game's order: the two vectors at the end.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants210(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/savegame.h"
#include "audio/sfxplayer.h"
#include "frontend/felist.h"
#include "game/gameobj.h"
#include "game/input.h"
#include "game/b3game.h"

// FUNCTION: 0x0007ac40
// Becomes the current screen: the title, the message box with the question and the button prompts.
bool CB3MyBurnoutAutoSavePage::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_AUTOSAVE_OFF]);
    g_widgetMgr.m_promptBar.Refresh();
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_AUTOSAVE_OFF], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
    return true;
}

// FUNCTION: 0x0007ad30
// Per-frame update: leaves the screen when the message box has been answered; "yes" switches autosave off.
// Each arm must keep its own way out.
void CB3MyBurnoutAutoSavePage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch (g_widgetMgr.m_profileMessageBox.GetAnswer(0, 1)) {
    case PROFILEANSWER_YES: {
        int pad = g_game.input.acceptPad;
        g_options.autosave = 0;
        g_frontEndShared.m_pad = pad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        break;
    }
    case PROFILEANSWER_NO:
    case PROFILEANSWER_BACK:
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        break;
    }
}

// Nothing reads these two, in the game either.
#include "core/vec2.h"
CVec2 g_autoSaveOffMessageBoxPos(250.0f, 100.0f);                    // 0x004033C0
CVec2 g_autoSaveOffMessageBoxSize(350.0f, 280.0f);                    // 0x004033C8
