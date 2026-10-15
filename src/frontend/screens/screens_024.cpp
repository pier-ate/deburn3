// Front-end screens C_vt_003ABFE4 (g_screenMgr+0x2324) and C_vt_003AC0E0 (g_screenMgr+0xB40)
// (config/tu_split.csv tu 231, 0x85590-0x85F70, .CRT$XCU segment 220: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/menudesc.h"
#include "frontend/C_vt_003AB4C8.h"
#include "core/conv.h"

enum { MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

static const int kValues[3] = { 4, 6, 8 };       // 0x391CB4

// FUNCTION: 0x00085590
// Idle input of the pick list: accept stores the highlighted entry, back leaves, up/down move.
void C_vt_003ABFE4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    CPad *pad = &g_race.input.pads[g_race.input.padOfPlayer[0]];
    if (pad->menu.rep[MENU_ACCEPT].pressed) {
        m_selection = At<CFeListPos>(this, 8).pos;
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    }
    if (pad->menu.rep[MENU_BACK].pressed) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (pad->menu.rep[MENU_UP].pressed) {
        unsigned short p = At<CFeListPos>(this, 8).pos;
        if (p) {
            At<CFeListPos>(this, 8).pos = p - 1;
            return;
        }
    }
    if (pad->menu.rep[MENU_DOWN].pressed)
        At<CFeListPos>(this, 8).Next();
}

// FUNCTION: 0x00085700 ?Activate@C_vt_003AC0E0@@ (NONMATCHING this=EBX and everything else match; the game stores the three pointers' bases (lea esi/ebp, mov edi,table) after the phase store, here they are scheduled before the jne; tried: locals before/after SetCurrentScreen, pointer-walk loop, index loop, uninitialised-then-assigned locals, table-pointer loop (68); also the call to Func_85880 pushes this (game mov eax,ebx) because 0x85880 still takes this on the stack; suspect: shrink-wrapping of the pushes past the inline SetCurrentScreen + 0x85880's convention; best score 33, 36 with the header-first 0x85880 now in the file)
// Activation (this in EBX; called from the flow state at 0x6B590): formats the three numbers,
// counts the connected pads and opens the title and widgets.
bool C_vt_003AC0E0::Activate()
{
    UTF16 *text;
    UTF16 **ptrs;
    SetCurrentScreen(this);

    text = &At<UTF16>(this, 0x80);
    ptrs = &At<UTF16 *>(this, 0x94);
    for (int i = 0; i < 3; i++) {
        int value = kValues[i];
        UTF16 *dst = text;
        if (value < 0) {
            UTF16 sign = g_minusSign;
            value = -value;
            *dst++ = sign;
        }
        IntToWStr(dst, value, 0, 0);
        *ptrs++ = text;
        text += 3;
    }

    char active = 0;
    CPad *pad = g_race.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    At<bool>(this, 0xB8) = active > 1;

    At<unsigned short>(this, 0x78) = 2;
    At<unsigned short>(this, 0x7A) = 8;
    At<unsigned short>(this, 0x7C) = 1;
    At<unsigned short>(this, 0x7E) = 5;

    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14F]);
    Func_85880(0);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    At<int>(this, 0xB4) = 0;
    return true;
}

// FUNCTION: 0x00085840 ?Slot0@C_vt_003AC0E0@@
// Idle update: state 0 and 1 hand over to their handlers once the screen is up.
void C_vt_003AC0E0::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feScreenPhase != 5)
        return;

    switch (At<int>(this, 0xB4)) {
    case 0:
        Func_85AC0();
        break;
    case 1:
        Func_85DB0();
        break;
    }
}

extern int   g_fe_391C8C[];             // 0x00391C8C per-cursor mode table (+8/+0x18/+0x20: the row item records)
extern float g_fe_572104[];             // 0x00572104 the scale per item type

// This screen's members: the five-row option menu description and its three value choices.
struct CScreen0E0View
{
    void           *vptr;               // +0x00
    int             m_mode;             // +0x04 chosen mode (g_fe_391C8C[cursor 0])
    int             m_04b;              // +0x08 g_fe_391C8C[cursor 1 + 4]
    char            m_0c;               // +0x0C
    char            m_0d;               // +0x0D cursor 3
    bool            m_0e;               // +0x0E cursor 4 == 0
    char            m_0f;
    SMenuHeader     m_header;           // +0x10 count = the selected row, columns = 5
    SMenuBody       m_body[5];          // +0x14 stride 0x14
    unsigned short  m_range[4];         // +0x78 {lo, hi, lo2, hi2}
    UTF16           m_text[9];          // +0x80
    UTF16          *m_ptrs[3];          // +0x94
    int             m_cursor[5];        // +0xA0 current value of rows 0, 3, 1, 2, 4 (see below)
    int             m_state;            // +0xB4
    bool            m_multi;            // +0xB8
};
typedef char CheckSize_CScreen0E0View[sizeof(CScreen0E0View) == 0xBC ? 1 : -1];

static __forceinline void SetRowItem(CScreen0E0View *v, int row, int on)
{
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[row].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(row, on, g_fe_572104[type]);
}

// FUNCTION: 0x00085880 ?Func_85880@C_vt_003AC0E0@@QAEXG@Z (NONMATCHING the game takes this in EAX (copied to EDI, header ptr in EBP, ret 4); here this is a stack param too (ret 8) with EBP=this/EDI=header; the rest of the body matches; tried: int vs unsigned short a, count store first/last, title store first, header pointer local, int copy of a. esc81: the game writes the body fields directly off this (edi+0x14..), not through a body pointer, stores count then columns through a header pointer (lea ebp,[edi+0x10]) first, and reads style through the items pointer (lea esi,&m_range[k]; dl=[esi+2]-[esi]); a header-pointer + direct-body variant gets the body offsets right (58 -> 60 lines, this still EBP/stack): next step is the items-pointer form for the two range rows. sv48: items-pointer local `range` for both range rows = game's ESI (102 -> 96); this still EBP (stack) and header EDI where the game has this=EDI, header=EBP; CONV_STACK(a) puts both on the stack; best score 96)
// Lays out the five rows of the screen, hands them to the options widget and sets each row's value.
void C_vt_003AC0E0::Func_85880(unsigned short a)
{
    CScreen0E0View *v = (CScreen0E0View *)this;
    v->m_header.count = a;
    SMenuHeader *header = &v->m_header;
    header->columns = 5;
    SMenuBody *body = &v->m_body[0];
    body->title = g_textBank->strings[0x2B6];
    body->items = &g_fe_391C8C[2];
    body->style = 2;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    body = &v->m_body[2];
    body->title = g_textBank->strings[0x2BD];
    unsigned short *range = &v->m_range[2];
    body->items = range;
    body->style = (unsigned char)(range[1] - range[0]);
    body->kind = 5;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    body = &v->m_body[3];
    body->title = g_textBank->strings[0x9A7];
    body->items = &g_fe_391C8C[6];
    body->style = 2;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    body = &v->m_body[4];
    body->title = g_textBank->strings[0xB25];
    body->items = &g_fe_391C8C[8];
    body->style = 2;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    body = &v->m_body[1];
    if (g_fe_391C8C[v->m_cursor[0]] == 1) {
        body->title = g_textBank->strings[0x2AF];
        body->items = v->m_ptrs;
        body->style = 3;
        body->kind = 3;
    } else {
        body->title = g_textBank->strings[0x2AF];
        range = &v->m_range[0];
        body->items = range;
        body->style = (unsigned char)(range[1] - range[0]);
        body->kind = 5;
    }
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, &v->m_body[0]);
    SetRowItem(v, 0, v->m_cursor[0]);
    SetRowItem(v, 1, v->m_cursor[2]);
    SetRowItem(v, 2, v->m_cursor[3]);
    SetRowItem(v, 3, v->m_cursor[1]);
    SetRowItem(v, 4, v->m_cursor[4]);
    g_widgetMgr.m_w0B9C.SetItemEnabled(v->m_multi, 0);
}

// FUNCTION: 0x00085AC0 ?Func_85AC0@C_vt_003AC0E0@@QAEXXZ (NONMATCHING call to Func_85880 differs: the game passes this in EAX + movzx push, 0x85880 is NONMATCHING with this on the stack; accept block: the game stores +8 before +0xD, ECX/EDX swapped, m_b38 movsx before the sfx flag load; tried: list cast per up/down arm (85 -> 72), named fields for +4..+0xE, bool temp for +0xE, !x form; suspect: fix 0x85880's entry first; best score 72)
// Idle input of the row list: tracks the pad count, accept/back leave the screen, up/down move the
// highlighted row, left/right change its value.
void C_vt_003AC0E0::Func_85AC0()
{
    CONV_ALIGN_NEED();
    CScreen0E0View *v = (CScreen0E0View *)this;

    char active = 0;
    CPad *pad = g_race.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    bool multi = active > 1;
    if (multi != v->m_multi) {
        v->m_multi = multi;
        if (!multi) {
            v->m_cursor[0] = 0;
            v->m_cursor[2] = v->m_range[0];
        }
        if (At<bool>(&g_widgetMgr.m_w0B9C, 0xA))
            g_widgetMgr.m_w0B9C.Release();
        Func_85880(v->m_header.count);
        return;
    }

    if (g_race.input.MenuAccept(0)) {
        v->m_mode = g_fe_391C8C[v->m_cursor[0]];
        v->m_04b = g_fe_391C8C[v->m_cursor[1] + 4];
        v->m_0d = (char)v->m_cursor[3];
        v->m_0e = !v->m_cursor[4];
        if (g_fe_391C8C[v->m_cursor[0]] == 1)
            v->m_0c = (char)g_fe_391C8C[v->m_cursor[2] + 10];
        else
            v->m_0c = (char)v->m_cursor[2];
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 0;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    }
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    CFeListPos *list;
    if (g_race.input.MenuUp(0)) {
        list = (CFeListPos *)&v->m_header;
        unsigned short p = list->pos;
        if (p) {
            list->pos = p - 1;
            goto moved;
        }
    }
    if (g_race.input.MenuDown(0)) {
        list = (CFeListPos *)&v->m_header;
        if (!list->Next())
            goto lr;
moved:
        if (v->m_body[list->pos].m_0e) {
            g_widgetMgr.m_w0D80.Func_D5DA0(At<unsigned __int64>(&g_widgetMgr.m_w0D80, 0x10) & ~4ULL, 3);
            g_sfx.Func_141400();
        } else {
            g_widgetMgr.m_w0D80.Func_D5DA0(At<unsigned __int64>(&g_widgetMgr.m_w0D80, 0x10) | 4, 3);
            g_sfx.Func_141400();
        }
        return;
    }
lr:
    if (g_race.input.MenuLeft(0) || g_race.input.MenuRight(0))
        Func_85DB0();
}

// FUNCTION: 0x00085db0 ?Func_85DB0@C_vt_003AC0E0@@QAEXXZ (NONMATCHING only the final call to Func_85880 differs: the game passes this in EAX + movzx push of count, ours pushes this and passes count in AX because 0x85880's entry is wrong in our build; frame and body now = game; tried sv48: CONV_STACK on 0x85880's a (both stack, 10 -> 12); suspect: fix 0x85880's entry (its this lands in EBP, game EDI) and this follows; best score 10)
// Left/right on the selected row changes its value (wrapping); on the first row it rebuilds the layout.
void C_vt_003AC0E0::Func_85DB0()
{
    CONV_ALIGN_NEED();
    CScreen0E0View *v = (CScreen0E0View *)this;
    int *cursor;
    int lo;
    int hi;

    int state = v->m_header.count;
    switch (state) {
    case 0:
        if (!v->m_multi)
            return;
        cursor = &v->m_cursor[0];
        lo = 0;
        hi = 2;
        break;
    case 1:
        cursor = &v->m_cursor[2];
        if (g_fe_391C8C[v->m_cursor[0]] == 1) {
            lo = 0;
            hi = 3;
        } else {
            lo = v->m_range[0];
            hi = v->m_range[1] + 1;
        }
        break;
    case 2:
        cursor = &v->m_cursor[3];
        lo = v->m_range[2];
        hi = v->m_range[3] + 1;
        break;
    case 3:
        cursor = &v->m_cursor[1];
        lo = 0;
        hi = 2;
        break;
    case 4:
        cursor = &v->m_cursor[4];
        lo = 0;
        hi = 2;
        break;
    }

    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    bool left = false;
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[kMenuLeft].pressed) {
            left = true;
            break;
        }
    }
    if (left) {
        if (--*cursor < lo)
            *cursor = hi - 1;
    } else if (g_race.input.MenuRight(0)) {
        if (++*cursor >= hi)
            *cursor = lo;
    }

    SetRowItem(v, v->m_header.count, *cursor);
    if (state == 0) {
        if (g_fe_391C8C[v->m_cursor[0]] == 1)
            v->m_cursor[2] = 0;
        else
            v->m_cursor[2] = v->m_range[0];
        if (g_widgetMgr.m_w0B9C.m_active)
            g_widgetMgr.m_w0B9C.Release();
        Func_85880(v->m_header.count);
    }
}
