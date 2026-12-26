// Front-end screens C_vt_003ABFE4 (g_screenMgr+0x2324) and C_vt_003AC0E0 (g_screenMgr+0xB40)
// (config/tu_split.csv tu 231, 0x85590-0x85F70, .CRT$XCU segment 220: headers H1 H2 H3 H5 H4 H6).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 233 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants233(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/menudesc.h"
#include "frontend/C_vt_003AB4C8.h"
#include "core/conv.h"

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

// The page's choice tables (q10x: one array of ten in core/gamedata.cpp until now).
static const int kModeValues[2] = { 0, 1 };             // 0x391C8C cursor 0
static const int kModeTextIds[2] = { 0x2B8, 0x2B7 };    // 0x391C94
static const int kSecondValues[2] = { 0, 1 };           // 0x391C9C cursor 1
static const int kThirdTextIds[2] = { 0x1A0, 0x1A1 };   // 0x391CA4 row 3
static const int kFourthTextIds[2] = { 0x1A0, 0x1A1 };  // 0x391CAC row 4
static const int kValues[3] = { 4, 6, 8 };       // 0x391CB4

// FUNCTION: 0x00085700 ?Activate@C_vt_003AC0E0@@
// esc160: the entry pushes need an aligned entry (SS_R7B NEED stand-ins + a provider caller in the driver, as
// the game's 0x6B380 pads for it); then the indexed loop gives the game's edi/ebp/esi order.
// Activation (this in EBX; called from the flow state at 0x6B590): formats the three numbers,
// counts the connected pads and opens the title and widgets.
bool C_vt_003AC0E0::Activate()
{
    SetCurrentScreen(this);

    for (int i = 0; i < 3; i++) {
        int value = kValues[i];
        UTF16 *text = &At<UTF16>(this, 0x80 + i * 6);
        UTF16 *dst = text;
        if (value < 0) {
            UTF16 sign = g_minusSign;
            value = -value;
            *dst++ = sign;
        }
        IntToWStr(dst, value, 0, 0);
        At<UTF16 *>(this, 0x94 + i * 4) = text;
    }

    char active = 0;
    CPad *pad = g_game.input.pads;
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
    if (g_feFade.m_phase != 5)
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

// FUNCTION: 0x00085880 ?Func_85880@C_vt_003AC0E0@@QAEXH@Z
// (esc581: MATCH from permuter --gen mix, reduced to one change: body[1].m_10 stored through a named `row1`
// pointer local. History: esc122 tried: the three body[1] stores in each arm (15), a `first` body pointer (74), a widget pointer local (28), `body - 1` (99), EF170 stand-in reading body[1].m_04 (46/80: moves its header to ECX); only the call set-up of Func_EF170: the game stores body[1].m_0e/m_10 before `push ecx; mov eax,ebp; mov esi,widget` and m_04 after; ours sets up all three args first, then the three stores. esc117 fixed the entry (this=EAX copied to EDI, header EBP, a on the stack, ret 4; was this on the stack, 96 -> 15): SetItemEnabled is (item, on), and a is an int; tried for the tail: m_04 stored first (16), g_k398CC0 for the 240.0f literal (15), ALIGN_NEED in the EF170 stand-in (15); suspect: the scheduler's view of the EF170 call sequence (stand-in effects); best score 15)
// Lays out the five rows of the screen, hands them to the options widget and sets each row's value.
void C_vt_003AC0E0::Func_85880(int a)
{
    CScreen0E0View *v = (CScreen0E0View *)this;
    v->m_header.count = a;
    SMenuHeader *header = &v->m_header;
    header->columns = 5;
    SMenuBody *body = &v->m_body[0];
    body->title = g_textBank->strings[0x2B6];
    body->items = (void *)kModeTextIds;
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
    body->items = (void *)kThirdTextIds;
    body->style = 2;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    body = &v->m_body[4];
    body->title = g_textBank->strings[0xB25];
    body->items = (void *)kFourthTextIds;
    body->style = 2;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;

    body = &v->m_body[1];
    if (kModeValues[v->m_cursor[0]] == 1) {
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
    // matching (esc581): the m_10 store through its own pointer to the row keeps the m_0e/m_10 stores ahead
    // of the Func_EF170 argument set-up, as in the game (through `body`: 15).
    SMenuBody *row1 = &v->m_body[1];
    row1->m_10 = 0;
    body->m_04 = 0;

    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, &v->m_body[0]);
    SetRowItem(v, 0, v->m_cursor[0]);
    SetRowItem(v, 1, v->m_cursor[2]);
    SetRowItem(v, 2, v->m_cursor[3]);
    SetRowItem(v, 3, v->m_cursor[1]);
    SetRowItem(v, 4, v->m_cursor[4]);
    g_widgetMgr.m_w0B9C.SetItemEnabled(0, v->m_multi);
}

// FUNCTION: 0x00085AC0 ?Func_85AC0@C_vt_003AC0E0@@QAEXXZ
// (esc117: matched once 0x85880's entry was fixed: SetItemEnabled(item, on) + int a.)
// Idle input of the row list: tracks the pad count, accept/back leave the screen, up/down move the
// highlighted row, left/right change its value.
void C_vt_003AC0E0::Func_85AC0()
{
    CONV_ALIGN_NEED();
    CScreen0E0View *v = (CScreen0E0View *)this;

    char active = 0;
    CPad *pad = g_game.input.pads;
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

    if (g_game.input.MenuAccept(0)) {
        v->m_mode = kModeValues[v->m_cursor[0]];
        v->m_04b = kSecondValues[v->m_cursor[1]];
        v->m_0d = (char)v->m_cursor[3];
        v->m_0e = !v->m_cursor[4];
        if (kModeValues[v->m_cursor[0]] == 1)
            v->m_0c = (char)kValues[v->m_cursor[2]];    // q3x: 0x85B95 reads 0x391CB4; `g_fe_391C8C[.. + 10]` is behind that table
        else
            v->m_0c = (char)v->m_cursor[2];
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
        return;
    }
    CFeListPos *list;
    if (g_game.input.MenuUp(0)) {
        list = (CFeListPos *)&v->m_header;
        unsigned short p = list->pos;
        if (p) {
            list->pos = p - 1;
            goto moved;
        }
    }
    if (g_game.input.MenuDown(0)) {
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
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        Func_85DB0();
}

// FUNCTION: 0x00085db0 ?Func_85DB0@C_vt_003AC0E0@@QAEXXZ
// (esc117: matched once 0x85880's entry was fixed; the movzx push of count comes from Func_85880(int a).)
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
        if (kModeValues[v->m_cursor[0]] == 1) {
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
    g_game.input.GetPads(pads, 0);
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
    } else if (g_game.input.MenuRight(0)) {
        if (++*cursor >= hi)
            *cursor = lo;
    }

    SetRowItem(v, v->m_header.count, *cursor);
    if (state == 0) {
        if (kModeValues[v->m_cursor[0]] == 1)
            v->m_cursor[2] = 0;
        else
            v->m_cursor[2] = v->m_range[0];
        if (g_widgetMgr.m_w0B9C.m_active)
            g_widgetMgr.m_w0B9C.Release();
        Func_85880(v->m_header.count);
    }
}
