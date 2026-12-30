// A screen that asks one yes/no question (CB3NFSConfirmPage; title text 0xBE3 "EXTRAS", question 0x8C4: progress that is not
// saved will be lost, continue?).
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
inline float UnplacedConstants212(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/fescreen.h"
void ShowPromptBar();

// FUNCTION: 0x0007b730
bool CB3NFSConfirmPage::Activate()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_EXTRAS]);   // +0x2F8C
    ShowPromptBar();
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

static __forceinline void BackOut()
{
    g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
    PlayFeBackSound();
}

// FUNCTION: 0x0007b7c0 ?Update@CB3NFSConfirmPage@@
// The per-frame poll: YES leaves the screen
// with the start jingle, NO or the back button leaves it with the back cue. BackOut must stay twice.
void CB3NFSConfirmPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
        case ANSWER_YES:
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            // fall through: the back button is polled too
        default:
            if (g_game.input.MenuBack(0))
                BackOut();
            break;
        case ANSWER_NO:
            BackOut();
            break;
        }
    }
}

// FUNCTION: 0x0007b8d0
// Shows the question in the message box with YES and NO.
void ShowPromptBar()     // must not be static: the linker's order file names it
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[TEXT_ASK_LOSE_PROGRESS];                // +0x2310
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
    if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, ANSWER_NO, true);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
}

// Nothing reads these two, in the game either.
#include "core/vec2.h"
CVec2 g_yesNoMessageBoxPos(250.0f, 100.0f);                    // 0x00403510
CVec2 g_yesNoMessageBoxSize(350.0f, 280.0f);                    // 0x00403518
