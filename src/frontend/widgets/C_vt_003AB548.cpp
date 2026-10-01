// Front-end widget TU (config/tu_split.csv tu 328, 0xEE490-0xEE710; no .CRT$XCU segment).
#include "frontend/C_vt_003AB548.h"

// FUNCTION: 0x000ee490  (NONMATCHING: layer+1 is kept as a value and +4 stays in the lea in the game; here (layer+1)*16+4 is folded and registers differ)
// Slot 1: free every block. Pair members are freed together when the first one is set.
void C_vt_003AB548::Release()
{
    int layer = m_layer;
    m_active = false;
    if (m_18.first) {
        FeFree(m_18.first, layer + 1);
        m_18.first = 0;
        FeFree(m_18.second, layer + 1);
        m_18.second = 0;
    }
    for (int i = 0; i < 2; i++) {
        if (m_pairs[i].first) {
            FeFree(m_pairs[i].first, layer);
            m_pairs[i].first = 0;
            FeFree(m_pairs[i].second, layer);
            m_pairs[i].second = 0;
        }
    }
    if (m_0C) {
        FeFree(m_0C, layer + 1);
        m_0C = 0;
    }
    if (m_14) {
        FeFree(m_14, layer);
        m_14 = 0;
    }
    if (m_10) {
        FeFree(m_10, layer);
        m_10 = 0;
    }
}
