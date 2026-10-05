// Award debug menu helpers (config/tu_split.csv, 0x7ADF0-0x7B730). Only the counter step is
// decompiled so far.
#include "frontend/p17_fe.h"
#include "core/maths.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "core/textbank.h"
#include "cg1/unicode.h"

extern unsigned short *g_feTextHeap;    // 0x00559278 bump allocator for screen texts
extern float g_fe_56B3D8;               // 0x0056B3D8 (placeholder: the menu width)

// FUNCTION: 0x0007adf0 ?Activate@C_vt_003ABFBC@@ (NONMATCHING only the position of `m_10 = -1`: the game stores it after loading g_fe_56B3D8 and pushing the width/0 for Setup, ours before the load; everything else identical; tried: width local (spilled), items local, list pointer local (fixed the EBX/EDI homes), do-while loop (fixed the unroll))
// The debug unlock menu: becomes the current screen, fills in its four choices and lays the list out.
bool C_vt_003ABFBC::Activate()
{
    SetCurrentScreen(this);
    CFeListPos *list = &m_list;
    list->pos = m_04;
    list->count = 9;
    int i = 0;
    do {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 64;
        m_texts[i] = text;
        i++;
    } while (i < 9);
    Utf8ToUnicode("Unlock All", m_texts[0], 0x40);
    Utf8ToUnicode("Lock All", m_texts[1], 0x40);
    Utf8ToUnicode("Show All Race Awards", m_texts[2], 0x40);
    Utf8ToUnicode("Show All Crash Awards", m_texts[3], 0x40);
    BuildItems();
    m_10 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_menu, false, g_fe_56B3D8, false);
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0xCE]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x0007b6c0 ?Adjust@CAwardCounter@@QAEXH@Z
// Adds `delta` to the counter, scaled by tens while the counter has more digits than the step,
// and keeps the add from wrapping (the step falls to a tenth when it would overflow).
void CAwardCounter::Adjust(int delta)
{
    for (unsigned step = 10; step < 0xFFFFFFFF; step *= 10) {
        if (m_value < step)
            break;
        delta *= 10;
    }
    unsigned inc = delta;
    if (AbsInt(delta) + m_value < m_value) {
        inc = delta / 10;
    }
    m_value += inc;
}
