// Front-end screen C_vt_003ABF44 (g_screenMgr+0x1004) (config/tu_split.csv, 0x80290-0x80730).
// Only the small helpers so far; Show (0x80290) is not decompiled.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x000806d0 ?Func_806D0@C_vt_003ABF44@@
// Closes the prompt widget (g_widgetMgr+0xD80) if it is open, then reopens it for the cursor item
// (a word at +8): items 0..2 show it with 0x101, item 3 with 0x105.
void C_vt_003ABF44::Func_806D0()
{
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    int item = *(unsigned short *)((char *)this + 8);
    if (item < 0)
        return;
    if (item > 2) {
        if (item != 3)
            return;
        g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, item);
        return;
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 0, 3);
}
