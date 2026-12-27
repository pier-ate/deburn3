// Popup screen C_vt_003AC0E8 (g_screenMgr+0x3184, 0x55C514): the memory-card / save prompt
// (config/tu_split.csv, 0x70BF0-0x71000). Start (0x70ED0) is not decompiled yet.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 188 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants188(float r) { return r * krPopupWidth; }
#include "frontend/p17_fe.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_onlinePlayers
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

void StopSaveFlow();                            // 0x00018810 (src/game/savegame.cpp)

// FUNCTION: 0x00070bf0 ?Show@CPopupView@@QAE_NXZ
// (formerly not matching: formerly not matching: the body matches except the game pushes EDI at entry, before the g_feFade.m_screen test; ours pushes it after the Reset arm (shrink-wrapped); tried: manual SetCurrentScreen x2 orders, Refresh via local pointer, three Reset stand-ins (asm xor esi/edi, two live locals)
// Returns true (al = 1).
// Opens the prompt: the first page, with the number of saves found on the selected unit.
bool CPopupView::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[0xC9]);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    g_fe_467730[1] = text;
    m_page = 4;
    m_saveCount = g_saveDevice.CountSaves(0);
    m_result = 0;
    StopSaveFlow();
    Start();
    return true;
}

// FUNCTION: 0x00070cb0 ?Slot0@C_vt_003AC0E8@@UAEXXZ
// Per-frame update while the popup is up (phase 5): polls the prompt widget for the pressed button
// and advances the prompt (m_result) or leaves the screen.
void C_vt_003AC0E8::Slot0()
{
    CPopupView *self = (CPopupView *)this;
    if (g_feFade.m_phase != 5)
        return;
    int r = g_widgetMgr.m_w68F0.Func_D1660(0, 1);
    self->m_page = r;
    switch (r) {
    case 4:
        switch (self->m_result) {
        case 2:
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            break;
        }
        break;
    case 5:
        switch (self->m_result) {
        case 2:
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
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
void CPopupView::Notify(int id)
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

// FUNCTION: 0x00070ed0 ?Start@CPopupView@@QAEXXZ
// Shows the current prompt text for m_result (0/1 the question, 2 and 3 the results, 4 the
// not-enough-space message with the missing amount) in the big prompt widget.
void CPopupView::Start()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    switch (m_result) {
    case 0:
    case 1:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        return;
    case 2:
        g_widgetMgr.m_w68F0.Func_D0890(false, 4, g_textBank->strings[0x8B8], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    case 3: {
        int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        FormatInt(&missing, g_fe_467730[1], g_textBank->strings[0x84]);
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_fe_467730[1], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    }
    case 4:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x86], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    }
}

// (q38x) A place and a size that three more screens of the game have too; nothing reads them.
#include "core/vec2.h"
CVec2 g_unread4025F0(250.0f, 100.0f);                    // 0x004025F0
CVec2 g_unread4025F8(350.0f, 280.0f);                    // 0x004025F8
