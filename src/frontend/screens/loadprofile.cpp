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
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"
#include <string.h>

// FUNCTION: 0x0007dee0
// The keyboard was closed with a name (state 0x11): stores it in the profile, unless it is empty, and asks "Would you like
// to save your profile?".
void FeProfileNameEntered(CB3MyBurnoutProfileCreateNewPage *screen)
{
    int &state = screen->m_state;
    if (state != 0x11)
        return;
    const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.m_text;
    if (WStrLen(name) == 0)
        return;
    WStrNCpy(g_profile->name, name, 9);
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    state = 0xA;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_ASK_SAVE_PROFILE], 1, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x109, 3);
}

// FUNCTION: 0x0007dfa0
// The keyboard was cancelled (called with g_screenMgr.m_myBurnoutProfileCreateNew from 0x68620): leaves the screen when no
// profile is in use yet, else goes back to state 1, the warning that progress that is not saved will be lost.
void FeProfileNameCancel(CB3MyBurnoutProfileCreateNewPage *screen)
{
    int &state = screen->m_state;
    if (state != 0x11)
        return;
    if (g_frontEnd.m_profileResetPending) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        PlayFeStartSound();
    } else {
        state = 1;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_ASK_LOSE_PROGRESS], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
    }
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
}

// FUNCTION: 0x0007e0d0
// Opens the LOAD PROFILE screen (called with g_screenMgr.m_myBurnoutProfileLoad from 0x68980): makes it current and
// opens its widgets, in state 0 (warns that progress that is not saved will be lost) or 1 (no profile in use yet: looks for
// the profiles at once).
bool PrepareProfileLoadPage(CB3MyBurnoutProfileLoadPage *screen)
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(1);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_LOAD_PROFILE]);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    screen->m_text = text;
    if (!g_frontEnd.m_profileResetPending) {
        screen->m_state = 0;
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_ASK_LOSE_PROGRESS], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x109, 3);
        g_widgetMgr.m_promptBar.Refresh();
        return true;
    }
    screen->m_state = 1;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    StartLoad();
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"                    // FeStartScreenForward (0x63A80)
#include "audio/sfxplayer.h"
void __stdcall LoadGame(int slot, int *loaded);     // 0x18910 (savegame.cpp)

// Shows the "loading" message box and starts to look for the profiles (states 0, 8, 9 below).
static __forceinline void FeLoadProfileBusy(int &state)
{
    state = 1;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    StartLoad();
}

// Leaves the LOAD PROFILE screen forward (result r) with the start sound.
static __forceinline void FeLoadProfileExit(int r)
{
    g_feFade.m_result = r;
    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    PlayFeStartSound();
}

// Loads profile slot `slot` and shows the "profile loaded" box (state 4, then 6).
static __forceinline void FeLoadProfileSlot(int &state, int slot)
{
    if (state == 4) {
        LoadGame(slot, (int *)&g_saveJob);
        if (g_widgetMgr.m_profileMessageBox.m_active)
            g_widgetMgr.m_profileMessageBox.Release();
        g_widgetMgr.m_profileMessageBox.Open(false, 2, g_textBank->strings[TEXT_LOAD_SUCCESSFUL], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x10, 3);
        state = 6;
        g_sfx.PlaySelect();
    }
}

// FUNCTION: 0x0007e230 ?Update@CB3MyBurnoutProfileLoadPage@@
// Per-frame update of the LOAD PROFILE screen (menu-flow state CB3MyBurnoutProfileLoadState), only in front-end phase 5: polls the
// message box and acts on the choice. 9..11 = profile slot 0..2 (in state 4: LoadGame, "Load successful", state 6); YES,
// RETRY and 4 (0/3/4) in states 0/8/9 look for the profiles again; NO and CONTINUE (1/2) leave forward (CONTINUE in state 6
// with result 4 when no profile was in use before); 12 = B leaves back.
void CB3MyBurnoutProfileLoadPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    int &state = m_state;
    int choice = g_widgetMgr.m_profileMessageBox.GetAnswer(0, true);
    switch (choice) {
    case 12:
        switch (state) {
        case 0:
        case 2:
        case 4:
        case 8:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
            break;
        }
        break;
    case 9:
        FeLoadProfileSlot(state, 0);
        break;
    case 10:
        FeLoadProfileSlot(state, 1);
        break;
    case 11:
        FeLoadProfileSlot(state, 2);
        break;
    case 0:
        if (state == 0) {
            FeLoadProfileBusy(state);
            g_sfx.PlaySelect();
        }
        break;
    case 1:
        if (state == 0)
            FeLoadProfileExit(3);
        break;
    case 2:
        switch (state) {
        case 2:
            FeLoadProfileExit(3);
            break;
        case 6:
            if (g_frontEnd.m_profileResetPending)
                FeLoadProfileExit(4);
            else
                FeLoadProfileExit(3);
            break;
        case 8:
            FeLoadProfileExit(3);
            break;
        }
        break;
    case 3:
        if (state == 8) {
            FeLoadProfileBusy(state);
            g_sfx.PlaySelect();
        }
        break;
    case 4:
        if (state == 9)
            FeLoadProfileBusy(state);
        break;
    }
}

// Nothing reads these two (savesearch.cpp has the same pair).
#include "core/vec2.h"
CVec2 g_loadProfileMessageBoxPos(250.0f, 100.0f);                    // 0x00403850
CVec2 g_loadProfileMessageBoxSize(350.0f, 280.0f);                    // 0x00403858
