// The PROFILE menu, load, save, autosave or new, shown in the message box (CB3MyBurnoutProfilePage); also how the screen at 0x55AB68
// (loadprofile.cpp, loading a profile) answers the save system, and FormatUnsigned.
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
inline float UnplacedConstants217(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "audio/sfxplayer.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include <stdio.h>
#include "score/crashmessage.h"
#include "gamemodes/savestate.h"
#include "game/memoryblock.h"
#include "game/b3game.h"
#include "game/input.h"
#include "frontend/raceresults.h"               // FeStartScreenForward (0x63A80)
#include "frontend/online/signin.h"                     // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

void ShowLoadSlotChoice();                                                       // 0x7E8A0
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt);   // 0x7E900

typedef CB3MyBurnoutProfileLoadPage CLoadPage;     // for its states

// FUNCTION: 0x0007e660
// An event of the save system (`event`, SAVEEVENT_) for the LOAD PROFILE screen (0x55AB68): each state shows its
// message and prompts and moves on. In STATE_NO_DEVICE the two events must each have an arm of their own.
// GAME BUGS (0x7E660, kept for matching): without a device the message is the one about too few free blocks, with the bytes of
// a save as the number of blocks; after SAVEEVENT_DEVICE_ERROR no message is open, so that no answer can leave the screen. The
// hard disk should give neither event.
void ProcessLoadPageCardEvent(CB3MyBurnoutProfileLoadPage *s, int event)
{
    switch (s->m_state) {
    case CLoadPage::STATE_SEARCH:
        switch (event) {
        case SAVEEVENT_ROOM:
            ShowLoadSlotChoice();
            s->m_state = CLoadPage::STATE_CHOOSE_SLOT;
            return;
        case SAVEEVENT_NO_ROOM:
            ShowLoadSlotChoice();
            s->m_state = CLoadPage::STATE_CHOOSE_SLOT;
            return;
        case SAVEEVENT_NOT_FORMATTED:
            ShowLoadSlotChoice();
            s->m_state = CLoadPage::STATE_CHOOSE_SLOT;
            return;
        case 0x37:                      // this and 0x39 have no known meaning (gamemodes/savestate.h)
            ShowLoadSlotChoice();
            s->m_state = CLoadPage::STATE_CHOOSE_SLOT;
            return;
        case SAVEEVENT_SLOTS_READ:
            ShowLoadSlotChoice();
            s->m_state = CLoadPage::STATE_CHOOSE_SLOT;
            return;
        case 0x39:
            ShowLoadSlotChoice();
            s->m_state = CLoadPage::STATE_CHOOSE_SLOT;
            return;
        case SAVEEVENT_UNUSABLE_PROFILE:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
            s->m_state = CLoadPage::STATE_LOAD_FAILED;
            return;
        case SAVEEVENT_LOAD_FAILED:
            if (g_saveDevice.m_error != SAVEERR_NO_DEVICE) {
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE_RETRY, g_textBank->strings[TEXT_LOAD_FAILED_UNUSABLE], 1, 0);
                if (g_widgetMgr.m_prompts.m_active)
                    g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
                s->m_state = CLoadPage::STATE_LOAD_FAILED;
                return;
            }
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
            }
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, s->m_text, 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE, PADARROW_UP_DOWN);
            s->m_state = CLoadPage::STATE_NO_DEVICE;
            return;
        case SAVEEVENT_DEVICE_ERROR:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            s->m_state = CLoadPage::STATE_LOAD_FAILED;
            return;
        case SAVEEVENT_NO_DEVICE:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
            }
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, s->m_text, 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE, PADARROW_UP_DOWN);
            s->m_state = CLoadPage::STATE_NO_DEVICE;
            return;
        }
        return;
    case CLoadPage::STATE_NO_DEVICE:
        switch (event) {
        case SAVEEVENT_DEVICE_READY:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            s->m_state = CLoadPage::STATE_SEARCH;
            StartLoad();
            return;
        case SAVEEVENT_NOT_FORMATTED:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            s->m_state = CLoadPage::STATE_SEARCH;
            StartLoad();
            return;
        }
        return;
    case CLoadPage::STATE_CHOOSE_SLOT:
    case CLoadPage::STATE_LOAD_FAILED:
        if (event == SAVEEVENT_NO_DEVICE) {
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
            }
            g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_CONTINUE, s->m_text, 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE, PADARROW_UP_DOWN);
            s->m_state = CLoadPage::STATE_NO_DEVICE;
        }
        return;
    }
}

// FUNCTION: 0x0007e8a0
// Replaces the message box with the choice of the save slots and sets the button prompts that belong to it.
void ShowLoadSlotChoice()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(true, PROFILEBOX_SAVE_SLOTS, 0, 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
}

// FUNCTION: 0x0007e900
// Writes the text `fmt` into dst, with *value in the place of its "%1".
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt)
{
    char text[32];
    SNumberArg arg;
    arg.text = 0;
    sprintf(text, "%u", *value);
    Utf8ToUnicode(text, arg.buf, 30);
    WStrFormat(dst, fmt, arg.text ? arg.text : arg.buf, 0, 0, 0);
}

// FUNCTION: 0x0007e960
// Opens the screen with the message box widget and the title text.
bool CB3MyBurnoutProfilePage::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_PROFILE_MENU, 0, 0, 0);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_PROFILE]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x0007ea20
// Per-frame: polls the message box; a choice leaves the screen with that choice, B leaves it backwards.
void CB3MyBurnoutProfilePage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        int answer = g_widgetMgr.m_profileMessageBox.GetAnswer(0, 1);
        switch (answer) {
        default:
            m_selection = answer;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        case PROFILEANSWER_BACK:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            break;
        case PROFILEANSWER_NONE:
            break;
        }
    }
}
