// Menu-flow state C_vt_003AC110 (g_menuFlow+0x1E0) (config/tu_split.csv tu 128,
// 0x66C00-0x672C0, .CRT$XCU segment 121: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "core/inobject.h"
#include "frontend/flow.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x00066c00
// Shows the vehicle-name screen (g_screenMgr+0xC14) on enter; its result 2 is forwarded to the
// session mode (slot 6).
void C_vt_003AC110::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_screenMgr.m_s0C14.Activate();
        break;

    case STATEMSG_NOTIFY:
        switch (b) {
        case 2: {
            CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
            mode->Slot06();
            break;
        }
        }
        break;
    }
}

#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4D0.h"
#include "game/eventrequest.h"
#include "game/gameobj.h"
#include "game/savegame.h"
#include "cg1/cgsid.h"
#include "cg1/statemachine.h"

#define ER_(T, off) (*(T *)((char *)&g_eventRequest + (off)))
#define SCR_(T, off) (*(T *)((char *)&g_screenMgr.m_s0CE0 + (off)))
#undef ER_
#undef SCR_

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#define g_seriesTable IN_OBJECT(g_eventRequest, 0x12c, int (*)[5])  // 0x00463C1C
// ==== end of data ====
