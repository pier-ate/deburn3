// Front-end screen C_vt_003ABFE4 (g_screenMgr+0x2324): its activation (config/tu_split.csv, 0x85440-0x85590).
// A two-entry pick list; the entry in +4 is the starting cursor.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C0.h"
#include "core/textbank.h"

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

extern float g_fe_56C238;               // 0x0056C238 the menu width
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

struct CPickView
{
    void      *vptr;                    // +0x00
    int        m_selection;             // +0x04
    CFeListPos m_list;                  // +0x08
    CMenuItem  m_item0;                 // +0x0C
    CMenuItem  m_item1;                 // +0x14
};

// FUNCTION: 0x00085440
// esc141: count stored through its own pointer (keeps it after pos), width copied as int bits (a float
// local was also stored to the realigned frame slot), help text read into a local before the pos store.
// Called (this in EAX) by C_vt_003AC158::OnMessage (0x69B35).
bool C_vt_003ABFE4::Activate()
{
    CPickView *v = (CPickView *)this;
    SetCurrentScreen(this);
    v->m_list.pos = (unsigned short)v->m_selection;
    unsigned short *count = (unsigned short *)&v->m_list.count;
    *count = 2;
    CMenuItem *items = &v->m_item0;
    items->text = g_textBank->strings[2434];      // +0x2608
    items->enabled = false;
    items->highlight = false;
    v->m_item1.text = g_textBank->strings[2435];      // +0x260C
    // The width is copied as its bits: a float local here gets a dead store to the frame slot.
    int widthBits = *(int *)&g_fe_56C238;
    v->m_item1.enabled = false;
    v->m_item1.highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, items, false, *(float *)&widthBits, false);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[220]);     // +0x370
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *help = g_textBank->strings[225];    // +0x384
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_fe_56C238 = StartValue(640.0f);                  // 0x0056C238
// ==== end of data ====
