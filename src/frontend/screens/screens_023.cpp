// Front-end screen C_vt_003ABFE4 (g_screenMgr+0x2324): its activation (config/tu_split.csv, 0x85440-0x85590).
// A two-entry pick list; the entry in +4 is the starting cursor.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C0.h"
#include "core/textbank.h"

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

extern float g_fe_56C238;               // 0x0056C238 the menu width
extern CFeHelpText g_fe_46889C;         // 0x0046889C

struct CPickView
{
    void      *vptr;                    // +0x00
    int        m_selection;             // +0x04
    CFeListPos m_list;                  // +0x08
    CMenuItem  m_item0;                 // +0x0C
    CMenuItem  m_item1;                 // +0x14
};

// FUNCTION: 0x00085440 (NONMATCHING the pos/count word stores swap places, an extra spill of width into the frame slot before the Setup call, and the SetHelp tail: text in EDX not EAX, list pushed early; tried: At<> refs, view struct, items array vs two members, pointer locals, count-first, no width local = worse 32, local SetHelp stand-in this=EAX/help=EBX 25->20, list stores through v->m_list with no list local 20->15 (2 in EAX, cursor in DX as in the game); suspect: the width local's home is the realigned frame slot and the SetHelp 0xCA090 stand-in shape; best score 15)
// Called (this in EAX) by C_vt_003AC158::OnMessage (0x69B35).
bool C_vt_003ABFE4::Activate()
{
    CPickView *v = (CPickView *)this;
    SetCurrentScreen(this);
    v->m_list.pos = (unsigned short)v->m_selection;
    v->m_list.count = 2;
    CMenuItem *items = &v->m_item0;
    items->text = g_textBank->strings[2434];      // +0x2608
    items->enabled = false;
    items->highlight = false;
    v->m_item1.text = g_textBank->strings[2435];      // +0x260C
    float width = g_fe_56C238;
    v->m_item1.enabled = false;
    v->m_item1.highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->m_list, items, false, width, false);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[220]);     // +0x370
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_fe_46889C.text = g_textBank->strings[225];    // +0x384
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    return true;
}
