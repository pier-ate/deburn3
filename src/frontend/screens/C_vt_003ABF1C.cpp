// Front-end screen C_vt_003ABF1C (config/tu_split.csv tu 241, 0x8C920-0x8D630, g_screenMgr+0x2340;
// .CRT$XCU segment 230: headers H1 H2 H3 H5 H4 H6). Start (0x8C920) is not decompiled yet. (p13_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x0008cdb0 (NONMATCHING the game's Slot0 has an `and esp,-8; push ecx` frame and non-tail calls; ours is frameless with a tail jmp. esc5 (R7b): with only two callees it cannot be a provider, and no toy realigns such a virtual; a `switch` with a deleted CVec2 local and an untrusted caller gives the right body and pads but no `and esp` (35 vs 45); tried: aligned locals in the callee stand-ins, aligned caller helpers, this-in-EDI stand-in shapes)
// Per-frame update: while the screen is in phase 5, runs the step for its sub-state.
void C_vt_003ABF1C::Slot0()
{
    if (g_feScreenPhase == 5) {
        int state = *(int *)((char *)this + 0x6c4);
        if (state == 0)
            Func_8CDF0();
        else if (state == 1)
            Func_8D020();
    }
}

// FUNCTION: 0x0008d590 (matches with SetItem's int-`on` overload; the driver's stand-in was the bool one)
// Sets the options menu up with this screen's items and switches the first item off.
void C_vt_003ABF1C::ShowMenu(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 1;
    unsigned char style = (unsigned char)p[0x6b0];
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[699];
    body->items = p + 0x518;
    body->style = style;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6bc);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x0008d330 ShowMenuThree (NONMATCHING same jle diamond as 0x8D490/0x79880: the game keeps `m_0e = style2 > 1 ? 0 : 1` as a branch (cmp hoisted after the style load, dl=4 shared, EBP as a third callee-saved temp, hence the entry `push ecx` pad and the title/style stores in other registers) where ours if-converts to setle; tried: if/else both polarities, set-0-then-1, bool local, ternary)
// The three-column variant of ShowMenuTwo: a third body (+0x50, kind 5) over the items at +0xc8.
void C_vt_003ABF1C::ShowMenuThree(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 3;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[685];
    body->style = (unsigned char)p[0xec];
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    body->items = p + 0xdc;
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    body2->title = g_textBank->strings[698];
    int style2 = *(int *)(p + 0x1e0);
    body2->m_04 = 0;
    body2->m_10 = 0;
    body2->kind = 4;
    body2->style = (unsigned char)style2;
    body2->items = p + 0x190;
    if (style2 > 1)
        body2->m_0e = 0;
    else
        body2->m_0e = 1;
    SMenuBody *body3 = (SMenuBody *)(p + 0x50);
    body3->title = g_textBank->strings[691];
    body3->items = p + 0xc8;
    body3->style = (unsigned char)(p[0xca] - p[0xc8]);
    body3->kind = 5;
    body3->m_0e = 0;
    body3->m_10 = 0;
    body3->m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6c0);
        g_widgetMgr.m_w0B9C.SetItem(2, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x0008d490 ?ShowMenuTwo@C_vt_003ABF1C@@ (NONMATCHING the game keeps `if (style2 > 1) m_0e = 0; else m_0e = 1` as a jle diamond with the cmp hoisted next to the load (title/style stores in different registers: ebx pushed after, esi title), ours if-converts to setle; tried: if/else, set-1-then-0, early diamond, cast, unsigned style)
// The two-column variant of ShowMenu: a second body (+0x3C) with its own items (+0x190) and style (+0x1E0).
void C_vt_003ABF1C::ShowMenuTwo(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 2;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[685];
    body->style = (unsigned char)p[0xec];
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    body->items = p + 0xdc;
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    body2->title = g_textBank->strings[698];
    int style2 = *(int *)(p + 0x1e0);
    body2->m_04 = 0;
    body2->m_10 = 0;
    body2->kind = 4;
    body2->style = (unsigned char)style2;
    body2->items = p + 0x190;
    if (style2 > 1)
        body2->m_0e = 0;
    else
        body2->m_0e = 1;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
}
