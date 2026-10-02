// Front-end screen C_vt_003ABFD4 (g_screenMgr+0x185C), the sound-options screen
// (config/tu_split.csv, 0x828F0-0x82F5F). Not yet decompiled: Slot0 (0x82BB0, 850 bytes), 0x828F0
// (700 bytes) and 0x82F30.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x00082f10
// Restarts the sound-test countdown; the screen's "busy" flag is cleared again unless it is
// being left.
void C_vt_003ABFD4::Slot1()
{
    g_sfx.m_testTimer = 1;
    if (!m_54)
        g_feFlag_55927E = false;
}
