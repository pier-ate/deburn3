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
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "game/b3game.h"
#include "game/input.h"
#include "frontend/loadscreen.h"                // FeStartScreenForward (0x63A80)
#include "frontend/online/signin.h"                     // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

void ShowPrompt6On();                                                       // 0x7E8A0
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt);   // 0x7E900

// FUNCTION: 0x0007e660
// An event of the save system (`event`) for the LOAD PROFILE screen (0x55AB68): each state shows its
// message and prompts and moves on. In state 2 the events 0x30 and 0x32 must each have an arm of their own.
void ProcessLoadPageCardEvent(CB3MyBurnoutProfileLoadPage *s, int event)
{
    switch (s->m_state) {
    case 1:
        switch (event) {
        case 0x2E:
            ShowPrompt6On();
            s->m_state = 4;
            return;
        case 0x2F:
            ShowPrompt6On();
            s->m_state = 4;
            return;
        case 0x32:
            ShowPrompt6On();
            s->m_state = 4;
            return;
        case 0x37:
            ShowPrompt6On();
            s->m_state = 4;
            return;
        case 0x38:
            ShowPrompt6On();
            s->m_state = 4;
            return;
        case 0x39:
            ShowPrompt6On();
            s->m_state = 4;
            return;
        case 0x3A:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[TEXT_UNUSABLE_PROFILE], 1, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x109, 3);
            s->m_state = 8;
            return;
        case 0x36:
            if (g_saveDevice.m_error != 1) {
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_profileMessageBox.Open(false, 3, g_textBank->strings[TEXT_LOAD_FAILED_UNUSABLE], 1, 0);
                if (g_widgetMgr.m_prompts.m_active)
                    g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(0x109, 3);
                s->m_state = 8;
                return;
            }
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
            }
            g_widgetMgr.m_profileMessageBox.Open(false, 2, s->m_text, 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x11, 3);
            s->m_state = 2;
            return;
        case 0x33:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            s->m_state = 8;
            return;
        case 0x31:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
            }
            g_widgetMgr.m_profileMessageBox.Open(false, 2, s->m_text, 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x11, 3);
            s->m_state = 2;
            return;
        }
        return;
    case 2:
        switch (event) {
        case 0x30:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            s->m_state = 1;
            StartLoad();
            return;
        case 0x32:
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            s->m_state = 1;
            StartLoad();
            return;
        }
        return;
    case 4:
    case 8:
        if (event == 0x31) {
            if (g_widgetMgr.m_profileMessageBox.m_active)
                g_widgetMgr.m_profileMessageBox.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, s->m_text, g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
            }
            g_widgetMgr.m_profileMessageBox.Open(false, 2, s->m_text, 0, 0);
            if (g_widgetMgr.m_prompts.m_active)
                g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x11, 3);
            s->m_state = 2;
        }
        return;
    }
}

// FUNCTION: 0x0007e8a0
// Replaces the message box with the choice of the save slots and sets the button prompts that belong to it.
void ShowPrompt6On()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    g_widgetMgr.m_profileMessageBox.Open(true, 6, 0, 0, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
}

// FUNCTION: 0x0007e900
// Formats *value as "%u" through a UTF-16 argument slot into dst with the format `fmt`.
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
    g_widgetMgr.m_profileMessageBox.Open(false, 5, 0, 0, 0);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_PROFILE]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x0007ea20
// Per-frame: polls the message box; a choice other than 0xC/0xD leaves the screen with that choice,
// 0xC leaves it with the back cue.
void CB3MyBurnoutProfilePage::Update()
{
    if (g_feFade.m_phase == CFeFade::PHASE_SHOWN) {
        int r = g_widgetMgr.m_profileMessageBox.GetAnswer(0, 1);
        switch (r) {
        default:
            m_selection = r;
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        case 0xC:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
            break;
        case 0xD:
            break;
        }
    }
}
