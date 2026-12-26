// Menu-flow state C_vt_003AC184 (g_menuFlow+0x3E0) (config/tu_split.csv tu 147, 0x69660-0x696C4,
// .CRT$XCU segment 140: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"

// FUNCTION: 0x00069660
// Shows screen C_vt_003ABED4 (g_screenMgr+0x18F0) with its options cleared; results 1 and 3
// both lead back to state +0x3C8.
void C_vt_003AC184::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s18F0.m_9B8 = 0;
        g_screenMgr.m_s18F0.m_9BC = 0;
        g_screenMgr.m_s18F0.m_940 = 0;
        g_screenMgr.m_s18F0.m_93C = 0;
        g_screenMgr.m_s18F0.m_9C0 = 1;
        g_screenMgr.m_s18F0.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            g_menuFlow.SetState(kState_3C8, 0);
            break;
        case 3:     // written out separately: the push edi is hoisted above both tests
            g_menuFlow.SetState(kState_3C8, 0);
            break;
        }
        break;
    }
}
