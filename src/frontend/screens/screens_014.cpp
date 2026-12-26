// Name-entry screen C_vt_003ABFDC (g_screenMgr+0x3194), part 1 (config/tu_split.csv tu 207,
// 0x7A6C0-0x7ADEF, .CRT$XCU segment 197: headers H1 H2 H3 H5 H4 H6). The text typed on the
// on-screen keyboard (widget g_widgetMgr+0xF40) lives in the buffer at 0x553F44. Not yet
// decompiled: Slot0 (0x7A6C0, 1220 bytes), 0x7AC40 (C_vt_003AC05C::Activate) and 0x7AD30.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 209 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants209(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/savegame.h"


#include "audio/sfxplayer.h"
#include "frontend/felist.h"
#include "game/gameobj.h"
#include "game/input.h"
#include "game/raceobj.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feFade.m_strings.m_next

// ---- screens_013.cpp until q2x (tools/filemerge.py) ----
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
// ---- end of it ----

enum { NAME_CAPACITY = 9 };

#define g_viewSlots IN_OBJECT(g_game, 0x28930, CViewSlot (*)[2])  // 0x004CFAD0 (stride 0x24)

// FUNCTION: 0x0007a6c0
// (history: was NONMATCHING; dds1: fieldMoved merge of the Up/Down arms plus the SetText stand-in's shift-count use; the first 230 lines match (frame via CONV_ALIGN_NEED, keyboard arms, Up arm); the Down arm's `Func_141400(); return` is cross-jumped into the tail of the Up arm's block (`jne` back to its `mov eax,g_sfx`) where the game keeps its own copy with its own epilogue, shifting the rest by 12 bytes; tried: && vs nested ifs, if/else-if chain over Up/Down/rest (same 63), CONV_ALIGN_OBJ (wrong frame: ebp not allocatable), movzx byte switch; untested: bool flag `moved = Next(); if (moved)`, copy local in the Up arm, goto to a shared end label, two ICF-folded sound functions; suspect: the two arms' tails differed at IL level in the original; best score 63)
// Slot 0 (phase 5): drives the on-screen keyboard (widget g_widgetMgr+0xF40) while it is up,
// else the two name fields: up/down choose the field, accept starts editing it (or, on the last
// one, copies the names into the view slots and the profile and leaves), back leaves.
void C_vt_003ABFDC::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feFade.m_phase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    switch ((unsigned char)m_keyboard) {
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            HideKeyboard();
        }
        return;
    }
    case 0: {
        bool fieldMoved = false;
        if (g_game.input.MenuUp(0) && m_field != 0) {
            m_field--;
            fieldMoved = true;
        } else if (g_game.input.MenuDown(0) && ((CFeListPos *)&m_field)->Next()) {
            fieldMoved = true;
        }
        if (fieldMoved) {
            g_sfx.Func_141400();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.Func_141440();
            switch (m_field) {
            case 2: {
                g_viewSlots[0].SetName(m_name0);
                g_viewSlots[1].SetName(m_name1);
                SProfileRecord *profile = g_profile;
                if (profile) {
                    if (m_name0)
                        WStrNCpy((unsigned short *)((char *)profile + 0x1A), m_name0, NAME_CAPACITY);
                    if (m_name1)
                        WStrNCpy((unsigned short *)((char *)profile + 0x2C), m_name1, NAME_CAPACITY);
                }
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                g_feFade.m_pad = g_game.input.m_b38;
                PlayFeStartSound();
                break;
            }
            case 1:
                m_keyboard = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0x280);
                w.SetText(m_name1, true);
                *(int *)w.m_320C = 9;
                break;
            case 0:
                m_keyboard = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0x280);
                w.SetText(m_name0, true);
                *(int *)w.m_320C = 9;
                break;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    }
    }
}

// FUNCTION: 0x0007ab90
// Copies the typed text (when there is any) into the field being edited and hides the keyboard.
void C_vt_003ABFDC::StoreName()
{
    if (m_keyboard != 1)
        return;

    switch (m_field) {
    case 0: {
        int length = 0;
        while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name0, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), NAME_CAPACITY);
        g_widgetMgr.m_w0B9C.SetItemOn(0, false);
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        return;
    }
    case 1: {
        int length = 0;
        while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name1, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), NAME_CAPACITY);
        g_widgetMgr.m_w0B9C.SetItemOn(1, false);
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x0007ac20
void C_vt_003ABFDC::HideKeyboard()
{
    if (m_keyboard == 1) {
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}
