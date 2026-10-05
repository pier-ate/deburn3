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

extern UTF16 *g_feTextHeap;             // 0x00559278 bump allocator for screen texts (frontend/online/screens_C_vt_003ABF04.h)

UTF16 *FormatVehicleSlotText(int index);   // 0x00074680 (index=EDX)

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

// FUNCTION: 0x00074680 (NONMATCHING the original takes index in EDX (test edx,edx; index+1 computed late into ECX) and keeps the ". " literal address in ESI before the IntToWStr call; mine puts index in EAX (ECX when index+1 is computed late) and adds a test cx,cx in the ". " copy; tried: index+1 first/late, if-id vs ternary, literal pointer hoisted, dummy forms)
// Builds "<[-]index + 1>. <name>" in the front-end text heap and returns it; the name is text 0x5AD +
// index (0x47B for a negative index).
UTF16 *FormatVehicleSlotText(int index)
{
    int number = index + 1;
    const UTF16 *name = g_textBank->strings[index >= 0 ? index + 0x5AD : 0x47B];
    int length = 0;
    while (name[length])
        length++;
    UTF16 *buf = g_feTextHeap;
    g_feTextHeap = buf + length + 6;
    UTF16 *p = buf;
    if (number < 0) {
        *p++ = g_minusSign;
        number = -number;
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

// FUNCTION: 0x00074450 (NONMATCHING all but the two Func_D5DA0 tails match: game loads lo (+0x10) into EDX then hi (+0x14) into EAX, we load hi into EDX and lo into EAX (same push order); tried: arg-expression loads, lo/hi locals per arm and hoisted, hi-then-lo order, u64 flags)
// Car-select screen update (virtual slot 0): while idle, Accept picks the entry (when it isn't locked),
// Back leaves, Up/Down move the cursor; the prompt overlay then shows the entry's lock state.
void C_vt_003ABEBC::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (g_race.input.MenuAccept(0)) {
        int pos = m_list.pos;
        if (!m_items[pos].locked) {
            m_04 = pos;
            g_fe_557A6C = g_race.input.m_b38;
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
    }
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_race.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else {
        if (!g_race.input.MenuDown(0))
            return;
        if (!m_list.Next())
            return;
    }
    C_vt_003AB5D0 &w = g_widgetMgr.m_w0D80;
    if (m_items[m_list.pos].locked) {
        unsigned a = w.Raw<unsigned>(0x10) & ~0x10u;
        int b = w.Raw<int>(0x14);
        w.Func_D5DA0(a, b, 3);
        g_sfx.Func_141400();
    } else {
        unsigned a = w.Raw<unsigned>(0x10) | 0x10u;
        int b = w.Raw<int>(0x14);
        w.Func_D5DA0(a, b, 3);
        g_sfx.Func_141400();
    }
}
