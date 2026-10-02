// Widget C_vt_003AB4F0 (g_widgetMgr+0x0000), the screen fader/overlay (config/tu_split.csv
// tu 285, 0xB9620-0xBAB00, .CRT$XCU segment 270: headers H1 H2 H3 H5 H4 H6). Only Release is
// decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"

// FUNCTION: 0x000ba980
void C_vt_003AB4F0::Release()
{
    m_active = false;
    Close();
}
