// The on-screen keyboard screen C_vt_003ABE54 (config/tu_split.csv tu 253, 0x98050-0x98E80,
// .CRT$XCU segment 241: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x00098b70 ?ClearResult@COnlineScreen3ABE54@@
void COnlineScreen3ABE54::ClearResult()
{
    m_e0 = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x00098b90 ?PollConfirm@COnlineScreen3ABE54@@
void COnlineScreen3ABE54::PollConfirm()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_e0 = 0;
    }
}

// FUNCTION: 0x00098370 ?Slot0@COnlineScreen3ABE54@@ (NONMATCHING game keeps push ebp/and esp,-8 with this in EBX and 988D0 this=EBX; our build has neither the frame nor EBX (988D0 stand-in homes this in EDI/ECX/stack); tried: aligned frames in callees, CScreen* call, dead CVec2 local, asm clobbers of ESI/EDI, 3-4 live locals); tried: aligned frames in HarnessEntry/callees, dead CVec2 local, asm xor esi/edi clobber, 3-4 live locals)
void COnlineScreen3ABE54::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_e0) {
        case 0:
            Func_983E0();
            break;
        case 1:
        case 2:
            Func_98680();
            break;
        case 3:
        case 4:
            Func_988D0();
            break;
        case 5:
            PollConfirm();
            break;
        }
    }
}

// FUNCTION: 0x000988d0 ?Func_988D0@COnlineScreen3ABE54@@ (NONMATCHING extra lea ecx,[edx+ecx*4] for the item pointer, `push ecx` instead of `sub esp,8`, mov eax,ebx before the tail jmp placed after pops; registers and branch layout otherwise match; tried: if/switch on m_40, case-3 statement orders, float scale local, direct Items()[m_40] expressions, tail-callee this=EAX stand-in)
// Left/right on the keyboard's list pages (state 3: page 2 list, 4: page 3 list): moves the cursor
// with wrap-around, plays the vertical-move cue and refreshes the item.
void COnlineScreen3ABE54::Func_988D0()
{
    int *cursor;
    int lo, hi;
    switch (m_40) {
    case 2:
        cursor = &m_e4;
        lo = 0;
        hi = 4;
        break;
    case 3:
        cursor = &m_e8;
        lo = m_94;
        hi = m_96 + 1;
        break;
    default:
        return;
    }
    int old = *cursor;
    if (g_race.input.MenuLeft(0)) {
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
        if (--*cursor < lo)
            *cursor = hi - 1;
    } else if (g_race.input.MenuRight(0)) {
        g_sfx.Func_141400();
        if (++*cursor >= hi)
            *cursor = lo;
    }
    if (*cursor != old) {
        CItem4C8 *item = &g_widgetMgr.m_w0B9C.Items()[m_40];
        if (item->type != 0 && item->type != 6)
            g_widgetMgr.m_w0B9C.SetItem(m_40, *cursor, g_fe_572104[item->type]);
    }
    Func_98BC0();
}
