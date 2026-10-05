// Popup screen C_vt_003AC0E8 (g_screenMgr+0x3184, 0x55C514): the memory-card / save prompt
// (config/tu_split.csv, 0x70BF0-0x71000). Start (0x70ED0) is not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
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

extern unsigned short *g_feTextHeap;            // 0x00559278 (frontend/online/screens_C_vt_003ABF04.h)
void StopSaveFlow();                            // 0x00018810 (src/game/savegame.cpp)
extern int g_saveSpaceNeeded;                   // 0x0044CB14 (profile block; src/gamemodes/gamemodes_001.cpp)
extern int g_saveSpaceFree;                     // 0x0044CB18 (p194: the free space seen when the prompt was built)

// FUNCTION: 0x00070bf0 ?Show@CPopupViewEx@@QAE_NXZ (NONMATCHING: the body matches except the game pushes EDI at entry, before the g_feCurrentScreen test; ours pushes it after the Reset arm (shrink-wrapped); tried: manual SetCurrentScreen x2 orders, Refresh via local pointer, three Reset stand-ins (asm xor esi/edi, two live locals))
// Returns true (al = 1); flowscreens.h declares CPopupView::Show void, hence the derived view.
// Opens the prompt: the first page, with the number of saves found on the selected unit.
bool CPopupViewEx::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[0xC9]);
    unsigned short *text = g_feTextHeap;
    g_feTextHeap += 0x100;
    g_fe_467730[1] = text;
    m_page = 4;
    m_saveCount = g_saveDevice.CountSaves(0);
    m_result = 0;
    StopSaveFlow();
    Start();
    return true;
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

// FUNCTION: 0x00070ed0 ?Start@CPopupView@@QAEXXZ (NONMATCHING: one adjacent-instruction order: the game sets edx=3 before `push this` (0x550CB0) for Func_D4700, ours pushes this first; everything else identical; tried: default: return, local pointer to the widget (worse))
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
        break;
    case 3: {
        int missing = g_saveSpaceNeeded - g_saveDevice.m_freeClusters;
        g_saveSpaceFree = g_saveDevice.m_freeClusters;
        FormatInt(&missing, g_fe_467730[1], g_textBank->strings[0x84]);
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_fe_467730[1], 1, 0);
        break;
    }
    case 4:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x86], 1, 0);
        break;
    default:
        return;
    }
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
}

// FUNCTION: 0x00070cb0 ?Slot0@C_vt_003AC0E8@@UAEXXZ (NONMATCHING: body instruction-for-instruction the same shape but the game's frame is `push ebp; mov ebp,esp; and esp,-8; sub esp,0xc00` (the 0xC00 LAUNCH_DATA at esp+8, so an 8-byte aligned slot sits below it) and ours is `sub esp,0xc08` with no frame / ebp frame without `and`; tried: 3 W stand-ins (D1660, Play, XLaunch) + W D0890, dead named CVec2 local, ALIGN_UNTRUSTED_CALL for the harness call)
// Per-frame update while the popup is up (phase 5): polls the prompt widget for the pressed button
// and advances the prompt (m_result) or leaves the screen.
void C_vt_003AC0E8::Slot0()
{
    CPopupView *self = (CPopupView *)this;
    if (g_feScreenPhase != 5)
        return;
    int r = g_widgetMgr.m_w68F0.Func_D1660(0, 1);
    self->m_page = r;
    switch (r) {
    case 4:
        if (self->m_result == 2) {
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
        }
        break;
    case 5:
        if (self->m_result == 2) {
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
        }
        break;
    case 0:
        switch (self->m_result) {
        case 4: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            DWORD *d = (DWORD *)&data;
            d[0] = 2;
            d[1] = 2;
            d[2] = 0x75;
            d[3] = g_saveSpaceNeeded;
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
