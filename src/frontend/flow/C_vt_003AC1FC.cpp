// Menu-flow state C_vt_003AC1FC (g_menuFlow+0x1F8) (config/tu_split.csv tu 130, 0x673E0-0x67417,
// .CRT$XCU segment 123: headers H1 H2 H3 H5 H4 H6 H7).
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

// FUNCTION: 0x000673e0
// Waits until 0x4D537C is set while 0x4D5384 is still clear, then moves to the state at +0x90.
void C_vt_003AC1FC::OnMessage(int msg, int a, int b, int c)
{
    if (msg == STATEMSG_UPDATE && g_game.feLocalPlayer != -1 && g_game.fe2E1E4 == -1)
        g_menuFlow.SetState(kState_090, 0);
}
