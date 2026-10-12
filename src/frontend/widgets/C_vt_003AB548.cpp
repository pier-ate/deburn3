// Front-end widget TU (config/tu_split.csv tu 328, 0xEE490-0xEE710; no .CRT$XCU segment).
#include "frontend/C_vt_003AB548.h"

// FUNCTION: 0x000ee490  (NONMATCHING: layer+1 is kept as a value and +4 stays in the lea in the game; here (layer+1)*16 is folded and registers differ. Closer with FeFree as the inline CFeTexDict::Free)
// Slot 1: free every block. Pair members are freed together when the first one is set.
void C_vt_003AB548::Release()
{
    int layer = m_layer;
    m_active = false;
    if (m_18.first) {
        g_feTexDict.Free(layer + 1, m_18.first);
        m_18.first = 0;
        g_feTexDict.Free(layer + 1, m_18.second);
        m_18.second = 0;
    }
    for (int i = 0; i < 2; i++) {
        if (m_pairs[i].first) {
            g_feTexDict.Free(layer, m_pairs[i].first);
            m_pairs[i].first = 0;
            g_feTexDict.Free(layer, m_pairs[i].second);
            m_pairs[i].second = 0;
        }
    }
    if (m_0C) {
        g_feTexDict.Free(layer + 1, m_0C);
        m_0C = 0;
    }
    if (m_14) {
        g_feTexDict.Free(layer, m_14);
        m_14 = 0;
    }
    if (m_10) {
        g_feTexDict.Free(layer, m_10);
        m_10 = 0;
    }
}
