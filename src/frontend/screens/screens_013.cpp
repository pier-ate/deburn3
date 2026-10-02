// Option-entry initialiser (config/tu_split.csv tu 206, 0x7A440-0x7A6BF, no .CRT$XCU segment).
// 0x7A440 in the row is the tail of C_vt_003ABE2C::Slot1 (0x7A1C0..0x7A4A1), not a function.
// Not yet decompiled: 0x7A4F0 (464 bytes).
#include "core/textbank.h"
#include "frontend/menuoption.h"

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
