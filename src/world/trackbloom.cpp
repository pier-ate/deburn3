// Track bloom record helpers (config/tu_split.csv 0x19AE10-0x19B1B0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "core/valuedb.h"
#include "app/racetask.h"
#include "world/trackbloom.h"

// FUNCTION: 0x0019b110
void __stdcall ResetTrackBloom(CTrackBloom *bloom)
{
    if (bloom->m_loadId > 0) {
        g_loadQueue.Cancel(bloom->m_loadId);
        bloom->m_loadId = 0;
    }
    bloom->m_00 = false;
    bloom->m_04 = 0;
    if (g_localOwnerId == 0)
        g_3FA5F4 = 2;
    else if (g_localOwnerId == 2)
        g_3FA154 = 2;
    else
        g_3F9E34 = 2;
    UnregisterValue(&bloom->m_value0);
    UnregisterValue(&bloom->m_value1);
    bloom->m_state = 0x18;
}
