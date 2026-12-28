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
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
#include "frontend/online/lobbypage.h"                  // g_onlinePlayers
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

void StartBootCheck();                            // 0x00018810 (src/game/savegame.cpp)

// FUNCTION: 0x00070bf0 ?Show@CB3BootMemoryCardPage@@QAE_NXZ
// Opens the prompt: the first page, with the number of saves found on the selected unit.
bool CB3BootMemoryCardPage::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_background.Open(1);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(5, g_textBank->strings[TEXT_SELECT_OPTION]);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    g_postEventScratch[1] = text;
    m_page = 4;
    m_saveCount = g_saveDevice.CountSaves(0);
    m_result = 0;
    StartBootCheck();
    Start();
    return true;
}

// FUNCTION: 0x00070cb0 ?Update@CB3BootMemoryCardPage@@UAEXXZ
// Per-frame update (phase 5 only): acts on the answer to the message m_result. Message 2: 4 (load a profile) and 5 (make one)
// leave the screen, the flow state picks the next by the answer. Too little space (3): YES asks whether to start the
// dashboard (4), and YES there starts it with the space that is needed; NO goes one message back.
void CB3BootMemoryCardPage::Update()
{
    CB3BootMemoryCardPage *self = this;
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    int r = g_widgetMgr.m_profileMessageBox.GetAnswer(0, 1);
    self->m_page = r;
    switch (r) {
    case 4:
        switch (self->m_result) {
        case 2:
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        }
        break;
    case 5:
        switch (self->m_result) {
        case 2:
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        }
        break;
    case 0:
        switch (self->m_result) {
        case 4: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            DWORD *d = (DWORD *)&data;
            d[0] = d[1] = 2;
            d[2] = 0x75;
            d[3] = g_saveJob.m_clustersNeeded;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 3:
            self->m_result = 4;
            self->Start();
            break;
        }
        break;
    case 1:
        switch (self->m_result) {
        case 4:
            self->m_result = 3;
            self->Start();
            break;
        case 3:
            self->m_result = 2;
            self->Start();
            break;
        }
        break;
    }
}

// FUNCTION: 0x00070e60
// An event of the save system while the search runs: 0x2F too little space, 0x2E, 0x37 and 0x3A the search is over.
void CB3BootMemoryCardPage::Notify(int id)
{
    if (m_result == 0) {
        switch (id) {
        case 0x2F:
            m_result = 3;
            Start();
            ResetSaveFlows();
            break;
        case 0x2E:
        case 0x37:
        case 0x3A:
            m_result = 2;
            Start();
            ResetSaveFlows();
            break;
        }
    }
}

// FUNCTION: 0x00070ed0 ?Start@CB3BootMemoryCardPage@@QAEXXZ
// Shows the message for m_result in the message box: 0 and 1 the search, 2 its result, 3 too little space with the
// missing number of blocks, 4 the question before the dashboard is started.
void CB3BootMemoryCardPage::Start()
{
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    switch (m_result) {
    case 0:
    case 1:
        g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[TEXT_LOADING], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        return;
    case 2:
        g_widgetMgr.m_profileMessageBox.Open(false, 4, g_textBank->strings[TEXT_PROFILE_REQUIRED], 0, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    case 3: {
        int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        FormatInt(&missing, g_postEventScratch[1], g_textBank->strings[TEXT_NO_SPACE_FOR_PROFILE]);
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_postEventScratch[1], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    }
    case 4:
        g_widgetMgr.m_profileMessageBox.Open(false, 1, g_textBank->strings[TEXT_DASHBOARD_LOSES_GAME], 1, 0);
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        g_widgetMgr.m_prompts.Prepare(0x108, 3);
        break;
    }
}

// A place and a size that three more screens of the game have too; nothing reads them.
#include "core/vec2.h"
CVec2 g_saveSearchMessageBoxPos(250.0f, 100.0f);                    // 0x004025F0
CVec2 g_saveSearchMessageBoxSize(350.0f, 280.0f);                    // 0x004025F8
