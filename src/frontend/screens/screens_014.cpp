// Name-entry screen C_vt_003ABFDC (g_screenMgr+0x3194), part 1 (config/tu_split.csv tu 207,
// 0x7A6C0-0x7ADEF, .CRT$XCU segment 197: headers H1 H2 H3 H5 H4 H6). The text typed on the
// on-screen keyboard (widget g_widgetMgr+0xF40) lives in the buffer at 0x553F44. Not yet
// decompiled: Slot0 (0x7A6C0, 1220 bytes), 0x7AC40 (C_vt_003AC05C::Activate) and 0x7AD30.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"

extern const unsigned short *g_fe_553F44;       // 0x00553F44 the text being typed (UTF-16)

enum { NAME_CAPACITY = 9 };

// FUNCTION: 0x0007ab90  (NONMATCHING: layout identical up to the cdecl WStrNCpy calls; the game pops the call's 4 bytes once after the join (add esp,4 after the arms), we pop in each arm; tried: item assigned before/after the call, shared body with one branch)
// Copies the typed text (when there is any) into the field being edited and hides the keyboard.
void C_vt_003ABFDC::StoreName()
{
    if (m_keyboard != 1)
        return;

    int item;
    switch (m_field) {
    case 0: {
        int length = 0;
        while (g_fe_553F44[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name0, g_fe_553F44, NAME_CAPACITY);
        item = 0;
        break;
    }
    case 1: {
        int length = 0;
        while (g_fe_553F44[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name1, g_fe_553F44, NAME_CAPACITY);
        item = 1;
        break;
    }
    default:
        return;
    }
    g_widgetMgr.m_w0B9C.SetItemOn(item, false);
    m_keyboard = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x0007ac20
void C_vt_003ABFDC::HideKeyboard()
{
    if (m_keyboard == 1) {
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}
