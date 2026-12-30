// The LOAD PROFILE screen (CB3MyBurnoutProfileLoadPage), and the two functions that end the typing of a new profile's name
// (screen CB3MyBurnoutProfileCreateNewPage).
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
inline float UnplacedConstants216(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/newprofile.h"
#include "frontend/widgetmgr.h"
#include "frontend/fescreen.h"
#include "frontend/openprofile.h"
#include "frontend/online/gameoptions.h"
#include "frontend/online/boardinput.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "game/b3game.h"
#include "score/crashmessage.h"
#include "gamemodes/savestate.h"
#include "game/memoryblock.h"
#include "frontend/menuflow.h"
#include <string.h>

typedef CB3MyBurnoutProfileCreateNewPage CNewPage;     // for the states of the two screens
typedef CB3MyBurnoutProfileLoadPage CLoadPage;

// FUNCTION: 0x0007dee0
// The keyboard was closed with a name: stores it in the profile, unless it is empty, and asks "Would you like
// to save your profile?".
void FeProfileNameEntered(CB3MyBurnoutProfileCreateNewPage *screen)
{
    int &state = screen->m_state;
    if (state != CNewPage::STATE_TYPE_NAME)
        return;
    const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.m_text;
    if (WStrLen(name) == 0)
        return;
    WStrNCpy(g_profile->name, name, 9);
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    state = CNewPage::STATE_ASK_SAVE;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
}

// FUNCTION: 0x0007dfa0
// The keyboard was cancelled (called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): leaves the screen when no
// profile is in use yet, else goes back to the warning that progress that is not saved will be lost.
void FeProfileNameCancel(CB3MyBurnoutProfileCreateNewPage *screen)
{
    int &state = screen->m_state;
    if (state != CNewPage::STATE_TYPE_NAME)
        return;
    if (g_frontEnd.m_profileResetPending) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        PlayFeStartSound();
    } else {
        state = CNewPage::STATE_WARN_LOSS;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_LOSE_PROGRESS], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
}

// FUNCTION: 0x0007e0d0
// Opens the LOAD PROFILE screen (called with g_screenMgr.m_myBurnoutProfileLoad from 0x68980): makes it current and
// opens its widgets. It first warns that progress that is not saved will be lost, or, with no profile in use yet, looks for
// the profiles at once.
bool PrepareProfileLoadPage(CB3MyBurnoutProfileLoadPage *screen)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_LOAD_PROFILE]);
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x100;
    screen->m_text = text;
    if (!g_frontEnd.m_profileResetPending) {
        screen->m_state = CLoadPage::STATE_WARN_LOSS;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_ASK_LOSE_PROGRESS], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        g_widgetMgr.m_promptBar.Refresh();
        return true;
    }
    screen->m_state = CLoadPage::STATE_SEARCH;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    StartLoad();
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "frontend/raceresults.h"                   // FeStartScreenForward (0x63A80)
#include "audio/sfxplayer.h"
void __stdcall LoadGame(int slot, int *loaded);     // 0x18910 (savegame.cpp)

// Shows the "loading" message box and starts to look for the profiles.
static __forceinline void FeLoadProfileBusy(int &state)
{
    state = CLoadPage::STATE_SEARCH;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    StartLoad();
}

// Leaves the LOAD PROFILE screen forward with the start sound.
static __forceinline void FeLoadProfileExit(int result)
{
    g_frontEndShared.m_result = result;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

// Loads profile slot `slot` and shows the "profile loaded" box.
static __forceinline void FeLoadProfileSlot(int &state, int slot)
{
    if (state == CLoadPage::STATE_CHOOSE_SLOT) {
        LoadGame(slot, (int *)&g_saveJob);
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, g_textBank->strings[TEXT_LOAD_SUCCESSFUL], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        state = CLoadPage::STATE_LOADED;
        g_sfx.PlaySelect();
    }
}

// FUNCTION: 0x0007e230 ?Update@CB3MyBurnoutProfileLoadPage@@
// Per-frame update of the LOAD PROFILE screen (menu-flow state CB3MyBurnoutProfileLoadState), only while it is shown: acts on
// the player's answer in the message box. After a profile is loaded CONTINUE goes on to the main menu, if none was in use
// before, else back to the profile menu.
void CB3MyBurnoutProfileLoadPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    int &state = m_state;
    int choice = g_widgetMgr.m_profileMessageBox.GetAnswer(0, true);
    switch (choice) {
    case PROFILEANSWER_BACK:
        switch (state) {
        case STATE_WARN_LOSS:
        case STATE_NO_DEVICE:
        case STATE_CHOOSE_SLOT:
        case STATE_LOAD_FAILED:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            break;
        }
        break;
    case PROFILEANSWER_SLOT_1:
        FeLoadProfileSlot(state, 0);
        break;
    case PROFILEANSWER_SLOT_2:
        FeLoadProfileSlot(state, 1);
        break;
    case PROFILEANSWER_SLOT_3:
        FeLoadProfileSlot(state, 2);
        break;
    case PROFILEANSWER_YES:
        if (state == STATE_WARN_LOSS) {
            FeLoadProfileBusy(state);
            g_sfx.PlaySelect();
        }
        break;
    case PROFILEANSWER_NO:
        if (state == STATE_WARN_LOSS)
            FeLoadProfileExit(CFrontEndShared::RESULT_BACK);
        break;
    case PROFILEANSWER_CONTINUE:
        switch (state) {
        case STATE_NO_DEVICE:
            FeLoadProfileExit(CFrontEndShared::RESULT_BACK);
            break;
        case STATE_LOADED:
            if (g_frontEnd.m_profileResetPending)
                FeLoadProfileExit(CFrontEndShared::RESULT_PROFILE_READY);
            else
                FeLoadProfileExit(CFrontEndShared::RESULT_BACK);
            break;
        case STATE_LOAD_FAILED:
            FeLoadProfileExit(CFrontEndShared::RESULT_BACK);
            break;
        }
        break;
    case PROFILEANSWER_RETRY:
        if (state == STATE_LOAD_FAILED) {
            FeLoadProfileBusy(state);
            g_sfx.PlaySelect();
        }
        break;
    case PROFILEANSWER_LOAD:
        if (state == 9)                 // no code sets this state
            FeLoadProfileBusy(state);
        break;
    }
}

// Nothing reads these two (savesearch.cpp has the same pair).
#include "core/vec2.h"
CVec2 g_loadProfileMessageBoxPos(250.0f, 100.0f);                    // 0x00403850
CVec2 g_loadProfileMessageBoxSize(350.0f, 280.0f);                    // 0x00403858
