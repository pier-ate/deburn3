// Scoring combos (config/tu_split.csv tu 498, 0x19A030-0x19A3E0). Placeholder names.
// Decompiled so far: CurrentEvent. Not yet: 0x19A050 (the combo update, five stack arguments).
#include "score/combo.h"

// FUNCTION: 0x0019a030
// Two callers (0x18F4F9, 0x18F53F, this = racer+0x11F4).
int CScoreCombo::CurrentEvent() const
{
    if (m_kind > 0)
        return m_lastEvent;
    return 0;
}
