// Front-end widget TU (config/tu_split.csv tu 330, 0xEEFD0-0xEF170, .CRT$XCU segment 311; header
// blocks H1 H2 H3 H5 H4 H6).
// The split puts C_vt_003AB4C8::Init (0xEF060) here; it is more likely the first function of
// C_vt_003AB4C8's own file (its virtuals follow at 0xEFF90 and 0xF0910).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB4C8.h"

// FUNCTION: 0x000eefd0  (NONMATCHING: with FeFree as the inline CFeTexDict::Free (harness/frontend/widgets/feheap.standins.h) only the per-iteration `lea esi,[esi+edx+4]` (&layer.blocks) differs: here the block list is addressed from &layer)
// Slot 1: free every block.
void C_vt_003AB528::Release()
{
    int layer = m_layer;
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        g_feTexDict.Free(m_items[i], layer);
        m_items[i] = 0;
    }
}

// FUNCTION: 0x000ef060
void C_vt_003AB4C8::Init()
{
    Register();
    for (int i = 0; i < 9; i++) {
        m_lists[0][i] = 0;
        m_lists[1][i] = 0;
        m_lists[2][i] = 0;
        m_lists[3][i] = 0;
        m_extra[i] = 0;
    }
    m_A4 = 0;
    m_A8 = 0;
    m_D0 = 0;
    m_D4 = 0;
    m_D8 = 0;
}
