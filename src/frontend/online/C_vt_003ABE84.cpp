// Online screen C_vt_003ABE84 (config/tu_split.csv tu 273, 0xB2520-0xB2FB0, .CRT$XCU segment 258:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE84.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x000b2820 ?Slot0@COnlineScreen3ABE84@@ (NONMATCHING the game keeps push ebp/and esp,-8 (alignment mode) in Slot0; our LTCG build gives no frame although callees hold aligned CVec2 locals and the driver calls Slot0 through CScreen*; the switch/branches otherwise match; tried: aligned frames in both callees, CScreen* virtual call, this EDI stand-in)
void COnlineScreen3ABE84::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_650) {
        case 0:
            Func_B2860();
            break;
        case 1:
            Func_B2B90();
            break;
        }
    }
}

// FUNCTION: 0x000b2e50 ?ShowMenu@COnlineScreen3ABE84@@ (NONMATCHING the game holds the constant 4 in AL, keeps header in ESI, uses EBP as a scratch register (3 pushes + entry pad) and the m_0e diamond as jle with 0/1 stores, ours if-converts to setle and keeps immediates; same family as C_vt_003ABF1C::ShowMenuTwo; tried: store orders, style local hoisted, early style load, ALIGN_PROVIDER caller)
// Sets the three-column options menu up from this screen's item tables and switches the first
// three items to the values the screen holds.
void COnlineScreen3ABE84::ShowMenu(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x18);
    header->count = count;
    header->columns = 3;
    unsigned char style = (unsigned char)p[0x78];
    SMenuBody *body = (SMenuBody *)(p + 0x1c);
    body->title = g_textBank->strings[0x2AD];
    body->style = style;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    body->items = p + 0x68;
    body->kind = 4;
    SMenuBody *body2 = (SMenuBody *)(p + 0x30);
    body2->title = g_textBank->strings[0x2BA];
    int style2 = *(int *)(p + 0x170);
    body2->m_04 = 0;
    body2->m_10 = 0;
    body2->kind = 4;
    body2->style = (unsigned char)style2;
    body2->items = p + 0x120;
    if (style2 > 0)
        body2->m_0e = 0;
    else
        body2->m_0e = 1;
    SMenuBody *body3 = (SMenuBody *)(p + 0x44);
    body3->title = g_textBank->strings[0x2BB];
    int style3 = *(int *)(p + 0x640);
    body3->m_04 = 0;
    body3->m_10 = 0;
    body3->kind = 4;
    body3->style = (unsigned char)style3;
    body3->items = p + 0x4a8;
    if (style3 > 0)
        body3->m_0e = 0;
    else
        body3->m_0e = 1;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x644);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x648);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x64c);
        g_widgetMgr.m_w0B9C.SetItem(2, on, g_fe_572104[type]);
    }
}
