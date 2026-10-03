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

extern unsigned short *g_feTextHeap;            // 0x00559278 (frontend/online/screens_C_vt_003ABF04.h)
void StopSaveFlow();                            // 0x00018810 (src/game/savegame.cpp)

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
