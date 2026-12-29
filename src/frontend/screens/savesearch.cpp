// The screen shown while the saved games are looked for at the start (CB3BootMemoryCardPage, g_screenMgr+0x3184, 0x55C514). When
// there is too little space it offers to go to the console's dashboard to free some.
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
inline float UnplacedConstants188(float r) { return r * krPopupWidth; }
#include "frontend/flowviews.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "score/crashmessage.h"
#include "frontend/fescreen.h"
#include "frontend/online/lobbypage.h"                  // g_pads
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

void StartBootCheck();                            // 0x00018810 (src/game/savegame.cpp)

// FUNCTION: 0x00070bf0 ?Show@CB3BootMemoryCardPage@@QAE_NXZ
// Opens the prompt: the first page, with the number of saves found on the selected unit.
bool CB3BootMemoryCardPage::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[TEXT_SELECT_OPTION]);
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x100;
    g_postEventScratch[1] = text;
    m_answer = PROFILEANSWER_LOAD;
    m_saveCount = g_saveDevice.CountSaves(0);
    m_message = MESSAGE_SEARCH;
    StartBootCheck();
    Start();
    return true;
}

// FUNCTION: 0x00070cb0 ?Update@CB3BootMemoryCardPage@@UAEXXZ
// Per-frame update: acts on the answer to the message m_message. After the search, "load a profile" and "make one" leave the
// screen; the flow state picks the next by the answer. With too little space, YES asks whether to start the
// dashboard, and YES there starts it with the space that is needed; NO goes one message back.
void CB3BootMemoryCardPage::Update()
{
    CB3BootMemoryCardPage *self = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    int answer = g_widgetMgr.m_profileMessageBox.GetAnswer(0, 1);
    self->m_answer = answer;
    switch (answer) {
    case PROFILEANSWER_LOAD:
        switch (self->m_message) {
        case MESSAGE_LOAD_OR_NEW:
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        }
        break;
    case PROFILEANSWER_NEW:
        switch (self->m_message) {
        case MESSAGE_LOAD_OR_NEW:
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        }
        break;
    case PROFILEANSWER_YES:
        switch (self->m_message) {
        case MESSAGE_ASK_DASHBOARD: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            DWORD *d = (DWORD *)&data;
            d[0] = d[1] = XLD_LAUNCH_DASHBOARD_MEMORY;     // LD_LAUNCH_DASHBOARD: the reason, the context, ..
            d[2] = 'u';                 // the drive to free, and how much
            d[3] = g_saveJob.m_clustersNeeded;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case MESSAGE_NO_SPACE:
            self->m_message = MESSAGE_ASK_DASHBOARD;
            self->Start();
            break;
        }
        break;
    case PROFILEANSWER_NO:
        switch (self->m_message) {
        case MESSAGE_ASK_DASHBOARD:
            self->m_message = MESSAGE_NO_SPACE;
            self->Start();
            break;
        case MESSAGE_NO_SPACE:
            self->m_message = MESSAGE_LOAD_OR_NEW;
            self->Start();
            break;
        }
        break;
    }
}

// FUNCTION: 0x00070e60
// An event of the save system (SAVEEVENT_) while the search runs: too little space, or the search is over.
void CB3BootMemoryCardPage::Notify(int id)
{
    if (m_message == MESSAGE_SEARCH) {
        switch (id) {
        case SAVEEVENT_NO_ROOM:
            m_message = MESSAGE_NO_SPACE;
            Start();
            ResetSaveFlows();
            break;
        case SAVEEVENT_ROOM:
        case 0x37:                      // no known meaning (gamemodes/savestate.h)
        case SAVEEVENT_UNUSABLE_PROFILE:
            m_message = MESSAGE_LOAD_OR_NEW;
            Start();
            ResetSaveFlows();
            break;
        }
    }
}

// FUNCTION: 0x00070ed0 ?Start@CB3BootMemoryCardPage@@QAEXXZ
// Shows the message for m_message in the message box; that of too little space says how many blocks are missing.
void CB3BootMemoryCardPage::Start()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    switch (m_message) {
    case MESSAGE_SEARCH:
    case MESSAGE_SEARCH_1:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        return;
    case MESSAGE_LOAD_OR_NEW:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_LOAD_NEW, g_textBank->strings[TEXT_PROFILE_REQUIRED], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    case MESSAGE_NO_SPACE: {
        int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        FormatInt(&missing, g_postEventScratch[1], g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_postEventScratch[1], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    }
    case MESSAGE_ASK_DASHBOARD:
        g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_YES_NO, g_textBank->strings[TEXT_DASHBOARD_LOSES_GAME], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(HINT_CONFIRM | HINT_CHANGE, PADARROW_UP_DOWN);
        break;
    }
}

// A place and a size that three more screens of the game have too; nothing reads them.
#include "core/vec2.h"
CVec2 g_saveSearchMessageBoxPos(250.0f, 100.0f);                    // 0x004025F0
CVec2 g_saveSearchMessageBoxSize(350.0f, 280.0f);                    // 0x004025F8
