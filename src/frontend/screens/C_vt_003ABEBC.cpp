// Front-end car-select screen TU (config/tu_split.csv tu 189, 0x73CE0-0x74750; headers
// H1 H2 H3 H5 H4 H6). Placeholder names.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include <stdio.h>
#include "cg1/unicode.h"
#include "vehicle/netsnapshot.h"
#include "frontend/p17_fe.h"
#include "frontend/felobby.h"

extern UTF16 *g_feTextHeap;             // 0x00559278 bump allocator for screen texts (frontend/online/screens_C_vt_003ABF04.h)

UTF16 *__fastcall FormatVehicleSlotText(int unused, int index);   // 0x00074680 (index=EDX)
extern char g_fe_559F8C[];              // 0x00559F8C

// FUNCTION: 0x00073ce0 ?Start@C_vt_003ABEBC@@QAEX_NHHH@Z (NONMATCHING the game inlines CB3ScrollVSelectComponent::Setup (with its six sprite Allocs and MoveBar) and the text-bank loads; this calls the out-of-line Setup 0xE2D80 instead, so everything after the vehicle loop differs; not compared line by line; tried: one transcription)
// Opens the car-select screen: the 100 vehicle slots (plus the optional "any" row) with their
// texts and lock flags, the title ("Select a car" or "Car n"), the menu bar and the prompts.
// `flag` adds the "any" row first; `id` (b, c) is the vehicle that gets the cursor.
void C_vt_003ABEBC::Start(bool flag, int a, int b, int c)
{
    if (g_feCurrentScreen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    m_04 = 0;
    m_08[0] = flag;
    int first = 0;
    if (flag) {
        const UTF16 *any = g_textBank->strings[0xB2C / 4];
        m_texts[0] = any;
        first = 1;
        m_items[0].text = any;
        m_items[0].locked = false;
    }
    const UTF16 **textSlot = &m_texts[first];
    Item *item = &m_items[first];
    int index = first;
    for (int i = 0; i < 100; i++) {
        UTF16 *text = FormatVehicleSlotText(0, i);
        *textSlot = text;
        item->text = text;
        item->locked = i == -1 ? false : g_unlocked[i] == 0;
        if (b == (int)(unsigned)g_vehicleIds[i] && c == (int)(unsigned)(g_vehicleIds[i] >> 32))
            m_04 = index;
        index++;
        textSlot++;
        item++;
    }

    const UTF16 *title;
    if (a == -1) {
        if (g_gameMode == 2) {
            if (g_fe_463AFC == 3)
                title = g_textBank->strings[0x538 / 4];
            else
                title = g_textBank->strings[0x534 / 4];
        } else {
            title = g_textBank->strings[0x560 / 4];
        }
    } else {
        const UTF16 *fmt = g_textBank->strings[0x2C90 / 4];
        int length = 0;
        while (fmt[length])
            length++;
        UTF16 *buf = g_feTextHeap;
        g_feTextHeap = buf + length + 4;
        struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
        char number[0x20];
        t.empty[0] = 0;
        t.str = 0;
        sprintf(number, "%d", a + 1);
        Utf8ToUnicode(number, t.empty, 0x1E);
        WStrFormat(buf, fmt, t.str ? t.str : t.empty, 0, 0, 0);
        title = buf;
    }
    g_widgetMgr.m_w0A98.SetText(0xE, title);
    g_widgetMgr.m_w0C8C.Setup(&m_list, (CMenuItem *)&m_items[0]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
}

// FUNCTION: 0x00074640
// The vehicle the screen has picked; entry 0 of the random list is "any unlocked vehicle".
CgsID GetPickedVehicle(const SVehiclePick *picker)
{
    if (picker->m_random) {
        if (picker->m_index == 0)
            return PickRandomUnlocked();
        return g_vehicleIds[picker->m_index - 1];
    }
    return g_vehicleIds[picker->m_index];
}

// FUNCTION: 0x00074680 (NONMATCHING index arrives in EDX via a __fastcall dummy first param (PIN_FUNC in the driver; callers pass 0 first) and number/negate are placed as the game's; the text heap pointer goes to EBX directly (game: loads ECX, copies to EBX), the tail copy of the name is a `cmp [eax],0`/`test cx,cx` form the game does not use; tried: index+1 first/late, number after heap store/after p (43), negate before the sign store (35, kept), heap-last ordering (82), index-based sign test (69), dummy unused (void) (same), tail variants (same); suspect: buf/heap register copy and tail loop shape; best score 35)
// Builds "<[-]index + 1>. <name>" in the front-end text heap and returns it; the name is text 0x5AD +
// index (0x47B for a negative index).
UTF16 *__fastcall FormatVehicleSlotText(int unused, int index)
{
    const UTF16 *name = g_textBank->strings[index >= 0 ? index + 0x5AD : 0x47B];
    int length = 0;
    while (name[length])
        length++;
    UTF16 *buf = g_feTextHeap;
    g_feTextHeap = buf + length + 6;
    int number = index + 1;
    UTF16 *p = buf;
    if (number < 0) {
        number = -number;
        *p++ = g_minusSign;
    }
    const UTF16 *s = (const UTF16 *)L". ";
    p = IntToWStr(p, number, 0, 0);
    while (*p)
        p++;
    *p = *s;
    while (*s) {
        s++;
        p++;
        *p = *s;
    }
    while (*p)
        p++;
    const UTF16 *n = name;
    *p = *n;
    while (*n) {
        n++;
        p++;
        *p = *n;
    }
    return buf;
}

// FUNCTION: 0x00074450
// (esc67: matches once Func_D5DA0 takes the mask as one unsigned __int64: the lo-then-hi loads follow from the u64 local)
// Car-select screen update (virtual slot 0): while idle, Accept picks the entry (when it isn't locked),
// Back leaves, Up/Down move the cursor; the prompt overlay then shows the entry's lock state.
void C_vt_003ABEBC::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (g_game.input.MenuAccept(0)) {
        int pos = m_list.pos;
        if (!m_items[pos].locked) {
            m_04 = pos;
            g_fe_557A6C = g_game.input.m_b38;
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else {
        if (!g_game.input.MenuDown(0))
            return;
        if (!m_list.Next())
            return;
    }
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (m_items[m_list.pos].locked) {
        unsigned __int64 mask = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;
        w.Func_D5DA0(mask, 3);
        g_sfx.Func_141400();
    } else {
        unsigned __int64 mask = w.Raw<unsigned __int64>(0x10) | 0x10;
        w.Func_D5DA0(mask, 3);
        g_sfx.Func_141400();
    }
}
