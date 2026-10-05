// Front-end screen C_vt_003AC0D8 (g_screenMgr+0xCE0) (config/tu_split.csv tu 190, 0x74750-0x755DF,
// .CRT$XCU segment 183: headers H1 H2 H3 H5 H4 H6). 0x74750 and 0x74940 are its helpers, Slot0
// (0x74C60, 2412 bytes) is the main update. 0x755D0 is Slot1, the 5-byte tail of the TU.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/C_vt_003AB4D0.h"
#include "core/textbank.h"
#include "assets/events.h"
#include "camera/tracktables.h"

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// FUNCTION: 0x00074750 (NONMATCHING structure matches (switch, ids in regs, SetText/SetHelp tails) but the game pads the frame (push ecx; push ebx at entry: alignment frame not reproduced by ALIGN_PROVIDER in the driver or a noinline provider helper) and tail-duplicates the two text-bank lookups into every switch arm; tried: shared lookup after the switch, per-arm lookups with goto (folds ids to constants), provider variants)
// Sets the header (g_widgetMgr+0xA98) and the help text (+0xD08) for the page: `state` set shows a blank.
void C_vt_003AC0D8::Func_74750(bool state, bool title)
{
    m_12 = state;
    int idA, idB;                       // left unassigned on the paths where no page matched
    const unsigned short *a, *b;
    if (state) {
        a = b = (const unsigned short *)L" ";
    } else {
        switch (m_04) {
        case 0:
            idA = 0xE3;
            idB = 0xE4;
            break;
        case 1:
            idA = 0xE8;
            switch (m_08) {
            case 2:
                idB = 0xEC;
                break;
            case 1:
                idB = 0xEB;
                break;
            case 0:
                idB = 0xEA;
                break;
            }
            break;
        case 2:
        {
            int index = g_widgetMgr.m_w0070.m_entries[g_widgetMgr.m_w0070.m_sel].index;
            idA = 0xF5;
            if (g_widgetMgr.m_w0070.IsSelectedLocked())
                idB = index + 0xA15;
            else
                idB = EventText(index);
            break;
        }
        case 4:
            idA = 0xF5;
            idB = GetEventTextId(g_widgetMgr.m_w0070.m_entries[g_widgetMgr.m_w0070.m_sel].index,
                                 g_widgetMgr.m_w0070.IsSelectedLocked());
            break;
        }
        a = g_textBank->strings[idA];
        b = g_textBank->strings[idB];
    }
    if (title) {
        if (g_widgetMgr.m_w0A98.m_active)
            g_widgetMgr.m_w0A98.Raw<const unsigned short *>(0x20) = a;
        else
            g_widgetMgr.m_w0A98.SetText(0xE, a);
    }
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(b, true, false, 80.0f);
    } else {
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_fe_46889C.text = b;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    }
}

// FUNCTION: 0x000755d0
void C_vt_003AC0D8::Slot1()
{
    m_10 = false;
}
