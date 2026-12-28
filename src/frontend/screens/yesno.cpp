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
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(1);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_EXTRAS]);   // +0x2F8C
    ShowPromptBar();
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

static __forceinline void BackOut()
{
    g_feFade.m_result = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_BACK;
    PlayFeBackSound();
}

// FUNCTION: 0x0007b7c0 ?Update@CB3NFSConfirmPage@@
// The per-frame poll: while the prompt is up (phase 5), prompt answer 4 (accept) leaves the screen
// with the start jingle, 5 or the back button leaves it with the back cue. BackOut must stay twice.
void CB3NFSConfirmPage::Update()
{
    if (g_feFade.m_phase == CFeFade::PHASE_SHOWN) {
        switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
        case 4:
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
            // fall through: the back button is polled too
        default:
            if (g_game.input.MenuBack(0))
                BackOut();
            break;
        case 5:
            BackOut();
            break;
        }
    }
}

// FUNCTION: 0x0007b8d0
// Shows the question in the message box with YES and NO (kind 7).
void ShowPromptBar()     // must not be static: the linker's order file names it
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[TEXT_ASK_LOSE_PROGRESS];                // +0x2310
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(7, text, button1, button2, 5, true);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x109, 3);
}

// Nothing reads these two, in the game either.
#include "core/vec2.h"
CVec2 g_yesNoMessageBoxPos(250.0f, 100.0f);                    // 0x00403510
CVec2 g_yesNoMessageBoxSize(350.0f, 280.0f);                    // 0x00403518
