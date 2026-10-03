// Menu-flow state C_vt_003AC1F0 (g_menuFlow+0xE0) (config/tu_split.csv tu 156, 0x69E40-0x6A130).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x0006a100 ?Finish@C_vt_003AC1F0@@QAEXXZ  (NONMATCHING: the game pushes ESI once before the compare and both arms pop it; ours pushes ESI only around the second call (shrink-wrapped); calls and arguments match; tried: if/else, early return, hoisted screen pointer)
void C_vt_003AC1F0::Finish()
{
    m_data[0] = 1;
    C_vt_003ABF1C *s = &g_screenMgr.m_s2340;
    if (g_gameSubMode == 3) {
        g_screenMgr.m_s3304.Start(true, -1, 0, 0);
        return;
    }
    s->Start(g_gameSubMode);
}
