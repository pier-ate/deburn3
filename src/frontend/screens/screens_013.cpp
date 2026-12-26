// Option-entry initialiser (config/tu_split.csv tu 206, 0x7A440-0x7A6BF, no .CRT$XCU segment).
// 0x7A440 in the row is the tail of C_vt_003ABE2C::Slot1 (0x7A1C0..0x7A4A1), not a function.
#include "core/inobject.h"
#include "core/textbank.h"
#include "frontend/menuoption.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feFade.m_strings.m_next
#include "cg1/wstring.h"

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player

// The fields NameEntryActivate fills in the screen at g_screenMgr+0x3194 (C_vt_003ABFDC): three menu
// bodies from +4, the two name buffers, and the menu header.
struct CNameEntryView
{
    char            m_00[4];
    SMenuBody       body[3];            // +0x04, +0x18, +0x2C
    UTF16          *name[2];            // +0x40, +0x44
    SMenuHeader     header;             // +0x48
    char            m_4c;               // +0x4C keyboard shown
};

// The copy WStrNCpy (0x1B2E20) does, inlined without its address-taken size.
static __forceinline void CopyName(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *last = 0;
}

// FUNCTION: 0x0007a4b0
void COption::InitAction(int textId, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = 0;
    count = 0;
    kind = OPTION_ACTION;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

// A menu body's fields in the order InitAction (0x7A4B0) stores a COption's.
static inline void SetMenuBody(SMenuBody *body, const unsigned short *title, void *items, unsigned char style,
                               unsigned char kind)
{
    body->title = title;
    body->items = items;
    body->style = style;
    body->kind = kind;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
}

// FUNCTION: 0x0007a4f0 ?NameEntryActivate@@YG_NPAX@Z
// esc168: the header is written through a pointer made from the raw screen pointer plus 0x48 (the look-alike
// ShowMenu functions' `header = (SMenuHeader *)(p + 0x18)` form). Through view->header the compiler proves the
// two word stores can't alias view->name[0] and hoists that load above them (6 operands); through `&view->header`
// as a local it changes more (31).
// Makes the name entry screen (g_screenMgr+0x3194) the current one: allocates the two name
// buffers, fills them with the first two player names and sets up the three-body menu.
bool __stdcall NameEntryActivate(void *screen)
{
    CNameEntryView *view = (CNameEntryView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    UTF16 *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 9;
    view->name[0] = text;
    *text = 0;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 9;
    view->name[1] = text;
    *text = 0;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[419]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    CopyName(view->name[0], g_playerNames[0], 9);
    CopyName(view->name[1], g_playerNames[1], 9);
    SMenuHeader *header = (SMenuHeader *)((char *)screen + 0x48);   // view->header
    header->count = 0;
    header->columns = 3;
    SetMenuBody(&view->body[0], g_textBank->strings[420], view->name[0], 1, 1);
    SetMenuBody(&view->body[1], g_textBank->strings[421], view->name[1], 1, 1);
    SetMenuBody(&view->body[2], g_textBank->strings[286], 0, 0, 0);
    g_widgetMgr.m_w0B9C.Func_EF170(&view->header, 240.0f, &view->body[0]);
    view->m_4c = 0;
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}
