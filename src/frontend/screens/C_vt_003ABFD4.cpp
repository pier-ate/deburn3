// Front-end screen C_vt_003ABFD4 (g_screenMgr+0x185C), the sound-options screen
// (config/tu_split.csv, 0x828F0-0x82F5F). Not yet decompiled: Slot0 (0x82BB0, 850 bytes), 0x828F0
// (700 bytes) and 0x82F30.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "app/feloadtask.h"
#include "game/savegame.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x00082f10
// Restarts the sound-test countdown; the screen's "busy" flag is cleared again unless it is
// being left.
void C_vt_003ABFD4::Slot1()
{
    g_sfx.m_testTimer = 1;
    if (!m_54)
        g_feFlag_55927E = false;
}

// FUNCTION: 0x00082f30 (NONMATCHING: type kept in DL (mov dl / movzx edx,dl) instead of AL/direct movzx EDX, volume loads/tails scheduled differently; tried: separate cases, goto-shared volume, ternary if-chain, int/unsigned/unsigned char type)
// Shows the value of option row i (selected by the row's kind) on the sound-options menu.
void C_vt_003ABFD4::Func_82F30(int i)
{
    int value;
    unsigned char type;
    int volume;
    switch (((int *)this)[0x11 + i]) {
    case 2:
        type = g_widgetMgr.m_w0B9C.Items()[i].type;
        if (type == 0 || type == 6)
            return;
        value = (int)((char *)&g_options)[0x39];
        break;
    case 1:
        volume = g_audioVolumeA;
        value = volume / 5;
        g_widgetMgr.m_w0B9C.Items()[i].m_00[0xc] = (char)value;
        type = g_widgetMgr.m_w0B9C.Items()[i].type;
        break;
    case 0:
        volume = g_audioVolumeB;
        value = volume / 5;
        g_widgetMgr.m_w0B9C.Items()[i].m_00[0xc] = (char)value;
        type = g_widgetMgr.m_w0B9C.Items()[i].type;
        break;
    default:
        return;
    }
    g_widgetMgr.m_w0B9C.SetItem(i, value, g_fe_572104[type]);
}
