// Front-end car-select screen TU (config/tu_split.csv tu 189, 0x73CE0-0x74750; headers
// H1 H2 H3 H5 H4 H6). Placeholder names.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "cg1/wstring.h"
#include "core/textbank.h"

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
